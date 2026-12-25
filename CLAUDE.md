# TommyOrgan

A tonewheel organ (Hammond B-3 kind) with its effects: vibrato and chorus, overdrive
and a rotary speaker, a fork of setBfree (2026-12-17, from `39a2106`; branch `tommy`, remote
`upstream`). For the JJazzLab fork. The sister project is `../../elpiano/TommyEPiano`.

## Where things are

`C:/devel/aweussom/cplusplus/instruments/`, one folder per instrument (the user, 2026-12-17):
`piano/` (Resonant Grand), `elpiano/`, `organ/` (this folder's parent). Each holds our fork
beside the clones it is read against. JUCE is at `C:/devel/aweussom/cplusplus/JUCE`.

## Direction (the user, 2026-12-17)

This serves the project "make JJazzLab suck a little less" (`C:/devel/aweussom/java/JJazzLab`;
another harness works there). It plays today through MODO Bass and MODO Drum CS and the
UJAM guitars. The instruments are for people who cannot buy anything "proper". The aim
is the least possible hassle for those who use the user's JJazzLab.

**The user's JJazzLab is free and open source, under JJazzLab's own licence (decided
2026-12-17, later the same day).** Where reused instrument code brings a stricter
licence with it (GPL-2, GPL-3, AGPL), that is accepted. An instrument that is its own
plug-in keeps its own licence and does not change JJazzLab's.

**The bar is "good enough", not perfection (the user, 2026-12-17).** What it is for:
backing to practise to, and backing for a new performer's first appearances, with an
acoustic guitar, a piano or a voice. The open modelled instruments that exist are very
likely good enough as they are. So fitting and measuring are done only where the
user's ears find a fault, never to get closer to a reference for its own sake.

**As simple to install as possible (the user, 2026-12-17).** MODO Drum CS and MODO
Bass CS are simple enough and stay; their full versions, with many kits and basses,
are on sale about four times a year for those who want more. Our own instruments must
be no harder: one installer or one folder, no account, no sample download, sound at
once with no setup.

**VST3 only, Windows 11 only (the user, 2026-12-17).** No CLAP, Audio Unit, LV2 or
standalone program, no macOS or Linux build. **What an upstream has beyond that is deleted
in our fork** (the user, later the same day), not just switched off.

The way of working: give the open instruments that exist a careful hand, in our own
forks, with one user interface on them. Pull requests against other people's code are
not a priority: upstream may take from our repositories what it likes (the user, same
day). **So a fork under its upstream's licence (GPL, AGPL) is acceptable, and
writing from scratch to stay MIT is no longer the default.** "The licence wall" below
still says what follows from each choice.

For the organ that means a fork of OpenB3 or setBfree, with the rotary speaker redone
from the papers. setBfree is alive (last commit
2026-11-19); OpenB3's last commit is from 2022-12-30.

## Why

A good organ that need not be bought: IK's B-3X is commercial and cannot be sent along with a free program.

## One look for all our instruments

The user wants, in time, the same user interface on piano, electric piano, organ and
whatever follows (2026-12-17), by forking the others or writing our own. So the shell
and the interface are written once and kept apart from each instrument's sound code.
**Done 2026-12-17: the shared part is `../../common`, GPL-3.0-or-later, with plain drawn JUCE
controls.** Before that it was recommended, not decided, that it be MIT. MIT code may go into a GPL fork
(ToneWerk, OpenB3) as well as into an instrument of our own; GPL code cannot go the
other way.

## Decided (the user, 2026-12-17)

- A fork of an open organ, not written from scratch.
- **Calibrated against the user's licensed IK Hammond B-3X,** sampled if we want.

## Not decided

- ~~Which to fork.~~ setBfree, not OpenB3: `TODONT.md`.
- **Samples of the B-3X are for measuring only** until its licence has been read.
  Giving away recordings of a commercial instrument is a different thing from fitting
  ours to it.

## Working here

- Build, test, MIDI: `README.md`. The shell's rules: `../../common/CLAUDE.md`.
- `engine/src`, `engine/b_whirl`, `engine/b_overdrive` are setBfree's. Our changes are marked
  `TommyOrgan`: prints removed from the overdrive (audio thread), file parsers removed, two setters added (the second, 2026-12-25: the percussion struck by every key).
  `engine/glue.c` stands in for its MIDI, programme and state code.
- **The sample rate is one global of the process,** so the engine always runs at 48 kHz and the
  shell resamples. Do not set it per instance.
- Every control is live: the engine is rebuilt only for another instrument or tuning.
- The overdrive's level tables in `organ_engine.cpp` are measured (tests `[.levels]`). Measure
  again when the preamp changes.

## The licence wall

With a fork, TommyOrgan takes its upstream's licence and may use the neighbours' code
where the licences fit (setBfree's GPL-2.0-or-later goes into GPL-3 or AGPL-3 work).
The rest of this section holds for anything meant to stay MIT, such as the shared user
interface.


All four neighbours are copyleft `[OBSERVED 2026-12-17, their licence files and source
headers]`: setBfree GPL-2.0-or-later, OpenB3 AGPL-3.0, MOrgan GPL-3.0, superOrgan
(CollaB3) GPL-3.0. For code that is to stay MIT:

- **No code and no tables are copied from them.**
- What a Hammond *is* comes from Hammond's own service documents and from the papers:
  gear ratios, wheel count, wiring, drawbar steps. Those are facts about a machine.
  setBfree's tables of them (`gears60ratios`, `wheelPairs`, `terminalStrip`,
  `taperingModel`) are a place to check ours against, not a source to copy.
- Inside MOrgan, the files under `AudioKit/` are MIT according to its README (the file
  headers say only "All rights reserved"): a small organ voice with drawbars, no
  tonewheel model. `mdaLeslie` there is Paul Kellett's; its licence was not checked.

## What the neighbours teach

Read 2026-12-17: the sound-producing code and its comments in each. Not read: user
interfaces, MIDI and configuration parsers, the 230,000 lines of picture data in
setBfree's `b_synth/textures/`.

| Repo | What it is | Read this |
|---|---|---|
| `setBfree` | The reference. C, 2003 to now. Organ, vibrato, overdrive, rotary speaker, reverb, each also a plug-in of its own (LV2) | `src/tonegen.c` (wheels, wiring, keys, percussion), `src/vibrato.c`, `b_whirl/whirl.c`, `b_overdrive/README`, `b_reverb/reverb.c`, `cfg/*.cfg` (what its authors found worth making adjustable) |
| `OpenB3` | setBfree's engine wrapped in C++ and JUCE, for VST3 and standalone. Same sound | `OpenB3JUCE/` to build it; `BeatrixCPP/Source/` is setBfree's code |
| `MOrgan` | Three small JUCE plug-ins; says itself it is no B-3 emulator. Its cabinet is setBfree's rotary speaker plus mda Leslie | `README.md` for the licence reasoning (a written answer from setBfree's author on mixing GPL-2+ and GPL-3) |
| `superOrgan` | CollaB3, a HISE project: nine sine generators per key with gain and pitch tables per octave, percussion scripts, a rotary speaker in Faust | `Scripts/ScriptProcessors/CollaB3/ScriptProcessorMain.js`, `DspNetworks/` |

