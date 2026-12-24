#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
# FlatOut's and FlatOut 2's step before the app swap (installer/install_steps.sh mark_migration; it ships as
# kit/games/<id>/installer/before_swap.sh):   bash before_swap.sh <marked version>     PLAYER_ROOT, PORT_APP set
# Marks player/settings.ini for migrate_settings.py. The mark needs the version of the app that is installed now, not
# the one an earlier failed run marked: once the new app is in place, its settings are the player's own.
# A mark that cannot be written is only logged (the settings then stay as they are).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
root="${PLAYER_ROOT:-}"
[ -n "$root" ] && [ -d "$root/player" ] || exit 0
old="$(/usr/bin/plutil -extract CFBundleShortVersionString raw -o - "$PORT_APP/Contents/Info.plist" 2>/dev/null)" || old=""
/usr/bin/python3 -IB "$HERE/migrate_settings.py" --mark "$root/player" "$old" || true
exit 0
