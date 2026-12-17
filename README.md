# TommyTone

A tonewheel organ as one VST3 plug-in for Windows 11: 91 wheels, drawbars for two manuals and pedals, percussion, vibrato and chorus,
overdrive, rotary speaker. Also two combo organs in the manner of Vox and Farfisa and a theatre organ, on the same keys and drawbars. A fork of [setBfree](https://github.com/pantherb/setBfree) with the panel of the other Tommy
instruments (`../../common`). AGPL-3.0-or-later as a whole.

**The rotary speaker is part of every preset:** model (LazyWheel with a tight bass, setBfree with all of it, Calf milder), speed, and the cabinet's own
valve amplifier. It is the code of TommyLeslie (`../../effects/TommyLeslie`), which must lie there to build.

| MIDI | |
|---|---|
| Channel 1 | upper manual, C2-C7 (36-96) |
| Channel 2 | lower manual, C2-C7 |
| Channel 3 | pedals, from C1 (24) |
| any other channel | upper manual |
| CC1 | rotary speaker: below 64 slow, from 64 fast; with "Rotary Wheel" on Follow every speed between them |
| CC11 | swell pedal |

The same as IK's B-3X for channels and CC1, so a song made for it plays here unchanged.

Load: 2.2 to 2.8 % of one core (Ryzen 9 5950X, 48 kHz, blocks of 256, 2026-12-17).

## Building

From `instruments/`, with what `common/README.md` lists:

```
pwsh -File common\build.ps1 organ\TommyTone -Test
```

`engine/organ_engine.cpp` joins setBfree's code to the shell; `product/Product.cpp` is the panel and the registrations.
Credits: `CREDITS.md`.
