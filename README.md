# FlatOut and FlatOut 2 (Xbox) for Mac

**Work in progress. Not released.** Native Apple Silicon macOS versions of *FlatOut* (Xbox, 2005) and *FlatOut 2*
(Xbox, 2006), made by static recompilation. You will need your own disc image; this repository holds no game code or
data.

## Status

| Game | State |
|---|---|
| FlatOut (Xbox, USA) | boots, plays the intro movies, menus and Career races; races run at the Xbox's speed (step lock); saves work; settings menu with pause |
| FlatOut 2 (Xbox) | not started |

## Known issues and limits

- **16:9 and Screen are experimental.** FlatOut draws 4:3 only; this port widens the view (Hor+) and keeps the HUD and
  menus 4:3 in the middle. Particles (dust, sparks) at the wide sides are not drawn: drawing them would change the race.
- **No 60 fps.** The Xbox's 30 is the only frame rate.
- **Settings audit in progress** ([docs/settings-audit.md](docs/settings-audit.md)).
- **No release yet.** The DMG builds; the installer was checked headless only.
- Only the USA FlatOut disc.

## How it works

xboxrecomp's translator reads the game's `default.xbe` and writes its functions as C; Apple's compiler builds them for
ARM. A runtime stands in for the Xbox (kernel, NV2A graphics, audio, USB pad); this project's Metal renderer draws the
game's graphics commands. The game's timers follow its own frames at the Xbox's 30 fps, so a race is the same on every
Mac and at every setting. Details: [docs/PORTING-flatout.md](docs/PORTING-flatout.md).

## License

GPL-3.0-or-later as a whole ([LICENSE](LICENSE), [NOTICE](NOTICE)); files written for this project are MIT. Details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Legal notice

Unofficial fan project, not affiliated with or endorsed by Bugbear Entertainment, Empire Interactive, Vivendi or
Microsoft. *FlatOut* is a trademark of its owners; Xbox is a trademark of Microsoft. This repository contains no game
code and no game data.
