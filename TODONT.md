# Tried, or looked at, and not done

## Forking OpenB3

**Verdict: no.** It looks like the short way, being JUCE and VST3 already, but it adds only a wrapper round an older setBfree
(compared 2026-12-17: `whirl.c` identical, `tonegen.c` 57 lines different, `vibrato.c` 36, `midi.c` 107; last commit 2022). We have our
own wrapper, and setBfree is alive.

## setBfree's MIDI, programme and state code

**Verdict: no.** About 3,500 lines that map CCs, read files and tell a user interface of every change, on the audio thread.
The engine needs only a table of named functions: `engine/glue.c`.

## setBfree's reverb

**Verdict: no.** The shell has one, the same in all the instruments.

## Overdrive "Character" at 25 % by default

**Verdict: no.** setBfree's own setting is 0 %. At 25 % a chord came out 17 dB quieter than at 0 %.

## The rotary speaker only as a plug-in of its own

**Verdict: no** (the user, 2026-12-17): the Leslie is an important part of the presets. The models and the cabinet's amplifier are in TommyTone, set per
preset; TommyLeslie stays for everything else. One copy of the code, in TommyLeslie's folder.

Build and shell: `../../common/TODONT.md`.

## CC1 as on and off for the rotary speaker

**Verdict: no, slow and fast with the switch at 64** (2026-12-17). Measured on IK's B-3X: 0 to 63 slow, 64 to 127 fast, never stopped, never off. The
styles that send CC1 on an organ mostly sweep it through all values. Stop is on "Rotary Speed".

**Update 2026-12-17:** "Rotary Wheel" chooses: Switch as above (the default until the user has heard both), or Follow, every speed between slow and fast
in even ratios. The user's idea: the Genos styles' sweeps (about 1 s, counted by the other session) look like a ramp drawn by hand. What the Genos itself
does between 0 and 127 is not measured. At 0 and 127 the two are the same.

**Update 2026-12-17, later:** measured by the other session on two Genos voices (ClassicBars JS, JazzRotary JS; C4, 13 steps): CC1 does not change the
rotor's speed there. It fades from a slow recording to a fast one, all slow up to 32, all fast from about 96, both heard between. So Switch is the right
default for styles, and the rotor's own run-up does what the fade hides. Follow stays as an extra for playing by hand. Not measured: the other JS voices.
