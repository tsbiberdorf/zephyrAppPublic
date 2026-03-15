#!/usr/bin/env python3
"""Send a message to the Pico W via MQTT (bridge forwards to TCP)."""
import sys
import paho.mqtt.client as mqtt

BROKER = "localhost"
PORT = 1883  # MQTT default (not 1882)
TOPIC = "picow/to_device"

def main():
    msg = sys.argv[1] if len(sys.argv) > 1 else "got your message"
    client = mqtt.Client()
    client.connect(BROKER, PORT)
    client.publish(TOPIC, msg)
    client.disconnect()
    print(f"Published to {TOPIC}: {msg!r}")

if __name__ == "__main__":
    main()
