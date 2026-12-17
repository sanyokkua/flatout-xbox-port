/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * view.h -- FlatOut's view rows: Detail Distance. */
#ifndef FO1_VIEW_H
#define FO1_VIEW_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Detail Distance in percent of the original object draw distance (100 = original). Research only (FO1_DETAIL); no settings row yet. */
extern volatile int fo1_detail_pct;

static inline float fo1_detail_factor(void)
{
    int p = fo1_detail_pct;
    return p <= 100 ? 1.0f : (float)p / 100.0f;
}

/* Picture 16:9 / Screen (Hor+): the factor the game's 4:3 view is widened by (picture aspect x 3/4; 1 at 4:3). */
float fo1_wide(void);

/* After the frustum builder (0x160520) for a main view: widen its left/right bounds. */
void fo1_wide_frustum(uint32_t ret, uint32_t frustum);

/* The particle culler: the stock 4:3 bounds of a widened frustum for one call (returns the factor to give back). */
float fo1_wide_unwiden(uint32_t frustum);
void fo1_wide_rewiden(uint32_t frustum, float s);

/* World-anchored 2D (names, flares): no squeeze while on. */
void fo1_wide_hold(int on);

/* After a 2D quad was queued (0x13D440 / 0x13D3F0): squeeze it to the 4:3 middle of the wide picture. */
void fo1_wide_quad(void);

#ifdef __cplusplus
}
#endif
#endif
