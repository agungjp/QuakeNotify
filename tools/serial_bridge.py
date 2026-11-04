"""Jembatan serial: ESP via kabel USB -> server QuakeNotify (tanpa WiFi di ESP).

Pakai: python tools/serial_bridge.py [port] [--test]
  --test  kirim perintah 't' (tes gempa palsu) ke ESP sekali saat start.
"""
import json
import sys
import urllib.request

import serial  # pyserial

PORT = next((a for a in sys.argv[1:] if not a.startswith("--")), "/dev/cu.usbserial-110")
SERVER = "http://localhost:8000/api/alert"
UNIT = "QuakeNotify-1"


def post_alert():
    req = urllib.request.Request(SERVER, json.dumps({"unit": UNIT}).encode(),
                                 {"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=10) as r:
        return r.status


def main():
    s = serial.Serial(PORT, 115200, timeout=1)  # buka port tanpa reset board
    print(f"[BRIDGE] baca {PORT} -> {SERVER}", flush=True)
    if "--test" in sys.argv:
        s.write(b"t")
    while True:
        line = s.readline().decode("utf-8", "replace").strip()
        # ponytail: ESP yang sudah dapat WiFi juga POST sendiri -> event dobel; matikan salah satu bila perlu
        if line.startswith(">>> GEMPA"):
            try:
                print(f"[BRIDGE] {line} -> server {post_alert()}", flush=True)
            except Exception as e:
                print(f"[BRIDGE] gagal kirim: {e}", flush=True)


if __name__ == "__main__":
    main()
