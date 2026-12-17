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
extern volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso;
}

static const char *const k_off_on[] = {"Off", "On"};
static const char *const k_01[] = {"0", "1"};

// ---- Graphics ----
static const char *const k_display[] = {"Window", "Full Screen"};
static void apply_display(int choice, int at_start) {
  if (!at_start) overlay_request(choice ? OVERLAY_REQ_FULLSCREEN_ON : OVERLAY_REQ_FULLSCREEN_OFF, "");
}

static const char *const k_scale[] = {"1x", "1.5x", "2x", "2.5x", "3x", "4x", "5x", "6x", "7x", "8x"};
static const char *const k_scale_v[] = {"100", "150", "200", "250", "300", "400", "500", "600", "700", "800"};
static void apply_scale(int choice, int) { nv2a_vk_scale_pct = std::atoi(k_scale_v[choice]); }

static const char *const k_screen[] = {"4:3", "16:9", "Screen"};
static const char *const k_screen_v[] = {"4:3", "fit", "screen"};
static void apply_picture(int choice, int at_start) {   // at start the host has set the shape already
  if (!at_start) game_picture_set(k_screen_v[choice]);
}

static void apply_fps_counter(int choice, int) { nv2a_mtl_fps_overlay = choice; }
static const char *const k_fps_corner[] = {"Top left", "Top right", "Bottom left", "Bottom right"};
static const char *const k_fps_corner_v[] = {"top_left", "top_right", "bottom_left", "bottom_right"};
static void apply_fps_corner(int choice, int) { nv2a_mtl_fps_corner = choice; }
static const char *const k_fps_size[] = {"Small", "Medium", "Large"};
static const char *const k_fps_size_v[] = {"small", "medium", "large"};
static void apply_fps_size(int choice, int) { nv2a_mtl_fps_size = choice; }

static void apply_fxaa(int choice, int) { nv2a_vk_fxaa = choice; }
static const char *const k_aniso[] = {"Off", "2x", "4x", "8x", "16x"};
static const char *const k_aniso_v[] = {"1", "2", "4", "8", "16"};
static void apply_aniso(int choice, int) { nv2a_vk_aniso = std::atoi(k_aniso_v[choice]); }

// No Detail Distance row yet: scaling the game's object cull (hooks.c, sub_00119B00) by 4 changed no pixel at four
// fixed race steps on Bay Amateur Run (docs/settings-audit.md); a row that changes nothing visible does not ship.

static const char *const k_gamma[] = {"Original", "Modern", "Warm"};
static const char *const k_gamma_v[] = {"original", "modern", "warm"};
static void apply_gamma(int, int at_start) {          // the core has already set RECOMP_GAMMA
  if (!at_start) nv2a_mtl_post_reload();
}

static const char *const k_fx[] = {"Off", "Bloom", "Bloom + AO"};
static const char *const k_fx_v[] = {"off", "bloom", "ssao"};
static void apply_fx(int choice, int at_start) {
  // RECOMP_AO and RECOMP_BLOOM are what the renderer reads. At start a value set by hand wins; on a change always.
  setenv("RECOMP_AO", choice == 2 ? "1" : "0", !at_start);
  setenv("RECOMP_BLOOM", choice == 0 ? "0" : "0.35", !at_start);
  if (!at_start) nv2a_mtl_post_reload();
}

// ---- Sound ----
static const char *const k_pct[] = {"0%", "10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%"};
static const char *const k_pct_v[] = {"0", "10", "20", "30", "40", "50", "60", "70", "80", "90", "100"};
static void apply_volume(int choice, int) { xa2_set_master_volume((float)choice / 10.0f); }

// ---- Controls ----
static const char *const k_kbd[] = {"Off", "Without a controller", "Always"};
static const char *const k_kbd_v[] = {"0", "1", "2"};
static void apply_keyboard(int choice, int) {
  static const int mode[] = {KEYS_OFF, KEYS_NO_PAD, KEYS_ALWAYS};
  overlay_set_keys_mode(mode[choice]);
}

