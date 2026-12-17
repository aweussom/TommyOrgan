// SPDX-License-Identifier: AGPL-3.0-or-later
// organ_engine.cpp - setBfree's tone generator, preamp and TommyLeslie's rotary speaker behind the shell's SoundEngine
//
// The engine computes fragments of 128 samples at 48 kHz: its sample rate is one global of the process, so it is never changed and
// the shell's resampler does the rest. A key takes effect at the next fragment (at most 2.7 ms), as in setBfree.
#include <sound_engine.h>

extern "C" {
#include "glue.h"
#include "src/tonegen.h"
#include "src/vibrato.h"
#include "b_overdrive/overdrive.h"

int oscConfig (struct b_tonegen* t, ConfigContext* cfg);
void initToneGenerator (struct b_tonegen* t, void* m);
void freeToneGenerator (struct b_tonegen* t);
struct b_tonegen* allocTonegen();
void oscKeyOn (struct b_tonegen* t, unsigned char keyNumber, unsigned char realKey);
void oscKeyOff (struct b_tonegen* t, unsigned char keyNumber, unsigned char realKey);
void oscGenerateFragment (struct b_tonegen* t, float* buf, size_t lengthSamples);
void setDrawBar (struct b_tonegen* t, int bus, unsigned int setting);
void setVibratoUpper (struct b_tonegen* t, int isEnabled);
void setVibratoLower (struct b_tonegen* t, int isEnabled);
void setPercussionEnabled (struct b_tonegen* t, int isEnabled);
void setPercussionFast (struct b_tonegen* t, int isFast);
void setPercussionVolume (struct b_tonegen* t, int isSoft);
void setPercussionFirst (struct b_tonegen* t, int isFirst);
void setEnvAttackClickLevel (struct b_tonegen* t, double u);
void setEnvReleaseClickLevel (struct b_tonegen* t, double u);
void callMIDIControlFunction (void* m, const char* cfname, unsigned char val);
}
#include <Rotary.h>

#include <algorithm>
#include <cmath>
#include <memory>

namespace tw::engines
{
namespace
{
    constexpr int kFragment = BUFFER_SIZE_SAMPLES;
    constexpr int kManualKeys = 61, kPedalKeys = 32;

    struct Config
    {
        const char* name;
        const char* value;
    };

    // how much the wheels leak into each other: what sets an old generator apart from a restored one
    std::vector<Config> configOf (const std::string& preset)
    {
        if (preset == "restored")
            return { { "osc.compartment-crosstalk", "0.001" }, { "osc.terminalstrip-crosstalk", "0.001" }, { "osc.wiring-crosstalk", "0.001" } };
        if (preset == "worn")
            return { { "osc.compartment-crosstalk", "0.04" }, { "osc.terminalstrip-crosstalk", "0.03" }, { "osc.wiring-crosstalk", "0.03" } };
        // Transistor organs: the same keys and drawbars, but every oscillator carries overtones (the fundamental is 1, harmonic n as given)
        // and nothing leaks. The spectra are our own approximations of a filtered square, a brighter saw and a stopped flute pipe, not
        // measured on an instrument.
        static const Config clean[] { { "osc.compartment-crosstalk", "0" }, { "osc.terminalstrip-crosstalk", "0" }, { "osc.wiring-crosstalk", "0" } };
        std::vector<Config> c (std::begin (clean), std::end (clean));
        auto harmonics = [&c] (std::initializer_list<Config> l) { c.insert (c.end(), l); return c; };
        if (preset == "combo_vox")
            return harmonics ({ { "osc.harmonic.2", "0.06" }, { "osc.harmonic.3", "0.30" }, { "osc.harmonic.4", "0.04" }, { "osc.harmonic.5", "0.15" }, { "osc.harmonic.7", "0.08" }, { "osc.harmonic.9", "0.04" }, { "osc.harmonic.11", "0.02" } });
        if (preset == "combo_farfisa")
            return harmonics ({ { "osc.harmonic.2", "0.50" }, { "osc.harmonic.3", "0.36" }, { "osc.harmonic.4", "0.27" }, { "osc.harmonic.5", "0.21" }, { "osc.harmonic.6", "0.16" }, { "osc.harmonic.7", "0.12" },
                                  { "osc.harmonic.8", "0.09" }, { "osc.harmonic.9", "0.07" }, { "osc.harmonic.10", "0.05" }, { "osc.harmonic.11", "0.03" }, { "osc.harmonic.12", "0.02" } });
        if (preset == "theatre")
            return harmonics ({ { "osc.harmonic.2", "0.05" }, { "osc.harmonic.3", "0.08" } });
        return {};
    }

