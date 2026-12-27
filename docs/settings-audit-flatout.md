# Settings audit: FlatOut (Xbox)

Status: version 0.1.4. One line per row of the settings menu (`games/flatout/options.cpp`, rows for both games in
`games/common/engine_rows.inc`; the overlay adds the Controls and Other pages).

The rule: a setting may only make the game better. What cannot be proven is off by default and marked experimental. The original
stays. Choices rise from left to right, the original or off first (`game_table` checks every row). Status words: `proven`,
`partly` (what is missing is named), `experimental`. Measured on a MacBook Pro 16-inch (M1 Pro).

## Method

- A throwaway `HOME` for every run; the game files are a copy of the disc.
- **The seeded race** ([step lock](PORTING-flatout.md#game-clock-and-step-lock)): Career, Bay Amateur Run, `FO1_SEED=1234`, the
  same input by race step. Each run writes a step log (`FO1_STEP_LOG`): race clock, random state, each car's position.
- **Replay proof:** a run with one row changed is compared with the default run line by line. Identical over the whole run means
  that the row does not change the race.
- **Pictures at fixed race steps** (`FO1_SHOT_STEPS`, `FO1_SHOT_DIR`): two settings at the same moment of the same race.

## Replay results

| Row changed (value) | Compared race batches | Result |
|---|---|---|
| Resolution Scale (4x) | 3,019 | identical |
| Resolution Scale (each whole step, 1x to 8x; a recorded session) | 2,960 | identical |
| Aspect Ratio (16:9, HUD at the edges) | 2,994 | identical |
| Anti-Aliasing (On) | 3,028 | identical |
| Anisotropic Filtering (16x) | 3,018 | identical |
| Square Pixels (Off, at 16:9) | 3,008 | identical |
| Gamma (Warm) | 3,009 | identical |
| Bloom (On) | 3,018 | identical |
| Master Volume (0 %) | 3,018 | identical |
| Show FPS (On) | 3,018 | identical |
| Frame Rate (60, the same input by race time) | 2,869 equal race clocks | **differs** from the start; the row's help says so |

## The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | `mac_main.c` | window switch seen in runs | partly: no pictures compared |
| Resolution Scale (`FO1_SCALE`) | 1x to 8x in ten steps, **best for your display**, never above 8x; stored only once chosen | renderer; labels, help and first step in `games/common/scale_row.inc` | replays identical; [the cap](PORTING-flatout.md#resolution-scale-the-first-step-and-the-cap): every step held 30 fps in a race | proven |
| Aspect Ratio (`RECOMP_SCREEN`) | **4:3**, 16:9, Screen | `view.c`, `engine/src/common/wideview.c` | replay identical at 16:9; pictures of race, menus and a movie ([below](#aspect-ratio)) | partly: split screen not checked |
| Show FPS (`RECOMP_FPS_COUNTER`), FPS Corner, FPS Size | **Off**, On; **Top left**; **Medium** | renderer | replay identical | partly: picture compared in FlatOut 2 only (same code) |
| Anti-Aliasing (`FO1_FXAA`) | Off, **On** | renderer | replay identical | partly: as Show FPS |
| Anisotropic Filtering (`FO1_ANISO`) | Off to **16x** | renderer | replay identical | partly: as Show FPS |
| Square Pixels (`FO1_SQUARE`) | Off, **On** | renderer surfaces (`nv2a_post.m`) | replay identical Off at 16:9 | partly: as Show FPS |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | the picture pass | replay identical | partly: as Show FPS |
| Bloom (`RECOMP_EFFECTS`) | **Off**, On | the picture pass | replay identical | partly: no picture compared. There is no choice with ambient occlusion: in NFS Underground 2 it shaded flat road in hard bands |
| Sharpening (`RECOMP_SHARPENING`) | **Off**, 25% to 100% | the picture pass, `picture_colour.h` | the kit's picture test (`tests/post/run.sh`): at the default the same checksum, other values equal the formula to 1 of 255; in play it changes the picture and is kept after a restart | proven |
| Saturation (`RECOMP_SATURATION`) | 0% to 200%, **100%** | as Sharpening | as Sharpening | proven |
| Warmth (`RECOMP_WARMTH`) | -100 to +100, **+0** | as Sharpening | as Sharpening | proven |
| HDR (`RECOMP_HDR`) | **Off**, On | an HDR drawable, only on an HDR screen | formula checked in the same test; a captured picture has no HDR range and shows no difference; not judged on an HDR screen | experimental |
| Frame Rate (`FO1_FPS60`, Tweaks) | **30 (Original)**, 60 | step lock, one vblank a frame (`steplock.c`) | race clock 1001/60 ms a frame, 100.1 % speed at 2x; the race differs from 30 fps ([figures](PORTING-flatout.md#60-fps)) | proven as "changes the race"; off by default |
| Master Volume (`RECOMP_VOLUME`) | 0% to **100%** | sound output (`apu_output_safety`: volume, then a limiter that is linear up to 80 % of full scale) | replay identical; below 80 % the output is the game's mix times the volume (`test_apu_mixmath`) | proven; the level at 50 % was not measured |
| Mute (`RECOMP_MUTE`) | **Off**, On | sound output, gain 0 | table test: the row mutes and keeps the volume; in play the recorded sound is silent | proven |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | overlay input | replays run with the default | partly: not each choice in play |

## Settings the game does not get

- **Detail Distance.** Two levers were tried; neither shows anything.
  1. The game's own detail steps: every model's list goes through one append (`0x15ECE0`; cars, track objects, and loose objects
     with the 0, 35, 60 and 100 m of `lods.ini`; the file's static ranges and `plants.ini` are never read). With every distance x4
     the race was identical over 2,994 batches. The picture changed by 0.71 % at batch 150 (the music title box) and not at all at
     600, 1,200 and 2,000. The code is not in the port.
  2. The object cull (`0x119B00`, `0x119820`) x4: 0.6 % of the pixels at batch 150, none later. The far plane and the fog decide
     what is seen. The hook stays for research: `FO1_DETAIL=<percent>`.
- **Reflections.** The cars reflect a cube map made for each track and loaded with it. The game never renders one, so there is nothing
  to refresh.

## Aspect Ratio

FlatOut draws 4:3 only. At 16:9 and Screen the game is asked for a wider view into the same picture:

- **3D:** the frustum of the six seen views (race and menu cameras, sky dome, direction arrow) is widened after `0x160520`; the
  height stays.
- **2D:** both queue functions (`0x13D440`, `0x13D3F0`) keep the 4:3 shape of HUD, menus and text. In a race, elements in the left third go
  to the left edge and those in the right third to the right edge; menus stay in the middle. Fades over the whole width stay whole.
  Opponent names and sun flares are placed with the wide camera already, so they are not squeezed.
- **Particles stay 4:3.** The particle culler (`0x894A0`) picks the emitters from the camera's view, and the budget decides whether
  debris, sparks, dirt and exhaust draw from the game's one random stream, which the other cars and the damage also use. With the
  wide view the random state was 3 numbers apart at batch 311, and positions differed from batch 330. With the 4:3 bounds for this
  one call the race is identical. The cost: emitters that are seen only at the outer sides draw no particles.
- **Menus:** the 3D scene behind them is wider; boxes, text and tabs keep their shape in the middle; the bars at the top and bottom
  stay full width.
- **Movies** are drawn in a 4:3 area with bars at the sides, never stretched.

Pictures at batches 150, 600 and 1,200: more track at the sides, the cars keep their shape. Not checked: a display narrower than
16:9 in every menu, split screen, names and flares at the sides.

## 5. Resolution Scale: the first step and the cap

The base is 640x480: a 1x frame dump of the menus' 3D has that size. The cap is 8x: the
highest step with a p99 frame time of at most 34 ms and no second under 28 fps in a Career race. First step and table of all steps:
[PORTING-flatout.md](PORTING-flatout.md#resolution-scale-the-first-step-and-the-cap). The labels show the width that Square Pixels
gives at 16:9 and Screen (1x at 16:9 is 853x480). A stored Aspect Ratio changes the first step: on 1600x1200, 16:9 gives 2x and
4:3 gives 2.5x (`game_table`).
