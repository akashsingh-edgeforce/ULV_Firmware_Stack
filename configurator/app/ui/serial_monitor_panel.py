"""Serial monitor pane — live view of the rover's raw serial output."""

from __future__ import annotations

import tkinter as tk
from tkinter import ttk
from tkinter.scrolledtext import ScrolledText
from typing import Callable, Optional

_MAX_LINES = 600


class SerialMonitorPanel(ttk.LabelFrame):
    def __init__(self, master,
                 on_pause_toggle: Optional[Callable[[bool], None]] = None) -> None:
        super().__init__(master, text="Serial Monitor")
        self._on_pause_toggle = on_pause_toggle

        top = ttk.Frame(self)
        top.pack(fill="x", padx=4, pady=(4, 0))
        self.pause_var = tk.BooleanVar(value=False)
        ttk.Checkbutton(top, text="Pause", variable=self.pause_var,
                        command=self._toggle).pack(side="left")
        ttk.Button(top, text="Clear", command=self.clear).pack(side="left", padx=4)
        self.status = ttk.Label(top, text="", foreground="#888")
        self.status.pack(side="right")

        self.text = ScrolledText(self, height=10, wrap="none", state="disabled",
                                 font=("monospace", 9))
        self.text.pack(fill="both", expand=True, padx=4, pady=4)

    def _toggle(self) -> None:
        paused = bool(self.pause_var.get())
        self.status.configure(text="paused" if paused else "")
        if self._on_pause_toggle:
            self._on_pause_toggle(paused)

    def append(self, line: str) -> None:
        """Thread-safe: schedule on the Tk main loop."""
        self.after(0, self._append, line)

    def _append(self, line: str) -> None:
        self.text.configure(state="normal")
        self.text.insert("end", line + "\n")
        # cap backlog
        line_count = int(self.text.index("end-1c").split(".")[0])
        if line_count > _MAX_LINES:
            self.text.delete("1.0", f"{line_count - _MAX_LINES}.0")
        self.text.see("end")
        self.text.configure(state="disabled")

    def clear(self) -> None:
        self.text.configure(state="normal")
        self.text.delete("1.0", "end")
        self.text.configure(state="disabled")
