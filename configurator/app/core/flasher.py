"""
Firmware flasher — thin esptool wrapper to flash a prebuilt firmware.bin.

TODO(next pass): implement.
  - flash(port, bin_path, progress_cb) using esptool (subprocess or API).
  - report progress to the UI log/progress bar.
  - after flash, wait ~3s for reboot before the configure step.
"""


class Flasher:
    def flash(self, port: str, bin_path: str, progress_cb=None) -> bool:
        raise NotImplementedError("TODO: esptool flash")
