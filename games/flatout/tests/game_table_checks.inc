// SPDX-License-Identifier: MIT
// Copyright (c) 2026 sanyokkua and contributors
//
// FlatOut and FlatOut 2 (included by games/flatout2/tests too): their part of games/common/tests/table_test.cpp.

// Aspect Ratio defaults to 4:3, the Xbox's own picture; the wide shapes are this port's Hor+ (docs/PORTING-flatout.md).
static const char *const kPictureDefault = "4:3";

static void game_table_checks(const OverlayRow *rows) {
  // the one game-changing row is Frame Rate, in Tweaks and off by default
  int n = 0;
  overlay_game_rows(&n);
  for (int i = 0; i < n; i++) CHECK(rows[i].tweak == (std::strcmp(rows[i].label, "Frame Rate") == 0));
  CHECK(find("Aspect Ratio") && find("Frame Rate") && find("Square Pixels"));
  // FlatOut 2 draws its own bloom; our Bloom row showed nothing there
  if (std::string(OVERLAY_PREFIX) == "FO2") CHECK(!find("Bloom"));
  else CHECK(find("Bloom"));
  // No key drives two buttons (Enter on A and Start selected and paused at once). The D-pad and the left stick share
  // the arrows.
  {
    int nc = 0;
    const OverlayControl *controls = overlay_game_controls(&nc);
    std::set<std::string> used;
    CHECK(nc > 0);
    for (int i = 0; i < nc; i++) {
      const OverlayControl &c = controls[i];
      if (c.console_control == XB_LSTICK_X || c.console_control == XB_LSTICK_Y) continue;
      std::string all = c.default_key;
      for (size_t at = 0, end; at <= all.size(); at = end + 1) {
        end = all.find('|', at);
        if (end == std::string::npos) end = all.size();
        CHECK(used.insert(all.substr(at, end - at)).second);
      }
      const bool enter = std::string(c.default_key).find("Return") != std::string::npos;
      CHECK(enter == (c.console_control == XB_A));    // Enter is A's, not Start's
    }
  }
  // Resolution Scale starts at the best step for the display the game opens on (both games: 480 lines, steps 1x 1.5x 2x
  // 2.5x 3x 4x..8x, default Aspect Ratio 4:3; MacBook Pro 16" 3456x2234: 5x; a 1080p monitor: 2.5x), no higher than the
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
}
