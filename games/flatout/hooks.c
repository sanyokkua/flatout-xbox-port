/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut's overrides of lifted functions. engine/tools/regen.sh passes this file to the lifter: a
 * `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void sub_XXXXXXXX_gen(void);` keeps the lifted
 * body under that name so a wrapper can call it. */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) */
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include "recomp_funcs.h"
#include "xdk/xdk_hooks.h"
#include "common/steplock.h"
#include "pause.h"
#include "view.h"
#include "common/wideview.h"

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
extern void sub_001BD150_gen(void);   /* D3D: load the DAC palette */
void sub_001BD150(void) { xdk_d3d_dac_palette(sub_001BD150_gen); }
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

/* The game's fatal error (cdecl printf-style: format, args). It formats into a stack buffer and stops at `int3`, a
 * debugger break that ends the game on a console; lifted, the `int3` does nothing and the game carries on past an
 * error it never survives on hardware ("Cannot lock vertex buffers", then a copy to address 0). Logged here, with the
 * format and the first arguments, so the cause is in the log and not the later crash. */
extern void sub_001479C0_gen(void);
void sub_001479C0(void)
{
    uint32_t fmt = MEM32(esp + 4);
    fprintf(stderr, "[fatal] game error at %08x: \"%.200s\" (args %08x %08x %08x)\n", MEM32(esp),
            fmt ? (const char *)XBOX_PTR(fmt) : "(null)", MEM32(esp + 8), MEM32(esp + 12), MEM32(esp + 16));
    sub_001479C0_gen();
}

/* The track loader (geometry/track_geom_w%i.xbx, lightmaps, data/settings/lods.ini). FO1_PROBE_LOAD=1 (research)
 * logs each call: who called it and its arguments, with any that point at text. */
static const char *probe_str(uint32_t va)
{
    const char *p;
    int i;
    if (va < 0x10000u || va >= 0x80000000u)
        return "";
    p = (const char *)XBOX_PTR(va);
    for (i = 0; i < 4; i++)
        if (p[i] < 32 || p[i] > 126)
            return "";
    return p;
}

extern void sub_00120840_gen(void);
void sub_00120840(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("FO1_PROBE_LOAD");
        on = e && *e == '1';
    }
    if (on)
        fprintf(stderr, "[load] track loader this %08x from %08x args %08x \"%.60s\" %08x \"%.60s\" %08x %08x\n", ecx,
                MEM32(esp), MEM32(esp + 4), probe_str(MEM32(esp + 4)), MEM32(esp + 8), probe_str(MEM32(esp + 8)),
                MEM32(esp + 12), MEM32(esp + 16));
    sub_00120840_gen();
    if (on)
        fprintf(stderr, "[load] track loader returned %08x\n", eax);
}

/* Lua 5.0's luaD_throw (cdecl L, errcode): longjmps to the innermost protected call, L->errorJmp at +0x50.
 * FO1_PROBE_LOAD=1 logs the error and its message, the value on top of the Lua stack (L->top at +8; a TObject is
 * {int tt; Value v}, tt 4 a string; a TString's text follows its 16-byte header). */
extern void sub_0012C050_gen(void);
void sub_0012C050(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("FO1_PROBE_LOAD");
        on = e && *e == '1';
    }
    if (on) {
        uint32_t L = MEM32(esp + 4), top = MEM32(L + 8), ts = 0;
        if (top >= 8 && MEM32(top - 8) == 4)
            ts = MEM32(top - 4);
        fprintf(stderr, "[lua] error %u from %08x: \"%.200s\"\n", MEM32(esp + 8), MEM32(esp),
                ts ? (const char *)XBOX_PTR(ts + 16) : "(not a string)");
    }
    sub_0012C050_gen();
}

