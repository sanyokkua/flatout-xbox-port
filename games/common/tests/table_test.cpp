// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// A game's settings table (games/<id>/options.cpp, built in with OVERLAY_PREFIX "FO1" / "FO2") against the porting kit's rules (docs/settings-overlay.md): every row has its three help
// parts and real choices, labels and keys are used once, choices rise from left to right with the original first
// (row_order_problem), and the rows that change the picture default to the Xbox's look. The host functions are stubbed.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <unistd.h>

#include "core/overlay_core.h"
#include "tests/test.h"

using namespace ov;

extern "C" {
void nv2a_mtl_post_reload(void) {}
void xa2_set_master_volume(float) {}
static std::string g_picture;
void game_picture_set(const char *screen) { g_picture = screen; }
volatile int nv2a_mtl_fps_overlay, nv2a_mtl_fps_corner, nv2a_mtl_fps_size;
volatile int nv2a_vk_scale_pct, nv2a_vk_fxaa, nv2a_vk_aniso, nv2a_vk_square = 1;
volatile int sl_fps60_want = -1;
void game_settings_flush(void);   // options.cpp: the quit-time save
// the display the window is on (overlay.h), set by the test: 0 x 0 is an unknown display
static int g_disp_w = 3456, g_disp_h = 2234;
int overlay_host_display_pixels(int *w, int *h) {
  if (!g_disp_w || !g_disp_h) return 0;
  *w = g_disp_w; *h = g_disp_h;
  return 1;
}
}

static bool filled(const char *s) { return s && *s; }
static const OverlayRow *find(const char *label) {
  int n = 0;
  const OverlayRow *rows = overlay_game_rows(&n);
  for (int i = 0; i < n; i++)
    if (!std::strcmp(rows[i].label, label)) return &rows[i];
  return nullptr;
}