static const OverlayRow g_rows[] = {
  {OV_GRAPHICS, "Display", "Display mode",
   "Shows the game in a window or on the whole screen.", "Full Screen covers the whole display.",
   "None. F11 also switches, for this run only.",
   k_display, COUNT(k_display), 1, 0, 0, "RECOMP_FULLSCREEN", k_01, apply_display, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Resolution Scale",
   "Draws the game with more dots than the Xbox did.", "A sharper picture in races and menus. Movies stay as they were.",
   "Bigger scales need a faster Mac and more graphics memory. If the Mac cannot keep up, the game runs slower.",
   k_scale, COUNT(k_scale), 2, 0, 0, "FO1_SCALE", k_scale_v, apply_scale, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Picture",
   "Chooses the shape of the picture. 4:3 is the Xbox's own; 16:9 and Screen show more of the track at the sides.",
   "16:9 and Screen widen the view (the height stays as on the Xbox); the HUD and menus keep their 4:3 shape in the middle. Screen matches your display, up to 16:9.",
   "Experimental. Wider views draw more scenery, so they cost a little speed.",
   k_screen, COUNT(k_screen), 0, 0, 0, "RECOMP_SCREEN", k_screen_v, apply_picture, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Show FPS",
   "Shows two numbers in a corner: frames shown each second, and the slowest frame of that second in milliseconds.",
   "Small numbers with a thin dark outline, no box.",
   "None. Cmd+Option+F also switches it.",
   k_off_on, COUNT(k_off_on), 0, 0, 0, "RECOMP_FPS_COUNTER", k_01, apply_fps_counter, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "FPS Corner",
   "Chooses the corner of the screen where the two numbers are drawn.",
   "The numbers move to the top or bottom, left or right corner of the screen.",
   "None. It only matters while Show FPS is On.",
   k_fps_corner, COUNT(k_fps_corner), 0, 0, 0, "RECOMP_FPS_CORNER", k_fps_corner_v, apply_fps_corner, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "FPS Size",
   "Chooses how big the two numbers are.", "Small is the least in the way. Large is easy to read from a distance.",
   "None. It only matters while Show FPS is On.",
   k_fps_size, COUNT(k_fps_size), 1, 0, 0, "RECOMP_FPS_SIZE", k_fps_size_v, apply_fps_size, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, "Quality", "Anti-Aliasing",
   "Smooths the jagged edges of the picture.", "Cleaner edges on cars, scenery and menus.",
   "A little slower on older Macs.",
   k_off_on, COUNT(k_off_on), 1, 0, 0, "FO1_FXAA", k_01, apply_fxaa, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Anisotropic Filtering",
   "Keeps roads and walls sharp when you see them at a slant.", "Clearer track surfaces far ahead.",
   "16x costs a little speed on older Macs.",
   k_aniso, COUNT(k_aniso), 4, 0, 0, "FO1_ANISO", k_aniso_v, apply_aniso, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, "Look", "Gamma",
   "Changes how bright the whole picture is.", "Original is the Xbox's look. Modern is brighter. Warm is yellower and darker.",
   "Movies and menus change too.",
   k_gamma, COUNT(k_gamma), 0, 0, 0, "RECOMP_GAMMA", k_gamma_v, apply_gamma, 0, 0, 0, 0, 0},
  {OV_GRAPHICS, 0, "Effects",
   "Adds a glow to bright lights, and optionally soft shadows in corners and under objects.",
   "Races look softer and deeper. The 2D menus and movies do not change.",
   "Bloom + AO costs the most speed, mostly at big scales.",
   k_fx, COUNT(k_fx), 0, 0, 0, "RECOMP_EFFECTS", k_fx_v, apply_fx, 0, 0, 0, 0, 0},
  {OV_SOUND, 0, "Master Volume",
   "Sets how loud the whole game is.", "Music, engines and effects all change together.",
   "None. The game's own volume options still work on top.",
   k_pct, COUNT(k_pct), 10, 0, 0, "RECOMP_VOLUME", k_pct_v, apply_volume, 0, 0, 0, 0, 0},
  {OV_CONTROLS, 0, "Keyboard as Controller",
   "Lets the keyboard play the game like a controller.", "Arrows or WASD drive; Space is the handbrake, Left Shift the nitro, Enter and Esc select and go back.",
   "Always keeps it on next to a controller, as a second controller.",
   k_kbd, COUNT(k_kbd), 1, 0, 0, "RECOMP_KEYBOARD", k_kbd_v, apply_keyboard, 0, 0, 0, 0, 0},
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
