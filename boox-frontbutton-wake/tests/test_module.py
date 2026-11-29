"""Tests of the Magisk module: build.sh packs it; a long press of the front button wakes the device, with a wake lock
while the button is down.

The reader gets a made-up event stream through a FIFO; `input` and /sys/power are stand-ins that write into one file, in
the order of the calls. Skipped without gcc.
"""
import os
import shutil
import struct
import subprocess
import tempfile
import time
import unittest
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
BUILD = os.path.join(HERE, "..", "build.sh")
NAME = "boox-frontbutton-wake"
HOME, POWER = 158, 116
LOCKED = "boox_frontbutton 60000000000"
# a held wake lock cannot be shortened: unlocked, then taken again for a short time
RELEASED = ["boox_frontbutton", "boox_frontbutton 5000000000"]


@unittest.skipUnless(shutil.which("gcc"), "needs gcc")
class TestModule(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.built = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.built.cleanup)
        zip_path = os.path.join(cls.built.name, "module.zip")
        result = subprocess.run(["bash", BUILD, zip_path], capture_output=True, text=True, timeout=120)
        if result.returncode != 0:
            raise AssertionError(result.stderr)
        cls.module = os.path.join(cls.built.name, "module")
        with zipfile.ZipFile(zip_path) as archive:
            cls.names = archive.namelist()
            archive.extractall(cls.module)
        cls.reader = os.path.join(cls.module, NAME)
        os.chmod(cls.reader, 0o755)

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.events = os.path.join(self.tmp.name, "events")
        os.mkfifo(self.events)
        self.calls = os.path.join(self.tmp.name, "calls")
        for name in ("wake_lock", "wake_unlock"):
            os.symlink(self.calls, os.path.join(self.tmp.name, name))
        self.stub("input", "echo \"input $*\" >> %s\n" % self.calls)

    def stub(self, name, body):
        path = os.path.join(self.tmp.name, name)
        with open(path, "w") as fh:
            fh.write("#!/bin/sh\n" + body)
        os.chmod(path, 0o755)

    def read(self, path):
        try:
            with open(path) as fh:
                return fh.read().splitlines()
        except FileNotFoundError:
            return []

    def press(self, code, seconds):
        """Hold a key for `seconds`; returns the wake lock writes and the calls of `input`, in order."""
        env = dict(os.environ, PATH=self.tmp.name + os.pathsep + os.environ["PATH"], FRONTBUTTON_POWER=self.tmp.name)
        reader = subprocess.Popen([self.reader, self.events, str(HOME), "0.2"], env=env, stdout=subprocess.DEVNULL)
        self.addCleanup(reader.kill)
        with open(self.events, "wb", buffering=0) as fh:
            for value, pause in ((1, seconds), (0, 0)):
                fh.write(struct.pack("<qqHHi", 0, 0, 1, code, value) + struct.pack("<qqHHi", 0, 0, 0, 0, 0))
                time.sleep(pause)
        reader.wait(timeout=10)
        return self.read(self.calls)

    def test_a_long_press_wakes_the_device_while_the_lock_is_held(self):
        self.assertEqual(self.press(HOME, 0.6), [LOCKED, "input keyevent KEYCODE_WAKEUP"] + RELEASED)

    def test_a_short_press_wakes_nothing(self):
        self.assertEqual(self.press(HOME, 0.05), [LOCKED] + RELEASED)

    def test_another_key_is_ignored(self):
        self.assertEqual(self.press(POWER, 0.4), [])

    def test_the_zip_is_a_magisk_module(self):
        for name in ("module.prop", "service.sh", "customize.sh", NAME,
                     "META-INF/com/google/android/update-binary", "META-INF/com/google/android/updater-script"):
            self.assertIn(name, self.names)

    def test_the_boot_script_starts_the_reader_for_the_front_button(self):
        shutil.copy(os.path.join(self.module, "service.sh"), self.tmp.name)
        self.stub(NAME, "echo \"$*\" > %s\n" % self.calls)
        subprocess.run(["sh", os.path.join(self.tmp.name, "service.sh")], check=True, timeout=10)
        deadline = time.monotonic() + 5
        while not self.read(self.calls) and time.monotonic() < deadline:
            time.sleep(0.05)
        self.assertEqual(self.read(self.calls), ["qpnp_pon 158 0.4"])


if __name__ == "__main__":
    unittest.main()
