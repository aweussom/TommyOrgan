// SPDX-License-Identifier: AGPL-3.0-or-later
// Product.cpp - TommyOrgan: a tonewheel organ with vibrato, percussion, overdrive and a rotary speaker
#include <Parameters.h>

namespace tw::engines
{
std::unique_ptr<SoundEngine> createOrganEngine (const Setup& setup, std::string* error);
} // namespace tw::engines

namespace tw
{
namespace
{
std::unique_ptr<engines::SoundEngine> create (int, const engines::Setup& setup, std::string* error) { return engines::createOrganEngine (setup, error); }

// the caps as on the instrument: brown, white, black
constexpr unsigned kBrown = 0xff7a4a2a, kWhite = 0xfffbfaf6, kBlack = 0xff26262b;

Control drawbar (const char* id, const char* name, const char* label, unsigned colour, float def)
{
    return { id, name, label, "Drawbar, 0 to 8: pull it down for more of this footage.", ControlKind::Drawbar, 0, 8, def, "", 0, {}, true, colour };
}
Control knob (const char* id, const char* name, const char* label, const char* help, float lo, float hi, float def, const char* unit, int decimals = 0)
{
    return { id, name, label, help, ControlKind::Number, lo, hi, def, unit, decimals, {}, true };
}
Control choice (const char* id, const char* name, const char* label, const char* help, std::vector<const char*> choices, float def)
{
    return { id, name, label, help, ControlKind::Choice, 0, float (choices.size() - 1), def, "", 0, choices, true };
}
Control toggle (const char* id, const char* name, const char* label, const char* help, bool def)
{
    return { id, name, label, help, ControlKind::Toggle, 0, 1, def ? 1.0f : 0.0f, "", 0, {}, true };
}

std::vector<Control> controls()
{
    return {
        drawbar ("upper_16", "Upper 16'", "16", kBrown, 8), drawbar ("upper_513", "Upper 5 1/3'", "5\xe2\x85\x93", kBrown, 8),
        drawbar ("upper_8", "Upper 8'", "8", kWhite, 8), drawbar ("upper_4", "Upper 4'", "4", kWhite, 0),
        drawbar ("upper_223", "Upper 2 2/3'", "2\xe2\x85\x94", kBlack, 0), drawbar ("upper_2", "Upper 2'", "2", kWhite, 0),
        drawbar ("upper_135", "Upper 1 3/5'", "1\xe2\x85\x97", kBlack, 0), drawbar ("upper_113", "Upper 1 1/3'", "1\xe2\x85\x93", kBlack, 0),
        drawbar ("upper_1", "Upper 1'", "1", kWhite, 0),
        drawbar ("lower_16", "Lower 16'", "16", kBrown, 0), drawbar ("lower_513", "Lower 5 1/3'", "5\xe2\x85\x93", kBrown, 0),
        drawbar ("lower_8", "Lower 8'", "8", kWhite, 8), drawbar ("lower_4", "Lower 4'", "4", kWhite, 6),
        drawbar ("lower_223", "Lower 2 2/3'", "2\xe2\x85\x94", kBlack, 0), drawbar ("lower_2", "Lower 2'", "2", kWhite, 0),
        drawbar ("lower_135", "Lower 1 3/5'", "1\xe2\x85\x97", kBlack, 0), drawbar ("lower_113", "Lower 1 1/3'", "1\xe2\x85\x93", kBlack, 0),
        drawbar ("lower_1", "Lower 1'", "1", kWhite, 0),
        drawbar ("pedal_16", "Pedal 16'", "16", kBrown, 8), drawbar ("pedal_8", "Pedal 8'", "8", kWhite, 5),
        toggle ("percussion_on", "Percussion", "Percussion", "Percussion on or off: upper manual only, and the 1' drawbar goes silent, as on the instrument.", false),
        choice ("percussion_harmonic", "Percussion Harmonic", "Harmonic", "Which overtone the percussion strikes.", { "2nd", "3rd" }, 1),
        choice ("percussion_decay", "Percussion Decay", "Decay", "How fast the percussion dies away.", { "Fast", "Slow" }, 0),
        choice ("percussion_volume", "Percussion Volume", "Volume", "Level of the percussion; Normal also takes the drawbars down a little.", { "Normal", "Soft" }, 1),
        toggle ("vibrato_upper", "Vibrato Upper", "Upper", "The vibrato scanner for the upper manual.", true),
        toggle ("vibrato_lower", "Vibrato Lower", "Lower", "The vibrato scanner for the lower manual.", false),
        choice ("vibrato_mode", "Vibrato Mode", "Mode", "V1 to V3 is vibrato, C1 to C3 chorus: the same with the direct sound mixed in.", { "V1", "C1", "V2", "C2", "V3", "C3" }, 5),
        knob ("key_click", "Key Click", "Click", "The noise of the key contacts: higher is more worn.", 0, 100, 50, "%"),
        toggle ("drive_on", "Overdrive", "Overdrive", "The valve amplifier's overdrive on or off.", false),
        knob ("drive_amount", "Overdrive Amount", "Amount", "How hard the organ drives the valve amplifier.", 0, 100, 45, "%"),
        knob ("drive_character", "Overdrive Character", "Character", "Where the bass goes: 0 % is full after the overdrive, the middle is thin and hard, 100 % drives the bass too.", 0, 100, 0, "%"),
        toggle ("rotary_on", "Rotary Speaker", "Rotary", "The rotary speaker on or off.", true),
        choice ("rotary_speed", "Rotary Speed", "Speed", "Slow, fast or stopped. CC1 switches it: below 64 slow, from 64 fast.", { "Slow", "Fast", "Stop" }, 0),
        knob ("rotary_horn", "Rotary Horn", "Horn", "Level of the treble horn against the bass drum.", -12, 6, 0, "dB", 1),
        knob ("rotary_leak", "Rotary Direct", "Direct", "How much of the sound leaves the cabinet without passing the rotors.", 0, 60, 15, "%"),
        knob ("swell", "Swell", "Swell", "The swell pedal. CC11 moves it.", 0, 100, 100, "%"),
        choice ("rotary_model", "Rotary Model", "Model", "Which rotary speaker: LazyWheel has a tight bass, setBfree all of it, Calf is milder.", { "LazyWheel", "setBfree", "Calf" }, 0),
        toggle ("rotary_amp", "Rotary Amp", "Amp", "The cabinet's own valve amplifier, after the overdrive.", true),
        knob ("rotary_drive", "Rotary Amp Drive", "Amp Drive", "How hard the cabinet's valve amplifier is driven. The loudness stays.", 0, 100, 50, "%"),
        knob ("rotary_up", "Rotary Speed Up Time", "Speed Up", "How long the rotors take to a faster speed, against the cabinet's own. The horn is always quicker than the drum.", 25, 400, 100, "%"),
        knob ("rotary_down", "Rotary Slow Down Time", "Slow Down", "How long the rotors take to a slower speed or to a stop, against the cabinet's own.", 25, 400, 100, "%"),
        // 2026-12-25, new ones go here at the end: arranger keyboards strike the percussion on every note, and so can newer organs
        choice ("percussion_trigger", "Percussion Trigger", "Trigger", "First: only the first note of a bound run strikes the percussion, as on the instrument. Each: every new note strikes it, and notes still held sound it again.", { "First", "Each" }, 0),
    };
}

// a registration: the drawbars as organists write them, then what else differs from the defaults
FactoryPreset registration (const char* name, const char* upper, const char* lower, int pedal16, int pedal8,
    std::vector<std::pair<const char*, float>> more = {}, const char* instrument = "tonewheel")
{
    static const char* const ids[] { "upper_16", "upper_513", "upper_8", "upper_4", "upper_223", "upper_2", "upper_135", "upper_113", "upper_1",
        "lower_16", "lower_513", "lower_8", "lower_4", "lower_223", "lower_2", "lower_135", "lower_113", "lower_1" };
    FactoryPreset p { name, instrument, {} };
    for (int i = 0; i < 9; ++i)
        p.values.emplace_back (ids[i], float (upper[i] - '0'));
    for (int i = 0; i < 9; ++i)
        p.values.emplace_back (ids[9 + i], float (lower[i] - '0'));
    p.values.emplace_back ("pedal_16", float (pedal16));
    p.values.emplace_back ("pedal_8", float (pedal8));
    p.values.insert (p.values.end(), more.begin(), more.end());
    return p;
}

std::vector<FactoryPreset> presets()
{
    constexpr float on = 1, fast = 1, third = 1, second = 0, soft = 1, normal = 0, c3 = 5, v3 = 4, v2 = 2, c1 = 1, full = 1; // full: setBfree's rotors, with all of the bass
    return {
        registration ("Ballad", "888000000", "008600000", 8, 5, { { "vibrato_mode", c3 }, { "vibrato_upper", on } }),
        registration ("Jazz Trio", "888000000", "008800000", 8, 4, { { "percussion_on", on }, { "percussion_harmonic", third }, { "percussion_volume", soft }, { "vibrato_upper", on }, { "vibrato_mode", c3 } }),
        registration ("Jazz Comping", "838000000", "848000000", 8, 3, { { "vibrato_upper", 0 }, { "percussion_on", on }, { "percussion_harmonic", second } }),
        registration ("Gospel Shout", "888888888", "888800000", 8, 8, { { ids::volume, 4 }, { "rotary_drive", 75 }, { "vibrato_upper", 0 }, { "rotary_speed", fast }, { "drive_on", on }, { "drive_amount", 35 } }),
        registration ("Gospel Soft", "808000008", "008400000", 8, 3, { { "rotary_drive", 35 }, { "vibrato_upper", on }, { "vibrato_mode", c3 } }),
        registration ("Rock", "888600000", "868600000", 8, 6, { { "rotary_drive", 70 }, { "vibrato_upper", 0 }, { "drive_on", on }, { "drive_amount", 60 } }),
        registration ("Rock Full", "888888888", "888888000", 8, 8, { { ids::volume, 3.5f }, { "rotary_drive", 75 }, { "vibrato_upper", 0 }, { "rotary_speed", fast }, { "drive_on", on }, { "drive_amount", 70 } }, "worn"),
        registration ("Pop Pad", "006800400", "006600000", 6, 3, { { "rotary_drive", 35 }, { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", c1 } }, "restored"),
        registration ("Reggae Bubble", "888000000", "888000000", 8, 0, { { "vibrato_upper", 0 }, { "percussion_on", on }, { "percussion_harmonic", second }, { "percussion_volume", normal }, { "key_click", 80 } }),
        registration ("Soul", "888800000", "008800000", 8, 5, { { "rotary_drive", 60 }, { "vibrato_upper", 0 }, { "drive_on", on }, { "drive_amount", 25 } }),
        registration ("Theatre", "808808008", "006604000", 8, 5, { { "rotary_model", full }, { "rotary_amp", 0 }, { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v3 } }, "restored"),
        registration ("Church, no rotor", "006876540", "004543220", 8, 6, { { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "key_click", 10 }, { "reverb_on", on }, { "reverb_mix", 35 } }, "restored"),
        // 2026-12-17: after the organ voices the arranger styles use most; the drawbars are our reading of the names, not measured
        registration ("All Bars Out", "888888888", "888888888", 8, 8, { { ids::volume, 2 }, { "vibrato_upper", 0 } }),
        registration ("Whiter Bars", "688600000", "668600000", 8, 5, { { "vibrato_upper", 0 }, { "percussion_on", on }, { "percussion_harmonic", second }, { "percussion_volume", soft } }),
        registration ("Curved Bars", "886545688", "886540000", 8, 5, { { "vibrato_upper", 0 } }),
        registration ("Jazz Percussion", "888000000", "808000000", 8, 4, { { "vibrato_upper", 0 }, { "percussion_on", on }, { "percussion_harmonic", third } }),
        // 2026-12-17: combo and theatre organs; our own registrations, not fitted to recordings
        registration ("Combo Vox", "808806000", "008800000", 8, 5, { { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "key_click", 20 } }, "combo_vox"), // 16
        registration ("Combo Vox Vibrato", "808806000", "008800000", 8, 5, { { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v2 }, { "rotary_on", 0 }, { "key_click", 20 } }, "combo_vox"),
        registration ("Combo Farfisa", "608800000", "008600000", 8, 6, { { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v2 }, { "rotary_on", 0 }, { "key_click", 20 } }, "combo_farfisa"),
        registration ("Organ A Go Go", "008806000", "008800000", 8, 6, { { "vibrato_upper", on }, { "vibrato_mode", v2 }, { "rotary_on", 0 }, { "key_click", 25 }, { "drive_on", on }, { "drive_amount", 30 } }, "combo_farfisa"),
        registration ("Theatre Tibia", "608600000", "008400000", 8, 4, { { "rotary_model", full }, { "rotary_amp", 0 }, { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v3 }, { "rotary_speed", fast }, { "key_click", 0 }, { "reverb_on", on }, { "reverb_mix", 25 } }, "theatre"),
        registration ("Theatre Full", "808806406", "008804000", 8, 6, { { "rotary_model", full }, { "rotary_amp", 0 }, { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v3 }, { "rotary_speed", fast }, { "key_click", 0 }, { "reverb_on", on }, { "reverb_mix", 25 } }, "theatre"),
        registration ("Theatre Soft", "004600000", "006400000", 6, 2, { { "rotary_model", full }, { "rotary_amp", 0 }, { ids::volume, 4 }, { "vibrato_upper", on }, { "vibrato_lower", on }, { "vibrato_mode", v3 }, { "rotary_speed", fast }, { "key_click", 0 }, { "reverb_on", on }, { "reverb_mix", 30 } }, "theatre"),
        // 2026-12-27: the church organ, from 23
        registration ("Church Flutes 8 4", "008600000", "008400000", 8, 5, { { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "reverb_on", on }, { "reverb_mix", 40 } }, "pipe_flute"),
        registration ("Church Soft, Tremulant", "008400000", "006000000", 6, 0, { { "vibrato_upper", on }, { "rotary_on", 0 }, { "reverb_on", on }, { "reverb_mix", 45 } }, "pipe_flute"),
        registration ("Church Cornet", "008868600", "008600000", 8, 5, { { ids::volume, -3 }, { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "reverb_on", on }, { "reverb_mix", 40 } }, "pipe_flute"),
        registration ("Church Principals", "008806000", "008600000", 8, 6, { { ids::volume, -2 }, { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "reverb_on", on }, { "reverb_mix", 40 } }, "pipe_principal"),
        registration ("Church Plenum", "808808007", "008806005", 8, 8, { { ids::volume, -6 }, { "vibrato_upper", 0 }, { "rotary_on", 0 }, { "reverb_on", on }, { "reverb_mix", 40 } }, "pipe_principal"),
    };
}
} // namespace

const Product& product()
{
    static const Product p {
        "TommyTone", "TOMMYORGAN", "TONEWHEEL ORGAN", "91 wheels. Two rotors.",
        "A tonewheel organ with vibrato, percussion, overdrive and a rotary speaker. MIDI channel 1 is the upper manual, 2 the lower, "
        "3 the pedals; CC1 switches the rotary speaker, CC11 is the swell.",
        { "Sound engine: setBfree by Fredrik Kilander, Robin Gareus and Will Panther, with Ken Restivo (GPL-2.0-or-later).",
            "Rotary speaker: setBfree\xe2\x80\x99s as changed by Stephan Schmitt in LazyWheel, with LazyWheel\xe2\x80\x99s amplifier (AGPL-3.0-or-later), and Calf\xe2\x80\x99s (LGPL-2.1-or-later)." },
        { { "setBfree", "https://github.com/pantherb/setBfree" } },

        "DRAWBARS", "Channel 1 upper, 2 lower, 3 pedals", "Reset drawbars",
        "ORGAN & SPEAKER", "Click a module for its controls",
        false, false,

        { { "TONEWHEEL ORGANS", "TONEWHEEL ORGAN", "Ninety-one wheels, nine contacts under every key.", "MODELLED", "Tone wheels and rotors",
            { { "UPPER MANUAL", { "upper_16", "upper_513", "upper_8", "upper_4", "upper_223", "upper_2", "upper_135", "upper_113", "upper_1" } },
                { "LOWER MANUAL", { "lower_16", "lower_513", "lower_8", "lower_4", "lower_223", "lower_2", "lower_135", "lower_113", "lower_1" } },
                { "PEDALS", { "pedal_16", "pedal_8" } } } },
            { "COMBO ORGANS", "COMBO ORGAN", "Transistor organs of the sixties, in the manner of Vox and Farfisa. Best without the rotary speaker.", "MODELLED", "Oscillators with overtones",
                { { "UPPER MANUAL", { "upper_16", "upper_513", "upper_8", "upper_4", "upper_223", "upper_2", "upper_135", "upper_113", "upper_1" } },
                    { "LOWER MANUAL", { "lower_16", "lower_513", "lower_8", "lower_4", "lower_223", "lower_2", "lower_135", "lower_113", "lower_1" } },
                    { "PEDALS", { "pedal_16", "pedal_8" } } } },
            { "THEATRE ORGAN", "THEATRE ORGAN", "Round flutes in a deep tremulant.", "MODELLED", "Oscillators and rotors",
                { { "UPPER MANUAL", { "upper_16", "upper_513", "upper_8", "upper_4", "upper_223", "upper_2", "upper_135", "upper_113", "upper_1" } },
                    { "LOWER MANUAL", { "lower_16", "lower_513", "lower_8", "lower_4", "lower_223", "lower_2", "lower_135", "lower_113", "lower_1" } },
                    { "PEDALS", { "pedal_16", "pedal_8" } } } },
            { "PIPE ORGAN", "PIPE ORGAN", "A church organ: every stop a rank of pipes. Vibrato Upper is the tremulant.", "MODELLED", "One oscillator per pipe",
                { { "UPPER MANUAL", { "upper_16", "upper_513", "upper_8", "upper_4", "upper_223", "upper_2", "upper_135", "upper_113", "upper_1" } },
                    { "LOWER MANUAL", { "lower_16", "lower_513", "lower_8", "lower_4", "lower_223", "lower_2", "lower_135", "lower_113", "lower_1" } },
                    { "PEDALS", { "pedal_16", "pedal_8" } } } } },
        {
            { 0, "tonewheel", "Tonewheel Organ", -6.0f, 0.0f },
            { 0, "restored", "Restored Organ", -6.0f, 0.0f },
            { 0, "worn", "Worn Organ", -6.0f, 0.0f },
            { 1, "combo_vox", "Combo Organ V", -1.0f, 0.0f },
            { 1, "combo_farfisa", "Combo Organ F", 1.0f, 0.0f },
            { 2, "theatre", "Theatre Organ", -4.0f, 0.0f },
            { 3, "pipe_flute", "Church Flutes", 5.0f, 0.0f },
            { 3, "pipe_principal", "Church Principals", 6.0f, 0.0f },
        },
        controls(),
        {
            { "Percussion", "percussion_harmonic", "Harmonic", "", "percussion_on", false,
                { { "percussion_harmonic", "Harmonic" }, { "percussion_decay", "Decay" }, { "percussion_volume", "Volume" }, { "percussion_trigger", "Trigger" } } },
            { "Vibrato", "vibrato_mode", "Mode", "", nullptr, false,
                { { "vibrato_upper", "Upper" }, { "vibrato_lower", "Lower" }, { "vibrato_mode", "Mode" } } },
            { "Contacts", "key_click", "Click", "", nullptr, false, { { "key_click", "Click" } } },
            { "Overdrive", "drive_amount", "Amount", "", "drive_on", false, { { "drive_amount", "Amount" }, { "drive_character", "Character" } } },
            { "Rotary", "rotary_speed", "Speed", "", "rotary_on", false,
                { { "rotary_model", "Model" }, { "rotary_speed", "Speed" }, { "rotary_up", "Speed Up" }, { "rotary_down", "Slow Down" }, { "rotary_amp", "Amp" }, { "rotary_drive", "Amp Drive" }, { "rotary_horn", "Horn" }, { "rotary_leak", "Direct" } } },
            reverbModule(),
        },
        {
            { "ROTARY", "CC1: slow, fast", "rotary_speed" },
            { "SWELL", "CC11: the swell pedal", "swell" },
            { "VIBRATO", "V vibrato, C chorus", "vibrato_mode" },
            { "MIDI LEARN", "Assign any available CC", nullptr, "Right-click a control" },
            { "MASTER", "Output level", ids::volume },
        },
        presets(),
        { { 1, "rotary_speed", 0.0f, 1.0f }, { 11, "swell", 0.0f, 100.0f } },
        create,
    };
    return p;
}
} // namespace tw
