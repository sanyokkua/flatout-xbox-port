#!/usr/bin/python3 -IB
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Carries the settings of FlatOut / FlatOut 2 0.1.0 and 0.1.1 over to 0.1.2, once.

    /usr/bin/python3 -IB games/flatout/installer/migrate_settings.py [--mark] <player folder>/player <version of the app being replaced>

The game's before_swap.sh runs it with --mark before the app swap and migrate.sh without it after (with no version:
the mark holds it); it prints LOG lines (the installer's protocol). It does nothing unless player/settings.ini exists and
the replaced app is older than 0.1.2 or an earlier run left its pending mark. The swap puts the 0.1.2 app in place
before the change, so the replaced version alone would never let a failed run try again: the mark
(settings-migrate.pending: the old version and a hash of the 0.1.x file) is written before the swap and removed only
once the new file is in place. A retry changes the file only while it is still the one marked: a file the 0.1.2 game
has written since holds the player's own choices, and stays as it is. A failure exits 1 with a LOG line.

0.1.x has the same keys and values as 0.1.2, so every setting stays as it is, but one: 0.1.x wrote every row's value
as soon as the player changed any row, so its Resolution Scale value 200 (FO1_SCALE / FO2_SCALE) is the fixed 0.1.x
default 2x as often as a choice. From 0.1.2 the first-run step follows the display (capped for smooth play), so that
line is left out: the game starts at the display's best step. Any other scale the player chose is kept. The old file is
kept as settings-0.1.ini (an existing one is never replaced). Python 3.9 standard library only.
"""
import hashlib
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


def _digest(path):
    """A hash of the file's bytes (line endings included)."""
    with open(path, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest()


def _read_mark(pending):
    """(old version, hash of the marked file) from a pending mark."""
    with open(pending, encoding="utf-8") as f:
        lines = f.read().splitlines()
    return (lines[0].strip() if lines else ""), (lines[1].strip() if len(lines) > 1 else "")


def _write_mark(pending, old_version, path):
    tmp = pending + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        f.write(f"{old_version}\n{_digest(path)}\n")
    os.replace(tmp, pending)


def mark(player, old_version):
    """Before the swap: the pending mark for an upgrade from 0.1.x (the change itself runs after the swap)."""
    v = version(old_version) if old_version else None
    path = os.path.join(player, OLD_FILE)
    if v is None or v >= FIRST_NEW or not os.path.exists(path):
        return 0
    try:                                            # a fresh mark: the file as it is right before the swap
        _write_mark(os.path.join(player, PENDING), old_version, path)
    except OSError as e:
        print(f"LOG The settings of {old_version} could not be marked for the upgrade ({e.strerror or e}).")
        return 1
    return 0


def migrate(player, old_version):
    v = version(old_version) if old_version else None
    path = os.path.join(player, OLD_FILE)
    pending = os.path.join(player, PENDING)
    marked = os.path.exists(pending)                # the mark from before the swap, or from a failed run
    if (v is None or v >= FIRST_NEW) and not marked:
        return 0
    if not os.path.exists(path):
        if os.path.exists(pending):
            os.remove(pending)
        return 0
    try:
        with open(path, encoding="utf-8") as f:
            text = f.read()
        if marked:
            old_version, digest = _read_mark(pending)
            if digest != _digest(path):             # written by 0.1.2 since: the player's own file now
                os.remove(pending)
                print(f"LOG The settings were changed by this version since the last install; kept as they are.")
                return 0
        else:
            _write_mark(pending, old_version, path)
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
    if len(argv) == 4 and argv[1] == "--mark":
        return mark(argv[2], argv[3])
    if len(argv) != 3:
        print("usage: migrate_settings.py [--mark] <player folder>/player <old app version>", file=sys.stderr)
        return 2
    return migrate(argv[1], argv[2])


if __name__ == "__main__":
    sys.exit(main(sys.argv))
