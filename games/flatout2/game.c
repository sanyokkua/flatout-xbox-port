/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- FlatOut 2 (Xbox, USA/Europe): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

const char *game_title(void) { return "FlatOut 2"; }
const char *game_log_name(void) { return "flatout2"; }

/* The step lock (game_steplock_*) is in engine/src/common/steplock.c, with this game's table in hooks.c. */

int game_main(void) { return recomp_boot("FlatOut 2 (Xbox)", 0); }

int game_stick_range(void) { return 0; }            /* the sticks pass as they are, as before the shared code */
