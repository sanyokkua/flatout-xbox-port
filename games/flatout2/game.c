/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game.c -- FlatOut 2 (Xbox, USA/Europe): identity and boot. Bring-up: no step lock yet (the host paces). */
#include "common/boot.h"
#include "common/game_api.h"
#include "xdk/xdk_hooks.h"

const char *game_title(void) { return "FlatOut 2"; }
const char *game_log_name(void) { return "flatout2"; }

int game_steplock_on(void) { return 0; }
void game_steplock_vblank(void) {}
unsigned game_steplock_flip(unsigned asked) { return asked; }

int game_main(void) { return recomp_boot("FlatOut 2 (Xbox)", 0); }
