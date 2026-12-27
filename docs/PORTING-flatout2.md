# Porting FlatOut 2 (Xbox, USA and Europe)

Status: version 0.1.4, playable.

FlatOut 2 shares the engine, the settings menu and the installer with FlatOut. What both games share is in
[PORTING-flatout.md](PORTING-flatout.md): replays, engine sound, movies that stand still, picture shape while the game runs, first
Resolution Scale step, update, installer checks. This page holds what is FlatOut 2's own. **[inferred]** marks a conclusion that is
not proven. Settings proofs: [settings-audit-flatout2.md](settings-audit-flatout2.md). Measured on a MacBook Pro 16-inch (M1 Pro).

## The disc

| Fact | FlatOut 2 (USA, Europe) | FlatOut (USA), for comparison |
|---|---|---|
| Image | trimmed xiso, XDVDFS at offset 0, 2,442,461,184 bytes | 1,383,661,568 bytes |
| Title id, name | 0x454D0020 `FlatOut2` | 0x454D0009 `FlatOut` |
| Region, certificate version | 0x7, 0x2 | 0x3, 0x4 |
| `default.xbe` | 3,428,352 bytes, entry 0x0013216D, kernel thunk 0x002DF020 | 2,973,696 bytes, entry 0x000CF23A |
| `.text` | 0x11000, 2,270,756 bytes | 1,735,884 bytes |
| XDK | 5849: D3D8 15, DSOUND 11, XMV, XONLINES 17, D3DX8, XGRAPHC 9 (no WMADEC, no XVOCREC) | 5849, XONLINES 15, WMADEC |
| Kernel imports | 144 ordinals | 145 (adds NtYieldExecution) |
| Section hashes | all match the header | same |
| Data | `flatout2.bfs` (6,299 files, names hashed), `Data/Songs1`, `Data/Songs2` (FMOD FSB), `Data/Sound`, `Data/Video` (52 XMV movies, 1.21 GB) | `flatout.bfs`, `data/` |
| Engine | Bugbear's, same debug path as FlatOut; Lua 5.1; FMOD 3.75 | Lua 5.0 |

Movies come per region: NTSC 720x480 and PAL 720x576 files. The other letters of their names are not decoded.

## Shared library code

`tools/sigmatch.py` with FlatOut's program as the reference (masked byte signatures, 26 to 68 bytes) finds every XDK function that
FlatOut hooks exactly once in FlatOut 2. The AC'97 reset was compared instruction by instruction: the same code, only the addresses
differ, so the shared hook's return offsets (0x14, 0x67, 0x6F) hold.

| Function | FlatOut | FlatOut 2 |
|---|---|---|
| CRT memmove (twice) | 0x18AE50, 0x18FD40 | 0x218550, 0x21BFD0 |
| CRT SSE memcpy (computed `jmp ecx`) | 0x1486A0 | 0x1C8380 (`jmp ecx` at 0x1C83BF) |
| D3D wait for a fence (device pointer) | 0x1BB5D0 ([0x1C9F28]) | 0x240240 ([0x24C9D8]) |
| D3D vblank handler | 0x1BFEA0 | 0x242AF0 |
| D3D PGRAPH software method | 0x1C0410 | 0x243060 |
| D3D Swap | 0x1C5ED0 | 0x248B20 |
| D3D present, device create | 0x1C5B90, 0x1BDDE0 | 0x2487E0, 0x240A30 |
| D3D load of the screen palette | 0x1BD150 | 0x23DCD0 |
| D3D EnableOverlay | 0x1C68E0 | 0x249380 |
| DirectSound DSP post | 0x237712 | 0x252E89 |
| DirectSound lock, unlock | 0x2337F0, 0x233812 | 0x24EF10, 0x24EF32 |
| AC'97 rearm, reset (NABM table) | 0x23DCD9, 0x23DECF (0x251120) | 0x2594B2, 0x2596A8 (0x26C8F8) |
| XInputGetState | 0x272799 | 0x2DDBF7 |
| XPP USB driver table entries (seeds) | 0x26AF04, 0x26CCC7, 0x26C6A8, 0x26C273, 0x26C2C5, 0x26B7FF, 0x26F4DE, 0x2722D1 | 0x2D63C4, 0x2D8187, 0x2D7B68, 0x2D7733, 0x2D7785, 0x2D6CBF, 0x2DA99E, 0x2DD72F |
| XNET method reached by pointer (seed) | 0x1FDA18 | 0x2A0118 |

