# ULV Rover Configurator — UI Guide

A plain-language tour of the Configurator window. No technical background needed —
if you can fill in a form, you can use this app.

> 📷 **About the screenshots:** each section below has a placeholder line like
> *`images/01-main-window.png`*. Drop a screenshot with that exact name into the
> `documents/images/` folder and it will appear here. (Take a screenshot in Linux
> with the **Print Screen** key, or Shift+PrintScreen to grab just the window.)

---

## The big picture

When the app opens you see **one window** with four areas, top to bottom:

1. **Connection bar** (top) — pick the board and connect.
2. **Action buttons** (a row of buttons).
3. **Settings tabs** (the large middle area: Vehicle, Transmitter, Output, Tuning).
4. **Two message panes** (bottom): the **Log** on the left, the **Serial Monitor**
   on the right.

![Screenshot — whole window](images/01-main-window.png)

*Screenshot — whole window*

You generally work **top to bottom**: connect → read → change settings → write &
save. That's the whole workflow.

---

## 1. Connection bar (top)

This is where you connect the app to the rover's board.

- **Port** — the dropdown of connected devices. The rover's board usually shows
  as **CP210x** or **CH340**.
- **Refresh** — rescans for devices. Click this if your board isn't listed.
- **Baud** — the connection speed. **Leave this at `115200`** (the default).
- **Connect / Disconnect** — connects to the selected port. The dot on the right
  turns **green ("connected")** when it's working, **red ("disconnected")**
  otherwise.

Connecting does **not** restart or move the rover — it's safe.

![Screenshot — connection bar](images/02-connection.png)

*Screenshot — connection bar*

---

## 2. Action buttons

The row of buttons and what each one does:

| Button | What it does |
|---|---|
| **Read from device** | Reads all the current settings **off the board** and fills them into the tabs. Do this first, right after connecting. |
| **Write + Save** | Sends your changes **to the board** and saves them permanently (survives power-off). Only changed values are sent. |
| **Channel monitor…** | Opens a live window showing the radio channels — move a stick to see which channel moves (see section 8). |
| **Reboot device** | Restarts the board. Needed after changing a *major* setting (Steering type, Transmitter, Output driver) so it takes effect. |
| **Flash firmware…** | (Re)installs the rover firmware from the bundled image. See section 7. |
| **Load preset…** | Loads a full set of settings from a saved file on the laptop. |
| **Save preset…** | Saves all the current settings to a file on the laptop, so you can reuse them. |
| **Defaults** | Resets every field back to the factory defaults (does **not** touch the board until you Write + Save). |

> ℹ️ Buttons that need a live connection (**Read**, **Write + Save**, **Channel
> monitor**, **Reboot**) are greyed out until you connect. **Flash**, **presets**
> and **Defaults** work without connecting.

![Screenshot — action buttons](images/03-actions.png)

*Screenshot — action buttons*

---

## 3. Settings tab: **Vehicle**

Choose the **Steering type**:

- **Skid-steer** — tank-style; turns by driving left and right wheels at
  different speeds.
- **Ackermann** — car-style; a steering servo turns the front wheels while both
  drive wheels push.

Your choice here changes which **Tuning** tab appears later (Skid Tuning vs
Ackermann Tuning). After changing it, use **Write + Save** then **Reboot device**.

![Screenshot — Vehicle tab](images/04-vehicle.png)

*Screenshot — Vehicle tab*

---

## 4. Settings tab: **Transmitter**

This is where you tell the rover about your **radio transmitter** and map its
sticks/switches to rover functions.

- **Transmitter** (top) — pick your radio type:
  - **ELRS / CRSF** (e.g. RadioMaster Zorro on ELRS)
  - **S.Bus** (Futaba / FrSky)
  - **i-BUS** (FlySky)
- **Channel assignment** — one labelled box per function:
  **Throttle, Steering/Yaw, Arm, Mode (Manual/Auto), Dead-man, LED, Payload.**

For each function you set:

- **Channel** — which radio channel (1–16) controls it. `0` means "disabled".
- For **sticks** (Throttle, Steering): **Center / Min / Max**, and **Reverse** if
  the direction is backwards.
