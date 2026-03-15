# Pico W Phone App

Flutter Android app that communicates with your **Raspberry Pi Pico W** via MQTT. Designed to run on **Samsung S26G Ultra** (or any Android device) on the same network as your Pico W and MQTT bridge.

## How it works

- **RPi Pico W** (Zephyr) connects to WiFi and talks to a TCP server (e.g. Raspberry Pi 4) — see `../RPiPicoW/`.
- **TCP–MQTT bridge** on the RPi4 (`../RPiPicoW/pyscript/tcp_mqtt_bridge.py`) forwards:
  - **picow/from_device** ← data from Pico W (app subscribes)
  - **picow/to_device** → data to Pico W (app publishes)
- **This app** connects to the same MQTT broker (running on your RPi4 or elsewhere), subscribes to `picow/from_device` and publishes to `picow/to_device`, so you can send and receive messages between your phone and the Pico W.

## Prerequisites

1. **Flutter** installed ([flutter.dev](https://flutter.dev)) with Android support.
2. **MQTT broker** (e.g. Mosquitto) running on a host reachable from your phone — typically your **Raspberry Pi 4** at the same IP where the TCP bridge runs.
3. **TCP–MQTT bridge** running on that host, with Pico W configured to connect to it (see `../RPiPicoW/` and `overlay-rpi4.conf`).

## Setup

1. **Install dependencies**
   ```bash
   cd PicoWPhoneApp
   flutter pub get
   ```

2. **Configure MQTT in the app**  
   On first run, enter the MQTT broker host (e.g. your RPi4 IP like `192.168.25.10`) and port (default `1883`). Your **Samsung S26G Ultra** must be on the same WiFi (or reachable network) as the broker.

3. **Run on your Samsung S26G Ultra**
   - Connect the phone via USB, enable USB debugging, then:
     ```bash
     flutter run
     ```
   - Or build an APK and sideload:
     ```bash
     flutter build apk
     ```
     APK: `build/app/outputs/flutter-apk/app-release.apk`

## Using the app

1. Enter the **MQTT broker** IP (e.g. RPi4) and port, then tap **Connect**.
2. Messages from the Pico W appear in the log (topic `picow/from_device`).
3. Type a message and tap **Send** to publish to `picow/to_device`; the bridge forwards it to the Pico W over TCP.

## Project structure

- `lib/main.dart` — App entry and theme.
- `lib/screens/home_screen.dart` — Connect UI, log, and send field.
- `lib/services/mqtt_service.dart` — MQTT client (same topics as the bridge).
- `android/` — Android app configuration (minSdk 24, targetSdk 34).

## Notes

- **Cleartext traffic** is allowed in the Android manifest so you can use an unencrypted MQTT broker on the local network (no TLS). For production over the internet, use a broker with TLS and remove `android:usesCleartextTraffic="true"` once you use `mqtts://`.
- To use a **different broker** or **topic** names, change the constants in `lib/services/mqtt_service.dart` to match your bridge.
