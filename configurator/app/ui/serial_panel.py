"""Serial/connection panel — port picker, baud, connect/disconnect, status."""

from __future__ import annotations

import tkinter as tk
from tkinter import ttk
from typing import Callable, Optional

from ..core.serial_manager import SerialManager


class SerialPanel(ttk.LabelFrame):
    def __init__(self, master, serial: SerialManager,
                 on_connect: Callable[[], None],
                 on_disconnect: Callable[[], None]) -> None:
        super().__init__(master, text="Connection")
        self.serial = serial
        self._on_connect = on_connect
        self._on_disconnect = on_disconnect
        self._ports: list[tuple[str, str]] = []

        row = ttk.Frame(self)
        row.pack(fill="x", padx=6, pady=6)

        ttk.Label(row, text="Port:").pack(side="left")
        self.port_var = tk.StringVar()
        self.port_cb = ttk.Combobox(row, textvariable=self.port_var, width=28,
                                    state="readonly")
        self.port_cb.pack(side="left", padx=4)

        ttk.Button(row, text="Refresh", command=self.refresh).pack(side="left", padx=2)

        ttk.Label(row, text="Baud:").pack(side="left", padx=(10, 2))
        self.baud_var = tk.StringVar(value="115200")
        ttk.Combobox(row, textvariable=self.baud_var, width=8, state="readonly",
                     values=["115200", "230400", "460800"]).pack(side="left")

        self.connect_btn = ttk.Button(row, text="Connect", command=self._toggle)
        self.connect_btn.pack(side="left", padx=(10, 2))

        self.status = ttk.Label(row, text="● disconnected", foreground="#b00")
        self.status.pack(side="left", padx=10)

        self.refresh()

    # ── port list ──
    def refresh(self) -> None:
        self._ports = self.serial.list_ports()
        labels = [f"{dev}  ({desc})" for dev, desc in self._ports]
        self.port_cb["values"] = labels
        if labels and not self.port_var.get():
            self.port_cb.current(0)
        elif not labels:
            self.port_var.set("")

    def selected_port(self) -> Optional[str]:
        idx = self.port_cb.current()
        if 0 <= idx < len(self._ports):
            return self._ports[idx][0]
        return None

    # ── connect toggle ──
    def _toggle(self) -> None:
        if self.serial.is_open:
            self._on_disconnect()
        else:
            self._on_connect()

    def set_connected(self, connected: bool, portname: str = "") -> None:
        if connected:
            self.status.configure(text=f"● connected {portname}", foreground="#070")
            self.connect_btn.configure(text="Disconnect")
            self.port_cb.configure(state="disabled")
        else:
            self.status.configure(text="● disconnected", foreground="#b00")
            self.connect_btn.configure(text="Connect")
            self.port_cb.configure(state="readonly")

    def baud(self) -> int:
        try:
            return int(self.baud_var.get())
        except ValueError:
            return 115200
