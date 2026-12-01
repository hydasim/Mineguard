#!/usr/bin/env python3
"""
LoRa Gateway (Receiver ESP32) to Firebase Realtime Database Bridge
===================================================================
Reads serial telemetry packets from the USB COM port (e.g. COM8 on Windows
or /dev/tty.* on macOS/Linux) and pushes them into Firebase Realtime Database
in real-time via HTTP PATCH.

Usage:
  python3 bridge_com_to_firebase.py --port COM8 --baud 115200 --db "https://YOUR-PROJECT-rtdb.firebaseio.com"

Dependencies:


  pip install pyserial
"""

import sys
import time
import re
import json
import argparse
import urllib.request
import urllib.error

# Default Firebase Realtime Database URL for gearbyte-team
DEFAULT_FIREBASE_DB_URL = "enter your db url"


def parse_telemetry_line(line):
    """
    Parses lines such as:
    TEMP=25.3,HUM=68.3,VIB=0,GAS=0,TILTX=104.2,TILTY=67.4
    """
    data = {}
    pattern = r"([A-Z0-9_]+)=([+-]?\d+(?:\.\d+)?)"
    matches = re.findall(pattern, line)
    if matches:
        for k, v in matches:
            try:
                data[k.lower()] = float(v) if "." in v else int(v)
            except ValueError:
                data[k.lower()] = v
    return data

def push_to_firebase(db_url, payload):
    """
    Pushes data to Firebase Realtime Database at /telemetry/live.json
    using standard urllib (no third-party requests lib needed).
    """
    url = db_url.rstrip("/") + "/telemetry/live.json"
    json_bytes = json.dumps(payload).encode("utf-8")
    
    req = urllib.request.Request(
        url,
        data=json_bytes,
        headers={"Content-Type": "application/json"},
        method="PATCH"
    )
    try:
        with urllib.request.urlopen(req, timeout=3.0) as resp:
            return resp.status in (200, 204)
    except urllib.error.URLError as e:
        print(f"[Firebase Error] Failed to push: {e}")
        return False

def run_bridge(port_name, baud_rate, db_url):
    try:
        import serial
    except ImportError:
        print("ERROR: 'pyserial' is not installed.")
        print("Install it by running: pip install pyserial")
        sys.exit(1)

    print("=" * 60)
    print(" GEARBYTE / MINEGUARD HARDWARE TO FIREBASE REALTIME BRIDGE")
    print("=" * 60)
    print(f" Serial Port : {port_name} @ {baud_rate} baud")
    print(f" Firebase DB : {db_url}")
    print("=" * 60)
    print("Listening for incoming LoRa packets from Receiver ESP32...")

    try:
        ser = serial.Serial(port_name, baud_rate, timeout=1.0)
    except Exception as e:
        print(f"Could not open serial port {port_name}: {e}")
        print("Tip: Check Device Manager for the correct COM port (e.g. COM8).")
        return

    current_data = {
        "temp": 25.3,
        "hum": 68.3,
        "vib": 0,
        "gas": 0,
        "tiltX": 104.2,
        "tiltY": 67.4,
        "rssi": -48,
        "snr": 9.75,
        "buzzer": False
    }

    try:
        while True:
            raw_line = ser.readline().decode("utf-8", errors="ignore").strip()
            if not raw_line:
                continue

            print(f"[RAW SERIAL] {raw_line}")

            # Check for Telemetry line
            if "TEMP=" in raw_line:
                parsed = parse_telemetry_line(raw_line)
                if parsed:
                    current_data["temp"] = parsed.get("temp", current_data["temp"])
                    current_data["hum"] = parsed.get("hum", current_data["hum"])
                    current_data["vib"] = parsed.get("vib", current_data["vib"])
                    current_data["gas"] = parsed.get("gas", current_data["gas"])
                    current_data["tiltX"] = parsed.get("tiltx", current_data["tiltX"])
                    current_data["tiltY"] = parsed.get("tilty", current_data["tiltY"])
                    current_data["buzzer"] = current_data["gas"] >= 80 or current_data["vib"] == 1

            # Check for RSSI line
            rssi_match = re.search(r"RSSI:\s*([+-]?\d+)", raw_line, re.IGNORECASE)
            if rssi_match:
                current_data["rssi"] = int(rssi_match.group(1))

            # Check for SNR line
            snr_match = re.search(r"SNR:\s*([+-]?\d+(?:\.\d+)?)", raw_line, re.IGNORECASE)
            if snr_match:
                current_data["snr"] = float(snr_match.group(1))

            # When delimiter detected, push complete state to Firebase
            if "DATA RECEIVED FROM SURFACE" in raw_line or "RSSI:" in raw_line:
                current_data["lastUpdated"] = time.strftime("%H:%M:%S")
                current_data["timestamp"] = int(time.time() * 1000)
                current_data["source"] = "hardware_com"

                success = push_to_firebase(db_url, current_data)
                if success:
                    print(f" -> [FIREBASE OK] Pushed: Temp={current_data['temp']}C, Gas={current_data['gas']}%, "
                          f"TiltX={current_data['tiltX']}, TiltY={current_data['tiltY']}, RSSI={current_data['rssi']}dBm")

    except KeyboardInterrupt:
        print("\nStopping bridge. Closing port.")
    finally:
        ser.close()

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Bridge LoRa Serial Stream to Firebase")
    parser.add_argument("--port", default="COM8", help="Serial port name (e.g. COM8, /dev/ttyUSB0)")
    parser.add_argument("--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("--db", default=DEFAULT_FIREBASE_DB_URL, help="Firebase RTDB URL")
    args = parser.parse_args()

    run_bridge(args.port, args.baud, args.db)
