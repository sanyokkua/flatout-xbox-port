#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
# FlatOut's and FlatOut 2's upgrade from 0.1.0 and 0.1.1, run by the shared install script after the app swap
# (installer/install_steps.sh migrate_old_layout; it ships as kit/games/<id>/installer/migrate.sh):
#   bash migrate.sh <version of the app it replaced>     PLAYER_ROOT set
# The version is not used: only the mark that before_swap.sh wrote says the file is an old one (it holds the version and
# the file's hash). A retry is run with the first install's version, and without that mark it would take the new game's
# own file for the old one.
# Saves and folders are the same in every version; only one old settings default is left out (migrate_settings.py).
# Prints LOG lines; exit 1 when the change failed (the next install tries again).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
root="${PLAYER_ROOT:-}"
[ -n "$root" ] || { echo "LOG The player folder is unknown; the earlier settings were not looked at."; exit 0; }
[ -d "$root/player" ] || exit 0
exec /usr/bin/python3 -IB "$HERE/migrate_settings.py" "$root/player" ""
