# ULV Rover Configurator (desktop)

Tkinter desktop app that flashes the ESP32 rover firmware and pushes runtime
parameters over USB serial into NVS — so a board is configured (steering type,
transmitter + channel map, output driver, mixer/Ackermann tuning) **without
recompiling**. Wire protocol: `../docs/SERIAL_PROTOCOL.md`.

## Layout

```
app/
├── main.py               # entry point (python -m app.main)
├── core/
│   ├── parameters.py     # schema — NVS keys/types/ranges (contract with firmware)
│   ├── serial_manager.py # port detect / open (no-reset) / read / write
│   ├── configurator.py   # PING/GET/SET/SAVE/DUMP/REBOOT protocol driver
│   └── flasher.py        # esptool wrapper (PlatformIO build OR bundled merged image)
└── ui/
    ├── main_window.py    # window + action buttons + worker threads
    ├── parameter_form.py # auto-generated tabs (Vehicle/Transmitter/Output/Tuning)
    ├── serial_panel.py   # port picker + connect + status
    └── log_panel.py      # scrollable log
```

The parameter set is **live** and matches the firmware's `config_store`
(`steer_type`, `tx_type`, `output_mode`, the full channel map, skid + Ackermann
tuning). Adding a parameter = append one `Param` in `parameters.py` **and**
register the same NVS key in the firmware.

## Set up on a new Linux laptop (one-time)

Copy the `configurator/` folder (or clone the repo) onto the laptop, then:

```bash
cd configurator
./install.sh          # installs python3-tk/venv, a private .venv with
                      # pyserial+esptool, serial access, and a desktop icon
```

`install.sh` is idempotent and asks for `sudo` only if it must install system
packages or add you to `dialout`. **If it adds you to `dialout`, log out and
back in once** so serial access takes effect.

After that, launch it either way:

- Double-click the **ULV Configurator** icon (desktop / app menu), or
- `./run.sh`

Everything — Connect, Read, Write+Save, **Flash firmware**, Channel monitor —
works with no further tooling: a prebuilt firmware image is bundled
(`firmware_bin/firmware_merged.bin`), so flashing needs only esptool from the
venv, not PlatformIO.

### Manual / dev run (optional)

```bash
cd configurator
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt          # pyserial + esptool (esptool pinned <5)
python -m app.main                        # launch the UI
python -m app.main --dry-run              # UI only, no port opened
```

On Linux you must be able to open the serial port (be in the `dialout` group:
`sudo usermod -aG dialout $USER`, then re-login) — `install.sh` does this for you.

## Using it

1. **Connect** — pick the port (ESP32 shows as *CP210x*/*CH340*), **Connect**.
   It PINGs, then auto-reads the board (`DUMP`) into the form. Connecting does
   **not** reset the rover (DTR/RTS are held low).
2. **Edit** parameters across the tabs. The **Skid** or **Ackermann** tuning tab
   is shown to match *Steering type*.
3. **Write + Save** — pushes only changed values (`SET`…) then `SAVE`. Changing a
   selector (`steer_type`/`tx_type`/`output_mode`) needs **Reboot device** to
   take effect.
4. **Flash firmware…** — flashes via esptool (closes the serial connection
   first). Source priority: (1) a local PlatformIO build
   `../firmware/.pio/build/devkit/` if present (dev machines — always freshest),
   else (2) the bundled `firmware_bin/firmware_merged.bin` (works on any laptop,
   no toolchain), else (3) it asks you to pick a merged `.bin`. To refresh the
   bundled image after a firmware change, see `firmware_bin/VERSION.txt`.
5. **Presets** — Save/Load the full parameter set as JSON.

## Notes / follow-ups

- The USB line also carries the firmware debug/telemetry stream; the protocol
  layer filters replies by token, so stray lines are ignored.
- **Channel monitor…** opens a live view of all 16 raw channels (polls the
  firmware `RAW` command ~10 Hz). Move a stick/switch to see which channel moves,
  then type that number into the matching function on the Transmitter tab.
