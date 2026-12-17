# Porting FlatOut (Xbox, USA)

How the port was made: cause, fix and evidence for each step. Facts about the disc are in
[RESEARCH-flatout.md](RESEARCH-flatout.md) (to come); the settings proof is in `settings-audit-flatout.md` (to come).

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

**Step lock (research, `FO1_STEPLOCK=1`, off by default; `steplock.c`).** The timer objects' counter reads get a counter
that moves by the title's flip interval at each present (2 vblanks = 1001/30 ms), as on an Xbox that never misses a
vblank; every other reader keeps the real counter. A repeat read from the GUI spin with no present between waits one
vblank (without this the spin ran 2.4 M times per wait and the game ran at half speed); 250 ms without a present follows
real time (loads). With it: 8,550 presents in a 320 s run (the same as unlocked), timers 33/34 ms a frame, 800 car
updates a second. Proof tools in the same file: `FO1_STEP_LOG`, `FO1_PAD_STEPS`, `FO1_PAD_RECORD`, `FO1_PAD_REPLAY`.

**Flag fallbacks.** A Codex pass classified all 323 conditions that read the never-assigned `_flags` (2026-12-17):
293 are data decoded as code (D3DX tables, XONLINE strings, JPEG/PNG payloads, switch tables), 22 are bogus interior
entries whose real owner lifts the branch correctly, 1 is a once-only guard after `lock xadd` (0x17FDD9, fixed: the
sum of the atomic add is snapshotted, `test_lock_xadd_flags`), 1 is `sbb -> jg` (0x1CCC7C), 2 need flags carried per
CFG edge (0x102E24, 0x1B4060), 1 needs ZF carried through a private CRT call (0x18E242, the inf/NaN path of a math
routine) and 5 are joins of different setters (0x111D27 and 0x1120E7: `sub/add eax,4 -> jle` in SSE min/max helpers,
which then read one element past the array; 0x1CD10E, 0x1CDA69, 0x1F6EFE). Open: a per-edge condition snapshot in the
translator would fix the joins exactly.

**Movies.** FlatOut plays XMV files with XDK D3D's video overlay: `UpdateOverlay` (around 0x1C67BD) writes the PVIDEO
registers, there are no 3D draws and no flips while a movie plays. Values seen: two surfaces at physical 0x01074000
and 0x00FC7000 in turn, 720x480 in (`SIZE_IN` 0x01E002D0), shown as 640x480 at 0,0 (`DS_DX` 0x1200CD = 1.125 in 12.20
fixed point), pitch 0x5C0, `FORMAT` bit 16 set = YUY2 byte order (checked by the colours of the logos), colour-key
display off. The runtime converts the surface to BGRA (BT.601 video range, `pvideo.h`, `test_kernel_parts`) and draws
it over the picture; with no flips the register thread presents it once a refresh, and a timed shot during a movie
writes the overlay frame. Not done: colour-key display (logged when a title uses it), a source origin other than 0,
and the overlay at Picture 16:9 / Screen (it is stretched with the picture today).

**Functions reached only through data.** XPP's USB device-driver table (0x26AC80..0x26AF04, data at the start of
the XPP section) holds callbacks the disassembler never saw: 0x26AF04 has no code reference at all, and seven more
(0x26B7FF, 0x26C273, 0x26C2C5, 0x26C6A8, 0x26CCC7, 0x26F4DE, 0x2722D1) start right after a `ret` and were merged
into the function before them. A vtable at 0x2A57D8 has one more (0x142480). All 9 are seeds now; stubcheck stays at
0 real stubs. `tools/ptrscan.py <id>` lists such starts (aligned pointers in data, or in code outside every function,
to a clean start after a `ret` or padding); it finds all 9 when they are not seeded and leaves 44 candidates that are
plain numbers in library data or case tables of functions the lifter split. Run it after every relift and review
new lines.

**Open from boot1:** `in`/`out` port access in D3D (0x1BFF1D, 0x1C0E30) and `wbinvd` run as no-ops.

## For the kit back-port (open)

- **Cross-volume app swap (installer, from the kit).** `install_steps.sh` moves the old app into `PORT_WORK` and the
  new one out of it. When the game folder (and so `PORT_WORK`) is on another drive than the app, both moves are
  copies; a Stop that ends in SIGKILL during the copy can leave a partial app and roll back the old one. The fix
  belongs in the kit's installer: stage the new app on the app's own volume and swap by rename. Found by a Codex
  review on 2026-12-16; not reachable when the game folder stays on the Mac's own drive (the default).
