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

static const char *const k_screen[] = {"4:3", "16:9", "Screen"};
static const char *const k_screen_v[] = {"4:3", "fit", "screen"};
static void apply_picture(int choice, int at_start) {   // at start the host has set the shape already
  if (!at_start) game_picture_set(k_screen_v[choice]);
}

static void apply_fps60(int choice, int) { sl_fps60_want = choice; }

static const OverlayRow g_rows[] = {
  ROW_DISPLAY
  ROW_SCALE("FO1")
  {OV_GRAPHICS, 0, "Picture",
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
  ROW_DETAIL("FO1")
  ROW_GAMMA
  ROW_EFFECTS
  ROW_VOLUME
  {OV_TWEAKS, 0, "60 fps",
   "Runs the game at 60 pictures a second instead of the Xbox's 30.",
   "Smoother motion in races and menus. The physics keep the Xbox's own 10 ms steps, so the cars drive the same.",
   "Changes the race a little: the game draws some random numbers once a picture, so crashes, flying debris and the "
   "other cars' race come out differently than at 30. Needs a faster Mac than 30 at the same scale. Changes in the "
   "menus; a race keeps the rate it started with.",
   k_off_on, COUNT(k_off_on), 0, 0, 1, "FO1_FPS60", k_01, apply_fps60, 0, 0, 0, 0, 0},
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
  {XB_START, "Pause", "P|Return|Keypad Enter", nullptr},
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
  "Built on xboxrecomp (sp00nz, MIT), parts of xemu (LGPL-2.1) and nfsu1-sw (antoxa2584x). Full credits: the README.",
  "Not affiliated with Bugbear Entertainment, Empire Interactive or Microsoft. Build " PORT_COMMIT ", macOS arm64, Metal.",
  nullptr,
};

namespace ov {
bool settings_save();
}

extern "C" {
void game_settings_flush(void) { ov::settings_save(); }

const OverlayRow *overlay_game_rows(int *count) { *count = COUNT(g_rows); return g_rows; }
const OverlayGameInfo *overlay_game_info(void) { return &g_info; }
const OverlayControl *overlay_game_controls(int *count) { *count = COUNT(g_controls); return g_controls; }
const char *const *overlay_game_about(void) { return g_about; }
}
