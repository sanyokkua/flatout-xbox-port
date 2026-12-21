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
| Square Pixels (Off, at 16:9) and On at 16:9 (build `326b596`) | 2,368 each | identical |
| Master Volume (50 %), Anti-Aliasing (Off), Gamma (Warm), Effects (Bloom), Show FPS (On), with presented shots (build `326b596`) | 2,368 each | identical |
| Detail Distance research (LOD distances x4, `FO2_LOD=400`; build `326b596`, not shipped) | 2,368 | identical |
| A 400 ms host stall (not a row; 2026-12-17) | whole race | identical |
| The Xbox Live fix (not a row; kernel only, 2026-12-19, runs lv_base / lv_fix) | 2,369 | identical (car heap addresses moved by 0x1000) |
| 60 fps (On), pad script by game time (`FO2_PAD_MS=1`) against the same at 30 | 2,458 equal race clocks | **differs** from the start (twister); all 8 cars equal for the first second, the other cars apart within 2 s; stated in the row's help |
| Owner's race 2 (pad record, replayed; not a row) | 11,540 | identical |

## 3. The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | host | both used in owner play tests | partly: no shots |
| Resolution Scale (`FO2_SCALE`) | 1x, 1.5x ... 8x (each "Nx  W×H  tier", base 640×480), **the display's best step for the chosen Picture (4:3 by default), capped at 8x** (since 0.1.2; was 2x; stored only once chosen) | renderer; labels, help, first-run step `games/common/scale_row.inc` | replay identical at 4x; shot 2560x1920 at 4x against 1280x960 at 2x; a recorded session replayed identical at every whole step 1x-8x; cap measured (section 5) | proven |
| Picture (`RECOMP_SCREEN`) | **4:3**, 16:9, Screen | Hor+ (`hooks.c`, `common/wideview.c`) | replay identical at 16:9 and Screen; shots: wider track, HUD at the edges in races, menus 4:3 in the middle | proven |
| Show FPS (`RECOMP_FPS_COUNTER`), corner, size | **Off**, On | renderer overlay | replay identical; presented shot at batch 400: the counter in its corner (mean difference 0.18 over the frame, the rest unchanged) | proven |
| Anti-Aliasing (`FO2_FXAA`) | Off, **On** | renderer (present) | replay identical; presented shot Off against On: mean difference 0.64, at the edges | proven |
| Anisotropic Filtering (`FO2_ANISO`) | Off ... **16x** | renderer | replay identical; Off changes 23 to 32 % of the frame's bytes at batches 400 and 1,500 (blurrier road far ahead) | proven |
| Square Pixels (`FO2_SQUARE`) | Off, **On** | renderer surfaces (`nv2a_post.m`); on by default before the row existed | replay identical Off and On at 16:9; presented shot at 16:9 Off against On: mean difference 1.23 (softer across when Off); at Screen on this 16:10 display the frame is 1,485 px wide at 2x instead of 1,280 | proven |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | present pass; Original applies the game's own scan-out curve | replay identical; Warm: presented frame 10.3 levels darker on average (mean 106.4 -> 96.1), blue lowest | proven (Modern not shot) |
| 60 fps (`FO2_FPS60`, Tweaks) | **Off**, On | step lock: present interval 1 (`steplock.c`) | race clock 16.683 ms a frame from batch 300 (one vblank), 100 % speed; the race differs from 30 fps (above); measured 60 fps at 2x, 59.8 at 4x, 53.3 at 8x (86 % speed) on an M1 Pro (README, Performance) | proven as "changes the race", stated in its help; off by default |
| Master Volume (`RECOMP_VOLUME`) | 0 ... **100 %** | APU output (before the soft limiter; since 2026-12-19 the limiter is linear up to 80 % of full scale) | replay identical at 0 % and 50 %; 20 s of race sound at 50 %: mean -18.5 dB against -16.1 dB, peak -8.4 against -6.7 dB (measured with the old limiter, which compressed loud parts at 100 %; not re-measured since) | proven |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | kit input | the owner's keyboard and pad races | partly |

Rows the game does not get:

- **Effects (Bloom).** FlatOut 2 draws its own bloom (its 160x120 glow targets appear as a race loads). The port's
  bloom pass ran in every race frame (`[post] scene effects ran in 600 of the last 600 frames`), but the presented
  frame was the same as without it to the last level (mean difference 0.00 at batch 400): the surface it picks is not
  the one shown. Not offered; FlatOut keeps the row.
- **Reflections.** The cars reflect cube maps loaded with the track (`data/tracks/shared/cubemaps/`, as in FlatOut). In a
  race the game creates eight 128x128 targets (one per car, likely the cars' shadows) and two 160x120 glow targets, no
  six-face cube target (`RECOMP_SURF_LOG=1`). Nothing to refresh.
- **Detail Distance.** The game's LOD steps go through one append (`0x1E0710`, the same code as FlatOut's `0x15ECE0`);
  `lods.ini` gives only the loose objects' ranges (0, 35, 60, 100 m; its static ranges and `plants.ini` are never read).
  Every LOD distance x4: the race identical, and the presented frames at batches 400, 700 and 1,500 differ by 0.00,
  0.02 and 0.00 % of their bytes (no visible change: the far objects already keep their detailed models within the fog
  and the far plane). A row that shows nothing is not offered; the hook was removed.

## 5. Resolution Scale: the first-run step and its cap (2026-12-21)

- First run: the display's best step at the default Picture (4:3), no higher than `GAME_SCALE_SMOOTH_MAX` (8): 5x on the
  M1 Pro's 3456×2234 display.
- Cap (30 fps rule: p99 at most 34 ms, no second under 28 fps in a race): every whole step 1x-8x passed in a replayed
  Career race under the game lock (p99 33.65 to 33.69 ms, lowest second 29 fps), every replay identical; at 8x the GPU's
  busiest frames took 30 ms. Table: PORTING-flatout2.md, "The settings menu and installer of every Xbox port".
- **Stored only when chosen** (2026-12-21, HP1 PORTING 3x): `settings.ini` holds only rows that differ from their
  default; an untouched `FO2_SCALE` is never written, so the first-run step follows the display and the Picture at
  every start (`game_table`: an untouched step is not stored and follows a 720p display; a saved Picture 16:9 on
  1600×1200 gives 2x, 4:3 2.5x). The labels show the Square Pixels width at 16:9 / Screen (16:9 1x = 853×480).
  Replays are unaffected (no game state; both recorded sessions replayed identical).
