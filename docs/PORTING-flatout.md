# Porting FlatOut (Xbox, USA)

Status: version 0.1.4, playable.

Each problem, its cause, the fix and the evidence. What both games share stands here; what is FlatOut 2's own is in
[PORTING-flatout2.md](PORTING-flatout2.md). The proof of each setting: [settings-audit-flatout.md](settings-audit-flatout.md).
All figures were measured on a MacBook Pro 16-inch (M1 Pro).

## The disc

| Fact | Value |
|---|---|
| Image | XDVDFS ("xiso", trimmed), partition at offset 0, 1,383,661,568 bytes |
| Title | `FlatOut`, title id 0x454D0009, region 0x3, certificate version 0x4 |
| `default.xbe` | 2,973,696 bytes, entry 0x000CF23A, kernel thunk 0x00273BC0, 22 sections |
| XDK | 5849: D3D8 (QFE15), DSOUND, XMV, WMADEC, XONLINES |
| Data | `flatout.bfs` (one archive), `data/` (FMOD sound banks) |
| Section hashes | all match the header |

The installer copies only `default.xbe`, `flatout.bfs` and `data/`. `update.xbe` and `dashupdate.xbe` are Microsoft's
dashboard updaters and are never run.

## Translating the program

`engine/tools/regen.sh flatout` with the 22 entry points of `games/flatout/seed_functions.json` (each with its reason) translates
10,017 functions, none failed. `tools/stubcheck.py flatout`: 86 stubs, none of them real code.

| Cause | Fix | Test |
|---|---|---|
| `mov edi, edi` padding after a `ret` and before a switch table was taken for a function start; the table's bytes became a function | `functions.py` `_pass_gap_prologues` skips a candidate whose first 4 bytes overlap a known jump table | `test_gap_prologue.py` `JumpTableAfterRetTest` |
| Shared tails, functions only reached by an immediate or a pointer, and starts after a lone `int3` inside a long function are not found | seeds | stubcheck; `tools/immscan.py` lists such targets |
| `cpuid` did nothing: a feature check read whatever its registers held | `xbox_Cpuid` (`kernel_hal.c`) answers as the Xbox's Pentium III (family 6, model 8, stepping 10; MMX, CMOV, FXSR, SSE; no SSE2) | `test_lifter_cpuid.py` |
| `fcmovcc` (FPU conditional move) did nothing | translated like `cmovcc`, with the condition of the last flag setter | `test_lifter_fcmov.py` |
| A branch, `setcc` or `fcmov` after `fcomi`, `fucomi` or `sahf` treated a compare with a NaN as "greater"; x87 sets ZF, PF and CF for it | the condition table tests each flag as the hardware sets it (`g_fp_cmp == 2` is unordered) | `test_lifter_fcmov.py` |
| `lahf` after such a compare did nothing. Lua's `ipairs` (0x18A240) tests a float that way, so it returned 1.0 as its iterator and the menu track was loaded five times, until memory was full | AH is loaded from the compare | `LahfAfterFcomiTest` |
| Two paths that set flags with different widths and then share one branch were not merged; the branch read a value that was never set. A race ended 5 seconds after its start (`je` at 0x56D0F) | such joins are merged for the conditions that do not depend on the width | `test_flag_join.py` |
| After `comiss`, `jb`, `jbe`, `je` and `jp` did not follow the hardware on a NaN | corrected | `test_flag_sse_compare.py` |
| A jump table whose slot 0 is 0 (0x20194C, the network library's checksum) ended both table readers | the zero slot is skipped | `test_jump_table_null_slot.py` |

Left over: some immediate targets inside functions are exception blocks (`__finally`, `__except`); they run only on an exception.
The block at 0x00193729 is reached only from 0x00193701, which has no known caller. Seeding it splits a function, so it is
listed in `games/flatout/stubcheck.json`.

**Lesson.** A C function that only a script engine calls, registered by pointer (`push func; push name; call register`), is
invisible to the call graph. It fails with one `[ICALL] Failed to resolve` line and a menu that silently does nothing. FlatOut's
volume bars did not move for this reason: a slider writes `Settings.Audio.<name>`, whose `__newindex` is `sub_00040530`
(registered at 0x40B99). It is a seed now. After each translation look at every such pair (`tools/immscan.py` lists them) and
search the logs for failed indirect calls.

## XDK library hooks

FlatOut and the NFS Underground games use the same XDK 5849 libraries. The hooks' bodies are in `engine/src/xdk/` (shared);
`games/flatout/hooks.c` gives FlatOut's addresses, found with `tools/sigmatch.py` from the NFS Underground 2 program (one match
each) and checked by disassembly.

