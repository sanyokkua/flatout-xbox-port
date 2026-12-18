# FlatOut and FlatOut 2 (Xbox) for Mac

**Work in progress. Not released.** Native Apple Silicon macOS versions of *FlatOut* (Xbox, 2005) and *FlatOut 2*
(Xbox, 2006), made by static recompilation. You will need your own disc image; this repository holds no game code or
data.

## Status

| Game | State |
|---|---|
| FlatOut (Xbox, USA) | playable: intro movies, menus, Career races, saves; races at the Xbox's speed (step lock); settings menu with pause; 60 fps tweak. Three owner play tests (2026-12-17) |
| FlatOut 2 (Xbox, USA/Europe) | playable: intro movies, menus, races, saves; races at the Xbox's speed (step lock); settings menu with pause; 60 fps tweak. Two owner races, recorded and replayed (2026-12-17) |

## What you need

| | |
|---|---|
| Mac | Apple Silicon (M1 or newer). Intel Macs are not supported |
| macOS | 15 (Sequoia) or newer |
| Apple's Command Line Tools | needed to build the game on your Mac; the installer checks and tells you how to get them (`xcode-select --install`). Xcode itself is not needed |
| Disk space | FlatOut: about 1.4 GB after install (its files are 1.3 GB). FlatOut 2: about 2.3 GB (its files are 2.2 GB). About 3.5 GB free while installing |
| Memory | 8 GB is enough: in a race the game uses about 0.25 GB, plus 0.35 to 0.6 GB of graphics memory depending on the Resolution Scale (Apple Silicon shares one memory; [Performance](#performance)) |
| The games | your own disc image (ISO) of the **USA Xbox release** of *FlatOut*, or of the **USA/Europe Xbox release** of *FlatOut 2* (one disc, five languages). Nothing of either game is included |

## Install

No release yet. When there is one:

1. Open the DMG and drag **FlatOut Installer** to Applications. It isn't notarized by Apple: the first time, macOS
   refuses; go to **System Settings > Privacy & Security**, click **Open Anyway** and confirm.
2. **Drop your disc image** on the window, or click Choose. The installer reads it and says which game it is before
   anything is written. One installer serves both games of this repository; other games and editions are refused.
3. **Check where it goes** (the app to Applications; game files, saves and logs to
   `~/Library/Application Support/FlatOut/` or `.../FlatOut 2/`), then press **Install**. It copies the game's files, translates the game's
   program to C, compiles it and builds the app: about 2 minutes on an M1 Pro. You can stop at any time; it removes what
   it wrote.
4. **Play.** Opening the installer again offers **Play**, **Rebuild** (keeps saves and settings) and **Remove** (keeps
   your saves unless you tick the box). With both games installed it lists them, each with its own Rebuild and Remove;
   one game's Remove never touches the other's files. Drop the other disc to install the second game.

## Play

### Controls

**A controller** works as on the Xbox: anything macOS knows (Xbox, PlayStation, MFi). A modern pad's bumpers stand in for
the original controller's White and Black buttons: **LB is White, RB is Black**. **The keyboard** drives the game when no
controller is connected (Settings > Controls can make it always or never):

| Key | Xbox controller | In the game |
|---|---|---|
| W / S | right / left trigger | throttle / brake and reverse |
| A / D, arrows | left stick, D-pad | steer; menus |
| Space (also Enter) | A | handbrake; select in menus |
| Left Shift (also Esc, Backspace) | B | nitro; back in menus |
| E / Q | Y / X | gear up / gear down |
| B | Black | look back |
| R | White | reset car |
| C, Tab | Back | camera |
| P, Enter | Start | pause |

The functions are FlatOut's own (Options > Controls > Configure Controller, Layout #1). FlatOut 2 uses the same
pad buttons; its own controls screen was not compared yet, so the names in its settings menu may differ from the game's.
Keys follow the pad's buttons, so they work whatever the game does with them, and can be changed in the settings menu
(Controls).

### The settings menu

Open it with **Back + Start** together on a controller, or **F1** (on a MacBook **fn+F1**) or **Cmd+,**. In a race the
game pauses behind it on its own pause menu. The menu has three parts, and a frame shows which one you are in:

- the **sections** on the left: Up and Down pick one, **A** (Enter) goes into it, **B** (Esc) closes the menu;
- the section's **settings**: Up and Down choose, Left and Right change, **B** (Esc) goes back to the sections;
- the **Exit Game / Close Menu** buttons: **RB** (E, Tab) jumps there from anywhere, **LB** (Q) back to the sections.

The mouse pointer shows only while the menu is open, and reaches everything. Under the list, the chosen setting says
what it does, what you will see and what to watch out for. Every setting changes at once; the menu is the same in both
games.

| Section | Setting | Choices (default in bold) |
|---|---|---|
| Graphics | Display mode | Window, **Full Screen** (F11 also switches it) |
| | Resolution Scale | 1x, 1.5x, **2x**, 2.5x, 3x, 4x, 5x, 6x, 7x, 8x |
| | Picture | **4:3** (the Xbox's), 16:9, Screen (your display's shape, up to 16:9): a wider view, the race HUD at the screen's edges |
| | Show FPS | **Off**, On (also **Cmd+Option+F**) |
| | FPS Corner, FPS Size | **Top left**, top right, bottom left, bottom right; Small, **Medium**, Large |
| | Anti-Aliasing | Off, **On** |
| | Anisotropic Filtering | Off, 2x, 4x, 8x, **16x** |
| | Square Pixels | Off, **On** (keeps the picture sharp at 16:9 and Screen) |
| | Gamma | **Original** (with FlatOut 2's own screen curve), Modern (brighter), Warm |
| | Effects (FlatOut only) | **Off**, Bloom. FlatOut 2 draws its own bloom |
| Sound | Master Volume | 0% to 100%, **100%** |
| Tweaks | 60 fps | **Off**, On. Changes the race a little: see Known issues |
| Controls | Keyboard as Controller | Off, **Without a controller**, Always |
| | Pad diagram, key list, Test controller and keys, Reset keys | |
| Other | Game files, Saves, Logs; About; Reset all settings; Exit Game | |

No Detail Distance or Reflections rows: in both games pushing the detail steps four times further and refreshing
reflections changed nothing that can be seen (the far plane and fog decide it, and the reflections are pictures that
come with each track). Proofs: [docs/settings-audit.md](docs/settings-audit.md) (FlatOut),
[docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md) (FlatOut 2).

### Saving and quitting

The game saves the way it always did, in its menus (profiles, Career). To quit, use **Exit Game** in the settings menu,
**Cmd+Q**, or close the window. Progress since the last save is lost, as when an Xbox is switched off.

## Performance

Measured on a MacBook Pro M1 Pro (32 GB), 2026-12-17, in a race (Bay Amateur Run, seeded, the throttle held), nothing
else running:

| Setting | Frames | GPU time per frame | Graphics memory | Game speed |
|---|---|---|---|---|
| 1x (the Xbox's 640x480) | 30 fps, p99 33.9 ms, no stutters | 2.8 ms | 0.34 GB | 100.1 % |
| 4x | 30 fps, p99 33.9 ms, no stutters | 8 ms | 0.4 GB | 100.1 % |
| 8x | 30 fps, p99 33.9 ms, no stutters | 13 ms | 0.58 GB | 100.1 % |
| 4x, 16:9, effects on | 30 fps, p99 34.0 ms, no stutters | 9 ms | 0.45 GB | 100.1 % |
| 60 fps, 2x | 60 fps, p99 19.1 ms, no stutters | | | 100.1 % |
| 60 fps, 4x | 59.5 fps, p99 24.9 ms | | | 99.3 % |
| 60 fps, 8x | 58.4 fps, p95 29.1 ms | | | 96.8 % |

FlatOut 2, the same Mac, 2026-12-18, in a race (Pinegrove, seeded, the throttle held; the game lock held, nothing else
running; about 60 s of race per row):

| Setting | Frames | Peak memory (process) | Game speed |
|---|---|---|---|
| 1x | 30 fps, p99 34.0 ms, no stutters | 0.26 GB | 100.1 % |
| 4x | 30 fps, p99 34.1 ms, 1 stutter | 0.28 GB | 100.1 % |
| 8x | 29.8 fps, p99 34.5 ms, 12 stutters | 0.34 GB | 99.4 % |
| 4x, 16:9 | 30 fps, p99 34.3 ms, 10 stutters | 0.29 GB | 100.1 % |
| 60 fps, 2x | 60 fps, p99 17.6 ms, no stutters | 0.27 GB | 100.1 % |
| 60 fps, 4x | 59.8 fps, p99 17.6 ms, 12 stutters | 0.28 GB | 99.8 % |
| 60 fps, 8x | 53.3 fps, p99 25.7 ms, 20 stutters | 0.34 GB | 86.1 % |

- The races are paced by frames, as on the Xbox: a Mac that cannot draw a frame in time makes the game slower, not just
  the picture. Choose a lower Resolution Scale if the FPS counter shows less than 30 (or 60 with the 60 fps tweak; on
  an M1 Pro 60 fps holds at 2x and nearly at 4x in both games; at 8x FlatOut 2 runs at 86 % speed).
- Each scale gives exactly the same race (checked frame by frame).
- The game process itself peaks at about 0.25 to 0.29 GB of memory. Install: 2 minutes 8 seconds.
- Older Macs (M1, M2 without Pro) and external displays were not measured.

## Known issues and limits

- **16:9 and Screen.** The Xbox versions draw 4:3 (FlatOut 2's own 16:9 mode cuts the top and bottom, so it is not
  used); this port widens the view at the sides, moves the race HUD to the screen's edges and keeps menus, the pause
  menu and results in a 4:3 panel in the middle. Races come out exactly as at 4:3. In FlatOut, particles (dust, sparks)
  at the wide sides are not drawn: drawing them would change the race. Movies stay 4:3. Split screen at 16:9 is not
  checked.
- **60 fps changes the race a little** (both games). The cars drive the same (the games' own 10 ms physics steps), but
  the games draw some random numbers once a picture, so crashes, debris and the other cars' race come out differently
  than at the Xbox's 30. Off by default.
- **FlatOut 2 cars can look very bright on their sunny side.** The car paint adds the track's own sun-light map on top
  of the reflection; the port draws it as the game sets it (checked against xemu's code, not yet against a real Xbox).
- **The loading bar looks broken.** The game moves it by time towards an estimated total, not by what is loaded; the
  Mac loads much faster than the Xbox, so the bar jumps and the screen closes before it fills. It shows a gap at its
  left end too. Cosmetic only.
- **FlatOut 2's settings-menu control names** are FlatOut's; its own controls screen was not compared.
- **Owner play tests (2026-12-17/18):** FlatOut four rounds with a pad (menus, Career races, settings, 60 fps, sound,
  Options, the three-part menu, the hidden pointer); FlatOut 2 two recorded races and a DMG play test (races, a stunt).
  The FlatOut 2 fixes from play test 4 (gender outline, menus after a stunt, race-load hang) are checked by scripted
  runs, not yet by the owner.
- **FlatOut 2 may hang at a race's loading screen** after stunts (seen once in play test 4). A likely cause is fixed, but
  the hang depends on timing and did not come back in scripted runs, so it is not proven fixed. Quit with Cmd+Q.
- **No release yet.** The DMG builds and installs both games (window and headless).
- Only the USA FlatOut disc and the USA/Europe FlatOut 2 disc.

## Your files

Everything is in `~/Library/Application Support/FlatOut/` and `~/Library/Application Support/FlatOut 2/` (`game/`,
`saves/` and `logs/` can be elsewhere if you changed them at install; `paths.ini` says where):

| File or folder | What |
|---|---|
| `install.json`, `paths.ini` | the installer's record; where the game's files, saves and logs are |
| `game/` | the disc's files (FlatOut: `default.xbe`, `flatout.bfs`, `data/`; FlatOut 2: `default.xbe`, `flatout2.bfs`, `Data/`) |
| `saves/` | the game's saves (`UDATA/454d0009/` or `UDATA/454d0020/`: profiles and options) |
| `player/` | `settings.ini` (the settings menu) |
| `cache/` | the shader cache |
| `logs/` | the game's log and the installer's logs |

## How it works

xboxrecomp's translator reads the game's `default.xbe` and writes its functions as C; Apple's compiler builds them for
ARM. A runtime stands in for the Xbox (kernel, NV2A graphics, audio, USB pad); this project's Metal renderer draws the
game's graphics commands. The game's timers follow its own frames at the Xbox's 30 fps (the step lock), so a race is the
same on every Mac and at every setting. Details: [docs/PORTING-flatout.md](docs/PORTING-flatout.md),
[docs/PORTING-flatout2.md](docs/PORTING-flatout2.md).

One repository holds both games: the engine (`engine/`), the settings menu (`overlay/`) and the installer
(`installer/`) are shared; each game has its own folder under `games/` (hooks, settings table, step lock, tests).

## Build from source

On an Apple Silicon Mac with macOS 15+, Apple's Command Line Tools, [Homebrew](https://brew.sh) and your own disc image:

```sh
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6'
python3 mac/copy_disc.py --game flatout <your .iso> game/flatout   # the disc's files
tools/build_deps.sh                   # SDL3 + sdl2-compat -> build/deps
GAME_XBE=game/flatout/default.xbe tools/build_release.sh flatout   # translate and build -> build/release/flatout
tools/smoke.sh flatout                # boot check
tools/play.sh flatout                 # play this build (its own player folder)
# FlatOut 2: the same with flatout2 and its disc
tools/make_dmg.sh <FlatOut .iso> <FlatOut 2 .iso>   # the installer DMG, checked by tests/dmg_no_game_code.sh
installer/test.sh                     # the installer's tests (temp folders only)
```

Diagnostics: `RECOMP_FPS_LOG=1` (frame and GPU times), `RECOMP_FRAME_CSV=<file>`; race proofs `FO1_SEED`,
`FO1_PAD_STEPS`, `FO1_STEP_LOG`, `FO1_PAD_RECORD` / `FO1_PAD_REPLAY`, `FO1_SHOT_STEPS` (FlatOut 2: `FO2_`); record a
race to replay it: `tools/record_race.sh`; the installer without a window:
`FLATOUT_NO_UI=1` with `FLATOUT_IMPORT_ISO=<image>`, `FLATOUT_GAME=flatout` and `FLATOUT_INSTALL_DIR=<folder>`. Full
list: [AGENTS.md](AGENTS.md) and [docs/PORTING-flatout.md](docs/PORTING-flatout.md).

## Documentation

| Document | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [docs/PORTING-flatout.md](docs/PORTING-flatout.md) | how FlatOut was ported: each problem, its cause, the fix and the evidence; licence blockers |
| [docs/PORTING-flatout2.md](docs/PORTING-flatout2.md) | the same for FlatOut 2 |
| [docs/settings-audit.md](docs/settings-audit.md), [docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md) | how each setting was proven in the running game |
| [AGENTS.md](AGENTS.md) | for developers and coding agents working on this repository |
| [porting kit](https://github.com/sanyokkua/porting-kit) | the method, the installer and settings-menu templates, the lessons |

## Thanks

| Project | Author | What it gives this port | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | the Xbox translator and runtime | MIT |
| [nfsu1-sw](https://github.com/antoxa2584x/nfsu1-sw) | antoxa2584x | lifter and runtime fixes that remain in the shared engine | no license file; used with credit under GPL-3.0-or-later |
| [nfsu2-ios](https://github.com/myUdav4iik/nfsu2-ios) | myUdav4iik | generic engine changes that remain in `engine/xboxrecomp` | no license file; as above |
| [flatout2-sw](https://github.com/antoxa2584x/flatout2-sw) | antoxa2584x | facts on where FlatOut 2 needed work (no code taken) | MIT |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | the audio chip in xboxrecomp | LGPL-2.1-or-later |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | draws the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | the settings menu's font | Apache-2.0 |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reads the x86 code for the translator | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, input, controllers, sound | Zlib |

Other ports in this series: [NFS Underground](https://github.com/sanyokkua/nfsu-xbox-port),
[NFS Underground 2](https://github.com/sanyokkua/nfsu2-xbox-port).

## License

GPL-3.0-or-later as a whole ([LICENSE](LICENSE), [NOTICE](NOTICE)); files written for this project are MIT. Details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Legal notice

Unofficial fan project, not affiliated with or endorsed by Bugbear Entertainment, Empire Interactive, Vivendi or
Microsoft. *FlatOut* and *FlatOut 2* are trademarks of their owners; Xbox is a trademark of Microsoft. This repository contains no game
code and no game data.
