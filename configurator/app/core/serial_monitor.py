"""
SerialMonitor — passive reader that streams the firmware's serial output (boot
banner, [WARN]/status lines, $ODM/$STS) to a UI pane.

Shares the one serial port with the protocol layer: it only reads via
SerialManager.monitor_read(), which yields the port while a command runs (the
command wraps itself in serial.exclusive()). So the monitor auto-pauses during
Read/Write/etc. and resumes afterwards. A manual pause flag is also supported.
"""

from __future__ import annotations

import threading
import time
from typing import Callable

from .serial_manager import SerialManager

_MAX_BUF = 8192


class SerialMonitor:
    def __init__(self, serial: SerialManager, on_line: Callable[[str], None]) -> None:
        self.serial = serial
        self.on_line = on_line
        self._running = False
        self._paused = False
        self._thread: threading.Thread | None = None
        self._buf = b""

    def start(self) -> None:
        if self._running:
            return
        self._running = True
        self._buf = b""
        self._thread = threading.Thread(target=self._loop, daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._running = False

    def set_paused(self, paused: bool) -> None:
        self._paused = paused

    def _loop(self) -> None:
        while self._running:
            if self._paused or self.serial.dry_run or not self.serial.is_open:
                time.sleep(0.05)
                continue
            data = self.serial.monitor_read()
            if not data:
                time.sleep(0.01)
                continue
            self._buf += data
            if len(self._buf) > _MAX_BUF:           # drop runaway partial line
                self._buf = self._buf[-_MAX_BUF:]
            while b"\n" in self._buf:
                raw, self._buf = self._buf.split(b"\n", 1)
                line = raw.decode("utf-8", "replace").rstrip("\r")
                if line and self._running and not self._paused:
                    self.on_line(line)
