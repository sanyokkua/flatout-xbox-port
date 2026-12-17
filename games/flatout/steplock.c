/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * steplock.c -- FlatOut step lock (on by default; FO1_STEPLOCK=0 turns it off, for comparisons).
 *
 * The game's timer objects (sub_0015D970 and its start/reset, the QueryPerformanceCounter calls at 0x15D9CA, 0x15DA87,
 * 0x15DB21) decide how many fixed 10 ms physics steps each frame runs. With the lock their counter is driven by the
 * title's presents: each Swap adds the title's own flip interval in NTSC vblanks, as on an Xbox that never misses a
 * vblank. Every other counter reader keeps the real counter. A repeat read from a timer wait with no present between
 * waits one vblank (wait_site); 2 s without a present follows real time (logged), so no other wait can hang.
 *
 * FO1_PROBE_FLIP=1 logs the present intervals the title asks for (a histogram every 5 s) with the lock off too.
 *
 * Proof tools (research; each off unless set):
 *   FO1_STEP_LOG=<file>    one line per race batch (sub_0004FFB0: the frame's whole 10 ms solver steps, after it): race
 *                          batch, the world's batch counter [+0xF1D0], race clock ms [+0xF24C], the Mersenne twister's
 *                          index and a hash of its state, then each car seen this race: address, position (car+0x180,
 *                          three floats as hex) and a hash of its first 0x4000 bytes (heap pointers skipped); after '|' the host parts (GUI
 *                          frame, vblanks, wall s). Compare runs with cut -d'|' -f1.
 *   FO1_PAD_STEPS=<script> pad 1 by race batch: "batch:buttons:batches,...", buttons as RECOMP_PAD_SCRIPT's plus sl/sr
 *   FO1_PAD_MS=1           FO1_PAD_STEPS counts ms of the game's time since the race loaded instead of batches (the same
 *                          input at 30 and 60 fps)
 *                          (left stick full left/right). In a race it replaces what XInputGetState returns.
 *   FO1_PAD_RECORD=<file>  write pad 1 as the title reads it, one line each change: GUI frame, race batch, 18 bytes hex.
 *   FO1_PAD_REPLAY=<file>  play such a file back instead of the pad: by GUI frame outside a race, by race batch in one.
 *   FO1_STALL=<batch>:<ms> sleep that long on the host after that race batch (a deterministic hitch, for proofs).
 *   FO1_SEED=<hex>         when the race starts loading (sub_00045320) the game's Mersenne twister is seeded with this
 *                          value, as its own sub_00144E10 does: the loader's entrant shuffle no longer depends on the
 *                          boot clock (time(0)) or the menu path.
 * A race starts at sub_000561F0 (the race loop's entry, which seeds the twister and srand with 0); the GUI frame counts
 * sub_0013AC00 (the GUI scheduler, not called in a race). */
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"
#include "lock_logic.h"
#include "steplock.h"
#include "recomp_funcs.h"

extern uint64_t xbox_ReadTimeStampCounter(void);

static int s_mode = -1, s_probe;
static _Atomic uint64_t s_vblanks;          /* virtual vblanks since the lock started */
static _Atomic uint64_t s_last_present_us;
static uint64_t s_base_tsc, s_follow_us;     /* guarded by the game's timer calls (main thread) */
static _Atomic uint32_t s_hist[8], s_presents;
static uint32_t s_spin_waits;                /* vblanks the step spin waited (no present between reads) */

static uint64_t now_us(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000u + (uint64_t)t.tv_nsec / 1000u;
}

static void init(void)
{
    const char *e;
    if (s_mode >= 0)
        return;
    e = getenv("FO1_STEPLOCK");
    s_mode = !(e && *e == '0');                 /* on unless FO1_STEPLOCK=0 */
    e = getenv("FO1_PROBE_FLIP");
    s_probe = e && *e == '1';
    if (s_mode)
        fprintf(stderr, "[lock] step lock on: the game's timers follow its presents\n");
}

int fo1_lock_on(void)
{
    init();
    return s_mode;
}

extern volatile int fo1_fps60;   /* below: -1 not read yet, 0 off, 1 on */

/* The locked rate (game_api.h): 30, or 61 with the 60 fps research switch; the host's frame report measures stutters
 * against it. The present interval goes through game_steplock_flip either way. */
int game_steplock_on(void)
{
    init();
    if (!s_mode && !s_probe)
        return 0;
    return fo1_fps60 == 1 ? 61 : 30;
}

void game_steplock_vblank(void) {}

unsigned game_steplock_flip(unsigned asked)
{
    uint64_t t = now_us();
    atomic_fetch_add(&s_hist[asked & 7], 1);
    (void)t;
    if (s_probe && atomic_fetch_add(&s_presents, 1) % 150 == 149)
        fprintf(stderr, "[flip] present fields 0:%u 1:%u 2:%u 3:%u other:%u, lock vblanks %llu, spin waits %u\n",
                s_hist[0], s_hist[1], s_hist[2], s_hist[3], s_hist[4] + s_hist[5] + s_hist[6] + s_hist[7],
                (unsigned long long)atomic_load(&s_vblanks), s_spin_waits);
    return asked;
}

/* The frame clocks: the GUI's accumulator (0x6A134, its timer read returns to 0x6A13B) and the race loop's stopwatch
 * (sub_000A6850, returns to 0xA6869) are read once per loop iteration, and each iteration presents once. Under the
 * lock each such read advances the counter by the title's present interval, as on an Xbox that never misses a vblank:
 * the frame is the game loop's own, so no other thread (the GPU executor, a render thread) can shift it. A repeat read
 * in the same iteration (the loop's own wait for 10 ms) gets the next interval, which on the Xbox is the next flip. */
static int frame_site(uint32_t caller)
{
    return caller == 0x0006A13Bu || caller == 0x000A6869u;
}

/* The present interval in vblanks as D3D's Swap builds it from [0x1C9E8C] (bit 0: 1, bit 1: 2, bit 2: 4; 0 = 1). */
static uint32_t present_vblanks(void)
{
    uint32_t flags = MEM32(0x001C9E8Cu), field = 0;
    if (!flags)
        flags = 1;
    if (flags & 1)
        field |= 1;
    if (flags & 2)
        field |= 2;
    if (flags & 4)
        field |= 3;
    return fo1_field_vblanks(field);
}

static uint64_t s_v0;                         /* vblank origin of the counter (the race start resets it) */

static uint64_t virtual_tsc(void)
{
    return s_base_tsc + fo1_vblank_tsc(atomic_load(&s_vblanks) - s_v0);
}

static uint32_t s_interval_seen;
static int s_interval_changed;      /* the word is ours, not the title's */

/* 60 fps (research, FO1_FPS60=1): the title creates its device with D3DPRESENT_INTERVAL_TWO (sub_001BDDE0 copies the
 * presentation interval to [0x1C9E8C], which the present functions 0x1C5B90 / 0x1C5D80 read at every present). Asking
 * for one vblank instead doubles the game loop's frames; the physics keeps its 10 ms solver steps. Applied at the game
 * loop's own frame read, on the game thread. */
volatile int fo1_fps60 = -1;
volatile int fo1_fps60_want = -1;              /* the overlay's choice; taken over outside a race */
static void fps60_apply(uint32_t caller)
{
    uint32_t w = MEM32(0x001C9E8Cu);            /* 0x80000002 in FlatOut: a flag bit and the vblank count */
    if (fo1_fps60_want < 0) {
        const char *e = getenv("FO1_FPS60");
        fo1_fps60_want = e && *e == '1';
    }
    if (fo1_fps60 < 0 || caller == 0x0006A13Bu)  /* menus read 0x6A13B, races 0xA6869: a race keeps its rate */
        fo1_fps60 = fo1_fps60_want;
    if ((w & 0x7u) == 2u && !s_interval_changed)
        s_interval_seen = w;                    /* the title's own interval word */
    if (!s_interval_seen)
        return;
    if (fo1_fps60 && w != ((s_interval_seen & ~0x7u) | 1u)) {
        static int said;
        if (!said++)
            fprintf(stderr, "[lock] 60 fps: present interval 1 instead of the title's 2\n");
        MEM32(0x001C9E8Cu) = (s_interval_seen & ~0x7u) | 1u;
        s_interval_changed = 1;
    } else if (!fo1_fps60 && s_interval_changed) {
        MEM32(0x001C9E8Cu) = s_interval_seen;   /* the switch turned off again: the title's own word, once */
        s_interval_changed = 0;
    }
}

/* D3D's Swap (sub_001C5D80). Not reached by FlatOut's presents (they go through 0x1C5B90); kept for titles' other
 * paths: marks that the title still presents, for the real-time fallback. */
void fo1_lock_swap(void)
{
    if (fo1_lock_on())
        atomic_store(&s_last_present_us, now_us());
}

int fo1_lock_qpc(uint32_t ret, uint32_t timer_caller, uint64_t *out)
{
    static uint32_t follows;
    uint64_t t, last, rest;
    if (!fo1_lock_on() || (ret != 0x0015D9CFu && ret != 0x0015DA8Cu && ret != 0x0015DB26u))
        return 0;
    if (ret == 0x0015D9CFu && frame_site(timer_caller)) {
        fps60_apply(timer_caller);
        atomic_fetch_add(&s_vblanks, present_vblanks());
        s_spin_waits++;
        atomic_store(&s_last_present_us, now_us());
    }
    t = now_us();
    if (!s_base_tsc) {
        s_base_tsc = xbox_ReadTimeStampCounter();
        atomic_store(&s_last_present_us, t);
    }
    last = atomic_load(&s_last_present_us);
    if (t - last > 2000000u) {                /* 2 s without a present or a wait above: follow real time */
        uint64_t from = s_follow_us > last ? s_follow_us : last;
        uint64_t n = fo1_us_vblanks(t - from, &rest);
        if (n) {
            atomic_fetch_add(&s_vblanks, n);
            s_follow_us = t - rest;
            if (follows++ < 20)
                fprintf(stderr, "[lock] no present for %.1f s: the timers follow real time (+%llu vblanks)\n",
                        (t - last) / 1e6, (unsigned long long)n);
        }
    }
    *out = virtual_tsc();
    return 1;
}

/* Race start: the counter's vblank arithmetic restarts here, and the race timer's (0x3AA228) carry is cleared and its
 * last reading set to now, so every race sees the same sequence of 33/34 ms frames whatever came before. */
static void lock_race_start(void)
{
    uint64_t now;
    if (!fo1_lock_on() || !s_base_tsc)
        return;
    now = virtual_tsc();
    s_base_tsc = now;
    s_v0 = atomic_load(&s_vblanks);
    MEM32(0x003AA228u) = (uint32_t)now;
    MEM32(0x003AA22Cu) = (uint32_t)(now >> 32);
    MEM32(0x003AA230u) = 0;
    MEM32(0x003AA234u) = 0;
}

/* ---- proof tools ------------------------------------------------------------------------------------------------ */

#define CARS_MAX 16
static uint64_t s_frame;
static long s_race_frame = -1;
static uint32_t s_cars[CARS_MAX], s_ncars;

/* A car's state hash: every word except those that look like guest heap pointers (0x00010000-0x07FFFFFF, aligned),
 * which differ with the render's allocations (4x moves them by 4 KB) while the physics is identical. */
static uint32_t car_hash(uint32_t car)
{
    uint32_t h = 2166136261u, i, w;
    for (i = 0; i < 0x4000; i += 4) {
        w = MEM32(car + i);
        if (w >= 0x00010000u && w < 0x08000000u && (w & 3) == 0)
            continue;
        h = (h ^ w) * 16777619u;
    }
    return h;
}

static uint32_t fnv(uint32_t h, const uint8_t *p, size_t n)
{
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}

void fo1_race_start(void)
{
    lock_race_start();
    s_race_frame = 0;
    s_ncars = 0;
}

void fo1_car_seen(uint32_t car)
{
    uint32_t i;
    for (i = 0; i < s_ncars; i++)
        if (s_cars[i] == car)
            return;
    if (s_ncars < CARS_MAX)
        s_cars[s_ncars++] = car;
}

void fo1_world_update(uint32_t dt_bits)
{
    (void)dt_bits;
    s_frame++;
}

void nv2a_mtl_shot(const char *stem);

void fo1_race_batch(uint32_t world)
{
    static FILE *log;
    static int on = -1;
    uint32_t i;
    if (on < 0) {
        const char *f = getenv("FO1_STEP_LOG");
        log = f && *f ? fopen(f, "w") : NULL;
        on = log != NULL;
        if (on)
            fprintf(stderr, "[lock] step log to %s\n", f);
    }
    if (s_race_frame < 0)
        return;
    fo1_pause_race_batch();
    {
        static long stall_at = -2, stall_ms;
        if (stall_at == -2) {
            const char *e = getenv("FO1_STALL");
            stall_at = e && *e ? strtol(e, NULL, 10) : -1;
            stall_ms = e && strchr(e, ':') ? strtol(strchr(e, ':') + 1, NULL, 10) : 0;
        }
        if (s_race_frame == stall_at) {
            struct timespec d = { stall_ms / 1000, (stall_ms % 1000) * 1000000L };
            fprintf(stderr, "[lock] stall: %ld ms after race batch %ld\n", stall_ms, stall_at);
            nanosleep(&d, NULL);
        }
    }
    {   /* FO1_SHOT_STEPS=<b1,b2,...> with FO1_SHOT_DIR: a picture of the frame drawn after each listed race batch
         * (<dir>/b<batch>.bmp), so two runs can be compared at the same race step */
        const char *list = getenv("FO1_SHOT_STEPS"), *dir = getenv("FO1_SHOT_DIR");
        if (list && dir) {
            const char *p = list;
            while (*p) {
                char *end;
                long b = strtol(p, &end, 10);
                if (end == p)
                    break;
                if (b == s_race_frame) {
                    char stem[600];
                    snprintf(stem, sizeof stem, "%s/b%05ld", dir, b);
                    nv2a_mtl_shot(stem);
                }
                p = *end == ',' ? end + 1 : end;
            }
        }
    }
    {   /* FO1_CAR_DUMP=<batch>:<file>: the first car's 0x5000 bytes after that batch (diagnostic) */
        const char *e = getenv("FO1_CAR_DUMP");
        if (e && s_ncars && strtol(e, NULL, 10) == s_race_frame && strchr(e, ':')) {
            FILE *f = fopen(strchr(e, ':') + 1, "wb");
            if (f) {
                fwrite((const void *)XBOX_PTR(s_cars[0]), 1, 0x5000, f);
                fclose(f);
            }
        }
    }
    if (on) {
        struct timespec t;
        clock_gettime(CLOCK_MONOTONIC, &t);
        fprintf(log, "%ld %u %d %u %08x", s_race_frame, MEM32(world + 0xF1D0u), (int)MEM32(world + 0xF24Cu),
                MEM32(0x002B3F68u), fnv(2166136261u, (const uint8_t *)XBOX_PTR(0x003ACF58u), 2496));
        for (i = 0; i < s_ncars; i++)
            fprintf(log, " %08x:%08x,%08x,%08x:%08x", s_cars[i], MEM32(s_cars[i] + 0x180), MEM32(s_cars[i] + 0x184),
                    MEM32(s_cars[i] + 0x188), car_hash(s_cars[i]));
        fprintf(log, " | %llu %llu %.3f\n", (unsigned long long)s_frame, (unsigned long long)atomic_load(&s_vblanks),
                t.tv_sec + t.tv_nsec * 1e-9);
        if ((s_race_frame & 63) == 0)
            fflush(log);
    }
    s_race_frame++;
}

/* pad by race frame */
#define PAD_STEPS_MAX 64
typedef struct { long at, hold; uint16_t digital; uint8_t analog; int16_t lx; } PadStep;
static PadStep s_pad[PAD_STEPS_MAX];
static int s_pad_n = -1;

static void pad_parse(void)
{
    static const struct { const char *name; uint16_t digital; uint8_t analog; int16_t lx; } names[] = {
        { "up", 0x01, 0, 0 }, { "down", 0x02, 0, 0 }, { "left", 0x04, 0, 0 }, { "right", 0x08, 0, 0 },
        { "start", 0x10, 0, 0 }, { "back", 0x20, 0, 0 }, { "lthumb", 0x40, 0, 0 }, { "rthumb", 0x80, 0, 0 },
        { "a", 0, 0x01, 0 }, { "b", 0, 0x02, 0 }, { "x", 0, 0x04, 0 }, { "y", 0, 0x08, 0 },
        { "black", 0, 0x10, 0 }, { "white", 0, 0x20, 0 }, { "lt", 0, 0x40, 0 }, { "rt", 0, 0x80, 0 },
        { "sl", 0, 0, -32767 }, { "sr", 0, 0, 32767 },
    };
    const char *p = getenv("FO1_PAD_STEPS");
    s_pad_n = 0;
    while (p && *p && s_pad_n < PAD_STEPS_MAX) {
        PadStep *st = &s_pad[s_pad_n];
        char *end;
        size_t k, len;
        st->at = strtol(p, &end, 10);
        st->digital = st->analog = 0;
        st->lx = 0;
        if (*end != ':')
            break;
        for (p = end + 1; *p && *p != ':'; p += *p == '+') {
            len = strcspn(p, "+:");
            for (k = 0; k < sizeof names / sizeof names[0]; k++)
                if (strlen(names[k].name) == len && !strncmp(names[k].name, p, len)) {
                    st->digital |= names[k].digital;
                    st->analog |= names[k].analog;
                    if (names[k].lx)
                        st->lx = names[k].lx;
                }
            p += len;
        }
        if (*p != ':')
            break;
        st->hold = strtol(p + 1, &end, 10);
        s_pad_n++;
        p = *end == ',' ? end + 1 : end + strlen(end);
    }
    if (s_pad_n)
        fprintf(stderr, "[lock] pad script by race frame: %d entries\n", s_pad_n);
}

/* record / replay */
typedef struct { unsigned long long frame; long race; uint8_t pad[18]; } PadRec;
static PadRec *s_play;
static size_t s_play_n, s_play_i;
static int s_play_on = -1;

static void replay_load(void)
{
    const char *f = getenv("FO1_PAD_REPLAY");
    FILE *in = f && *f ? fopen(f, "r") : NULL;
    unsigned long long fr;
    long race;
    char hex[64];
    s_play_on = 0;
    if (!in)
        return;
    while (fscanf(in, "%llu %ld %63s", &fr, &race, hex) == 3) {
        PadRec *r;
        int i;
        if (strlen(hex) != 36)
            continue;
        s_play = realloc(s_play, (s_play_n + 1) * sizeof *s_play);
        r = &s_play[s_play_n++];
        r->frame = fr;
        r->race = race;
        for (i = 0; i < 18; i++) {
            unsigned b;
            sscanf(hex + 2 * i, "%2x", &b);
            r->pad[i] = (uint8_t)b;
        }
    }
    fclose(in);
    s_play_on = s_play_n > 0;
    fprintf(stderr, "[lock] pad replay %s: %zu changes\n", f, s_play_n);
}

/* XINPUT_GAMEPAD at state+4: +0 buttons (word), +2 eight analog buttons, +10 four sticks (short). */
void fo1_pad_state(uint32_t state)
{
    static FILE *rec;
    static int rec_on = -1;
    static uint8_t last[18];
    static uint32_t packet = 0x40000000u;
    uint8_t *x = (uint8_t *)XBOX_PTR(state + 4);
    int i, changed = 0;

    if (s_pad_n < 0)
        pad_parse();
    if (s_play_on < 0)
        replay_load();
    if (s_play_on) {
        /* the newest change at or before now: by race frame in a race, else by frame */
        while (s_play_i + 1 < s_play_n &&
               (s_play[s_play_i + 1].race >= 0 && s_race_frame >= 0 ? s_play[s_play_i + 1].race <= s_race_frame
                                                                     : s_play[s_play_i + 1].frame <= s_frame))
            s_play_i++;
        memcpy(x, s_play[s_play_i].pad, 18);
        changed = 1;
    } else if (s_pad_n > 0 && s_race_frame >= 0) {
        static int by_ms = -1;
        long now;
        if (by_ms < 0)
            by_ms = getenv("FO1_PAD_MS") && *getenv("FO1_PAD_MS") == '1';
        now = by_ms ? (long)((atomic_load(&s_vblanks) - s_v0) * 1001u / 60u) : s_race_frame;
        memset(x, 0, 18);
        for (i = 0; i < s_pad_n; i++)
            if (now >= s_pad[i].at && now < s_pad[i].at + s_pad[i].hold) {
                uint16_t w = (uint16_t)(x[0] | x[1] << 8 | s_pad[i].digital);
                int b;
                x[0] = (uint8_t)w;
                x[1] = (uint8_t)(w >> 8);
                for (b = 0; b < 8; b++)
                    if (s_pad[i].analog & (1u << b))
                        x[2 + b] = 0xFF;
                if (s_pad[i].lx) {
                    x[10] = (uint8_t)s_pad[i].lx;
                    x[11] = (uint8_t)((uint16_t)s_pad[i].lx >> 8);
                }
            }
        changed = 1;
    }
    if (changed) {
        static uint8_t sent[18];
        if (memcmp(sent, x, 18)) {
            memcpy(sent, x, 18);
            packet++;
        }
        MEM32(state) = packet;
    }
    if (rec_on < 0) {
        const char *f = getenv("FO1_PAD_RECORD");
        rec = f && *f ? fopen(f, "w") : NULL;
        rec_on = rec != NULL;
        memset(last, 0xFF, sizeof last);
        if (rec_on)
            fprintf(stderr, "[lock] recording pad 1 to %s\n", f);
    }
    if (rec_on && memcmp(x, last, 18)) {
        memcpy(last, x, 18);
        fprintf(rec, "%llu %ld ", (unsigned long long)s_frame, s_race_frame);
        for (i = 0; i < 18; i++)
            fprintf(rec, "%02x", x[i]);
        fputc('\n', rec);
        fflush(rec);
    }
}

/* The game's own MT19937 init (sub_00144E10): 624 words at 0x3ACF58, index [0x2B3F68] = 1, ready flag [0x3AD91C]. */
void fo1_race_load(void)
{
    static int on = -1;
    static uint32_t seed;
    uint32_t i, x;
    if (on < 0) {
        const char *e = getenv("FO1_SEED");
        on = e && *e;
        if (on)
            seed = (uint32_t)strtoul(e, NULL, 16);
    }
    if (!on)
        return;
    x = seed;
    MEM32(0x003ACF58u) = x;
    for (i = 1; i < 624; i++) {
        x = (x ^ (x >> 30)) * 0x6C078965u + i;
        MEM32(0x003ACF58u + 4 * i) = x;
    }
    MEM32(0x002B3F68u) = 1;
    MEM8(0x003AD91Cu) = 1;
    fprintf(stderr, "[lock] race load: twister seeded with %08x\n", seed);
}
