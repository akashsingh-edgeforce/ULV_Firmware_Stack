"""
Firmware flasher — thin esptool wrapper.

Two ways to flash:
  * flash_build(port, build_dir): flash a PlatformIO build output using the
    standard ESP32 Arduino layout (bootloader/partitions/boot_app0/firmware).
  * flash_merged(port, bin_path): flash a single merged image at 0x0 (the
    distributable artifact; make it with `esptool merge_bin`).

esptool is run as `python -m esptool` so it uses the same interpreter/venv.
Progress lines are streamed to an optional callback.
"""

from __future__ import annotations

import glob
import os
import subprocess
import sys
from typing import Callable, Optional

# Standard offsets for an ESP32 (esp32dev) Arduino build.
ESP32_BOOTLOADER_OFFSET = "0x1000"
ESP32_PARTITIONS_OFFSET = "0x8000"
ESP32_BOOTAPP0_OFFSET = "0xe000"
ESP32_APP_OFFSET = "0x10000"


class FlashError(RuntimeError):
    pass


class Flasher:
    def __init__(self, python_exe: Optional[str] = None) -> None:
        self.python_exe = python_exe or sys.executable

    # ── availability ──
    def esptool_available(self) -> bool:
        try:
            r = subprocess.run([self.python_exe, "-m", "esptool", "version"],
                               capture_output=True, text=True, timeout=15)
            return r.returncode == 0
        except Exception:
            return False

    # ── helpers ──
    @staticmethod
    def find_boot_app0() -> Optional[str]:
        """Locate boot_app0.bin inside the installed Arduino-ESP32 framework."""
        roots = [
            os.path.expanduser("~/.platformio/packages/framework-arduinoespressif32"),
        ]
        for root in roots:
            hits = glob.glob(os.path.join(root, "tools", "partitions", "boot_app0.bin"))
            if hits:
                return hits[0]
        return None

    def build_file_list(self, build_dir: str) -> list[tuple[str, str]]:
        """Assemble (offset, path) pairs from a PlatformIO build dir."""
        def need(name):
            p = os.path.join(build_dir, name)
            if not os.path.isfile(p):
                raise FlashError(f"missing build artifact: {p}")
            return p

        files = [
            (ESP32_BOOTLOADER_OFFSET, need("bootloader.bin")),
            (ESP32_PARTITIONS_OFFSET, need("partitions.bin")),
            (ESP32_APP_OFFSET, need("firmware.bin")),
        ]
        boot_app0 = self.find_boot_app0()
        if boot_app0:
            files.insert(2, (ESP32_BOOTAPP0_OFFSET, boot_app0))
        return files

    # ── flashing ──
    def _run(self, args: list[str], progress_cb: Optional[Callable[[str], None]]) -> None:
        cb = progress_cb or (lambda _s: None)
        cb("$ " + " ".join(args))
        proc = subprocess.Popen(args, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, bufsize=1)
        assert proc.stdout is not None
        for line in proc.stdout:
            cb(line.rstrip("\n"))
        rc = proc.wait()
        if rc != 0:
            raise FlashError(f"esptool exited with code {rc}")

    def flash_build(self, port: str, build_dir: str, chip: str = "esp32",
                    baud: int = 460800,
                    progress_cb: Optional[Callable[[str], None]] = None) -> None:
        files = self.build_file_list(build_dir)
        args = [self.python_exe, "-m", "esptool", "--chip", chip,
                "--port", port, "--baud", str(baud), "--before", "default_reset",
                "--after", "hard_reset", "write_flash", "-z"]
        for offset, path in files:
            args += [offset, path]
        self._run(args, progress_cb)

    def flash_merged(self, port: str, bin_path: str, chip: str = "esp32",
                     baud: int = 460800,
                     progress_cb: Optional[Callable[[str], None]] = None) -> None:
        if not os.path.isfile(bin_path):
            raise FlashError(f"image not found: {bin_path}")
        args = [self.python_exe, "-m", "esptool", "--chip", chip,
                "--port", port, "--baud", str(baud), "--before", "default_reset",
                "--after", "hard_reset", "write_flash", "-z", "0x0", bin_path]
        self._run(args, progress_cb)