int main() {
  char tmpl[] = "/tmp/game_table_test_XXXXXX";
  if (!mkdtemp(tmpl)) return 2;
  setenv("HOME", tmpl, 1);
  unsetenv(OVERLAY_PREFIX "_PLAYER_DIR");                // the settings go to the throwaway HOME only
  core_load();
  core_init(0);

  int n = 0;
  const OverlayRow *rows = overlay_game_rows(&n);
  std::set<std::string> keys, labels;
  CHECK(n > 0);
  for (int i = 0; i < n; i++) {
    const OverlayRow &r = rows[i];
    if (r.visible) r.visible();                        // a dynamic row writes its real choices and help first
    CHECK(filled(r.label) && filled(r.what) && filled(r.see) && filled(r.risk));
    CHECK(labels.insert(r.label).second);
    CHECK(r.choices && r.n > 0 && r.def >= 0 && r.def < r.n);
    // the one game-changing row is 60 fps, in Tweaks and off by default
    CHECK(r.tweak == (std::strcmp(r.label, "60 fps") == 0));
    if (r.tweak) CHECK(r.section == OV_TWEAKS && r.def == 0);
    const char *why = row_order_problem(&r);
    if (why) std::fprintf(stderr, "order: %s: %s\n", r.label, why);
    CHECK(why == nullptr);
    if (r.key) {
      CHECK(r.values != nullptr);
      CHECK(keys.insert(r.key).second);
      for (int c = 0; c < r.n; c++) CHECK(filled(r.values[c]));
    }
  }
  // the Xbox's look by default: 4:3, original gamma, no effects
  const OverlayRow *pic = find("Picture");
  CHECK(pic && !std::strcmp(pic->values[pic->def], "4:3"));
  CHECK(find("Gamma") && find("Gamma")->def == 0);
  if (std::string(OVERLAY_PREFIX) == "FO2") CHECK(!find("Effects"));                 // its own bloom; ours showed nothing
  else CHECK(find("Effects") && find("Effects")->def == 0);
  // 60 fps reaches the step lock (taken over there in the menus only)
  const OverlayRow *fps = find("60 fps");
  CHECK(fps && std::string(fps->key) == std::string(OVERLAY_PREFIX) + "_FPS60");
  fps->apply(1, 0);
  CHECK(sl_fps60_want == 1);
  fps->apply(0, 0);
  CHECK(sl_fps60_want == 0);
  // Square Pixels: on by default (the renderer's own default), live
  const OverlayRow *sq = find("Square Pixels");
  CHECK(sq && sq->def == 1);
  sq->apply(0, 0);
  CHECK(nv2a_vk_square == 0);
  // Resolution Scale starts at the best step for the display the game opens on (both games: 480 lines, steps 1x 1.5x 2x
  // 2.5x 3x 4x..8x, default Picture 4:3; MacBook Pro 16" 3456x2234: 5x; a 1080p monitor: 2.5x), no higher than the
  // game's smooth cap (game.cmake GAME_SCALE_SMOOTH_MAX), at 2x when the display is unknown, and a saved choice is kept.
  {
    const int cap = GAME_SCALE_SMOOTH_MAX * 100;
    auto capped = [cap](int pct) { return std::to_string(cap > 0 && pct > cap ? cap : pct); };
    const OverlayRow *rs = find("Resolution Scale");
    CHECK(rs && rs == &rows[1]);                            // ROW_SCALE_AT in options.cpp
    CHECK(rs && std::string(rs->key) == std::string(OVERLAY_PREFIX) + "_SCALE");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(500));
    g_disp_w = 1920; g_disp_h = 1080;
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(250));
    g_disp_w = 2560; g_disp_h = 1440;
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(300));
    g_disp_w = g_disp_h = 0;
    rs = find("Resolution Scale");
    CHECK(rs && std::string(rs->values[rs->def]) == capped(200));
    if (rs && rs->visible) rs->visible();
    CHECK(rs && std::string(rs->choices[0]) == "1x  640×480  SD");   // the label names the size and the tier
    CHECK(rs && std::string(rs->choices[1]) == "1.5x  960×720  HD");
    CHECK(rs && std::string(rs->choices[5]) == "4x  2560×1920  2K");
    CHECK(rs && std::string(rs->choices[9]) == "8x  5120×3840  4K");
    CHECK(rs && std::strstr(rs->see, "The display size is unknown"));
    // the help names the game's own rate when the display wants more than the cap
    g_disp_w = 3456; g_disp_h = 2234;
    nv2a_vk_scale_pct = 800;
    if (rs && rs->visible) rs->visible();
    if (cap > 0 && cap < 500) CHECK(rs && std::strstr(rs->see, "smooth 30 fps") && !std::strstr(rs->see, "60 fps"));
    // a saved choice wins over the display's best step; with none saved the game starts at the best step
    std::string ini = settings_path();
    std::system(("mkdir -p \"" + ini.substr(0, ini.rfind('/')) + "\"").c_str());
    unsetenv(OVERLAY_PREFIX "_SCALE");
    std::remove(ini.c_str());
    core_load();
    CHECK(std::to_string(nv2a_vk_scale_pct) == capped(500));
    if (FILE *f = std::fopen(ini.c_str(), "w")) { std::fputs(OVERLAY_PREFIX "_SCALE=150\n", f); std::fclose(f); }
    unsetenv(OVERLAY_PREFIX "_SCALE");
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 1);
    CHECK(nv2a_vk_scale_pct == 150);
    // Reset all goes back to the first-run step for the default Picture (4:3), also when the game runs at another one:
    // a 1600x1200 display is 1200 lines at 4:3: 2.5x (at 16:9 it would be 900 lines: 2x).
    g_disp_w = 1600; g_disp_h = 1200;
    setenv("RECOMP_SCREEN", "fit", 1);
    menu_open();
    core().sec = OV_OTHER; core().zone = ZONE_ROWS;
    core().item = (int)items(OV_OTHER).size() - 1;
    act(ACT_ACCEPT);                                        // All settings: Reset to default
    CHECK(std::to_string(nv2a_vk_scale_pct) == capped(250));
    menu_close();
    unsetenv("RECOMP_SCREEN");
    // the labels and the help show the size drawn for the Picture shape now and Square Pixels: 1920 columns at 16:9
    // with it off, the square grid of 16:9 (853 at 1x) with it on (the default)
    setenv("RECOMP_SCREEN", "fit", 1);
    nv2a_vk_scale_pct = 300;
    nv2a_vk_square = 0;
    rs = find("Resolution Scale");
    rs->visible();
    CHECK(std::string(rs->choices[4]) == "3x  1920×1440  2K" && std::string(rs->see).rfind("3x = 1920×1440", 0) == 0);
    nv2a_vk_square = 1;
    rs->visible();
    CHECK(std::string(rs->choices[4]) == "3x  2560×1440  2K" && std::string(rs->see).rfind("3x = 2560×1440", 0) == 0);
    CHECK(std::string(rs->choices[0]) == "1x  853×480  SD");
    unsetenv("RECOMP_SCREEN");
    rs->visible();
    CHECK(std::string(rs->choices[4]) == "3x  1920×1440  2K");   // 4:3: square or not, the same grid
    // an untouched step is not stored by a quit (game_settings_flush), so it follows the next display
    g_disp_w = 3456; g_disp_h = 2234;
    std::remove(ini.c_str());
    unsetenv(OVERLAY_PREFIX "_SCALE");
    core_load();
    game_settings_flush();
    std::string text;
    if (FILE *f = std::fopen(ini.c_str(), "r")) { char b[4096]; size_t m = std::fread(b, 1, sizeof b, f); text.assign(b, m); std::fclose(f); }
    CHECK(!text.empty() && text.find(OVERLAY_PREFIX "_SCALE=") == std::string::npos);
    g_disp_w = 1280; g_disp_h = 720;                         // a 720p display: 1.5x
    unsetenv(OVERLAY_PREFIX "_SCALE");
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 1 && nv2a_vk_scale_pct == 150);
    // a step read from the file is a choice: a quit keeps it (the menu's changes and their removal: overlay_core_test)
    if (FILE *f = std::fopen(ini.c_str(), "w")) { std::fputs(OVERLAY_PREFIX "_SCALE=400\n", f); std::fclose(f); }
    unsetenv(OVERLAY_PREFIX "_SCALE");
    core_load();
    game_settings_flush();
    text.clear();
    if (FILE *f = std::fopen(ini.c_str(), "r")) { char b[4096]; size_t m = std::fread(b, 1, sizeof b, f); text.assign(b, m); std::fclose(f); }
    CHECK(nv2a_vk_scale_pct == 400 && text.find(OVERLAY_PREFIX "_SCALE=400") != std::string::npos);
    // the first step follows the saved Picture: a 1600x1200 display gives 4:3 1200 lines (2.5x), 16:9 900 lines (2x)
    g_disp_w = 1600; g_disp_h = 1200;
    unsetenv(OVERLAY_PREFIX "_SCALE"); unsetenv("RECOMP_SCREEN");
    std::remove(ini.c_str());
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 3 && std::to_string(nv2a_vk_scale_pct) == capped(250));
    if (FILE *f = std::fopen(ini.c_str(), "w")) { std::fputs("RECOMP_SCREEN=fit\n", f); std::fclose(f); }
    unsetenv(OVERLAY_PREFIX "_SCALE"); unsetenv("RECOMP_SCREEN");
    core_load();
    CHECK(row_value(find("Resolution Scale")) == 2 && nv2a_vk_scale_pct == 200 &&
          std::string(getenv(OVERLAY_PREFIX "_SCALE")) == "200");
    unsetenv(OVERLAY_PREFIX "_SCALE"); unsetenv("RECOMP_SCREEN");
    std::remove(ini.c_str());
    g_disp_w = 3456; g_disp_h = 2234;
  }
  // the Picture row reaches the host live
  pic->apply(1, 0);
  CHECK(g_picture == "fit");
  return TEST_RESULT();
}
