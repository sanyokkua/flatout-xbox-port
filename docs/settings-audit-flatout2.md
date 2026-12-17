# Settings audit (FlatOut 2, Xbox, Mac port)

One line per row of the settings menu (`games/flatout2/options.cpp`; the shared rows are in
`games/common/engine_rows.inc`, the kit's core adds the Controls and Other pages). The rule: a setting may only make the
game better, never worse; what cannot be proven is off by default and marked experimental; the original stays; choices
rise from left to right, the original or off first. Status words: `proven`, `partly` (what is missing is named),
`not proven`. Audit of 2026-12-18 on a MacBook Pro M1 Pro, macOS 27. FlatOut's own audit: [settings-audit.md](settings-audit.md).

## 1. Method

- **Throwaway HOME** for every run; the game files are a copy of the disc in scratch.
- **The seeded race route** ([PORTING-flatout2.md](PORTING-flatout2.md), "Game clock"): a new profile, Career, the
  first car, the first race (Pinegrove), step lock on (the default), `FO2_SEED=1234`, the same pad script by race batch
  (`FO2_PAD_STEPS`: A presses through the start, throttle, a short steer at batch 800, throttle). Each run writes a step
  log (`FO2_STEP_LOG`): the race batch, the race clock, the twister index and state hash, and each car's position.
- **Replay proof:** a run with one row changed is compared with the default run line by line on the race batch, the
  race clock, the twister and every car's position. Car object addresses (the heap moves when a setting takes more
  memory) and car-memory hashes (they hold such pointers) are left out. Identical over the whole run means the row does
  not change the race.
- **Pictures at fixed race steps** (`FO2_SHOT_STEPS=400,700,1500`): the frame drawn after that race batch;
  `RECOMP_SHOT_PRESENTED=1` takes the picture as shown, after the effects, for the rows that act there.

## 2. Replay results (2026-12-18, build `a30517c`)

| Row changed (value) | Compared race batches | Result |
|---|---|---|
| Resolution Scale (4x) | 2,654 | identical |
| Anti-Aliasing (Off) | 2,664 | identical |
| Anisotropic Filtering (Off) | 2,664 | identical |
| Gamma (Warm) | 2,654 | identical |
| Effects (Bloom) | 2,654 | identical |
| Master Volume (0 %) | 2,664 | identical |
| Show FPS (On) | 2,664 | identical |
| Picture (Screen, 16:10 here) | 2,654 | identical |
| Picture (16:9), edge HUD (2026-12-17, run fo2hud) | 2,369 | identical |
| A 400 ms host stall (not a row; 2026-12-17) | whole race | identical |
| 60 fps (On), pad script by game time (`FO2_PAD_MS=1`) against the same at 30 | 2,458 equal race clocks | **differs** from the start (twister); all 8 cars equal for the first second, the other cars apart within 2 s; stated in the row's help |
| Owner's race 2 (pad record, replayed; not a row) | 11,540 | identical |

## 3. The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | host | both used in owner play tests | partly: no shots |
| Resolution Scale (`FO2_SCALE`) | 1x ... 8x, **2x** | renderer | replay identical at 4x; shot 2560x1920 at 4x against 1280x960 at 2x | proven |
| Picture (`RECOMP_SCREEN`) | **4:3**, 16:9, Screen | Hor+ (`hooks.c`, `common/wideview.c`) | replay identical at 16:9 and Screen; shots: wider track, HUD at the edges in races, menus 4:3 in the middle | proven |
| Show FPS (`RECOMP_FPS_COUNTER`), corner, size | **Off**, On | renderer overlay | replay identical | see section 4 |
| Anti-Aliasing (`FO2_FXAA`) | Off, **On** | renderer (post) | replay identical | see section 4 |
| Anisotropic Filtering (`FO2_ANISO`) | Off ... **16x** | renderer | replay identical; Off changes 23 to 32 % of the frame's bytes at batches 400 and 1,500 (blurrier road far ahead) | proven |
| Detail Distance (`FO2_LOD`) | **Original**, 2x, 4x | the LOD list append `0x1E0710` (`common/lod.c`) | section 5 | see section 5 |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | present pass; Original applies the game's own scan-out curve | replay identical | see section 4 |
| Effects (`RECOMP_EFFECTS`) | **Off**, Bloom | present pass | replay identical | see section 4 |
| 60 fps (`FO2_FPS60`, Tweaks) | **Off**, On | step lock: present interval 1 (`steplock.c`) | race clock 16.683 ms a frame from batch 300 (one vblank), 100 % speed; the race differs from 30 fps (above) | proven as "changes the race", stated in its help; off by default |
| Master Volume (`RECOMP_VOLUME`) | 0 ... **100 %** | APU output | replay identical | see section 4 |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | kit input | the owner's keyboard and pad races | partly |

Rows the game does not get: **Reflections** (the cars reflect cube maps loaded with the track,
`data/tracks/shared/cubemaps/`, as in FlatOut; the game renders none), **Square Pixels** (not ported).