/* Lua's luaG_typeerror (cdecl L, o, op). FO1_PROBE_LOAD=1 logs the value (TObject {tt; value}, numbers are floats
 * here), the running Lua function (L->ci at +0x14; CallInfo {base, top, state, savedpc, pc*}; the closure sits just
 * below base, its Proto at +0xC: code +0xC, source +0x20, sizecode +0x2C, lineDefined +0x3C) and the instructions
 * up to the failing one. Lua 5.0 layouts, checked against this binary where it reads them. */
static int probe_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("FO1_PROBE_LOAD");
        on = e && *e == '1';
    }
    return on;
}

static int guest_ok(uint32_t va)
{
    return va >= 0x10000u && va < 0x80000000u;
}

extern void sub_00132480_gen(void);
void sub_00132480(void)
{
    if (probe_on()) {
        uint32_t L = MEM32(esp + 4), o = MEM32(esp + 8), op = MEM32(esp + 12), ci = MEM32(L + 0x14);
        uint32_t base = guest_ok(ci) ? MEM32(ci) : 0, cl = 0, pr = 0, code = 0, pc = 0, src = 0, n, i;
        float f;
        uint32_t raw = MEM32(o + 4);
        memcpy(&f, &raw, 4);
        fprintf(stderr, "[lua] typeerror \"%.20s\": tt %u value %08x (%g), slot %d from base\n",
                guest_ok(op) ? (const char *)XBOX_PTR(op) : "?", MEM32(o), raw, (double)f,
                guest_ok(base) ? (int)((int32_t)(o - base) / 8) : 99999);
        if (guest_ok(base) && MEM32(base - 8) == 6)            /* LUA_TFUNCTION */
            cl = MEM32(base - 4);
        if (guest_ok(cl) && !MEM8(cl + 6))                      /* a Lua closure */
            pr = MEM32(cl + 0xC);
        if (guest_ok(pr)) {
            static const char *ops[] = { "MOVE", "LOADK", "LOADBOOL", "LOADNIL", "GETUPVAL", "GETGLOBAL", "GETTABLE",
                "SETGLOBAL", "SETUPVAL", "SETTABLE", "NEWTABLE", "SELF", "ADD", "SUB", "MUL", "DIV", "POW", "UNM",
                "NOT", "CONCAT", "JMP", "EQ", "LT", "LE", "TEST", "CALL", "TAILCALL", "RETURN", "FORLOOP",
                "TFORLOOP", "TFORPREP", "SETLIST", "SETLISTO", "CLOSE", "CLOSURE" };
            uint32_t k = MEM32(pr + 8);
            code = MEM32(pr + 0xC);
            if (guest_ok(MEM32(ci + 0x10)))
                pc = MEM32(MEM32(ci + 0x10));
            n = guest_ok(pc) && guest_ok(code) ? (pc - code) / 4 : 0;
            fprintf(stderr, "[lua]   proto %08x code %08x pc %u\n", pr, code, n);
            for (i = n > 10 ? n - 10 : 0; i <= n; i++) {
                uint32_t ins = MEM32(code + i * 4), opc = ins & 0x3F, a = ins >> 24, b = (ins >> 15) & 0x1FF,
                         c = (ins >> 6) & 0x1FF, bx = (ins >> 6) & 0x3FFFF, kv = 0xFFFFFFFFu;
                if (opc == 1 || opc == 5 || opc == 7)
                    kv = bx;
                else if ((opc == 6 || opc == 11 || opc == 9) && c >= 250)
                    kv = c - 250;
                fprintf(stderr, "[lua]     %3u %08x %-9s A%u B%u C%u", i, ins, opc < 35 ? ops[opc] : "?", a, b, c);
                if (kv != 0xFFFFFFFFu && guest_ok(k)) {
                    uint32_t tt = MEM32(k + kv * 8), v = MEM32(k + kv * 8 + 4);
                    if (tt == 4 && guest_ok(v))
                        fprintf(stderr, "  k%u \"%.40s\"", kv, (const char *)XBOX_PTR(v + 16));
                    else {
                        memcpy(&f, &v, 4);
                        fprintf(stderr, "  k%u tt%u %g", kv, tt, (double)f);
                    }
                }
                fprintf(stderr, "\n");
            }
        }
    }
    sub_00132480_gen();
}

