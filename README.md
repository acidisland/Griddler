# Griddler

**MIDI sequencer** · a four-voice topographic drum sequencer with LFOs for the MPC · maker in MPC: Acid Island · licence: GPL-3.0

Griddler is built on Émilie Gillet's open-source **Grids** (Mutable Instruments): the same drum maps, map interpolation, chaos and Euclidean mode, rewritten with per-instance state and extended. It is not made or endorsed by Mutable Instruments; the name and look are its own (a pale panel, black knobs, one red accent, boxed groups).

It makes no sound. Press play and it sends notes out of its own MIDI port to a drum program, locked to MPC's tempo and bar.

![Griddler VOICES page](docs/img/griddler.png)

## What it adds to Drum Map

- **Four voices**: BD, SD, HH, OH. In CLASSIC mode OH reads the HH map half a pattern later; in EUCLIDEAN mode each has its own length. A FILL of 0 keeps a voice silent (OH starts at 0). On the VOICES page each voice has ON and SOLO (soloing a voice turns it on; turning it off clears its solo). Each button has a light that pulses green with the voice's hits; while any voice is soloed the other ON voices pulse red.
- **Per voice**: ON (translucent push button, lights green), SOLO, PROB, VEL %, GATE (ticks), PUSH (laid-back timing) and ROT (rotate).
- **Swing**: SWING AMT 0-100 % sets how much, and the LIGHT / MEDIUM / HEAVY buttons set the most it can reach (33 %, 67 %, 100 %). With the knob at 0 there is no swing on any button. Swing and push are timed in samples.
- **Four LFOs** (LFO tab, two sub-pages: press the key again): WAVE (SIN TRI UP DOWN SQR S+H SMOOTH RND: S+H holds a new random value each cycle, SMOOTH RND glides to it), CLOCK (FREE or SYNC). A RATE knob (FREE, 1 cycle per minute to 1 kHz, 4-digit window) and a SYNC DIVISION menu (grouped: bars, straight, triplet, dotted) are both always shown; CLOCK says which one counts. DEPTH, and one TARGET menu that lists every destination in headed columns: MAP X/Y, CHAOS, then FILL, PROBABILITY, VELOCITY, GATE, LENGTH and ROTATE for each voice. Full depth sweeps the target's whole range. The knob itself never moves; its live-value line does.
- **Tabs**: MAP, VOICES, RHYTHM, LFO (2 sub-pages), SETUP (note numbers, channel, step length: 1/8 half speed, 1/16 normal, 1/32 double speed, Key Follow, setup steps, thank-you).
- **Look** (after the Grids panel): matte brushed-aluminium surface; black knobs with a thick ridged rubber grip, a smaller coloured cap and a pointer in the cap's colour running out to the grip's edge (white = position, mapping and push; turquoise = amount; pink = time); soft-rectangle labels (grey with panel-coloured text, turquoise, pink); dotted lines; a flat chevron-and-diamond band along the top (after the strip on the Elements panel) and a plain rule at the bottom, a different mandala behind the FILL and PROBABILITY knobs for each voice; green LEDs; 7-segment number windows; dropdown menus (white text, collapsed value in LED green, scroll with the data wheel) for MODE, SWING (beside SWING AMT), WAVE, CLOCK, SYNC DIVISION, TARGET. Titillium Web type (MPC's own live-text font). Red only for the solo pulse. No Mutable logo, name or artwork.

## Note names

On the SETUP page each voice's note number has its name beneath it (BD 36 = C1, SD 38 = D1, HH 42 = F#1, OH 46 = A#1; C3 = 60, sharps).

## Efficiency (MPC One)

LFOs are sampled once per step, only when their depth is above 0; no allocation, locking or I/O in the audio path. Sync LFOs read MPC's song position (no drift). The screen's moving parts are `display_rev`-driven (polled every 100 ms by the wrapper).

## Green LEDs

- **Key Follow** (MIDI page): keys played on Griddler's own track steer the kit. MONO and POLY (one at a time, both off by default) and HOLD, which works together with either. MONO: the BD note is the reference: that key plays the kit as set, and any other key moves all four voices up or down by its distance from the BD note (C2, E2, G2, B2 with C#2 held gives C#2, F2, G#2, C3), the newest held key wins, no key held is silent. POLY: each key takes the lowest free voice (BD, SD, HH, OH); letting go of a key frees only its voice, and the next key takes that voice while the other keys keep theirs; a fifth key with four held is ignored. CHORD: like POLY, but keys pressed together are sorted by pitch, lowest to the lowest free voice. HOLD keeps the keys sounding after release until the next key with none down. A voice plays only while its key is held.
- **FILL LEDs**: one per voice under the FILL knobs, lit when that voice plays (hold ~120 ms, then fade).
- **Live-value line**: on every knob an LFO can reach, a longer, bolder black line on the tick ring shows the live value (knob + LFOs). The coloured pointer stays on the knob setting.
- **Number windows**: 7-segment digits are filmstrips (one per digit) driven by hidden read-only parameters `dig_*`; `mod_*` and `led_*` are likewise read-only and not saved.

**Not yet checked on a device**: whether MPC redraws these engine-driven filmstrips (the tools' notes say a meter did on an MPC One), and the memory cost: MPC caches every filmstrip per screen load (about 190 small digit/ring strips here). If storage grows too fast, set `RINGS` / `DIGITS` to False in `tools/gen.py` and regenerate.

## Setup on the MPC

Same as Drum Map: MPC OS ignores a plugin's own MIDI output, so Griddler opens a port named **Griddler MIDI Out**.
1. Put Griddler on a plugin track. 2. Menu → Preferences → MIDI: switch **Track** on for the port. 3. On the drum track set **MIDI Input Port** to that port and **Monitor** to **In** (not on Griddler's own track). 4. Press play.

## Changed in the MPC adapter

`mpc/schwung_midi_fx.c`: the host transport values are set before the Start message is sent, so starting playback mid-bar aligns the pattern to the bar (before, the beat position read as unknown at Start and the pattern began at step 0).

## Files

| Path | What |
|---|---|
| `src/griddler_fx.c` | the engine (patterns, voices, LFOs, scheduler) |
| `src/griddler_params.h` | generated parameter table (do not edit) |
| `tools/gen.py` | generates the parameter table, `params.json`, `params.lock`, `layout.conf` and every picture: edit it (or gen_spec.py), then run `python3 tools/gen.py` |
| `test/engine_test.c` | native test of the engine with a faked host |
| `layout.conf`, `griddler.css`, `images/` | the screen (all generated by `tools/gen.py`) |
| `tools/gen_spec.py` | the parameter list (VST index = order; append only) |
| `fonts/` | Titillium Web (OFL), used for the baked text |
| `vst.json`, `params.json` | build settings, parameters as MPC sees them (VST index = order) |
| `mpc/` | MIDI/ALSA adapter and Schwung headers |

## Building and testing

Engine test on any computer with gcc:
```
gcc -O2 -Wall -Wextra -Impc -Impc/host -Isrc test/engine_test.c -o /tmp/et -lm && /tmp/et
```
Plugin build and the host test need the tools from [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins) (see `FRAMEWORK.md`):
```
bash "$MPC_VST/tools/build_port.sh" vst.json
bash "$MPC_VST/tools/test_port.sh" vst.json
```
Releases are built by the **Release (draft)** GitHub Actions workflow (`.github/workflows/release.yml`), which runs the pinned tools above (ARM build, skin, installer) and attaches the zip with `plugin.json`, `mpc-plugin.json`, `LICENSE` and the installers. Run on an MPC One (OS 3.10.1): see `tested.json`. The complete source of each release is this repository at its tag.

## Credits

- Engine: Émilie Gillet's **Grids** (Mutable Instruments), Copyright 2011-2012 Émilie Gillet, GPL-3.0-or-later. Griddler is a modified version of it and is released under GPL-3.0 (see `LICENSE` and `UPSTREAM`).
- Panel look is inspired by the Mutable Instruments Elements panel (graphic design by Hannes Pasqualini). The patterns here are drawn from scratch; this plugin is not made or endorsed by Mutable Instruments.
- Built with the MPC plugin tools from [open-mpc/mpc-vst-plugins](https://github.com/open-mpc/mpc-vst-plugins); early builds used the fork by Steve A ([saustin2010/mpc-vst-plugins](https://github.com/saustin2010/mpc-vst-plugins)), whose transport hook, Q-Link outlines and installer fix helped make this possible.

## Catalog

`docs/catalog-griddler.json` is the entry to submit to the MPC OS plugin catalog (`catalog/plugins/griddler.json`).
