/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt). */
#ifndef FO2_PAUSE_H
#define FO2_PAUSE_H
#include <stdint.h>
void fo2_pause_race_batch(void);       /* the step lock's race-batch hook */
void fo2_pause_pad(uint32_t state);    /* after XInputGetState */
int fo2_race_running(void);            /* the race clock moved within the last 250 ms (countdown included) */
#endif
