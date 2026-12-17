/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * lod.h -- Detail Distance through the title's own LOD distances. A title whose models keep a list of (mesh, distance)
 * steps built by one append function hooks that function with lod_append(); each step's start distance is scaled by
 * lod_pct / 100 before the store, so the more detailed meshes are kept further away. 0 (the nearest step) stays 0.
 * The lists are built when a model loads (track, car): a change applies from the next load. Drawing only. */
#ifndef COMMON_LOD_H
#define COMMON_LOD_H

#ifdef __cplusplus
extern "C" {
#endif

extern volatile int lod_pct;   /* 100 = the title's own distances; the Detail Distance row sets it */

/* The factor for a percent (100 or less: 1). */
float lod_factor(int pct);
/* The append's hook body: thiscall, stack (ret, mesh, float distance), ret 8. Scales the distance, then runs gen. */
void lod_append(void (*gen)(void));

#ifdef __cplusplus
}
#endif
#endif
