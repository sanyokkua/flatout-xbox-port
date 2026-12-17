# AGENTS.md: FlatOut and FlatOut 2 (Xbox) for Mac

*FlatOut* (Xbox, USA, 2005) and later *FlatOut 2* (Xbox, 2006) as native Apple Silicon macOS apps by static
recompilation, in one repo: xboxrecomp's lifter turns a game's `default.xbe` into C, a runtime stands in for the Xbox
(kernel, NV2A, APU, USB pad), a Metal renderer and a Mac host run it. The player supplies their own disc image; the
DMG holds no game code. Read [README.md](README.md), then [docs/PORTING-flatout.md](docs/PORTING-flatout.md) (cause,
fix, evidence for every step) and the porting kit (https://github.com/sanyokkua/porting-kit): `docs/platforms/xbox.md`,
`docs/migration.md`.

## Status (0.1.0 in progress, 2026-12-17)

| Area | Status |
|---|---|
| FlatOut: boot, movies, menus, Career race | work (M-series Mac, macOS 27) |
| FlatOut: game speed | step lock on by default; seeded races bit-identical at 1x/4x and under a host stall (`docs/PORTING-flatout.md`, "Game clock") |
| FlatOut: pause from the settings menu | in a running race (the game's own PAUSED menu) |
| FlatOut: saves | profiles and options written and read back |
| FlatOut: settings rows | 12 rows; 7 replay-proven identical; Picture 16:9 / Screen (Hor+) experimental, replay identical; no Detail Distance or Reflections row (`docs/settings-audit.md`) |
| FlatOut: 60 fps | research only (`FO1_FPS60`): 78 % speed, race differs |
| FlatOut 2 | stage 2, not started (installer probe knows it) |
| Installer, DMG | multi-game (schema 2); DMG 5.7 MB passes the no-game-code check; headless install/rebuild/remove/stop checked; window install by hand not yet |

## Layout

- `engine/`: shared code. `xboxrecomp/` runtime and lifter; `src/apple/` Mac host; `src/common/` boot, pad; `src/xdk/`
  XDK 5849 library hooks shared by both games. It names no game (`tests/shared_neutral.sh`).
- `games/<id>/`: one folder per game: `game.cmake`, `game.json`, `lift.env`, `seed_functions.json`, `hooks.c` (the one
  file of hand-written replacements the lifter reads), `steplock.c`, `pause.c`, `options.cpp`, `tests/`.
- `overlay/`, `installer/`, `mac/`, `tools/`, `tests/`, `docs/`.

## Build and test

- Python: `.venv` (`capstone==5.0.9`, `pytest`). Lift: `engine/tools/regen.sh <id>` with `GAME_XBE` and
  `RECOMP_GEN_DIR` outside the repo (`LIFT_ONLY=1` after editing `hooks.c`).
- Build: `cmake -S engine -B <build> -DGAME=<id> && ninja -C <build>`; tests: `ctest` in the build folder; lifter tests:
  `python -m pytest tools/recomp tools/disasm` from `engine/xboxrecomp` (11 known failures, the same as NFSU's tree).
- Proof runs (FlatOut): `FO1_SEED`, `FO1_PAD_STEPS`, `FO1_STEP_LOG`, `FO1_STALL`, `FO1_PAD_RECORD/REPLAY`,
  `FO1_SHOT_STEPS` + `FO1_SHOT_DIR` (`games/flatout/steplock.c`). Compare step logs before the `|` (the host fields
  after it differ by design).

## Working rules

- Throwaway `HOME` for every run of a built game or the installer. No game code or data in any commit
  (`tools/publish_check.sh`). Never run Windows executables.
- Determinism check before merging engine changes that can touch the game's logic, clock, input or graphics commands:
  the seeded step-log route at the default and at 4x must stay identical.
- A setting may only make the game better; what cannot be proven is off by default and marked experimental.
- Clean-room rule: no code from other ports (including the FlatOut 2 Switch/Linux port); facts and ideas only.
- Git: small commits on a feature branch; push, tag, release or a new GitHub repo only with the owner's OK, each time.

## Licence

GPL-3.0-or-later as a whole because of the inherited xboxrecomp parts (no upstream licence for nfsu1-sw's fixes; xemu's
APU under LGPL-2.1). Files written for this project are MIT (SPDX line). See NOTICE and THIRD_PARTY_NOTICES.md.
