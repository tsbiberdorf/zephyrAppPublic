# RPiPicoW – Remote control (TCP/MQTT)

Zephyr application for **Raspberry Pi Pico W** that controls two LEDs. Communication is over **WiFi** via a **TCP/MQTT bridge** on a Raspberry Pi: the **Pico W Phone App** connects to the MQTT broker on the RPi, and the bridge forwards commands to the Pico W.

Command format: `gpio,PIN,VAL` (PIN=0 or 1, VAL=0 or 1) to set the LEDs on **GP2** and **GP3**.

## LED pins (hardware)

| Logical | GPIO | Physical pin (Pico 20‑pin) | Use |
|--------|------|-----------------------------|-----|
| LED 0  | **GP2** | **Pin 4**  | First LED (with series resistor to GND) |
| LED 1  | **GP3** | **Pin 5**  | Second LED (with series resistor to GND) |

**GP0** and **GP1** are reserved for **UART** (console/debug at 115200 8N1). Do not use them for LEDs.

Use a series resistor (e.g. 330 Ω) between each GPIO and the LED anode; LED cathode to GND.

## Requirements

- Zephyr SDK and workspace (e.g. `zephyrproject`) at `../../zephyrproject` from this app, or set `ZEPHYR_BASE`.
- Board: **Raspberry Pi Pico W** (target `rpi_pico/rp2040/w`).

---

## Communication: TCP / MQTT (WiFi) – RPi as broker

- **RPi** runs the **MQTT broker** (e.g. Mosquitto) and **`tcp_mqtt_bridge.py`** (bridge connects to broker at localhost).
- **Pico W** (firmware built with **`overlay-rpi4.conf`**) joins your WiFi and connects as a TCP client to the RPi; the bridge forwards MQTT ↔ Pico W.
- **Phone app** connects via **WiFi to the RPi’s MQTT broker** (use the RPi’s IP address in the app as the broker host). Same command format: `gpio,PIN,VAL` via MQTT topic `picow/to_device`.

---

## Configure server and broker

**On the RPi:** run the MQTT broker (e.g. `mosquitto`) and `pyscript/tcp_mqtt_bridge.py`. The bridge uses `localhost` for the broker by default. **In the phone app:** set the MQTT broker host to the RPi’s IP so the phone connects via WiFi to the broker on the RPi.

Set the TCP server IP and port for the Pico W firmware (RPi’s IP and bridge port):

- **Option A:** Edit `Kconfig` defaults for `SERVER_IP_ADDR` and `SERVER_PORT`, or  
- **Option B:** Use overlay: edit `overlay-rpi4.conf` and set your RPi4 IP/port, then build with  
  `-- -DEXTRA_CONF_FILE=overlay-rpi4.conf`

Example TCP server on the RPi4 (or use `pyscript/tcp_mqtt_bridge.py` for MQTT):

```bash
# On Raspberry Pi 4
python3 -c "
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.bind(('0.0.0.0', 4242))
s.listen(1)
print('Listening on 0.0.0.0:4242')
while True:
    c, a = s.accept()
    print('Connected', a)
    print('Received:', c.recv(128).decode())
    c.send(b'OK from RPi4\n')
    c.close()
"
```

---

## WiFi and CYW43439 blobs

The Pico W uses Infineon CYW43439 for WiFi. The Zephyr driver needs **Infineon WHD firmware/CLM blobs**, which are not in the Zephyr tree.

### One-time: fetch WiFi blobs

From your **zephyrproject** directory (e.g. `c:\workspace\zephyrproject`), run:

```bash
# Fetch all Infineon blobs (includes CYW43439 for Pico W)
west blobs fetch hal_infineon
```

To fetch only the Pico W (43439) blobs:

```bash
west blobs fetch hal_infineon --allow-regex='img/whd/resources/(firmware/COMPONENT_43439|clm/COMPONENT_43439/COMPONENT_MURATA-1YN)/*'
```

Blobs go under the `hal_infineon` module. After this, the build works with WiFi enabled.

Helper scripts (optional): from `RPiPicoW`, run `scripts/fetch_wifi_blobs.ps1` (Windows) or `scripts/fetch_wifi_blobs.sh` (Linux/macOS).

### Using WiFi

- The app uses **DHCP** and waits for an IPv4 address (up to 30 s).
- Configure WiFi at runtime via the **WiFi shell** (UART console), e.g.  
  `wifi connect -s YourSSID -p YourPassword`
- Or use `wifi cred add -k 1 -s <SSID> -p <password>` and reboot to auto-connect on boot.

---

## Build and flash

From the **zephyrproject** directory (e.g. `c:\workspace\zephyrproject`):

```bash
west build -b rpi_pico/rp2040/w ../apps-public/RPiPicoW -- -DEXTRA_CONF_FILE=overlay-rpi4.conf
west flash -d build --runner uf2
```

Flash: hold **BOOTSEL** while plugging in the Pico W, then run `west flash` (or use the VS Code task **RPiPicoW: Program firmware (build + flash)**).

---

## Behavior

- **LED outputs:** **GP2** (pin 4) and **GP3** (pin 5) drive the two LEDs. Commands `gpio,0,VAL` and `gpio,1,VAL` set them (VAL 0 = off, 1 = on).

- **TCP build (`overlay-rpi4.conf`):**  
  1. Waits for network (DHCP, up to 30 s).  
  2. Connects to the TCP server at `CONFIG_SERVER_IP_ADDR` and `CONFIG_SERVER_PORT`.  
  3. Sends `Hello from Pico W\n`, then stays connected and processes lines of the form `gpio,PIN,VAL`, sets the LEDs, and replies `ok\n`.

**Console:** UART0 at **115200 8N1** on **GP0 (TX)** and **GP1 (RX)**. Connect a USB–serial adapter (and GND) to see `printk` / `LOG_*` output.
