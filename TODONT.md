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