    class OrganEngine final : public SoundEngine
    {
    public:
        explicit OrganEngine (const Setup& setup)
            : gain_ (float (std::pow (10.0, setup.trimDb / 20.0))), functions_ (tommyAllocFunctions()), tone_ (allocTonegen()), amp_ (allocPreamp())
        {
            for (const auto& [name, value] : configOf (setup.preset))
            {
                ConfigContext c { "preset", 0, name, value };
                oscConfig (tone_, &c);
            }
            initToneGenerator (tone_, functions_);
            initVibrato (tone_, functions_);
            initPreamp (amp_, functions_);
            rotary_.prepare (48000.0, Rotary::Slow, modelOf (setup), functions_);
            rotary_.setMicrophones (42.0f, 1.0f);
            tone_->swellPedalGain = tone_->outputLevelTrim; // the swell is ours: a ramp per sample instead of a step per fragment
            for (const auto& [id, value] : setup.controls)
            {
                set_.push_back (find (id));
                setControl (int (set_.size()) - 1, value);
            }
            swell_ = swellTarget_;
            wet_ = rotaryOn_ ? 1.0f : 0.0f;
            applyRotary();
        }
        ~OrganEngine() override
        {
            freePreamp (amp_);
            freeToneGenerator (tone_);
            tommyFreeFunctions (functions_);
        }

        double rateFor (double) const override { return 48000.0; }
        void prepare (double) override { at_ = kFragment; }

        // MIDI channel 1 the upper manual, 2 the lower, 3 the pedals, as on the B-3X; any other channel plays the upper one
        void noteOn (int channel, int note, int) override
        {
            if (const int key = keyOf (channel, note); key >= 0)
                oscKeyOn (tone_, (unsigned char) key, 255);
        }
        void noteOff (int channel, int note) override
        {
            if (const int key = keyOf (channel, note); key >= 0)
                oscKeyOff (tone_, (unsigned char) key, 255);
        }
        void controller (int, int) override {}
        void allNotesOff() override
        {
            for (int key = 0; key < MAX_KEYS; ++key)
                oscKeyOff (tone_, (unsigned char) key, 255);
        }
        void setControl (int index, float value) override
        {
            if (const auto f = set_[size_t (index)].function; f != nullptr)
                f (*this, set_[size_t (index)].bus, value);
        }

        void process (float* left, float* right, int frames) override
        {
            while (frames > 0)
            {
                if (at_ == kFragment)
                    fragment();
                const int n = std::min (frames, kFragment - at_);
                std::copy_n (outLeft_ + at_, n, left);
                std::copy_n (outRight_ + at_, n, right);
                at_ += n;
                left += n;
                right += n;
                frames -= n;
            }
        }

        int activeKeys() const override { return tone_->keyDownCount; }
        int lowestKey() const override { return 24; } // the pedals' C; the manuals begin at 36
        int highestKey() const override { return 96; }

    private:
        using Function = void (*) (OrganEngine&, int, float);
        struct Setter
        {
            Function function = nullptr;
            int bus = 0;
        };

        static int keyOf (int channel, int note)
        {
            if (channel == 2)
                return note >= 24 && note < 24 + kPedalKeys ? 128 + note - 24 : -1;
            if (note < 36 || note >= 36 + kManualKeys)
                return -1;
            return (channel == 1 ? 64 : 0) + note - 36;
        }

