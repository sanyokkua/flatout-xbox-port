/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * view.c -- FlatOut's view rows (the hooks are in hooks.c). Hor+ itself is shared (engine/src/common/wideview.c); this
 * file gives FlatOut's addresses and why.
 *
 * Hor+ (Picture 16:9 / Screen). The game draws 4:3 only. The renderer shows its 640x480 picture at the picture's shape,
 * so the game is asked to draw a wider view into the same picture:
 *  - 3D: the frustum builder 0x160520 (left/right at [f], [f+4], bottom/top at [f+8], [f+0xC]) is followed by a wider
 *    left/right for the six views that are seen (race and menu cameras, sky dome, direction arrow). Rendering and the
 *    CPU culling read the same bounds, so what comes into view at the sides is drawn. The vertical view is unchanged.
 *  - 2D: HUD, menus and text go through two queue functions (0x13D440 rectangles, 0x13D3F0 quads), both writing four
 *    vertices of 0x18 bytes (x at +0) into the queue (count [0x3ABBD0], buffer [renderer+0x12C]), drawn by 0x13D140.
 *    There each element keeps its 4:3 shape: the race HUD goes to the picture's edges, menus stay in the middle.
 *  - Particles stay 4:3: the particle culler (0x894A0) reads the camera's bounds to pick the emitters it updates, and
 *    the per-emitter budget it leads to decides whether debris, sparks, dirt and exhaust draw from the game's one
 *    random stream (shared with the AI and damage). A wider view there changed the race (run vwide: the twister 3
 *    numbers apart at race batch 311, positions from 330). So the culler gets the stock 4:3 bounds; emitters seen only
 *    at the wide sides are not drawn.
 *  - World-anchored 2D (opponent names 0x50540, sun and lens flares 0x11F240 / 0x11F730) is projected with the wide
 *    camera already, so it is not squeezed.
 * Drawing only: no game state is read or written except the frustum bounds of this frame and the queued vertices. */
#include <stdlib.h>
#include "view.h"
#include "recomp_funcs.h"
#include "common/wideview.h"

/* Detail Distance research (FO1_DETAIL=<percent>; no settings row: see options.cpp). */
volatile int fo1_detail_pct = 100;

__attribute__((constructor)) static void fo1_detail_env(void)
{
    const char *e = getenv("FO1_DETAIL");
    if (e && atoi(e) > 100)
        fo1_detail_pct = atoi(e);
}

static const uint32_t k_frustum_rets[] = {
    0x0008DA43u,   /* race camera (0x8D8E0) */
    0x0006CC91u,   /* menu scene setup (0x6C710) */
    0x0006B781u,   /* menu scene update (0x6B710) */
    0x0008F635u,   /* main menu 3D (0x8F570) */
    0x00120298u,   /* sky dome (0x11E060) */
    0x0008D6D7u,   /* direction arrow (0x8D660) */
    0
};

/* The HUD goes to the picture's edges while a race is loaded: the world object [0x2AE060] exists (unverified in menus). */
static int fo1_hud(void)
{
    return MEM32(0x002AE060u) != 0;
}

const WideViewAddrs game_wideview_addrs = { k_frustum_rets, 0x003ABBD0u, 0x12Cu, 640.0f, fo1_hud };
