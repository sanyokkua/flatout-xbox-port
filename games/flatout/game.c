/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- FlatOut (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

const char *game_title(void) { return "FlatOut"; }
const char *game_log_name(void) { return "flatout"; }

/* The step lock (game_steplock_*) is in steplock.c. */

/* FlatOut draws 4:3 only (it reads the dashboard's widescreen flag, 0x3FDC1, but no 3D or HUD path uses it). The
 * Picture row's 16:9 and Screen are this port's Hor+ (view.c); its default, 4:3, reaches RECOMP_SCREEN through the
 * settings loader before the host sets the picture's shape (mac_main.c). */

int game_main(void) { return recomp_boot("FlatOut (Xbox)", 0); }

int game_stick_range(void) { return 0; }            /* the sticks pass as they are, as before the shared code */
