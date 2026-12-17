/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * pause.c -- the settings menu pauses a race with the game's own pause.
 *
 * The overlay (render thread) only records the request (overlay_host_pause). On the game thread, after the title's
 * XInputGetState (sub_00272799, polled by the race loop at 0x56793), Start (XINPUT_GAMEPAD word 0x0010) is pressed for
 * one poll and released on the next, each with a new packet number: the title decodes a report only when the packet
 * number changes (0x16886F). It is pressed only in a running race: a race batch ran in the last 250 ms, the race clock
 * [[0x2AE060]+0xF24C] is past the start (> 0), and the race driver's pause byte [[0x2C65C0]+0x2810] is clear. The
 * title's race loop maps Start to its pause action (0xB) and sets that byte (0x56FF2); closing the menu leaves the
 * game's pause menu up, as on the Xbox. */
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "recomp_funcs.h"
#include "pause.h"

static _Atomic uint32_t s_pause_gen;
static _Atomic uint64_t s_last_batch_us;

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

static _Atomic uint64_t s_moved_us;     /* when the race clock (world +0xF24C) last moved */

void fo1_pause_race_batch(void)
{
    static int32_t last;
    uint32_t world = MEM32(0x002AE060u);
    int32_t c = world ? (int32_t)MEM32(world + 0xF24Cu) : 0;
    uint64_t t = now_us();
    atomic_store(&s_last_batch_us, t);
    if (c != last)
        atomic_store(&s_moved_us, t);
    last = c;
}

int fo1_race_running(void)
{
    return now_us() - atomic_load(&s_moved_us) < 250000u;
}

static int racing(void)
{
    uint32_t world = MEM32(0x002AE060u), driver = MEM32(0x002C65C0u);
    if (!world || !driver || now_us() - atomic_load(&s_last_batch_us) > 250000u)
        return 0;
    return (int32_t)MEM32(world + 0xF24Cu) > 0 && MEM8(driver + 0x2810u) == 0;
}

void fo1_pause_pad(uint32_t state)
{
    static uint32_t done_gen, packet = 0x20000000u;
    static int phase;                        /* 1: Start is down this poll, 2: released this poll */
    uint32_t gen = atomic_load(&s_pause_gen);

    if (phase == 0 && gen != done_gen) {
        uint32_t world = MEM32(0x002AE060u), driver = MEM32(0x002C65C0u);
        done_gen = gen;
        fprintf(stderr, "[pause] menu opened: world %08x clock %d driver %08x paused %u, last race batch %.0f ms ago\n",
                world, world ? (int)MEM32(world + 0xF24Cu) : 0, driver, driver ? MEM8(driver + 0x2810u) : 0,
                (now_us() - atomic_load(&s_last_batch_us)) / 1000.0);
        if (racing()) {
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
