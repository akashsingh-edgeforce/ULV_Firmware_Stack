"""
Parameter form — auto-generates input fields from core.parameters.PARAMETERS.

One Notebook tab per section. Channel-map fields are grouped into labelled
boxes. The Skid-Tuning / Ackermann-Tuning tabs are shown or hidden to match the
current `steer_type` selection.
"""

from __future__ import annotations

import tkinter as tk
from tkinter import ttk
from typing import Optional

from ..core import parameters as P


class _ScrollFrame(ttk.Frame):
    """A vertically scrollable container; add children to `.body`."""

    def __init__(self, master) -> None:
        super().__init__(master)
        self._canvas = tk.Canvas(self, highlightthickness=0)
        vsb = ttk.Scrollbar(self, orient="vertical", command=self._canvas.yview)
        self._canvas.configure(yscrollcommand=vsb.set)
        vsb.pack(side="right", fill="y")
        self._canvas.pack(side="left", fill="both", expand=True)
        self.body = ttk.Frame(self._canvas)
        self._win = self._canvas.create_window((0, 0), window=self.body, anchor="nw")
        self.body.bind("<Configure>",
                       lambda e: self._canvas.configure(scrollregion=self._canvas.bbox("all")))
        self._canvas.bind("<Configure>",
                          lambda e: self._canvas.itemconfigure(self._win, width=e.width))


class ParameterForm(ttk.Frame):
    def __init__(self, master) -> None:
        super().__init__(master)
        self.nb = ttk.Notebook(self)
        self.nb.pack(fill="both", expand=True)

        self.vars: dict[str, tk.Variable] = {}
        self._enum_maps: dict[str, dict[str, int]] = {}   # key -> {label: value}
        self._tab_frames: dict[str, ttk.Frame] = {}

        for section, params in P.by_section().items():
            sf = _ScrollFrame(self.nb)
            self.nb.add(sf, text=section)
            self._tab_frames[section] = sf
            self._build_section(sf.body, params)

        # React to steering-type changes to toggle the tuning tabs.
        if "steer_type" in self.vars:
            self.vars["steer_type"].trace_add("write", lambda *_: self._update_visibility())
        self._update_visibility()

    # ── build ──
    def _build_section(self, parent, params: list[P.Param]) -> None:
        # Split into groups, preserving order of first appearance.
        groups: dict[str, list[P.Param]] = {}
        for p in params:
            groups.setdefault(p.group, []).append(p)

        col = 0
        rowf = None
        grid_row = 0
        for gname, gparams in groups.items():
            box = ttk.LabelFrame(parent, text=gname or "Settings")
            box.grid(row=grid_row, column=col, sticky="new", padx=6, pady=6)
            parent.grid_columnconfigure(0, weight=1)
            parent.grid_columnconfigure(1, weight=1)
            for i, p in enumerate(gparams):
                self._build_field(box, p, i)
            col += 1
            if col >= 2:
                col = 0
                grid_row += 1

    def _build_field(self, box, p: P.Param, row: int) -> None:
        ttk.Label(box, text=p.label + ":").grid(row=row, column=0, sticky="w",
                                                 padx=6, pady=3)
        if p.kind == "enum":
            labels = [lbl for _v, lbl in (p.options or [])]
            self._enum_maps[p.key] = {lbl: v for v, lbl in (p.options or [])}
            var = tk.StringVar()
            w = ttk.Combobox(box, textvariable=var, values=labels, state="readonly",
                             width=24)
            w.grid(row=row, column=1, sticky="w", padx=6, pady=3)
            # init to default label
            for v, lbl in (p.options or []):
                if v == p.default:
                    var.set(lbl)
        elif p.kind == "bool":
            var = tk.IntVar(value=int(p.default))
            w = ttk.Checkbutton(box, variable=var)
            w.grid(row=row, column=1, sticky="w", padx=6, pady=3)
        else:
            var = tk.StringVar(value=P.Param.to_wire(p, p.default))
            w = ttk.Entry(box, textvariable=var, width=12)
            w.grid(row=row, column=1, sticky="w", padx=6, pady=3)
            if p.unit:
                ttk.Label(box, text=p.unit, foreground="#666").grid(
                    row=row, column=2, sticky="w")
        if p.help:
            ttk.Label(box, text=p.help, foreground="#888",
                      font=("TkDefaultFont", 8)).grid(
                row=row, column=3, sticky="w", padx=6)
        self.vars[p.key] = var

    # ── visibility ──
    def _update_visibility(self) -> None:
        steer = self._current_enum_value("steer_type", default=0)
        self._set_tab(P.SEC_SKID, steer == 0)
        self._set_tab(P.SEC_ACK, steer == 1)

    def _set_tab(self, section: str, visible: bool) -> None:
        frame = self._tab_frames.get(section)
        if frame is None:
            return
        try:
            if visible:
                self.nb.add(frame, text=section)
            else:
                self.nb.hide(frame)
        except tk.TclError:
            pass

    def _current_enum_value(self, key: str, default: int) -> int:
        var = self.vars.get(key)
        if var is None:
            return default
        return self._enum_maps.get(key, {}).get(var.get(), default)

    # ── values ──
    def get_values(self) -> dict[str, float | int]:
        out: dict[str, float | int] = {}
        for key, var in self.vars.items():
            p = P.BY_KEY[key]
            if p.kind == "enum":
                out[key] = self._current_enum_value(key, int(p.default))
            elif p.kind == "bool":
                out[key] = 1 if int(var.get()) else 0
            else:
                try:
                    out[key] = p.coerce(var.get())
                except (ValueError, tk.TclError):
                    out[key] = p.default
        return out

    def set_values(self, values: dict[str, float | int]) -> None:
        for key, val in values.items():
            p = P.BY_KEY.get(key)
            var = self.vars.get(key)
            if p is None or var is None:
                continue
            if p.kind == "enum":
                for v, lbl in (p.options or []):
                    if v == int(val):
                        var.set(lbl)
                        break
            elif p.kind == "bool":
                var.set(1 if int(val) else 0)
            else:
                var.set(p.to_wire(val))
        self._update_visibility()
