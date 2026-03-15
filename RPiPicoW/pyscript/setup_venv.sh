#!/bin/sh
# Create a virtual environment and install dependencies.
# Use this on Raspberry Pi OS (and other systems with externally-managed Python).
set -e
cd "$(dirname "$0")"
python3 -m venv .venv
.venv/bin/pip install --upgrade pip
.venv/bin/pip install -r requirements.txt
echo "Done. Activate with:  source .venv/bin/activate"
echo "Then run:  python tcp_mqtt_bridge.py"
