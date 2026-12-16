/* SPDX-License-Identifier: MIT */
/* Copyright (c) 2026 sanyokkua and contributors. MIT License (see LICENSES/MIT.txt).
 *
 * hooks.c -- FlatOut's overrides of lifted functions. engine/tools/regen.sh passes this file to the lifter: a
 * `void sub_XXXXXXXX(void)` here replaces the lifted function, `extern void sub_XXXXXXXX_gen(void);` keeps the lifted
 * body under that name so a wrapper can call it. Empty until the XDK library hooks are found (games/flatout). */