The game's own code matches where FlatOut's engine code was kept: the frustum builder (0x160520, 0x1E2480), the two 2D queue
functions (0x13D440, 0x1B7400 and 0x13D3F0, 0x1B73B0), the track object cull (0x119B00, 0x185B60) and the timer read (0x1B673F,
0x238E59). The particle culler (0x894A0) and Lua's `ipairs` (0x18A240, Lua 5.0) have no match.

## Translating and starting the program

`engine/tools/regen.sh flatout2` with 25 seeds translates 11,555 functions, none failed; 56 stubs, none of them real code.
What FlatOut 2 needed besides FlatOut's fixes:

| Problem | Cause | Fix |
|---|---|---|
| A call into real code stayed a stub (0x8FA40) | the start (`push ecx; push edi; mov edi, ecx`) sits after switch tables that were decoded as code; the seed landed inside an instruction | `push ecx` followed by a register save counts as a function start (`test_gap_prologue`) |
| A switch was split in two (`sub_000709E0`, a stub at 0x70ED3) | a lone `int3` between a `jmp` and the next case was taken as padding | a lone `int3` is padding only when the next function starts on a 16-byte boundary |
| The game waited for ever at the Dolby movie | the movie reader's "primed" test (0xE01D0) asks for ring index 5; reads finish at once here, so the movie thread passes 5 between two polls | a full current slot also counts as primed (`games/flatout2/hooks.c`) |
| The main menu crashed | a vtable thunk at 0x1E68A0 is reached only through a pointer, after `int3` padding | seed |
| Options changed nothing, and the first race load crashed | functions reached only through Lua tables or callbacks (the Lua Settings `__index` and `__newindex`, `GetValueMin`, sign-in calls) | seeds; `tools/immscan.py` checks every byte offset, so overlapping pushes are found |

## Game clock and step lock

