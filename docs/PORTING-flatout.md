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

Runs with a throwaway HOME, 40 s each, under the workspace game lock. `FO1_PROBE_TIMER=1` logs the game's timer.

| Run | Reached | Stopped by | Fix |
|---|---|---|---|
| boot1 (2026-12-16) | kernel start, TDATA/UDATA folders, D3D device and the first pushbuffers, Metal renderer, display mode 640x480, `flatout.bfs` opened and its index read | `[ICALL] Failed to resolve VA 0x0026AF04`, then a fault at guest 0x7FFE0000 in `sub_0012D400` | 9 seeds (below) |
| boot2 | + USB pad on OHCI, the APU started by the game, a second game thread | `[ICALL] Failed to resolve VA 0x001486EC`, then the same fault: Lua 5.0's collector (`sub_0012D400`, clearing a Lua stack up to its call infos' tops) ran over a Lua state a failed copy left wrong | the CRT's SSE memcpy `sub_001486A0` aligns with a computed `jmp ecx` into its own `movsb` run; it is hooked with the shared memmove body (cdecl, returns dst). A scan of every lifted function for `jmp reg` built from a code address finds only its two sites |

**Functions reached only through data.** XPP's USB device-driver table (0x26AC80..0x26AF04, data at the start of
the XPP section) holds callbacks the disassembler never saw: 0x26AF04 has no code reference at all, and seven more
(0x26B7FF, 0x26C273, 0x26C2C5, 0x26C6A8, 0x26CCC7, 0x26F4DE, 0x2722D1) start right after a `ret` and were merged
into the function before them. A vtable at 0x2A57D8 has one more (0x142480). All 9 are seeds now; stubcheck stays at
0 real stubs. `tools/ptrscan.py <id>` lists such starts (aligned pointers in data, or in code outside every function,
to a clean start after a `ret` or padding); it finds all 9 when they are not seeded and leaves 44 candidates that are
plain numbers in library data or case tables of functions the lifter split. Run it after every relift and review
new lines.

**Open from boot1:** `guest_vmem: failed to commit 0x7074001000` (the extended area above RAM, which `boot.c` turns
on for every game as NFSU needed it): the game's allocation fell back to the normal heap, so it is not what stopped
the boot. `in`/`out` port access in D3D (0x1BFF1D, 0x1C0E30) and `wbinvd` run as no-ops.

## For the kit back-port (open)

- **Cross-volume app swap (installer, from the kit).** `install_steps.sh` moves the old app into `PORT_WORK` and the
  new one out of it. When the game folder (and so `PORT_WORK`) is on another drive than the app, both moves are
  copies; a Stop that ends in SIGKILL during the copy can leave a partial app and roll back the old one. The fix
  belongs in the kit's installer: stage the new app on the app's own volume and swap by rename. Found by a Codex
  review on 2026-12-16; not reachable when the game folder stays on the Mac's own drive (the default).
