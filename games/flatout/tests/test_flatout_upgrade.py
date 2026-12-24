# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Both games' upgrade from 0.1.0 and 0.1.1 (games/<id>/installer/), run by the shared installer/install_steps.sh:
step_finish (the mark and before_swap.sh, the app swap, migrate.sh).

Run: /usr/bin/python3 -IB -m unittest discover -s games/flatout/tests -p 'test_*.py'
"""
import os
import shutil
import sys
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tests"))
from test_install_steps import Base, bash, read, write  # noqa: E402

PLIST = ('<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict>'
         '<key>CFBundleShortVersionString</key><string>%s</string></dict></plist>\n')


class Upgrade(Base):
    def use(self, game, title):
        kit = os.path.join(self.t, "kit")
        write(os.path.join(kit, "games", game, "game.json"), '{"title": "%s"}' % title)
        for g in {"flatout", game}:       # make_dmg.sh ships every ready game's installer/ folder
            dst = os.path.join(kit, "games", g, "installer")
            if not os.path.isdir(dst):
                shutil.copytree(os.path.join(ROOT, "games", g, "installer"), dst)
        self.env = dict(self.env, PORT_KIT=kit, PORT_GAME=game)
        self.root = os.path.join(self.env["HOME"], "Library", "Application Support", title)
        self.ini = os.path.join(self.root, "player", "settings.ini")

    def app(self, version):
        write(os.path.join(self.env["PORT_APP"], "Contents", "Info.plist"), PLIST % version)

    def install(self, new="0.2.0"):
        """The last step of an install over the app in place."""
        write(os.path.join(self.env["PORT_WORK"], "app.new", "Contents", "Info.plist"), PLIST % new)
        rc, out = bash("step_finish", self.env)
        self.assertEqual(rc, 0, out)
        return out

    def pending(self):
        return [n for n in ("migrate.pending", "player/settings-migrate.pending")
                if os.path.exists(os.path.join(self.root, n))]

    def test_the_old_default_scale_goes_once(self):
        for game, title, prefix in (("flatout", "FlatOut", "FO1"), ("flatout2", "FlatOut 2", "FO2")):
            self.use(game, title)
            self.app("0.1.1")
            write(self.ini, "%s_SCALE=200\nRECOMP_GAMMA=modern\n" % prefix)
            out = self.install()
            self.assertEqual(read(self.ini), "RECOMP_GAMMA=modern\n", (game, out))
            self.assertEqual(self.pending(), [])
            write(self.ini, "%s_SCALE=200\n" % prefix)         # the player's own 2x from now on
            self.install()
            self.assertEqual(read(self.ini), "%s_SCALE=200\n" % prefix, game)

    def test_a_failed_change_is_done_by_the_next_install(self):
        self.use("flatout", "FlatOut")
        self.app("0.1.1")
        write(self.ini, "FO1_SCALE=200\n")
        os.mkdir(self.ini + ".migrate.tmp")                      # the change fails after the swap
        self.install()
        self.assertEqual(self.pending(), ["migrate.pending", "player/settings-migrate.pending"])
        os.rmdir(self.ini + ".migrate.tmp")
        out = self.install()
        self.assertEqual((read(self.ini), self.pending()), ("", []), out)

    def test_a_retry_leaves_the_new_games_own_file(self):
        self.use("flatout", "FlatOut")
        self.app("0.1.1")
        write(self.ini, "FO1_SCALE=200\nRECOMP_GAMMA=modern\n")
        os.mkdir(self.ini + ".migrate.tmp")
        self.install()
        os.rmdir(self.ini + ".migrate.tmp")
        write(self.ini, "FO1_SCALE=200\n")                       # written by the new game: the player's choice
        out = self.install()
        self.assertEqual((read(self.ini), self.pending()), ("FO1_SCALE=200\n", []), out)

    def test_without_a_mark_nothing_is_changed_then_or_later(self):
        """The mark cannot be written and the change would fail too: a later install must not take the file, by then
        the new game's own, for the old one."""
        self.use("flatout", "FlatOut")
        self.app("0.1.1")
        write(self.ini, "FO1_SCALE=200\n")
        mark = os.path.join(self.root, "player", "settings-migrate.pending.tmp")
        os.mkdir(mark)
        self.install()
        self.assertEqual(read(self.ini), "FO1_SCALE=200\n")
        os.rmdir(mark)
        write(self.ini, "FO1_SCALE=200\n")
        out = self.install()
        self.assertEqual(read(self.ini), "FO1_SCALE=200\n", out)


if __name__ == "__main__":
    unittest.main()
