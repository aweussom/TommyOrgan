// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../../common/tests/TestHelpers.h"

using namespace tommy_test;

namespace
{
void clearDrawbars (PluginProcessor& p)
{
    for (const auto& c : tw::product().controls)
        if (c.kind == tw::ControlKind::Drawbar)
            setParam (p, c.id, 0.0f);
}

double dB (double x) { return 20.0 * std::log10 (x + 1e-12); }

// the strongest rate of the loudness swing between lo and hi Hz: the horn's
double swingRate (const Audio& a, double rate, double lo, double hi)
{
    std::vector<float> envelope;
    const int hop = 240;
    for (size_t i = 0; i + hop <= a.left.size(); i += hop)
    {
        double e = 0.0;
        for (int k = 0; k < hop; ++k)
            e += double (a.left[i + size_t (k)]) * a.left[i + size_t (k)];
        envelope.push_back (float (std::sqrt (e / hop)));
    }
    double mean = 0.0;
    for (float e : envelope)
        mean += e / double (envelope.size());
    for (float& e : envelope)
        e -= float (mean);
    double best = 0.0, at = 0.0;
    for (double hz = lo; hz <= hi; hz += 0.05)
        if (const double v = goertzel (envelope, rate / hop, hz); v > best)
        {
            best = v;
            at = hz;
        }
    return at;
}
} // namespace

TEST_CASE ("Each drawbar sounds its footage, on its own manual", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    setParam (plugin, "rotary_on", 0.0f);
    setParam (plugin, "vibrato_upper", 0.0f);
    struct Stop
    {
        const char* id;
        int channel, note;
        double hz;
    };
    // the A above middle C on 8' is 440 Hz; the pedals' A (33) on 8' is 110 Hz
    for (const auto& s : { Stop { "upper_16", 1, 69, 220.0 }, Stop { "upper_513", 1, 69, 659.3 }, Stop { "upper_8", 1, 69, 440.0 }, Stop { "upper_4", 1, 69, 880.0 },
             Stop { "upper_223", 1, 69, 1318.5 }, Stop { "upper_2", 1, 69, 1760.0 }, Stop { "upper_135", 1, 69, 2217.5 }, Stop { "upper_113", 1, 69, 2637.0 },
             Stop { "upper_1", 1, 69, 3520.0 }, Stop { "lower_16", 2, 69, 220.0 }, Stop { "lower_8", 2, 69, 440.0 }, Stop { "lower_1", 2, 69, 3520.0 },
             Stop { "pedal_16", 3, 33, 55.0 }, Stop { "pedal_8", 3, 33, 110.0 } })
    {
        INFO (s.id);
        clearDrawbars (plugin);
        setParam (plugin, s.id, 8.0f);
        render (plugin, 0.2, {});
        const auto a = render (plugin, 1.0, { { 0.0, juce::MidiMessage::noteOn (s.channel, s.note, juce::uint8 (100)) } });
        render (plugin, 0.3, { { 0.0, juce::MidiMessage::noteOff (s.channel, s.note) } });
        double best = 0.0, at = 0.0;
        for (double hz = s.hz * 0.97; hz <= s.hz * 1.03; hz += s.hz * 0.0005)
            if (const double v = goertzel (a.left, 48000.0, hz); v > best)
            {
                best = v;
                at = hz;
            }
        CHECK (std::abs (1200.0 * std::log2 (at / s.hz)) < 6.0); // the gears are not quite equal temperament
        CHECK (best > 0.7 * std::sqrt (2.0) * a.rms);             // nearly all of the sound is that one wheel

        // another manual has its own drawbars: silent
        const int other = s.channel == 1 ? 2 : 1;
        const auto b = render (plugin, 0.3, { { 0.0, juce::MidiMessage::noteOn (other, 60, juce::uint8 (100)) } });
        render (plugin, 0.3, { { 0.0, juce::MidiMessage::noteOff (other, 60) } });
        CHECK (b.rms < 0.05 * a.rms);
    }
}

