/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * game_api.h -- what the shared Mac host (src/apple) and runtime need from a game folder (games/<id>/).
 * Every game of the repo defines all of these; the host and runtime hold no game names or addresses. */
#ifndef GAME_API_H
#define GAME_API_H

#include <stdint.h>

/* ---- identity ---- */
const char *game_title(void);        /* "<Title>": app name, player folder ~/Library/Application Support/<title>, dialogs */
const char *game_log_name(void);     /* "<id>": logs/<name>.log */

/* ---- boot and host ---- */
int  game_main(void);                /* on the game thread (mac_main.c) */
const char *game_dir(void);          /* RECOMP_GAME_DIR, else "game" */
void game_pad_setup(void);           /* after the settings load, before the game starts */
void game_settings_flush(void);      /* quit: write what the game keeps outside settings.ini */
void game_picture_set(const char *screen);   /* the Picture row changed while the game runs */
int  game_steplock_on(void);         /* frame pacing owner: 0 off, else the locked rate (30, 60, ...) */

/* ---- pads ----
 * With RECOMP_KIT_INPUT, xinput_device.c also calls game_kit_pad_read, game_kit_pad_rumble and
 * game_kit_pad_present (declared there, defined by the game's pad file). */

#endif
