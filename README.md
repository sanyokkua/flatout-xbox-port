# FlatOut and FlatOut 2 (Xbox) for Mac

*FlatOut* (Bugbear Entertainment, 2005) and *FlatOut 2* (2006), the original Xbox versions, running natively on Apple
Silicon Macs. One repository and one installer for both games.

![A Career race in the forest at Picture "Screen": the race HUD at the screen's edges](docs/screenshots/flatout/race-forest.jpg)

[Install](#install) · [Settings menu](#the-settings-menu) · [Performance](#performance) ·
[Known issues](#known-issues-and-limits) · [How it works](#how-it-works) · [Build from source](#build-from-source) ·
[Changelog](CHANGELOG.md)

**FlatOut and FlatOut 2: version 0.1.2** (not released yet; 0.1.1 is the latest release), one installer for both. Experimental, worked on when time allows; **not actively
supported**. You need your own disc image; this repository holds no game code or data.

## Contents

- [The game](#the-game)
- [This port](#this-port)
- [Screenshots](#screenshots)
- [What you need](#what-you-need)
- [Install](#install)
- [Play](#play): [controls](#controls), [the settings menu](#the-settings-menu), [saving and quitting](#saving-and-quitting)
- [Performance](#performance)
- [Your files](#your-files)
- [Known issues and limits](#known-issues-and-limits)
- [How it works](#how-it-works) and [architecture](#architecture)
- [Build from source](#build-from-source)
- [Documentation](#documentation)
- [Thanks](#thanks), [license](#license), [legal notice](#legal-notice)

## The game

*FlatOut* is a demolition racing game: old cars on dirt, gravel and tarmac tracks, where barrels, fences, tyre stacks
and the other cars break apart and stay on the road, and a hard enough crash throws the driver out through the
windscreen. The Career takes you through three classes of races, earning money for new cars and upgrades. Between the
races there are the bonus events, where the driver is the projectile: long jump, high jump and more.

*FlatOut 2* keeps that with three car classes (derby, race, street), derbies, oval arenas and twelve stunt events; the
Career buys cars and upgrades them part by part. Its Xbox version has split screen and Xbox Live; this port has no
network (below).

## This port

The game's own program, translated from the Xbox's x86 code into C and compiled for your Mac. **It is not an emulator:**
there is no virtual Xbox. The game runs as a normal Mac app, with the disc's own cars, tracks, music and movies. You bring
your own disc image; the installer builds the game on your Mac.

On top of the original it adds what makes it play well on a Mac:

- **The Xbox's own speed and physics**: the game's timers follow its own frames at the Xbox's 30 frames a second, so a
  race is the same on every Mac and at every setting (checked race step by race step). 60 fps is an optional tweak (it
  keeps the speed but changes the race a little: random events come out differently).
- **A sharper, wider picture**: 4:3, 16:9 or your screen's own shape (up to 16:9) with the race HUD at the screen's
  edges, up to 8x the Xbox's resolution, anti-aliasing, 16x texture filtering, a choice of gamma and an optional bloom.
- **A settings menu over the game**, opened with Back + Start or F1; in a race it pauses the game on its own pause menu.
  Every setting changes at once, with help on each.
- **Controllers and keyboard**: any controller macOS knows; the keyboard, with keys you can change.
- **An installer app** that checks your disc, builds the game and can rebuild or remove it later, keeping your saves.
  The same installer installs FlatOut 2.

Status of FlatOut, on an M1 Pro with macOS 27 and a controller (the owner played these, six rounds, 2026-12-17 to
2026-12-19):

| Area | Status |
|---|---|
| Boot, intro movies, menus, profiles | work |
| Career races, bonus events (long jump), the car dealer and garage | work, at 30 and at 60 fps |
| Saves (profiles, options, Career money after a race) | work |
| Sound: music, effects, Options > Audio volumes | work, including the engine sound, fixed after play test 5 and heard by the owner on 2026-12-19 |
| Picture 16:9 and Screen | race HUD at the screen's edges, menus in their 4:3 shape |
| Settings menu | every row checked in the running game: [docs/settings-audit.md](docs/settings-audit.md) |
| Installer | install, Stop, Rebuild and Remove checked headless from the DMG; the owner installed from the DMG for play test 4 |

Status of FlatOut 2, on the same Mac (seven owner play tests, 2026-12-17 to 2026-12-19; how each problem was found and
fixed: [docs/PORTING-flatout2.md](docs/PORTING-flatout2.md)):

| Area | Status |
|---|---|
| Boot, intro movies, menus, profiles | work |
| Career races, single events, Single Stunt (High Jump and others), Single Derby, the car shop and upgrade shop | work |
| Saves (profiles, Career money and cars) | work |
| Sound: music, effects | work, including the shared engine-sound fix (race engines about 5 dB quieter than earlier builds, as on the Xbox); heard by the owner on 2026-12-19 |
| Picture 16:9 and Screen | race HUD at the screen's edges, menus and popups in their 4:3 shape |
| Settings menu | every row checked in the running game: [docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md) |
| Xbox Live, Multiplayer | offline: Xbox Live ends at the game's own sign-in screen; Multiplayer offers Party Mode and Splitscreen |
| Installer | both games installed side by side from the DMG, headless (install, Rebuild, Remove, Stop) |

| Game | State |
|---|---|
| FlatOut (Xbox, USA) | **0.1.2** in test (0.1.1 released 2026-12-20) |
| FlatOut 2 (Xbox, USA/Europe) | **0.1.2** in test (0.1.1 released 2026-12-20) |

Only the **USA Xbox disc** of FlatOut and the **USA/Europe Xbox disc** of FlatOut 2 (title id 454D0020) work. Only Apple
Silicon Macs.

## Screenshots

| | |
|---|---|
| ![The title screen](docs/screenshots/flatout/title.jpg) | ![The car dealer](docs/screenshots/flatout/car-dealer.jpg) |
| The title screen | Career: the car dealer |
| ![Race start on a sunset circuit](docs/screenshots/flatout/race-start.jpg) | ![A crash into a yellow car](docs/screenshots/flatout/crash.jpg) |
| A race start, the race HUD at the screen's edges | Crashes leave their marks |
| ![Long jump: the driver flying past the 70 m board](docs/screenshots/flatout/ragdoll.jpg) | ![FINISH!](docs/screenshots/flatout/finish.jpg) |
| Bonus event: the long jump | Over the line |
| ![The settings menu, Graphics](docs/screenshots/flatout/settings-graphics.jpg) | ![Racing in the forest](docs/screenshots/flatout/race-forest.jpg) |
| The settings menu over the title screen | Lap 2 of 4, in first place |

Taken from the owner's play-test recording (2026-12-19) on an M1 Pro: full screen on its 16:10 display, Picture
"Screen", Resolution Scale 6x, Anti-Aliasing on, 16x filtering, Show FPS on (bottom right), 60 fps tweak on.

FlatOut 2:

| | |
|---|---|
| ![The main menu](docs/screenshots/flatout2/main-menu.jpg) | ![The upgrade shop](docs/screenshots/flatout2/upgrade-shop.jpg) |
| The main menu | Career: the upgrade shop |
| ![Race start in the forest, the countdown at 3](docs/screenshots/flatout2/race-start.jpg) | ![A speedway race in fifth place, beside a white car](docs/screenshots/flatout2/race-speedway.jpg) |
| A race start, the race HUD at the screen's edges | A speedway race, the opponent's portrait and health bar at the bottom left |
| ![High Jump: the driver flying through the frame](docs/screenshots/flatout2/ragdoll.jpg) | ![FINISH!](docs/screenshots/flatout2/finish.jpg) |
| Stunt: the high jump | Over the line in first place |
| ![The race summary with the rewards](docs/screenshots/flatout2/race-summary.jpg) | ![The settings menu, Graphics](docs/screenshots/flatout2/settings-graphics.jpg) |
| The race summary | The settings menu over the title screen |

From the owner's FlatOut 2 play-test recording (2026-12-19), the same Mac and settings (Show FPS small, bottom right).

## What you need

| | |
|---|---|
| Mac | Apple Silicon (M1 or newer). Intel Macs are not supported |
| macOS | 15 (Sequoia) or newer |
| Apple's Command Line Tools | needed to build the game on your Mac; the installer checks and tells you how to get them (`xcode-select --install`). Xcode itself is not needed |
| Disk space | FlatOut: about 1.4 GB after install (its files are 1.3 GB). About 3.5 GB free while installing. FlatOut 2: its files are 2.2 GB; the size after install and the free space needed while installing are not measured (the installer asks for 3.5 GB) |
| Memory | 8 GB is enough: in a race the FlatOut process peaks at 0.27 to 0.30 GB (1x to 4x) and 0.41 GB (8x with 60 fps), plus 0.34 to 0.58 GB of graphics memory depending on the Resolution Scale (Apple Silicon shares one memory; [Performance](#performance)). FlatOut 2's process peaks at 0.26 to 0.34 GB; its graphics memory is not measured |
| The game | your own disc image (ISO) of the **USA Xbox release** of *FlatOut* or the **USA/Europe Xbox release** of *FlatOut 2*. Nothing of the game is included |

## Install

1. **Download** `FlatOut-0.1.2.dmg` from [Releases](https://github.com/sanyokkua/flatout-xbox-port/releases/latest)
   and open it. **FlatOut Installer** runs right from the disk image: copying it to Applications is not needed. It is
   not a launcher: once a game is installed you can delete it; open it from the DMG again to update or remove a game.
   It isn't notarized by Apple, so the first time macOS refuses. Close that message (don't move it to the Trash), go to
   **System Settings > Privacy & Security**, click **Open Anyway** and confirm.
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

The mouse pointer shows only while the menu is open (over the game it is hidden at once, also when the mouse does not
move), and reaches everything. Under the list, the chosen setting says
what it does, what you will see and what to watch out for. Every setting changes at once; the menu is the same in both
games.

| Section | Setting | Choices (default in bold) |
|---|---|---|
| Graphics | Display mode | Window, **Full Screen** (F11 also switches it) |
| | Resolution Scale | 1x  640×480  SD, 1.5x  960×720  HD, 2x  1280×960  HD, 2.5x  1600×1200  Full HD, 3x  1920×1440  2K, 4x  2560×1920  2K, 5x  3200×2400  4K, 6x .. 8x (4K); **your display's best step** (below) |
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

**Resolution Scale** draws the game's 3D, the HUD and the menus at a multiple of the Xbox's 640×480; each choice shows
its size and tier. On the first run it starts at the best step for your display: the smallest that fills its height at
the 4:3 picture (5x on a 16" MacBook Pro, 4x on a 13" MacBook Air, 3x on a 1440p monitor, 2.5x on a 1080p one, 2x when
the display is unknown), never above the highest step that held 30 fps in a race on an M1 Pro: in both games that is
every step, up to 8x. The help under the list names the chosen picture and the best step for the display the
window is on. Once you choose a step it stays; **Reset all settings** goes back to the display's step.

![The settings menu at Resolution Scale: each choice with its size and tier, the help with the display's best step](docs/screenshots/flatout/settings-scale.jpg)

No Detail Distance or Reflections rows: in both games pushing the detail steps four times further and refreshing
reflections changed nothing that can be seen (the far plane and fog decide it, and the reflections are pictures that
come with each track). Proofs: [docs/settings-audit.md](docs/settings-audit.md) (FlatOut),
[docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md) (FlatOut 2).

### Saving and quitting

The game saves the way it always did, in its menus (profiles, Career). To quit, use **Exit Game** in the settings menu,
**Cmd+Q**, or close the window. Progress since the last save is lost, as when an Xbox is switched off.

## Performance

FlatOut, measured on a MacBook Pro M1 Pro (32 GB), 2026-12-17, in a race (Bay Amateur Run, seeded, the throttle held), nothing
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
- The game process itself peaks at 0.27 to 0.30 GB of memory in FlatOut at 1x to 4x, 0.41 GB at 8x with 60 fps (bench
  runs, 2026-12-17), and 0.26 to 0.34 GB in FlatOut 2. Install: 2 minutes 8 seconds.
- Older Macs (M1, M2 without Pro) and external displays were not measured.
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

## Known issues and limits

- **No reverb, and quieter than early builds.** This port's stand-in for the Xbox's sound DSP follows the Xbox's own
  stereo mix but runs no reverb. Since the engine-sound fix (2026-12-19: the engines were too loud and harsh at high
  revs) menus are about 4 dB and FlatOut 2's race engines about 5 dB quieter than before. Details:
  [docs/PORTING-flatout.md](docs/PORTING-flatout.md), "Engine sound: cause and fix".
- **One frame with a black triangle** was seen once, in the owner's recording, at a race start on a sunset circuit
  (race clock 0:05.11, 16:9, 6x): a large black wedge over the top-left of the picture for a single frame. Not
  reproduced or explained yet.
- **16:9 and Screen.** The Xbox version draws 4:3; this port widens the view at the sides, moves the race HUD to the
  screen's edges and keeps menus, the pause menu and results in a 4:3 panel in the middle. Races come out exactly as at
  4:3. Particles (dust, sparks) at the wide sides are not drawn: drawing them would change the race. Movies stay 4:3.
  Split screen at 16:9 is not checked.
- **60 fps changes the race a little.** The cars drive the same (the game's own 10 ms physics steps), but the game draws
  some random numbers once a picture, so crashes, debris and the other cars' race come out differently than at the
  Xbox's 30. Off by default.
- **The loading bar looks broken.** The game moves it by time towards an estimated total, not by what is loaded; the
  Mac loads much faster than the Xbox, so the bar jumps and the screen closes before it fills. It shows a gap at its
  left end too. Cosmetic only.
- **No network: Xbox Live and System Link do not work.** The port tells both games that no network cable is plugged in.
  FlatOut's System Link shows the game's own "The system link cable might be disconnected" message; Xbox Live in both
  games reaches the game's sign-in screen with only "New Account", and its offer to go to the Xbox Dashboard returns to
  that screen (there is no dashboard; until 2026-12-19 it closed the app). Split screen menus open; split-screen races
  were not played.
- **Only the USA FlatOut disc and the USA/Europe FlatOut 2 disc.**
- **FlatOut 2: after many stunts a race once hung at its loading screen** (owner, play test 4). Runtime faults found on
  the way were fixed (the interrupt level was read as memory), but they are not proven to be its cause; the hang did not
  come back in scripted runs, and it depends on timing. If it happens, the game's log names the threads involved.
- **FlatOut 2: cars look very bright on their sunny side.** Checked against the game's own shader and lighting data:
  the port draws what the game asks for. Not compared with a real Xbox picture.

## How it works

The Xbox runs the game's program, an x86 file called `default.xbe`, on an Intel CPU with Microsoft's kernel, an NVIDIA
graphics chip and an NVIDIA audio chip. A Mac has none of these, so:

- **The program is translated once, on your Mac.** xboxrecomp's translator reads `default.xbe`, finds FlatOut's 10,047
  functions (FlatOut 2's 11,540) and writes each as C. Apple's compiler turns that C into ARM code. The download holds
  none of the game.
- **A runtime stands in for the Xbox.** What the game asks of the Xbox's kernel (threads, files, saves, timers) is done
  with macOS. The memory layout is the Xbox's own, so the game's pointers work unchanged.
- **Graphics:** the game still writes the Xbox graphics chip's command lists. The runtime reads them and this project's
  Metal renderer draws them on your Mac's GPU at a higher resolution, with the picture effects on top.
- **The game clock (step lock):** the game's timers get the Xbox's frame time (two vblanks, 1001/30 ms) for each frame
  the game makes, so a race is the same on every Mac and at every setting.
- **Sound:** the Xbox's audio chip is emulated (xemu's code) and played through SDL.
- **Hand-written parts:** a few dozen functions are replaced or wrapped by hand (`games/flatout/hooks.c`, `view.c`,
  `pause.c`; `games/flatout2/hooks.c`, `pause.c`): the wide view and race HUD, the pause from the settings menu, the
  step lock, the XDK library functions that need the Mac (`engine/src/xdk/`), and places where a straight translation
  doesn't work.

### Architecture

From your disc to the app (once, when you install):

```mermaid
flowchart LR
    ISO["your disc image<br/>(FlatOut, Xbox, USA)"] -->|"read-only check"| GAME["the disc's files<br/>Application Support"]
    GAME -->|"default.xbe"| LIFT["xboxrecomp's translator<br/>(Python + Capstone)"]
    LIFT --> C["the game's code as C"]
    C --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["installer kit: the runtime, the Mac host,<br/>the game's hooks and the settings menu, compiled; SDL"] --> CLANG
    CLANG --> APP["FlatOut.app"]
```

While you play:

```mermaid
flowchart TB
    subgraph mac["Mac host (engine/src/apple, overlay/)"]
        EV["main thread: window, keyboard,<br/>controllers (SDL)"]
        MENU["settings menu (overlay/)"]
        PLAYER["player folder, settings.ini"]
    end
    subgraph game["the game (translated to C)"]
        CODE["the game's functions<br/>+ hand-written hooks (games/flatout)"]
    end
    subgraph runtime["Xbox runtime (engine/xboxrecomp)"]
        KRN["kernel: threads, files, saves, timers"]
        LOCK["step lock (engine/src/common)"]
        PAD["controller (USB pad)"]
        APU["audio chip (from xemu)"]
        PB["graphics command lists"]
    end
    EV --> PAD --> CODE
    EV -->|"Back+Start, F1"| MENU
    CODE --> KRN
    LOCK --> CODE
    CODE --> APU --> OUT["SDL sound"]
    CODE --> PB --> MTL["Metal renderer<br/>+ picture effects"]
    MENU -->|"drawn over the frame"| MTL
    MTL --> SCREEN["your screen"]
```

| Folder | What |
|---|---|
| `engine/` | shared by both games: the runtime and translator (`xboxrecomp/`), the Mac host (`src/apple/`), boot, pad and step lock (`src/common/`), the XDK library hooks (`src/xdk/`). It names no game |
| `games/flatout/`, `games/flatout2/` | one folder per game: hooks, wide view, pause, settings table, seeds, game facts (`game.json`) |
| `overlay/` | the porting kit's settings menu (Dear ImGui and the Roboto font) |
| `installer/`, `mac/` | the installer app (both games), its disc probe and the scripts it runs on your Mac (copy, build, icon, app) |
| `tools/` | for developers: dependencies, release build, boot check, benchmarks, race recording, the DMG, the publish check |
| `tests/` | the DMG holds no game code or data; the shared engine names no game |
| `docs/` | how each game was ported, the settings proofs, screenshots |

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
session to replay it: `tools/record_play.sh` (`--replay` compares); the installer without a window:
`FLATOUT_NO_UI=1` with `FLATOUT_IMPORT_ISO=<image>`, `FLATOUT_GAME=flatout` and `FLATOUT_INSTALL_DIR=<folder>`. Full
list: [AGENTS.md](AGENTS.md) and [docs/PORTING-flatout.md](docs/PORTING-flatout.md).

## Documentation

| Document | What |
|---|---|
| [CHANGELOG.md](CHANGELOG.md) | changes per version |
| [docs/PORTING-flatout.md](docs/PORTING-flatout.md) | how FlatOut was ported: each problem, its cause, the fix and the evidence; the engine sound review and fix; licence blockers |
| [docs/PORTING-flatout2.md](docs/PORTING-flatout2.md) | the same for FlatOut 2, with the Xbox Live fix |
| [docs/settings-audit.md](docs/settings-audit.md), [docs/settings-audit-flatout2.md](docs/settings-audit-flatout2.md) | how each setting was proven in the running game |
| [docs/screenshots/flatout/](docs/screenshots/flatout/), [docs/screenshots/flatout2/](docs/screenshots/flatout2/) | the screenshots above |
| [AGENTS.md](AGENTS.md) | for developers and coding agents working on this repository |
| [porting kit](https://github.com/sanyokkua/porting-kit) | the method, the installer and settings-menu templates, and the lessons from this and the other ports |

## Thanks

To everyone whose work this is built on:

| Project | Author | What it gives this port | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | the Xbox translator and runtime | MIT |
| [nfsu1-sw](https://github.com/antoxa2584x/nfsu1-sw) | antoxa2584x (Anton Artemov) | how an Xbox game is translated, and the lifter and runtime fixes that remain in the shared engine (the kernel and timing code are rewritten and ours) | no license file; used with credit under this project's GPL-3.0-or-later |
| [nfsu2-ios](https://github.com/myUdav4iik/nfsu2-ios) | myUdav4iik | generic engine changes in `engine/xboxrecomp`, as far as they remain (the renderer and Mac host here are written from scratch) | no license file; as above |
| [nfsu1-android](https://github.com/cherepavel/nfsu1-android) | cherepavel | ideas behind runtime fixes in the shared engine (our code is written from descriptions) | GPL-3.0-or-later |
| [flatout2-sw](https://github.com/antoxa2584x/flatout2-sw) | antoxa2584x | facts on where FlatOut 2 needed work (no code taken) | MIT |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | the audio chip in xboxrecomp | LGPL-2.1-or-later |
| [reUndr-ps5](https://github.com/bystritskiy/reUndr-ps5) | bystritskiy | the idea of the disc check by the executable's section digests | MIT |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | draws the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | the settings menu's font | Apache-2.0 |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reads the x86 code for the translator | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, input, controllers, sound | Zlib |

Other ports in this series: [NFS Underground](https://github.com/sanyokkua/nfsu-xbox-port),
[NFS Underground 2](https://github.com/sanyokkua/nfsu2-xbox-port).

## License

GPL-3.0-or-later as a whole ([LICENSE](LICENSE), [NOTICE](NOTICE)). The installer, the settings menu, the game folders and
the parts of `engine/` written for this project (named in [NOTICE](NOTICE)) are MIT. The files of nfsu1-sw and nfsu2-ios
that remain keep their authorship and have no license file upstream; [docs/PORTING-flatout.md](docs/PORTING-flatout.md)
("GPL and licence blockers") lists them. **If you reuse this code, keep the credit to those projects and their links.**
xboxrecomp's xemu parts stay under the LGPL-2.1: the installer links them on your Mac, so they can be relinked with your
own versions. The license texts are in [LICENSES/](LICENSES/) and in the installer; details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Legal notice

Unofficial fan project, not affiliated with or endorsed by Bugbear Entertainment, Empire Interactive, Vivendi or
Microsoft. *FlatOut* and *FlatOut 2* are trademarks of their owners; Xbox is a trademark of Microsoft. This repository and
its releases contain no game code and no game data: you need your own legally obtained copy of the game, and the game is
built from it on your own Mac.
