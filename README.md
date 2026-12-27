<p align="center"><img src="docs/screenshots/flatout/logo.webp" alt="FlatOut title screen" width="320"> <img src="docs/screenshots/flatout2/logo.webp" alt="FlatOut 2 title screen" width="320"></p>

# FlatOut and FlatOut 2 for Mac

*FlatOut* and *FlatOut 2* (Xbox, 2004 and 2006) as native apps for Apple Silicon Macs.

**[Download](https://github.com/sanyokkua/flatout-xbox-port/releases/latest)** · [Install](#install) · [Controls and settings](#controls-and-settings) · [Player guide](docs/player-guide.md) · [Problems?](docs/troubleshooting.md)

More games ported to the Mac are on this site: **[Mac Game Ports](https://sanyokkua.github.io/porting-kit/)**

> [!IMPORTANT]
> This is an unofficial fan project, made in free time. No game files are included: you need your own copy of each game.

| Game | Year | Developer | Status | More |
|---|---|---|---|---|
| FlatOut | 2004 | Bugbear Entertainment | **Playable** | [Game notes](docs/games/flatout.md) |
| FlatOut 2 | 2006 | Bugbear Entertainment | **Playable** | [Game notes](docs/games/flatout2.md) |

Publisher: Empire Interactive. Ported from: Xbox. Runs on Macs with Apple Silicon (M1 or newer) and macOS 15 or newer. Version 0.1.4.

## About

You race old cars on dirt and tarmac. Fences, tyre stacks and the other cars break apart, and a hard crash throws the driver through the windscreen. A Career earns money for cars and upgrades. There are also derbies, and stunts such as the high jump, where the driver is the projectile. FlatOut 2 has more kinds of both.

This port turns the original Xbox programs into Mac programs. It is not an emulator. An installer on your Mac builds each game from your own disc image. The tracks, cars, music and movies come from your disc. By default the races run at the Xbox's own speed, with its physics.

What is added:

- a sharper picture, up to 8 times the original resolution;
- a wide picture that shows more of the track at the sides: 16:9 or the shape of your screen;
- a settings menu over the game, with brightness, smoother edges, a sharper road and an optional 60 fps;
- one installer for both games;
- Xbox, PlayStation and many other controllers, or the keyboard.

The project is worked on when there is free time, so answers and fixes can take a while.

## Screenshots

<details open><summary>FlatOut</summary>

| | |
|---|---|
| ![The menu for a new profile, with a wrecked car in the woods behind it](docs/screenshots/flatout/01-menu-profile.webp) | ![Three battered cars side by side at the start, the countdown shows 2](docs/screenshots/flatout/02-gameplay-start.webp) |
| First menu | The start of a race |
| ![A small hatchback slides through a corner past the tire stacks](docs/screenshots/flatout/03-gameplay-corner.webp) | ![The driver lies in the air beside a wall after a crash](docs/screenshots/flatout/04-gameplay-thrown-driver.webp) |
| In the first corner | The driver was thrown out of the car |
| ![The settings menu open over the game, on the Graphics page](docs/screenshots/flatout/05-settings-graphics.webp) | |
| Settings menu | |

</details>

<details><summary>FlatOut 2</summary>

| | |
|---|---|
| ![The profile menu with the entry Create New Profile](docs/screenshots/flatout2/01-menu-profile.webp) | ![A battered car behind the field on a dirt road in the woods](docs/screenshots/flatout2/02-gameplay-start.webp) |
| Profile menu | The start of a race |
| ![The car speeds up on the dirt road, a red barrier lies beside the track](docs/screenshots/flatout2/03-gameplay-dirt-road.webp) | ![The car stands beside the track after a crash into the barrier](docs/screenshots/flatout2/04-gameplay-crash.webp) |
| On the dirt road | After a crash |
| ![The settings menu open over the game, on the Graphics page](docs/screenshots/flatout2/05-settings-graphics.webp) | |
| Settings menu | |

</details>

**The macOS security warning.** It comes once, when you open the installer ([what to do](docs/troubleshooting.md#macos-blocks-the-installer)). The picture is an example: your installer has another name.

<img src="docs/screenshots/macos/2-open-anyway.webp" width="260" alt="macOS asks whether to open the installer, with the buttons Open Anyway and Done">

**Resolution Scale** in FlatOut, the same place:

| 1x (original) | 2x | 4x |
|---|---|---|
| ![A race at 1x](docs/screenshots/flatout/compare-scale-1x.webp) | ![The same place at 2x](docs/screenshots/flatout/compare-scale-2x.webp) | ![The same place at 4x](docs/screenshots/flatout/compare-scale-4x.webp) |

**Aspect Ratio** in FlatOut, the same place:

| 4:3 (original) | 16:9 |
|---|---|
| ![A race in 4:3](docs/screenshots/flatout/compare-picture-4x3.webp) | ![The same place in 16:9, with more of the track at the sides](docs/screenshots/flatout/compare-picture-16x9.webp) |

## Install

**You need:**

- a Mac with Apple Silicon and macOS 15 or newer;
- your own disc image (ISO) of the game, in the version shown in the table, or a folder copied from that disc;
- Apple's free Command Line Tools. The installer tells you if they are missing and how to get them.

| Game | Version that works | Free disk space |
|---|---|---|
| FlatOut | Xbox, **USA** | 3.5 GB |
| FlatOut 2 | Xbox, **USA/Europe** | 3.5 GB |

**Steps:**

1. Download [`FlatOut.dmg`](https://github.com/sanyokkua/flatout-xbox-port/releases/latest/download/FlatOut.dmg), always the newest version, and open it. What is new and the checksum: [Releases](https://github.com/sanyokkua/flatout-xbox-port/releases/latest).
2. Open the installer in the window that appears. macOS blocks it the first time, because the app is not checked by Apple. Close the message, open **System Settings > Privacy & Security**, scroll down and click **Open Anyway** ([steps with pictures](docs/troubleshooting.md#macos-blocks-the-installer)).
3. Drop your disc image on the window. The installer shows which game it found. Click **Continue**.
4. Check the folders, click **Install** and wait. It takes about 6 minutes for FlatOut and 9 minutes for FlatOut 2 on an M1 Pro, and a busy Mac takes longer.
5. Play. The game is in your Applications folder. For the other game, open the installer again, click **Install another game…** and drop its disc image.

To update, download the new installer, open it and choose **Rebuild**. To remove a game, open the installer and choose **Remove**. Your saves are kept unless you choose to delete them. More: [Player guide](docs/player-guide.md#update-and-remove).

## Controls and settings

| Action | Controller (Xbox / PlayStation) | Keyboard |
|---|---|---|
| Throttle | Right trigger (R2) | W |
| Brake, reverse | Left trigger (L2) | S |
| Steer | Left stick | A, D or left and right arrows |
| Handbrake; select | A (Cross) | Space or Return |
| Nitro; back | B (Circle) | Left Shift or Esc |
| Gear up, down | Y, X (Triangle, Square) | E, Q |
| Look back; reset car | RB, LB (R1, L1) | B, R |
| Camera | Back (Share) | C |
| Pause | Start (Options) | P |
| **Open the settings menu** | **Back + Start** (Share + Options) | **F1** or **Cmd+,** |

On a MacBook, press **fn+F1**.

The settings menu opens over the game, and most changes work at once. Each setting has a short explanation.

| Section | What you can change |
|---|---|
| Graphics | full screen, resolution, picture shape, FPS counter, edges and road sharpness, brightness, colors, HDR, bloom (FlatOut) |
| Sound | master volume, mute |
| Controls | keyboard use and keys, controller test |
| Tweaks | frame rate |
| Other | open the folders with game files, saves and logs; reset all settings |

All settings, saves and folders are described in the [Player guide](docs/player-guide.md).

## Known issues

- Xbox Live and System Link (play over a local network) do not work. The port is offline.
- A high Resolution Scale can make the whole game run slower, most with 60 fps. Choose a lower one.
- The optional 60 fps changes how races come out. Leave it off for the Xbox's own behaviour.
- FlatOut's loading bar jumps and closes before it is full.
- The Xbox's echo effect is missing in the sound.

Full list and solutions: [Troubleshooting](docs/troubleshooting.md).

## Build the installer yourself

You need the items from [Install](#install), plus [Homebrew](https://brew.sh).

```sh
git clone https://github.com/sanyokkua/flatout-xbox-port.git
cd flatout-xbox-port
brew install cmake ninja
python3 -m venv .venv && .venv/bin/pip install 'capstone<6'
tools/build_deps.sh
for id in flatout flatout2; do
  /usr/bin/python3 -IB mac/copy_disc.py --game $id <disc image of $id> game/$id
  GAME_XBE=game/$id/default.xbe tools/build_release.sh $id
done
tools/make_dmg.sh <FlatOut disc image> <FlatOut 2 disc image>
```

The installer needs both games. The last command writes it (`.dmg`). Each step, tests and debugging: [Development](docs/development.md).

## What is in this repository

| Folder | What is inside |
|---|---|
| `games/flatout/`, `games/flatout2/` | code and settings made for each game |
| `engine/` | the replacement for the Xbox: system, graphics, sound, controllers |
| `overlay/` | the settings menu |
| `installer/`, `mac/` | the installer and the steps it runs on your Mac |
| `tools/`, `tests/` | build tools and checks |
| `docs/` | documentation |

| Document | For |
|---|---|
| [Player guide](docs/player-guide.md) | all controls and settings, saves, folders, update, remove |
| [Troubleshooting](docs/troubleshooting.md) | known issues, solutions, how to report a problem |
| [Architecture](docs/architecture.md) | how the port works |
| [Development](docs/development.md) | build, run, test, release |
| Game notes: [FlatOut](docs/games/flatout.md), [FlatOut 2](docs/games/flatout2.md) | supported discs and checksums, facts about the games, fixes |
| [All documents](docs/README.md) | the full list, with the notes about each game |
| [Changelog](CHANGELOG.md) | what changed in each version |

This port is made with the [porting kit](https://github.com/sanyokkua/porting-kit), shared by all ports in this series.

## Credits

| Project | Author | Used for | License |
|---|---|---|---|
| [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) | sp00nz | translating the Xbox program and running it on a Mac | MIT |
| [xemu](https://github.com/xemu-project/xemu) | xemu team | sound chip | LGPL-2.1-or-later |
| [Capstone](https://github.com/capstone-engine/capstone) | Capstone team | reading the Xbox program | BSD-3-Clause |
| [SDL](https://github.com/libsdl-org/SDL), [sdl2-compat](https://github.com/libsdl-org/sdl2-compat) | SDL team | window, sound, controllers | Zlib |
| [Dear ImGui](https://github.com/ocornut/imgui) | Omar Cornut | drawing the settings menu | MIT |
| [Roboto](https://fonts.google.com/specimen/Roboto) | Google | font of the settings menu | Apache-2.0 |

Full list with license texts: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## License

The project is under the [MIT license](LICENSE), except the sound chip files from xemu, which are under [LGPL-2.1-or-later](LICENSES/LGPL-2.1-xemu.txt). Details: [NOTICE](NOTICE). The license covers this project's code only, not the game.

## Legal notice

This project is not affiliated with or endorsed by Bugbear Entertainment, Empire Interactive, Vivendi or Microsoft. *FlatOut* and *FlatOut 2* are trademarks of their owners. Xbox is a trademark of Microsoft. All other trademarks belong to their owners.

This repository and its downloads contain no game code and no game files. You need your own legally obtained copy of the game. Please do not ask for game files.