        void fragment()
        {
            oscGenerateFragment (tone_, tones_, kFragment);
            for (float& x : tones_)
            {
                swell_ += 0.002f * (swellTarget_ - swell_); // about 10 ms
                x *= swell_;
            }
            preamp (amp_, tones_, amped_, kFragment);
            for (int i = 0; i < kFragment; ++i)
                dry_[i] = amped_[i] *= driveLevel_ * kCabinetIn; // the cabinet's own amplifier follows the level
            rotary_.process (amped_, outLeft_, outRight_, kFragment);
            for (int i = 0; i < kFragment; ++i)
            {
                wet_ += std::clamp ((rotaryOn_ ? 1.0f : 0.0f) - wet_, -kFade, kFade);
                outLeft_[i] = gain_ / kCabinetIn * (dry_[i] + wet_ * (outLeft_[i] - dry_[i]));
                outRight_[i] = gain_ / kCabinetIn * (dry_[i] + wet_ * (outRight_[i] - dry_[i]));
            }
            at_ = 0;
        }

        static Rotary::Model modelOf (const Setup& setup) { return Rotary::Model (std::clamp (int (std::lround (setup.value ("rotary_model"))), 0, 2)); }
        // The wheel moves the switch and the sweep. Where the two disagree, the switch was moved by hand since, and it counts:
        // so the result does not depend on the order the controls arrive in, or on the engine having been built anew.
        void applySpeed()
        {
            if (follow_ && speed_ != Rotary::Stop && (sweep_ >= 0.5f) == (speed_ == Rotary::Fast))
                rotary_.setSpeedBetween (sweep_);
            else
                rotary_.setSpeed (speed_);
        }
        void applyRotary()
        {
            rotary_.setAmp (cabinetAmp_, cabinetDrive_);
            rotary_.setBalance (hornDb_, direct_);
        }

        void applyDrive()
        {
            // 0.5 .. 12 into the valve stage; setBfree's own setting, 3.57, is at 62 %. The level after it follows, so that the
            // knob changes the dirt and not the loudness (measured: tests "[.levels]").
            tommySetPreampGains (amp_, 0.5f * std::pow (24.0f, drive_), 0.8795f);
            setClean (amp_, !driveOn_);
            driveLevel_ = driveOn_ ? std::pow (10.0f, 0.05f * (at (kDriveDb, drive_) + at (kCharacterDb, character_))) : 1.0f;
        }
        // what the valve stage takes away from a chord of four notes, at 0, 1/8 .. 1 of each knob, in dB
        static constexpr float kDriveDb[] { 20.3f, 16.4f, 12.6f, 9.8f, 7.1f, 4.7f, 4.4f, 3.0f, 1.0f };
        static constexpr float kCharacterDb[] { 0.0f, 12.0f, 16.8f, 9.5f, 4.0f, 1.8f, -0.9f, -5.7f, -9.9f };
        static float at (const float (&table)[9], float x)
        {
            const float place = std::clamp (x, 0.0f, 1.0f) * 8.0f;
            const int i = std::min (7, int (place));
            return table[i] + (place - float (i)) * (table[i + 1] - table[i]);
        }

