/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut 2 (Xbox, USA/Europe): its addresses for the shared XDK 5849 library hooks, and the game's own
 * hooks. Bring-up: only what FlatOut needed at the same library code. Each address was found with tools/sigmatch.py
 * from FlatOut's XBE (one match each) and the AC'97 reset compared instruction by instruction (docs/RESEARCH-flatout2.md). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"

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