| Function | FlatOut | Why it is replaced or wrapped |
|---|---|---|
| CRT memmove (twice) | 0x0018AE50, 0x0018FD40 | jumps through a table by register value; one native memmove |
| CRT SSE memcpy | 0x001486A0 | aligns with a computed `jmp ecx` into its own `movsb` run; the same native memmove |
| D3D wait for a fence | 0x001BB5D0 (device at [0x001C9F28]) | hands the GPU semaphore to the pushbuffer executor |
| D3D vblank handler | 0x001BFEA0 | raised IRQL; retired flips counted for the executor |
| D3D PGRAPH software method | 0x001C0410 | raised IRQL |
| D3D load of the screen palette | 0x001BD150 | gives the game's screen curve to the picture; FlatOut loads only a straight one |
| D3D Swap | 0x001C5ED0 | the end of a frame |
| DirectSound DSP post | 0x00237712 | no DSP: the runtime completes the command word |
| AC'97 channel reset | 0x0023DECF (NABM table 0x00251120) | the original spins on a stale register copy; same sequence, completes at once |

## What stopped the game from starting

All of these fixes are in the shared runtime.

| What happened | Cause | Fix, test |
|---|---|---|
| The movie code freed the decoder while it ran; the heap broke | `GetExitCodeThread` (`sub_000CCA28`) reads the kernel's thread object: signal state at +4, exit status at +0x120. The runtime gave the thread's TIB, so every thread read as ended | each thread has a KTHREAD-shaped object; `test_guest_sched` |
| Movies played sound but no picture | D3D's `EnableOverlay` (0x1C68E0) writes PVIDEO STOP and spins until BUFFER reads 0 | the register thread clears BUFFER on a stop, as the hardware does; the overlay is drawn |
| Movies ran at a third of their speed | DirectSound turns SECTL's sample counter off and on around voice-list edits. The guest sits in that gap for whole frames, which were run as silent ones; the movie is paced by the sound | a gap shorter than `EP_CATCHUP_US` stops the sound clock and the frames are made up |
| Lua's error recovery jumped into the middle of a function | `longjmp` slots of functions that had returned were still used | slots below the current esp are dropped (`jmp_slots.h`); `test_jmp_prune` |
| Memory could not be committed | the guest commits 4 KB pages, macOS has 16 KB pages | the range is widened to host pages; `test_commit_small_page` |
| A crash in the network library's DHCP timer | the kernel reported a network cable | `PhyGetLinkState` reports no link, as a console without a cable |
| Every 3D picture was black | `SET_VIEWPORT_SCALE` was ignored. The graphics chip keeps scale and offset in transform constants 58 and 59, which FlatOut's vertex programs read | fixed in the executor; `test_viewport_ctx_slots` |
| Teal patches on the ground | the ground reads a 128x128 R5G6B5 shadow map; its clear value was taken as A8R8G8B8 | the value is converted from the surface's format (`nv2a_clear_argb`); `test_clear_value_format` |
| Music, menu sounds and races were noise | `MmGetPhysicalAddress` returned heap addresses unchanged. They overlap the physical offsets of the contiguous arena, so the sound chip read other bytes | heap addresses carry bit 26, above the console's 64 MB (`xbox_phys_tag.h`); all bus readers understand it; `test_lowram_tag`, `test_usb_pad` |

Tools that found them: `RECOMP_WATCHDOG_SECS=<n>` prints the main thread's guest stack (`engine/xboxrecomp/tools/stackwalk.py`
makes a backtrace of it); `RECOMP_TRAP_NULL=1` catches a write to address 0; `RECOMP_MTL_SKIP_FILE` leaves out draws to find the one
that paints a wrong area; `FO1_PROBE_LOAD=1` logs the track loader and Lua errors.

## Game clock and step lock

**How the game keeps time.**