- For **switches** (Arm, Mode, Dead-man, LED, Payload): **Threshold** and **On
  when above** (which switch position counts as "on").

> 💡 Not sure which channel is which? Use **Channel monitor…** (section 8): wiggle
> a stick, see which channel number moves, type that number here.

![Screenshot — Transmitter tab](images/05-transmitter.png)

*Screenshot — Transmitter tab*

---

## 5. Settings tab: **Output**

How the rover drives its motors:

- **Output driver**:
  - **External DAC (MCP4922 SPI)** — the standard setup.
  - **Internal DAC** — uses the ESP32's onboard outputs.
  - **CAN** — reserved for the future (not active yet).
- **Relays active-high** — a wiring option for the direction/brake relays; leave
  as-is unless you know it must change.

Changing the output driver needs **Write + Save** then **Reboot device**.

![Screenshot — Output tab](images/06-output.png)

*Screenshot — Output tab*

---

## 6. Settings tab: **Tuning** (Skid *or* Ackermann)

Only **one** of these tabs shows at a time — it matches the Steering type you
picked on the Vehicle tab.

- **Skid Tuning** — mixer behaviour and how aggressively speed/turn ramp up and
  down (outer-wheel boost, yaw scale, power/spin/turn caps, ramp rates).
- **Ackermann Tuning** — the steering servo limits (center / min / max in
  microseconds), steering reverse, and drive power + ramp rates.

These fine-tune how the rover *feels* to drive. The defaults are already set to
match the proven rover behaviour, so you can leave them until you want to adjust
the feel. Every field has a small hint next to it.

![Screenshot — Skid Tuning tab](images/07-skid-tuning.png)

*Screenshot — Skid Tuning tab*

![Screenshot — Ackermann Tuning tab](images/08-ackermann-tuning.png)

*Screenshot — Ackermann Tuning tab*

---

## 7. Flashing the firmware

Click **Flash firmware…** to (re)install the rover software on the board.

- It flashes the **bundled firmware image** that ships with the app — no build
  tools, no internet needed.
- It first closes the serial connection, then flashes, showing progress in the
  **Log** pane (left).
- It runs at a **safe, reliable speed (115200)** and **automatically retries** if
  the board hiccups — this is normal on these boards, just let it finish.
- When done it shows **"flash complete — reconnect to configure"**. Click
  **Connect** again to carry on configuring.

![Screenshot — flashing in progress](images/09-flashing.png)

*Screenshot — flashing in progress*

---

## 8. Channel Monitor window

Click **Channel monitor…** to open a separate window listing **all 16 radio
channels** as live bars.

- A **link** indicator at the top shows whether the radio is connected.
- Move any **stick or switch** on your transmitter and watch which bar moves —
  that tells you its channel number.
- Use that number back on the **Transmitter** tab to assign the function.

> ℹ️ While this window is open the live Serial Monitor may look choppy — that's
> expected, because both share the one USB connection.

![Screenshot — Channel Monitor](images/10-channel-monitor.png)

*Screenshot — Channel Monitor*

---

## 9. The two bottom panes

- **Log** (left) — a record of what the app did: reads, writes, flashing
  progress, and confirmations like *"read 48 values"* or *"flash complete"*.
- **Serial Monitor** (right) — the rover's **own live messages** (startup banner,
  warnings, status). It has:
  - **Pause / Resume** — stop or continue the live stream.
  - **Clear** — empty the pane.
  - It **auto-pauses** briefly whenever the app sends a command, then resumes —
    so readings never get scrambled.

The divider between the two panes (and above them) can be **dragged** to resize.

![Screenshot — Log + Serial Monitor](images/11-bottom-panes.png)

*Screenshot — Log + Serial Monitor*

---

## Everyday workflow (summary)

1. Plug in the board → **Connect**.
2. **Read from device** to load current settings.
3. Adjust what you need on the tabs.
4. **Write + Save**.
5. If you changed Steering type, Transmitter, or Output driver → **Reboot
   device**.
6. Done — unplug and drive.

---

*Setting up a brand-new laptop? See **SETUP_GUIDE.md** next to this file.*
