#!/usr/bin/python3 -IB
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Carries the settings of FlatOut / FlatOut 2 0.1.0 and 0.1.1 over to 0.1.2, once.

    /usr/bin/python3 -IB mac/migrate_settings.py <player folder>/player <version of the app being replaced>

The install script runs it after the new app is in place, with the old app's version ("" when there was none); it
prints LOG lines (the installer's protocol). It does nothing unless the replaced app is older than 0.1.2 and
player/settings.ini exists.

0.1.x has the same keys and values as 0.1.2, so every setting stays as it is, but one: 0.1.x wrote every row's value
as soon as the player changed any row, so its Resolution Scale value 200 (FO1_SCALE / FO2_SCALE) is the fixed 0.1.x
default 2x as often as a choice. From 0.1.2 the first-run step follows the display (capped for smooth play), so that
line is left out: the game starts at the display's best step. Any other scale the player chose is kept. The old file is
kept as settings-0.1.ini (an existing one is never replaced). Python 3.9 standard library only.
"""
import os
import sys

OLD_FILE = "settings.ini"
BACKUP = "settings-0.1.ini"
FIRST_NEW = (0, 1, 2)                       # the first version whose scale default follows the display
OLD_DEFAULTS = {"FO1_SCALE": "200", "FO2_SCALE": "200"}   # 0.1.x defaults that 0.1.2 changed


def version(text):
    """(0, 1, 1) from "0.1.1"; None when it is not a plain dotted version."""
    parts = text.strip().split(".")
    if not all(p.isascii() and p.isdigit() for p in parts):
        return None
    return tuple(int(p) for p in parts)


def migrate_lines(lines):
    """The lines of a 0.1.x settings.ini without the values that were only 0.1.x's defaults; (kept, dropped keys)."""
    kept, dropped = [], []
    for line in lines:
        s = line.strip()
        if s and s[0] not in ";#" and "=" in s:
            key, value = (p.strip() for p in s.split("=", 1))
            if OLD_DEFAULTS.get(key) == value:
                dropped.append(key)
                continue
        kept.append(line)
    return kept, dropped


def migrate(player, old_version):
    v = version(old_version) if old_version else None
    if v is None or v >= FIRST_NEW:
        return 0
    path = os.path.join(player, OLD_FILE)
    try:
        with open(path, encoding="utf-8") as f:
            text = f.read()
    except FileNotFoundError:
        return 0
    kept, dropped = migrate_lines(text.splitlines(keepends=True))
    if not dropped:
        print(f"LOG The settings of {old_version} are kept as they were.")
        return 0
    backup = os.path.join(player, BACKUP)
    if not os.path.exists(backup):
        with open(backup, "w", encoding="utf-8") as f:
            f.write(text)
    tmp = path + ".migrate.tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write("".join(kept))
    os.replace(tmp, path)
    print(f"LOG The settings of {old_version} are kept; {', '.join(dropped)} was the old default and now follows "
          f"the display (the old file is {backup}).")
    return 0


def main(argv):
    if len(argv) != 3:
        print("usage: migrate_settings.py <player folder>/player <old app version>", file=sys.stderr)
        return 2
    return migrate(argv[1], argv[2])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
