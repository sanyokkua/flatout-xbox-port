/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * view.c -- FlatOut's view rows (the hooks are in hooks.c).
 *
 * Hor+ (Picture 16:9 / Screen). The game draws 4:3 only. The renderer shows its 640x480 picture at the picture's shape,
 * so the game is asked to draw a wider view into the same picture:
 *  - 3D: the frustum builder 0x160520 (left/right at [f], [f+4], bottom/top at [f+8], [f+0xC]) is followed by a wider
 *    left/right for the six views that are seen (race and menu cameras, sky dome, direction arrow). Rendering and the
 *    CPU culling read the same bounds, so what comes into view at the sides is drawn. The vertical view is unchanged.
 *  - 2D: HUD, menus and text go through two queue functions (0x13D440 rectangles, 0x13D3F0 quads), both writing four
 *    vertices of 0x18 bytes (x at +0) at the queue's end ([0x3ABBD4]). Their x is squeezed around the middle so they
 *    keep their 4:3 shape and place; a quad that spans the whole width (fades, dimmers) stays full.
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

/* Detail Distance research (FO1_DETAIL=<percent>; no settings row: see options.cpp). */
volatile int fo1_detail_pct = 100;

__attribute__((constructor)) static void fo1_detail_env(void)
{
    const char *e = getenv("FO1_DETAIL");
    if (e && atoi(e) > 100)
        fo1_detail_pct = atoi(e);
}

extern double xbox_video_aspect(void);

float fo1_wide(void)
{
    double a = xbox_video_aspect();
    return a > 1.34 ? (float)(a * 0.75) : 1.0f;
}

/* The main-view frustums widened this frame, with the left bound they were given, so the particle culler can see the
 * stock bounds (and only of a frustum that is still the widened one). */
static struct { uint32_t f; float left, right, wide_left, wide_right; } s_widened[8];
static unsigned s_widened_next;
static int s_no_squeeze;

void fo1_wide_frustum(uint32_t ret, uint32_t f)
{
    float s;
    switch (ret) {
    case 0x0008DA43u:   /* race camera (0x8D8E0) */
    case 0x0006CC91u:   /* menu scene setup (0x6C710) */
    case 0x0006B781u:   /* menu scene update (0x6B710) */
    case 0x0008F635u:   /* main menu 3D (0x8F570) */
    case 0x00120298u:   /* sky dome (0x11E060) */
    case 0x0008D6D7u:   /* direction arrow (0x8D660) */
        break;
    default:
        return;
    }
    s = fo1_wide();
    if (s == 1.0f)
        return;
    {
        unsigned k = s_widened_next++ % 8;
        s_widened[k].f = f;
        s_widened[k].left = MEMF(f);
        s_widened[k].right = MEMF(f + 4);
        MEMF(f) = MEMF(f) * s;
        MEMF(f + 4) = MEMF(f + 4) * s;
        s_widened[k].wide_left = MEMF(f);
        s_widened[k].wide_right = MEMF(f + 4);
    }
}

/* The stock bounds back, exactly as the builder made them (no division), for one call; -1 when f is not a frustum
 * widened this frame. */
int fo1_wide_unwiden(uint32_t f)
{
    unsigned i;
    for (i = 0; i < 8; i++) {
        if (s_widened[i].f == f && MEMF(f) == s_widened[i].wide_left && MEMF(f + 4) == s_widened[i].wide_right) {
            MEMF(f) = s_widened[i].left;
            MEMF(f + 4) = s_widened[i].right;
            return (int)i;
        }
    }
    return -1;
}

void fo1_wide_rewiden(uint32_t f, int slot)
{
    if (slot < 0 || s_widened[slot].f != f)
        return;
    MEMF(f) = s_widened[slot].wide_left;
    MEMF(f + 4) = s_widened[slot].wide_right;
}

void fo1_wide_hold(int on)
{
    s_no_squeeze += on ? 1 : -1;
}

void fo1_wide_quad(void)
{
    float s = fo1_wide(), lo, hi;
    uint32_t q;
    int i;
    if (s == 1.0f || s_no_squeeze > 0)
        return;
    q = MEM32(0x003ABBD4u) - 0x60u;
    lo = hi = MEMF(q);
    for (i = 1; i < 4; i++) {
        float x = MEMF(q + 0x18u * i);
        lo = x < lo ? x : lo;
        hi = x > hi ? x : hi;
    }
    if (lo <= 0.5f && hi >= 639.5f)
        return;                                 /* the whole width: a fade or dimmer */
    for (i = 0; i < 4; i++) {
        uint32_t a = q + 0x18u * i;
        MEMF(a) = 320.0f + (MEMF(a) - 320.0f) / s;
    }
}
