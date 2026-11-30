# NORRSKEN LM 101 — Digital Drum Computer

A VST3 / Standalone drum computer for Norrsken, modelled on the classic early-80s LinnDrum layout:
pads, 16-channel mixer with pan + level, tuning section, pattern/song sequencer with timing
correction (1/8 to 1/32T) and shuffle A–F (50–71 %).

## Sounds
### Built-in kit (`Samples/` folder)
Every WAV/AIFF/FLAC placed in `Samples/` is embedded in the plug-in at build time. These are
auto-assigned by file name (case-insensitive):

| Slot | File | Slot | File |
|---|---|---|---|
| Bass | Kick1 | Ride | Ride |
| Snare | SnareDrum1 | Crash | Crash |
| Sidestick | Sst | Cabasa | Cabasa |
| Hi-hat closed | Chh | Tambourine | Tamb |
| Hi-hat open | Ohh | Conga hi / lo | Conga / Congal |
| Tom hi / mid / lo | Hitom / Midtom / Lotom | Cowbell / Claps | Cowb / Clap |

Kick2, SnareDrum2, Linn_Bp (and anything else in the folder) are not auto-assigned but can be
picked for any slot: right-click a pad or grid row → *LM 101 kit*. Choices are saved in the project.
Any slot without a sample falls back to the modelled sound below. Only include samples you have the right to use and distribute.

### Modelled sounds
All 13 modelled sounds (bass, snare, sidestick, hi-hat, toms, ride, crash, cabasa, tambourine,
congas, cowbell, claps, click) are **synthesised from scratch** at start-up, then band-limited to
a 28 kHz "ROM" and companded to 8-bit mu-law, like the original hardware signal path.
The original factory samples are copyrighted and are not included.

**Your own samples:** right-click any pad (or grid row name) → *Load sample from disk…*, or drag a
WAV/AIFF/FLAC file onto a pad. The 8-bit/Gritty character is applied to user samples too.
Sample paths are saved with the project.

## Character switch (Volume section)
* **CLEAN** – full-resolution modelled sounds
* **8-BIT** – mu-law 8-bit ROM + 12.5 kHz output filter (default)
* **GRITTY** – 8-bit, sample-and-hold playback, no output filter

## Sequencer
* 99 patterns × up to 64 steps, 8 songs × 64 entries. Cell levels: soft / medium / loud.
* Grid: left-click toggles (loud), Shift-click = soft, right-click cycles level, drag to paint.
  Click a row name to audition.
* **EXT. SYNC** on = follow the host transport (press PLAY/STOP to arm). Off = internal tempo.
* **RECORD** + playing: pads and incoming MIDI are recorded, quantised to TIMING. Click on every beat.
* ERASE must be pressed twice within 2.5 s. LENGTH ±1 (Shift = ±4).
* SONG mode plays the chain typed in the SONG field (e.g. `1 1 1 8 2 2 2 8`).
* CASSETTE STORE/LOAD saves/loads the whole pattern bank (`.lm101`).

## MIDI map (GM drums)
| Sound | Note | Sound | Note |
|---|---|---|---|
| Bass | 36 (35) | Ride | 51 (53, 59) |
| Snare | 38 (40) | Crash | 49 (52, 55, 57) |
| Sidestick | 37 | Cabasa | 69 (70) |
| HH closed | 42 (44) | Tambourine | 54 |
| HH open | 46 | Conga hi / lo | 63 (62) / 64 |
| Tom hi / mid / lo | 50 (48) / 47 (45) / 43 (41) | Cowbell / Claps | 56 / 39 |

## Branding
The panel shows the Norrsken badge (drawn in code). To use the exact Norrsken logo artwork instead,
save it as `Resources/norrsken_logo.png` (transparent PNG, roughly 5:1) — it is embedded and drawn top-right.

## Build
GitHub Actions (`.github/workflows/build.yml`) clones JUCE 8.0.4, builds VST3 + Standalone
and an Inno Setup installer. Run it manually (Actions → *Run workflow*) or publish a release
(e.g. tag `v1.0.0`) to get the installer attached to the release.

`tools/render_demo.cpp` renders all sounds and a demo song offline (no JUCE needed):
`g++ -O2 -std=c++17 -ISource/engine tools/render_demo.cpp -o render_demo && ./render_demo .`
