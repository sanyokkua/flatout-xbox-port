/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * lod.c -- Detail Distance through the title's own LOD distances (lod.h). */
#define RECOMP_GENERATED_CODE 1   /* the register names (eax, esp, ...) as in a game's hooks.c */
#include <stdio.h>
#include "lod.h"
#include "recomp_types.h"

volatile int lod_pct = 100;

float lod_factor(int pct)
{
    return pct <= 100 ? 1.0f : (float)pct / 100.0f;
}

void lod_append(void (*gen)(void))
{
    float f = lod_factor(lod_pct);
    if (f != 1.0f && MEMF(esp + 8) > 0.0f) {
        static int said;
        if (!said++)
            fprintf(stderr, "[detail] LOD distances x%.2f\n", f);
        MEMF(esp + 8) = MEMF(esp + 8) * f;
    }
    gen();
}