/* Guest addresses the game's own C code answers for indirect calls (none yet). */
recomp_func_t recomp_lookup_manual(uint32_t va)
{
    (void)va;
    return (recomp_func_t)0;
}

/* The car reset check (thiscall car, float dt; data/settings/game.ini ResetTime*): counts wheels whose contact word
 * (car+0x740, stride 0x1E0, 4 wheels) is set and body contacts ((car+0x4FD8 - car+0x4FD4) / 56); with neither for
 * ResetTimeAir seconds the car resets. FO1_PROBE_RESET=1 logs each car's inputs when they change, and every 2 s. */
extern void sub_00037690_gen(void);
void sub_00037690(void)
{
    static int on = -1;
    static uint32_t last_car[8], last_key[8], calls[8];
    if (on < 0) {
        const char *e = getenv("FO1_PROBE_RESET");
        on = e && *e == '1';
    }
    if (on) {
        uint32_t car = ecx, w[4], key, slot = (car >> 4) & 7, i;
        float dt, timer;
        uint32_t dtw = MEM32(esp + 4), tw = MEM32(car + 0x37B8);
        memcpy(&dt, &dtw, 4);
        memcpy(&timer, &tw, 4);
        for (i = 0; i < 4; i++)
            w[i] = MEM32(car + 0x740 + i * 0x1E0);
        key = (w[0] != 0) | (w[1] != 0) << 1 | (w[2] != 0) << 2 | (w[3] != 0) << 3 |
              ((MEM32(car + 0x4FD8) - MEM32(car + 0x4FD4)) / 56) << 4 | MEM32(car + 0x37B4) << 12;
        if (last_car[slot] != car || last_key[slot] != key || ++calls[slot] % 120 == 0)
            fprintf(stderr, "[reset] car %08x dt %.4f wheels %08x %08x %08x %08x body %u state %u timer %.3f\n", car,
                    dt, w[0], w[1], w[2], w[3], (MEM32(car + 0x4FD8) - MEM32(car + 0x4FD4)) / 56,
                    MEM32(car + 0x37B4), timer);
        last_car[slot] = car;
        last_key[slot] = key;
        {   /* car updates a second (host clock) and how many cars, for the step research */
            static uint32_t steps, cars[16], ncars;
            static struct timespec t0;
            struct timespec t;
            uint32_t k;
            clock_gettime(CLOCK_MONOTONIC, &t);
            if (!t0.tv_sec)
                t0 = t;
            steps++;
            for (k = 0; k < ncars && cars[k] != car; k++)
                ;
            if (k == ncars && ncars < 16)
                cars[ncars++] = car;
            if ((t.tv_sec - t0.tv_sec) * 1000000000L + (t.tv_nsec - t0.tv_nsec) >= 1000000000L) {
                fprintf(stderr, "[steps] %u car updates, %u cars in %.3f s\n", steps, ncars,
                        (t.tv_sec - t0.tv_sec) + (t.tv_nsec - t0.tv_nsec) / 1e9);
                steps = ncars = 0;
                t0 = t;
            }
        }
    }
    sl_car_seen(ecx);
    sub_00037690_gen();
}

/* The step lock's addresses (engine/src/common/steplock.c). Timer object sub_0015D970: QPC calls return to 0x15D9CF
 * (tick), 0x15DA8C (start), 0x15DB26 (reset). The tick's frame callers: the GUI accumulator (0x6A134, returns to
 * 0x6A13B) and the race loop's stopwatch (sub_000A6850, returns to 0xA6869). D3D's present interval word 0x1C9E8C
 * (device create sub_001BDDE0; presents 0x1C5B90 / 0x1C5D80). The race timer 0x3AA228. MT19937 (init sub_00144E10):
 * state 0x3ACF58, index 0x2B3F68, ready 0x3AD91C. World: batch counter +0xF1D0, race clock ms +0xF24C; car position
 * +0x180. */
