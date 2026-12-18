/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 sanyokkua and contributors
 *
 * wideview.c -- Hor+ for titles that draw 4:3 only (wideview.h).
 *  - 3D: after the frustum builder, the left/right bounds of the views that are seen are widened. Rendering and the
 *    CPU culling read the same bounds, so what comes into view at the sides is drawn. The vertical view is unchanged.
 *  - 2D: when the queue is drawn, its quads are grouped into elements (a run of quads on one line, a dial) and each
 *    element is narrowed to its 4:3 shape: in a race HUD it goes to its edge of the wide picture (as a game made for
 *    16:9 places it), in menus all stay in the 4:3 middle; a quad spanning the whole width (fades, dimmers) stays full,
 *    and so does (menu_art_height) tall, narrow menu art drawn over a backdrop that the title stretches across the picture.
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

static uint8_t s_held[256];   /* per queue slot: queued while world-anchored 2D was drawn */

void wv_hold(int on)
{
    s_no_squeeze += on ? 1 : -1;
}

void wv_quad(void)
{
    uint32_t n = MEM32(A->quad_count);
    if (n >= 1 && n <= 256)
        s_held[n - 1] = s_no_squeeze > 0;
}

typedef struct { float x0, x1, y0, y1; } Box;

static Box quad_box(uint32_t q)
{
    Box b = { MEMF(q), MEMF(q), MEMF(q + 4), MEMF(q + 4) };
    int i;
    for (i = 1; i < 4; i++) {
        float x = MEMF(q + 0x18u * i), y = MEMF(q + 0x18u * i + 4);
        b.x0 = x < b.x0 ? x : b.x0; b.x1 = x > b.x1 ? x : b.x1;
        b.y0 = y < b.y0 ? y : b.y0; b.y1 = y > b.y1 ? y : b.y1;
    }
    return b;
}

/* The side of the wide picture an element of x0..x1 goes to: -1 left edge, 1 right edge, 0 the middle. */
static int side_of(float x0, float x1, int edges)
{
    float w = A->screen_w, c = (x0 + x1) / 2;
    return !edges ? 0 : c < w / 3 ? -1 : c > 2 * w / 3 ? 1 : 0;
}

/* x narrowed by s towards its side (the element keeps its 4:3 shape). */
static float move_x(float x, int side, float s)
{
    float w = A->screen_w;
    return side < 0 ? x / s : side > 0 ? w - (w - x) / s : w / 2 + (x - w / 2) / s;
}

static void place(uint32_t start, uint32_t from, uint32_t to, float x0, float x1, float s, int edges)
{
    int side = side_of(x0, x1, edges);
    uint32_t k;
    int i;
    for (k = from; k < to; k++) {
        uint32_t q = start + 0x60u * k;
        if (s_held[k])
            continue;
        for (i = 0; i < 4; i++) {
            uint32_t a = q + 0x18u * i;
            MEMF(a) = move_x(MEMF(a), side, s);
        }
    }
}

int wv_span(float *x0, float *x1)
{
    float s = wv_wide();
    int side;
    if (s == 1.0f)
        return 0;
    side = side_of(*x0, *x1, A->hud_edges && A->hud_edges());
    *x0 = move_x(*x0, side, s);
    *x1 = move_x(*x1, side, s);
    return 1;
}

void wv_flush(void)
{
    float s = wv_wide(), w = A->screen_w;
    uint32_t n = MEM32(A->quad_count), start, k, from = 0;
    int edges, open = 0;
    Box g = { 0, 0, 0, 0 };
    if (s == 1.0f || n == 0 || n > 256)
        return;
    start = MEM32(A->quad_end) - 0x60u * n;
    edges = A->hud_edges && A->hud_edges();
    for (k = 0; k <= n; k++) {
        Box b = { 0, 0, 0, 0 };
        int skip = 1, joins = 0;
        if (k < n) {
            b = quad_box(start + 0x60u * k);
            skip = s_held[k] || (b.x0 <= 0.5f && b.x1 >= w - 0.5f);
            /* the same element: overlapping lines and touching (glyphs of a word, parts of a dial) */
            joins = open && !skip && b.y0 <= g.y1 + 2 && b.y1 >= g.y0 - 2 && b.x0 <= g.x1 + 12 && b.x1 >= g.x0 - 12;
        }
        if (open && !joins) {
            float h = g.y1 - g.y0;
            if (edges || A->menu_art_height <= 0.0f || h < A->menu_art_height || h < 1.8f * (g.x1 - g.x0))
                place(start, from, k, g.x0, g.x1, s, edges);
            open = 0;
        }
        if (k == n || skip)
            continue;
        if (joins) {
            g.x0 = b.x0 < g.x0 ? b.x0 : g.x0; g.x1 = b.x1 > g.x1 ? b.x1 : g.x1;
            g.y0 = b.y0 < g.y0 ? b.y0 : g.y0; g.y1 = b.y1 > g.y1 ? b.y1 : g.y1;
        } else {
            g = b; from = k; open = 1;
        }
    }
}
