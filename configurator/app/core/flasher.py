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
    # 115200 is slow but reliable on the flaky CP210x auto-reset boards we use;
    # faster rates (e.g. 460800) often drop the connection right after the baud
    # switch ("No serial data received"). Default to the reliable rate and retry.
    DEFAULT_BAUD = 115200
    MAX_ATTEMPTS = 3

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

    def _run_with_retry(self, build_args: "Callable[[int], list[str]]", baud: int,
                        progress_cb: Optional[Callable[[str], None]]) -> None:
        """Run an esptool command, retrying on failure (and falling back to the
        reliable 115200 baud if a faster rate was requested)."""
        cb = progress_cb or (lambda _s: None)
        # Attempt order: the requested baud first, then 115200 as a safe fallback;
        # pad with repeats so a transient drop gets at least MAX_ATTEMPTS tries.
        order: list[int] = []
        for b in (baud, self.DEFAULT_BAUD):
            if b not in order:
                order.append(b)
        while len(order) < self.MAX_ATTEMPTS:
            order.append(self.DEFAULT_BAUD)

        last_err: Optional[Exception] = None
        for i, b in enumerate(order, 1):
            try:
                if i > 1:
                    cb(f"[retry {i}/{len(order)}] flashing at {b} baud …")
                self._run(build_args(b), progress_cb)
                return
            except FlashError as e:
                last_err = e
                cb(f"[warn] attempt {i} failed at {b} baud: {e}")
        raise FlashError(f"flash failed after {len(order)} attempts: {last_err}")

    def flash_build(self, port: str, build_dir: str, chip: str = "esp32",
                    baud: int = DEFAULT_BAUD,
                    progress_cb: Optional[Callable[[str], None]] = None) -> None:
        files = self.build_file_list(build_dir)

        def build_args(b: int) -> list[str]:
            args = [self.python_exe, "-m", "esptool", "--chip", chip,
                    "--port", port, "--baud", str(b), "--before", "default_reset",
                    "--after", "hard_reset", "write_flash", "-z"]
            for offset, path in files:
                args += [offset, path]
            return args

        self._run_with_retry(build_args, baud, progress_cb)

    def flash_merged(self, port: str, bin_path: str, chip: str = "esp32",
                     baud: int = DEFAULT_BAUD,
                     progress_cb: Optional[Callable[[str], None]] = None) -> None:
        if not os.path.isfile(bin_path):
            raise FlashError(f"image not found: {bin_path}")

        def build_args(b: int) -> list[str]:
            return [self.python_exe, "-m", "esptool", "--chip", chip,
                    "--port", port, "--baud", str(b), "--before", "default_reset",
                    "--after", "hard_reset", "write_flash", "-z", "0x0", bin_path]

        self._run_with_retry(build_args, baud, progress_cb)
