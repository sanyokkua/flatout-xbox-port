# Settings audit (FlatOut, Xbox, Mac port)

One line per row of the settings menu (`games/flatout/options.cpp`; the kit's core adds the Controls and Other pages).
The rule: a setting may only make the game better, never worse; what cannot be proven is off by default and marked
experimental; the original stays; choices rise from left to right, the original or off first (checked for every row
by `game_table_test`, which uses the kit's `row_order_problem`). Status words: `proven`, `partly` (what is missing is
named), `not proven`. Audit started 2026-12-17 on an Apple M-series Mac, macOS 27; brought up to date for the 0.1.0
release on 2026-12-19 (no new runs that day: the figures come from the runs named).

## 1. Method

- **Throwaway HOME** for every run; the game files are a copy of the disc in scratch.
- **The seeded race route** (`docs/PORTING-flatout.md`, "Game clock"): Career, Bay Amateur Run, step lock on (the
  default), `FO1_SEED=1234`, the same pad script by race batch (A at batch 20, throttle, a short steer, throttle). Each
  run writes a step log (`FO1_STEP_LOG`): the race clock, the twister index and state hash, and each car's position.
- **Replay proof:** a run with one row changed is compared with the 1x default run line by line (positions, race
  clock, twister). Identical over the whole run means the row does not change the race.
- **Pictures at fixed race steps** (`FO1_SHOT_STEPS=150,600,1200,2000`, `FO1_SHOT_DIR`): the frame drawn after that
  race batch, so two settings can be compared at the same moment of the same race.

## 2. Replay results

| Row changed (value) | Compared race batches | Result |
|---|---|---|
| Resolution Scale (4x) | 3,019 | identical (run lockD) |
| Anti-Aliasing (On) | 3,028 | identical |
| Anisotropic Filtering (16x) | 3,018 | identical |
| Effects (Bloom + AO; the choice was removed later, see the Effects row) | 3,018 | identical |
| Gamma (Warm) | 3,009 | identical |
| Master Volume (0 %) | 3,018 | identical |
| Show FPS (On) | 3,018 | identical |
| Picture 16:9, first version (every view widened) | 3,009 | **differs**: the twister 3 numbers apart at batch 311, positions from batch 330 |
| Picture 16:9, particle cull kept 4:3 (shipped; again with exact stock bounds, run vwide3) | 3,018 / 3,009 | identical |
| Detail research, object cull x4 (`FO1_DETAIL=400`, no row; run vdet4b, after the argument fix) | 3,009 | identical |
| A 400 ms host stall at batch 500 (not a row) | 3,004 | identical |
| After the second flag-join lifter fix (relift, 2026-12-17), pad script by game time: Resolution Scale 4x; a 400 ms stall at batch 500 | 3,018; 3,009 | identical to 1x (runs p30_4x, p30_stall) |
| After seeding the Settings writer `sub_00040530` (relift, 2026-12-17): the 1x race against the one before | 3,009 | race clock, twister and every car's position identical; that one run's car-memory hash differed from batch 110. Two later runs (after the step lock moved to shared code) are byte-identical to the race from before the seed, hashes included, and to each other (one with a 479 ms host hitch): the one run's difference is not reproduced and not explained |
| 60 fps (On), pad script by game time (`FO1_PAD_MS=1`) against the same at 30 | 2,869 equal race clocks | **differs** from the start (twister); stated in the row's help |
| Square Pixels (Off, at 16:9; 2026-12-18, build `326b596`) | 3,008 | identical |
| Detail Distance research: every LOD distance x4 (`FO1_LOD=400`, not shipped; 2026-12-18) | 2,994 | identical |
| Picture 16:9 with the race HUD at the edges and the wide view's widget joining (2026-12-18, run a1_w169b against a1_w43) | 2,994 | identical |

Resolution Scale 8x was not compared: on the test Mac it runs far below real time, and the route script presses its
menu buttons by wall time, so the run never reached the race. The step lock does not depend on the scale (1x against
4x above).

## 3. The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | host (`mac_main.c`) | window switch seen in runs | partly: not audited with shots |
| Resolution Scale (`FO1_SCALE`) | 1x, 1.5x ... 8x (each "Nx  W×H  tier", base 640×480: a 1x dump is 640x480), **the display's best step for the chosen Picture (4:3 by default), capped at 8x** (since 0.1.2; was 2x; stored only once chosen) | renderer (`nv2a_vk_scale_pct`); labels, help and first-run step `games/common/scale_row.inc` | replay identical at 4x; a recorded session replayed identical at every whole step 1x-8x and at the first-run 5x; cap measured: every step held 30 fps in a race (section 5) | proven |
| Picture (`RECOMP_SCREEN`) | **4:3**, 16:9, Screen | Hor+ in `view.c` (frustum `0x160520`, particle cull `0x894A0` kept 4:3, 2D queue `0x13D440` / `0x13D3F0`); race HUD at the edges (`engine/src/common/wideview.c`) | replay identical at 16:9 (also with the edge HUD); shots of race, menus and a movie (section 4); Screen on a 16:10 display in the owner's play test 5 (recording, README screenshots) | partly: split screen not audited |
| Show FPS (`RECOMP_FPS_COUNTER`), corner, size | **Off**, On | renderer overlay | replay identical | partly: shots pending |
| Anti-Aliasing (`FO1_FXAA`) | Off, **On** | renderer | replay identical | partly: shots pending |
| Anisotropic Filtering (`FO1_ANISO`) | Off ... **16x** | renderer | replay identical | partly: shots pending |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | post pass | replay identical | partly: shots pending |
| Effects (`RECOMP_EFFECTS`) | **Off**, Bloom | post pass | replay identical | partly: shots pending. Bloom + AO removed 2026-12-17 (in NFSU2 the AO shaded flat road in hard bands) |
| 60 fps (`FO1_FPS60`, Tweaks) | **Off**, On | step lock: present interval 1, one vblank a frame (`steplock.c`) | race clock 1001/60 ms a frame, 100.1 % speed at 2x; the race differs from 30 fps (twister before the start; AI up to ~300 m apart; the player's car within ~3 % over 8 s); bench at 1x/2x/4x/8x (PORTING, "60 fps") | proven as "changes the race", stated in its help; off by default |
| Master Volume (`RECOMP_VOLUME`) | 0 ... **100 %** | APU output (`apu_output_safety`: volume, then a soft limiter linear up to 80 % of full scale, since 2026-12-19; was a -6 dBFS tanh) | replay identical; the owner's play tests; level measured before the change on 20 s of the audit route (runs a2_base, a2_v50, 2026-12-18): 100 % RMS -16.1 dBFS, 50 % -18.5 dBFS (-2.5 dB instead of -6 dB: the old limiter compressed loud parts). With the new limiter the output below 80 % is the game's mix times the volume exactly (`tests/test_apu_mixmath.c`) | proven (the row does what it says); the level ratio at 50 % is not re-measured since the change |
| Square Pixels (`FO1_SQUARE`, 2026-12-18) | Off, **On** | renderer surfaces (`nv2a_post.m`); on by default before the row existed | replay identical Off at 16:9; the picture effect measured on FlatOut 2 (the same renderer code: mean difference 1.23 at 16:9) | partly: no FlatOut shot |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | kit input | used in every route run (injected pad) | partly |

Rows the game does not get: **Detail Distance**. Two levers were tried. (1) The game's LOD steps (2026-12-18): every
model's LOD list goes through one append (`0x15ECE0`; cars, track objects, the loose objects with `lods.ini`'s 0, 35,
60, 100 m; the file's static ranges and `plants.ini` are never read); every distance x4 left the race identical and
changed 0.71 % of the presented frame at batch 150 (the music title box and faint lines far ahead) and nothing at
batches 600, 1,200 and 2,000: far tyre stacks and barrels look the same. (2) Scaling the game's object cull, `0x119B00` / `0x119820`, by 4
changed 0.6 % of the pixels at race batch 150, the start straight, and none at batches 600, 1,200 and 2,000; side by
side the change cannot be seen: on this track the far plane and fog decide what is seen. The hook stays as a research
switch, `FO1_DETAIL`. A first run scaled only half of the cull, a wrong stack slot that a Codex review found),  **Reflections** (the cars reflect a cube map authored for each track and loaded with it;
the game never renders one, so there is nothing to refresh), and no **Square Pixels** gap any more (the row above).

## 4. Picture (Hor+)

Changed while the game runs, the new shape is taken over at the next frame (D3D's Swap, `sl_frame_end`): seen in a menu
and in a race (2026-12-24, docs/PORTING-flatout.md).

FlatOut draws 4:3 only. 16:9 and Screen ask it for a wider view into the same picture: the frustum of the six seen views
(race camera, menu scenes, sky dome, direction arrow) is widened after `0x160520`, the height stays; HUD, menus and text
are squeezed to their 4:3 shape in the middle at the two 2D queue functions; full-width fades stay full; opponent names
and sun flares, projected with the wide camera, are not squeezed.

- **The first version changed the race.** The particle culler (`0x894A0`) picks the emitters to update from the camera's
  view, and the per-emitter budget decides whether debris, sparks, dirt and exhaust draw from the game's one random
  stream, which the AI and damage also use. With the wider view the twister was 3 numbers apart at race batch 311 and
  car positions differed from batch 330. Now the particle culler gets the stock 4:3 bounds for its call: the race is
  identical to 4:3 over 3,018 batches. What this costs: emitters seen only at the wide sides draw no particles.
- Shots at batches 150, 600 and 1,200 (16:9): the grid and the track wider at the sides, cars round, the HUD at its 4:3
  place and shape.
- Menus at 16:9 (run wmenu, 2026-12-17): the 3D scene behind the menus is wider, the menu boxes, text and tabs keep their
  4:3 shape in the middle, the full-width bars at the top and bottom stay full width.
- Movies at 16:9 (run wmov): the game presents no frames while a movie plays, so the movie is drawn in a 4:3 area with
  bars at the sides (86 % of the width on a 16:10 display), never stretched.
- Later (2026-12-17/18): in a race the HUD goes to the screen's edges (`wideview.c`: the 2D queue grouped into
  elements, left-third ones to the left edge, right-third ones to the right); menus stay a 4:3 panel. Race identical to
  4:3 (run a1_w169b, 2,994 batches). Seen in play test 5 at Screen on a 16:10 display (README screenshots).
- Not audited yet: Screen on a display narrower than 16:9, split screen, names and flares at the sides.


## 5. Resolution Scale: the first-run step and its cap (2026-12-21)

- **Base:** a 1x frame dump (`RECOMP_GL_DUMP`) of the menus' 3D is 640x480; the steps' sizes are 640x480 times the step.
- **First run:** the best step for the display at the default Picture (4:3), `default_scale_step` over the row's ten
  steps, no higher than `GAME_SCALE_SMOOTH_MAX` (8). On the M1 Pro's 3456×2234 display: 5x (shot in the README).
- **Cap measurement** (rule for a 30 fps game: p99 at most 34 ms and no second under 28 fps in a race): a scripted session
  recorded on main, replayed under the game lock at 1x to 8x, every replay identical. Every step passed (p99 33.65 to
  33.68 ms; 8x had one 111 ms flip, lowest second 28 fps). Table and method: PORTING-flatout.md, "The settings menu and
  installer of every Xbox port".
- **Stored only when chosen** (2026-12-21, HP1 PORTING 3x): `settings.ini` holds only rows that differ from their
  default; an untouched `FO1_SCALE` is never written, so the first-run step follows the display and the Picture at
  every start (`game_table`: an untouched step is not stored and follows a 720p display; a saved Picture 16:9 on
  1600×1200 gives 2x, 4:3 2.5x). The labels show the Square Pixels width at 16:9 / Screen (16:9 1x = 853×480).
  Replays are unaffected (no game state; both recorded sessions replayed identical).
