# AGENTS.md: FlatOut and FlatOut 2 (Xbox) for Mac

## What it is

*FlatOut* (Xbox, USA, 2005) and *FlatOut 2* (Xbox, 2006), one repo and one installer, as native Apple Silicon macOS apps
by static recompilation. The player supplies their own disc image. xboxrecomp's lifter turns `default.xbe` into C; our
runtime, Metal renderer and Mac host run it.

- Ids `flatout` (variables `FO1_*`) and `flatout2` (`FO2_*`), XDK 5849.
- Version: 0.1.3 (`VERSION`), released.
- Status: both playable offline, with owner play tests.

## Read first

- [README.md](README.md): "Known issues and limits".
- [docs/PORTING-flatout.md](docs/PORTING-flatout.md), [docs/PORTING-flatout2.md](docs/PORTING-flatout2.md): cause, fix,
  evidence.
- [docs/settings-audit.md](docs/settings-audit.md), [docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md):
  each row's proof.
- The porting kit (https://github.com/sanyokkua/porting-kit): `docs/shared-code.md`, `docs/platforms/xbox.md`,
  `docs/games/flatout-xbox.md`, `docs/games/flatout-2-xbox.md`.

## Shared code

- The files listed in `kit.lock` (under `engine/ overlay/ installer/ mac/ tools/ tests/ games/common/`) are the porting
  kit's and are **never edited here**.
- A shared fix goes into the kit first, with its test, then to all ports in batches (the kit's
  `tools/kit_sync.py pull`). `tools/kit_check.py` stops a push or a DMG while a shared file differs.
- This repo owns: `games/flatout/` and `games/flatout2/` (hooks, seeds, settings table, pause, tests, upgrade),
  `installer/installer.json`, `docs/`, README, CHANGELOG, VERSION, the licences and notices.

## Commands

From the repo root; disc files go to the ignored `game/<id>/`. Shown for `flatout`; `flatout2` alike (no own Python
tests).

```sh
python3 -m venv .venv && .venv/bin/pip install 'capstone<6' pytest
tools/build_deps.sh                                          # SDL3, sdl2-compat -> build/deps
python3 mac/copy_disc.py --game flatout <disc image> game/flatout
GAME_XBE=game/flatout/default.xbe tools/build_release.sh flatout # lift (when stale) and build
tools/relift.sh flatout                                      # after a build: full lift again, stub check, rebuild
ctest --test-dir build/release/flatout
installer/test.sh
.venv/bin/python -IB -m unittest discover -s tests -p 'test_*.py'
.venv/bin/python -IB -m unittest discover -s games/flatout/tests -p 'test_*.py'
(cd engine/xboxrecomp && ../../.venv/bin/python -m pytest tools/recomp tools/disasm)
RECOMP_NO_DIALOG=1 tools/smoke.sh flatout 75                 # boot check with frame dumps
HOME=<scratch> tools/play.sh flatout                         # play this build
tools/record_play.sh flatout <dir>                           # record a session
tools/record_play.sh --replay flatout <dir>                  # IDENTICAL, or the first tick that differs
tools/make_dmg.sh <FlatOut disc> <FlatOut 2 disc>            # installer DMG, checked for game code
python3 tools/kit_check.py .
tools/publish_check.sh                                       # before every push
```

## Traps

- After a lift: `RECOMP_GEN_DIR="$PWD/build/gen/flatout" tools/stubcheck.py flatout` (no stub may be real code),
  `tools/switchaudit.py flatout`.
- One lift at a time, also across games: the toolkit's intermediate output folders are shared.
- Look at the smoke test's frame dumps: a run can pass and still draw the wrong picture. A replay counts as progress
  only while it is identical to its recording.
- Proof runs: `FO1_SEED`, `FO1_PAD_STEPS`, `FO1_PAD_MS`, `FO1_STEP_LOG`, `FO1_STALL`, `FO1_PAD_RECORD` /
  `FO1_PAD_REPLAY`, `FO1_SHOT_STEPS` + `FO1_SHOT_DIR` (FlatOut 2: `FO2_`); `RECOMP_SHOT_PRESENTED=1` shoots the
  presented frame.
- Compare step logs only before the `|` (host fields follow). Car heap addresses move with Resolution Scale: compare
  positions.
- The games must believe the console is offline: every online path ends in the game's own message or a harmless return,
  never a crash, hang or exit (kernel `PhyGetLinkState` 0, `launch_policy.h`).
- The lifter's pytest run had 11 known failures: compare the list before and after a lifter change.

## Hard rules

- No game code or data in any commit or release (discs, executables, game files, lifted C).
- No physics or gameplay change in the default. A setting may only make the game better; what cannot be proven is off by
  default and marked experimental. Choices rise from left to right, the original first.
- A change that can touch logic, clock, input or graphics commands: the seeded replay must stay identical before and
  after (step logs), and pictures at the same steps must match or each difference be explained.
- Throwaway `HOME` for every run of a built game or the installer (`RECOMP_NO_DIALOG=1` when scripted). Never touch real
  saves. Never run Windows executables. Stop only your own processes, by id, never by name pattern.
- Own code only: no code from other ports; ideas and facts may be used. Draw with Metal directly.
- Small commits on a feature branch. No push, tag, release or repository change without the owner's OK, each time. No
  attribution lines in commits.
- After a piece of work, update README (status, known issues), CHANGELOG, the porting log of the game, its settings
  audit and the kit's game notes.
- Licence: GPL-3.0-or-later as a whole (inherited GPL parts), own files MIT (SPDX line); keep every licence and credit
  (NOTICE, THIRD_PARTY_NOTICES.md).
