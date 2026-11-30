"""
Serial port management — detect, open/close, read/write to the ESP32.

TODO(next pass): implement with pyserial.
  - list_ports(): enumerate candidate ESP32 ports (/dev/ttyUSB*, COM*).
  - open(port, baud=115200), close().
  - send_line(text), read_line(timeout).
A `dry_run` mode should log intended writes without opening a port (for testing
without hardware), per the project spec.
"""


class SerialManager:
    def __init__(self, dry_run: bool = False) -> None:
        self.dry_run = dry_run
        self._port = None  # pyserial Serial instance, once implemented

    def list_ports(self) -> list[str]:
        raise NotImplementedError("TODO: enumerate serial ports (pyserial)")

    def open(self, port: str, baud: int = 115200) -> None:
        raise NotImplementedError("TODO: open serial port")

    def close(self) -> None:
        raise NotImplementedError("TODO: close serial port")

    def send_line(self, text: str) -> None:
        raise NotImplementedError("TODO: write a line")

    def read_line(self, timeout: float = 1.0) -> str:
        raise NotImplementedError("TODO: read a line")
