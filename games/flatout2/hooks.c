/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut 2 (Xbox, USA/Europe): its addresses for the shared XDK 5849 library hooks, and the game's own
 * hooks. Bring-up: only what FlatOut needed at the same library code. Each address was found with tools/sigmatch.py
 * from FlatOut's XBE (one match each) and the AC'97 reset compared instruction by instruction (docs/PORTING-flatout2.md). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
#include <stdio.h>

/* ---- XDK 5849 library (bodies in engine/src/xdk) -------------------------------------------------------------- */
extern void sub_00240240_gen(void);   /* D3D: wait for a fence */
extern void sub_00242AF0_gen(void);   /* D3D: vblank handler */
extern void sub_00243060_gen(void);   /* D3D: PGRAPH software-method handler */
extern void sub_00252E89_gen(void);   /* DirectSound: post a command to the DSP */
extern void sub_0023DCD0_gen(void);   /* D3D: load the DAC palette */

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
void sub_0023DCD0(void) { xdk_d3d_dac_palette(sub_0023DCD0_gen); }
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

/* ---- the step lock (engine/src/common/steplock.c) -------------------------------------------------------------
 * FlatOut 2 keeps FlatOut's timer object (tick sub_001DF210, QPC returns 0x1DF26F; start 0x1DF32C, reset 0x1DF436)
 * and adds a 4th QPC site, the 8-frame average's reset (sub_001DF380, 0x1DF3BD). Unlike FlatOut it has one game loop
 * (sub_0006B1A0 on the game object [0x336598], state +0x458: 1 frontend, 2 race) with one frame clock: the average's
 * tick sub_001DF460 calls the timer tick and returns to 0x1DF46B, in menus and races. The GameClock timer lives on
 * the heap ([0x35BB94]). D3D's present interval word 0x24C93C (device create 0x240A30, present 0x2487E0, Swap
 * sub_002489D0). MT19937 object 0x32AC80 (ready byte +0, index +4, state +0xC; init sub_001C2450 as FlatOut's).
 * World [0x32293C]: batch counter +0x11000, race clock ms +0x1107C. Addresses mapped from FlatOut by disassembly
 * (docs/PORTING-flatout2.md). */
#include <stdlib.h>
#include <time.h>
#include "common/steplock.h"
#include "pause.h"
#include "common/wideview.h"

static int fo2_in_race(void)
{
    uint32_t g = MEM32(0x00336598u);
    return g && MEM32(g + 0x458) == 2;
}

const StepLockAddrs game_steplock_addrs = {
    .qpc_tick_ret = 0x001DF26Fu, .qpc_start_ret = 0x001DF32Cu, .qpc_reset_ret = 0x001DF436u,
    .qpc_extra_ret = 0x001DF3BDu,
    .gui_site = 0x001DF46Bu, .race_site = 0x001DF46Bu,
    .in_race = fo2_in_race,
    .present_word = 0x0024C93Cu,
    .race_timer_ptr = 0x0035BB94u,
    .mt_state = 0x0032AC8Cu, .mt_index = 0x0032AC84u, .mt_ready = 0x0032AC80u,
    .world_batch = 0x11000u, .world_clock = 0x1107Cu,
    .car_pos = 0x1E0u, .car_hash_bytes = 0x4000u,   /* car_pos: the translation row of the car matrix at +0x1B0 */
    .race_batch_hook = fo2_pause_race_batch,
    .menu_by_read = 1,
};

/* QueryPerformanceCounter (XAPI, stdcall: one LARGE_INTEGER*, returns TRUE), FlatOut's 0x1B673F. The step lock owns the
 * timer object's reads; in the tick (0x1DF26A) its own caller's return address is 32 bytes up, as in FlatOut.
 * FO2_PROBE_TIMER=1 (research): every 5 s, how often each return address read it, with that caller and the counter's
 * step since that site's last read. */