- Physics runs in fixed 10 ms steps: the car update `sub_00037690` gets `dt = 0.0100` on every call.
- How many steps a frame runs comes from timer objects (`sub_0015D970`: `QueryPerformanceCounter`, which is `rdtsc` at the
  console's 733,333,333 Hz; whole ms are kept, the rest is carried). The race loop (`sub_000561F0`) gathers the time of timer
  `0x3AA228`, and `sub_0004FFB0` runs that batch of steps. `[world+0xF1D0]` counts batches, `[world+0xF24C]` is the race clock in
  ms (it starts at -3000). The menus have their own accumulator (`0x6A134`).
- Every present asks for two vblanks, so on the Xbox a frame is 1001/30 ms and the timers see 33 or 34 ms.
- The game's MT19937 (`sub_00144E10`, state `0x3ACF58`, index `0x2B3F68`) and the CRT `rand` are seeded with 0 when the race loop
  starts. Read in the code: the same generator serves the other cars, debris, sound pitch, rumble and Lua's `math.random`. Before
  the race it shuffles the entrants, with a boot seed from the clock.

**The step lock** (`engine/src/common/steplock.c`, arithmetic in `steplock_logic.h`, `test_steplock_logic`):

- The timer objects get a virtual counter; every other reader keeps the real one.
- The counter moves only with the game loop's own frames: each read from the menus' accumulator (`0x6A13B`) or the race loop's
  stopwatch (`0xA6869`) adds the present interval (`[0x1C9E8C]`), as on an Xbox that never misses a vblank.
- At the race loop's entry the vblank arithmetic starts again and the race timer's carry is cleared.
- Two seconds without a frame: the counter follows real time and says so in the log (movies, loads).

**Lesson.** Counting presents instead of frame reads is wrong: how many presents fall between two clock reads depends on the Mac.
At 4x the race gained 10 ms that way.

**Evidence**, one seeded Career race (Bay Amateur Run, `FO1_SEED=1234`, the same input by race step):

| Compared | Race batches | Result |
|---|---|---|
| two runs at 1x | 3,018 (100 s, with a crash and the driver thrown out) | identical in every field |
| 1x and 4x | 3,019 | identical positions, race clock and random state |
| 1x and a 400 ms stall after batch 500 | 3,004 | identical positions, race clock and random state |
| wall time | batches 500 to 2,500 | 66.67 s for 66.73 s of race clock |

Without `FO1_SEED` the starting grid differs from run to run. That is the original game's behaviour and stays for players.

## Replaying whole sessions

`tools/record_play.sh` records the controller from the first read on, menus included, and replays it. In a race a row belongs to a
race batch. Menus and loads follow the Mac's time, so their rows need another key:

- FlatOut reads the controller as fast as the Mac allows, so a read count does not place a menu press the same way twice. Its menu
  rows go by the ms since the previous change (`menu_by_ms`). FlatOut 2's go by read count (`menu_by_read`).
- With `FO1_SEED` the lock's clock and the random state start again at the first race frame. Without that the load time reaches the
  race.
- A menu row that is still waiting when a race starts must go by its own key. Held back, it blocks every row after it.
- Car addresses, and the car hashes that hold pointers, move when a setting or another build takes more memory. Compare
  positions, the race clock and the random state.

**Limits.** In a long recording FlatOut left its replay at the start of the second race: a later race start can be missed. FlatOut 2
sometimes left it during the countdown, most on a busy Mac: the last menu press can come before the screen that takes it.
Positions were equal up to there. Both are limits of the replay tool; they were not looked for again in this version.

**Release check.** Version 0.1.4 against 0.1.3, same recordings, same seed, new settings at their start values:

| What | FlatOut | FlatOut 2 |
|---|---|---|
| Race steps, every logged word equal | 6,833 | 6,854 |
| Pictures at fixed steps | 10 of 10 equal | 9 of 10; the tenth differs only in the box with the song title |
| Sound level (0.1.3, 0.1.4) | -18.54, -18.45 dBFS | -20.61, -20.68 dBFS |
| Pictures a second at 3x, full screen, start of a race (0.1.3, 0.1.4) | 29.1, 29.4 | 30.0, 29.9 |

A new profile is written byte for byte the same, and a saved profile of 0.1.3 opens and starts its race. Not checked: a race driven to
its finish (in FlatOut the replayed car stands still for most of the run after a crash).

## Saves

**Problem:** a new profile was reported damaged at the next start. **Cause:** the kernel refused `NtWriteFile` from FlatOut's heap,
which lies in the extended address space above the RAM mirrors; the buffer check did not know that space. **Fix:** the check also
accepts committed pages there (`guest_vmem_committed`, with a test). **Evidence:** the next start read `options.sav` and
`player001.sav` and went to the main menu.

## 60 fps

The game creates its D3D device with a present interval of two vblanks: `sub_001BDDE0` copies it to `[0x1C9E8C]` (a flag bit and the
count), and the present function `0x1C5B90` reads it at every present. **Frame Rate** 60 writes a count of 1 there at the game loop's
frame read. The step lock then adds one vblank a frame, so the game's timers still see the console's time.

- **Speed:** the race clock moves 1001/60 ms a frame, 100.1 % of real time at 2x.
- **The race is not the 30 fps race.** With the same input by race time (`FO1_PAD_MS=1`) the random state differs before the start,
  because some code draws a number once a frame. The other cars are up to 300 m apart after a minute. The player's car covers the
  same ground within about 3 % in the first 8 s. So it is a Tweak, off by default, and its help says so.
- A race keeps the rate it started with: the choice is taken over at the menus' frame read only.
- **Pitfall:** `sub_000561F0` has a quarter-speed mode (`0x56748`). A wrong flag join in `sub_00111C60` and `sub_00112020` switched it on
  at 60 fps, and the race ran at 78 % speed. If a race is slow at a steady picture rate, look there first.

| 60 fps, seeded race | Frames | Game speed |
|---|---|---|
| 1x | 60 fps, p99 17.4 ms | 100.1 % |
| 2x | 60 fps, p99 19.1 ms | 100.1 % |
| 4x | 59.5 fps, p99 24.9 ms | 99.3 % |
| 8x | 58.4 fps, p95 29.1 ms | 96.8 % |

## Pause

The settings menu pauses a race with the game's own pause (`games/flatout/pause.c`). The menu only records the request. On the game
thread, after `XInputGetState` (`sub_00272799`), Start is pressed for one poll and released on the next, each with a new packet
number: the game decodes only changed packets (`0x16886F`). This happens only in a running race: a race batch in the last 250 ms, race
clock above 0, pause byte `[[0x2C65C0]+0x2810]` clear. Closing the settings menu leaves the game's pause menu up.

**Evidence:** opened at race clock 12.02 s, the game's PAUSED menu came and the clock stopped at 12.05 s. During the countdown nothing is
pressed (read in the code). Not checked: the finish, split screen.

## Controls

The labels follow the game's own Options > Controls > Configure Controller, Layout #1 (the default): right trigger throttle, left trigger
brake, left stick and D-pad steering, A handbrake, B nitro, X gear down, Y gear up, Black look back, White reset, Back camera, Start
pause. The right stick has no label.

Enter is the A button only. On A and Start together it selected an entry and paused at once
(`games/flatout/tests/game_table_checks.inc`).

## Picture shape while the game runs

A changed **Aspect Ratio** is taken over at the end of a frame. **Problem:** the change did nothing until the next start. **Cause:** the
end of a frame was looked for in Swap's present (`0x1C5D80`, FlatOut 2 `0x2489D0`), which these games do not reach in normal play.
**Fix:** `sl_frame_end()` sits on D3D's Swap itself (`0x1C5ED0`, `0x248B20`). **Evidence:** seen in the menus of both games and in a
FlatOut race (wider view, HUD at the edges). How the wide picture works: [settings audit](settings-audit-flatout.md#aspect-ratio).

## Engine sound: cause and fix

**Problem:** the engine sounded harsh and too loud at high revs and crackled when the revs changed fast. Music and other sounds were
clean.

**Facts.** The sound effects are one bank of mono Xbox ADPCM samples at 22,050 Hz, flagged as 3D sounds; the music is 2D stereo. So the
engine takes paths that music does not: the 3D mix bins 6 to 9 and the reverb send, bin 10. Mono effects go to the centre (bin 2) and the
bass channel (bin 3) at the same level.

**Cause.** The port runs no DSP program; `apu_dsp.c` mixes the 32 bins down itself. It added the bass bin, the 3D bins and the reverb send
as dry sound. In a race the left channel was at -0.8 dBFS RMS, and the limiter behind it bent the whole race. The volume of a voice
also jumped once a frame.

**What the Xbox does** (read in the XDK's DSP programs, matched in FlatOut's program): the stereo program skips the bass channel; the
centre goes to both sides at -3 dB; bin 10 only feeds the reverb; bins 6 to 9 pass a crosstalk canceller (about 0.565 for a sound
that is the same on both sides), and the back pair is added at -3 dB.

**Fix** (`engine/xboxrecomp/src/apu/`, shared):

1. Mix-down: bass 0; bin 10 0; bins 6 and 7 at 0.565, 8 and 9 at 0.565 x 0.707.
2. The limiters are exactly linear up to 80 % of full scale and bend only above (`apu_mixmath.h`).
3. Each voice's gain moves to its new value over the 32 samples of a frame. Samples are read with 4-point Hermite interpolation. A
   one-shot keeps the samples of its last frame. A seek restarts the resampler. The resampler takes as many samples as before, so the
   game gets the end of a voice at the same frame.

| Seeded race | Menus RMS | Race, last 15 s | Energy above 11 kHz |
|---|---|---|---|
| before | -19 dBFS | -9 dBFS, peak held at 15,789 of 32,767 | -33.7 dB |
| after | -23 dBFS | -10 to -16 dBFS, peaks to 31,204 | -35.1 dB |

Tests: `test_apu_mixmath`, `test_apu_downmix`, `test_apu_loop_end`. Races are identical with the change. A listening test found no fault
left in either game. Open: a sound that sits on one side only is about 5 dB too quiet; there is no reverb; the sound was not compared
with a real Xbox.

**Looping voices lost a sample.** Samples are read from CBO to EBO inclusive, 32 at a time, but the loop ended at `cbo >= ebo`. A loop of
32k+1 samples lost its last one every lap. The check is `cbo > ebo`; `test_apu_loop_end`. Three of FlatOut's loop points have
such a length.

## Movies that stand still

A movie is paced by its sound, a stream voice with two packet lists. Two faults could stop it for ever. Both are fixed in the shared
sound code.

**An empty list reported as played.** While the voice waited on an empty list, the mixer (`voice_get_samples` in `apu_vp.c`) reported
that list as done in every frame, from a packet count it had read a moment before. If the game queued a packet in between,
DirectSound took it for played and put the next one into the other list. The voice went on waiting. A paused Mac makes it more likely,
because the sound runs dry. **Fix:** the report is written only for a list that was emptied while it played (porting kit
`e076bd1`). Test: `test_apu_stream_wait`.

| Starts of FlatOut | Without the fix | With it |
|---|---|---|
| paused for 60 s in the second logo movie | 2 of 12 stood still | 0 of 12 |
| delays put into the critical moment | 11 of 12 | 0 of 12 |

Without a pause it did not happen in 52 plain starts and 20 replay starts. With the fix, 20 starts with the movies skipped at different
moments all reached the menu.

**A voice reported as finished.** The mixer notes a voice that is off while it walks the voice list, and reports it at the end of the
frame. If the game switches the voice on in between, DirectSound takes the playing voice out of the list. **Fix:** the mixer looks at
the voice again, and that look and the report are one step for the game's commands (porting kit `b64384c`). Test:
`test_apu_idle_report`. It was seen in NFS Underground, not in FlatOut.

**Movies after a slowdown.** Measured, no fault: with the game stopped 12 ms of every 32 ms for 15 s during the first movies, FlatOut's
intro sound lasts 56.05 s as without it, and FlatOut 2's sound has the same timeline.

## Texture stages in use

Counted over boot, menus and one race of each game (`RECOMP_MTL_PROBE=1` with a counter): FlatOut uses texture modes 0, 1 and 3,
FlatOut 2 uses 0, 1, 3 and 15. Neither used PROJECT3D (2) or bump mapping (6, 7), and no texture had signed channels. Other tracks,
weather and the stunts were not counted.

## Known limits

- **Signed texture channels** are read as unsigned in compressed (DXT) textures and in images over 2048 x 1024. The log says so
  (`signed channels ... read unsigned`). Neither game was seen to use signed channels.
- **"The game is running" in the installer** looks for the app's full path in the process list. A game started from a shell with a
  relative path, or in the moment between that check and the swap of the app, is not seen.

## Loading bar

The bar jumps, closes before it is full and has a gap at its left end. It is drawn at `0x7A200`; its fill is
`[obj+0x174] / [obj+0x170]`, where `+0x174` grows by a step each frame. It measures time, not data, and the Mac loads much
faster than the Xbox. The gap is not explained.

## A black shape for one frame

Seen once in a 12-minute recording: a large black triangle over the top left of the picture for one frame, at a race start on a sunset
circuit (race clock 0:05.11). Not reproduced, cause unknown.

## Xbox Live and System Link offline

The games must believe that the console is offline. Cause, fix and evidence of the Xbox Live fault:
[PORTING-flatout2.md](PORTING-flatout2.md#xbox-live-the-app-closed). In FlatOut:

- **Multiplayer > Xbox Live > New Account > YES.** FlatOut first asks for the disc's dashboard update (launch page type 1, path
  `\Device\CdRom0;dashupdate.xbe`, reason 7), then for the dashboard. The kernel refuses both, and SIGN IN stays on screen.
- **Multiplayer > System Link** shows the game's own "The system link cable might be disconnected"; OK returns to Multiplayer. The
  kernel reports no link (`PhyGetLinkState` = 0).
- Splitscreen opens its player count and car choice. A split-screen race was not played.

## Resolution Scale: the first step and the cap

Until the player chooses a step, each start takes the smallest step that fills the display's height at the chosen Aspect Ratio
(`games/common/scale_row.inc`), never above `GAME_SCALE_SMOOTH_MAX` (`games/<id>/game.cmake`). On a 3456x2234 display that is 5x.
`settings.ini` holds only choices that differ from the default, so an untouched step follows the display.

**The cap** for a 30 fps game: the highest step at which a Career race keeps the p99 frame time at 34 ms or less and no second under
28 fps. FlatOut's recording (Bay Amateur Run, 2,960 race batches, window mode) replayed at each step, every replay identical:

| Step | mean ms | p99 ms | max ms | lowest second | GPU ms p50 (p99 max) |
|---|---|---|---|---|---|
| 1x | 33.33 | 33.68 | 33.8 | 29 fps | 3.6 (8.7) |
| 2x | 33.33 | 33.65 | 33.7 | 29 fps | 5.2 (8.4) |
| 3x | 33.33 | 33.67 | 33.8 | 29 fps | 6.7 (12.6) |
| 4x | 33.33 | 33.67 | 33.9 | 29 fps | 6.3 (15.5) |
| 5x | 33.33 | 33.65 | 33.9 | 29 fps | 12.2 (16.6) |
| 6x | 33.33 | 33.65 | 33.8 | 30 fps | 13.7 (18.2) |
| 7x | 33.34 | 33.68 | 44.9 | 29 fps | 13.1 (19.6) |
| 8x | 33.36 | 33.66 | 110.8 (one flip) | 28 fps | 13.7 (18.8) |

(29 in "lowest second" is the edge of a one-second count of a steady 30 fps.) Every step passes, so the cap is 8x.

## Updating from 0.1.0 and 0.1.1

Those versions wrote every row's value as soon as the player changed one. So `FO1_SCALE=200` or `FO2_SCALE=200` in their
`settings.ini` does not say that the player chose 2x. `games/flatout/installer/migrate_settings.py` leaves out only that line, once, and
keeps the old file as `player/settings-0.1.ini`. All other values and the saves stay. FlatOut 2 uses the same script.

A mark (`player/settings-migrate.pending`: the old version and a hash of the file) is written before the app swap and removed after the
change. **Lesson:** without the mark a failed change was never tried again, because the swap had already replaced the version that
the check looks at. The change is made only while the file is still the marked one. Tests: `games/flatout/tests/`.

## Installer checks

Run without a window from the DMG, for each game, with a throwaway `HOME`: install, start, update from 0.1.3 (saves and settings
stay), the same version again, quit through the menu, Rebuild and Remove refused while the game runs, Remove with and without the
saves, Stop (no app and no game files left), a wrong disc refused. New installs took 338 s (FlatOut) and 531 s (FlatOut 2) on a
Mac that also did other work.

With both games installed, Rebuild and Remove of one left the other's app and folder unchanged (103 files compared). Not checked: a game folder on
another drive than the app.
