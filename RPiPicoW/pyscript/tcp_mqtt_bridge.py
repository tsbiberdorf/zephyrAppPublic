#!/usr/bin/env python3
"""
TCP server that bridges RPi Pico W clients to MQTT.

- Listens for TCP connections (default port 4242, same as overlay-rpi4.conf).
- Data received from a Pico W client is published to MQTT topic picow/from_device.
- Messages on MQTT topic picow/to_device are sent to the connected Pico W client(s).

Run on Raspberry Pi 4 (or any host) with MQTT broker reachable.
"""

import argparse
import os
import select
import socket
import sys
import threading

try:
    import paho.mqtt.client as mqtt
except ImportError:
    print("Install paho-mqtt: pip install paho-mqtt", file=sys.stderr)
    sys.exit(1)

# MQTT connect reason codes (for clearer error messages)
MQTT_REASON = {
    1: "protocol version refused",
    2: "identifier rejected",
    3: "server unavailable (broker not running?)",
    4: "bad username or password",
    5: "not authorized (broker may require auth or allow_anonymous false)",
}

# Defaults (override with env or CLI)
# TCP server runs on the RPi host. 0.0.0.0 = listen on all interfaces (accept connections from Pico W or any client).
# The Pico W is the client: it connects TO the RPi's IP (set in overlay-rpi4.conf as CONFIG_SERVER_IP_ADDR).
DEFAULT_TCP_HOST = "0.0.0.0"
DEFAULT_TCP_PORT = 4242
DEFAULT_MQTT_BROKER = os.environ.get("MQTT_BROKER", "localhost")
DEFAULT_MQTT_PORT = int(os.environ.get("MQTT_PORT", "1883"))
TOPIC_FROM_DEVICE = "picow/from_device"
TOPIC_TO_DEVICE = "picow/to_device"


def parse_args():
    p = argparse.ArgumentParser(description="TCP–MQTT bridge for RPi Pico W")
    p.add_argument("--tcp-host", default=DEFAULT_TCP_HOST, help="TCP listen address")
    p.add_argument("--tcp-port", type=int, default=DEFAULT_TCP_PORT, help="TCP listen port")
    p.add_argument("--mqtt-broker", default=DEFAULT_MQTT_BROKER, help="MQTT broker host")
    p.add_argument("--mqtt-port", type=int, default=DEFAULT_MQTT_PORT, help="MQTT broker port")
    p.add_argument("--topic-from", default=TOPIC_FROM_DEVICE, help="MQTT topic for data from Pico W")
    p.add_argument("--topic-to", default=TOPIC_TO_DEVICE, help="MQTT topic to send data to Pico W")
    p.add_argument("--mqtt-user", default=os.environ.get("MQTT_USER"), help="MQTT username")
    p.add_argument("--mqtt-password", default=os.environ.get("MQTT_PASSWORD"), help="MQTT password")
    return p.parse_args()


class TcpMqttBridge:
    def __init__(self, args):
        self.args = args
        self.tcp_socket = None
        self.clients: list[socket.socket] = []
        self.clients_lock = threading.Lock()
        self.mqtt_client = None
        self._running = True

    def run(self):
        self.tcp_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.tcp_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.tcp_socket.bind((self.args.tcp_host, self.args.tcp_port))
        self.tcp_socket.listen(5)
        self.tcp_socket.setblocking(False)
        print(f"[TCP] Listening on {self.args.tcp_host}:{self.args.tcp_port}")

        try:
            self.mqtt_client = mqtt.Client(
                callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
                client_id="picow_bridge",
            )
        except AttributeError:
            self.mqtt_client = mqtt.Client(client_id="picow_bridge")
        if self.args.mqtt_user:
            self.mqtt_client.username_pw_set(
                self.args.mqtt_user,
                self.args.mqtt_password or None,
            )
        self.mqtt_client.on_connect = self._on_mqtt_connect
        self.mqtt_client.on_message = self._on_mqtt_message
        self.mqtt_client.connect_async(self.args.mqtt_broker, self.args.mqtt_port, 60)
        self.mqtt_client.loop_start()
        print(f"[MQTT] Connecting to {self.args.mqtt_broker}:{self.args.mqtt_port}")

        try:
            self._accept_loop()
        finally:
            self._running = False
            self.mqtt_client.loop_stop()
            self.mqtt_client.disconnect()
            self.tcp_socket.close()
            with self.clients_lock:
                for c in self.clients:
                    try:
                        c.close()
                    except Exception:
                        pass

    def _on_mqtt_connect(self, client, userdata, flags, reason_code, properties=None):
        if reason_code != 0:
            msg = MQTT_REASON.get(reason_code, f"unknown ({reason_code})")
            print(f"[MQTT] Connection failed: {reason_code} - {msg}", file=sys.stderr)
            print("  Tip: If using Mosquitto, check allow_anonymous in /etc/mosquitto/mosquitto.conf", file=sys.stderr)
            return
        print("[MQTT] Connected")
        self.mqtt_client.subscribe(self.args.topic_to)
        print(f"[MQTT] Subscribed to {self.args.topic_to}")

    def _on_mqtt_message(self, client, userdata, msg):
        payload = msg.payload
        if not payload:
            return
        with self.clients_lock:
            for sock in self.clients[:]:
                try:
                    sock.sendall(payload)
                    if not payload.endswith(b"\n"):
                        sock.sendall(b"\n")
                except (BrokenPipeError, ConnectionResetError, OSError):
                    self.clients.remove(sock)
                    sock.close()

    def _accept_loop(self):
        readable = [self.tcp_socket]
        while self._running:
            r, _, _ = select.select(readable, [], [], 1.0)
            for sock in r:
                if sock is self.tcp_socket:
                    conn, addr = sock.accept()
                    conn.setblocking(False)
                    with self.clients_lock:
                        self.clients.append(conn)
                    print(f"[TCP] Client connected: {addr}")
                    readable.append(conn)
                else:
                    try:
                        data = sock.recv(4096)
                    except (ConnectionResetError, BrokenPipeError, OSError):
                        with self.clients_lock:
                            if sock in self.clients:
                                self.clients.remove(sock)
                            sock.close()
                        readable.remove(sock)
                        continue
                    if not data:
                        with self.clients_lock:
                            if sock in self.clients:
                                self.clients.remove(sock)
                            sock.close()
                        readable.remove(sock)
                        continue
                    try:
                        text = data.decode("utf-8", errors="replace").strip()
                        if text:
                            self.mqtt_client.publish(
                                self.args.topic_from,
                                payload=text,
                                qos=0,
                            )
                            print(f"[TCP→MQTT] {text[:80]}")
                    except Exception as e:
                        print(f"[MQTT publish error] {e}", file=sys.stderr)


def main():
    args = parse_args()
    bridge = TcpMqttBridge(args)
    bridge.run()


if __name__ == "__main__":
    main()
