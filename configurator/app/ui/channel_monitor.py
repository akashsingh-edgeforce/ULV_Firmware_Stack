"""
Channel monitor — a live view of the 16 raw RC channels (polls the firmware
`RAW` command ~10 Hz). Move a stick/switch and watch which channel moves, to
pick the channel number for each function on the Transmitter tab.
"""

from __future__ import annotations

import threading
import time
import tkinter as tk
from tkinter import ttk
from typing import TYPE_CHECKING

if TYPE_CHECKING:
    from ..core.configurator import Configurator

CH_MIN, CH_MAX = 172, 1811


class ChannelMonitor(tk.Toplevel):
    def __init__(self, master, cfg: "Configurator") -> None:
        super().__init__(master)
        self.title("Channel Monitor")
        self.cfg = cfg
        self._running = True

        head = ttk.Frame(self)
        head.pack(fill="x", padx=8, pady=(8, 0))
        self.link = ttk.Label(head, text="link: ?", foreground="#888")
        self.link.pack(side="left")
        ttk.Label(head, text="   move a stick/switch to find its channel",
                  foreground="#888").pack(side="left")

        grid = ttk.Frame(self)
        grid.pack(fill="both", expand=True, padx=8, pady=8)
        self._bars: list[ttk.Progressbar] = []
        self._vals: list[ttk.Label] = []
        for ch in range(16):
            r = ch % 8
            c = (ch // 8) * 3
            ttk.Label(grid, text=f"CH{ch + 1:>2}").grid(row=r, column=c, sticky="w", padx=(0, 4), pady=2)
            bar = ttk.Progressbar(grid, length=160, maximum=2047)
            bar.grid(row=r, column=c + 1, padx=4, pady=2)
            val = ttk.Label(grid, text="—", width=6)
            val.grid(row=r, column=c + 2, sticky="w")
            self._bars.append(bar)
            self._vals.append(val)

        self.protocol("WM_DELETE_WINDOW", self.close)
        self._thread = threading.Thread(target=self._poll_loop, daemon=True)
        self._thread.start()

    def _poll_loop(self) -> None:
        while self._running:
            if not self.cfg.serial.is_open:
                time.sleep(0.2)
                continue
            try:
                snap = self.cfg.read_raw()
            except Exception:
                snap = None
            if snap is not None:
                self.after(0, self._update, snap)
            time.sleep(0.08)

    def _update(self, snap) -> None:
        if not self._running:
            return
        chans, link = snap
        for i, v in enumerate(chans):
            self._bars[i]["value"] = max(0, min(2047, v))
            self._vals[i].configure(text=str(v))
        self.link.configure(text="link: UP" if link else "link: down",
                            foreground="#070" if link else "#b00")

    def close(self) -> None:
        self._running = False
        self.destroy()
