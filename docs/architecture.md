# Architecture

How the port works. Building it: [Development](development.md). Facts about the games: [FlatOut](games/flatout.md), [FlatOut 2](games/flatout2.md).

## In short

Each game's program, `default.xbe`, is x86 code written for the Xbox. The installer translates it once into C and compiles
it for your Mac. Each game becomes its own app; the runtime, the settings menu and the installer are the same for both. The download holds none of the game. A runtime answers what the program asks of the console: files,
threads, saves, timers, graphics, sound and controllers. The memory layout is the Xbox's own, so the game's pointers work
unchanged. Hand-written code wraps a few dozen of the game's functions.

## From your disc to the app

Once, when the player installs:

```mermaid
flowchart LR
    ISO["disc image<br/>(FlatOut or FlatOut 2, Xbox)"] -->|"check, copy"| GAME["the disc's files"]
    GAME -->|"default.xbe"| RC["translator<br/>(Python, Capstone)"]
    RC --> SRC["the program as C"]
    SRC --> CLANG["clang<br/>(Command Line Tools)"]
    KIT["from the installer: runtime,<br/>settings menu, SDL"] --> CLANG
    CLANG --> APP["the app"]
    GAME -->|"title picture"| APP
```

## While you play

```mermaid
flowchart TB
    INPUT["main thread:<br/>window, keyboard, controllers (SDL)"] --> MENU["settings menu"]
    INPUT --> PAD["controller (USB pad)"]
    PAD --> CODE["the game's program<br/>and hand-written parts"]
    CODE --> SYS["system: files, threads, time, saves"]
    CODE --> GFX["graphics command lists"]
    CODE --> SND["audio chip, then SDL"]
    GFX --> MTL["Metal renderer and picture effects"]
    MTL --> SCREEN["screen"]
    MENU -->|"drawn over the frame"| MTL
```

## Parts

| Part | Where | What it does |
|---|---|---|
| Translator | `engine/xboxrecomp/tools/` | finds the program's functions and writes each as C |
| System | `engine/xboxrecomp/src/kernel/`, `engine/src/apple/` | the Xbox kernel on macOS; the window and the player folder |
| Graphics | `engine/xboxrecomp/src/nv2a_metal/` | reads the Xbox graphics chip's command lists and draws them with Metal. A shader is compiled when the game first needs it; the next start prepares all known ones before the game runs |
| Sound | `engine/xboxrecomp/src/apu/` | the Xbox audio chip (code from xemu), played through SDL |
| Game code | `games/flatout/`, `games/flatout2/` | hooks, picture shape, settings table, pause |
| Game clock | `engine/src/common/` | the step lock: both games get the Xbox's frame time |
| Settings menu | `overlay/`, `games/<id>/options.cpp` | the menu over the game |
| Installer | `installer/`, `mac/` | the installer app and the steps it runs |

The files listed in `kit.lock` are the porting kit's and are the same in every port.

## Different from the console

- **Speed:** the game's timers get the Xbox's own time for each frame (two NTSC vblanks), and frames are paced to a 60 Hz
  clock. That gives 30.00 frames a second, 0.1 % faster than an Xbox.
- **Picture:** higher resolution, a wider shape, and optional effects.
- **Added:** the settings menu.
- **Missing:** Xbox Live and System Link. The games are told that no network cable is connected. The Xbox's reverb.
