#!/usr/bin/env bash
# Launch the ULV Rover Configurator using its bundled virtual environment.
# This is what the desktop icon calls; you can also run it directly.
set -e
DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$DIR"

if [ ! -x ".venv/bin/python" ]; then
  echo "Virtual environment not found."
  echo "Run the one-time setup first:   ./install.sh"
  # keep the terminal open so the message is readable when launched from an icon
  read -rp "Press Enter to close..." _
  exit 1
fi

exec ./.venv/bin/python -m app.main "$@"