**How the game keeps time.** One game loop (`sub_0006B1A0` on the game object `[0x336598]`, state `+0x458`: 1 menus, 2 race) and one
frame clock for both. `sub_00065140` reads an average over 8 frames (`[0x35BB90]`, tick `sub_001DF460`) of the GameClock timer
(`[0x35BB94]`, tick `sub_001DF210`, FlatOut's timer object), adds the rest `[0x35C3BC]` and cuts whole 10 ms steps. Under half a step
it calls `Sleep(1)` and returns 0. A frame over 40 ms is cut to 40. The step size is `(10 << [g+0x960]) >> [g+0x964]` (40 ms slow
motion, normal, 5 ms). The race batch (`sub_0007E6E0`) runs the solver in steps of at most 10 ms.

**What differs from FlatOut for the lock.** One frame site instead of two, so **Frame Rate** reads the game's state; a fourth counter
read (the average's reset, 0x1DF3BD); the race's timer on the heap; the random generator an object (`0x32AC80`: ready byte, index,
next pointer, 624 words at +0xC). The race session (`sub_000861D0`) seeds it with 0, as FlatOut's.

| Compared, seeded race (Pinegrove 1, 8 cars) | Race batches | Result |
|---|---|---|
| three runs | 3,283 | identical, with the random state and all cars' 16 KB hashes |
| a 400 ms stall after batch 500 (`FO2_STALL=500:400`) | 3,283 | identical |
| race clock and presents, batches 300 to 3,284 | 2,985 | 33.37 ms a batch, two vblanks: 100 % speed |

The car's position in the step log is the translation row of its matrix (`+0x1E0`; the matrix at `+0x1B0`).

## Race start

**Problem:** two runs with the same seed differed from the first race batch. **Cause:** the game resets the average
(`sub_001DF380`) as a race begins (0x6C5D0, event 0x3F8 at 0x6C831), but keeps the timer's carry and the step rest, which hold time
from the menus and the load. The loading screen also draws random numbers, and after the reset the race set-up still waits on the Mac.
**Fix:** at the first frame-clock tick after the reset the hook starts the lock's race clock again, clears the rest and, with
`FO2_SEED`, seeds the generator (`race_start_due` in `games/flatout2/hooks.c`).

**Evidence:** the same inputs twice, one with the load made 1.5 s slower (`FO2_START_DELAY_MS=1500`): 14,513 race batches identical.
A clock-seed path (0x1DF360 to 0x8CD60) exists on some game modes and was not checked.

## Aspect Ratio

The game has a 16:9 of its own. `XGetVideoFlags` (0x12F278, the dashboard's widescreen flag) is read by the renderer's start
(0x1B6BB8) into `[0x4295E8]`, and the cameras then give the frustum builder 9/16. That keeps the width and cuts the top and the
bottom, so it is not offered. The port reports 4:3 to the game and widens the view at the sides with the shared
`engine/src/common/wideview.c`; the height stays. `FO2_GAME_WIDE=1` keeps the game's own 16:9, for comparison.

| What | FlatOut (return address) | FlatOut 2 (return address) |
|---|---|---|
| race camera | 0x8D8E0 (0x8DA43) | 0xE1BF0 (0xE1DC9) |
| main menu 3D | 0x8F570 (0x8F635) | 0xE1240 (0xE12F9) |
| menu scene set-up | 0x6C710 (0x6CC91) | 0xBAB30 (0xBAD7D) |
| menu scene update | 0x6B710 (0x6B781) | 0xB7650 (0xB76F5) |
| sky dome | 0x11E060 (0x120298) | 0x193980 (0x1939C8) |
| direction arrow | 0x8D660 (0x8D6D7) | none |
| 2D queue: count, end | [0x3ABBD0], [0x3ABBD4] | [0x429588], [0x42958C] |
| opponent names, sun, lens flare (not squeezed) | 0x50540, 0x11F240, 0x11F730 | 0x7EA80, 0x1924F0, 0x1929E0 |

**Evidence:** pictures at race batches 400 and 1,500: more track at the sides at the same height. A seeded race at 4:3 and 16:9:
race clock, random state and all positions identical over 2,369 batches. The car hashes differ by one word, a heap pointer at car
`+0x78`.

### Race map

**Problem:** at 16:9 and Screen the map's road stood beside its arrows. **Cause:** the arrows are queued 2D quads and move to the edge
with the HUD; the road is a textured quad drawn by `0xDE490` from the race HUD (returning to `0xDEC1A`), outside the queue. **Fix:** a
hook moves its x and width the same way (`wv_span()`) around the draw and puts them back. Seen right at both shapes.

### Driver outlines in the menu

**Problem:** the outlines on the MALE / FEMALE screen stood beside the drivers. **Cause:** they are menu images (element `0x1F4F14`)
over a full-screen picture (`0x1E2F55`) that the game stretches across the whole width, but they were narrowed to the 4:3 middle.
**Fix:** tall, narrow menu art (at least 150 units high and 1.8 times its width, `menu_art_height`) keeps the stretch. Squeezing the
full-screen picture instead makes the menu video and the car shop 4:3 with black sides: do not.

### HUD pieces apart in a wide picture

**Problem:** at 16:9 the song title left its plate, the opponent's health bar left its portrait, and black bars stood beside a
popup's frame. **Cause:** FlatOut 2 draws its 2D queue many times a frame, and each element's side was chosen alone within one draw.
**Fix** (`wideview.c`, rules in `wideview_logic.h`, `test_wideview_logic`): elements are kept for the whole frame, counted at the game
loop's clock read. At the end of a frame they are joined into pieces: a caption drawn right after its plate and lying in it, or
pieces that share a whole edge. A piece with a part at one edge goes there whole; with parts at both edges or none it stays in the
middle. The next frame uses that. Overlap alone does not join: the popup's plate lies over the position and lap counters. An element
that was not in the frame before decides alone, for one frame.

**Evidence:** popup, health bar, START RACE panel and Career popups whole. Races at 16:9 and 4:3 identical: FlatOut 2 over 597 batches,
FlatOut over 2,994.

## Picture brightness: the game's own screen curve

**Problem:** sky and road looked too bright, "like HDR". **Cause:** the port showed the frame buffer as it is. The game turns
`Data.Effect.Gamma.xbox` (RGB_Multiplier, RGB_Offset; defaults 1.0811 and -20.68, changed by track data) into a curve at 0x1BE8C0 and
gives it to D3DDevice_SetGammaRamp (0x23B660). The Xbox sends every pixel to the TV through that palette.

The curve of a race (Pinegrove, every 16th level): red 0 6 23 40 57 74 90 107 124 141 158 174 191 208 225 241 255; green and blue 0 6
22 38 54 70 86 102 118 134 150 166 182 198 214 230 245. So the race is about 10 levels darker in green and blue, warmer, and white
stops at 245.

**Fix:** the shared hook `xdk_d3d_dac_palette` takes the curve from the palette load (0x23DCD0) into `kernel/video_gamma.c`; the present
shaders apply it before the **Gamma** choice. FlatOut (0x1BD150) loads only a straight curve, so its picture does not change.
**Evidence:** the shown pixels equal curve(frame buffer) with a mean error of 2 to 3 levels from scaling the picture (5 to 10 without the
curve). Races are identical with it. The game draws its own bloom; the port adds none.

**Cars bright on their sunny side: no fault found.** The light comes through the paint's cube maps (with `RECOMP_VK_CUBE=0` the cars are
much darker): stage 1 samples the track's 128 px environment cube, stage 3 a 128 px SZ_A8 cube with a broad gradient, turned
with the car by the vertex program. The combiner and the vertex program were compared with xemu's source; the math matches. So it is
the game's own lighting as far as the code shows. Not compared with a real Xbox.

## 60 fps

**Frame Rate** 60 asks D3D for one vblank a present instead of the game's two, as in [FlatOut](PORTING-flatout.md#60-fps).

- **Speed:** 16.683 ms of race clock a frame, exactly one vblank: 100 %. The race clock moves in whole 10 ms steps at both rates (30
  fps: 30 and 40 ms a frame; 60 fps: 10 and 20 ms), so the physics keep the Xbox's step.
- **The race differs from 30 fps.** With the same input by race time (`FO2_PAD_MS=1`) all 8 cars are equal for the first second; the
  random state is apart from the start, and the other cars drift within 2 s (after 30 s 5.8 m for the player's car, up to 104 m
  for the others).
- A race keeps the rate it started with.
- Measured at 60: 60 fps at 2x, 59.8 at 4x, 53.3 at 8x (86 % speed).

## Pause

As in FlatOut (`games/flatout2/pause.c`), with one difference: Start is pressed only while the race clock moved within the last 250 ms, so
it never unpauses a paused race. **Evidence:** opened at race clock 52.9 s, the game's own pause menu came and no race batch ran after
it. Not checked: the finish.

## Stunts hung at the launch

**Problem:** in a stunt (High Jump, also its demo) the car rolled a little and the game froze. **Cause:** the physics broadphase
(`0x1D60F0`) walked its sorted lists for ever, because one body had a NaN position. It came from the bit reader `0x1C6414` of the driver's
animation. That code computes `and ecx, 0x80000007`, loads a pointer into `ecx` and only then branches with `jne`. Two paths lead into
that branch; the translator merged them and read `ecx` again at the branch: the pointer, never zero. Reads that started on a byte
lost the last byte of every 16-bit value.
**Fix:** the join uses the result saved where the flag was set (`test_flag_join_dest_reload.py`).
**Evidence:** the demo jump and two rounds launched by hand: the driver flies, lands, and the results show. A recorded race is
identical over 11,540 batches before and after.

**Method.** A NaN is found by a probe at every function entry that names the first call which leaves the body's fields NaN; then one
function back per run.

Found on the way, fixed with tests: `fprem` and `fprem1` did not write the x87 status, `fxtract` was dropped, `fscale` cast NaN
exponents to int. Limit: the x87 stack holds doubles, not 80-bit values.

## Menu after a stunt

**Problem:** the menu's backdrop and video showed white and grey blocks after a stunt. **Cause:** the renderer keeps each render target by
address. The stunt's targets at `0x815BE000` (128x128) and `0x815C6000` (256x256), cleared to white, stayed after the game had freed that
memory and loaded menu textures there, and the menu read them. **Fix:** a target whose guest bytes change is dropped. Only the game's own
code can change them, because the renderer never writes guest memory here (`retire_overwritten_targets`, once a frame).
**Evidence:** after a Baseball stunt the menu video is as before; no target is dropped in normal races.

## A race stopped at its loading screen

Seen once, after many stunts (Single Event, Figure of Eight 1). The log repeated `[PB] NOP(1709) trap still pending` and
`[OHCI0] guest IRQL never dropped`: the graphics trap waits for the interrupt routine, which waits until no thread holds
DISPATCH_LEVEL. It did not come back in scripted runs, so no cause is proven. Fixed on the way:

- `fs:[0x24]` (the IRQL) was read as memory, always 0. DirectSound's lock (`0x24EF10`, `0x24EF32`) raised and "lowered" the IRQL
  inside interrupt routines. It is the thread's IRQL now (`test_lifter_kpcr_irql.py`).
- `fs:[0x58]` (a DPC is active) was memory too; it is the runtime's count per thread now.
- Two flag joins were never taken in game code: `0x15FE94` and `0x1BD60`.

If it comes back, the log names the threads that hold DISPATCH_LEVEL (`[IRQLHOLD]`).

## Xbox Live: the app closed

**The rule for every port:** the game must believe that the console is offline (no network cable, no Xbox Live). Every online path ends
in the game's own message or a harmless return, never in a crash or a hang.

**Problem:** Main Menu > Xbox Live > SIGN IN > New Account, then YES to "you must return to the Xbox Dashboard": the app closed.
**Cause:** the game asked to leave. XONLINE's launcher (`0x273489`) calls XWriteTitleInfoAndReboot (`0x12FE2B`) with the dashboard as
target and reason 7. That fills the launch data page (type 1, the reason at +0x400) and calls `HalReturnToFirmware(2)`, which ended the
process. If the call returns, the game takes the error back through XLaunchNewImage (`0x12FE67`): a refused launch is a path it has.

**Fix** (shared, `engine/xboxrecomp/src/kernel/launch_policy.h`): a reboot into the dashboard for anything but its main menu (reason 0) or
an error (reason 1) is refused. The call returns `STATUS_UNSUCCESSFUL`, and the launch page is blanked, because XGetLaunchInfo
(`0x12FDC7`) would hand it back later. Quitting, errors and launching another title still end the app. Test: `test_kernel_parts`
(`launch_policy`).

**Evidence:** YES twice: refused twice, SIGN IN stays on screen, B returns to the main menu. A seeded race is identical over 2,369 batches
with the fix.

**The other online paths** (read in the code). `CableDisconnected` (`0xF8530`) asks the PHY through the kernel and gets "disconnected".
XNet takes its no-link branch (`0x29F0FE`). XOnline's logon fails at once with `0x80151000` (`0x27807A`), so nothing waits on the network.
Multiplayer shows Party Mode and Splitscreen only; that it hides System Link because of the cable is [inferred]. Two paths were not
reached: the hand-off to `update.xbe` (`0x273808`, after a logon) and an unbounded wait before a reboot (`0x26D70C`, only with online
tasks running). Split-screen races were not played.

## Resolution Scale: the cap

The rule and the first step are [FlatOut's](PORTING-flatout.md#resolution-scale-the-first-step-and-the-cap). One recording (a new
profile, Career, the first race: 3,263 race batches, window mode) replayed at each step, every replay identical:

| Step | mean ms | p99 ms | max ms | lowest second | GPU ms p50 (p99 max) |
|---|---|---|---|---|---|
| 1x | 33.33 | 33.67 | 33.9 | 29 fps | 4.1 (5.0) |
| 2x | 33.33 | 33.65 | 33.7 | 29 fps | 6.0 (8.4) |
| 3x | 33.33 | 33.68 | 33.9 | 29 fps | 8.4 (13.9) |
| 4x | 33.34 | 33.69 | 50.0 | 29 fps | 12.0 (18.1) |
| 5x | 33.33 | 33.69 | 33.9 | 29 fps | 13.2 (19.2) |
| 6x | 33.34 | 33.66 | 50.2 (one flip) | 29 fps | 13.7 (18.4) |
| 7x | 33.33 | 33.68 | 33.8 | 29 fps | 14.7 (22.9) |
| 8x | 33.34 | 33.68 | 33.8 | 29 fps | 17.6 (30.1) |

Every step passes: the cap is 8x (`games/flatout2/game.cmake`). It is the edge on an M1 Pro: the GPU's busiest frames take 30 of 33 ms, and
another run on Pinegrove had 29.8 fps with 12 stutters. A display needs 3840 lines before 8x is its first step.
