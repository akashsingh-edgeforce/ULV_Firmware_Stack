"""Log panel — scrollable, timestamped output of flash/configure progress."""

from __future__ import annotations

import time
import tkinter as tk
from tkinter import ttk
from tkinter.scrolledtext import ScrolledText


class LogPanel(ttk.LabelFrame):
    def __init__(self, master) -> None:
        super().__init__(master, text="Log")
        self.text = ScrolledText(self, height=10, wrap="word", state="disabled",
                                 font=("monospace", 9))
        self.text.pack(fill="both", expand=True, padx=4, pady=4)

    def append(self, line: str) -> None:
        """Thread-safe: schedule the UI update on the Tk main loop."""
        self.after(0, self._append, line)

    def _append(self, line: str) -> None:
        stamp = time.strftime("%H:%M:%S")
        self.text.configure(state="normal")
        self.text.insert("end", f"{stamp}  {line}\n")
        self.text.see("end")
        self.text.configure(state="disabled")

    def clear(self) -> None:
        self.text.configure(state="normal")
        self.text.delete("1.0", "end")
        self.text.configure(state="disabled")
