"""Jembatan serial: ESP via kabel USB -> server QuakeNotify (tanpa WiFi di ESP).

Pakai: python tools/serial_bridge.py [port] [--test]
  --test  kirim perintah 't' (tes gempa palsu) ke ESP sekali saat start.
"""
import json
import re
import sys
import time
import urllib.request

import serial  # pyserial

PORT = next((a for a in sys.argv[1:] if not a.startswith("--")), "/dev/cu.usbserial-110")
SERVER = "http://localhost:8000/api/alert"
UNIT = "QuakeNotify-1"


def post_alert(peak_g=None):
    body = {"unit": UNIT}
    if peak_g is not None:
        body["peak_g"] = peak_g  # server menghitung MMI/SR dari nilai g ini
    req = urllib.request.Request(SERVER, json.dumps(body).encode(),
                                 {"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=10) as r:
        return r.status


READING = "http://localhost:8000/api/reading"


def post_reading(x, y, z, delta, base, thr):
    body = {"unit": UNIT, "x": x, "y": y, "z": z, "delta": delta, "base": base}
    if thr is not None:
        body["thr"] = thr
    req = urllib.request.Request(READING, json.dumps(body).encode(), {"Content-Type": "application/json"})
    urllib.request.urlopen(req, timeout=1).close()


def main():
    s = serial.Serial(PORT, 115200, timeout=1)  # buka port tanpa reset board
    print(f"[BRIDGE] baca {PORT} -> {SERVER}", flush=True)
    if "--test" in sys.argv:
        s.write(b"t")
    base, thr, last = [], None, 0.0
    while True:
        line = s.readline().decode("utf-8", "replace").strip()
        mb = re.match(r"Baseline\[(\d)\] = (\d+)", line)
        if mb:
            i = int(mb.group(1))
            base = (base + [0, 0, 0])[:3]
            base[i] = int(mb.group(2))
        mt = re.match(r"THRESHOLD=(\d+)", line)
        if mt:
            thr = int(mt.group(1))
        mr = re.match(r"x:(\d+),y:(\d+),z:(\d+),delta:(\d+)", line)
        if mr and time.time() - last >= 0.1:  # 10 bacaan/detik cukup untuk dashboard
            last = time.time()
            try:
                post_reading(*map(int, mr.groups()), base, thr)
            except Exception:
                pass  # server mati: lewati, jangan hentikan jembatan
        # ponytail: ESP yang sudah dapat WiFi juga POST sendiri -> event dobel; matikan salah satu bila perlu
        if line.startswith(">>> GEMPA"):
            try:
                m = re.search(r"g=([\d.]+)", line)
                print(f"[BRIDGE] {line} -> server {post_alert(float(m.group(1)) if m else None)}", flush=True)
            except Exception as e:
                print(f"[BRIDGE] gagal kirim: {e}", flush=True)


if __name__ == "__main__":
    main()
