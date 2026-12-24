# Porting FlatOut 2 (Xbox)

How FlatOut 2 was ported: each problem, its cause, the fix and the evidence. FlatOut 2 shares the engine, the settings
menu and the installer with FlatOut ([PORTING-flatout.md](PORTING-flatout.md)); this page holds what is FlatOut 2's own.
Facts were read from the disc in place (2026-12-16) and from its `default.xbe` (2026-12-17). Marks: **[read]** from the
disc or the code, **[inferred]** concluded, not proven. Settings proofs: [settings-audit-flatout2.md](settings-audit-flatout2.md).

## The disc

| Fact | FlatOut 2 (USA, Europe) | FlatOut (USA), for comparison |
|---|---|---|
| Image | trimmed xiso, XDVDFS at offset 0, 2,442,461,184 bytes | 1,383,661,568 bytes |
| Title id / name | 0x454D0020 `FlatOut2` | 0x454D0009 `FlatOut` |
| Region / certificate version | 0x7 / 0x2 | 0x3 / 0x4 |
| `default.xbe` | 3,428,352 bytes, SHA-256 `a4cfe718…43d4`, entry 0x0013216D, kernel thunk 0x002DF020 | 2,973,696 bytes, entry 0x000CF23A |
| `.text` | 0x11000, 2,270,756 bytes | 1,735,884 bytes |
| XDK | 5849: D3D8 15, DSOUND 11, XMV, XONLINES 17, D3DX8, XGRAPHC 9 (no WMADEC, no XVOCREC) | 5849, XONLINES 15, WMADEC |
| Kernel imports | 144 ordinals | 145 (adds NtYieldExecution) |
| Protection | none: every section hash matches the header, normal media flags | same |
| Data | `flatout2.bfs` (6,299 files, names hashed), `Data/Songs1`, `Data/Songs2` (FMOD FSB), `Data/Sound`, `Data/Video` (52 XMV movies, 1.21 GB) | `flatout.bfs`, `data/` |
| Engine | Bugbear's, same debug path as FlatOut; Lua 5.1 (FlatOut: 5.0); FMOD 3.75; `Data.Physics.*`, `TimeStep`; a debug FPS counter; editions US, Europe, Germany | |

Movies come per region: NTSC 720x480 and PAL 720x576 files [read]; the other letters of the names are not decoded yet.

## Shared library code (2026-12-17)

`tools/sigmatch.py` with FlatOut's XBE as the reference (masked byte signatures, 26-68 bytes): every XDK function
FlatOut hooks has exactly one match in FlatOut 2 [read]. The AC'97 reset was compared instruction by instruction: the same
code, only the addresses differ, so the shared hook's return offsets (0x14, 0x67, 0x6F) hold.

| Function | FlatOut | FlatOut 2 |
|---|---|---|
| CRT memmove (twice) | 0x18AE50, 0x18FD40 | 0x218550, 0x21BFD0 |
| CRT SSE memcpy (computed `jmp ecx`) | 0x1486A0 | 0x1C8380 (`jmp ecx` at 0x1C83BF) |
| D3D wait for a fence (device pointer) | 0x1BB5D0 ([0x1C9F28]) | 0x240240 ([0x24C9D8]) |
| D3D vblank handler | 0x1BFEA0 | 0x242AF0 |
| D3D PGRAPH software method | 0x1C0410 | 0x243060 |
| D3D present / device create | 0x1C5B90 / 0x1BDDE0 | 0x2487E0 / 0x240A30 |
| D3D EnableOverlay | 0x1C68E0 | 0x249380 |
| DirectSound DSP post | 0x237712 | 0x252E89 |
| DirectSound lock / unlock | 0x2337F0 / 0x233812 | 0x24EF10 / 0x24EF32 |
| AC'97 rearm / reset (NABM table) | 0x23DCD9 / 0x23DECF (0x251120) | 0x2594B2 / 0x2596A8 (0x26C8F8) |
| XInputGetState | 0x272799 | 0x2DDBF7 |
| XPP USB driver table entries (seeds) | 0x26AF04, 0x26CCC7, 0x26C6A8, 0x26C273, 0x26C2C5, 0x26B7FF, 0x26F4DE, 0x2722D1 | 0x2D63C4, 0x2D8187, 0x2D7B68, 0x2D7733, 0x2D7785, 0x2D6CBF, 0x2DA99E, 0x2DD72F |
| XNET method reached by pointer (seed) | 0x1FDA18 | 0x2A0118 |

The game's own code also matches where FlatOut's engine code was kept [read]: the frustum builder (0x160520 -> 0x1E2480),
the two 2D quad queue functions (0x13D440 -> 0x1B7400, 0x13D3F0 -> 0x1B73B0), the track object cull (0x119B00 ->
0x185B60) and the timer read (0x1B673F -> 0x238E59). The particle culler (0x894A0) and Lua's `ipairs` (0x18A240, Lua 5.0)
have no match. So the Hor+ picture and the step lock can likely follow FlatOut's design [inferred]; each is proven again
for FlatOut 2 before it ships.