TEST_CASE ("The same note on two manuals: releasing one leaves the other", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    render (plugin, 0.5, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) }, { 0.0, juce::MidiMessage::noteOn (2, 60, juce::uint8 (100)) } });
    CHECK (render (plugin, 0.5, { { 0.0, juce::MidiMessage::noteOff (1, 60) } }).rms > 0.01);
    render (plugin, 0.5, { { 0.0, juce::MidiMessage::noteOff (2, 60) } });
    CHECK (render (plugin, 0.2, {}).rms < 1e-3);
}

TEST_CASE ("CC1 switches the rotary speaker and the control follows", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    clearDrawbars (plugin);
    setParam (plugin, "upper_4", 8.0f);
    setParam (plugin, "vibrato_upper", 0.0f); // it swings at 7 Hz itself
    const auto* speed = plugin.state().getRawParameterValue ("rotary_speed");
    auto turn = [&] (int value) {
        render (plugin, 8.0, { { 0.0, juce::MidiMessage::controllerEvent (1, 1, value) } }); // no message thread meanwhile: an offline render
        return swingRate (render (plugin, 6.0, {}), 48000.0, 0.4, 9.0);
    };
    render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 72, juce::uint8 (100)) } });
    const double slow = turn (0), fast = turn (127);
    WARN ("loudness swings at " << slow << " Hz slow, " << fast << " Hz fast");
    CHECK (slow < 2.0);
    CHECK (fast > 5.0);
    plugin.dispatchMidi();
    CHECK (speed->load() == 1.0f);
    const double again = turn (0);
    CHECK (again < 2.0);
    plugin.dispatchMidi();
    CHECK (speed->load() == 0.0f);
}

TEST_CASE ("CC11 is the swell", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    const auto loud = render (plugin, 1.0, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
    render (plugin, 0.3, { { 0.0, juce::MidiMessage::controllerEvent (1, 11, 64) } });
    const auto half = render (plugin, 1.0, {});
    render (plugin, 0.3, { { 0.0, juce::MidiMessage::controllerEvent (1, 11, 0) } });
    const auto closed = render (plugin, 1.0, {});
    WARN ("swell 64: " << dB (half.rms) - dB (loud.rms) << " dB, 0: " << dB (closed.rms) - dB (loud.rms) << " dB");
    CHECK (half.rms < 0.4 * loud.rms);
    CHECK (closed.rms < 0.03 * loud.rms);
}

TEST_CASE ("Percussion strikes once and dies away, the next legato note has none", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    clearDrawbars (plugin);
    setParam (plugin, "rotary_on", 0.0f);
    setParam (plugin, "vibrato_upper", 0.0f);
    setParam (plugin, "percussion_on", 1.0f);
    setParam (plugin, "percussion_volume", 0.0f);
    render (plugin, 0.1, {});
    const auto first = render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
    render (plugin, 1.5, {});
    const auto later = render (plugin, 0.1, {});
    const auto legato = render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 64, juce::uint8 (100)) } });
    CHECK (first.rms > 0.003);
    CHECK (later.rms < 0.1 * first.rms);
    CHECK (legato.rms < 0.2 * first.rms);
}

TEST_CASE ("With the trigger on Each, the next legato note strikes the percussion too", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    clearDrawbars (plugin);
    setParam (plugin, "rotary_on", 0.0f);
    setParam (plugin, "vibrato_upper", 0.0f);
    setParam (plugin, "percussion_on", 1.0f);
    setParam (plugin, "percussion_volume", 0.0f);
    setParam (plugin, "percussion_trigger", 1.0f);
    render (plugin, 0.1, {});
    const auto first = render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 60, juce::uint8 (100)) } });
    render (plugin, 1.5, {});
    const auto later = render (plugin, 0.1, {});
    const auto legato = render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 64, juce::uint8 (100)) } });
    CHECK (first.rms > 0.003);
    CHECK (later.rms < 0.1 * first.rms);
    CHECK (legato.rms > 0.7 * first.rms); // two keys now sound it: at least as strong as the first strike, less what the first has lost
    // and back on First it is the instrument again
    setParam (plugin, "percussion_trigger", 0.0f);
    render (plugin, 1.5, {});
    const auto third = render (plugin, 0.1, { { 0.0, juce::MidiMessage::noteOn (1, 67, juce::uint8 (100)) } });
    CHECK (third.rms < 0.2 * first.rms);
}

