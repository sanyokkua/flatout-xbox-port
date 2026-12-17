# FlatOut 2 (Xbox): research

Facts for the second game of this repository, read from the disc in place (2026-12-16) and from its `default.xbe`
(2026-12-17). Marks: **[read]** from the disc or the code, **[inferred]** concluded, not proven.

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
