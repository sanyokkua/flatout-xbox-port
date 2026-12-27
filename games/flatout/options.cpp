// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// options.cpp: FlatOut's table for the settings overlay (overlay/overlay_options.h; spec: porting-kit
// docs/settings-overlay.md). First version, for bring-up: only rows that work through the shared renderer and host, with
// no game hook. Picture shape, reflections, detail distance and a frame-rate tweak come with their research items
// (docs/PORTING-flatout.md) and are proven in docs/settings-audit-flatout.md before they ship.
#include <cstdlib>

#include "overlay.h"
#include "overlay_options.h"

#ifndef PORT_COMMIT
#define PORT_COMMIT "local"
#endif

using namespace ov;

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

extern "C" {
void nv2a_mtl_post_reload(void);
void xa2_set_master_volume(float v);
void game_picture_set(const char *screen);   // apple/mac_main.c
extern volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
extern volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square;
extern volatile int sl_fps60_want;   // steplock.c: taken over in the menus, so a race keeps the rate it started with
}

#include "../common/engine_rows.inc"

// The game's 3D at 1x, measured in the running game (docs/settings-audit-flatout.md): the colour surface, shown 4:3.
#define GAME_BASE_W 640
#define GAME_BASE_H 480
#include "../common/scale_row.inc"

static const char *const k_screen[] = {"4:3", "16:9", "Screen"};
static const char *const k_screen_v[] = {"4:3", "fit", "screen"};
static void apply_picture(int choice, int at_start) {   // at start the host has set the shape already
  if (!at_start) game_picture_set(k_screen_v[choice]);
}

static void apply_fps60(int choice, int) { sl_fps60_want = choice; }

enum { ROW_SCALE_AT = 1 };   // Resolution Scale, after Display mode
static OverlayRow g_rows[] = {
  ROW_DISPLAY
  ROW_SCALE_SIZED("FO1",
   "Draws the game's 3D, the HUD and the menus at a multiple of the Xbox's own size (640×480): real extra detail, "
   "not a stretched picture.",
   "Each step costs more graphics power. On an M1 Pro a race held 30 fps at every step (at 8x the graphics chip works "
   "about 14 ms of each 33 ms frame); slower Macs may drop frames at high steps. Steps above the best one only "
   "smooth edges. Movies keep their own size.")
  {OV_GRAPHICS, 0, "Aspect Ratio",
   "Chooses the shape of the picture. 4:3 is the Xbox's own; 16:9 and Screen show more of the track at the sides.",
   "16:9 and Screen widen the view (the height stays as on the Xbox). In a race the HUD moves to the screen's edges; menus keep their 4:3 shape in the middle. Screen matches your display, up to 16:9.",
   "Races come out exactly as at 4:3. Wider views draw more scenery, so they cost a little speed.",
   k_screen, COUNT(k_screen), 0, 0, 0, "RECOMP_SCREEN", k_screen_v, apply_picture, 0, 0, 0, 0, 0},
  ROW_SHOW_FPS
  ROW_FPS_CORNER
  ROW_FPS_SIZE
  ROW_FXAA("FO1")
  ROW_ANISO("FO1")
  ROW_SQUARE("FO1")
  ROW_GAMMA
  ROW_BLOOM
  ROWS_LOOK
  ROW_VOLUME
  ROW_MUTE
  {OV_TWEAKS, 0, "Frame Rate",
   "Runs the game at 60 pictures a second instead of the Xbox's 30.",
   "Smoother motion in races and menus. The physics keep the Xbox's own 10 ms steps, so the cars drive the same.",
   "Changes the race a little: the game draws some random numbers once a picture, so crashes, flying debris and the "
   "other cars' race come out differently than at 30. Needs a faster Mac than 30 at the same scale. Changes in the "
   "menus; a race keeps the rate it started with.",
   k_rate, COUNT(k_rate), 0, 0, 1, "FO1_FPS60", k_01, apply_fps60, 0, 0, 0, 0, 0},
  ROW_KEYBOARD("Arrows or WASD drive; Space is the handbrake, Left Shift the nitro, Enter and Esc select and go back.")
};

static void fo1_paths(OverlayPaths *out) {
  out->game = getenv("RECOMP_GAME_DIR");
  out->saves = getenv("XDG_DATA_HOME");
}
static const OverlayGameInfo g_info = {"FlatOut", "Xbox", OV_PAD_XBOX, fo1_paths, 0};

// Default keys by pad position. The labels follow the game's own Options > Controls > Configure Controller screen,
// Layout #1 (the default), read in a run on 2026-12-17; menus use A to select and B to go back.
static const OverlayControl g_controls[] = {
  {XB_R, "Throttle", "W", nullptr},
  {XB_L, "Brake, reverse", "S", nullptr},
  {XB_A, "Handbrake; select", "Space|Return|Keypad Enter", nullptr},
  {XB_B, "Nitro; back", "Left Shift|Escape|Backspace", nullptr},
  {XB_X, "Gear down", "Q", nullptr},
  {XB_Y, "Gear up", "E", nullptr},
  {XB_BLACK, "Look back", "B", nullptr},
  {XB_WHITE, "Reset car", "R", nullptr},
  {XB_START, "Pause", "P", nullptr},
  {XB_BACK, "Camera", "C|Tab", nullptr},
  {XB_UP, "Menus", "Up", nullptr},
  {XB_DOWN, "Menus", "Down", nullptr},
  {XB_LEFT, "Steer; menus", "Left", nullptr},
  {XB_RIGHT, "Steer; menus", "Right", nullptr},
  {XB_LSTICK_X, "Steer; menus", "Right|D", "Left|A"},
  {XB_LSTICK_Y, "Menus", "Up", "Down"},
  {XB_RSTICK_X, "Not used (Layout #1)", "L", "J"},
  {XB_RSTICK_Y, "Not used (Layout #1)", "I", "K"},
};

static const char *const g_about[] = {
  "Built on xboxrecomp (sp00nz, MIT), with the sound chip of xemu (LGPL-2.1). Full credits: the README.",
  "Not affiliated with Bugbear Entertainment, Empire Interactive or Microsoft. Build " PORT_COMMIT ", macOS arm64, Metal.",
  nullptr,
};

namespace ov {
bool settings_save();
}

extern "C" {
void game_settings_flush(void) { ov::settings_save(); }

const OverlayRow *overlay_game_rows(int *count) {
  scale_row_default(&g_rows[ROW_SCALE_AT]);
  *count = COUNT(g_rows);
  return g_rows;
}
const OverlayGameInfo *overlay_game_info(void) { return &g_info; }
const OverlayControl *overlay_game_controls(int *count) { *count = COUNT(g_controls); return g_controls; }
const char *const *overlay_game_about(void) { return g_about; }
}