TEST_CASE ("Levels of the registrations and of the overdrive", "[.levels]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    auto chord = [&] (std::initializer_list<int> notes) {
        std::vector<Event> on, off;
        for (int n : notes)
        {
            on.push_back ({ 0.0, juce::MidiMessage::noteOn (1, n, juce::uint8 (100)) });
            off.push_back ({ 0.0, juce::MidiMessage::noteOff (1, n) });
        }
        render (plugin, 0.3, on);
        const auto a = render (plugin, 1.5, {});
        render (plugin, 0.5, off);
        return a;
    };
    for (const float amount : { -1.0f, 0.0f, 25.0f, 45.0f, 62.0f, 80.0f, 100.0f })
    {
        setParam (plugin, "drive_on", amount < 0.0f ? 0.0f : 1.0f);
        setParam (plugin, "drive_amount", std::max (0.0f, amount));
        render (plugin, 0.3, {});
        const auto one = chord ({ 60 }), four = chord ({ 60, 64, 67, 70 });
        WARN ("drive " << amount << ": one key " << dB (one.rms) << " dB, four " << dB (four.rms) << " dB, peak " << dB (four.peak));
    }
    setParam (plugin, "drive_amount", 45.0f);
    for (int k = 0; k <= 8; ++k)
    {
        setParam (plugin, "drive_character", 12.5f * float (k));
        render (plugin, 0.3, {});
        WARN ("character " << 12.5 * k << ": four keys " << dB (chord ({ 60, 64, 67, 70 }).rms) << " dB");
    }
    setParam (plugin, "drive_character", 0.0f);
    const auto names = plugin.presets().factoryNames();
    for (int k = 0; k < names.size(); ++k)
    {
        render (plugin, 0.02, { { 0.0, juce::MidiMessage::programChange (1, k) } });
        plugin.dispatchMidi();
        REQUIRE (waitForInstrument (plugin));
        render (plugin, 0.3, {});
        const auto four = chord ({ 60, 64, 67, 70 });
        WARN (names[k] << ": " << dB (four.rms) << " dB, peak " << dB (four.peak));
    }
}

TEST_CASE ("The combo organs have overtones of their own, the tonewheels do not", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    auto overtones = [&] (const char* id) {
        setParam (plugin, tw::ids::instrument, float (tw::instrumentIndex (id)));
        REQUIRE (waitForInstrument (plugin));
        clearDrawbars (plugin);
        setParam (plugin, "rotary_on", 0.0f);
        setParam (plugin, "vibrato_upper", 0.0f);
        setParam (plugin, "upper_8", 8.0f);
        render (plugin, 0.5, {});
        render (plugin, 0.3, { { 0.0, juce::MidiMessage::noteOn (1, 57, juce::uint8 (100)) } });
        const auto a = render (plugin, 1.0, {});
        render (plugin, 0.5, { { 0.0, juce::MidiMessage::noteOff (1, 57) } });
        std::array<double, 4> h {};
        for (int n = 1; n <= 4; ++n)
            h[size_t (n - 1)] = dB (goertzel (a.left, 48000.0, 220.0 * n));
        WARN (id << ": " << dB (a.rms) << " dB rms; 2nd " << h[1] - h[0] << ", 3rd " << h[2] - h[0] << ", 4th " << h[3] - h[0] << " dB against the fundamental");
        return h;
    };
    const auto wheel = overtones ("restored"), vox = overtones ("combo_vox"), farfisa = overtones ("combo_farfisa"), theatre = overtones ("theatre");
    CHECK (wheel[2] - wheel[0] < -30.0);
    CHECK (std::abs (vox[2] - vox[0] + 10.5) < 2.0); // 0.30
    CHECK (vox[1] - vox[0] < -20.0);
    CHECK (std::abs (farfisa[1] - farfisa[0] + 6.0) < 2.0); // 0.50
    CHECK (theatre[2] - theatre[0] < -18.0);
}