        static Setter find (const std::string& id)
        {
            using E = OrganEngine;
            static const char* const stops[] { "16", "513", "8", "4", "223", "2", "135", "113", "1" };
            static const char* const manuals[] { "upper_", "lower_", "pedal_" };
            for (int m = 0; m < 3; ++m)
                for (int s = 0; s < 9; ++s)
                    if (id == std::string (manuals[m]) + stops[s])
                        return { [] (E& e, int bus, float v) { setDrawBar (e.tone_, bus, (unsigned) std::clamp (int (std::lround (v)), 0, 8)); }, 9 * m + s };
            static const std::pair<const char*, Function> all[] {
                { "percussion_on", [] (E& e, int, float v) { setPercussionEnabled (e.tone_, v > 0.5f); } },
                { "percussion_harmonic", [] (E& e, int, float v) { setPercussionFirst (e.tone_, v < 0.5f); } },
                { "percussion_decay", [] (E& e, int, float v) { setPercussionFast (e.tone_, v < 0.5f); } },
                { "percussion_volume", [] (E& e, int, float v) { setPercussionVolume (e.tone_, v > 0.5f); } },
                { "vibrato_upper", [] (E& e, int, float v) { setVibratoUpper (e.tone_, v > 0.5f); } },
                { "vibrato_lower", [] (E& e, int, float v) { setVibratoLower (e.tone_, v > 0.5f); } },
                { "vibrato_mode", [] (E& e, int, float v) { callMIDIControlFunction (e.functions_, "vibrato.knob", (unsigned char) (23 * std::lround (v))); } },
                { "key_click", [] (E& e, int, float v) {
                     setEnvAttackClickLevel (e.tone_, 0.01 * v);
                     setEnvReleaseClickLevel (e.tone_, 0.005 * v);
                 } },
                { "drive_on", [] (E& e, int, float v) { e.driveOn_ = v > 0.5f; e.applyDrive(); } },
                { "drive_amount", [] (E& e, int, float v) { e.drive_ = 0.01f * v; e.applyDrive(); } },
                { "drive_character", [] (E& e, int, float v) {
                     callMIDIControlFunction (e.functions_, "overdrive.character", (unsigned char) std::lround (1.27f * v));
                     e.character_ = 0.01f * v;
                     e.applyDrive();
                 } },
                { "rotary_on", [] (E& e, int, float v) { e.rotaryOn_ = v > 0.5f; } },
                { "rotary_speed", [] (E& e, int, float v) { e.speed_ = Rotary::Speed (std::clamp (int (std::lround (v)), 0, 2)); e.applySpeed(); } },
                { "rotary_horn", [] (E& e, int, float v) { e.hornDb_ = v; e.applyRotary(); } },
                { "rotary_leak", [] (E& e, int, float v) { e.direct_ = 0.01f * v; e.applyRotary(); } },
                { "rotary_model", [] (E& e, int, float v) { e.rotary_.setModel (Rotary::Model (std::clamp (int (std::lround (v)), 0, 2))); } },
                { "rotary_amp", [] (E& e, int, float v) { e.cabinetAmp_ = v > 0.5f; e.applyRotary(); } },
                { "rotary_drive", [] (E& e, int, float v) { e.cabinetDrive_ = 0.01f * v; e.applyRotary(); } },
                { "rotary_up", [] (E& e, int, float v) { e.rotary_.setSpeeds (1.0f, 1.0f, e.up_ = 0.01f * v, e.down_); } },
                { "rotary_down", [] (E& e, int, float v) { e.rotary_.setSpeeds (1.0f, 1.0f, e.up_, e.down_ = 0.01f * v); } },
                { "rotary_wheel", [] (E& e, int, float v) { e.follow_ = v > 0.5f; e.applySpeed(); } },
                { "rotary_sweep", [] (E& e, int, float v) { e.sweep_ = 0.01f * v; e.applySpeed(); } },
                { "swell", [] (E& e, int, float v) { e.swellTarget_ = std::max (0.0001f * v * v, 0.01f); } },
            };
            for (const auto& [name, f] : all)
                if (id == name)
                    return { f, 0 };
            return {};
        }

        float gain_;
        void* functions_;
        struct b_tonegen* tone_;
        void* amp_;
        Rotary rotary_;
        static constexpr float kCabinetIn = 0.63f; // the level TommyLeslie's amplifier was voiced at: a full chord near -18 dB
        static constexpr float kFade = float (1.0 / (0.03 * 48000.0));
        bool rotaryOn_ = true, cabinetAmp_ = false, follow_ = false;
        Rotary::Speed speed_ = Rotary::Slow;
        float sweep_ = 0.0f;
        float wet_ = 1.0f, hornDb_ = 0.0f, direct_ = 0.15f, cabinetDrive_ = 0.5f, up_ = 1.0f, down_ = 1.0f;
        std::vector<Setter> set_;
        float tones_[kFragment] {}, amped_[kFragment] {}, outLeft_[kFragment] {}, outRight_[kFragment] {}, dry_[kFragment] {};
        int at_ = kFragment;
        float swell_ = 1.0f, swellTarget_ = 1.0f, drive_ = 0.62f, character_ = 0.0f, driveLevel_ = 1.0f;
        bool driveOn_ = false;
    };
} // namespace

std::unique_ptr<SoundEngine> createOrganEngine (const Setup& setup, std::string*) { return std::make_unique<OrganEngine> (setup); }
} // namespace tw::engines
