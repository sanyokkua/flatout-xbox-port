#!/usr/bin/python3 -IB
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Carries the settings of FlatOut / FlatOut 2 0.1.0 and 0.1.1 over to 0.1.2, once.

    /usr/bin/python3 -IB mac/migrate_settings.py <player folder>/player <version of the app being replaced>

The install script runs it after the new app is in place, with the old app's version ("" when there was none); it
prints LOG lines (the installer's protocol). It does nothing unless player/settings.ini exists and the replaced app is
older than 0.1.2 or an earlier run left its pending mark: the swap has put the 0.1.2 app in place before this runs, so
the replaced version alone would never let a failed run try again. The mark (settings-migrate.pending) is written
first and removed only once the new file is in place; a failure exits 1 with a LOG line.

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
PENDING = "settings-migrate.pending"        # written before the change, removed after it: a failed run is retried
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
    path = os.path.join(player, OLD_FILE)
    pending = os.path.join(player, PENDING)
    if (v is None or v >= FIRST_NEW) and not os.path.exists(pending):
        return 0
    if not os.path.exists(path):
        if os.path.exists(pending):
            os.remove(pending)
        return 0
    try:
        if v is None or v >= FIRST_NEW:            # a retry: the version the first try replaced
            with open(pending, encoding="utf-8") as f:
                old_version = f.read().strip()
        else:
            with open(pending, "w", encoding="utf-8") as f:
                f.write(f"{old_version}\n")
        with open(path, encoding="utf-8") as f:
            text = f.read()
        kept, dropped = migrate_lines(text.splitlines(keepends=True))
        backup = os.path.join(player, BACKUP)
        if dropped:
            if not os.path.exists(backup):
                with open(backup, "w", encoding="utf-8") as f:
                    f.write(text)
            tmp = path + ".migrate.tmp"
            with open(tmp, "w", encoding="utf-8") as f:
                f.write("".join(kept))
            os.replace(tmp, path)
        os.remove(pending)
    except OSError as e:
        print(f"LOG The settings of {old_version or 'the earlier version'} could not be changed ({e.strerror or e});"
              f" the next install tries again.")
        return 1
    if not dropped:
        print(f"LOG The settings of {old_version or 'the earlier version'} are kept as they were.")
    else:
        print(f"LOG The settings of {old_version or 'the earlier version'} are kept; {', '.join(dropped)} was the old"
              f" default and now follows the display (the old file is {BACKUP}).")
    return 0


def main(argv):
    if len(argv) != 3:
        print("usage: migrate_settings.py <player folder>/player <old app version>", file=sys.stderr)
        return 2
    return migrate(argv[1], argv[2])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