TEST_CASE ("The church organ: every preset sounds, stays in range and falls silent after the keys", "[organ][pipe]")
{
    for (int number = 23; number <= 27; ++number)
    {
        PluginProcessor p;
        start (p, 48000.0);
        p.presets().loadFactory (number);
        REQUIRE (waitForInstrument (p));
        setParam (p, "reverb_on", 0.0f);
        render (p, 0.3, {});
        std::vector<Event> events;
        for (const int note : { 48, 60, 64, 67 })
            events.push_back ({ 0.0, juce::MidiMessage::noteOn (1, note, juce::uint8 (90)) });
        const auto held = render (p, 1.0, events);
        float peak = 0;
        for (const float x : held.left)
            peak = std::max (peak, std::abs (x));
        INFO ("preset " << number << ", peak " << peak);
        WARN ("preset " << number << " peak " << juce::Decibels::gainToDecibels (peak) << " dB");
        CHECK (peak > 0.03f);
        CHECK (peak < 0.9f);
        std::vector<Event> off;
        for (const int note : { 48, 60, 64, 67 })
            off.push_back ({ 0.0, juce::MidiMessage::noteOff (1, note) });
        render (p, 1.0, off);
        const auto after = render (p, 0.2, {});
        for (const float x : after.left)
            REQUIRE (std::abs (x) < 0.001f);
    }
}

TEST_CASE ("The models of the rotary speaker: equally loud, changed without a click, switched off it is dry", "[organ]")
{
    PluginProcessor plugin;
    start (plugin, 48000.0);
    REQUIRE (waitForInstrument (plugin));
    clearDrawbars (plugin);
    setParam (plugin, "upper_8", 8.0f);
    setParam (plugin, "vibrato_upper", 0.0f);
    render (plugin, 0.5, {});
    std::vector<Event> chord;
    for (const int n : { 60, 64, 67 })
        chord.push_back ({ 0.0, juce::MidiMessage::noteOn (1, n, juce::uint8 (100)) });
    render (plugin, 2.0, chord);
    auto bend = [] (const Audio& a) {
        double m = 0;
        for (size_t i = 2; i < a.left.size(); ++i)
            m = std::max (m, std::abs (double (a.left[i]) - 2 * a.left[i - 1] + a.left[i - 2]));
        return m;
    };
    const auto first = render (plugin, 3.0, {});
    double most = bend (first);
    for (const auto& [id, v] : std::vector<std::pair<const char*, float>> { { "rotary_model", 1.0f }, { "rotary_model", 2.0f }, { "rotary_amp", 0.0f }, { "rotary_model", 0.0f }, { "rotary_on", 0.0f } })
    {
        setParam (plugin, id, v);
        const auto change = render (plugin, 0.3, {}), after = render (plugin, 3.0, {});
        WARN (id << " " << v << ": " << dB (after.rms) - dB (first.rms) << " dB; bend " << bend (change) << ", steady " << bend (after) << ", before " << most);
        CHECK (std::abs (dB (after.rms) - dB (first.rms)) < 4.0);
        CHECK (bend (change) < 2.0 * std::max (most, bend (after)));
        most = bend (after);
    }
    const auto dry = render (plugin, 0.5, {});
    for (size_t i = 0; i < dry.left.size(); i += 97)
        CHECK (dry.left[i] == dry.right[i]);
}
