# ULV Rover Configurator — Setup Guide (new laptop)

This guide explains how to install the **ULV Rover Configurator** on a fresh
**Linux laptop**, from zero to a working desktop icon you can click to configure
and flash the rover.

You do **not** need to be a programmer to follow this. Just copy a folder and run
one script.

---

## 1. What you are installing

The Configurator is a small desktop app that talks to the rover's ESP32 board
over a USB cable. With it you can:

- **Flash** (install) the rover firmware onto the board — no programming tools
  needed, the firmware image is already bundled inside this folder.
- **Configure** the rover (steering type, transmitter, channel map, tuning) and
  save those settings onto the board.
- **Watch** the rover's live serial output and the radio channels.

Everything the app needs is inside the `configurator/` folder that sits next to
this document.

---

## 2. What you need

- A laptop running **Linux** (Ubuntu / Debian / Linux Mint or similar — anything
  that uses the `apt` package manager).
- Internet access **for the one-time install** (it downloads Python helpers).
- A **USB cable** to connect the rover's ESP32 board.
- Permission to run `sudo` on the laptop (asked only once, during install).

> ℹ️ This installer is for **Linux only**. It will not run on Windows or macOS as-is.

---

## 3. Copy the folder onto the new laptop

1. On the **current laptop**, copy the whole top folder —
   **`ULV_Rover_Configurator`** — onto a USB stick (or send it over the network).
2. On the **new laptop**, paste it anywhere convenient, for example your Home
   folder or Desktop.

You only need these two folders inside it:

```
ULV_Rover_Configurator/
├── configurator/     ← the app + the firmware image (this is what runs)
└── documents/        ← this guide and the UI guide
```

> ⚠️ **Do not copy any `.venv` folder** if you see one. It is specific to the old
> laptop and will be rebuilt automatically. (If it got copied by accident, it does
> no harm — the installer rebuilds it anyway.)

---

## 4. Run the one-time installer

Open a **Terminal**, go into the `configurator` folder, and run the installer:

```bash
cd ~/ULV_Rover_Configurator/configurator      # adjust the path to where you pasted it
./install.sh
```

> 💡 Not sure of the path? In most file managers you can right-click the
> `configurator` folder and choose **"Open in Terminal"**, then just type
> `./install.sh`.

The installer will:

1. Install Python and the graphics toolkit if they are missing (`python3`,
   `python3-venv`, `python3-tk`) — it asks for your password only if it needs to.
2. Build a private, self-contained Python environment inside `configurator/.venv`
   with the two helpers it uses (`pyserial`, `esptool`).
3. Give you permission to use the USB serial port (adds you to the `dialout`
   group).
4. Put a **ULV Configurator** icon on your Desktop and in the application menu.

When it finishes you will see **"Setup complete."**

---

## 5. Log out once (only if it says so)

If the installer added you to the `dialout` group, it will print a message in
**capital letters** asking you to log out and back in once (or reboot). This is
required so the laptop lets the app open the USB port.

- If you **see** that message → log out and back in before continuing.
- If it said *"Serial access OK (already in 'dialout')"* → you can skip this step.

---

## 6. Launch the app

Two ways — use whichever you like:

- **Double-click the "ULV Configurator" icon** on your Desktop or in the app menu.
  - The first time, your file manager may ask you to **"Trust and Launch"** or
    **"Allow Launching"** — confirm it once.
- **Or** from a Terminal:
  ```bash
  cd ~/ULV_Rover_Configurator/configurator
  ./run.sh
  ```

The Configurator window opens. See **UI_GUIDE.md** (in this `documents` folder)
for what each part does.

---

## 7. First real use (quick check)

1. Plug the rover's ESP32 into the laptop with USB.
2. In the app, next to **Port**, pick the device that shows as *CP210x* or
   *CH340* (click **Refresh** if the list is empty), then click **Connect**.
3. Click **Read from device** — if the current settings fill in, you're talking
   to the board successfully. 🎉
4. To (re)install the firmware, click **Flash firmware…** and confirm. It flashes
   the bundled image at a safe speed and reports **"flash complete"**.

---

## Troubleshooting

| Problem | What to do |
|---|---|
| **No port appears** | Try another USB cable/port, click **Refresh**. A charge-only cable won't work — use a data cable. |
| **"Permission denied" on the port** | You skipped the log-out step in section 5. Log out and back in once. |
| **Icon does nothing / "untrusted"** | Right-click the Desktop icon → **Allow Launching** (or **Trust and Launch**), then double-click again. |
| **Flash fails once then retries** | Normal on these boards — the app automatically retries at a slower, reliable speed (115200). Let it finish. |
| **App won't start, mentions `.venv`** | The environment wasn't built. Re-run `./install.sh`. |
| **"pyserial not installed"** | Re-run `./install.sh` (it installs it into the private environment). |

---

## If the firmware changes later

The firmware is shipped as a single file:
`configurator/firmware_bin/firmware_merged.bin`.

If the rover firmware is updated in the future, rebuild that file **on the
development laptop** (the one with the full build tools) using the one-line
command recorded in `configurator/firmware_bin/VERSION.txt`, then copy the
updated `configurator/` folder across again. Nothing else changes.

---

*Questions about the screen itself? See **UI_GUIDE.md** next to this file.*
