"""
Configurator protocol driver — speaks SET/SAVE/PING/GET to the firmware
config_store module (see ../../docs/SERIAL_PROTOCOL.md).

TODO(next pass): implement on top of SerialManager.
  - ping() -> bool                         # PING → expect PONG
  - set_param(key, value) -> bool          # SET key value → expect OK
  - get_param(key) -> str                  # GET key → VAL key value
  - save() -> bool                         # SAVE → expect SAVED
  - push_all(values: dict) -> list[str]    # SET each, then SAVE; return log
"""

from .serial_manager import SerialManager


class Configurator:
    def __init__(self, serial: SerialManager) -> None:
        self.serial = serial

    def ping(self) -> bool:
        raise NotImplementedError("TODO: PING → PONG")

    def set_param(self, key: str, value) -> bool:
        raise NotImplementedError("TODO: SET <key> <value> → OK")

    def get_param(self, key: str) -> str:
        raise NotImplementedError("TODO: GET <key> → VAL")

    def save(self) -> bool:
        raise NotImplementedError("TODO: SAVE → SAVED")
