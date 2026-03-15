# TCP–MQTT bridge for RPi Pico W

Python TCP server that bridges your **RPi Pico W** (Zephyr app) to **MQTT**. Run this on your Raspberry Pi 4 (or any host) where the Pico W connects via TCP.

## Quick setup (RPi4)

**1. Fix MQTT "Connection failed: 5" (not authorized)**  
On the Pi, allow local MQTT connections. Use only `allow_anonymous true` (the default config usually already has `listener 1883`; adding it again can make Mosquitto fail to start):

```bash
echo "allow_anonymous true" | sudo tee /etc/mosquitto/conf.d/local.conf
sudo systemctl restart mosquitto
```

If the service fails, run `sudo mosquitto -c /etc/mosquitto/mosquitto.conf -v 2>&1` to see the error, or remove the drop-in and try again: `sudo rm /etc/mosquitto/conf.d/local.conf` then `sudo systemctl restart mosquitto`.

Then start the bridge again: `python tcp_mqtt_bridge.py`

**2. Get the Pico W on WiFi**  
The Pico W must join your network and get DHCP before it can open a TCP connection to the Pi. On the **Pico W UART console** (115200 8N1), run:

```
wifi connect YOUR_SSID YOUR_PASSWORD
```

Use the same SSID/password as your RPi4’s network. After it connects and gets an IP, the app will connect to the bridge; you should see `[TCP] Client connected` on the Pi.

## Flow

- **TCP server** listens on `0.0.0.0:4242` (same port as in `overlay-rpi4.conf`).
- When the Pico W connects and sends data, the server **publishes** it to MQTT topic `picow/from_device`.
- When someone **publishes** to MQTT topic `picow/to_device`, the server **sends** that payload to the connected Pico W client(s).

So the Pico W talks TCP to this script; the script talks MQTT to your broker. You can use any MQTT client (e.g. mosquitto_pub/sub, Node-RED, Home Assistant) to send commands to the Pico W or read its messages.

## Requirements

- Python 3.8+ (and `python3-venv` on Debian/Raspberry Pi OS: `sudo apt install python3-venv`)
- MQTT broker (e.g. Mosquitto on the same Pi: `sudo apt install mosquitto mosquitto-clients`)

## Install (use a virtual environment on Raspberry Pi / Linux)

On Raspberry Pi OS and many Linux systems, system Python is “externantly managed”, so install into a venv:

```bash
cd RPiPicoW/pyscript
chmod +x setup_venv.sh
./setup_venv.sh
source .venv/bin/activate
```

Or manually:

```bash
cd RPiPicoW/pyscript
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

## Run

With the venv activated:

```bash
python tcp_mqtt_bridge.py
```

Or run without activating (from the `pyscript` directory):

```bash
.venv/bin/python tcp_mqtt_bridge.py
```

Optional arguments:

| Option | Default | Description |
|--------|---------|-------------|
| `--tcp-host` | `0.0.0.0` | TCP listen address |
| `--tcp-port` | `4242` | TCP listen port (must match Pico W overlay) |
| `--mqtt-broker` | `localhost` | MQTT broker hostname |
| `--mqtt-port` | `1883` | MQTT broker port |
| `--topic-from` | `picow/from_device` | MQTT topic for data from Pico W |
| `--topic-to` | `picow/to_device` | MQTT topic to send data to Pico W |
| `--mqtt-user` | (env `MQTT_USER`) | MQTT username |
| `--mqtt-password` | (env `MQTT_PASSWORD`) | MQTT password |

Example with custom broker and port:

```bash
python tcp_mqtt_bridge.py --mqtt-broker 192.168.1.10 --mqtt-port 1883
```

## Test with MQTT

- **See what the Pico W sends** (subscribe to from_device):

  ```bash
  mosquitto_sub -t "picow/from_device" -v
  ```

- **Send a line to the Pico W** (publish to to_device):

  ```bash
  mosquitto_pub -t "picow/to_device" -m "LED on"
  ```

The Pico W will receive that string over its TCP connection. To handle it in firmware, extend the Zephyr app to parse incoming TCP data and act on commands (e.g. control GPIO or reply over TCP/MQTT).

## Troubleshooting

**MQTT connection failed: 5 (not authorized)**  
The broker is rejecting the connection. On Raspberry Pi OS the main config often overrides `conf.d`, so set it in the main file:

1. Open the main config: `sudo nano /etc/mosquitto/mosquitto.conf`
2. Find the line `allow_anonymous false` and change it to `allow_anonymous true` (or add `allow_anonymous true` in the same block as `listener 1883`).
3. Save, then restart: `sudo systemctl restart mosquitto`

Alternatively create a broker user and use credentials: `sudo mosquitto_passwd -c /etc/mosquitto/passwd picow`, add `password_file /etc/mosquitto/passwd` to the listener block in the main config, then run the bridge with `--mqtt-user picow --mqtt-password YOUR_PASSWORD`.

**Pico W: "Waiting for network (DHCP)..." or "Timeout waiting for network"**  
- If WiFi firmware loaded (you see WLAN MAC, WLAN Firmware in the log) but it never gets an IP: on the Pico W UART console run `wifi connect YOUR_SSID YOUR_PASSWORD`. Use the same network as the RPi4.
- If the Pico W has no WiFi in the current build: enable WiFi and install the Infineon blobs (see main RPiPicoW README), then rebuild.’## Pico W side

Ensure the Pico W app is built with the same server IP and port as where this script runs (e.g. set `CONFIG_SERVER_IP_ADDR` in `overlay-rpi4.conf` to your Pi’s IP and `CONFIG_SERVER_PORT=4242`). The app currently sends a line like `Hello from Pico W` and reads a reply; you can extend it to subscribe to MQTT “commands” by reading from the TCP socket and publishing responses via this bridge.
