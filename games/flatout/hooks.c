/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut's overrides of lifted functions. engine/tools/regen.sh passes this file to the lifter: a
 * `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void sub_XXXXXXXX_gen(void);` keeps the lifted
 * body under that name so a wrapper can call it. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <stdlib.h>
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"

/* ---- XDK 5849 library (bodies in engine/src/xdk; addresses found with tools/sigmatch.py from the NFSU2 XBE and
 * checked by disassembly) ---------------------------------------------------------------------------------------- */
extern void sub_001BB5D0_gen(void);   /* D3D: wait for a fence */
extern void sub_001BFEA0_gen(void);   /* D3D: vblank handler */
extern void sub_001C0410_gen(void);   /* D3D: PGRAPH software-method handler */
extern void sub_00237712_gen(void);   /* DirectSound: post a command to the DSP */

static const XdkAddrs k_xdk = {
    .d3d_device_ptr = 0x001C9F28u,
    .ac97_nabm_table = 0x00251120u,
    .ds_lock = sub_002337F0,
    .ds_unlock = sub_00233812,
    .ac97_rearm = sub_0023DCD9,
    .ac97_reset_va = 0x0023DECFu,
    .ac97_ret_lock = 0x14, .ac97_ret_rearm = 0x67, .ac97_ret_unlock = 0x6F,
};

void sub_0018AE50(void) { xdk_memmove_cdecl(); }   /* the C runtime's memmove, linked twice */
void sub_0018FD40(void) { xdk_memmove_cdecl(); }
void sub_001BB5D0(void) { xdk_d3d_fence(&k_xdk, sub_001BB5D0_gen); }
void sub_001BFEA0(void) { xdk_d3d_vblank(sub_001BFEA0_gen); }
void sub_001C0410(void) { xdk_d3d_pgraph(sub_001C0410_gen); }
void sub_00237712(void) { xdk_dsound_dsp_post(sub_00237712_gen); }
void sub_0023DECF(void) { xdk_ac97_reset(&k_xdk); }

/* ---- the game's own ------------------------------------------------------------------------------------------- */

/* The C runtime's SSE memcpy (cdecl dst, src, n; returns dst), chosen through a pointer when the CPU has SSE
 * (0x148880). It aligns the destination with a computed `jmp ecx` into its own run of `movsb` (0x1486DF, 0x14875E),
 * which the lifter can only send to the indirect-call table: boot2 stopped there ([ICALL] 0x001486EC). */
void sub_001486A0(void) { xdk_memmove_cdecl(); }

/* The game's timer (thiscall object: +0 last counter, +8 remainder, +0x10 total ms, +0x14 frame ms, +0x18 frame
 * seconds as a float). Tick reads QueryPerformanceCounter (rdtsc, 733,333,333 Hz from QueryPerformanceFrequency at
 * [0x3ADEB0]) or GetTickCount when that is 0, and keeps whole milliseconds. FO1_PROBE_TIMER=1 (research) logs who
 * ticks which timer and what it measured. */
extern void sub_0015D970_gen(void);
void sub_0015D970(void)
{
    static int on = -1;
    static unsigned n;
    uint32_t obj = ecx, from = MEM32(esp);
    sub_0015D970_gen();
    if (on < 0) {
        const char *e = getenv("FO1_PROBE_TIMER");
        on = e && *e == '1';
    }
    if (on && (n++ < 3000 || n % 500 == 0))
        fprintf(stderr, "[timer] #%u obj %08x from %08x ms %d total %u\n", n, obj, from, (int)MEM32(obj + 0x14),
                MEM32(obj + 0x10));
}

/* Guest addresses the game's own C code answers for indirect calls (none yet). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}
