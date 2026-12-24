# Porting FlatOut (Xbox, USA)

How the port was made: cause, fix and evidence for each step. The settings proof is in
[settings-audit.md](settings-audit.md).

## The disc

| Fact | Value |
|---|---|
| Image | XDVDFS ("xiso" trimmed), partition at offset 0, 1,383,661,568 bytes |
| Title | `FlatOut`, title id 0x454D0009, region 0x3, certificate version 0x4 |
| `default.xbe` | 2,973,696 bytes, entry 0x000CF23A, kernel thunk 0x00273BC0, 22 sections |
| XDK | 5849: D3D8 (QFE15), DSOUND, XMV, WMADEC, XONLINES |
| Data | `flatout.bfs` (one archive), `data/` (FMOD sound banks) |
| Protection | none: every section hash matches the header, no media checks |

The installer copies only `default.xbe`, `flatout.bfs` and `data/`. `update.xbe` and `dashupdate.xbe` are Microsoft's
dashboard updaters and are never run.

## Lift (2026-12-16)

`engine/tools/regen.sh flatout` with `games/flatout/seed_functions.json` (11 seeds) lifts 10,047 functions, none failed.
`tools/stubcheck.py flatout`: 0 stubs into real code. `tools/immscan.py`: 0 immediate targets outside known functions.

| Cause | Fix | Evidence |
|---|---|---|
| `mov edi, edi` padding after a `ret` and before a switch table was taken for a function start; the table's bytes became a function | `functions.py` `_pass_gap_prologues` skips a candidate whose first 4 bytes overlap a known jump table | `test_gap_prologue.py` `JumpTableAfterRetTest` (failed before, passes after); 10 spurious stubs gone |
| Shared tails, functions only reached by an immediate, and starts after a lone `int3` inside a long function were missed | 11 seeds, each listed with its reason in `games/flatout/seed_functions.json` | stubcheck 0 real stubs |
| `cpuid` was lifted as a no-op: a feature check read whatever its registers held | the lifter calls `xbox_Cpuid` (kernel_hal.c), which answers as the Xbox's Pentium III (family 6, model 8, stepping 10; MMX, CMOV, FXSR, SSE; no SSE2) | `test_lifter_cpuid.py`; 8 `cpuid` sites in FlatOut, 0 left untranslated |
| `fcmovcc` (FPU conditional move) was lifted as a comment: the move never happened | lifted like `cmovcc`: the jcc condition of the last flag setter (after `fcomi`: `g_fp_cmp`), then `st(0) = st(i)`; one with no flag setter in its block is reported as UNIMPL | `test_lifter_fcmov.py`; all 22 FlatOut sites (`fcmovb` 12, `fcmovnb` 8, `fcmovnbe` 2) lifted |
| A branch, `setcc` or `fcmov` after `fcomi`/`fucomi`/`sahf` treated an unordered compare (a NaN) as "greater"; x87 sets ZF, PF and CF for it | the condition table tests each flag as the hardware sets it (`g_fp_cmp == 2` is unordered) | `test_lifter_fcmov.py` truth table: 8 conditions x 3 setters x 4 outcomes; found by a Codex review. The same lifter is in the NFSU and NFSU2 ports |

Residual: 15 immediate targets inside functions are SEH `__finally`/`__except` blocks; they run only on an exception.
The CRT block at 0x00193729 is reached only from 0x00193701, which has no known caller; seeding it split a function,
so it is reviewed in `games/flatout/stubcheck.json` and watched.

## XDK library hooks

FlatOut and the NFS Underground games use the same XDK 5849 libraries. Their bodies are in `engine/src/xdk/` (shared);
`games/flatout/hooks.c` gives FlatOut's addresses, found with `tools/sigmatch.py` from the NFSU2 XBE (one match each)
and checked by disassembly.

| Function | FlatOut | Why it is replaced or wrapped |
|---|---|---|
| CRT memmove (twice) | 0x0018AE50, 0x0018FD40 | jumps through a table by register value; one native memmove |
| D3D wait for a fence | 0x001BB5D0 (device at [0x001C9F28]) | hands the GPU semaphore to the pushbuffer executor |
| D3D vblank handler | 0x001BFEA0 | raised IRQL; retired flips counted for the executor |
| D3D PGRAPH software method | 0x001C0410 | raised IRQL; flip interval seam for a step lock |
| DirectSound DSP post | 0x00237712 | no DSP: the runtime completes the command word |
| AC'97 channel reset | 0x0023DECF (NABM table 0x00251120) | the original spins on a stale register copy; same sequence, completes at once |

## Boot

Runs with a throwaway HOME, 20-200 s each. Bring-up runs do not take the workspace game lock (only timing, benchmark
and proof runs do). `FO1_PROBE_TIMER=1` logs the game's timer; `RECOMP_WATCHDOG_SECS=<n>` prints the main thread's
guest stack after n seconds (`engine/xboxrecomp/tools/stackwalk.py` turns it into a backtrace).

