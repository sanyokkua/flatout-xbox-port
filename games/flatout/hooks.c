/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut's overrides of lifted functions. engine/tools/regen.sh passes this file to the lifter: a
 * `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void sub_XXXXXXXX_gen(void);` keeps the lifted
 * body under that name so a wrapper can call it. */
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

/* Guest addresses the game's own C code answers for indirect calls (none yet). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}