## Lift and boot (2026-12-17)

FlatOut 2 lifts with the same recompiler as FlatOut, after FlatOut's lifter fixes (cpuid as the Pentium III, `fcmovcc`,
x87 unordered compares, `lahf`, flag joins). What FlatOut 2 needed on top:

| Problem | Cause | Fix | Evidence |
|---|---|---|---|
| A call into real code stayed a stub (0x8FA40) | the start (`push ecx; push edi; mov edi, ecx`) sits after switch tables the sweep decoded into; the seed landed inside an instruction and was refused | lifter: `push ecx` followed by a register save counts as a prologue (`push ecx` alone still does not) | `test_gap_prologue`; stubcheck 0 real-code stubs |
| A switch split in two (sub_000709E0, a stub at 0x70ED3) | a lone `int3` between a `jmp` and the next case was taken as padding, ending the function | lifter: a lone `int3` is padding only when the next function starts on a 16-byte boundary (every real one in both games does) | lifter test; FlatOut relifted: 34 wrong splits fewer, stubcheck 0 |
| The loader waited forever at the Dolby movie | the movie reader's "primed" test (0xE01D0) asks for ring index 5; reads finish at once here, so the XMV thread passes 5 between two polls | hook: a full current slot also counts as primed (`games/flatout2/hooks.c`) | all four intro movies play (fo2boot3) |
| The main menu crashed (icall failed) | a vtable thunk at 0x1E68A0 is reached only through a pointer, with no prologue, after `int3` padding | seed | fo2boot6: saves created, the main menu with its video |
| Options would not have changed anything; the first race load crashed | 10 more functions reached only through Lua tables or callbacks (the Lua Settings `__index` / `__newindex`, `GetValueMin`, sign-in calls, callbacks; 0x861C0 folded across `int3` padding) | seeds; `tools/immscan.py` now checks every byte offset, so overlapping pushes are found | immscan clean; races load; Options values change |

Result: 11,540 functions, none failed, 0 stubs into real code (`tools/stubcheck.py flatout2`), 0 free targets
(`tools/immscan.py`). The XDK library hooks are FlatOut's, found by signature (section below).

## Game clock and step lock (2026-12-17)

