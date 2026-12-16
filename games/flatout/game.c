/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- FlatOut (Xbox, USA): identity and boot. */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

const char *game_title(void) { return "FlatOut"; }
const char *game_log_name(void) { return "flatout"; }

/* No step lock yet: the host paces to the display (research item R3/R4 decides the game's own rate). */
int game_steplock_on(void) { return 0; }
void game_steplock_vblank(void) {}
unsigned game_steplock_flip(unsigned asked) { return asked; }

int game_main(void) { return recomp_boot("FlatOut (Xbox)", 0); }
