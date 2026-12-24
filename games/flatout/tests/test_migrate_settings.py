# SPDX-License-Identifier: MIT
# Copyright (c) 2026 sanyokkua and contributors
"""Tests of games/flatout/installer/migrate_settings.py: 0.1.x settings carried over to 0.1.2 (only the old default scale left out).

Run: /usr/bin/python3 -IB -m unittest discover -s games/flatout/tests -p 'test_*.py'
"""
import os
import subprocess
import sys
import tempfile
import unittest

SCRIPT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "installer", "migrate_settings.py")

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


    def test_a_retry_leaves_a_file_written_since(self):
        """The 0.1.2 game ran between the failed try and the next install and wrote its own file: a 2x in it may be
        the player's choice now, so it stays, and the mark goes."""
        self.write(OLD_FO1)
        os.mkdir(self.ini + ".migrate.tmp")
        self.assertEqual(run(self.player, "0.1.1")[0], 1)
        os.rmdir(self.ini + ".migrate.tmp")
        self.write("; FlatOut\nFO1_SCALE=200\n")             # as 0.1.2 writes it: only the choices
        rc, out = run(self.player, "0.1.2")
        self.assertEqual(rc, 0)
        self.assertTrue(out and "kept as they are" in out[0], out)
        self.assertEqual(self.read(), "; FlatOut\nFO1_SCALE=200\n")
        self.assertFalse(os.path.exists(os.path.join(self.player, "settings-migrate.pending")))

    def test_the_mark_from_before_the_swap_is_the_one_compared(self):
        """A file changed between the mark and the change (a 0.1.2 save, or only its line endings) is kept."""
        self.write(OLD_FO1)
        subprocess.run([sys.executable, "-IB", SCRIPT, "--mark", self.player, "0.1.1"], check=True)
        self.write(OLD_FO1.replace("\n", "\r\n"))
        rc, out = run(self.player, "0.1.1")
        self.assertEqual(rc, 0)
        self.assertEqual(self.read_bytes(), OLD_FO1.replace("\n", "\r\n").encode())
        self.assertFalse(os.path.exists(os.path.join(self.player, "settings-migrate.pending")))

    def read_bytes(self):
        with open(self.ini, "rb") as f:
            return f.read()

    def test_mark_before_the_swap(self):
        self.write(OLD_FO1)
        r = subprocess.run([sys.executable, "-IB", SCRIPT, "--mark", self.player, "0.1.1"], capture_output=True, text=True)
        self.assertEqual((r.returncode, r.stdout), (0, ""))
        self.assertEqual(self.read(), OLD_FO1)                   # nothing changed yet
        self.assertTrue(os.path.exists(os.path.join(self.player, "settings-migrate.pending")))
        rc, _ = run(self.player, "0.1.2")                       # the change never ran after the swap
        self.assertEqual(rc, 0)
        self.assertEqual(self.read(), OLD_FO1.replace("FO1_SCALE=200\n", ""))
        for v in ("0.1.2", ""):                                  # nothing is marked for a version that needs nothing
            r = subprocess.run([sys.executable, "-IB", SCRIPT, "--mark", self.player, v], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0)
        self.assertEqual(sorted(os.listdir(self.player)), ["settings-0.1.ini", "settings.ini"])

    def test_a_failed_write_after_the_backup_is_retried_next_time(self):
        """The upgrade's gate is the replaced app's version, and the swap has put 0.1.2 in place before the
        migration runs: a failure must leave a pending mark, so the next install (old version now 0.1.2) does it,
        and then once only."""
        self.write(OLD_FO1)
        os.mkdir(self.ini + ".migrate.tmp")         # the new file cannot be written
        rc, out = run(self.player, "0.1.1")
        self.assertEqual(rc, 1)
        self.assertTrue(out and out[0].startswith("LOG The settings of 0.1.1 could not be changed"), out)
        self.assertEqual(self.read(), OLD_FO1)
        self.assertEqual(self.read("settings-0.1.ini"), OLD_FO1)
        os.rmdir(self.ini + ".migrate.tmp")
        rc, out = run(self.player, "0.1.2")         # the next install replaces the 0.1.2 app the failed one put in
        self.assertEqual(rc, 0)
        self.assertEqual(len(out), 1, out)
        self.assertTrue(out[0].startswith("LOG The settings of 0.1.1 are kept; FO1_SCALE"), out)
        self.assertEqual(self.read(), OLD_FO1.replace("FO1_SCALE=200\n", ""))
        self.assertEqual(self.read("settings-0.1.ini"), OLD_FO1)
        self.assertEqual(sorted(os.listdir(self.player)), ["settings-0.1.ini", "settings.ini"])   # no mark left
        self.write(OLD_FO1)
        self.assertEqual(run(self.player, "0.1.2"), (0, []))  # and then once only: a 0.1.2 player's own 2x stays
        self.assertEqual(self.read(), OLD_FO1)

    def test_a_failed_read_is_logged(self):
        self.write(OLD_FO1)
        os.chmod(self.ini, 0)
        self.addCleanup(os.chmod, self.ini, 0o644)
        rc, out = run(self.player, "0.1.0")
        self.assertEqual(rc, 1, out)
        self.assertTrue(out and out[0].startswith("LOG "), out)


if __name__ == "__main__":
    unittest.main()
