"""
Serial port management — detect, open/close, read/write to the ESP32.

The firmware shares the USB serial line between its debug/telemetry stream and
the config protocol, so reads must tolerate interleaved noise; the protocol
layer (configurator.py) filters for the lines it expects.

Opening deasserts DTR/RTS *before* opening so the ESP32 auto-reset circuit is
not triggered — connecting must not reboot a running rover.
"""

from __future__ import annotations

import time
from typing import Callable, Optional

try:
    import serial
    from serial.tools import list_ports
    _HAVE_PYSERIAL = True
except Exception:                       # pragma: no cover - import guard
    serial = None
    list_ports = None
    _HAVE_PYSERIAL = False


class SerialError(RuntimeError):
    pass


class SerialManager:
    def __init__(self, dry_run: bool = False) -> None:
        self.dry_run = dry_run
        self._port = None               # pyserial Serial instance
        self._portname: Optional[str] = None

    # ── discovery ──
    @staticmethod
    def have_pyserial() -> bool:
        return _HAVE_PYSERIAL

    def list_ports(self) -> list[tuple[str, str]]:
        """Return [(device, description)], likely-ESP32 ports first.

        Legacy motherboard UARTs (/dev/ttyS*) are hidden — they are never the
        ESP32 and only clutter the picker. COM* (Windows) are always kept.
        """
        if not _HAVE_PYSERIAL:
            return []
        import re
        ports = [p for p in list_ports.comports()
                 if not re.fullmatch(r"/dev/ttyS\d+", p.device)]

        def score(p):
            s = f"{p.description} {p.manufacturer or ''} {p.device}".lower()
            hints = ("cp210", "ch340", "ch910", "ftdi", "silicon", "usb",
                     "ttyusb", "ttyacm", "wch")
            return -sum(h in s for h in hints)

        ports.sort(key=score)
        return [(p.device, p.description or p.device) for p in ports]

    # ── connection ──
    @property
    def is_open(self) -> bool:
        return self.dry_run or (self._port is not None and self._port.is_open)

    @property
    def portname(self) -> Optional[str]:
        return self._portname

    def open(self, port: str, baud: int = 115200) -> None:
        self._portname = port
        if self.dry_run:
            return
        if not _HAVE_PYSERIAL:
            raise SerialError("pyserial is not installed (pip install pyserial)")
        try:
            s = serial.Serial()
            s.port = port
            s.baudrate = baud
            s.timeout = 0.2
            s.dtr = False               # do NOT reset the board on connect
            s.rts = False
            s.open()
        except Exception as e:
            raise SerialError(f"could not open {port}: {e}") from e
        self._port = s
        time.sleep(0.2)
        self._port.reset_input_buffer()

    def close(self) -> None:
        if self._port is not None:
            try:
                self._port.close()
            except Exception:
                pass
        self._port = None

    # ── io ──
    def send_line(self, text: str) -> None:
        if self.dry_run:
            return
        if not self.is_open:
            raise SerialError("port not open")
        self._port.write((text.rstrip("\r\n") + "\n").encode("ascii", "replace"))
        self._port.flush()

    def drain(self) -> None:
        if self.dry_run or not self.is_open:
            return
        self._port.reset_input_buffer()

    def read_lines_until(self, predicate: Callable[[str], bool],
                         timeout: float = 2.0) -> list[str]:
        """Collect lines until `predicate(line)` is true or timeout; returns all
        lines read (including the matching one, last)."""
        if self.dry_run or not self.is_open:
            return []
        out: list[str] = []
        deadline = time.time() + timeout
        buf = b""
        while time.time() < deadline:
            chunk = self._port.read(256)
            if chunk:
                buf += chunk
                while b"\n" in buf:
                    raw, buf = buf.split(b"\n", 1)
                    line = raw.decode("utf-8", "replace").strip()
                    if not line:
                        continue
                    out.append(line)
                    if predicate(line):
                        return out
        return out
