// SPDX-License-Identifier: GPL-3.0-or-later
// pipe_engine.cpp - a church organ behind the shell's SoundEngine: one oscillator per pipe, our own synthesis, no samples.
//
// The drawbars are stops: 16', 5 1/3' (a quint), 8', 4', 2 2/3', 2', 1 3/5', 1 1/3' and 1', each step 3 dB. In the principal chorus
// the 1' drawbar is a mixture (1', 2/3' and 1/2'). Every pipe speaks by itself (the low ones slower), begins with a short chiff of
// wind and stands a few cents off the others. The upper manual's vibrato switch is the tremulant. Key velocity does nothing.
#include <sound_engine.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tw::engines
{
namespace
{
    constexpr int kTable = 2048, kMostHarmonics = 8, kRanks = 11, kVoices = 512, kBlock = 64;
    constexpr double kTau = 6.283185307179586;
    // drawbar 0..8 in the order 16, 5 1/3, 8, 4, 2 2/3, 2, 1 3/5, 1 1/3, 1; ranks 9 and 10 are the mixture's upper two
    constexpr float kRatio[kRanks] { 0.5f, 1.5f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 8.0f, 12.0f, 16.0f };

    class PipeEngine final : public SoundEngine
    {
    public:
        explicit PipeEngine (const Setup& setup)
            : principal_ (setup.preset == "pipe_principal"), gain_ (float (std::pow (10.0, setup.trimDb / 20.0)))
        {
            static constexpr float flute[] { 1.0f, 0.10f, 0.05f, 0.012f, 0.008f, 0.0f, 0.0f, 0.0f };
            static constexpr float principal[] { 1.0f, 0.52f, 0.34f, 0.20f, 0.13f, 0.085f, 0.055f, 0.035f };
            const float* h = principal_ ? principal : flute;
            for (int count = 1; count <= kMostHarmonics; ++count)
                for (int i = 0; i <= kTable; ++i)
                {
                    double x = 0;
                    for (int n = 1; n <= count; ++n)
                        x += h[n - 1] * std::sin (kTau * n * i / kTable);
                    table_[size_t (count - 1)][size_t (i)] = float (x);
                }
            for (const auto& [id, value] : setup.controls)
            {
                ids_.push_back (id);
                setControl (int (ids_.size()) - 1, value);
            }
            swell_ = swellTarget_;
        }

        double rateFor (double host) const override { return host; }
        void prepare (double rate) override
        {
            rate_ = rate;
            voices_ = {};
        }

        void noteOn (int channel, int note, int) override
        {
            const int manual = channel == 2 ? 1 : channel == 3 ? 2 : 0;
            if (manual == 2 ? note < 24 || note >= 56 : note < 36 || note >= 97)
                return;
            release (manual, note);
            if (manual == 2)
            {
                start (manual, note, 2, 0.5f); // pedals: 16' and 8'
                start (manual, note, 9, 1.0f);
                if (principal_)
                    start (manual, note, 9, 2.0f); // and a 4' with the 8', so that the line is heard
            }
            else
                for (int rank = 0; rank < (principal_ ? kRanks : 9); ++rank)
                    start (manual, note, rank, kRatio[rank]);
        }
        void noteOff (int channel, int note) override { release (channel == 2 ? 1 : channel == 3 ? 2 : 0, note); }
        void controller (int, int) override {}
        void allNotesOff() override
        {
            for (auto& v : voices_)
                v.held = false;
        }
        void setControl (int index, float value) override
        {
            static const char* const stops[] { "16", "513", "8", "4", "223", "2", "135", "113", "1" };
            static const char* const manuals[] { "upper_", "lower_" };
            const auto& id = ids_[size_t (index)];
            const float level = value < 0.5f ? 0.0f : std::pow (10.0f, (value - 8.0f) * 3.0f / 20.0f);
            for (int m = 0; m < 2; ++m)
                for (int s = 0; s < 9; ++s)
                    if (id == std::string (manuals[m]) + stops[s])
                        stop_[size_t (m)][size_t (s)] = level;
            if (id == "pedal_16")
                stop_[2][2] = level;
            else if (id == "pedal_8")
                stop_[2][9] = level;
            else if (id == "swell")
                swellTarget_ = std::max (0.0001f * value * value, 0.01f);
            else if (id == "vibrato_upper")
                tremulant_ = value > 0.5f;
        }

        void process (float* left, float* right, int frames) override
        {
            while (frames > 0)
            {
                const int n = std::min (frames, kBlock);
                block (left, right, n);
                left += n;
                right += n;
                frames -= n;
            }
        }

        int activeKeys() const override
        {
            int keys = 0;
            for (const auto& v : voices_)
                keys += v.held && v.rank == 2;
            return keys;
        }
        int lowestKey() const override { return 24; }
        int highestKey() const override { return 96; }

    private:
        struct Voice
        {
            bool on = false, held = false;
            int manual = 0, note = 0, rank = 0, harmonics = 1;
            float level = 0, speak = 0, phase = 0, step = 0, left = 0, right = 0;
            float chiff = 0, low = 0, band = 0, tune = 0; // the wind's noise at the start, filtered at the second overtone
            uint32_t noise = 1;
        };

        void start (int manual, int note, int rank, float ratio)
        {
            Voice* free = nullptr;
            for (auto& v : voices_)
                if (!v.on)
                {
                    free = &v;
                    break;
                }
            if (free == nullptr)
                return;
            // the same pipe always has the same small error and the same place
            uint32_t h = uint32_t (manual * 4096 + rank * 128 + note) * 2654435761u;
            const float cents = (float ((h >> 8) & 1023) / 1023.0f - 0.5f) * 5.0f;
            double f = 440.0 * std::pow (2.0, (note - 69 + cents * 0.01) / 12.0) * ratio;
            while (f > 8400.0) // a rank that runs out of small pipes breaks back an octave
                f *= 0.5;
            *free = {};
            free->on = free->held = true;
            free->manual = manual;
            free->note = note;
            free->rank = rank;
            free->harmonics = std::clamp (int (0.45 * rate_ / f), 1, kMostHarmonics);
            free->step = float (f / rate_);
            free->phase = float (h % 997) / 997.0f;
            const float side = note % 2 == 0 ? -1.0f : 1.0f; // the two sides of the chest, narrower toward the middle
            const float pan = side * std::clamp (0.55f - float (note - 36) * 0.008f, 0.1f, 0.55f);
            free->left = std::sqrt (0.5f * (1.0f - pan));
            free->right = std::sqrt (0.5f * (1.0f + pan));
            free->chiff = 1.0f;
            free->tune = float (std::min (0.9, kTau * std::min (f * 2.5, 0.2 * rate_) / rate_));
            free->noise = h | 1u;
        }

        void release (int manual, int note)
        {
            for (auto& v : voices_)
                if (v.on && v.manual == manual && v.note == note)
                    v.held = false;
        }

        void block (float* left, float* right, int n)
        {
            std::fill_n (left, n, 0.0f);
            std::fill_n (right, n, 0.0f);
            const float dt = float (n / rate_);
            swell_ += (swellTarget_ - swell_) * std::min (1.0f, dt / 0.02f);
            tremble_ += dt * 5.8f;
            tremble_ -= std::floor (tremble_);
            depth_ += ((tremulant_ ? 1.0f : 0.0f) - depth_) * std::min (1.0f, dt / 0.3f);
            const float wave = std::sin (float (kTau) * tremble_) * depth_;
            const float bend = 1.0f + 0.0035f * wave, swing = 1.0f + 0.12f * wave;
            for (auto& v : voices_)
            {
                if (!v.on)
                    continue;
                const double f = v.step * rate_;
                const float attack = float (std::clamp (6.0 / f, 0.012, 0.09)); // seconds: a big pipe is slow to speak
                const float target = v.held ? 1.0f : 0.0f;
                const float next = v.speak + (target - v.speak) * (1.0f - std::exp (-dt / (v.held ? attack : 0.05f)));
                // the manuals' ranks above the ninth are the mixture, on the 1' drawbar; the pedal's tenth slot is its 8'
                const float stop = v.manual == 2 ? stop_[2][size_t (v.rank)] : v.rank < 9 ? stop_[size_t (v.manual)][size_t (v.rank)] : 0.7f * stop_[size_t (v.manual)][8];
                // big pipes are louder than small ones, and the principal's overtones carry further than the flute's
                const float voicing = std::pow (std::clamp (float (500.0 / f), 0.12f, 2.5f), 0.25f) * (principal_ ? 0.040f : 0.055f);
                const float want = stop * voicing * (v.manual == 0 ? swing : 1.0f);
                float amp = v.speak * v.level;
                const float change = (next * want - amp) / float (n);
                v.speak = next;
                v.level = want;
                if (!v.held && next < 1e-3f)
                {
                    v.on = false;
                    continue;
                }
                const auto& table = table_[size_t (v.harmonics - 1)];
                const float step = v.step * (v.manual == 0 ? bend : 1.0f);
                const float fade = std::exp (-float (1.0 / rate_) / (attack * 0.8f));
                const bool noisy = v.chiff > 0.002f && v.held;
                for (int i = 0; i < n; ++i)
                {
                    amp += change;
                    const float at = v.phase * kTable;
                    const int k = int (at);
                    float x = table[size_t (k)] + (at - float (k)) * (table[size_t (k + 1)] - table[size_t (k)]);
                    x *= amp;
                    if (noisy)
                    {
                        v.noise ^= v.noise << 13;
                        v.noise ^= v.noise >> 17;
                        v.noise ^= v.noise << 5;
                        const float white = float (int32_t (v.noise)) * (1.0f / 2147483648.0f);
                        v.low += v.tune * v.band;
                        v.band += v.tune * (white - v.low - 0.25f * v.band);
                        x += v.band * v.chiff * want * (principal_ ? 0.10f : 0.16f);
                        v.chiff *= fade;
                    }
                    left[i] += x * v.left;
                    right[i] += x * v.right;
                    v.phase += step;
                    v.phase -= float (int (v.phase));
                }
            }
            for (int i = 0; i < n; ++i)
            {
                left[i] *= gain_ * swell_;
                right[i] *= gain_ * swell_;
            }
        }

        const bool principal_;
        float gain_;
        double rate_ = 48000.0;
        std::array<std::array<float, kTable + 1>, kMostHarmonics> table_ {};
        std::array<std::array<float, 10>, 3> stop_ {};
        std::array<Voice, kVoices> voices_ {};
        std::vector<std::string> ids_;
        float swell_ = 1.0f, swellTarget_ = 1.0f, tremble_ = 0.0f, depth_ = 0.0f;
        bool tremulant_ = false;
    };
} // namespace

std::unique_ptr<SoundEngine> createPipeEngine (const Setup& setup) { return std::make_unique<PipeEngine> (setup); }
} // namespace tw::engines
