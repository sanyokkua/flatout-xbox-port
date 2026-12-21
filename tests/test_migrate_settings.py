# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Tests of mac/migrate_settings.py: 0.1.x settings carried over to 0.1.2 (only the old default scale left out).

Run: /usr/bin/python3 -IB -m unittest discover -s tests -p 'test_*.py'
"""
import os
import subprocess
import sys
import tempfile
import unittest

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "mac", "migrate_settings.py")

# a settings.ini as FlatOut 0.1.1 wrote it after the player turned the volume down (every row is written)
OLD_FO1 = ("; FlatOut\nRECOMP_FULLSCREEN=1\nFO1_SCALE=200\nRECOMP_SCREEN=4:3\nRECOMP_FPS_COUNTER=0\nFO1_FXAA=1\n"
           "RECOMP_VOLUME=60\nFO1_FPS60=0\nkey.A=Space|Return|Keypad Enter\n")


def run(player, old_version):
    r = subprocess.run([sys.executable, "-IB", SCRIPT, player, old_version], capture_output=True, text=True)
    return r.returncode, r.stdout.splitlines()


class Migrate(unittest.TestCase):
    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.player = self._tmp.name
        self.ini = os.path.join(self.player, "settings.ini")

    def write(self, text, name="settings.ini"):
        with open(os.path.join(self.player, name), "w") as f:
            f.write(text)

    def read(self, name="settings.ini"):
        with open(os.path.join(self.player, name)) as f:
            return f.read()

    def test_old_default_scale_goes_everything_else_stays(self):
        self.write(OLD_FO1)
        rc, out = run(self.player, "0.1.1")
        self.assertEqual(rc, 0)
        self.assertTrue(out and all(l.startswith("LOG ") for l in out), out)
        self.assertEqual(self.read(), OLD_FO1.replace("FO1_SCALE=200\n", ""))
        self.assertEqual(self.read("settings-0.1.ini"), OLD_FO1)

    def test_a_chosen_scale_is_kept(self):
        text = OLD_FO1.replace("FO1_SCALE=200", "FO1_SCALE=400")
        self.write(text)
        rc, _ = run(self.player, "0.1.0")
        self.assertEqual(rc, 0)
        self.assertEqual(self.read(), text)
        self.assertFalse(os.path.exists(os.path.join(self.player, "settings-0.1.ini")))

    def test_flatout2_key(self):
        self.write("; FlatOut 2\nFO2_SCALE=200\nRECOMP_GAMMA=modern\n")
        self.assertEqual(run(self.player, "0.1.1")[0], 0)
        self.assertEqual(self.read(), "; FlatOut 2\nRECOMP_GAMMA=modern\n")

    def test_nothing_for_a_new_or_unknown_version_or_no_old_app(self):
        for v in ("0.1.2", "0.2.0", "1.0", "", "dev", "0.1.-2", "0.1.0_1", "0..1"):
            self.write(OLD_FO1)
            rc, out = run(self.player, v)
            self.assertEqual((rc, out), (0, []), v)
            self.assertEqual(self.read(), OLD_FO1, v)

    def test_no_settings_file(self):
        self.assertEqual(run(self.player, "0.1.1"), (0, []))
        self.assertEqual(os.listdir(self.player), [])

    def test_an_existing_backup_is_never_replaced(self):
        self.write("older", "settings-0.1.ini")
        self.write(OLD_FO1)
        self.assertEqual(run(self.player, "0.1.1")[0], 0)
        self.assertEqual(self.read("settings-0.1.ini"), "older")
        self.assertNotIn("FO1_SCALE", self.read())


if __name__ == "__main__":
    unittest.main()
