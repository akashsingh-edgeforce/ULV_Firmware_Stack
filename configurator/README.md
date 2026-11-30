# Rover Configurator (desktop)

Tkinter desktop app to flash the ESP32 rover firmware and push runtime parameters
over USB serial into NVS. See `../docs/SERIAL_PROTOCOL.md` for the wire protocol
and `../rover-configurator-project.md`-style spec for the full design.

**Status:** skeleton only. The parameter set and UI fields are filled in a later
pass (once the parameter list is finalized). The firmware-side transport lives in
`../firmware/src/config_store/`.

## Layout

```
app/
├── main.py              # entry point — launches the window
├── core/
│   ├── parameters.py    # parameter schema (shared contract: NVS keys, types, ranges)
│   ├── serial_manager.py# port detect / open / read / write
│   ├── configurator.py  # SET/SAVE/PING protocol driver
│   └── flasher.py       # esptool wrapper (flash firmware.bin)
└── ui/
    ├── main_window.py    # window layout
    ├── parameter_form.py # auto-generates fields from parameters.py
    ├── serial_panel.py   # port picker + connection status
    └── log_panel.py      # scrollable log
```

## Run (once implemented)

```bash
pip install -r requirements.txt
python -m app.main
```
