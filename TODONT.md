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

**Verdict: no** (the user, 2026-12-17): the Leslie is an important part of the presets. The models and the cabinet's amplifier are in TommyOrgan, set per
preset; TommyLeslie stays for everything else. One copy of the code, in TommyLeslie's folder.

## An envelope per key for the percussion

**Verdict: no** (2026-12-25). The control "Percussion Trigger" has First, as on the instrument, and Each, where every new key
strikes the percussion: arranger keyboards do that, and so do newer organs (Hammond's "Touch" off, Nord's "Poly"). A true
polyphonic percussion would give each key its own envelope. setBfree has one envelope for the whole manual and the wheels are
shared between keys, so that is a rewrite of the percussion path. Each therefore starts the one envelope again, and keys still
held sound the percussion again too. Not listened to yet; take it up only if the user's ears object to that.
Also not done: percussion on the 2' (the instrument has 4' and 2 2/3' only) and more than two decay times.

Build and shell: `../../common/TODONT.md`.

## CC1 as on and off for the rotary speaker

**Verdict: no, slow and fast with the switch at 64** (2026-12-17). Measured on IK's B-3X: 0 to 63 slow, 64 to 127 fast, never stopped, never off. The
styles that send CC1 on an organ mostly sweep it through all values. Stop is on "Rotary Speed".

## CC1 as every speed between slow and fast

**Verdict: built, tested and taken out the same day** (2026-12-17; the user: "keep it simple"). It worked, but no style needs it. The styles' sweeps of about
1 s looked like a ramp drawn by hand; measured by the other session on two of the arranger keyboard's voices (ClassicBars JS, JazzRotary JS; C4, 13 steps), CC1 does not change
the rotor's speed there. It fades from a slow recording to a fast one: all slow up to 32, all fast from about 96. Switching at 64, with the rotor's own
run-up, does what that fade hides. The code is in the history (`81db7e2`).
