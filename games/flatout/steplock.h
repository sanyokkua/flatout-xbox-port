/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef FO1_STEPLOCK_H
#define FO1_STEPLOCK_H
#include <stdint.h>
int fo1_lock_on(void);
/* The counter for a QueryPerformanceCounter call returning to `ret` (inside the timer, called from timer_caller):
 * 1 and *out when the lock owns that reader. */
int fo1_lock_qpc(uint32_t ret, uint32_t timer_caller, uint64_t *out);
#endif
