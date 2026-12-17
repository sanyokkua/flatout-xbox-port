/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * pause.c -- the settings menu pauses a race with the game's own pause, as in FlatOut (games/flatout/pause.c).
 *
 * The overlay (render thread) only records the request (overlay_host_pause). On the game thread, after XInputGetState
 * (sub_002DDBF7), Start (XINPUT_GAMEPAD word 0x0010) is pressed for one poll and released on the next, each with a new
 * packet number (the title decodes a report only when the packet number changes). It is pressed only while a race
 * runs: the race clock (world [0x32293C] +0x1107C) is past the start and moved in a race batch within the last 250 ms.
 * A paused race's clock stands still, so no second press can unpause it. */
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "recomp_funcs.h"
#include "pause.h"

#define WORLD 0x0032293Cu
#define CLOCK 0x1107Cu

static _Atomic uint32_t s_pause_gen;
static _Atomic uint64_t s_moved_us;

void overlay_host_pause(int paused)
{
    if (paused)
        atomic_fetch_add(&s_pause_gen, 1);
}

static uint64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static int32_t race_clock(void)
{
    uint32_t world = MEM32(WORLD);
    return world ? (int32_t)MEM32(world + CLOCK) : 0;
}

void fo2_pause_race_batch(void)
{
    static int32_t last;
    int32_t c = race_clock();
    if (c != last)
        atomic_store(&s_moved_us, now_us());
    last = c;
}

int fo2_race_running(void)
{
    return now_us() - atomic_load(&s_moved_us) < 250000u;
}

void fo2_pause_pad(uint32_t state)
{
    static uint32_t done_gen, packet = 0x20000000u;
    static int phase;                        /* 1: Start is down this poll, 2: released this poll */
    uint32_t gen = atomic_load(&s_pause_gen);

    if (phase == 0 && gen != done_gen) {
        double ago = (now_us() - atomic_load(&s_moved_us)) / 1000.0;
        done_gen = gen;
        fprintf(stderr, "[pause] menu opened: race clock %d, moved %.0f ms ago\n", race_clock(), ago);
        if (race_clock() > 0 && ago < 250.0) {
            phase = 1;
            fprintf(stderr, "[pause] settings menu: pressing the game's pause (Start)\n");
        }
    }
    if (phase == 1) {
        MEM16(state + 4) = (uint16_t)(MEM16(state + 4) | 0x0010u);
        MEM32(state) = ++packet;
        phase = 2;
    } else if (phase == 2) {
        MEM32(state) = ++packet;
        phase = 0;
    }
}