static void probe_timer(uint32_t ret, uint32_t up, uint64_t v)
{
    enum { N = 32 };
    static uint32_t s_ret[N], s_up[N], s_n[N];
    static uint64_t s_last[N], s_dsum[N];
    static time_t s_t;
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

static int s_race_start_due;          /* the race start waits for the first race frame (sub_001DF380) */
static void race_start_due(void);

extern void sub_00238E59_gen(void);
void sub_00238E59(void)
{
    static int s_probe = -1;
    uint32_t ret = MEM32(esp), up32 = MEM32(esp + 32), up = ret == 0x001DF26Fu ? up32 : 0, p = MEM32(esp + 4);
    uint64_t v;
    if (s_probe < 0) { const char *e = getenv("FO2_PROBE_TIMER"); s_probe = e && *e == '1'; }
    if (s_race_start_due && ret == 0x001DF26Fu && up32 == 0x001DF46Bu)
        race_start_due();   /* the frame clock's tick */
    if (sl_lock_qpc(ret, up, &v)) {
        MEM32(p) = (uint32_t)v;
        MEM32(p + 4) = (uint32_t)(v >> 32);
        eax = 1;
        esp += 8;
    } else {
        sub_00238E59_gen();
        v = (uint64_t)MEM32(p) | ((uint64_t)MEM32(p + 4) << 32);
    }
    if (s_probe)
        probe_timer(ret, up32, v);
}

/* The frontend's GUI scheduler (cdecl dt; FlatOut's sub_0013AC00): counts GUI frames for the pad record. */
extern void sub_001B1C50_gen(void);
void sub_001B1C50(void)
{
    sl_world_update(MEM32(esp + 4));
    sub_001B1C50_gen();
}

/* One race batch (thiscall, ret 0xC; FlatOut's sub_0004FFB0): the frame's whole 10 ms solver steps. */
extern void sub_0007E6E0_gen(void);
void sub_0007E6E0(void)
{
    sub_0007E6E0_gen();
    sl_race_batch(MEM32(0x0032293Cu));
}

/* The game's SetState (thiscall, the new state at esp+4): entering 2 (a race) draws from the twister for the race
 * set-up before the race session seeds it with 0. FO2_SEED's reseed point. */
extern void sub_0006B960_gen(void);
void sub_0006B960(void)
{
    if (MEM32(esp + 4) == 2)
        sl_race_load();
    sub_0006B960_gen();
}

/* The race session's init (thiscall; seeds the twister and srand with 0): the race starts. */
extern void sub_000861D0_gen(void);
void sub_000861D0(void)
{
    sl_race_start();
    sub_000861D0_gen();
}

/* The 8-frame average's reset (thiscall on [0x35BB90]; sub_001DF380): zeroes the ring, count, index and sum (+4..+0x30)
 * and reads the GameClock timer's counter, but keeps the timer's carry and the step accumulator's remainder
 * ([0x35C3BC], sub_00065140), which hold time from the menus. The game calls it as a race begins (SetState 2 at 0x6C5D0,
 * event 0x3F8). After it the race set-up still waits on the host (the sound worker's join at 0xF7F79, loading-screen
 * presents), so the lock restarts the race at the game's next frame-clock read instead (race_start_due, in the QPC
 * hook): the race start (clock origin, the timer's last reading and carry), the remainder 0 and, with FO2_SEED, the
 * twister. The first race frame then sees no time at all and every later one only presented frames, so a race's
 * 30/40 ms batches do not depend on how long the host took to load it (play-test race 1, 2026-12-17: one vblank more
 * between the reset and the first batch in the replay than in the recording). */
extern void sub_001DF380_gen(void);
void sub_001DF380(void)
{
    sub_001DF380_gen();
    if (fo2_in_race() && sl_lock_on()) {
        const char *e = getenv("FO2_START_DELAY_MS");   /* proof tool: a slower load after the reset */
        s_race_start_due = 1;
        if (e && atoi(e) > 0) {
            struct timespec d = { atoi(e) / 1000, (atoi(e) % 1000) * 1000000L };
            nanosleep(&d, NULL);
        }
    }
}

static void race_start_due(void)
{
    static int said;
    s_race_start_due = 0;
    sl_race_start();
    MEM32(0x0035C3BCu) = 0;
    sl_race_load();   /* FO2_SEED only: the loading screen's draws vary with the host's load time */
    if (said++ < 4)
        fprintf(stderr, "[fo2] race begins: lock clock restarted at the first race frame\n");
}

/* A car's update (thiscall on the car; FlatOut's sub_00037690): the step log's car list. */
extern void sub_000488A0_gen(void);
void sub_000488A0(void)
{
    sl_car_seen(ecx);
    sub_000488A0_gen();
}

/* XInputGetState (stdcall: handle, XINPUT_STATE*): the pad script, record and replay. */
extern void sub_002DDBF7_gen(void);
void sub_002DDBF7(void)
{
    uint32_t state = MEM32(esp + 8);
    sub_002DDBF7_gen();
    if (eax == 0) {
        sl_pad_state(state);
        fo2_pause_pad(state);
    }
}

/* D3D's Swap: a frame ends here, and the Picture row's shape is taken over (steplock.h). The present below is not on
 * every Swap's path, so it cannot report that. */
extern void sub_00248B20_gen(void);
void sub_00248B20(void)
{
    sl_frame_end();
    sub_00248B20_gen();
}

/* D3D Swap's present: the title still presents. */
extern void sub_002489D0_gen(void);
void sub_002489D0(void)
{
    sl_lock_swap();
    sub_002489D0_gen();
}

/* ---- Picture (Hor+; engine/src/common/wideview.c) -------------------------------------------------------------
 * FlatOut 2 has its own 16:9 mode: XGetVideoFlags (0x12F278) gives the dashboard's widescreen bit to the renderer init
 * (0x1B6BB8 -> [0x4295E8]), and the cameras then pass 9/16 instead of 3/4 as the frustum's aspect (size getter
 * 0x1BE720). The port reports 4:3 to the game, as a 4:3 Xbox does (FO2_GAME_WIDE=1 keeps the game's own 16:9, for
 * comparison), and widens the 4:3 view as in FlatOut: the frustum builder 0x1E2480 (thiscall on the frustum) for the
 * five seen views, the 2D queue (0x1B7400 rectangles, 0x1B73B0 quads; drawn by 0x1B7260) with the race HUD at the
 * picture's edges, names and flares not squeezed (0x7EA80, 0x1924F0, 0x1929E0). Mapped from FlatOut by disassembly (docs/PORTING-flatout2.md). */
static const uint32_t k_frustum_rets[] = {
    0x000E1DC9u,   /* race camera (0xE1BF0) */
    0x000E12F9u,   /* main menu 3D (0xE1240) */
    0x000BAD7Du,   /* menu scene setup (0xBAB30) */
    0x000B76F5u,   /* menu scene update (0xB7650) */
    0x001939C8u,   /* sky dome (0x193980) */
    0
};

/* Menus: the backdrop (the menu scene, composited by 0x1E2F55 as one whole-screen quad) fills the picture, and the
 * gender screen's driver outlines (137 x 311 and 96 x 211 units, drawn by the image element 0x1F4F14) are placed on it:
 * tall, narrow art (a piece at least 150 units tall, 1.8 x its width; a popup frame joined to its panel is not)
 * keeps the backdrop's shape. Text, icons and the picture
 * panels (wider than tall) stay in the 4:3 middle. */
const WideViewAddrs game_wideview_addrs = { k_frustum_rets, 0x00429588u, 0x0042958Cu, 640.0f, fo2_race_running, 150.0f };

/* The 2D queue's flush (thiscall on the renderer; buffer [this+0x130], count [0x429588]): the HUD to the edges. */
extern void sub_001B7260_gen(void);
void sub_001B7260(void)
{
    wv_flush();
    sub_001B7260_gen();
}

extern void sub_0012F278_gen(void);
void sub_0012F278(void)
{
    static int keep = -1;
    if (keep < 0) { const char *e = getenv("FO2_GAME_WIDE"); keep = e && *e == '1'; }
    sub_0012F278_gen();
    if (!keep)
        eax &= ~1u;   /* XC_VIDEO_FLAGS_WIDESCREEN */
}

extern void sub_001E2480_gen(void);
void sub_001E2480(void)
{
    uint32_t ret = MEM32(esp), f = ecx;
    sub_001E2480_gen();
    wv_frustum(ret, f);
}


extern void sub_001B7400_gen(void);
void sub_001B7400(void)
{
    sub_001B7400_gen();
    wv_quad();
}

extern void sub_001B73B0_gen(void);
void sub_001B73B0(void)
{
    sub_001B73B0_gen();
    wv_quad();
}

/* The race map's road (a textured quad, data/global/map/map_*.tga) is drawn by 0xDE490 outside the 2D queue, from
 * the race HUD (returning to 0xDEC1A): its left x and width (pointers in the first two arguments, 640-wide units) go
 * where the queued car arrows go, and are given back after the draw. */
extern void sub_000DE490_gen(void);
void sub_000DE490(void)
{
    uint32_t pos = MEM32(esp + 4), size = MEM32(esp + 8);
    float x = MEMF(pos), w = MEMF(size), x0 = x, x1 = x + w;
    int moved = MEM32(esp) == 0x000DEC1Au && pos && size && wv_span(&x0, &x1);
    if (moved) {
        MEMF(pos) = x0;
        MEMF(size) = x1 - x0;
    }
    sub_000DE490_gen();
    if (moved) {
        MEMF(pos) = x;
        MEMF(size) = w;
    }
}

extern void sub_0007EA80_gen(void);
void sub_0007EA80(void)
{
    wv_hold(1);
    sub_0007EA80_gen();
    wv_hold(0);
}

extern void sub_001924F0_gen(void);
void sub_001924F0(void)
{
    wv_hold(1);
    sub_001924F0_gen();
    wv_hold(0);
}

extern void sub_001929E0_gen(void);
void sub_001929E0(void)
{
    wv_hold(1);
    sub_001929E0_gen();
    wv_hold(0);
}

