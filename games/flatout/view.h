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

#ifdef __cplusplus
}
#endif
#endif
