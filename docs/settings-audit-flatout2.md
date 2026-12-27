# Settings audit: FlatOut 2 (Xbox)

Status: version 0.1.4. One line per row of the settings menu (`games/flatout2/options.cpp`, rows for both games in
`games/common/engine_rows.inc`; the overlay adds the Controls and Other pages). The rule and the status words are those of
[FlatOut's audit](settings-audit-flatout.md). Measured on a MacBook Pro 16-inch (M1 Pro).

## Method

As for FlatOut, with this race ([step lock](PORTING-flatout2.md#game-clock-and-step-lock)): a new profile, Career, the first car, the
first race (Pinegrove), `FO2_SEED=1234`, the same input by race step (`FO2_PAD_STEPS`). Compared are the race batch, the race clock, the
random state and every car's position. Car addresses and car hashes are left out: they move when a setting takes more memory.
`RECOMP_SHOT_PRESENTED=1` takes a picture as shown, after the effects.

## Replay results

| Row changed (value) | Compared race batches | Result |
|---|---|---|
| Resolution Scale (4x) | 2,654 | identical |
| Resolution Scale (each whole step, 1x to 8x; a recorded session) | 3,263 | identical |
| Aspect Ratio (Screen on a 16:10 display) | 2,654 | identical |
| Aspect Ratio (16:9) | 2,369 | identical |
| Anti-Aliasing (Off) | 2,664 | identical |
| Anisotropic Filtering (Off) | 2,664 | identical |
| Square Pixels (Off and On, at 16:9) | 2,368 each | identical |
| Gamma (Warm) | 2,654 | identical |
| Master Volume (0 %, 50 %) | 2,664, 2,368 | identical |
| Show FPS (On) | 2,664 | identical |
| Frame Rate (60, the same input by race time) | 2,458 equal race clocks | **differs** from the start; the row's help says so |

## The rows

| Row (key) | Choices, default | Code | Proof | Status |
|---|---|---|---|---|
| Display mode (`RECOMP_FULLSCREEN`) | Window, **Full Screen** | `mac_main.c` | both used in play | partly: no pictures compared |
| Resolution Scale (`FO2_SCALE`) | 1x to 8x in ten steps, **best for your display**, never above 8x; stored only once chosen | renderer; labels, help and first step in `games/common/scale_row.inc` | replays identical; pictures 2560x1920 at 4x, 1280x960 at 2x; [the cap](PORTING-flatout2.md#resolution-scale-the-cap) | proven |
| Aspect Ratio (`RECOMP_SCREEN`) | **4:3**, 16:9, Screen | `hooks.c`, `engine/src/common/wideview.c` | replay identical at 16:9 and Screen; pictures: wider track, HUD at the edges in races, menus 4:3 in the middle | proven |
| Show FPS (`RECOMP_FPS_COUNTER`), FPS Corner, FPS Size | **Off**, On; **Top left**; **Medium** | renderer | replay identical; picture at batch 400: the counter in its corner, the rest unchanged | proven |
| Anti-Aliasing (`FO2_FXAA`) | Off, **On** | renderer | replay identical; Off and On differ by 0.64 levels on average, at the edges | proven |
| Anisotropic Filtering (`FO2_ANISO`) | Off to **16x** | renderer | replay identical; Off changes 23 to 32 % of the frame's bytes (blurrier road far ahead) | proven |
| Square Pixels (`FO2_SQUARE`) | Off, **On** | renderer surfaces (`nv2a_post.m`) | replay identical; at 16:9 Off and On differ by 1.23 levels on average (softer across when Off) | proven |
| Gamma (`RECOMP_GAMMA`) | **Original**, Modern, Warm | the picture pass; Original applies the game's own screen curve | replay identical; Warm is 10.3 levels darker on average, blue lowest | proven; no picture of Modern |
| Sharpening (`RECOMP_SHARPENING`) | **Off**, 25% to 100% | the picture pass, `picture_colour.h` | the kit's picture test (`tests/post/run.sh`): at the default the same checksum, other values equal the formula to 1 of 255; in play it changes the picture and is kept after a restart | proven |
| Saturation (`RECOMP_SATURATION`) | 0% to 200%, **100%** | as Sharpening | as Sharpening | proven |
| Warmth (`RECOMP_WARMTH`) | -100 to +100, **+0** | as Sharpening | as Sharpening | proven |
| HDR (`RECOMP_HDR`) | **Off**, On | an HDR drawable, only on an HDR screen | formula checked in the same test; a captured picture has no HDR range and shows no difference; not judged on an HDR screen | experimental |
| Frame Rate (`FO2_FPS60`, Tweaks) | **30 (Original)**, 60 | step lock, one vblank a frame (`steplock.c`) | race clock 16.683 ms a frame, 100 % speed; the race differs from 30 fps ([figures](PORTING-flatout2.md#60-fps); all scales: [player guide](player-guide.md#picture-and-speed)) | proven as "changes the race"; off by default |
| Master Volume (`RECOMP_VOLUME`) | 0% to **100%** | sound output (volume, then a limiter that is linear up to 80 % of full scale) | replay identical at 0 % and 50 %; below 80 % the output is the game's mix times the volume (`test_apu_mixmath`) | proven; the level at 50 % was not measured |
| Mute (`RECOMP_MUTE`) | **Off**, On | sound output, gain 0 | table test: the row mutes and keeps the volume; in play the recorded sound is silent | proven |
| Keyboard as Controller (`RECOMP_KEYBOARD`) | Off, **Without a controller**, Always | overlay input | races with keyboard and with controller | partly: not each choice in play |

## Settings the game does not get

- **Bloom.** FlatOut 2 draws its own (its 160x120 glow targets appear as a race loads). With the port's bloom the shown frame was the same
  to the last level: the pass works on a surface that is not the one shown.
- **Reflections.** The cars reflect cube maps loaded with the track (`data/tracks/shared/cubemaps/`). In a race the game makes eight
  128x128 targets (one a car, likely the shadows) and two 160x120 glow targets, no cube target (`RECOMP_SURF_LOG=1`). Nothing to
  refresh.
- **Detail Distance.** The game's detail steps go through one append (`0x1E0710`, the same code as FlatOut's `0x15ECE0`). With every
  distance x4 the race is identical over 2,368 batches, and pictures at batches 400, 700 and 1,500 differ by at most 0.02 % of their
  bytes: far objects already keep their detailed models within the fog and the far plane. The code is not in the port.

## 5. Resolution Scale: the first step and the cap

The base is 640x480 (the 4x picture is 2560x1920). First step, stored value and labels are as in
[FlatOut](settings-audit-flatout.md#5-resolution-scale-the-first-step-and-the-cap). The cap is 8x: p99 at most
34 ms and no second under 28 fps in a Career race. The table of all steps:
[PORTING-flatout2.md](PORTING-flatout2.md#resolution-scale-the-cap).
