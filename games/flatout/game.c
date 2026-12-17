/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- FlatOut (Xbox, USA): identity and boot. */
#include <stdlib.h>
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

const char *game_title(void) { return "FlatOut"; }
const char *game_log_name(void) { return "flatout"; }

/* The step lock (game_steplock_*) is in steplock.c. */

/* FlatOut draws 4:3 only: it reads the dashboard's widescreen flag (0x3FDC1) but no 3D or HUD path uses it, so the
 * runtime's default 16:9 picture stretched the game sideways. The picture stays 4:3 (the Xbox's shape) until a wider
 * view exists; a RECOMP_WIDESCREEN set by hand still wins. Before main, so every reader sees it. */
__attribute__((constructor)) static void fo1_picture_default(void)
{
    setenv("RECOMP_WIDESCREEN", "0", 0);
}

int game_main(void) { return recomp_boot("FlatOut (Xbox)", 0); }
