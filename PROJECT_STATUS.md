# ULV Firmware Stack — Project Status & Resume Point

**Last updated:** 2026-12-04
**Active branch:** `feature/phase-b-multi-config`
**Remote:** `origin` → `github.com/akashsingh-edgeforce/ULV_Firmware_Stack`

This file is the single "start here anytime" record: what is done, what was
parked, and what comes next. Read this first when picking the project back up.

---

## 1. Where things stand (one paragraph)

The firmware is a clean, modular, **runtime-configurable** ESP32 rover stack
(migrated from the proven single-file `ESP_32_older_Code/`). It supports
**skid-steer + Ackermann** steering, **CRSF / S.Bus / i-BUS** receivers, and
**external-DAC / internal-DAC / CAN(stub)** outputs — all selected over USB (NVS)
with no reflash. A **Python/Tkinter desktop configurator** flashes the board and
edits every parameter. A **portable, one-click install package** lets the whole
thing run on a fresh Linux laptop with a desktop icon and toolchain-free flashing.
The portable package has been **tested working on a second laptop.**

Defaults reproduce the original rover's exact behaviour (skid + CRSF + external
DAC + current channel map + current mixer tune).

---

## 2. How to resume

```bash
cd ULV_Firmware_Stack
git checkout feature/phase-b-multi-config

# build / flash firmware (dev machine with PlatformIO)
cd firmware && pio run -e devkit
pio run -e devkit -t upload && pio device monitor -b 115200

# run the configurator (dev machine)
cd ../configurator && ./run.sh          # or: python -m app.main
```

- **Board quirk:** this CP210x board is flaky at high baud. Flash/monitor at
  **115200**. (The configurator now defaults to 115200 and auto-retries.)
- **Serial read quirk:** opening the port with `dtr=False, rts=False` boot-loops
  the board. Use `dtr=True, rts=True` (the app and `pio monitor` already do).

---

## 3. What is DONE

### Phase A — modular refactor ✅
Monolith split into responsibility modules; `devkit` build green; behaviour
preserved. (Early commits.)

### Phase B — multi-configuration ✅ (hardware-verified)
- **B1 firmware:** `RoverConfig` in NVS + `SET/GET/SAVE/DUMP/PING` protocol;
  receiver interface (CRSF, S.Bus, i-BUS) + channel map w/ per-function
  calibration; output interface (ext DAC / int DAC / CAN stub) + pin profiles;
  steering interface (skid mixer moved as-is + new Ackermann servo path);
  boot-time dispatch by selectors. Empty NVS ⇒ identical to original rover.
- **B2 configurator UI:** Tkinter app — Connection, Vehicle, Transmitter
  (+ channel assignment), Output, Skid/Ackermann Tuning tabs; Read / Write+Save /
  Reboot / Flash / presets.
- **B4 serial monitor pane:** live rover serial stream beside the UI log, with
  auto-pause during commands (shared one USB port safely).
- **Live channel monitor:** polls `RAW` ~10 Hz; move a stick to find its channel.

### Portable deployment package ✅ (tested on a 2nd laptop)
Self-contained, toolchain-free install for any Linux laptop:
- `configurator/install.sh` — one-time: installs python3/venv/tk, builds a private
  `.venv` (pyserial + esptool pinned `>=4.7,<5`), adds user to `dialout`, drops a
  **ULV Configurator** desktop icon (SVG) + app-menu entry.
- `configurator/run.sh` — what the icon launches (uses the bundled venv).
- `configurator/firmware_bin/firmware_merged.bin` — prebuilt single image flashed
  at 0x0, so **flashing needs no PlatformIO** (see `firmware_bin/VERSION.txt` to
  regenerate after a firmware change).
- `configurator/assets/ulv-configurator.svg` — the app icon.
- Flasher defaults to **115200 with automatic retry/fallback** (CP210x-friendly).
- User guides: `configurator/docs/SETUP_GUIDE.(md|pdf)` and
  `UI_GUIDE.(md|pdf)` — non-technical, with screenshots of every page.

**Distribution:** copy the `configurator/` folder (exclude `.venv/`) to the target
laptop → `./install.sh` → log out once if it added `dialout` → click the icon.

---

## 4. What was parked / dropped

- **FlySky FS-iA10B transmitter — DROPPED.** Spent a session trying to read it
  (PPM/i-BUS) on the ESP32. The decode logic works, but the receiver's **5 V
  logic overdrives the 3.3 V GPIO** and the bench wiring was flaky → unreliable.
  Decision: use the **RadioMaster Zorro on ELRS** instead. The temporary probe
  (`tools/rc_probe/`) was removed.
- **i-BUS firmware code — KEPT (dormant).** `tx_type=2` (i-BUS) remains in the
  firmware and UI; it is just not used. No action needed unless FlySky returns.

---

## 5. Future work (next phases)

- **B3 — on-hardware calibration (the immediate next step):** with the Zorro/ELRS,
  bench-verify each mode:
  - Skid regression at defaults (drive feel, debug line, AGX `$CMD`, safety /
    fail-safe, `$ODM`/`$STS`, encoders) — confirm it matches the old rover.
  - Ackermann: servo steers + both wheels drive; tune servo center/min/max.
  - Channel assignment: reassign a function to a different channel, confirm it
    follows; test switches (arm / dead-man / mode / LED / payload).
  - `output_mode=int_dac` pin profile; `can` logs "not implemented" without crash.
- **ESP32-S3 board:** fill in `board_s3.h` pin map; validate `s3` PlatformIO env.
- **CAN output:** currently a stub — implement TWAI (pins/bitrate) when needed.
- **Possible config additions:** make AGX watchdog / loop intervals configurable
  (currently compile-time — intentionally lean).
- **Encoder firmware:** unchanged; builds and reports ticks as before.

---

## 6. Key file pointers

| Area | Path |
|---|---|
| Firmware entry / dispatch | `firmware/src/main.cpp` |
| Config + NVS + protocol | `firmware/src/core/config_store/config_store.cpp` |
| Board pin profiles | `firmware/include/board_devkit.h` |
| Serial protocol spec | `docs/SERIAL_PROTOCOL.md` |
| Architecture / pinmap | `docs/ARCHITECTURE.md`, `docs/PINMAP.md` |
| Configurator UI | `configurator/app/ui/main_window.py` |
| Parameter schema (UI↔NVS contract) | `configurator/app/core/parameters.py` |
| Flasher (115200 + retry) | `configurator/app/core/flasher.py` |
| Install / launch | `configurator/install.sh`, `configurator/run.sh` |
| Bundled image + regen cmd | `configurator/firmware_bin/VERSION.txt` |
| User guides | `configurator/docs/SETUP_GUIDE.md`, `UI_GUIDE.md` |

---

## 7. Notes / conventions

- Commits are authored by **Akash Singh** only (no co-authors).
- Commit/push only when intended; this branch holds the Phase B work and is pushed
  to `origin`.
- `ESP_32_older_Code/` is the untouched reference and must stay that way.
- A stray `configurator/ackraman_testing.json` is a local Ackermann test preset,
  intentionally **not committed**.
