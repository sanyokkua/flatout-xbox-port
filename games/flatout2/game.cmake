# SPDX-License-Identifier: MIT
# FlatOut 2 (Xbox, USA/Europe): what engine/CMakeLists.txt builds for -DGAME=flatout2.
set(GAME_TARGET flatout2_recomp)
set(GAME_PREFIX FO2)
set(GAME_HOOKS_SRC ${GAME_DIR}/hooks.c)
set(GAME_SOURCES
    ${GAME_HOOKS_SRC}
    ${GAME_DIR}/game.c
    ${GAME_DIR}/pause.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/steplock.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/wideview.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/boot.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/common/diag.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/xdk/xdk_hooks.c
)
set(GAME_OPTIONS_SRC ${GAME_DIR}/options.cpp)
# The highest Resolution Scale step that held 30 fps in a seeded Career race (M1 Pro, docs/settings-audit-flatout2.md
# section 5: p99 at most 34 ms, no second under 28 fps): every step does, so the first-run step is the display's best one.
set(GAME_SCALE_SMOOTH_MAX 8)
set(GAME_PAD_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/common/xbox_pad.cpp)
