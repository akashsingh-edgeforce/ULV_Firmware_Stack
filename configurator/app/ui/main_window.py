"""
Main application window — composes the connection panel, parameter form and log,
and wires the action buttons to the core modules.

Serial and flash operations run on worker threads so the UI stays responsive;
LogPanel.append is thread-safe and state changes are marshalled via `after`.
"""

from __future__ import annotations

import json
import os
import threading
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from ..core import parameters as P
from ..core.configurator import Configurator, ProtocolError
from ..core.flasher import Flasher
from ..core.serial_manager import SerialManager, SerialError
from ..core.serial_monitor import SerialMonitor
from .channel_monitor import ChannelMonitor
from .log_panel import LogPanel
from .parameter_form import ParameterForm
from .serial_monitor_panel import SerialMonitorPanel
from .serial_panel import SerialPanel

REPO_ROOT = Path(__file__).resolve().parents[3]
DEFAULT_BUILD_DIR = REPO_ROOT / "firmware" / ".pio" / "build" / "devkit"
# Prebuilt, toolchain-free image shipped with the app (made with `esptool merge_bin`).
BUNDLED_MERGED = Path(__file__).resolve().parents[2] / "firmware_bin" / "firmware_merged.bin"


class MainWindow(ttk.Frame):
    def __init__(self, master: tk.Tk, dry_run: bool = False) -> None:
        super().__init__(master)
        master.title("ULV Rover Configurator")
        master.minsize(820, 620)
        self.pack(fill="both", expand=True)

        self.serial = SerialManager(dry_run=dry_run)

        # ── connection panel (fixed, top) ──
        self.conn = SerialPanel(self, self.serial,
                                on_connect=self._connect, on_disconnect=self._disconnect)
        self.conn.pack(fill="x", padx=8, pady=(8, 4))

        # ── vertical split: parameter form (top) / actions + logs (bottom) ──
        self.vpane = ttk.PanedWindow(self, orient="vertical")
        self.vpane.pack(fill="both", expand=True, padx=8, pady=(0, 8))

        # top pane: parameter form
        self.form = ParameterForm(self.vpane)

        # bottom pane: action bar + (UI log | serial monitor), both draggable
        self.lower = ttk.Frame(self.vpane)
        bar = ttk.Frame(self.lower)
        bar.pack(fill="x", pady=4)
        self._btns: list[ttk.Button] = []
        for text, cmd in [
            ("Read from device", self._read),
            ("Write + Save", self._write),
            ("Channel monitor…", self._monitor),
            ("Reboot device", self._reboot),
            ("Flash firmware…", self._flash),
            ("Load preset…", self._load_preset),
            ("Save preset…", self._save_preset),
            ("Defaults", self._load_defaults),
        ]:
            b = ttk.Button(bar, text=text, command=cmd)
            b.pack(side="left", padx=3)
            self._btns.append(b)

        self.bottom = ttk.PanedWindow(self.lower, orient="horizontal")
        self.log = LogPanel(self.bottom)
        self.monitor_panel = SerialMonitorPanel(self.bottom,
                                                on_pause_toggle=self._on_monitor_pause)
        self.bottom.add(self.log, weight=1)
        self.bottom.add(self.monitor_panel, weight=1)
        self.bottom.pack(fill="both", expand=True)

        self.vpane.add(self.form, weight=3)      # form gets the lion's share
        self.vpane.add(self.lower, weight=1)

        self.cfg = Configurator(self.serial, log=self.log.append)
        self.flasher = Flasher()
        self.monitor = SerialMonitor(self.serial, self.monitor_panel.append)
        self._last_read: dict[str, float | int] = {}
        self._busy = False

        self.form.set_values(P.defaults())

        master.protocol("WM_DELETE_WINDOW", self._on_close)
        if dry_run:
            self.log.append("[dry-run] no serial port will be opened")
        if not SerialManager.have_pyserial():
            self.log.append("[warn] pyserial not installed — install it to talk to hardware")
        self._set_actions_enabled(False)

    # ── helpers ──
    def _set_actions_enabled(self, on: bool) -> None:
        # Flash/preset/defaults do not need a live connection; serial ones do.
        needs_conn = {"Read from device", "Write + Save", "Channel monitor…",
                      "Reboot device"}
        for b in self._btns:
            if b.cget("text") in needs_conn:
                b.configure(state="normal" if on else "disabled")

    def _run_async(self, fn, done=None) -> None:
        if self._busy:
            self.log.append("[busy] wait for the current operation to finish")
            return
        self._busy = True

        def worker():
            try:
                fn()
            except (SerialError, ProtocolError) as e:
                self.log.append(f"[error] {e}")
            except Exception as e:                      # pragma: no cover
                self.log.append(f"[error] {e!r}")
            finally:
                self._busy = False
                if done:
                    self.after(0, done)

        threading.Thread(target=worker, daemon=True).start()

    # ── connection ──
    def _connect(self) -> None:
        port = self.conn.selected_port()
        if not port and not self.serial.dry_run:
            messagebox.showwarning("No port", "Select a serial port first (Refresh).")
            return
        try:
            self.serial.open(port or "dry-run", self.conn.baud())
        except SerialError as e:
            self.log.append(f"[error] {e}")
            return
        self.conn.set_connected(True, self.serial.portname or "")
        self._set_actions_enabled(True)
        self.monitor.start()
        self.log.append(f"[ok] connected {self.serial.portname}")

        def ping_then_read():
            if self.cfg.ping():
                self.log.append("[ok] PING -> PONG")
                self._read()
            else:
                self.log.append("[warn] no PONG — is this the rover, at 115200?")

        self._run_async(ping_then_read)

    def _disconnect(self) -> None:
        self.monitor.stop()
        self.serial.close()
        self.conn.set_connected(False)
        self._set_actions_enabled(False)
        self.log.append("[ok] disconnected")

    def _on_monitor_pause(self, paused: bool) -> None:
        self.monitor.set_paused(paused)

    # ── actions ──
    def _read(self) -> None:
        def task():
            self.log.append("reading configuration (DUMP)…")
            values = self.cfg.read_all()
            if not values:
                self.log.append("[warn] no values read")
                return
            self._last_read = dict(values)
            self.after(0, lambda: self.form.set_values(values))
            self.log.append(f"[ok] read {len(values)} values")
        self._run_async(task)

    def _write(self) -> None:
        values = self.form.get_values()

        def task():
            self.log.append("writing changed values…")
            self.cfg.push_all(values, only_changed_from=self._last_read or None)
            self._last_read = dict(values)
        self._run_async(task)

    def _monitor(self) -> None:
        if not self.serial.is_open:
            messagebox.showinfo("Not connected", "Connect to the rover first.")
            return
        ChannelMonitor(self.master, self.cfg)

    def _reboot(self) -> None:
        if not messagebox.askyesno("Reboot", "Reboot the device now?"):
            return

        def task():
            self.log.append("rebooting device…")
            self.cfg.reboot()
            self.log.append("[ok] REBOOT sent (reconnect after it restarts)")
        self._run_async(task)

    def _flash(self) -> None:
        port = self.conn.selected_port()
        if not port:
            messagebox.showwarning("No port", "Select a serial port first (Refresh).")
            return
        if self.serial.is_open:
            self.log.append("closing serial before flashing…")
            self._disconnect()
        if not self.flasher.esptool_available():
            messagebox.showerror(
                "esptool missing",
                "esptool is not available.\nInstall it:  pip install esptool")
            return

        # Flash-source priority:
        #   1. a local PlatformIO build (dev machine) — always the freshest
        #   2. the bundled merged image — works on any laptop, no toolchain
        #   3. ask the user to pick a .bin
        build_dir = None
        merged = None
        if (DEFAULT_BUILD_DIR / "firmware.bin").is_file():
            build_dir = str(DEFAULT_BUILD_DIR)
            src_desc = f"PlatformIO build ({DEFAULT_BUILD_DIR})"
        elif BUNDLED_MERGED.is_file():
            merged = str(BUNDLED_MERGED)
            src_desc = f"bundled image ({BUNDLED_MERGED.name})"
        else:
            chosen = filedialog.askopenfilename(
                title="Select firmware image (merged .bin)",
                filetypes=[("Firmware image", "*.bin"), ("All files", "*.*")])
            if not chosen:
                return
            merged = chosen
            src_desc = chosen

        def task():
            # 115200 is slow but reliable on the CP210x boards; the flasher
            # retries and falls back to 115200 on failure anyway.
            baud = 115200
            self.log.append(f"flashing on {port} from {src_desc} …")
            if build_dir:
                self.flasher.flash_build(port, build_dir, baud=baud,
                                         progress_cb=self.log.append)
            else:
                self.flasher.flash_merged(port, merged, baud=baud,
                                          progress_cb=self.log.append)
            self.log.append("[ok] flash complete — reconnect to configure")
        self._run_async(task)

    def _load_defaults(self) -> None:
        self.form.set_values(P.defaults())
        self.log.append("loaded firmware defaults into the form")

    def _save_preset(self) -> None:
        path = filedialog.asksaveasfilename(
            title="Save preset", defaultextension=".json",
            filetypes=[("JSON preset", "*.json")])
        if not path:
            return
        with open(path, "w") as f:
            json.dump(self.form.get_values(), f, indent=2, sort_keys=True)
        self.log.append(f"[ok] saved preset → {os.path.basename(path)}")

    def _load_preset(self) -> None:
        path = filedialog.askopenfilename(
            title="Load preset", filetypes=[("JSON preset", "*.json"), ("All", "*.*")])
        if not path:
            return
        with open(path) as f:
            data = json.load(f)
        self.form.set_values({k: v for k, v in data.items() if k in P.BY_KEY})
        self.log.append(f"[ok] loaded preset ← {os.path.basename(path)}")

    def _on_close(self) -> None:
        self.monitor.stop()
        self.serial.close()
        self.master.destroy()