const StepLockAddrs game_steplock_addrs = {
    .qpc_tick_ret = 0x0015D9CFu, .qpc_start_ret = 0x0015DA8Cu, .qpc_reset_ret = 0x0015DB26u,
    .gui_site = 0x0006A13Bu, .race_site = 0x000A6869u,
    .present_word = 0x001C9E8Cu,
    .race_timer = 0x003AA228u,
    .mt_state = 0x003ACF58u, .mt_index = 0x002B3F68u, .mt_ready = 0x003AD91Cu,
    .world_batch = 0xF1D0u, .world_clock = 0xF24Cu,
    .car_pos = 0x180u, .car_hash_bytes = 0x4000u,
    .race_batch_hook = fo1_pause_race_batch,
    .menu_by_ms = 1,
};

/* QueryPerformanceCounter (XAPI, stdcall: one LARGE_INTEGER*, returns TRUE): a bare rdtsc. The step lock gives the
 * game's timer objects a counter driven by its presents (steplock.c); every other caller reads the real one. */
/* FO1_SEED (a proof run) only: the race begins again at the race loop's first stopwatch read (race_start_due), as
 * FlatOut 2's does at its first race frame: between the race loop's entry and that read the race set-up waits on the
 * host (loads, the loading screen's draws, which take from the twister), so the first race batch's time and the
 * twister there depended on how long the host took (a recorded race and its replay split at batch 0, 2026-12-21).
 * Without FO1_SEED nothing changes: players keep the game's own start. */
static int s_race_start_due;

static void race_start_due(void)
{
    static int said;
    s_race_start_due = 0;
    sl_race_start();
    sl_race_load();
    if (said++ < 4)
        fprintf(stderr, "[fo1] race begins: lock clock restarted and the twister seeded at the first race frame\n");
}

extern void sub_001B673F_gen(void);
void sub_001B673F(void)
{
    uint64_t v;
    if (s_race_start_due && MEM32(esp) == 0x0015D9CFu && MEM32(esp + 32) == 0x000A6869u)
        race_start_due();   /* the race loop's stopwatch tick */
    /* in the timer's tick (0x15D9CA) its own caller's return address is 32 bytes up: 8 locals, 4 saved registers,
     * the argument and this call's return */
    if (sl_lock_qpc(MEM32(esp), MEM32(esp) == 0x0015D9CFu ? MEM32(esp + 32) : 0, &v)) {
        uint32_t p = MEM32(esp + 4);
        MEM32(p) = (uint32_t)v;
        MEM32(p + 4) = (uint32_t)(v >> 32);
        eax = 1;
        esp += 8;
        return;
    }
    sub_001B673F_gen();
}

/* The world update (cdecl, dt in seconds: the frame's whole 10 ms steps), once a frame after the physics accumulator;
 * the race session (thiscall; seeds the twister and srand with 0); XInputGetState (stdcall: handle, XINPUT_STATE*).
 * Proof tools in steplock.c. */
extern void sub_0013AC00_gen(void);
void sub_0013AC00(void)
{
    sl_world_update(MEM32(esp + 4));
    sub_0013AC00_gen();
}

/* One race batch (thiscall on the world): the frame's whole 10 ms solver steps. */
extern void sub_0004FFB0_gen(void);
void sub_0004FFB0(void)
{
    uint32_t world = ecx;
    sub_0004FFB0_gen();
    sl_race_batch(world);
}

/* The race loader (thiscall): FO1_SEED's reseed point. */
extern void sub_00045320_gen(void);
void sub_00045320(void)
{
    sl_race_load();
    sub_00045320_gen();
}

