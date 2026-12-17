/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut 2 (Xbox, USA/Europe): its addresses for the shared XDK 5849 library hooks, and the game's own
 * hooks. Bring-up: only what FlatOut needed at the same library code. Each address was found with tools/sigmatch.py
 * from FlatOut's XBE (one match each) and the AC'97 reset compared instruction by instruction (docs/RESEARCH-flatout2.md). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
#include <stdio.h>

/* ---- XDK 5849 library (bodies in engine/src/xdk) -------------------------------------------------------------- */
extern void sub_00240240_gen(void);   /* D3D: wait for a fence */
extern void sub_00242AF0_gen(void);   /* D3D: vblank handler */
extern void sub_00243060_gen(void);   /* D3D: PGRAPH software-method handler */
extern void sub_00252E89_gen(void);   /* DirectSound: post a command to the DSP */

static const XdkAddrs k_xdk = {
    .d3d_device_ptr = 0x0024C9D8u,
    .ac97_nabm_table = 0x0026C8F8u,
    .ds_lock = sub_0024EF10,
    .ds_unlock = sub_0024EF32,
    .ac97_rearm = sub_002594B2,
    .ac97_reset_va = 0x002596A8u,
    .ac97_ret_lock = 0x14, .ac97_ret_rearm = 0x67, .ac97_ret_unlock = 0x6F,
};

void sub_00218550(void) { xdk_memmove_cdecl(); }   /* the C runtime's memmove, linked twice */
void sub_0021BFD0(void) { xdk_memmove_cdecl(); }
void sub_00240240(void) { xdk_d3d_fence(&k_xdk, sub_00240240_gen); }
void sub_00242AF0(void) { xdk_d3d_vblank(sub_00242AF0_gen); }
void sub_00243060(void) { xdk_d3d_pgraph(sub_00243060_gen); }
void sub_00252E89(void) { xdk_dsound_dsp_post(sub_00252E89_gen); }
void sub_002596A8(void) { xdk_ac97_reset(&k_xdk); }

/* ---- the game's own -------------------------------------------------------------------------------------------- */

/* The C runtime's SSE memcpy (cdecl dst, src, n; returns dst): aligns with a computed `jmp ecx` (0x1C83BF) into its
 * own movsb run, as FlatOut's 0x1486A0 does. */
void sub_001C8380(void) { xdk_memmove_cdecl(); }

/* Guest addresses the game's own C code answers for indirect calls (none yet). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}

/* The movie stream's "primed" test (thiscall on the reader; vtable slot 2). The reader keeps a ring of 6 async reads:
 * slot i's state at this+0x148+12i (0 free, 1 reading, 2 full), the slot being filled at this+0x13C. The original
 * advances the ring (0xDFFC0) and answers "index == 5", which the loader at 0xE0280 polls with Sleep(1). Here reads
 * finish at once and the XMV thread advances the same ring between two polls, so the index passes 5 and comes back to
 * a full slot 0: the test never holds and the loader waits forever (FlatOut 2's first movie). A ring whose current
 * slot is full is primed as well, and the answer is the original's otherwise. */
extern void sub_000E01D0_gen(void);
void sub_000E01D0(void)
{
    uint32_t self = ecx;
    sub_000E01D0_gen();
    if (eax == 0) {
        uint32_t idx = MEM32(self + 0x13C);
        if (idx < 6 && MEM32(self + 0x148 + 12 * idx) == 2) {
            static int s_logged;
            if (!s_logged) { s_logged = 1; fprintf(stderr, "[fo2] movie ring full at slot %u: primed\n", idx); }
            eax = 1;
        }
    }
}

/* QueryPerformanceCounter (XAPI, stdcall: one LARGE_INTEGER*, returns TRUE), FlatOut's 0x1B673F. FO2_PROBE_TIMER=1
 * (research): every 5 s, how often each return address read it, with the reader's own caller (the stack word 32 bytes
 * up, as in FlatOut's timer tick) and the counter's step since that site's last read. */
#include <stdlib.h>
#include <time.h>
extern void sub_00238E59_gen(void);
void sub_00238E59(void)
{
    static int s_on = -1;
    if (s_on < 0) { const char *e = getenv("FO2_PROBE_TIMER"); s_on = e && *e == '1'; }
    if (!s_on) { sub_00238E59_gen(); return; }
    enum { N = 32 };
    static uint32_t s_ret[N], s_up[N], s_n[N];
    static uint64_t s_last[N], s_dsum[N];
    static time_t s_t;
    uint32_t ret = MEM32(esp), up = MEM32(esp + 32), p = MEM32(esp + 4);
    sub_00238E59_gen();
    uint64_t v = (uint64_t)MEM32(p) | ((uint64_t)MEM32(p + 4) << 32);
    for (int i = 0; i < N; i++) {
        if (s_n[i] == 0) { s_ret[i] = ret; s_up[i] = up; }
        if (s_ret[i] == ret && s_up[i] == up) {
            if (s_n[i]) s_dsum[i] += v - s_last[i];
            s_last[i] = v; s_n[i]++;
            break;
        }
    }
    time_t now = time(0);
    if (now - s_t >= 5) {
        s_t = now;
        for (int i = 0; i < N && s_n[i]; i++)
            fprintf(stderr, "[timer] ret %08x up %08x reads %u mean step %.3f ms\n", s_ret[i], s_up[i], s_n[i],
                    s_n[i] > 1 ? s_dsum[i] / (double)(s_n[i] - 1) / 733333.333 : 0.0);
        for (int i = 0; i < N; i++) { s_n[i] = 0; s_dsum[i] = 0; }
    }
}
