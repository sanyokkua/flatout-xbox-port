# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Tests of the name and kit-layout checks of tests/dmg_scan.py (the content check needs a real disc: tests/dmg_selftest.sh).
Run: python3 -IB -m unittest discover -s tests -p 'test_*.py'
"""
import contextlib
import importlib.util
import io
import json
import os
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("dmg_scan", os.path.join(HERE, "dmg_scan.py"))
scan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scan)

APP = "Game Installer.app/Contents/Resources/kit"
SHARED = ["bin/probe", "bin/install_steps.sh", "mac/xdvdfs.py", "mac/xbe_check.py", "mac/copy_disc.py",
          "lift/tools/x.py", "py/capstone/__init__.py"]
READY = ["lift/seed_functions.json", "lift/hooks.c", "lift/lift.env", "lib/link.txt", "lib/cflags.txt"]


class Scan(unittest.TestCase):
    def setUp(self):
        scan.failed = False
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.top = os.path.join(self._tmp.name, "dmg")
        os.makedirs(os.path.join(self._tmp.name, "disc"))
        self.empty_disc = scan.Disc(os.path.join(self._tmp.name, "disc"))

    def put(self, rel, text="x"):
        path = os.path.join(self.top, APP, rel) if not rel.startswith("/") else os.path.join(self.top, rel[1:])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)

    def kit(self, ready=True, files=SHARED):
        for rel in files:
            self.put(rel)
        self.put("games/g/game.json", json.dumps({"id": "g", "ready": ready}))
        if ready:
            for rel in READY:
                self.put("games/g/" + rel)

    def run_check(self, fn, *args):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            fn(list(scan.dmg_files(self.top)), *args)
        return scan.failed, out.getvalue()

    def test_a_complete_kit_passes(self):
        self.kit()
        self.assertEqual(self.run_check(scan.check_kit_layout), (False, ""))

    def test_a_ready_game_without_its_libraries_fails(self):
        self.kit()
        os.remove(os.path.join(self.top, APP, "games/g/lib/link.txt"))
        failed, out = self.run_check(scan.check_kit_layout)
        self.assertTrue(failed)
        self.assertIn("games/g/lib/link.txt", out)

    def test_a_game_that_is_not_ready_needs_only_its_game_json_but_a_kit_needs_one_ready_game(self):
        self.kit(ready=False)
        failed, out = self.run_check(scan.check_kit_layout)
        self.assertTrue(failed)
        self.assertIn("no ready game", out)

    def test_game_data_and_programs_are_refused_by_name(self):
        self.kit()
        for name in ("default.xbe", "x.bfs", "music.fsb", "intro.xmv"):
            scan.failed = False
            self.put("extra/" + name)
            failed, out = self.run_check(scan.check_names, [self.empty_disc])
            self.assertTrue(failed, name)
            self.assertIn(name, out)
            os.remove(os.path.join(self.top, APP, "extra", name))

    def test_a_clean_kit_has_no_bad_names(self):
        self.kit()
        self.assertEqual(self.run_check(scan.check_names, [self.empty_disc]), (False, ""))


if __name__ == "__main__":
    unittest.main()