**How it keeps time [read].** One game loop (`sub_0006B1A0` on the game object `[0x336598]`, state `+0x458`: 1 the
frontend, 2 a race) and one frame clock for both: `sub_00065140` reads the 8-frame average (`[0x35BB90]`, tick
`sub_001DF460`) over the GameClock timer (`[0x35BB94]`, tick `sub_001DF210`, the same timer object as FlatOut's), adds
the remainder `[0x35C3BC]` and cuts whole 10 ms steps; under half a step it `Sleep(1)`s and returns 0. A frame over
40 ms is cut to 40. The step size is `(10 << [g+0x960]) >> [g+0x964]` (events 0x3F2-0x3F4: 40 ms slow motion, normal,
5 ms). The race batch (`sub_0007E6E0`) runs the solver in substeps of at most 10 ms. In the probe run (fo2race4) the
GameClock, App::Update (0x12E408), a 500 ms poll (0x123F7B) and the sound worker's 20 ms pump (0xF8379) each read the
timer once a frame at 33.3 ms: the game runs at 30 fps, as FlatOut.

**What differs from FlatOut.** One frame site instead of two (the 60 fps switch reads the game's state instead), a
fourth QPC call site (the average's reset, 0x1DF3BD), the race's timer on the heap, the twister an object
(`0x32AC80`: ready byte, index, next pointer, 624 words at +0xC; init `sub_001C2450` as FlatOut's). The race session
(`sub_000861D0`) seeds it with 0, as FlatOut's.

**Where the race starts.** The game resets the 8-frame average (`sub_001DF380`) as a race begins (SetState 2 at
0x6C5D0, event 0x3F8 at 0x6C831). That reset keeps the timer's carry and the step remainder, which hold time from the
menus and the load, and the loading screen draws from the twister. So two runs with the same seed differed from race
batch 0 (fo2lock1-4: the twister index and the 30/40 ms batch pattern). The port's hook on it, in a race with the lock
on, restarts the lock's race clock (the timer's last reading and carry), zeroes the remainder and, with `FO2_SEED`,
seeds the twister again. Codex (2026-12-17) traced the other routes by which host time could reach a race; none showed
in the runs below: the sound worker's timer reads go through the same lock, FMOD and XMV read the real counter but
draw nothing from the race's twister, and a raw-TSC seed path (0x1DF360 -> 0x8CD60) exists on some game modes
(unchecked).

**Proof (seed 1234, scripted pad by race batch, Pinegrove 1, 8 cars).**

| Run | What | Result |
|---|---|---|
| fo2lock5 / fo2lock6 | two runs | 3,283 race batches identical, the twister and all 8 cars' 16 KB hashes included |
| race speed | race clock vs presents | batches 300-3284: 99,600 ms of race clock in 2,985 batches = 33.37 ms a batch at 2 vblanks (33.37 ms): 100 % |
| fo2lock7 | a third run | identical to fo2lock5 over 3,283 batches |
| fo2stall | `FO2_STALL=500:400`: the host stops 400 ms after batch 500 | identical to fo2lock5 over 3,283 batches |

The car's position for the step log is the translation row of its matrix (`+0x1E0`; the matrix at `+0x1B0`) [read
from two car dumps 30 batches apart]. `tools/record_race.sh` records a race a player drives (fresh profile, seed 1234,
pad 1 as the game reads it) and replays it.

## Picture shape: what FlatOut 2 has (2026-12-17, static reading, not run)

FlatOut 2 has its own 16:9 path, FlatOut has none. `XGetVideoFlags` (0x12F278, the dashboard's widescreen flag through
`ExQueryNonVolatileSetting`) is read by the renderer init (0x1B6BB8) into `[0x4295E8]`; the size getter 0x1BE720 then
returns 16:9 instead of 4:3, and the cameras pass h/w as the frustum builder's aspect. The builder (0x1E2480, the same
code as FlatOut's 0x160520) keeps left/right and scales top/bottom by it, so the game's own 16:9 cuts the picture's
height (Vert-) [inferred from the code]. A Hor+ row can follow FlatOut's design with the flag left at 4:3.

| FlatOut (ret) | FlatOut 2 (ret) | |
|---|---|---|
| race camera 0x8D8E0 (0x8DA43) | 0xE1BF0 (0xE1DC9) | read |
| main menu 3D 0x8F570 (0x8F635) | 0xE1240 (0xE12F9) | read |
| menu scene setup 0x6C710 (0x6CC91) | 0xBAB30 (0xBAD7D) | read |
| menu scene update 0x6B710 (0x6B781) | 0xB7650 (0xB76F5) | inferred |
| sky dome 0x11E060 (0x120298) | 0x193980 (0x1939C8) | read |
| direction arrow 0x8D660 (0x8D6D7) | none | read |
| 2D queue end [0x3ABBD4] | [0x42958C] (count [0x429588], ring of 0x100 quads) | read |
| opponent names / sun / lens flare 0x50540 / 0x11F240 / 0x11F730 | 0x7EA80 / 0x1924F0 / 0x1929E0 | inferred / read / read |
| particle culler 0x894A0 | not found (0x19A130 a candidate) | open |

## Pad record and replay, pause (2026-12-17)

| Run | What | Result |
|---|---|---|
| fo2rec / fo2rep | a race driven by live pad commands (throttle, steering, brake) with `FO2_PAD_RECORD`, then replayed with `FO2_PAD_REPLAY` only, fresh profile both | 3,273 race batches identical; the replay walked the same menus (profile, career, the Chili bought) |
| fo2pause | settings menu opened in a race (`FO2_OVERLAY_SCRIPT`) | Start pressed once at race clock 52.9 s; no race batch after it; the game's own pause menu ("Current standings", Continue Race) shown |

Outside a race the replay keys by GUI frame, which stays 0 through the intro movies: presses there collapse, so a replay
watches the movies in full and is slower in wall time, but reaches the same menus. The pause (`games/flatout2/pause.c`)
presses Start only while the race clock moved within the last 250 ms, so it never unpauses a paused race. Not verified:
the menu opened during the countdown or the finish.

## Race start fix and Picture (2026-12-17, evening)

**Owner's race 1 did not replay.** The recording and its replay reached the race at the same GUI frame (1570) but had
2 and 3 vblanks between the frame-average reset and race batch 0: after the reset the race set-up still waits on the
host (the sound worker's join, loading presents). The lock now restarts the race at the next frame-clock tick after
the reset (`race_start_due` in hooks.c). Proof: the owner's inputs replayed twice, one with the load made 1.5 s
slower (`FO2_START_DELAY_MS=1500`): 14,513 race batches identical. Recordings made before this change replay into a
different race.

**Picture.** The port reports 4:3 to the game (`XGetVideoFlags` hook, as a 4:3 Xbox), and the shared Hor+
(`engine/src/common/wideview.c`) widens its five seen views and squeezes its 2D to the 4:3 middle. Shots at race
batches 400 and 1500 (runs fo2hp43 / fo2hp169, and fo2ws_on with the game's own 16:9): Hor+ shows more track at the
sides at the same height; the game's own 16:9 shows the same width as 4:3 with the top and bottom cut (Vert-), so it
is not offered. Race at 4:3 vs Hor+ 16:9 (seed 1234, scripted pad): race clock, twister and the 8 cars' positions
identical over 2,369 batches; the car hashes differ from batch 723 by one word, a heap pointer at car `+0x78` (car
dumps at batch 1500), which the wider view's allocations move. The game's own widescreen flag on or off does not change
the race either (fo2ws_on / fo2ws_off: 2,643 batches identical).

## Picture brightness: no HDR, the game's own screen curve (2026-12-17)

The owner felt the sky and the road looked over-bright ("like HDR").

- **No HDR.** The game renders into 8-bit targets, and the port presents through a plain 8-bit (SDR) layer. The game's
  bloom (track data: BloomIntensity, ColorBloom, MaxOverBrighting; post-process class at 0x1BDDB0, passes 0x1BC530 /
  0x1BC760 / 0x1BCF00) is drawn by the game itself, and our register-combiner emulation clamps as the NV2A does.
- **Cause: the screen curve was dropped.** `Data.Effect.Gamma.xbox` (RGB_Multiplier, RGB_Offset; defaults 1.0811 and
  -20.68, overridden by track data) is turned into a ramp at 0x1BE8C0 and given to D3DDevice_SetGammaRamp (0x23B660,
  flags 0: loaded at the next vblank by 0x23DCD0 into the video DAC's palette, PRMDIO 0x6813C8/C9). The Xbox maps every
  pixel it sends to the TV through that palette; the port showed the frame buffer as it is.
- **The race ramp measured** (Pinegrove, every 16th level): red 0 6 23 40 57 74 90 107 124 141 158 174 191 208 225 241
  255; green and blue 0 6 22 38 54 70 86 102 118 134 150 166 182 198 214 230 245. So on the Xbox the race is about 10
  levels darker in green and blue, warmer, and whites stop at 245.
- **Fix:** the shared XDK hook `xdk_d3d_dac_palette` (engine/src/xdk) takes the ramp from the palette load into
  `kernel/video_gamma.c`; the present shaders apply it per level before the Gamma row's look. FlatOut (0x1BD150) only
  loads the identity ramp, so its picture does not change.
- **Proof:** FlatOut 2 presented pixels (RECOMP_SHOT_PRESENTED=1, race batch 400) equal ramp(frame buffer) with a mean
  error of 2-3 levels from scaling the shot (5-10 without the ramp); seeded races of both games identical to before.

## 60 fps (2026-12-18)

The Tweaks row asks D3D for one vblank a present instead of the game's two (the shared step lock, as in FlatOut).

- **Speed:** from race batch 300, 16.683 ms of race clock a frame, exactly one vblank: 100 % (run fo2f60). The race
  clock moves in whole 10 ms steps at both rates (30 fps: 30 and 40 ms a frame; 60 fps: 10 and 20 ms), so the physics
  keep the Xbox's step.
- **The race differs from 30 fps.** With the pad script by game time (`FO2_PAD_MS=1`, the same input at both rates;
  runs fo2m30 / fo2m60), all 8 cars are equal for the first second; the twister is apart from the start and the other
  cars drift within 2 s (5.8 m for the player's car and up to 104 m for the others at 30 s). As in FlatOut, the game
  draws random numbers once a picture. Stated in the row's help; off by default.
- The row is taken over in the menus only: a race keeps the rate it started with.

## Owner play tests

| Date | What | Result |
|---|---|---|
| 2026-12-17 | race 1, recorded with `tools/record_race.sh` (screen recording) | no glitches seen, sound fine; the replay did not match (the race start fix above) |
| 2026-12-17 | race 2 (Desert Oil Field, 4 laps), recorded and replayed | no glitches seen; the replay identical over 11,540 race batches. Sky and road felt over-bright: the screen curve (above) |
| 2026-12-18 | DMG play test: races, menus, a stunt (screen recording) | graphics, sound and races fine; the stunt hung at the launch, and the race map's road sat beside its arrows: both fixed (section above) |
| 2026-12-18 | play tests 4 and 5 | sections below |
| 2026-12-19 | play test 6 (screen recording): Career, upgrade shop, races, High Jump, a derby, Xbox Live | no glitch seen; the app closed at Xbox Live: fixed (section "Owner play test 6") |

## Owner play test 3 (2026-12-18): stunt hang and race map

**Stunts hung at the launch.** Single Stunt, High Jump: the car rolled a little and the game froze (the tutorial's own
demo jump froze too).

- The hang was the physics broadphase (`0x1D60F0`) walking its sorted lists forever: one body had a NaN position, and
  its quantized key (`cvttss2si` of NaN) broke the list order.
- A value probe (a check in the lifted call macro and at every function entry, temporary) named the first call that left
  the body's fields NaN, then walked back one function per run: body integrator `0x1CC050` → state record
  `0x445E0` → keyframe blend `0x51D60` (slerp, the CRT `acos` was right) → keyframe decoder `0x59910` →
  rotation decoder `0x45220`, where `w = -1 + 2 * field / 65535` came out as 511 and `sqrt(1 - w²)` as NaN.
- The field held small negative numbers (-737) that the writer never stores (its `cmova` clamps to 0..65535; probe).
  The values come back from a bit stream. **Cause (found with Codex):** the bit reader `0x1C6414` computes
  `and ecx, 0x80000007` (a signed fix-up path ends in `inc ecx`), loads a buffer pointer into `ecx`, and only then
  branches with `jne`. The two paths into that `jne` are different instructions on the same register, so the lifter
  merged them into a zero-flag-only join, and that join re-read `ecx` at the branch: the pointer, never zero.
  Byte-aligned reads took the unaligned path and lost the last byte of every 16-bit value.
- **Fix:** the join reads the result saved where the flag was set (`_fa`), as every other condition does
  (`lifter.py`, test `test_flag_join_dest_reload.py`, failed before the fix). Shared recompiler code: FlatOut was
  relifted too.
- Found on the way, also fixed with tests: `fprem`/`fprem1` did not write the x87 status (the CRT `fmod` loop could
  run forever after a NaN compare), `fxtract` was dropped (one site in each game), `fscale` cast NaN exponents to int.
- **Evidence:** High Jump with the fix (run man1): the tutorial demo jump, then two rounds launched by hand; the driver
  flies, lands as a ragdoll, the round results show, no `[PB]` trap and no IRQL warning in the log. Before: hung at
  the launch every time (owner play test, runs np1–np4, sn).
- **Codex review of the fixes (open, older lifter limits, not regressions):** a zero-count shift overwrites the saved
  result although x86 keeps the flags; narrow `adc`/`sbb`/`add`/`sub` compute carry at 32 bits; `sahf` after `fprem`
  does not pass C0 to CF (the CRT `fmod` reads only C2); `fxtract`/`fscale` work on doubles, not 80-bit values, and
  report no exceptions; the map road and the arrows read the HUD timeout separately, so they can disagree for one frame
  when it expires. The `fprem` quotient bits lost C1 past 2^53 and overflowed for huge quotients: fixed, with a test.
- **Races unchanged:** the owner's race 2 replayed on the fixed build is identical over all 11,540 race batches (cars,
  clock, twister; `owner-race2-zf`). FlatOut, relifted with the same fixes: the seeded audit race identical to its
  baseline over 3,009 batches (`a1_zf` against `a1_base`).

**Race map road beside its arrows at 16:9 / Screen.** The car arrows are queued 2D quads and moved to the left edge with
the HUD; the road under them is a textured quad drawn by `0xDE490` from the race HUD (returning to `0xDEC1A`), outside
the 2D queue, so it stayed where the 4:3 layout put it. A hook moves its x and width the same way (`wv_span()` in the
shared wide view) around the draw and puts them back. **Evidence:** seeded races at Screen (run map2) and 16:9 (run
map169), race batch 700: the player arrow on the road line.

## Owner play test 4 (2026-12-18): gender outline, menu after stunts, race-load hang

Reported: the gender-select outline beside the drivers at Screen and 16:9; after a Bowling stunt the Single Player
menu "blinked"; after more stunts a Single Event (Figure of Eight 1) hung at its loading screen.

**Gender outline.** The outlines are menu images (element `0x1F4F14`, 137 x 311 and 96 x 211 2D units) drawn over the
full-screen menu composite (`0x1E2F55`), which the title stretches across the whole picture. The wide view narrowed
every other menu quad to the 4:3 middle, the outlines too. Tall, narrow menu art (h >= 150 units and 1.8 times its
width, `menu_art_height` in the wide-view table) now keeps the backdrop's stretch. An earlier try that squeezed the
full-screen composite instead made the main-menu video and the car-shop showroom 4:3 with black sides: reverted.
**Evidence:** runs gen11 (16:9) and gscr (Screen, 1.547): MALE and FEMALE outlines on the drivers; main menu, Single
Player and car shop unchanged.

**Menu after a stunt.** The menu's backdrop and video showed white and grey blocks. The renderer keeps each render
target by address and never let one go; the stunt's targets at `0x815BE000` (128 x 128) and `0x815C6000` (256 x 256),
which the game clears to white, stayed after the title freed that memory and loaded menu textures there, and the menu
sampled them. The renderer's own probe (`RECOMP_MTL_PROBE`) showed the title writing under both surfaces after the
stunt. **Fix:** a target whose guest bytes change is no longer a target (the GPU never writes guest memory here, so
only the title's CPU can), checked once a frame (`retire_overwritten_targets`, shared renderer). **Evidence:** Baseball
stunt then Single Player, old build (run rtprobe): white/grey blocks; new build (run rtfix): the dark menu video as
before the stunt, the two targets retired at frame 9,770. No target is retired in normal races of either game.

**Race-load hang.** The owner's log: `[PB] NOP(1709) trap still pending` then `[OHCI0] guest IRQL never dropped`,
repeating; the GPU trap waits for the interrupt routine, which waits until no thread holds DISPATCH_LEVEL. Found:
- KPCR.Irql (`fs:[0x24]`) was lifted as memory, always 0: the DirectSound lock (`0x24EF10`/`0x24EF32`) raised and
  "lowered" the IRQL inside interrupt routines (`[IRQLBUG]`, 20 a run, in FlatOut too). Now the thread's IRQL.
- KPRCB.DpcRoutineActive (`fs:[0x58]`, XAPI waits and DirectSound) was memory too, a shared word or bytes past a
  worker's small TIB; now the runtime's per-thread DPC count.
- Two flag joins compiled as never taken in game code: `0x15FE94` (padding after a `jmp` counted as a path) and
  `0x1BD60` (an `fcompi` path could not hand CF to a join with `comiss` paths). The joins left (104) are in data
  decoded as code: D3DX/.rdata tables with no callers.
Not proven to be the hang's cause: Codex's review agrees the IRQL misread alone nets to zero in the runtime's count,
and the hang did not come back in scripted runs on the old or new build (it depends on timing). If it comes back, the
log now names the threads holding DISPATCH_LEVEL (`[IRQLHOLD]`, once a run). Codex also notes `fs:[0x20]` (PRCB) and
`fs:[0x28]` (current thread) are shared stand-ins (open).
**Evidence:** run rtfix: Baseball, menus, Single Event to START RACE, no `[IRQLBUG]`, no trap stall. Races unchanged:
owner race 2 identical over 11,540 batches; FlatOut's seeded race identical to its reference over 3,009 batches (runs
a1_r4, a1_r5; run a1_r3 differed from batch 1 because the route's wall-clock menu presses met a slow load).

## Owner play test 5 (2026-12-18): 16:9 HUD pieces apart

Reported at 16:9: the music popup's song text at the left edge but its plate further right over the position counter;
the opponent health bar apart from its portrait and name; black side bars beside the Career "Welcome" popup's frame.

**Cause.** FlatOut 2 flushes its 2D queue many times a frame (a 9-piece panel, a bar and its caption each come in their
own flush). The wide view decided each element's side alone within one flush: the song text (left third) went to the
edge, its 512-unit plate (centre in the middle) stayed; the bar (118..315, centre just past a third) stayed while its
strip and portrait moved. The tall, thin pieces of the popup's frame passed the gender-outline rule (`menu_art_height`)
and kept the backdrop stretch, so they stood outside the narrowed panel.

**Fix (shared, `engine/src/common/wideview.c`, rules in `wideview_logic.h` with `test_wideview_logic`).** Elements are
kept for the whole frame. A frame is counted at the game loop's frame clock read (FlatOut 2 presents outside the Swap
hook that FlatOut uses). When a frame ends, its elements are joined into pieces: a caption drawn right after its plate
and lying in it, or pieces sharing a whole edge. A piece with a part at one edge goes to that edge whole; with parts at
both edges or none it stays in the middle; the art rule is judged on the whole piece. The next frame places each
element by its piece (an element not seen in the frame before decides alone, for one frame). Overlap alone does not
join: the popup's plate lies over the position and lap counters, a panel corner over the speedometer.
**Evidence:** run wv4 (16:9): popup and text together at the left edge, health bar with its portrait, START RACE panel
whole in the middle, the top counters at the edges; run cm1 (16:9): car-shop and Career popups whole, gender outline
on the driver. Races: FlatOut 2 seeded race at 16:9 identical to 4:3 in car positions, race clock and random numbers
(597 batches; a heap address in the car hash moved by 0x1000); FlatOut seeded race at 16:9 identical to 4:3 (run
a1_w169b, 2,994 batches).

**Cars bright in the sun (play test 5): no renderer fault found.** A blue car read nearly white on its sunny side.
With all cube maps off (`RECOMP_VK_CUBE=0`) the cars are much darker, so the light comes through the paint's cube
maps. The car body draw (traced with the debug skip file): stage 1 samples the track's 128 px environment cube
(`data/tracks/.../cubemaps`, a static A8R8G8B8 texture), stage 3 a 128 px SZ_A8 cube whose alpha is a broad gradient
(the sun's light), turned with the car by the vertex program (`oT3 = dp3` with constants 100..102). Six combiner
stages: paint = (sun cube * C0 + diffuse) / 2 * C0 * C0.a * texture * 2, then the environment colour mixed in by the
paint's alpha, plus specular * the environment's alpha. Codex compared the combiner and the vertex program with xemu
(read-only review, two rounds): the math matches; the differences found (specular alpha forced to 1, flat shading,
two-sided colours, NaN colour clamps) do not touch this draw's brightness. SZ_A8 reads (1, 1, 1, a) in xemu too. So the
bright side is the game's own lighting (its track data also sets `MaxOverBrighting` for its glow), and the port keeps
it. Not proven against a real Xbox or xemu picture; a side-by-side from either at the same place would settle it.

**Owner race 2 no longer replays exactly (open, 2026-12-19).** On the current build the replay matches the recording
to batch 623, then the twister index runs ahead (114 more draws) and car positions part at batch 671; two replays agree
with each other. The replay of 2026-12-18 18:45 matched all 11,540 batches. Ruled out by rebuilding and replaying: the
wide-view and step-lock changes of play test 5 (old files: same divergence), the render-target retirement (off: same),
the recompiler (its output now equals the output of the recompiler before play test 4's fixes in the files that
changed). The replay log shows 166 s without a present at boot (the intro movies played through; the step lock then
followed real time, +9,955 vblanks), so the menu path before the race is not the recorded one; the race's seed is the
same, and something carried from the menus (a likely candidate: the song chosen) draws from the twister about 20 s in.
Seeded races (no menu timing) are unaffected: 16:9 against 4:3 identical over 1,447 batches (runs w169l, cb_c1).
Next: make the pad replay skip the movies at the recorded points (by host frame while no present is made), then replay
again.

## Two games installed side by side (2026-12-18)

From the DMG (`FlatOut-0.1.0.dmg`, both games ready), headless, throwaway HOME:

- FlatOut installed in 138 s, FlatOut 2 in 168 s, each to its own app and folder.
- Rebuild of FlatOut 2 left FlatOut's files unchanged and kept FlatOut 2's saves. Rebuild of FlatOut, and Remove of
  FlatOut with its saves, left FlatOut 2's folder and app byte-identical (103 files, SHA-1 lists compared).
- Remove of FlatOut 2 with "delete saves" deleted its saves only; FlatOut's saves stayed.
- Stop after the copy step rolled back: no app, only the install log left.
- Refused with a message: the NFS Underground disc (`wrong_game`), a truncated FlatOut image (`unreadable`), and
  `FLATOUT_GAME=flatout2` with the FlatOut disc.
- The installed FlatOut 2 app started and ran 20 s without errors.

The window install by hand is the owner's play test.

## Owner play test 6 (2026-12-19): the app closed at Xbox Live

The owner's recording (18 min 45 s: profile, settings menu, Career, the upgrade shop, three races, a High Jump stunt, a
derby) ends with Main Menu > Xbox Live > SIGN IN > "New Account", the game's own question "To create a new Xbox Live
account you must return to the Xbox Dashboard. Do you want to continue?", YES, and the app closing. No other glitch was
seen in the recording (contact sheets every 5 s, spot checks at full size).

**The rule for every port here:** the game must believe the console is offline (no network cable, no Xbox Live), and
every online path must end in the game's own message or a harmless return, never a crash or a hang.

**Cause [read].** Not a crash: the game asked to leave. YES calls XONLINE's launcher (`0x273489`; it takes only the
online reasons, above 5) with the dashboard as the target and reason 7, which calls XWriteTitleInfoAndReboot
(`0x12FE2B`): it fills the launch data page (type 1, "launch the dashboard", the reason at +0x400) and calls
`HalReturnToFirmware(2)`, the quick reboot. The port's HalReturnToFirmware ended the process, as it must for a title
that quits. Reproduced with a fresh profile (run live1, the build before the fix): `[KERNEL] launch data page
0x80FEA000: type=1 titleid=0x454D0020`, launch data `00000007`, then `title is exiting`. If HalReturnToFirmware returns,
XWriteTitleInfoAndReboot passes `RtlNtStatusToDosError(eax)` back up through XLaunchNewImage (`0x12FE67`), so a refused
launch is a path the code has.

**Fix (shared kernel, `engine/xboxrecomp/src/kernel/launch_policy.h`, used in `bridge_HalReturnToFirmware`).** There is
no dashboard to hand off to. A quick reboot into the dashboard for anything but its main menu (reason 0: the title
quits) or an error (reason 1) asks for a dashboard page the port cannot show (an Xbox Live account, network set-up,
memory, settings, music), so it is refused: the call returns `STATUS_UNSUCCESSFUL` (the guest's
`RtlNtStatusToDosError` now maps it to `ERROR_GEN_FAILURE`, 31, as the native table did; it gave the generic 317), and
the launch page is blanked, because the title's XGetLaunchInfo (`0x12FDC7`) would hand back a page with its own title
id later. Quitting, errors and launching another title still exit. Test: `test_kernel_parts` (`launch_policy`), which
fails with the old behaviour (always exit) and passes with the policy.

**The other online paths [read, Codex review 2026-12-19].** The kernel reports no link (`PhyGetLinkState` = 0, since
FlatOut's DHCP crash). FlatOut 2's Lua call `CableDisconnected` (`0xF8530`) asks `0x16F49D`, which reads the PHY through
the kernel (PhyInitialize, PhyGetLinkState) and so answers "disconnected". XNet takes its no-link branch (`0x29F0FE`);
XOnline's logon checks the PHY (`0x27807A`) and fails at once with `0x80151000` and no task, so nothing waits on the
network. The port stores no Xbox Live account, so SIGN IN lists only New Account [inferred: the account store was not
traced]. Codex also noted two paths the offline menus did not reach: XOnline's hand-off to `update.xbe` (`0x273808`,
after a logon that needs a title update; launching another title still exits) and an unbounded task poll before a
reboot (`0x26D70C`, only with online tasks running).

**Evidence (build with the fix, fresh profile, scripted pad).**

| Run | Path | Result |
|---|---|---|
| live1 (before) | FlatOut 2: Xbox Live > New Account > YES | the app exits (`HalReturnToFirmware: routine=2 - title is exiting`) |
| live2, live3 | FlatOut 2: the same, YES twice, then B | `dashboard page 7 refused (no dashboard, offline); back to the title` twice (the launcher reuses the blanked page at the same address); SIGN IN stays on screen, B returns to the main menu, the run lasts to its end (190 s) |
| live2 | FlatOut 2: Multiplayer | Party Mode and Splitscreen only (the game has LAN session code: `CreateLanSession`, `StartSearchLanSessions`; that it hides a System Link entry because of `CableDisconnected` is inferred, the menu script was not read); Splitscreen opens its player set-up |
| fo1old (before) | FlatOut: Multiplayer > Xbox Live > New Account > YES | the app exits; the launch page names `\Device\CdRom0;dashupdate.xbe` (FlatOut first tries the disc's dashboard update) |
| fo1l, fo1new | FlatOut: the same | both launches refused (the disc's `dashupdate.xbe`, then the dashboard); SIGN IN stays |
| fo1l | FlatOut: Multiplayer > System Link | the game's own "The system link cable might be disconnected. Please check the cable and try again."; OK returns to Multiplayer |

**Races unchanged.** The seeded race (seed 1234, the audit's pad script, Pinegrove) on the build before the fix (lv_base)
and with it (lv_fix): race clock, twister index and state, and all 8 cars' positions identical over 2,369 race batches
(73.0 s of race clock); the cars' heap addresses moved by 0x1000 (a different binary), so the car hashes, which hold
pointers, were left out as in the settings audit. Engine ctest 23/23 in both games' builds.

Shots: `scratch/flatout/review/live/` (not in the repository). Not checked: a console with an Xbox Live account on its
disk (the port has none to offer, so logon is never reached from the menus), FlatOut 2's split screen races.

## Engine fixes from the Harry Potter port (2026-12-21)

Shared with FlatOut: cause, fix and evidence for both games in [PORTING-flatout.md](PORTING-flatout.md), "Engine fixes
from the Harry Potter port". FlatOut 2: a scripted session from boot to its first Derby race replayed identical up
to tick 1588 on 0.1.1 and on this version (2 runs each).

## The settings menu and installer of every Xbox port (2026-12-21, 0.1.2)

The same change as in FlatOut (PORTING-flatout.md, same title: pointer, Resolution Scale labels/help/first-run step,
window title "FlatOut 2", the 0.1.x settings migration with `FO2_SCALE=200`). FlatOut 2's own figures:

- Base 640×480 (the audit's 4x shot is 2560x1920). Default Picture 4:3, so the first run on the 16" M1 Pro is 5x.
- **Cap measurement** (30 fps rule: p99 at most 34 ms, no second under 28 fps): a scripted session recorded on main
  (de00df4: boot, a new profile, Career, the car shop, the first race, about 100 s of driving), replayed under the game
  lock, window mode, the race part only (3,263 race batches, 3,228 flips per run):

| Step | Replay | mean ms | p99 ms | max ms | lowest second | GPU ms p50 (p99 max) |
|---|---|---|---|---|---|---|
| 1x | identical | 33.33 | 33.67 | 33.9 | 29 fps | 4.1 (5.0) |
| 2x | identical | 33.33 | 33.65 | 33.7 | 29 fps | 6.0 (8.4) |
| 3x | identical | 33.33 | 33.68 | 33.9 | 29 fps | 8.4 (13.9) |
| 4x | identical | 33.34 | 33.69 | 50.0 | 29 fps | 12.0 (18.1) |
| 5x | identical | 33.33 | 33.69 | 33.9 | 29 fps | 13.2 (19.2) |
| 6x | identical | 33.34 | 33.66 | 50.2 (one flip) | 29 fps | 13.7 (18.4) |
| 7x | identical | 33.33 | 33.68 | 33.8 | 29 fps | 14.7 (22.9) |
| 8x | identical | 33.34 | 33.68 | 33.8 | 29 fps | 17.6 (30.1) |

  Every step passes: the cap is 8x (`games/flatout2/game.cmake`). At 8x the GPU's busiest frames come close to the
  33 ms budget (30 ms); the 2026-12-18 bench on Pinegrove saw 29.8 fps and 12 stutters there, so 8x is the edge on an
  M1 Pro. A display wants 8x only from 3840 lines (8K), so the first run never lands there on today's Macs.
- **Determinism, the default must not change the race:** the recording (made at main's 2x) replayed with this build at
  its first-run 5x: identical 3 of 5 runs, at 2x 1 of 1; main itself at 5x 2 of 3 and at 2x 1 of 1. The differing runs
  (both builds) left the recording in the countdown (race clock -2940 against -2970 at tick 103 with every car's position
  equal, or at tick 0), on a Mac busy with other sessions' builds (load 7 to 16). Every replay of the cap sweep (load about
  3) was identical. So the flake is FlatOut 2's countdown under host load, in main too, not this change. Not fixed here.
- Running game: full screen, mouse still: no pointer at 12 s and 24 s, the pointer with the menu open at 17 s; the
  window is named "FlatOut 2".

## 0.1.3: the porting kit's shared code

The same for both games: [PORTING-flatout.md](PORTING-flatout.md), "The porting kit's shared code" and "The final kit
and 0.1.3" (Picture while running: D3D Swap is `0x248B20` here; movie slowdown: measured, not present).
