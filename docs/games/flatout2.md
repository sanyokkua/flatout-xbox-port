# Game notes: FlatOut 2 (Xbox)

Facts about this game for developers and AI agents. How each was found: [the log](../PORTING-flatout2.md).

## The game

| | |
|---|---|
| Developer, publisher | Bugbear Entertainment, Empire Interactive |
| Year | 2006 ([Wikipedia](https://en.wikipedia.org/wiki/FlatOut_2)) |
| Engine | Bugbear's own, as FlatOut (porting kit: `docs/engines/bugbear-flatout.md`), Lua 5.1, FMOD 3.75 |
| Original picture and speed | 640x480; one frame every two NTSC vblanks, about 30 a second; physics in steps of at most 10 ms |
| Files the port uses | `default.xbe` (the program), `flatout2.bfs` (one archive) and the folder `Data` |

## Supported discs

| Version | Works | Program | SHA-1 of the program |
|---|---|---|---|
| Xbox, USA and Europe (one disc), title id `0x454D0020` | yes | `default.xbe`, 3,428,352 bytes | `22936f1e5e4b71110a1cdc5a64bb65c96d192bfc` |
| other editions | no | another program | |

How the installer recognises the disc: the title id and the digests of the program's sections
([`games/flatout2/game.json`](../../games/flatout2/game.json), `mac/xbe_check.py`), not the digest of the whole file.

## What is special in this game

- **Clock.** One loop for menus and races, with an average over eight frames. The port gives it the Xbox's present interval
  ([log](../PORTING-flatout2.md#game-clock-and-step-lock)).
- **Race start.** The game carries a rest of the clock from the menus into the race. The port clears it, or two runs with the
  same start would differ.
- **Frame Rate 60** makes races come out differently, as in FlatOut ([log](../PORTING-flatout2.md#60-fps)).
- **Aspect Ratio.** The game has a 16:9 of its own that cuts the top and the bottom. The port does not use it: it widens five views
  at the sides and keeps the height.
- **Brightness.** The game sets its own screen curve; the **Gamma** choices come on top of it
  ([log](../PORTING-flatout2.md#picture-brightness-the-games-own-screen-curve)).
- **Bloom.** The game draws its own, so there is no Bloom setting.
- **Offline.** As FlatOut: no network cable. Xbox Live returns to the sign-in screen.
- **Saves:** `saves/xboxrecomp/UDATA/454d0020/`. **Settings file:** `player/settings.ini`.

## Traps

| What happens | Why | What to do |
|---|---|---|
| Wait for the Dolby movie never ends | The movie reader waits for one ring slot, and reads finish at once here | The hook also accepts a full slot |
| The car data differs between 4:3 and 16:9 by one word | A heap pointer moves with the wider view | Compare positions |
| A race once hung at its loading screen | Not proven | The log names the threads involved |

## Addresses and hooks

Valid only for the program above. All are read in the code; the hooks are active in every run of the game.

| What | Address |
|---|---|
| Game loop, state `+0x458` (1 menus, 2 race) | `sub_0006B1A0`, `[0x336598]` |
| Timer tick, average's tick | `sub_001DF210`, `sub_001DF460` |
| Average's reset (race start) | `sub_001DF380` |
| Present interval word | `0x24C93C` |
| World, race clock in ms | `[0x32293C]`, `+0x1107C` |
| Random state, start-up | `0x32AC8C`, `sub_001C2450` |
| Movie reader | `sub_000E01D0` |

## Fixes

| Problem | Cause | Fix | Log |
|---|---|---|---|
| Two runs of a race differed from the first step | the clock's rest and the loading screen's random numbers | clear and restart at the race start | [Race start](../PORTING-flatout2.md#race-start) |
| The HUD fell apart at 16:9 | pieces were moved one by one | groups move together | [HUD pieces](../PORTING-flatout2.md#hud-pieces-apart-in-a-wide-picture) |
| The app closed at Xbox Live | the game started the console's dashboard | the start is refused and the menu returns | [Xbox Live](../PORTING-flatout2.md#xbox-live-the-app-closed) |
| Stunts hung at the launch | a wrong flag in the translated bit reader gave a car part a NaN position | the translator keeps the flag's own result | [Stunts](../PORTING-flatout2.md#stunts-hung-at-the-launch) |
| White and grey blocks in the menu after a stunt | old render targets were still read after the game had reused their memory | a target whose memory the game overwrites is dropped | [Menu after a stunt](../PORTING-flatout2.md#menu-after-a-stunt) |
