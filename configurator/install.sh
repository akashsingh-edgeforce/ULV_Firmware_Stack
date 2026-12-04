#!/usr/bin/env bash
# ──────────────────────────────────────────────────────────────────────────
# ULV Rover Configurator — one-time setup for a Linux laptop.
#
#   ./install.sh
#
# Installs system prerequisites (python3 / venv / tkinter), creates a private
# virtual environment with pyserial + esptool, grants serial-port access, and
# puts a "ULV Configurator" icon on the desktop and app menu. After this, the
# app configures AND flashes the rover with no further tooling.
# ──────────────────────────────────────────────────────────────────────────
set -e
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$DIR"

echo "=================================================="
echo "  ULV Rover Configurator — setup"
echo "=================================================="

# ── 1. System packages ────────────────────────────────────────────────────
need_apt=()
command -v python3 >/dev/null 2>&1 || need_apt+=(python3)
python3 -c "import venv"    >/dev/null 2>&1 || need_apt+=(python3-venv)
python3 -c "import tkinter" >/dev/null 2>&1 || need_apt+=(python3-tk)

if [ ${#need_apt[@]} -gt 0 ]; then
  echo "-> Installing system packages: ${need_apt[*]}  (needs sudo)"
  if command -v apt-get >/dev/null 2>&1; then
    sudo apt-get update
    sudo apt-get install -y "${need_apt[@]}"
  else
    echo "!! Non-apt system. Please install manually: ${need_apt[*]}" >&2
    exit 1
  fi
else
  echo "-> System packages already present (python3, venv, tkinter)."
fi

# ── 2. Virtual environment + Python dependencies ───────────────────────────
if [ ! -x ".venv/bin/python" ]; then
  echo "-> Creating virtual environment (.venv)"
  python3 -m venv .venv
fi
echo "-> Installing Python dependencies (pyserial, esptool)"
./.venv/bin/python -m pip install --upgrade pip >/dev/null
./.venv/bin/python -m pip install -r requirements.txt

# ── 3. Serial-port permission (dialout group) ──────────────────────────────
RELOGIN=0
if id -nG "$USER" | grep -qw dialout; then
  echo "-> Serial access OK (already in 'dialout')."
else
  echo "-> Adding '$USER' to the 'dialout' group for serial access  (needs sudo)"
  sudo usermod -aG dialout "$USER"
  RELOGIN=1
fi

# ── 4. Desktop launcher + icon ─────────────────────────────────────────────
chmod +x run.sh
ICON="$DIR/assets/ulv-configurator.svg"
APPS="$HOME/.local/share/applications"
mkdir -p "$APPS"
DESKTOP_FILE="$APPS/ulv-configurator.desktop"
cat > "$DESKTOP_FILE" <<EOF
[Desktop Entry]
Type=Application
Version=1.0
Name=ULV Configurator
Comment=Configure and flash the ULV rover
Exec=$DIR/run.sh
Icon=$ICON
Terminal=true
Categories=Development;Utility;Electronics;
EOF
chmod +x "$DESKTOP_FILE"

# Also drop a clickable copy on the Desktop, marked trusted (GNOME/Nautilus).
DESK="$(xdg-user-dir DESKTOP 2>/dev/null || echo "$HOME/Desktop")"
if [ -d "$DESK" ]; then
  cp "$DESKTOP_FILE" "$DESK/ulv-configurator.desktop"
  chmod +x "$DESK/ulv-configurator.desktop"
  gio set "$DESK/ulv-configurator.desktop" metadata::trusted true 2>/dev/null || true
fi
update-desktop-database "$APPS" >/dev/null 2>&1 || true

echo
echo "=================================================="
echo "  Setup complete."
echo "--------------------------------------------------"
echo "  Launch it by:"
echo "    • the 'ULV Configurator' icon on your desktop / app menu, or"
echo "    • running:  ./run.sh"
if [ "$RELOGIN" = "1" ]; then
  echo
  echo "  !! IMPORTANT: log out and back in (or reboot) ONCE so the"
  echo "     'dialout' group takes effect, or the serial port won't open."
fi
echo "=================================================="