extern void sub_000561F0_gen(void);
void sub_000561F0(void)
{
    const char *seed = getenv("FO1_SEED");
    sl_race_start();
    s_race_start_due = sl_lock_on() && seed && *seed;
    sub_000561F0_gen();
}

extern void sub_00272799_gen(void);
void sub_00272799(void)
{
    uint32_t state = MEM32(esp + 8);
    sub_00272799_gen();
    if (eax == 0) {
        sl_pad_state(state);
        fo1_pause_pad(state);
    }
}

/* D3D's Swap: a frame ends here, and the Picture row's shape is taken over (steplock.h). The present below is not on
 * every Swap's path, so it cannot report that. */
extern void sub_001C5ED0_gen(void);
void sub_001C5ED0(void)
{
    sl_frame_end();
    sub_001C5ED0_gen();
}

/* D3D Swap's present (esi = the device; the present NOP method's interval from [0x1C9E8C]): the step lock counts frames here. */
extern void sub_001C5D80_gen(void);
void sub_001C5D80(void)
{
    sl_lock_swap();
    sub_001C5D80_gen();
}

/* Detail Distance (view.h): the track's object cull (thiscall; stack: camera, list, unused, float k / tan(hfov/2):
 * the caller reserves the float's slot first, at 0x8D881, and pushes three more).
 * sub_00119820, called from here, rejects a leaf when its depth reaches 300.0 ([0x274C48], also read by three other
 * functions, so it is changed only for this call) or the leaf's coefficient times arg 3. Both scale by the row's
 * factor; at 100 % nothing is touched. Drawing only: the cull feeds the draw list. */
extern void sub_00119B00_gen(void);
void sub_00119B00(void)
{
    float f = fo1_detail_factor();
    if (f == 1.0f) {
        sub_00119B00_gen();
        return;
    }
    {
        float limit = MEMF(0x00274C48u);
        MEMF(esp + 16) = MEMF(esp + 16) * f;
        MEMF(0x00274C48u) = limit * f;
        sub_00119B00_gen();
        MEMF(0x00274C48u) = limit;
    }
}

/* Picture 16:9 / Screen (view.c): the frustum builder (thiscall on the bounds, ret 0x10) and the two 2D queue
 * functions (stdcall, one pointer). */
extern void sub_00160520_gen(void);
void sub_00160520(void)
{
    uint32_t ret = MEM32(esp), f = ecx;
    sub_00160520_gen();
    wv_frustum(ret, f);
}

extern void sub_0013D440_gen(void);
void sub_0013D440(void)
{
    sub_0013D440_gen();
    wv_quad();
}

/* The 2D queue's flush (thiscall on the renderer): the HUD to the edges (wideview.c). */
extern void sub_0013D140_gen(void);
void sub_0013D140(void)
{
    wv_flush();
    sub_0013D140_gen();
}

extern void sub_0013D3F0_gen(void);
void sub_0013D3F0(void)
{
    sub_0013D3F0_gen();
    wv_quad();
}

/* The particle culler (thiscall, arg 1 the camera; its bounds at camera+0xF0) sees the stock 4:3 view (view.c). */
extern void sub_000894A0_gen(void);
void sub_000894A0(void)
{
    uint32_t f = MEM32(esp + 4) + 0xF0u;
    int slot = wv_unwiden(f);
    sub_000894A0_gen();
    wv_rewiden(f, slot);
}

/* World-anchored 2D, projected with the wide camera already: not squeezed. */
extern void sub_00050540_gen(void);
void sub_00050540(void)
{
    wv_hold(1);
    sub_00050540_gen();
    wv_hold(0);
}

extern void sub_0011F240_gen(void);
void sub_0011F240(void)
{
    wv_hold(1);
    sub_0011F240_gen();
    wv_hold(0);
}

extern void sub_0011F730_gen(void);
void sub_0011F730(void)
{
    wv_hold(1);
    sub_0011F730_gen();
    wv_hold(0);
}
