# Game notes: FlatOut (Xbox)

Facts about this game for developers and AI agents. How each was found: [the log](../PORTING-flatout.md).

## The game

| | |
|---|---|
| Developer, publisher | Bugbear Entertainment, Empire Interactive |
| Year | 2004; North America 2005 ([Wikipedia](https://en.wikipedia.org/wiki/FlatOut_(video_game))) |
| Engine | Bugbear's own (porting kit: `docs/engines/bugbear-flatout.md`), Lua 5.0, FMOD 3.7x |
| Original picture and speed | 640x480, 4:3 only; one frame every two NTSC vblanks, about 30 a second; physics in steps of 10 ms |
| Files the port uses | `default.xbe` (the program), `flatout.bfs` (one archive) and the folder `data` |

## Supported discs

| Version | Works | Program | SHA-1 of the program |
|---|---|---|---|
| Xbox, USA, title id `0x454D0009` | yes | `default.xbe`, 2,973,696 bytes | `3757bfe280ec549482144adc1aee2e5eff005ca6` |
| other editions | no | another program | |

How the installer recognises the disc: the title id and the digests of the program's sections
([`games/flatout/game.json`](../../games/flatout/game.json), `mac/xbe_check.py`), not the digest of the whole file.

## What is special in this game

- **Clock.** Menus and races read a stopwatch once a frame and run whole 10 ms physics steps. The port gives that stopwatch
  the Xbox's present interval ([log](../PORTING-flatout.md#game-clock-and-step-lock)).
- **Random numbers.** One generator serves the physics, the other cars, damage, particles, sound and Lua. Anything that draws
  one number more changes the race.
- **Frame Rate 60** keeps the physics steps but draws some random numbers once a picture. So a race comes out differently. It is a
  Tweak, off by default ([log](../PORTING-flatout.md#60-fps)).
- **Aspect Ratio.** The game has no 16:9 of its own. The port widens six views at the sides and moves the race HUD to the edges.
- **Offline.** The game must believe that no network cable is connected. System Link ends in the game's own message, Xbox Live returns to its sign-in screen.
- **Saves:** `saves/xboxrecomp/UDATA/454d0009/`. **Settings file:** `player/settings.ini`.

## Traps

| What happens | Why | What to do |
|---|---|---|
| A wider view changed the race | The particle culler reads the camera's bounds, and particles use the shared random numbers | Give the culler the 4:3 bounds; the cost is no particles at the outer sides |
| Two runs at different scales differ in the car data | The cars' heap addresses move with Resolution Scale | Compare positions, not addresses |
| A race is 10 ms ahead at a high scale | Presents were counted, and their number between two clock reads depends on the Mac | Move the clock at the game's own frame reads |
| Drawing far objects in more detail changes nothing | The far plane and the fog decide what is seen | No Detail Distance setting ([audit](../settings-audit-flatout.md#settings-the-game-does-not-get)) |

## Addresses and hooks

Valid only for the program above. All are read in the code; the hooks are active in every run of the game.

| What | Address |
|---|---|
| Race loop's stopwatch | `sub_000A6850` |
| Timer object | `sub_0015D970` |
| Present interval word | `0x1C9E8C` |
| World, race clock in ms | `[0x2AE060]`, `+0xF24C` |
| Car: world matrix, position | `car+0x150`, `car+0x180` to `+0x188` |
| Random state, start-up | `0x3ACF58`, `sub_00144E10` |
| Controller read, `XInputGetState` | `sub_00272799` |
| Frustum builder | `0x160520` |
| 2D queue, rectangles and quads | `0x13D440`, `0x13D3F0` |
| Particle culler | `0x894A0` |

## Fixes

| Problem | Cause | Fix | Log |
|---|---|---|---|
| The speed depended on the Mac | the timers read the Mac's clock | Xbox step lock | [Game clock](../PORTING-flatout.md#game-clock-and-step-lock) |
| Engines too loud and harsh | the stand-in for the sound DSP added channels that the Xbox mixes down | the Xbox's stereo mix, a softer limiter | [Engine sound](../PORTING-flatout.md#engine-sound-cause-and-fix) |
| A movie stood still for ever | the sound chip reported an empty packet list as played, or a voice as finished, after the game had already used it again | the report is written only when it is still true | [Movies](../PORTING-flatout.md#movies-that-stand-still) |
| A changed Aspect Ratio did nothing until the next start | the end of a frame was looked for in a function that Swap does not call | the hook sits on D3D's Swap | [Picture shape](../PORTING-flatout.md#picture-shape-while-the-game-runs) |
| The game closed at Xbox Live | the console has no dashboard here | the sign-in screen returns to itself | [Xbox Live](../PORTING-flatout.md#xbox-live-and-system-link-offline) |
