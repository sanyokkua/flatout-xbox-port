# AGENTS.md: FlatOut and FlatOut 2 (Xbox) for Mac

*FlatOut* (Xbox, USA, 2005) and later *FlatOut 2* (Xbox, 2006) as native Apple Silicon macOS apps by static
recompilation, in one repo: xboxrecomp's lifter turns a game's `default.xbe` into C, a runtime stands in for the Xbox
(kernel, NV2A, APU, USB pad), a Metal renderer and a Mac host run it. The player supplies their own disc image; the
DMG holds no game code. Read [README.md](README.md), then [docs/PORTING-flatout.md](docs/PORTING-flatout.md) (cause,
fix, evidence for every step) and the porting kit (https://github.com/sanyokkua/porting-kit): `docs/platforms/xbox.md`,
`docs/migration.md`.

## Status (2026-12-21: 0.1.1 released; 0.1.2 in test: HP1 engine fixes (3q-3t, 3w), the shared Xbox overlay and installer (3x))

| Area | FlatOut | FlatOut 2 |
|---|---|---|
| Boot, movies, menus, races, saves | work; 6 owner play tests (2026-12-17 to 2026-12-19) | work; 7 owner play tests (2026-12-17 to 2026-12-19), 2 owner races recorded and replayed |
| Network (Xbox Live, System Link) | offline: System Link shows the game's cable message; Xbox Live's dashboard hand-off is refused, back to sign-in (`launch_policy.h`) | the same (Multiplayer has Party Mode and Splitscreen) |
| Game speed | step lock (30 fps) on by default; seeded races identical at 1x/4x and under a stall | the same |
| Pause from the settings menu | the game's own pause menu | the same |
| Settings rows | every row replay-proven (`docs/settings-audit.md`); Picture with edge HUD; no Detail Distance / Reflections (measured: nothing to show) | every row replay-proven (`docs/settings-audit-flatout2.md`); no Effects (own bloom), no Detail Distance / Reflections |
| 60 fps (Tweaks) | 100 % speed, race differs (in its help), off by default | the same |
| Overlay | HP1 0.2.0's overlay (0.1.2): pointer hidden at once over the game (`overlay_host_cursor`, NSCursor), only shown with the menu open; Resolution Scale "Nx  W×H  tier" (base 640×480), help with the display's best step, first run = min(best step for the Picture, cap 8x), stored only once chosen (HP1 3x round, `backport/hp1-3w-3x`); window title "FlatOut" | shared; cap 8x as well (measured) |
| Installer, DMG | multi-game (schema 2); headless install/rebuild/remove/stop checked; 0.1.2: an upgrade from 0.1.0/0.1.1 drops only the old default `FO1_SCALE=200` once (`mac/migrate_settings.py`), saves untouched (checked over a real 0.1.1 install) | the same (`FO2_SCALE=200`) |
| Sound | clean; the engine sound fixed (Xbox stereo mix, linear limiter, smoothed volume, Hermite) and heard by the owner on 2026-12-19 | shared APU, the same |
| Release | 0.1.1, 2026-12-20 (tags `v0.1.0`, `v0.1.1`); 0.1.2 not released | the same releases |

## Layout

- `engine/`: shared code. `xboxrecomp/` runtime and lifter; `src/apple/` Mac host; `src/common/` boot, pad; `src/xdk/`
  XDK 5849 library hooks shared by both games. It names no game (`tests/shared_neutral.sh`).
- `games/<id>/`: one folder per game: `game.cmake`, `game.json`, `lift.env`, `seed_functions.json`, `hooks.c` (the one
  file of hand-written replacements the lifter reads), `pause.c`, `options.cpp`; shared rows `games/common/engine_rows.inc` and the table test `games/common/tests/`.
- `overlay/`, `installer/`, `mac/`, `tools/`, `tests/`, `docs/`.

## Build and test

- Python: `.venv` (`capstone==5.0.9`, `pytest`). Lift: `engine/tools/regen.sh <id>` with `GAME_XBE` and
  `RECOMP_GEN_DIR` outside the repo (`LIFT_ONLY=1` after editing `hooks.c`).
- Build: `cmake -S engine -B <build> -DGAME=<id> && ninja -C <build>`; tests: `ctest` in the build folder; lifter tests:
  `python -m pytest tools/recomp tools/disasm` from `engine/xboxrecomp` (11 known failures, the same as NFSU's tree).
- Proof runs: `FO1_SEED`, `FO1_PAD_STEPS`, `FO1_PAD_MS`, `FO1_STEP_LOG`, `FO1_STALL`, `FO1_PAD_RECORD/REPLAY`,
  `FO1_SHOT_STEPS` + `FO1_SHOT_DIR`; FlatOut 2 the same with `FO2_` (shared `engine/src/common/steplock.c`, per-game
  addresses). `tools/record_play.sh <id> <dir>` records a whole session (boot, menus, races) and
  `tools/record_play.sh --replay <id> <dir> [binary] [VAR=value]` replays it and prints "IDENTICAL: N ticks" or the
  first tick that differs. Compare step logs before the `|`
  (the host fields after it differ by design); car heap addresses move with the Resolution Scale, compare positions.
- `RECOMP_SHOT_PRESENTED=1` takes shots of the presented frame (after FXAA, gamma, bloom, the FPS counter).

## Working rules

- The games must believe the console is offline: every online path ends in the game's own message or a harmless
  return, never a crash, a hang or the app closing (kernel: `PhyGetLinkState` 0, `launch_policy.h`).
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