How setBfree builds the organ `[OBSERVED 2026-12-17, src/tonegen.c]`:

- **91 wheels, not 61 voices.** Each wheel is one oscillator at a frequency fixed by
  its gear pair (twelve ratios, a 60 Hz and a 50 Hz set). All keys share them, so
  notes an octave apart are phase-locked, and the tuning is slightly off equal
  temperament. Wave tables are fitted to hold whole periods.
- **Keys route wheels to buses.** Nine drawbar buses for each manual and for the
  pedals. A key closes nine contacts; a compiled matrix says which wheel feeds which
  bus at what level. Foldback at the top and bottom is part of that matrix.
- **The dirt is modelled as extra routes:** crosstalk between wheels sharing a
  compartment, between neighbours on the transformer rows and the terminal strip, and
  in the wiring, each near -40 dB. Tapering (level by key and drawbar, in 3.5 dB
  steps) and an equalisation curve over the wheels.
- **Key click** is an attack and release envelope with a random length per contact.
- **Percussion** is a decaying copy of one bus (second or third harmonic), triggered
  only when no upper key was held, fast or slow, normal or soft, and it lowers the
  drawbar level when on.
  Its length is NOT `percFastDecaySeconds` and `percSlowDecaySeconds` (1.0 and 4.0): those take effect only through
  their setters, which nothing calls, in setBfree too without a config file. The constants in use are 0.9995 and 0.9999
  a sample: measured on the plug-in 2026-12-25, Fast falls 208 dB a second and Slow 42 (to -60 dB in 0.29 s and 1.4 s).
  Alone, with the drawbars at 0, it is -38 to -45 dB RMS in its first 100 ms, where one drawbar at 8 is -32 dB.
- **Key compression:** the more keys down, the lower each one.
- **Mixdown:** three buffers (plain, through vibrato, percussion), then the swell pedal.

Its effects, and where they fall short:

- **Vibrato and chorus** is a delay line read at a moving position, about 7 Hz, three
  depths; chorus mixes it with the dry signal. The real scanner sweeps the taps of a
  filter line, which changes tone as well as pitch. setBfree does not model that.
- **Overdrive** is a transfer curve between an upsampler and a downsampler with
  pre-emphasis; several curves, one generated by `overmaker.c`.
- **Rotary speaker** `[OBSERVED, b_whirl/whirl.c]`: crossover into horn and drum, each
  with a Doppler delay, two reflections and two microphones; speeds and spin-up times
  from Herrera, Hanson and Abel (AES 127, 2009). The horn's angle-dependent response
  was drawn by eye from a figure in Smith, Serafin, Abel and Berners (DAFx-02), and the
  comment says the author did not understand the figure. **This is the weakest part
  and the one most worth doing better,** from the two papers themselves.
- **Reverb** is a small Schroeder design. The shell has its own reverb; setBfree's is out.

## What makes this easier than TommyEPiano

The tone generator is sums of fixed sine-like waves: no fitting to recordings is needed
to get the notes right. What decides whether it sounds like a Hammond is the order of
small things above (click, crosstalk, tapering, percussion, compression) and then the
overdrive and rotary speaker, which make most of the character.

The reference is the B-3X with the same drawbars, its cabinet off and on.

## Working here

- The user's ears decide.
- Keep the fork's history, licence and file headers; do not restyle upstream's files.
- Every claim about how a real organ or speaker behaves carries its source: a service
  manual, a paper, a measurement of ours with its date, or `[GUESS]`.
- MIDI as the B-3X takes it today, so a song file need not change: channel 1 upper
  manual, 2 lower, 3 pedals, and CC1 for the rotary speed.