| Run | Reached | Stopped by | Fix |
|---|---|---|---|
| boot1 (2026-12-16) | kernel start, TDATA/UDATA folders, D3D device and the first pushbuffers, Metal renderer, display mode 640x480, `flatout.bfs` opened and its index read | `[ICALL] Failed to resolve VA 0x0026AF04`, then a fault at guest 0x7FFE0000 in `sub_0012D400` | 9 seeds (below) |
| boot2 | + USB pad on OHCI, the APU started by the game, a second game thread | `[ICALL] Failed to resolve VA 0x001486EC`, then the same fault: Lua 5.0's collector (`sub_0012D400`, clearing a Lua stack up to its call infos' tops) ran over a Lua state a failed copy left wrong | the CRT's SSE memcpy `sub_001486A0` aligns with a computed `jmp ecx` into its own `movsb` run; it is hooked with the shared memmove body (cdecl, returns dst). A scan of every lifted function for `jmp reg` built from a code address finds only its two sites |
| boot3-5 | no crash: 45 s to the smoke timer, but no picture and one timer tick | a wait in XMV's close (`sub_00202557`): it sleeps and calls DirectSoundDoWork until each audio stream stops, and one never does. The close came at once because the movie thread read as ended (boot6) | below |
| boot6 | the intro movie's audio stream voice started and stopped three times | a fault at 0xDE000008 in the CRT heap (`sub_00146C80`, under its spin lock): the heap was already broken | `GetExitCodeThread` (`sub_000CCA28`) reads the object `ObReferenceObjectByHandle` returns: signal state at +4, exit status at +0x120. The runtime returned the thread's TIB, whose +4 is the TLS pointer, so every thread read as ended and the movie code freed the decoder's state while the decoder ran. Each thread now has a KTHREAD-shaped object (type 6, +4 clear while it runs, set with the exit status at +0x120 on exit, kept after it); `test_guest_sched` |
| boot7-8 | the main thread waits for the decoder in `sub_0008D480` (Sleep, pad check for skip, `GetExitCodeThread`) as it should; the movie's audio plays (stream voice 0x84, a segment a second) | no picture: nothing drawn, no flips | the movie is on the video overlay (below) |
| boot9-10 | the first two movies end and the third starts (decoder threads #3 and #4 exit with 0) | still no picture | D3D's `EnableOverlay` (0x1C68E0) writes PVIDEO STOP and spins until BUFFER reads 0; the register thread now clears BUFFER on a stop, as the hardware does |
| boot11 | the three intro movies on screen with the right colours (timed shots): two logo movies, then FlatOut's intro | (the 60 s run ended in the intro) | the overlay is drawn: see "Movies" below |
| boot12-16 | the intro still playing after 200 s, every shot different | the movies ran at a third of their speed: `[perf] APU` read ~500 frames/s (1500 = real time), and XMV paces its video by the audio | DirectSound switches SECTL's sample counter off and on (0x0F -> 0x07 -> 0x0F) around voice-list edits; here the guest sits in the off gap for whole frames (it waits for the APU lock), and the frame thread ran those frames as silent monitor frames, two in three. A gap under `EP_CATCHUP_US` now stops the APU clock, as a front-end trap does, and the throttle makes the frames up: 1500 frames/s, 0 underruns, 0 clock restarts. A runtime change shared with the other Xbox ports: to be checked in NFSU and NFSU2 |
| boot17-18 | further into the menu load | `[recomp_longjmp]` found no setjmp slot: Lua's error recovery jumped into the middle of a function | slots of setjmp buffers below the current esp belong to returned frames and are dropped (`jmp_slots.h`, `test_jmp_prune`) |
| boot18-19 | the menu's Lua runs | `guest_vmem: failed to commit 0x7074001000` | `VirtualAlloc(MEM_COMMIT)` widens the range to 16 KB host pages before `mprotect` (`test_commit_small_page`); the open item from boot1 is fixed |
| boot19-31 | the menu track loads | a crash in `GetCurrentThreadId` after the main TIB at 0x4000 was overwritten; `RECOMP_TRAP_NULL=1` caught the writer: the file reader's memcpy to address 0 after "Cannot lock vertex buffers" -- the contiguous arena (64 MB) was full because the menu track was loaded 5 times (~9 MB each). `FO1_PROBE_LOAD=1` showed Lua errors each time: `ipairs` returned 1.0 as its iterator | Lua's `luaB_ipairs` (0x18A240) tests a float with `fucomip; fstp; lahf; test ah,0x44; jp`, and `lahf` after an EFLAGS-writing x87 compare lifted to a comment. The lifter now loads AH from the compare (`LahfAfterFcomiTest`); 8 sites. The track loads once, no Lua errors |
| boot32-35 | no crash for 115 s | XNET: a crash in the DHCP timer path (write to 0xFFFFFFFC) once 0x1FDA18 (an XNET method reached only by pointer) was seeded | two causes (Codex second opinion): `PhyGetLinkState` reported a cable, so XNET ran DHCP over a NIC that is plain memory; it now reports no link, as a console without a cable. And XNET's IP checksum jumps through a table whose slot 0 is 0 (0x20194C); both table readers stopped at the zero, so the arms were never lifted (`test_jump_table_null_slot`) |
| boot36-40 | ~30 flips/s in the 3D menu, ~480 draws a frame | every picture exactly 0 | `SET_VIEWPORT_SCALE` (0x0AF0) was ignored and `SET_VIEWPORT_OFFSET` kept only for the fixed-function path; NV2A stores both in transform constants 58/59, which FlatOut's vertex programs read. Every vertex had a zero scale. Fixed in the executor (`test_viewport_ctx_slots`); found with Codex. **Title screen and menus render correctly** |
| race1-6 | menus driven by pad commands: profile, career, car dealer, Bay Amateur Run; the race loads and runs with AI cars | the race ends ~5-6 s after the start with an empty results table, with or without input | not the car reset (`game.ini` `ResetTimeAir 5.0`; `FO1_PROBE_RESET=1` shows all wheels in contact). The race-over gate's `je` at 0x56D0F joins `test eax,eax` and `test bl,bl`; the lifter refused to merge flag states of different widths and read the never-assigned `_flags` (Codex). Joins of cmp/test snapshots now merge for the width-free conditions (ZF, unsigned and signed order; `test_flag_join`). Also after `comiss`, `jb`/`jbe`/`je`/`jp` now follow the hardware on a NaN (`test_flag_sse_compare`) |
| race7 | a full race runs: throttle held, 68 mph, the car hits the first corner's barrier and the driver is thrown out (the game's own crash) | teal ground patches | -- |
| teal1-5 | | large teal areas on the track's ground (5.7 % of a race frame) | bisected with the draw probe (`RECOMP_MTL_SKIP_FILE`): the ground draws that read the 128x128 R5G6B5 shadow map. The game clears that target to 0xFFFF (no shadow); the executor handed `SET_COLOR_CLEAR_VALUE` to the back end as A8R8G8B8, so it cleared to 0x0000FFFF, cyan. The value is now converted from the surface's format (`nv2a_clear_argb`, `test_clear_value_format`): 0.5 % teal pixels left, the real colours of the scene. Shared runtime: to check in NFSU and NFSU2 |
| snd1-11 (2026-12-17, owner play test) | the owner heard noise and crackle in every sound: music, menu sounds and the race | music (voice 0x45, a looping stereo Xbox-ADPCM ring at 44.1 kHz) decoded to noise; the movie stream (PCM) was clean | the ring's bytes, dumped from guest memory and decoded offline with the runtime's own ADPCM decoder, gave clean music, so the APU read other bytes. `MmGetPhysicalAddress` returned heap addresses unchanged, and the contiguous arena hands out physical offsets from the image end upward, which overlap heap addresses once the arena has grown: the APU's reader (`apu_phys`) mapped the ring's "physical" address into the arena. Heap addresses now carry bit 26 (above the console's 64 MB: `xbox_phys_tag.h`); the APU, the OHCI bus reader and the pushbuffer executor's `dma_resolve` read a tagged address back from the heap (`test_lowram_tag`, `test_usb_pad`). After: the music voice's dump is clean (no clipping), menu and race output clean (spectrogram, engine and crash sounds); owner: "i hear normal sound now". Shared runtime: to check in NFSU and NFSU2 |
| opt1-8 (2026-12-17, owner play test) | the owner could not change Race Music, Menu Music or SFX volume in Options > Audio: the bars never moved | Options is Lua (`data/scripts/optionsmenu.bed`): a slider's left/right writes `Settings.Audio.<name>`, whose `__newindex` is the C function `sub_00040530` (registered at 0x40B99). It was never lifted: Lua reached it only by the pointer, so each write ended in `[ICALL] Failed to resolve VA 0x00040530` and was dropped (a probe on the five volume ints at 0x2CEFE0 saw no change) | seeded (`seed_functions.json`); a scan of all 148 `push function; push name` registrations finds no other unlifted one, and no run log has another failed indirect call. After: the bars move both ways (shots, run opt8), no ICALL failure |

## Game clock (R3, R4; 2026-12-17)

**Facts.**
- Physics runs fixed 10 ms solver steps: the car update `sub_00037690` gets `dt = 0.0100` on every call, and a race at
  real speed makes 800 car updates a second with 8 cars (`FO1_PROBE_RESET=1`, `[steps]` lines).
- How many steps a frame runs comes from timer objects (`sub_0015D970`: `QueryPerformanceCounter` = `rdtsc` at the
  console's 733,333,333 Hz, whole ms kept, the remainder carried; start/reset read it at `0x15DA87`, `0x15DB21`). The
  race loop (`sub_000561F0`, entered from `0x57490`) batches the elapsed time of timer `0x3AA228` (`0x56660`-`0x567A7`)
  and `sub_0004FFB0` runs the batch's solver steps (`0x503A5`, solver `sub_001564C0`); `[world+0xF1D0]` counts batches,
  `[world+0xF24C]` is the race clock in ms (starts at -3000). The GUI has its own accumulator (`0x6A134`: `[0x2CF248]`,
  spins until 10 ms have gathered, then calls the GUI scheduler `sub_0013AC00`). Found with Codex.
- Every present asks for 2 vblanks (`FO1_PROBE_FLIP=1`: 8,400 of 8,400 presents in menus and a race), so on the Xbox a
  frame is 1001/30 ms and the timers see 33 or 34 ms a frame.
- Random numbers: the game's MT19937 (`sub_00144E10` seeds it, state `0x3ACF58`, index `[0x2B3F68]`) and the CRT `rand`
  are both seeded with 0 when the race loop starts (`0x56204`, `0x5620A`), so a race is meant to be reproducible from
  its input. Before that (loading) the twister also shuffles the entrants; the boot seed comes from `time(0)` (`0xCC05C`).
  The same twister also serves AI, debris, sound pitch, rumble and Lua (`math.random`). Found with Codex; the AI and
  debris consumers are unverified.
- Car pose: world matrix at `car+0x150`, position `car+0x180`/`+0x184`/`+0x188` (Codex, from the matrix copies).

**Step lock (`FO1_STEPLOCK=1`; `steplock.c`, arithmetic in `lock_logic.h`, `test_fo1_lock`).**
- The timer objects' counter reads (the three QPC calls in `sub_0015D970` and its start/reset) get a virtual counter;
  every other reader keeps the real one.
- The counter moves only with the game loop's own frames: each read from the GUI accumulator (`0x6A13B`) or the race
  loop's stopwatch (`0xA6869`) adds the title's present interval (`[0x1C9E8C]`, 2 vblanks = 1001/30 ms), once per loop
  iteration, as on an Xbox that never misses a vblank. Counting presents instead (at the GPU trap, or at D3D Swap
  `sub_001C5D80`) let a host-dependent number of presents fall between two stopwatch reads: at 4x the race gained 10 ms
  at batch 23.
- At the race loop's entry (`sub_000561F0`) the vblank arithmetic restarts and the race timer's carry is cleared.
- 2 s without a frame read or a present: the counter follows real time and says so in the log (boot movies, loads).

**Proof tools** (same file): `FO1_STEP_LOG` (one line per race batch: race clock, twister index and state hash, each
car's position and a state hash without heap pointers), `FO1_PAD_STEPS` (pad by race batch), `FO1_PAD_RECORD` /
`FO1_PAD_REPLAY`, `FO1_SEED` (the twister seeded at the race load with the game's own MT19937 init, so the loader's
entrant shuffle no longer depends on `time(0)` at boot), `FO1_STALL=<batch>:<ms>`, `FO1_CAR_DUMP=<batch>:<file>`.

**Evidence** (2026-12-17, M-series Mac, career Bay Amateur Run, `FO1_STEPLOCK=1 FO1_SEED=1234`, the same pad script:
A at batch 20, throttle, a short steer, throttle; logs compared without the host fields):

| Pair | Compared | Result |
|---|---|---|
| two runs at 1x | 3,018 race batches (100 s of race, a crash and the driver thrown out included) | identical, every field |
| 1x against 4x (`FO1_SCALE=400`) | 3,019 batches | identical positions, race clock and twister; the full car hashes differed only by heap pointers (fixed in the hash) |
| 1x against a 400 ms stall after batch 500 | 3,004 batches | identical positions, race clock and twister |
| wall speed | batches 500-2,500 | 66.67 s of wall time for 66.73 s of race clock (real speed) |

Without `FO1_SEED` the grid differs from run to run (the entrant shuffle uses the twister seeded at boot from the
clock); that is the original game's behaviour and stays for players.

## DMG and installer (2026-12-17)

- `tools/build_release.sh flatout`: stub check 88 stubs, 0 real code. `tools/make_dmg.sh` with the FlatOut disc:
  `FlatOut-0.1.0.dmg`, 5.7 MB; `dmg_no_game_code` PASS (326 files, 32 disc files, 2,281 code windows) after one fix: three
  16-bit counting tables in the XBE's WMA decoder section also sit in capstone's library, so windows that are one
  arithmetic run are no longer counted as code (tested). `dmg_selftest` PASS.
- Headless, from the mounted DMG, throwaway HOME and app folder, FlatOut ISO:

| Check | Result |
|---|---|
| install with `FLATOUT_GAME=flatout` | done in 2 min 8 s; the app boots and plays the intro movie |
| install without a game id | done (the probe picks FlatOut) |
| rebuild | done |
| remove | app and game data gone; `saves` and `player` kept |
| stop after `translate` | stopped; app and game data rolled back; saves, settings and logs stay |
| remove with `FLATOUT_DELETE_SAVES=1` | app, game data and saves gone; logs stay (kit rule) |
| `FLATOUT_GAME=flatout2` with the FlatOut disc | refused: the disc is FlatOut |
| the FlatOut 2 disc | refused: recognised, port not finished |

Not done yet: the install in the window by hand, two games side by side (stage 2).

## Saves (2026-12-17)

**Symptom:** a profile made in one run was reported damaged in the next ("Savegame appears to be damaged and cannot be
used"). The save folder held only `SaveMeta.xbx` and an empty `saveimage.xbx`.
**Cause:** the kernel bridge refused `NtWriteFile` from `0x74020A40` ("not mapped guest memory"). FlatOut's heap lives
in the extended address space above the RAM mirrors (`RECOMP_EXT_VMA`), which the bridge's buffer check did not know.
**Fix:** the check also accepts committed pages of that space (`guest_vmem_committed`, with a test).
**Evidence:** run save3 wrote `options.sav` and `player001.sav` (8,192 bytes each) and a 4,096-byte `saveimage.xbx`;
run save4, started from that HOME, read both and went to the main menu with no damage message. Career progress after
a finished race was not checked (no scripted race finishes yet).

## 60 fps (2026-12-17)

The title creates its D3D device with a present interval of two vblanks: `sub_001BDDE0` copies it to `[0x1C9E8C]`
(the word is `0x80000002`: a flag bit and the count), and the present function `0x1C5B90` reads it at every present
(`0x1C5D80`, Swap, is not on FlatOut's path). The 60 fps switch writes a count of 1 there at the game loop's frame read;
the step lock then adds one vblank per frame, so the game's timers still see the console's time.

**First try (run v60b, 2x): 78 % speed.** The race clock advanced 26.04 s in 33.33 s of wall time while the host
presented a steady 60 frames a second. Codex read the race loop: `sub_000561F0` has a quarter-speed mode (`0x56748`,
`[esi+4] = 1`, delta quartered at `0x567C8`, threshold 40 ms) that a player-controller method (vtable +0x3C, argument
2) switches on; batches in that mode gained 10 ms of race clock for 40 ms of game time. After the second flag-join fix
(the lifter read the never-assigned `_flags` at mixed-setter joins in `sub_00111C60` / `sub_00112020`) the mode never
switches on (a probe at `0x56748` stays silent): the 78 % was that lifter bug, at 60 fps only.

**After the fix.** The race clock moves exactly 1001/60 ms a frame (2,000 batches = 33.37 s), 100.1 % of real time at
2x. The race is not the 30 fps race: with the pad script by game time (`FO1_PAD_MS=1`, the same input at both rates)
the twister already differs before the start, because some consumers draw a number once a frame. The AI cars spread
up to ~300 m apart in a minute; the player's car covers the same ground within about 3 % either way in the first 8 s
(no steady loss: the physics are the same 10 ms solver steps). So 60 fps is a Tweak, off by default, whose help says
the race comes out differently. A race keeps the rate it started with: the switch is taken over only at the menus'
frame read (`0x6A13B`), never at the race loop's (`0xA6869`).

| 60 fps, M1 Pro, seeded race | Frames | Game speed |
|---|---|---|
| 1x | 60 fps, p99 17.4 ms, no stutters | 100.1 % |
| 2x | 60 fps, p99 19.1 ms, no stutters | 100.1 % |
| 4x | 59.5 fps, p99 24.9 ms | 99.3 % |
| 8x (with or without Anti-Aliasing, 16x filtering and Bloom) | 58.4 fps, p95 29.1 ms | 96.8 % |

## Pause (2026-12-17)

The settings menu pauses a race with the game's own pause (`pause.c`). The overlay records the request; on the game
thread, after `XInputGetState` (`sub_00272799`, polled by the race loop at `0x56793`), Start (`0x0010`) is pressed for
one poll and released on the next, each with a new packet number (the title decodes only changed packets, `0x16886F`).
Only in a running race: a race batch in the last 250 ms, race clock `[[0x2AE060]+0xF24C]` > 0, pause byte
`[[0x2C65C0]+0x2810]` clear. Evidence: run pause2, menu opened at race clock 12.02 s: the game's PAUSED menu (Continue
Race, Retry Race, Sound Options, Exit to Menu) and the race clock stopped at 12.05 s. Closing the settings menu leaves
the game's pause menu up. Not verified: the menu opened during the countdown or at the finish (no press: clock <= 0 or
no batches), split screen.

## Controls (2026-12-17)

The game's own Options > Controls > Configure Controller, Layout #1 (the default), read in a run: right trigger
throttle, left trigger brake, left stick and D-pad steering, A handbrake, B nitro, X gear down, Y gear up, Black look
back, White reset, Back camera, Start pause; the right stick is not labelled. The settings menu's pad table and the
default keys follow it (`games/flatout/options.cpp`); the first table had guessed labels from NFSU.

## GPL and licence blockers

What stops this repo from being MIT as a whole, as of 2026-12-17. Nothing here is a legal opinion. The engine was
copied from the NFS Underground (Xbox) port as it was (owner's decision, 2026-12-16), so it carries that port's
blockers; every file written for this repo is MIT (`SPDX-License-Identifier: MIT`).

| Item | Where | Licence | State |
|---|---|---|---|
| nfsu1-sw (antoxa2584x): lifter fixes and runtime fixes that remain in `engine/xboxrecomp` | `engine/xboxrecomp` | none upstream | **blocker**, used with credit under GPL-3.0-or-later. Fix: the author's grant, or written again; to be done once for all the Xbox ports |
| nfsu2-ios (myUdav4iik): generic engine changes that remain in `engine/xboxrecomp` | `engine/xboxrecomp` | none upstream | **blocker**, size not measured |
| xemu's MCPX audio and its type shim | `engine/xboxrecomp/src/apu` | LGPL-2.1-or-later | not a blocker for GPL-3.0-or-later; stays relinkable (the installer links it on the player's Mac) |
| xboxrecomp (sp00nz) | `engine/xboxrecomp` | MIT | fine |
| Dear ImGui, Roboto, Capstone, SDL, sdl2-compat | `THIRD_PARTY_NOTICES.md` | MIT, Apache-2.0, BSD-3-Clause, Zlib | fine |
| flatout2-sw (antoxa2584x, MIT), MANXFlatOut1 (GPL-3.0) | none | | facts only (what to look at); no code taken |

When the two "none upstream" rows are cleared, the repo becomes MIT; xemu's part stays separate.

## Settings round 2 (2026-12-18)

- **Detail Distance, the game's own lever.** Every model's LOD list is built by one append (`0x15ECE0`, thiscall: a
  mesh and a float distance on the stack, `ret 8`); its callers are cars (`0x30C3B..0x315C0`), track objects
  (`0x66969`, `0x117D1D`, `0x11D1E1`) and the loose objects (`0x12390C`) with `lods.ini`'s `FadeInDynamicRanges`
  (0, 35, 60, 100 m, read at `0x120A9A`). The file's static ranges and `plants.ini` are never read. A hook that
  multiplied every distance by 4 (2x and 4x tried) left the seeded race identical over 2,994 race batches, and the
  presented frames differed by 0.71 % at batch 150 (the music title box) and 0.00 % at 600, 1,200 and 2,000. Far
  barrels and tyre stacks look the same: the far plane and fog decide what is seen. The row is not offered, the hook
  was removed. FlatOut 2 has the same append (`0x1E0710`) and the same result.
- **Square Pixels** became a row (on by default, the renderer's behaviour before): races identical with it off at 16:9.
- **Settings menu navigation** (owner request, 2026-12-17): three zones (sections, rows, Exit Game / Close Menu bar),
  LB / Q to the sections, RB / E / Tab to the bar, Back one zone up and then closes; the menu opens on the sections;
  an accent frame marks the active zone. The SDL adapter hides the mouse pointer unless the menu is open
  (`cursor_shown()`). Overlay tests: `overlay/tests/overlay_core_test.cpp` (`test_navigation`, `test_cursor`).

## For the kit back-port

- **Cross-volume app swap (installer, from the kit).** `install_steps.sh` moves the old app into `PORT_WORK` and the
  new one out of it. When the game folder (and so `PORT_WORK`) is on another drive than the app, both moves are
  copies; a Stop that ends in SIGKILL during the copy can leave a partial app and roll back the old one. The fix
  belongs in the kit's installer: stage the new app on the app's own volume and swap by rename. Found by a Codex
  review on 2026-12-16; not reachable when the game folder stays on the Mac's own drive (the default). Still open.
- Done on 2026-12-18 (porting kit branch `multigame-template`): the multi-game installer (schema 2), the Xbox probe
  helpers, per-game DMG and kit tools, `new_port.sh --games`, `publish_check.sh` game data, the three-zone overlay, and
  the docs (`project-structure.md` section 11, `release-and-installer.md` 2.2.1, `settings-overlay.md`).

## Owner play tests (2026-12-17 to 2026-12-19)

| Round | Found | Status |
|---|---|---|
| 1 (recordings 12.59 and a phone video with sound) | all sound was noise; no 60 fps row | fixed: heap physical addresses untagged in the APU (`snd1-11`); 60 fps row (section "60 fps") |
| 2 (15.46) | sound and 60 fps fine; the game's own Options > Audio sliders did not move | fixed: Settings writer seeded (`opt1-8`) |
| 3 (16.49, a full Career race at 60 fps, volumes, Exit Game) | the loading bar jumps and has a gap at its left end | open, cosmetic. The bar is drawn at `0x7A200`: its fill is `[obj+0x174] / [obj+0x170]`, where `+0x174` grows by a step times 0.001 each frame and stops at `+0x170`. It measures time, not data, and the Mac loads much faster than the Xbox. The gap is not explained yet. |
| 4 (2026-12-18, 10.29, DMG: two races at 60 fps, the three-part menu, the hidden pointer, Exit Game) | no issues (a separate review of the recording agrees) | - |
| 5 (2026-12-19, screen recording 00.08, 12 min, and a phone video with sound, 3 min: Career races at 16:9 "Screen", 6x, 60 fps; a long jump event; the settings menu; Exit Game) | the engine sound "probably has crackles or something wrong ... like loud more than should be" (owner); one frame with a black triangle (recording review) | open: "Engine sound review" and "Recording review" below |

Lesson (to the kit): a C function that only a script engine calls, registered by pointer (`push func; push name;
call register`), is invisible to the lifter's call graph. Its failure shows only as an `[ICALL] Failed to resolve`
line and a menu that silently does nothing. Scan every registration pair after each lift, and grep every play-test log
for ICALL failures.


**Relift with FlatOut 2's recompiler fixes (2026-12-18):** a zero-flag join read a register after it was overwritten,
`fprem` left the old x87 status, `fxtract` was dropped (see PORTING-flatout2.md, play test 3). FlatOut has one
`fxtract` site; the seeded audit race after the relift is identical to its baseline over 3,009 race batches
(`a1_zf` / `a1_base`), and its race map sits correctly at 16:9 (it is queued 2D, unlike FlatOut 2's).

## Engine sound review (2026-12-19, play test 5)

**Report.** The owner, after play test 5: the car engine sound "probably has crackles or something wrong ... like loud
more than should be"; not the volume settings, the way the engine is played. Music and the other sounds are clean.

**Result: no certain cause found.** Reviewed by reading the code (no game run: the Mac was busy with a FlatOut 2 play
test), with a second opinion from Codex (gpt-6.2-sol, high effort, read-only), the game's own sound bank and the two
recordings. One certain fault was found and fixed (below), but it is not expected to be the one the owner hears. The
suspects are ranked; none is proven.

**Facts.**
- The audio path on the Mac: the game's FMOD 3.73 drives the XDK DirectSound library, which programs the emulated MCPX
  voice processor (`engine/xboxrecomp/src/apu/apu_vp.c`, from xemu). Its 32 mix bins go to `apu_dsp.c`, a stand-in for
  the GP/EP DSP that runs no DSP program, then to `apu_xaudio2.c` (SDL output on the Mac).
- FlatOut's sound effects are one bank, `data/sound/sfx.fsb` (FSB3, 191 samples; the engines are configured in
  `data/sound/engine_<n>_0.bed` inside `flatout.bfs`). Every one of the 191 is **mono Xbox ADPCM at 22,050 Hz, flagged
  as a hardware 3D sound** (`FSOUND_HW3D`); every length is a whole number of 64-sample ADPCM blocks; 137 have a loop
  over the whole sample, 54 other loop points. Music is a separate set of 2D stereo streams. So the engine is a 3D
  voice and the music is not: the paths below that only 3D voices take are the first suspects.
- Pitch changes keep the voice's fractional position (`voice_resample` only changes its step), ADPCM blocks are
  decoded on their own (the predictor comes from each block header), and the per-voice volume (`attenuate`, 1/64 dB
  steps) and headroom are xemu's. No fault found there.

**Fixed: a looping voice skipped its last sample.** `voice_get_samples` reads samples CBO..EBO inclusive, 32 at a time,
but ended the loop when `cbo >= ebo`: when a block of 32 ended just before EBO, sample EBO was never played and the
voice jumped back to LBO. A loop 32k+1 samples long lost one sample every lap (a small step at the loop rate); a stream
segment could lose its last sample. The check is now `cbo > ebo` (`apu_vp.c`). Test: `engine/tests/test_apu_loop_end.c`
(`ctest -R apu_loop_end`) plays loops of 33, 65, 64, 40 and 1 samples through the real function with a fake guest RAM;
before the fix the 33 and 65 loops failed ("sample 32 of the run is 0, expected 32"), after it all pass. xemu has the
same check. **Why it is probably not the owner's sound:** FlatOut's whole-sample loops are 64k samples long, which this
fault never touches; only 3 of the 54 other loop points have a 32k+1 length, and only if the game loops at them.
Shared code: FlatOut 2 builds and its tests pass; neither game was run with it (unverified in the game).

**Suspects, strongest first (none proven).**

| # | What | Why it fits | Evidence | How certain |
|---|---|---|---|---|
| 1 | The DSP stand-in folds 3D voices and effect sends into stereo as dry sound (`apu_dsp.c`, `s_downmix`, `RECOMP_APU_MIXDOWN_ALL` on by default) | only 3D voices use the four 3D submix bins (front and back pairs, summed both to the same side) and the reverb send (bin 10, added at -3 dB to both sides). On the Xbox the GP's programs process these; a reverb send is never heard dry. An in-phase signal in front-left and the reverb send comes out 4.65 dB louder on the left than the front-left alone (Codex) | code reading; which bins and volumes FlatOut's engine voices use was not logged | likely a level difference against the Xbox; not shown to be the reported sound |
| 2 | Two soft limiters bend loud parts: the mix goes through `tanh` (full scale), then Master Volume, then `16384 * tanh(x / 16384)` (a -6 dBFS ceiling, `apu_output_safety`) | at the default Master Volume (100 %) the second stage already takes 0.8 dB off a sample at 8,000 and 2.1 dB at 12,000; a loud harmonic sound held in it gains harmonics (rasp) and sounds squashed and loud | an output dump from the seeded audit route (run a2_base, 2026-12-18, `RECOMP_AUDIO_DUMP`, 20 s after the limiter; which part of the route it covers is not recorded, its second half has the engine at speed): RMS -16.1 dBFS, peak 15,130 of the 16,384 ceiling (4.9 dB taken off there), 14.6 % of samples above 8,000, 0.9 % above 12,000. At 50 % volume: RMS -18.5 dBFS | measured that the limiter works on the race; not shown that this is what the owner hears |
| 3 | Volume steps: each 32-sample frame uses the voice's newest target volume at once (`apu_vp.c`, mix into bins) | the engine's volume is set every game frame; a step on a loud waveform is a small click, at the frame rate a buzz. the MCPX is described with volume tracking (xboxdevwiki's APU page, cited by Codex, not checked here); this model and xemu have none | code reading | speculative: FlatOut's tracking setup and the size of its steps are unknown |
| 4 | The resampler is linear between two samples, with no filter (`voice_resample`) | the 22,050 Hz samples played at 48 kHz leave mirror images of their top octave, and above 2.18x pitch they alias; both move with the RPM | code reading (Codex: a looped 18 kHz tone stepped at 2x comes out at 12 kHz) | speculative: the engine's pitch range is unknown; the real chip's interpolation is not documented |
| 5 | Codex also found: a voice is mixed while DirectSound holds its lock bit (half-written volumes for one frame); a CBO seek keeps stale samples; the host queue drops whole blocks at its cap | each would click | code reading | weak: music is clean, and each needs a condition not seen |

**Recordings (play test 5).**
- Phone video (176 s, the phone's microphone in front of the Mac's speakers): the high band (above 5 kHz, 2 ms windows)
  has 9 sharp transients 12 dB or more over their surroundings and 141 at 8 dB or more (0.9 a second in the circuit
  race), with no regular spacing (none at the frame or buffer rate). The spectrogram shows the engine's harmonics and
  broad vertical lines at impacts. What it can't show: clipping in the Mac's own output (the recording peaks at -29
  dBFS, through a room and the phone's own processing) or a level compared with an Xbox.
- The port's own output dump from the audit route (run a2_base, above): the same detector finds 0 isolated transients in 20 s. So
  in that race there are no dropouts or splices in the output; what is left is level and tone (suspects 1 to 4).

**Next (needs a run; not done here):** log the engine voices' bins, volumes and pitch (`RECOMP_APU_TRACE=1`,
`RECOMP_APU_VOICE_DUMP=<voice>,<file>,<start>,<secs>`); A/B the downmix (`RECOMP_APU_MIXDOWN_ALL=0` plays only bins 0
and 1, a diagnostic only) and the limiter (Master Volume 70 %), with the owner listening; dump the output at full revs.

**What the owner should listen for:** whether the engine is harsh or loud at high revs only (suspects 2 and 4), at
every speed (1), or crackles when the revs change quickly, at gear changes or on/off the throttle (3); and whether
Master Volume at 70 % makes it go away (2).

## Engine sound: cause and fix (2026-12-19, after play test 5)

**Owner's answer to the review's questions:** the engine is harsh or too loud at high revs, and it crackles when the
revs change fast (suspects 2, 3 and 4 of the review above).

**Measured** (seeded audit race `FO1_SEED=1234`, `RECOMP_APU_BIN_STATS=1`, `RECOMP_AUDIO_DUMP`; runs `snd_before`,
`snd_bins5`, `snd_after6` in scratch):
- Mono effects are routed by DirectSound to C (bin 2, two routes) and LFE (bin 3, two routes) at the same level, plus
  front L/R 5 dB lower. The stand-in added the LFE bin full-band to both sides.
- In a race the cars' engines are **3D voices** (HRTF submix bins 6 8 7 9, slot 4 to bin 10, the I3DL2 send, voices
  about -14 dB). Bins 6/7 reached **-3.5 dBFS RMS** and bin 10 -9.5 dBFS; the stand-in added 6/7 at 1.0 and 10 dry
  at 0.707, so the folded left channel was at **-0.8 dBFS RMS with 35.6 % of samples above 0.8 of full scale**. The old
  output stage (`16384 * tanh(x / 16384)`) then held the whole race at its -6 dBFS ceiling: the dump's last 15 s sat
  at RMS -9 dBFS with the peak pinned at 15,789 of 16,384, a squashed, harsh sound that rose with the revs.

**What the Xbox does** (Codex, sources in the XDK's DirectSound DSP code, with the GP executive (371 words) and the
stereo EP overlay (201 words) matched in FlatOut's XBE): the stereo EP overlay reads L, C, R, LS, RS and **skips
LFE**; C goes to both sides at -3 dB; bin 10 **only feeds the reverb**; bins 6..9 pass the GP's **crosstalk
canceller** (unity direct path, the opposite channel's filtered signal subtracted; about 0.565 at low frequency for a
sound that is the same on both sides) and the EP folds the back pair in at -3 dB. FlatOut writes HRTF headroom 0.

**Fix** (`engine/xboxrecomp/src/apu/`; shared, so FlatOut 2 too):
1. `apu_dsp.c` downmix: LFE 0; bin 10 0 (the stand-in runs no reverb); bins 6/7 at 0.565, 8/9 at 0.565 x 0.707. The
   0.565 is the canceller's gain for a centred sound; a sound panned to one side is about 5 dB too quiet with it (not
   modelled).
2. Both limiters (`apu_mixmath.h`): exactly linear up to 80 % of full scale, a tanh bend above (was tanh over the whole
   range at the DSP stage, and a -6 dBFS tanh ceiling at the output). 100 % Master Volume now plays the game's mix.
3. `apu_vp.c`: each route's gain ramps from last frame's value to the new target over the 32 samples of a frame (was a
   step every 0.67 ms, a click or buzz when the game moves an engine's volume each frame); 4-point Hermite resampling
   (was linear); a one-shot keeps the samples rendered in its last frame; a CBO seek restarts the resampler; a paused
   voice drops its gain history. The resampler fetches exactly as many samples per output as before, so the voice's
   CBO and end notifications reach the game at the same frames (`test_apu_loop_end`, `resample_unity`, also passes
   on the old resampler).

**Evidence.**

| Run | Menus RMS | Race, last 15 s | Above 12,288 | Energy above 11 kHz |
|---|---|---|---|---|
| before (`snd_before`) | -19 dBFS | -9 dBFS, peak pinned at 15,789 (the old ceiling) | 6.1 % | -33.7 dB |
| after (`snd_after6`) | -23 dBFS | -10 to -16 dBFS, peaks to 31,204 (3.5 % of samples above 12,288) | 3.5 % | -35.1 dB |

- Seeded races identical: FlatOut over 936 batches, FlatOut 2 over 577 (positions, clock, twister).
- Tests: `apu_mixmath` (limiter linear below the knee, bounded, NaN to silence; Hermite exact on lines and at least
  twice as close as linear on pitched tones), `apu_loop_end` (`resample_unity` failed on the first Hermite version's
  CBO timing, passes now); ctest 24/24 in both games.
- Codex reviewed the commits; its four findings (CBO timing, seek, pause, a log string) are fixed.
- **Owner's listening test (2026-12-19):** no sound fault left in either game.
- **Not verified:** the sound against a real Xbox; FlatOut 2's engine level (its race
  also uses bins 6/7/10 and is now about 5 dB quieter there, as on the Xbox if the analysis holds).

## Recording review (play test 5)

The screen recording (12 min, 3456x2234 at 240 fps) was sampled at its key frames (708, about one a second) into
contact sheets; the phone video at one frame in four seconds.
- **One glitch:** a large black triangle over the top-left of the picture for one game frame, at a race start on a
  sunset circuit (race clock 0:05.11; 2 s around it sampled at 20 frames a second: only that frame has it). Not
  reproduced or explained; a single-frame vertex fault is a guess. Known issue.
- Otherwise as intended: menus, the car dealer, the race HUD at the screen's edges at 16:9 ("Screen"), crashes and the
  long jump, results and the Career money afterwards ("SAVING", then the garage), the settings menu and Exit Game.
- Not covered: frames between key frames (1 s apart), except the 2 s around the glitch.
- Screenshots for the README come from this recording (`docs/screenshots/flatout/`, cropped, 1600 wide).

## Xbox Live and System Link offline (2026-12-19)

Found in FlatOut 2's play test 6 (the app closed after YES to "To create a new Xbox Live account, you must return to the
Xbox Dashboard"); FlatOut has the same path. Cause, fix and the FlatOut 2 evidence: [PORTING-flatout2.md](PORTING-flatout2.md),
"Owner play test 6". FlatOut [read from the runs]:

- **Multiplayer > Xbox Live > New Account > YES.** Before the fix (run fo1old) the app exited: FlatOut first asks for
  the disc's dashboard update (launch page type 1, path `\Device\CdRom0;dashupdate.xbe`, reason 7). With the fix (runs
  fo1l, fo1new) the kernel refuses that and the following dashboard launch, and SIGN IN stays on screen.
- **Multiplayer > System Link** shows the game's own "The system link cable might be disconnected. Please check the
  cable and try again."; OK returns to Multiplayer (run fo1l). The kernel reports no link (`PhyGetLinkState` = 0).
- Splitscreen opens its player count and car choice (run fo1l); a split-screen race was not played.

## Engine fixes from the Harry Potter port (2026-12-21, both games)

The shared engine was brought up to hp1-xbox-port main (its PORTING.md sections 3q-3t; HP1's tree started as a copy of
this one). Every shared commit was merged file by file; where FlatOut's file differs, by hand. Not taken, because the
feature they change does not exist here: the clear-value latch and `RECOMP_PB_CLEAR_LATCH`, the alpha-1 render-target
view cache, the DPC busy count, the fixed-function fog / texgen / texture matrix and the APU fast-forward clock (all
from the HP Chamber of Secrets work).

| Part | What changed |
|---|---|
| Lifter | div/idiv read the divisor first and divide at 8/16 bits; zero divisor / quotient overflow are reported (`recomp_div_fault`, `RECOMP_UNIMPL_TRAP` aborts); shifts and rotates by a register count of 0 change nothing; mul/imul CF/OF; movsx from bp/sp; tests for each |
| Registers | all guest registers in one thread-local block (`recomp_cpu.h`, `RecompCpu`): one TLV access per function instead of one per register; `build_release.sh` lifts again when the lift's register headers differ, or a lift stopped half way |
| Kernel | KeTickCount only moves forward (two writers), also on the first sample near the 49.7-day wrap; Mach port leak in GlobalMemoryStatusEx; executor GPU semaphore atomic and only into mapped guest memory; APU counters atomic; the APU idle thread re-checks every 10 ms |
| Stutter | DPCs queued by an ISR run when it returns; OHCI runs a pass at once when the control/bulk list is filled, retries a stuck source, owes the periodic list per tick; NtSetEvent hands the guest lock to the woken waiter (with a reference on the event); the guest lock turns cancellation off only around its wait; the dispatcher reads the clock every 256th call |
| Metal | PROJECT3D (mode 2) divides by q like PROJECT2D; BUMPENVMAP / _LUMINANCE (modes 6, 7) are emulated (XlBumpParams, fragment buffer 1); textures with SET_TEXTURE_FILTER sign bits upload as RGBA16Float with signed channels |
| Tools | `RECOMP_HITCH_PROF` (every thread's stack while a flip is late) and `tools/hitch_report.py`; `tools/record_play.sh` (whole sessions, see below) |

**Record and replay of whole sessions.** `tools/record_play.sh` replaces `tools/record_race.sh`. It records from boot,
menus included. FlatOut's menus and loads follow the Mac's time, and its pad polls run as fast as the host (about 800
reads a second on the title screen), so a read count does not place a menu press the same way twice. In one test, 2
of 3 replays keyed by read count lost a press. FlatOut therefore keys menu rows by the ms since the previous change
(`StepLockAddrs.menu_by_ms`, one row per read; a race row waits for the race). FlatOut 2 keys them by read count
(`menu_by_read`). In a race, rows are keyed by race batch in both games. FlatOut under `FO1_SEED` now restarts the
lock clock and seeds the twister at the first race frame, as FlatOut 2 does. Before, the host's load time leaked into
the race (race clock -2970 vs -2960, twister index 354 vs 267 between two replays of one recording).

**Evidence** [run 2026-12-21]. 0.1.1 + the record-play tools ("main") against this branch, both built from scratch
(fresh lift):

- Lifter tests 595 passed; ctest 24/24 per game; repo Python tests 130 passed; `tests/shared_neutral.sh` ok;
  `tools/publish_check.sh` PASS.
- Scripted sessions recorded on main, from boot through the menus (new profile, Career, first race) with irregular
  human-like timing, the player's car driven and crashed. They were replayed with a live compare of the step log
  (fields before `|`). FlatOut: identical up to tick 1280, 2 runs main, 2 runs branch. FlatOut 2: identical up to
  tick 1588, 2 + 2. Earlier sessions where the player's car stood still were also replayed: FlatOut identical up to
  tick 926 (2 main, 1 branch), FlatOut 2 identical up to tick 1221 (2 main, 1 branch).
- Race shots after batches 100, 250, 400, 550, 700, 850 (`FO*_SHOT_STEPS`, no FPS counter). FlatOut: 4 of 6 the same
  bytes in all four runs. FlatOut 2: 1 of 6. Every other shot differs between the two main runs too. In each case
  looked at, the differing shot is the next frame (race clock 18'12 vs 18'13, speed 26 vs 27 km/h): when a shot is
  taken depends on host timing, and the simulation does not.
- Frame times, replays under the game lock, alternated main / branch, the last 900 flips of each (the race), no
  `RECOMP_HITCH_PROF` (it samples every 33 ms frame at 30 fps and causes hitches itself):

| Game | Run | mean ms | p99 ms | max ms | flips > 50 ms |
|---|---|---|---|---|---|
| FlatOut | main 1 / 2 | 33.37 / 33.33 | 34.15 / 34.16 | 56.6 / 42.0 | 5 / 0 |
| FlatOut | branch 1 / 2 | 33.33 / 33.43 | 33.70 / 33.71 | 43.1 / 129.7 | 0 / 2 |
| FlatOut 2 | main 1 / 2 | 36.39 / 33.34 | 76.50 / 34.03 | 103.8 / 58.3 | 78 / 1 |
| FlatOut 2 | branch 1 / 2 | 33.33 / 33.33 | 33.68 / 33.69 | 44.0 / 69.3 | 0 / 1 |

  In FlatOut, frames of 40-57 ms come every 150 flips at the same places in every run: those are the shots. FlatOut 2
  main run 1 had a burst of slow frames that main run 2 did not (cause not found; likely other load on the Mac). So
  the two builds are the same within run-to-run noise: the stutter fixes show no gain or loss in these 30 s races.
- Are the changed texture paths used? A temporary build counted the stage modes and SET_TEXTURE_FILTER sign bits seen
  (`RECOMP_MTL_PROBE=1` plus a counter, not committed), over the replayed sessions above (boot, menus, one race on
  Bay Amateur Run / FlatOut 2's first Derby race). FlatOut used modes 0, 1 and 3; FlatOut 2 used 0, 1, 3 and 15. No
  stage used PROJECT3D (2) or bump (6, 7), and no texture had sign bits. So the water/bump part changes nothing in
  what was seen. Other tracks, weather and the stunt modes were not checked.

**Codex review** (gpt-6.2-sol, high). Fixed here: a build lifted again on every run after a header-only change (now
regen.sh removes `recomp_dispatch.c` first, from HP1 a22d82c); a pad row with junk after a CR was accepted. Fixed in HP1
and taken: the event reference in the NtSetEvent hand-off, the 64 MiB cap of the semaphore span check, a signed cube
texture's sign for a bump stage. Reported, not changed (shared engine, also in the HP1 source; none seen in either
game): a register-count shift by 0 before a flag-reading jump uses a stale flag snapshot, but no such sequence was
found in either game's lift. KeTickCount can still go back after a real wrap past 0. The semaphore check reads the
calling thread's TIB base. The NtSetEvent hand-off can match an unrelated wait. Bump offsets are decoded after
filtering. The swizzled 0x3A format has no decoder. Signed channels are ignored on large textures and render
targets. The hitch profiler can join two flips into one hitch.

## The settings menu and installer of every Xbox port (2026-12-21, 0.1.2, both games)

The Harry Potter Sorcerer's Stone port (hp1-xbox-port, 0.2.0) is the reference for the overlay and installer every Xbox
port shares; FlatOut's lacked what it got in its 0.2.0 round. What was missing, and what changed:

| Item | Before (0.1.1) | Now |
|---|---|---|
| Mouse pointer over the game | `SDL_ShowCursor` only: SDL2 hides it with cursor rects, which AppKit applies on a mouse event, so a still mouse could stay visible after the start or a switch to full screen | `overlay_host_cursor` hook (overlay.h); the SDL adapter calls it on each change and again after focus, size and show events; the Mac host answers `[NSCursor setHiddenUntilMouseMoves:]` (`apple_cursor_show`) |
| Resolution Scale choices | "1x" .. "8x", static help | "Nx  W×H  tier" from the measured base 640×480 (both games: a 1x frame dump is 640x480, FlatOut 2's 4x shot 2560x1920), help with the chosen picture's tier and the display's best step (`games/common/scale_row.inc`, the overlay's step-list functions for the half steps 1.5x and 2.5x) |
| First-run step | fixed 2x | `min(display's best step at the default 4:3 picture, GAME_SCALE_SMOOTH_MAX)`; the host reads the display's native pixels (`apple_display_native_pixels`, the mode flagged native) before it loads the settings; a saved step wins; Reset all asks the display again |
| Window title | "NV2A (Metal)" | `game_title()`: "FlatOut", "FlatOut 2" |
| Overlay code | HP1 0.1.x | HP1 0.2.0 plus the step-list functions and the Reset change from the Chamber of Secrets port's overlay branch; one addition: `scale_help_steps(..., smooth_fps)` names the rate the cap was measured at ("smooth 30 fps" here, 60 by default for the other ports) |
| Installer | no settings migration | `mac/migrate_settings.py`, run by `install_steps.sh` after the app swap when the replaced app's `CFBundleShortVersionString` is older than 0.1.2 |

**Why a migration.** 0.1.x wrote every row's value once the player changed any row (`settings_save` writes all rows),
so a 0.1.1 `settings.ini` holds `FO1_SCALE=200` whether the player chose 2x or not, and a saved value wins over the new
first-run step. The owner's rule from the HP1 port: only real choices carry over. Keys, values and every other default
are the same in 0.1.2, so the script leaves out only `FO1_SCALE=200` / `FO2_SCALE=200`, once (gated by the old app's
version, so a 0.1.2 player's own 2x is never touched), and keeps the old file as `player/settings-0.1.ini`. The folder
layout and the saves (`saves/xboxrecomp/`) are the same in 0.1.0, 0.1.1 and 0.1.2: nothing else moves.

**The smooth cap** (`GAME_SCALE_SMOOTH_MAX`, `games/<id>/game.cmake`). The rule for a 30 fps game: the highest step at
which a seeded Career race keeps p99 frame time at most 34 ms and no second under 28 fps. Measured on an M1 Pro under the
game lock, replaying a scripted session recorded on main (de00df4: boot, a new profile, Career, the first race, about
100 s of driving with steering, crashes into the walls), window mode, every replay identical to the recording; the race part
is the last flips of each run (`RECOMP_FRAME_CSV`), the GPU time from the renderer's `[ftime]` lines.

FlatOut (Bay Amateur Run, 2,960 race batches, 2,925 flips per run):

| Step | Replay | mean ms | p99 ms | max ms | lowest second | GPU ms p50 (p99 max) |
|---|---|---|---|---|---|---|
| 1x | identical | 33.33 | 33.68 | 33.8 | 29 fps | 3.6 (8.7) |
| 2x | identical | 33.33 | 33.65 | 33.7 | 29 fps | 5.2 (8.4) |
| 3x | identical | 33.33 | 33.67 | 33.8 | 29 fps | 6.7 (12.6) |
| 4x | identical | 33.33 | 33.67 | 33.9 | 29 fps | 6.3 (15.5) |
| 5x | identical | 33.33 | 33.65 | 33.9 | 29 fps | 12.2 (16.6) |
| 6x | identical | 33.33 | 33.65 | 33.8 | 30 fps | 13.7 (18.2) |
| 7x | identical | 33.34 | 33.68 | 44.9 | 29 fps | 13.1 (19.6) |
| 8x | identical | 33.36 | 33.66 | 110.8 (one flip) | 28 fps | 13.7 (18.8) |

(29 in "lowest second" is a 1-second bucket edge of a steady 30 fps.) Every step passes, so FlatOut's cap is 8x: the
first run is the display's best step (5x on a 16" MacBook Pro). The one 111 ms flip at 8x was seen once. FlatOut 2's
table is in PORTING-flatout2.md (also 8x).

**Evidence** (2026-12-21, M1 Pro, 16" display 3456×2234):
- Determinism: the recorded FlatOut session replayed with this build at its first-run default (5x; the recording ran at
  main's 2x): IDENTICAL, 2,960 ticks; also each step above. FlatOut 2 (a countdown flake in main too): PORTING-flatout2.md.
- Running game: full screen, mouse still, `screencapture -C` at 12 s (before the menu), 17 s (menu open) and 24 s (closed
  again): the pointer drawn only at 17 s, in both games; the window list names the windows "FlatOut" and "FlatOut 2".
  The overlay shot at first run shows "5x  3200×2400  4K" and "This is the best step for this display (3456×2234
  pixels): the smallest step that fills its 2234 lines." (README screenshot).
- Tests: `game_table` (labels, first-run step on 3456×2234 / 1920×1080 / 2560×1440 / unknown, capped, a saved
  `FO1_SCALE=150` kept, Reset all on 1600×1200 at 16:9 back to the 4:3 step), `resolution_scale_test` (step lists,
  "smooth 30 fps"), `sdl2_key_test` (the pointer hook calls), `tests/test_migrate_settings.py`,
  `tests/test_install_steps.py` (`SettingsFromOldVersion`).

## Engine review fixes and shared settings/installer fixes from the HP1 port (2026-12-21, 0.1.2, both games)

The second round from hp1-xbox-port main (its PORTING.md 3w and 3x), branch `backport/hp1-3w-3x`. Each item: taken,
already here, or not applicable.

**Engine (HP1 3w).**

| Item | HP1 | Here |
|---|---|---|
| A shift or rotate by CL whose count masks to 0 keeps the previous setter's flags for the readers after it | d4e139e, 4d11a83, 3f42751 (lifter part) | hand-ported: HP1's lifter also hands flags across calls and returns (Chamber of Secrets work), this one does not, so the readers are jcc/setcc/cmovcc, adc/sbb/rcl/rcr, pushf, lahf and rep compares; kept only from snapshots, each flag on its own, a work list, after inc/dec only CF readers. `test_shift_zero_flags.py` (5 tests, failed before). **0 sites** in both games: a fresh lift of each is byte-identical to main's |
| KeTickCount strictly forward, 64-bit samples, a lock that yields | 4715e5b, 645c804 | taken (`ke_tick.h` now equals HP1's; HP1 dcc6dfd, the first-sample fix, was already here and is replaced by this) |
| Guest span check: RAM starts at a fixed page | cfa8702 | taken (`guest_span.h`, `GUEST_RAM_FIRST`) |
| Wake hand-off ends only on a waiter the set found blocked | 49c5d3e | taken |
| Step lock: a pad row with junk after race_no's CR | 3f42751 | the parser fix is FlatOut's own (ddb1dc1); the missing test case taken |
| Hitch profiler: limits per flip period, one flip at a time, the slower of the step lock and a host limit | 511f17b, fa199c3 | taken |
| Texture decoders 0x3A/0x3B/0x3C, G8B8, R6G5B5 (`nv2a_texel.h`) | b1502e6, 3dad5d5 | taken (`nv2a_texel.h` equals HP1's) |
| `[MTL] signed channels ... read unsigned` for render targets, DXT, over 2048x1024 | a9b5d0b | taken; the render-target note after the no-reader return (3dad5d5); FlatOut has no alpha-1 view cache, so that line of the hunk does not apply |

**Settings menu, Mac host, installer (HP1 3x).** The shared files (`overlay/core/*`, `overlay/tests/*`,
`engine/src/apple/apple_window.m`, the installer's Swift sources, tests and `fake_swap_steps.sh`,
`install_steps.example.sh`) are HP1 f35becf's; they were identical to HP1's before its 3x round.

| Item | Here |
|---|---|
| `settings.ini` stores only what the player chose and what differs from the default | taken. This fixes the frozen first-run Resolution Scale: 0.1.2 before this wrote every row on quit, so the display's step was saved as a choice and never followed another display |
| A default that follows another row is asked again after load and Reset all | taken; FlatOut's scale default now follows the Picture row (`RECOMP_SCREEN`; was fixed 4:3). At the default 4:3 nothing changes |
| Resolution Scale labels and help for the Picture shape and Square Pixels | taken; `games/common/scale_row.inc` passes the shape and `nv2a_vk_square` (on by default here: 16:9 at 1x is 853×480) |
| Pointer hidden only while over the game's content | taken |
| Installer: no Stop in Finish; the script ignores Stop signals from Finish's first line | taken |
| `game_running` guard: Disc refuses, App waits (`PORT_GAME_WAIT`), Finish refuses before the swap | taken; it checks the app being replaced (`PORT_APP`): FlatOut 2 running does not hold up a FlatOut install (test) |
| The step-list Resolution Scale functions | came from FlatOut (2edd18f); unchanged in behaviour |
| `migrate_settings.py` retry | **real here**, fixed: the gate was the replaced app's version, and the swap puts the 0.1.2 app in place before the migration, so a failed migration was never tried again. Now a pending mark (`player/settings-migrate.pending`: the old version and a hash of the 0.1.x file) is written before the swap and removed only after the new file is in place; a later install with the mark migrates, but only while the file is still the marked one (a file the 0.1.2 game wrote since holds the player's own choices and stays) |

**APU on the host clock (the Chamber of Secrets finding).** FlatOut's APU runs on the wall clock in proof runs too (the
CoS fast-forward clock and its proof-run lock are not here). Test: the two scripted sessions (scratch recordings fo1-a,
FlatOut Bay Amateur Run, 2,960 race batches; fo2-a, FlatOut 2 first Derby race, 3,263) replayed under the game lock
with `yes > /dev/null` on all 10 cores from 10 s to 210 s of each run (menus, the race load, the countdown, most of
the race):

| Game | main (2e74746) | this branch |
|---|---|---|
| FlatOut | identical 1/1 | identical 1/1 (and 1/1 without load) |
| FlatOut 2 | identical 2/2 | identical 1/2 (and 1/1 without load) |

The one split is the known FlatOut 2 countdown flake: from tick 103 on the countdown never starts (race clock stays at
-2970/-2960 through tick 222, every car's position equal). Cause: not the APU. The countdown follows an A press keyed
by race batch 101, and before it the recording has an A press at the end of the race load that is a menu row, keyed by
the count of the game's pad reads (FlatOut 2's `menu_by_read`); the load follows the host's time, so under load that
read can come before the screen that takes the press. A replay without load and with that one press (pad.rec rows
36-37) removed gives the same split at the same tick (countdown never started, positions equal). So the APU lock is
not ported. Fixing the flake belongs to the replay tool (key the last menu press before a race by the race load, or
wait for the race screen), not to the game.

**Evidence** (M1 Pro, 2026-12-21): lifter suite 600 passed; ctest 26/26 per game; overlay `compile_check.sh` all passed
(`overlay_core_test` 986 checks, `resolution_scale_test` 141, `game_table` 187: each new check failed on the old
code); installer `test.sh` 143 tests passed; repo Python tests 153 passed (3 skipped; each new install/migrate test
failed before); fresh relift of both games byte-identical to main's, stubcheck 0 real code (86 / 56 stubs); both
recordings replayed identical without load; 75 s smoke of each game OK, the dumps looked at (FlatOut's name entry
and FlatOut 2's car shop, both 3200×2400 = the first-run 5x on this display, correct). A new DMG (`tools/make_dmg.sh`, 6.9 MB,
VERSION 0.1.2, `dmg_no_game_code` PASS) installed headless into a throwaway HOME (FlatOut 202 s, FlatOut 2 225 s,
both "done"); each installed app started twice for 30 s with nothing changed (smoke timer, clean exit): `settings.ini`
holds only its title line ("; FlatOut", "; FlatOut 2"), no scale line. `tools/publish_check.sh` PASS,
`tests/shared_neutral.sh` ok.

**Codex review** (gpt-6.2-sol, high; a second one of the migration fix). Fixed: the pending mark is written before the
swap (a run cut short after the swap is retried too); the change, the first one and every retry, happens only while the
file is the one marked before the swap (a hash of its bytes, line endings included). Left: a mark that cannot be
written (an unreadable settings file) is logged and the install goes on; the mark and the new file are not fsynced. Recorded, not changed (shared code, the
same in HP1, or no site in these lifts): `fcomi` and parity (`jp`) readers after a zero-count shift are reported as
`WARNING shift zero` rather than kept; a CL shift's reader reached past another arm's `cmp` could read an undeclared
`_cf` (a compile error, not silent; none in either lift); the wake hand-off's count is per event, not per set; the
hitch profiler keeps the start-up flip period if the 60 fps tweak changes it later (a diagnostic tool); a Picture set
by hand (`RECOMP_SCREEN` in the environment) is used as the default's Picture when saving; `settings_save` refreshes
the row table while the render thread reads it (an int written with the same value); the labels follow the Picture row,
not `RECOMP_WIDESCREEN=0` (a debug variable); a game started by a relative path is not seen by `game_running`, and one
started in the second between Finish's check and the swap is not either; a Stop already armed with SIGKILL could still
land after Finish began if the app's callback is late.

### Owner race recordings on 0.1.2 (2026-12-21): replays not identical yet

The owner recorded one session per game with `tools/record_play.sh` on the 0.1.2 build and played them without issue.
Replayed with the same build on a quiet Mac:

- **FlatOut:** identical through the whole first race, up to tick line 14297; there the recording starts a second race
  and the replay is still in the first. FlatOut's menus are replayed by the time since the previous press (they follow
  the Mac's clock), so a later race start can be missed. Not a game fault.
- **FlatOut 2:** leaves the recording at tick line 34, in the first race: every car's position and speed fields match,
  but the cars' objects sit 0x1000 bytes higher in guest memory in the replay. Something in the menus before the race
  allocated differently (a host-timed path in the front end, or a press counted on a different pad read). Not found.

Open (proof tooling only): time FlatOut's menu presses from game events, and find the FlatOut 2 front-end allocation
difference. The recordings are kept outside the repo for that work.

## The porting kit's shared code (2026-12-23/24; both games)

`engine/`, `overlay/`, `installer/`, `mac/`, `tools/`, `tests/` and `games/common/` are now a byte-identical copy of the
porting kit's `shared/` (`kit.lock` names the kit commit, `tools/kit_check.py` checks it). This repo's copy was older:
nothing of its own had to stay in a shared file. Removed: unused parts of the vendored toolkit and the NFS Underground 2
bench tools. Moved into `games/<id>/`: the settings-table checks and the 0.1.x settings upgrade (`installer/`).

Changes for these games:
- **Lifter:** FlatOut 843 and FlatOut 2 803 functions are lifted differently (mostly flag handling); 647 and 595 of
  them can behave differently. One empty FlatOut function (8 bytes of `int3`) is gone.
- **Enter** is A only. **Upgrade:** the old scale default is left out only when the mark written before the app swap
  exists, so a failed mark never leads to a later change of the new version's own file.
- Sticks pass as before (`game_stick_range` 0).
- **Picture while running (S32).** The shared renderer takes a new shape over only when the game reports the end of its
  frame. The hooks here sat on D3D Swap's present (`0x1C5D80`, FlatOut 2 `0x2489D0`), which these games' Swap does not
  call in normal play, so a change did nothing until the next start. `sl_frame_end()` now sits on D3D's Swap itself
  (`0x1C5ED0`, `0x248B20`); the step lock is not touched. Seen in menus (both games) and in a race (FlatOut: wider view,
  HUD at the edges).

Evidence, against a build of v0.1.2 with the same inputs:
- Scripted recordings, step logs equal: FlatOut 2,960 ticks, FlatOut 2 3,263 ticks. FlatOut: 6 of 6 on both builds;
  FlatOut 2: 3 of 3 (plus 2 of 2 with the fixed replay header); v0.1.2 itself left the FlatOut 2 recording once in 4.
- The owner's FlatOut recording: identical through its whole first race (14,074 ticks) on both builds; both leave it at
  the second race's start.
- The owner's FlatOut 2 recording reached no race on either build.
- The car's 16 KB at FlatOut's start signal (tick 157) are byte-identical in 6 runs of each build.

**Replay proofs need the kit's replay fix.** The pinned kit delivers a menu row only after a race has ended. FlatOut's
last menu release can still be pending when the race starts, then every later row waits behind it and the intro is not
skipped (1 of 7 replays matched). The FlatOut proofs above with 6 of 6 use a diagnosis build with the kit's corrected
`steplock_logic.h` (a menu row goes by its own key, as in v0.1.2); the game build here does not have it yet. Players are
not affected: this is the pad replay tool only.

One replay of 12 with the corrected rule left the recording at tick 157 in the car hash only (positions, race clock and
random state equal). The hashes keep their low 12 bits, which fits a heap address moved by a multiple of 4 KB; no dump of
that run exists, so this is not proven. It did not recur in 6 further runs.

### The final kit and 0.1.3 (2026-12-24)

- Shared code: the porting kit's commit 6abe594 (`kit.lock`). The guest heap allocates in an order that does not depend
  on host scheduling; the pad replay rule for a menu row pending at a race's start is fixed, so the proofs need no
  diagnosis build any more; `record_play.sh` records and replays whole sessions (`record_whole_session`).
- **Movies after a slowdown** (the fault of the HP1 port): measured, not present, no hook. The game was stopped 12 ms of
  every 32 ms for 15 s during the boot movies. FlatOut: the intro's sound lasts 56.05 s with and without it (stutter
  over the movies from 10 s, and again from 25 s). FlatOut 2: the sound's timeline is the same with and without it.
- **Replays on this build** (one per game, scripted recordings from v0.1.2): race clock, random state and every car's
  position are the recording's over the whole race (FlatOut 2,960 ticks, FlatOut 2 3,263). The car-state hash differs
  from FlatOut tick 157 on and from FlatOut 2 tick 0 on, where the cars also sit 0x1000 lower in the heap: the changed
  heap order, which the hash sees in the addresses the cars hold. Two runs of this build agree in every field. A
  hash-exact proof needs new recordings; the single tick-157 miss seen earlier that day fits the same boot heap race,
  which this kit removes (not proven).
