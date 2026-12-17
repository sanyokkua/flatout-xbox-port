/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * steplock.c -- FlatOut step lock (research; off unless FO1_STEPLOCK=1).
 *
 * The game's timer objects (sub_0015D970 and its start/reset, the QueryPerformanceCounter calls at 0x15D9CA, 0x15DA87,
 * 0x15DB21) decide how many fixed 10 ms physics steps each frame runs. With the lock their counter is driven by the
 * title's presents: each Present adds the title's own flip interval in NTSC vblanks, as on an Xbox that never misses a
 * vblank. Every other counter reader keeps the real counter. When the title presents nothing for 250 ms (loading), the
 * virtual counter follows real time, so no wait on a timer can hang.
 *
 * FO1_PROBE_FLIP=1 logs the present intervals the title asks for (a histogram every 5 s) with the lock off too. */
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"
#include "lock_logic.h"
#include "steplock.h"

extern uint64_t xbox_ReadTimeStampCounter(void);

static int s_mode = -1, s_probe;
static _Atomic uint64_t s_vblanks;          /* virtual vblanks since the lock started */
static _Atomic uint64_t s_last_present_us;
static uint64_t s_base_tsc, s_follow_us;     /* guarded by the game's timer calls (main thread) */
static _Atomic uint32_t s_hist[8], s_presents;
static uint32_t s_spin_waits;                /* vblanks the step spin waited (no present between reads) */

static uint64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static void init(void)
{
    const char *e;
    if (s_mode >= 0)
        return;
    e = getenv("FO1_STEPLOCK");
    s_mode = e && *e == '1';
    e = getenv("FO1_PROBE_FLIP");
    s_probe = e && *e == '1';
    if (s_mode)
        fprintf(stderr, "[lock] step lock on: the game's timers follow its presents\n");
}

int fo1_lock_on(void)
{
    init();
    return s_mode;
}

/* 1 (not 30/61): the host keeps its own pacing; this only routes the present interval here. */
int game_steplock_on(void)
{
    init();
    return (s_mode || s_probe) ? 1 : 0;
}

void game_steplock_vblank(void) {}

unsigned game_steplock_flip(unsigned asked)
{
    uint64_t t = now_us();
    atomic_fetch_add(&s_hist[asked & 7], 1);
    if (s_mode)
        atomic_fetch_add(&s_vblanks, fo1_field_vblanks(asked));
    atomic_store(&s_last_present_us, t);
    if (s_probe && atomic_fetch_add(&s_presents, 1) % 150 == 149)
        fprintf(stderr, "[flip] present fields 0:%u 1:%u 2:%u 3:%u other:%u, lock vblanks %llu, spin waits %u\n",
                s_hist[0], s_hist[1], s_hist[2], s_hist[3], s_hist[4] + s_hist[5] + s_hist[6] + s_hist[7],
                (unsigned long long)atomic_load(&s_vblanks), s_spin_waits);
    return asked;
}

/* The physics accumulator (0x6A134..0x6A150) ticks its timer until 10 ms have gathered. On the Xbox that spin waits
 * real time; under the lock a second read from it with no present in between waits one vblank. */
#define FO1_STEP_SPIN 0x0006A13Bu

int fo1_lock_qpc(uint32_t ret, uint32_t timer_caller, uint64_t *out)
{
    static uint64_t spin_seen = ~0ull;
    uint64_t t, last, rest;
    if (!fo1_lock_on() || (ret != 0x0015D9CFu && ret != 0x0015DA8Cu && ret != 0x0015DB26u))
        return 0;
    if (ret == 0x0015D9CFu && timer_caller == FO1_STEP_SPIN) {
        uint64_t v = atomic_load(&s_vblanks);
        if (v == spin_seen) {
            atomic_fetch_add(&s_vblanks, 1);
            s_spin_waits++;
        }
        spin_seen = atomic_load(&s_vblanks);
    }
    t = now_us();
    if (!s_base_tsc) {
        s_base_tsc = xbox_ReadTimeStampCounter();
        atomic_store(&s_last_present_us, t);
    }
    last = atomic_load(&s_last_present_us);
    if (t - last > 250000u) {                 /* no presents: loading; follow real time from the last present */
        uint64_t from = s_follow_us > last ? s_follow_us : last;
        uint64_t n = fo1_us_vblanks(t - from, &rest);
        if (n) {
            atomic_fetch_add(&s_vblanks, n);
            s_follow_us = t - rest;
        }
    }
    *out = s_base_tsc + fo1_vblank_tsc(atomic_load(&s_vblanks));
    return 1;
}
