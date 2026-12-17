/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef FO1_STEPLOCK_H
#define FO1_STEPLOCK_H
#include <stdint.h>
int fo1_lock_on(void);
void fo1_lock_swap(void);   /* D3D Swap, on the game thread */
/* The counter for a QueryPerformanceCounter call returning to `ret` (inside the timer, called from timer_caller):
 * 1 and *out when the lock owns that reader. */
int fo1_lock_qpc(uint32_t ret, uint32_t timer_caller, uint64_t *out);
/* proof tools (steplock.c) */
void fo1_race_start(void);
void fo1_race_load(void);
void fo1_car_seen(uint32_t car);
void fo1_world_update(uint32_t dt_bits);
void fo1_race_batch(uint32_t world);
void fo1_pad_state(uint32_t state);
/* pause.c */
void fo1_pause_race_batch(void);
void fo1_pause_pad(uint32_t state);
#endif
