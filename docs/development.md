# Development

Build, run, test and release. How the parts fit together: [Architecture](architecture.md). Rules: [AGENTS.md](../AGENTS.md).

## What you need

- A Mac with Apple Silicon, macOS 15 or newer, Apple's Command Line Tools and [Homebrew](https://brew.sh).
- Your own disc image of the supported version ([FlatOut](games/flatout.md#supported-discs), [FlatOut 2](games/flatout2.md#supported-discs)).

## Build and run

From the root of the repository. The commands are for `flatout`; for FlatOut 2 write `flatout2`. Disc files go to the ignored
folder `game/<id>/`.

```sh
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6' pytest
tools/build_deps.sh                                          # SDL into build/deps
/usr/bin/python3 -IB mac/copy_disc.py --game flatout <disc image> game/flatout
GAME_XBE=game/flatout/default.xbe tools/build_release.sh flatout   # translate and build
HOME=<throwaway folder> tools/play.sh flatout                  # play this build
```

After a change to the seeds or the translator:

```sh
tools/relift.sh flatout                                        # full translation again, stub check, rebuild
RECOMP_GEN_DIR="$PWD/build/gen/flatout" .venv/bin/python tools/stubcheck.py flatout
.venv/bin/python tools/switchaudit.py flatout
```

## Tests

```sh
ctest --test-dir build/release/flatout
RECOMP_NO_DIALOG=1 tools/smoke.sh flatout 75                   # start the game; look at the pictures it saves
tools/record_play.sh flatout <folder>                          # record a session
tools/record_play.sh --replay flatout <folder>                 # IDENTICAL, or the first step that differs
installer/test.sh
.venv/bin/python -IB -m unittest discover -s tests -p 'test_*.py'
.venv/bin/python -IB -m unittest discover -s games/flatout/tests -p 'test_*.py'
(cd engine/xboxrecomp && ../../.venv/bin/python -m pytest tools/recomp tools/disasm)
```

The Python tests under `games/` are in FlatOut's folder; they cover the settings upgrade of both games. Run the last line before and after a change to the
translator.

For a proof that a race did not change, run it twice with the same `FO1_SEED` and `FO1_PAD_STEPS`, write `FO1_STEP_LOG` and
compare the lines up to the `|`. Car addresses move with Resolution Scale: compare positions.

## Diagnostics

`FO1_` is for FlatOut; FlatOut 2 uses `FO2_`. The installer uses `FLATOUT_`.

| Variable | What it does |
|---|---|
| `FLATOUT_NO_UI=1` | the installer without a window |
| `FLATOUT_IMPORT_ISO`, `FLATOUT_INSTALL_DIR`, `FLATOUT_DATA_DIR` | its disc image, the folder for the app, the folder of the game files. With a throwaway `HOME` it stops unless `FLATOUT_INSTALL_DIR` is set |
| `FLATOUT_GAME` | `flatout` or `flatout2` |
| `FLATOUT_ACTION` | `install`, `rebuild` or `remove` |
| `FLATOUT_DELETE_SAVES=1` | `remove` deletes saves and settings too |
| `FLATOUT_STOP_AFTER=<step>` | stop after an install step |
| `FO1_OVERLAY_SCRIPT="<seconds>:<action>,..."` | drive the settings menu |
| `FO1_OVERLAY_SHOT=<prefix>` | where `shot` in that script saves its pictures |
| `RECOMP_NO_DIALOG=1` | a fatal message goes to the log, not to a window |
| `RECOMP_GAME_DIR` | the folder with the game's files (a test run) |
| `RECOMP_GAME_LOCK=<folder>` | `smoke.sh` waits for this lock: one game at a time |
| `RECOMP_FPS_LOG=1`, `RECOMP_FRAME_CSV=<file>` | frame times |
| `RECOMP_GL_DUMP=<prefix>,<every n>` | save frames |
| `RECOMP_PAD_SCRIPT`, `RECOMP_PAD_PRESS` | scripted controller input |
| `FO1_SEED=<hex>` | fixed random state, for proofs only |
| `FO1_PAD_STEPS` | input at fixed race steps; with `FO1_PAD_MS=1` by the race's time, to compare 30 and 60 fps |
| `FO1_STEP_LOG=<file>` | one line per game step |
| `FO1_STEPLOCK=0` | the game's timers read the Mac's clock, for comparison only |
| `FO1_SHOT_STEPS`, `FO1_SHOT_DIR` | pictures at fixed race steps; `RECOMP_SHOT_PRESENTED=1` takes the frame as shown |
| `FO1_PAD_RECORD`, `FO1_PAD_REPLAY` | record and replay the controller |
| `FO1_STALL` | stops the Mac side for a moment, to prove that the race does not change |
| `FO1_SCALE`, `FO1_FXAA`, `FO1_ANISO`, `FO1_SQUARE`, `FO1_FPS60`, `RECOMP_SCREEN` | set a settings row |

## Make the installer

```sh
tools/make_dmg.sh <FlatOut disc image> <FlatOut 2 disc image>   # needs committed files; checks that no game code is inside
```

It writes `build/dmg/FlatOut-<version>.dmg` and its `.sha256`.

## Release

1. Change the version in `VERSION`, `installer/installer.json`, both `games/*/menu.json` and `README.md`, and write `CHANGELOG.md`.
2. `python3 tools/kit_check.py .` and `tools/publish_check.sh`.
3. In the porting kit: `/usr/bin/python3 -IB tools/docs_check.py --release <this repo>`.
4. Make the installer, install from it with a throwaway `HOME`, play.
5. Push, tag and release only after explicit approval.

The full list: the porting kit's [release-and-installer.md](https://github.com/sanyokkua/porting-kit/blob/main/docs/release-and-installer.md).
