"""
Configurator protocol driver — speaks the config_store line protocol to the
firmware (see ../../docs/SERIAL_PROTOCOL.md):

    PING -> PONG
    GET <key>        -> VAL <key> <value>
    SET <key> <val>  -> OK <key> <value>   (persists immediately)
    SAVE             -> SAVED
    DUMP             -> "<key> <value>" ... END
    REBOOT           -> REBOOTING

The USB line also carries the firmware's debug/telemetry stream, so every reply
is found by scanning for the expected token and ignoring other lines.
"""

from __future__ import annotations

import random
from typing import Callable, Optional

from .serial_manager import SerialManager
from . import parameters as P


class ProtocolError(RuntimeError):
    pass


class Configurator:
    def __init__(self, serial: SerialManager,
                 log: Optional[Callable[[str], None]] = None) -> None:
        self.serial = serial
        self._log = log or (lambda _s: None)
        # Every exchange runs under serial.exclusive(), which also pauses the
        # passive serial monitor for the duration.

    def _say(self, msg: str) -> None:
        self._log(msg)

    # ── primitives (each exchange is atomic on the wire) ──
    def ping(self, timeout: float = 1.0, attempts: int = 3) -> bool:
        if self.serial.dry_run:
            self._say("[dry-run] PING -> PONG")
            return True
        for _ in range(max(1, attempts)):
            with self.serial.exclusive():
                self.serial.drain()
                self.serial.send_line("PING")
                lines = self.serial.read_lines_until(lambda l: l == "PONG", timeout)
            if any(l == "PONG" for l in lines):
                return True
        return False

    def get(self, key: str, timeout: float = 1.5) -> Optional[str]:
        if self.serial.dry_run:
            d = P.BY_KEY.get(key)
            return str(d.default) if d else None
        prefix = f"VAL {key} "
        with self.serial.exclusive():
            self.serial.drain()
            self.serial.send_line(f"GET {key}")
            lines = self.serial.read_lines_until(lambda l: l.startswith(prefix), timeout)
        for l in lines:
            if l.startswith(prefix):
                return l[len(prefix):].strip()
            if l.startswith("ERR"):
                raise ProtocolError(l)
        return None

    def set(self, key: str, value, timeout: float = 1.5) -> bool:
        wire = P.BY_KEY[key].to_wire(value) if key in P.BY_KEY else str(value)
        if self.serial.dry_run:
            self._say(f"[dry-run] SET {key} {wire}")
            return True
        prefix = f"OK {key}"
        with self.serial.exclusive():
            self.serial.drain()
            self.serial.send_line(f"SET {key} {wire}")
            lines = self.serial.read_lines_until(
                lambda l: l.startswith(prefix) or l.startswith("ERR"), timeout)
        for l in lines:
            if l.startswith("ERR"):
                raise ProtocolError(f"SET {key}: {l}")
            if l.startswith(prefix):
                return True
        return False

    def save(self, timeout: float = 1.5) -> bool:
        if self.serial.dry_run:
            self._say("[dry-run] SAVE -> SAVED")
            return True
        with self.serial.exclusive():
            self.serial.drain()
            self.serial.send_line("SAVE")
            lines = self.serial.read_lines_until(lambda l: l == "SAVED", timeout)
        return any(l == "SAVED" for l in lines)

    def reboot(self) -> None:
        if self.serial.dry_run:
            self._say("[dry-run] REBOOT")
            return
        with self.serial.exclusive():
            self.serial.send_line("REBOOT")
            self.serial.read_lines_until(lambda l: l.startswith("REBOOT"), 1.0)

    def read_raw(self, timeout: float = 0.6) -> Optional[tuple[list[int], bool]]:
        """One-shot RAW snapshot → (channel values[1..16], link_up). None if no reply."""
        if self.serial.dry_run:
            base = [992] * 16
            base[2] = random.randint(174, 1811)    # wiggle CH3 so the UI shows life
            return base, True
        with self.serial.exclusive():
            self.serial.drain()
            self.serial.send_line("RAW")
            lines = self.serial.read_lines_until(lambda l: l.startswith("RAW "), timeout)
        for l in lines:
            if l.startswith("RAW "):
                parts = l.split()
                if len(parts) >= 18:               # "RAW" + 16 ch + link
                    try:
                        chans = [int(x) for x in parts[1:17]]
                        link = parts[17] not in ("0", "false", "False")
                        return chans, link
                    except ValueError:
                        return None
        return None

    def dump(self, timeout: float = 3.0) -> dict[str, str]:
        """Read every stored key/value. Returns {key: value_text}."""
        if self.serial.dry_run:
            return {k: str(v) for k, v in P.defaults().items()}
        with self.serial.exclusive():
            self.serial.drain()
            self.serial.send_line("DUMP")
            lines = self.serial.read_lines_until(lambda l: l == "END", timeout)
        result: dict[str, str] = {}
        for l in lines:
            if l == "END":
                break
            parts = l.split()
            # Accept only "<known_key> <value>" lines; skip debug/telemetry noise.
            if len(parts) == 2 and parts[0] in P.BY_KEY:
                result[parts[0]] = parts[1]
        return result

    # ── high-level ──
    def read_all(self, timeout: float = 3.0) -> dict[str, float | int]:
        """DUMP and coerce to typed values keyed by param key."""
        raw = self.dump(timeout)
        out: dict[str, float | int] = {}
        for key, txt in raw.items():
            p = P.BY_KEY.get(key)
            if p is None:
                continue
            try:
                out[key] = p.from_wire(txt)
            except ValueError:
                pass
        return out

    def push_all(self, values: dict[str, float | int],
                 only_changed_from: Optional[dict] = None) -> tuple[int, int]:
        """SET each value (optionally only those differing from a baseline),
        then SAVE. Returns (written, failed)."""
        written = failed = 0
        reboot_needed = False
        for key, val in values.items():
            if key not in P.BY_KEY:
                continue
            if only_changed_from is not None and key in only_changed_from:
                if P.BY_KEY[key].coerce(val) == P.BY_KEY[key].coerce(only_changed_from[key]):
                    continue
            try:
                if self.set(key, val):
                    written += 1
                    if key in P.REBOOT_KEYS:
                        reboot_needed = True
                else:
                    failed += 1
                    self._say(f"[warn] no ack for SET {key}")
            except ProtocolError as e:
                failed += 1
                self._say(str(e))
        if self.save():
            self._say(f"[ok] wrote {written} value(s), saved")
        else:
            self._say("[warn] SAVE not acknowledged")
        if reboot_needed:
            self._say("[note] selector changed — REBOOT required to apply")
        return written, failed
