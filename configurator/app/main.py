"""
ULV Rover Configurator — entry point.

Run:
    cd configurator
    python -m app.main              # normal (talks to a connected rover)
    python -m app.main --dry-run    # UI only, no serial port opened

Flashes the ESP32 firmware and pushes runtime parameters over USB serial into
NVS. See ../docs/SERIAL_PROTOCOL.md for the wire protocol.
"""

from __future__ import annotations

import argparse
import tkinter as tk

from .ui.main_window import MainWindow


def main() -> None:
    ap = argparse.ArgumentParser(description="ULV Rover Configurator")
    ap.add_argument("--dry-run", action="store_true",
                    help="run the UI without opening a serial port")
    args = ap.parse_args()

    root = tk.Tk()
    try:
        ttk_theme(root)
    except Exception:
        pass
    MainWindow(root, dry_run=args.dry_run)
    root.mainloop()


def ttk_theme(root: tk.Tk) -> None:
    from tkinter import ttk
    style = ttk.Style(root)
    if "clam" in style.theme_names():
        style.theme_use("clam")


if __name__ == "__main__":
    main()
