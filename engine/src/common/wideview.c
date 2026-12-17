/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * wideview.c -- Hor+ for titles that draw 4:3 only (wideview.h).
 *  - 3D: after the frustum builder, the left/right bounds of the views that are seen are widened. Rendering and the
 *    CPU culling read the same bounds, so what comes into view at the sides is drawn. The vertical view is unchanged.
 *  - 2D: each queued quad's x is squeezed around the middle, so the HUD and menus keep their 4:3 shape and place; a
 *    quad spanning the whole width (fades, dimmers) stays full.
 *  - A culler whose result reaches the game's state (e.g. a particle budget drawing from the game's random stream) can
 *    be given the stock bounds (wv_unwiden / wv_rewiden), so the race does not change.
 * Drawing only: no game state is read or written except the frustum bounds of this frame and the queued vertices. */
#include "wideview.h"
#include "recomp_funcs.h"

#define A (&game_wideview_addrs)

extern double xbox_video_aspect(void);

float wv_wide(void)
{
    double a = xbox_video_aspect();
    return a > 1.34 ? (float)(a * 0.75) : 1.0f;
}

/* The frustums widened this frame, with the bounds they were given, so a culler can see the stock bounds (and only of a
 * frustum that is still the widened one). */
static struct { uint32_t f; float left, right, wide_left, wide_right; } s_widened[8];
static unsigned s_widened_next;
static int s_no_squeeze;

void wv_frustum(uint32_t ret, uint32_t f)
{
    const uint32_t *r;
    float s;
    for (r = A->frustum_rets; *r && *r != ret; r++)
        ;
    if (!*r)
        return;
    s = wv_wide();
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

int wv_unwiden(uint32_t f)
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

void wv_rewiden(uint32_t f, int slot)
{
    if (slot < 0 || s_widened[slot].f != f)
        return;
    MEMF(f) = s_widened[slot].wide_left;
    MEMF(f + 4) = s_widened[slot].wide_right;
}

void wv_hold(int on)
{
    s_no_squeeze += on ? 1 : -1;
}

void wv_quad(void)
{
    float s = wv_wide(), lo, hi, w = A->screen_w, mid = A->screen_w / 2;
    uint32_t q;
    int i;
    if (s == 1.0f || s_no_squeeze > 0)
        return;
    q = MEM32(A->quad_end) - 0x60u;
    lo = hi = MEMF(q);
    for (i = 1; i < 4; i++) {
        float x = MEMF(q + 0x18u * i);
        lo = x < lo ? x : lo;
        hi = x > hi ? x : hi;
    }
    if (lo <= 0.5f && hi >= w - 0.5f)
        return;                                 /* the whole width: a fade or dimmer */
    for (i = 0; i < 4; i++) {
        uint32_t a = q + 0x18u * i;
        MEMF(a) = mid + (MEMF(a) - mid) / s;
    }
}
