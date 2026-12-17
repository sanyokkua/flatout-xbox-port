# FlatOut and FlatOut 2 (Xbox) for Mac

**Work in progress. Not released.** Native Apple Silicon macOS versions of *FlatOut* (Xbox, 2005) and *FlatOut 2*
(Xbox, 2006), made by static recompilation. You will need your own disc image; this repository holds no game code or
data.

## Status

| Game | State |
|---|---|
| FlatOut (Xbox, USA) | boots, plays the intro movies, menus and Career races; races run at the Xbox's speed (step lock); saves work; settings menu with pause |
| FlatOut 2 (Xbox) | not started |

## What you need

| | |
|---|---|
| Mac | Apple Silicon (M1 or newer). Intel Macs are not supported |
| macOS | 15 (Sequoia) or newer |
| Apple's Command Line Tools | needed to build the game on your Mac; the installer checks and tells you how to get them (`xcode-select --install`). Xcode itself is not needed |
| Disk space | about 1.4 GB after install (the game's files are 1.3 GB); about 3.5 GB free while installing |
| Memory | 8 GB is enough: in a race the game uses about 0.25 GB, plus 0.35 to 0.6 GB of graphics memory depending on the Resolution Scale (Apple Silicon shares one memory; [Performance](#performance)) |
| The game | your own disc image (ISO) of the **USA Xbox release** of *FlatOut*. Nothing of the game is included |

## Install

No release yet. When there is one:

1. Open the DMG and drag **FlatOut Installer** to Applications. It isn't notarized by Apple: the first time, macOS
   refuses; go to **System Settings > Privacy & Security**, click **Open Anyway** and confirm.
2. **Drop your disc image** on the window, or click Choose. The installer reads it and says which game it is before
   anything is written. One installer serves both games of this repository; other games and editions are refused.
3. **Check where it goes** (the app to Applications; game files, saves and logs to
   `~/Library/Application Support/FlatOut/`), then press **Install**. It copies the game's files, translates the game's
   program to C, compiles it and builds the app: about 2 minutes on an M1 Pro. You can stop at any time; it removes what
   it wrote.
4. **Play.** Opening the installer again offers **Play**, **Rebuild** (keeps saves and settings) and **Remove** (keeps
   your saves unless you tick the box).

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

The functions are the game's own (Options > Controls > Configure Controller, Layout #1). Keys can be changed in the
settings menu (Controls).

### The settings menu

Open and close it with **Back + Start** together on a controller, or **F1** (on a MacBook **fn+F1**) or **Cmd+,**. In a
race the game pauses behind it on its own pause menu. Under the list, the chosen setting says what it does, what you
will see and what to watch out for. Every setting changes at once.

| Section | Setting | Choices (default in bold) |
|---|---|---|
| Graphics | Display mode | Window, **Full Screen** (F11 also switches it) |
| | Resolution Scale | 1x, 1.5x, **2x**, 2.5x, 3x, 4x, 5x, 6x, 7x, 8x |
| | Picture | **4:3** (the Xbox's), 16:9, Screen (your display's shape, up to 16:9). Experimental: see Known issues |
| | Show FPS | **Off**, On (also **Cmd+Option+F**) |
| | FPS Corner, FPS Size | **Top left**, top right, bottom left, bottom right; Small, **Medium**, Large |
| | Anti-Aliasing | Off, **On** |
| | Anisotropic Filtering | Off, 2x, 4x, 8x, **16x** |
| | Gamma | **Original**, Modern (brighter), Warm |
| | Effects | **Off**, Bloom |
| Sound | Master Volume | 0% to 100%, **100%** |
| Tweaks | 60 fps | **Off**, On. Changes the race a little: see Known issues |
| Controls | Keyboard as Controller | Off, **Without a controller**, Always |
| | Pad diagram, key list, Test controller and keys, Reset keys | |
| Other | Game files, Saves, Logs; About; Reset all settings; Exit Game | |

No Detail Distance or Reflections rows: on FlatOut they changed nothing that can be seen
([docs/settings-audit.md](docs/settings-audit.md)).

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

- The races are paced by frames, as on the Xbox: a Mac that cannot draw a frame in time makes the game slower, not just
  the picture. Choose a lower Resolution Scale if the FPS counter shows less than 30 (or 60 with the 60 fps tweak; on
  an M1 Pro 60 fps holds at 2x and nearly at 4x).
- Each scale gives exactly the same race (checked frame by frame).
- The game process itself peaks at about 0.25 to 0.29 GB of memory. Install: 2 minutes 8 seconds.
- Older Macs (M1, M2 without Pro) and external displays were not measured.

## Known issues and limits

- **16:9 and Screen are experimental.** FlatOut draws 4:3 only; this port widens the view (Hor+) and keeps the HUD and
  menus 4:3 in the middle. Particles (dust, sparks) at the wide sides are not drawn: drawing them would change the race.
  Movies stay 4:3. Split screen at 16:9 is not checked yet.
- **60 fps changes the race a little.** The cars drive the same (the game's own 10 ms physics steps), but the game
  draws some random numbers once a picture, so crashes, debris and the other cars' race come out differently than at
  the Xbox's 30. Off by default.
- **The loading bar looks broken.** The game moves it by time towards an estimated total, not by what is loaded; the
  Mac loads much faster than the Xbox, so the bar jumps and the screen closes before it fills. It shows a gap at its
  left end too. Cosmetic only.
- **Owner play tests (2026-12-17):** three rounds with a pad (menus, Career races, settings, 60 fps, sound, Options).
- **No release yet.** The DMG builds and installs (window and headless).
- Only the USA FlatOut disc. FlatOut 2 is recognised by the installer but not ported yet.

## Your files

Everything is in `~/Library/Application Support/FlatOut/` (`game/`, `saves/` and `logs/` can be elsewhere if you
changed them at install; `paths.ini` says where):

| File or folder | What |
|---|---|
| `install.json`, `paths.ini` | the installer's record; where the game's files, saves and logs are |
| `game/` | the disc's files (`default.xbe`, `flatout.bfs`, `data/`) |
| `saves/` | the game's saves (`UDATA/454d0009/`: profiles and options) |
| `player/` | `settings.ini` (the settings menu) |
| `cache/` | the shader cache |
| `logs/` | the game's log and the installer's logs |

## How it works

xboxrecomp's translator reads the game's `default.xbe` and writes its functions as C; Apple's compiler builds them for
ARM. A runtime stands in for the Xbox (kernel, NV2A graphics, audio, USB pad); this project's Metal renderer draws the
game's graphics commands. The game's timers follow its own frames at the Xbox's 30 fps (the step lock), so a race is the
same on every Mac and at every setting. Details: [docs/PORTING-flatout.md](docs/PORTING-flatout.md).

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
tools/make_dmg.sh <your .iso>         # the installer DMG, checked by tests/dmg_no_game_code.sh
installer/test.sh                     # the installer's tests (temp folders only)
```

Diagnostics: `RECOMP_FPS_LOG=1` (frame and GPU times), `RECOMP_FRAME_CSV=<file>`; race proofs `FO1_SEED`,
`FO1_PAD_STEPS`, `FO1_STEP_LOG`, `FO1_PAD_RECORD` / `FO1_PAD_REPLAY`, `FO1_SHOT_STEPS`; the installer without a window:
`FLATOUT_NO_UI=1` with `FLATOUT_IMPORT_ISO=<image>`, `FLATOUT_GAME=flatout` and `FLATOUT_INSTALL_DIR=<folder>`. Full
list: [AGENTS.md](AGENTS.md) and [docs/PORTING-flatout.md](docs/PORTING-flatout.md).

## Documentation

| Document | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [docs/PORTING-flatout.md](docs/PORTING-flatout.md) | how FlatOut was ported: each problem, its cause, the fix and the evidence; licence blockers |
| [docs/settings-audit.md](docs/settings-audit.md) | how each setting was proven in the running game |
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
Microsoft. *FlatOut* is a trademark of its owners; Xbox is a trademark of Microsoft. This repository contains no game
code and no game data.
