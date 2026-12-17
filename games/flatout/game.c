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

int game_main(void) { return recomp_boot("FlatOut (Xbox)", 0); }
