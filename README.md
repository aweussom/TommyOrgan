# TommyOrgan

**[Download TommyOrgan for Windows (TommyOrgan-Setup.exe, 5 MB)](https://github.com/aweussom/TommyOrgan/releases/latest/download/TommyOrgan-Setup.exe)**,
or [all the Tommy instruments at once](https://github.com/aweussom/TommyCommon/releases/latest/download/TommyInstruments-Setup.exe) (a small installer that lets you tick the ones you want and fetches them).
Windows 10 or 11, 64-bit; it installs the VST3 plug-in where every host looks for it. Windows may say the installer is from an
unknown publisher (it is not code-signed): click *More info*, then *Run anyway*. Uninstall it under *Settings > Apps*.

Organs as one VST3 instrument for Windows 11, with drawbars for two manuals and pedals, percussion, vibrato and chorus, overdrive and a rotary
speaker. A fork of [setBfree](https://github.com/pantherb/setBfree), AGPL-3.0-or-later as a whole.

- **Tonewheel Organ**, 91 wheels, also as **Restored** and **Worn**.
- **Church Flutes** and **Church Principals**, a pipe organ with one oscillator per pipe: the drawbars are its stops (the 1' of the principals is a
  mixture), the upper manual's vibrato switch is the tremulant; no rotary speaker, percussion, click or overdrive.
- **Combo Organ V** and **Combo Organ F**, in the manner of Vox and Farfisa, and a **Theatre Organ**. They use the same keys and drawbars; their sound
  is an approximation, not measured on an instrument.

**The rotary speaker is part of every preset:** on or off, model (LazyWheel with a tight bass, setBfree with all of it, Calf milder), speed,
separate times for speeding up and slowing down, and the cabinet's own valve amplifier. TommyLeslie is the same speaker as an effect.

**What it is for.** It was made for playing along with the styles of the most famous arranger keyboard (and of its older siblings) in a fork of
[JJazzLab](https://github.com/jjazzboss/JJazzLab): presets after the organ voices those styles use most, and the modulation wheel switching the rotor
slow and fast. It is an ordinary VST3 plug-in, though, and plays in any host, for anything.

## Installing

The plug-in is the folder `TommyOrgan.vst3` (7 MB), with everything inside: no runtime, sample library or other file is needed.
`build.ps1 <folder> -Install` copies it to `%LOCALAPPDATA%\Programs\Common\VST3`. For another PC, copy the whole folder to the same place there,
not only the file of the same name inside it.

## Playing

| MIDI | |
|---|---|
| Channel 1 | upper manual, C2-C7 (36-96) |
| Channel 2 | lower manual, C2-C7 |
| Channel 3 | pedals, from C1 (24) |
| any other channel | upper manual |
| CC1 | rotary speaker: below 64 slow, from 64 fast |
| CC11 | swell pedal |

Channels and CC1 are the same as in IK's B-3X, so a song made for it plays here unchanged.

**Percussion Trigger** (in the Percussion module): *First* is the instrument, where only the first note of a bound run strikes the
percussion. *Each* strikes it on every new note, as arranger keyboards and newer organs can; notes still held sound it again too.

Every control can be learned to a MIDI controller: right-click it. The panel has presets, reverb and an effect chain.

**Factory presets (28), with their MIDI program numbers from 0:** 0 Ballad, 1 Jazz Trio, 2 Jazz Comping, 3 Gospel Shout, 4 Gospel Soft, 5 Rock, 6 Rock Full, 7 Pop Pad, 8 Reggae Bubble, 9 Soul, 10 Theatre, 11 Church (no rotor), 12 All Bars Out, 13 Whiter Bars, 14 Curved Bars, 15 Jazz Percussion, 16 Combo Vox, 17 Combo Vox Vibrato, 18 Combo Farfisa, 19 Organ A Go Go, 20 Theatre Tibia, 21 Theatre Full, 22 Theatre Soft, 23 Church Flutes 8 4, 24 Church Soft (tremulant), 25 Church Cornet, 26 Church Principals, 27 Church Plenum.

A program change loads one only when the parameter **MIDI Program Change** is on. It is off from the start and is found in the host's parameter list.

Load: 2.2 to 2.8 % of one core (Ryzen 9 5950X, 48 kHz, blocks of 256, 2026-12-17).

## Building

The folder belongs in `instruments/organ/`, beside `instruments/common`, which has the panel, the effects and the build script. From `instruments/`, with what
`common/README.md` lists:

```
pwsh -File common\build.ps1 organ\TommyOrgan -Test
```

The rotary speaker is TommyLeslie's code, so `instruments/effects/TommyLeslie` must be there too. `engine/organ_engine.cpp` joins setBfree's code
to the shell; `product/Product.cpp` is the panel and the registrations.

Open work: `TODO.md`. Tried and dropped: `TODONT.md`. Credits: `CREDITS.md`.

## Privacy policy

This program will not transfer any information to other networked systems unless specifically requested by the
user or the person installing or operating it.
