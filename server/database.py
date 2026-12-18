import sqlite3
import os
import math
from datetime import datetime, timezone

DB_PATH = os.getenv("DB_PATH", "/data/quakenotify.db")

def get_conn():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    return conn

def init_db():
    os.makedirs(os.path.dirname(DB_PATH), exist_ok=True)
    with get_conn() as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS events (
                id          INTEGER PRIMARY KEY AUTOINCREMENT,
                unit        TEXT NOT NULL,
                detected_at TEXT NOT NULL
            )
        """)
        conn.execute("""
            CREATE TABLE IF NOT EXISTS recipients (
                id      INTEGER PRIMARY KEY AUTOINCREMENT,
                name    TEXT NOT NULL,
                chat_id TEXT NOT NULL UNIQUE,
                type    TEXT NOT NULL DEFAULT 'personal'
            )
        """)
        # migrasi: kolom puncak percepatan (g) dari ESP; NULL untuk event lama
        cols = [r["name"] for r in conn.execute("PRAGMA table_info(events)")]
        if "peak_g" not in cols:
            conn.execute("ALTER TABLE events ADD COLUMN peak_g REAL")
        # pengaturan kirim WA: pasangan kunci/nilai, nilai disimpan sebagai teks
        conn.execute("""
            CREATE TABLE IF NOT EXISTS settings (
                key   TEXT PRIMARY KEY,
                value TEXT NOT NULL
            )
        """)
        # lokasi sensor untuk peta; kunci = nama unit (dikirim ESP), siap untuk banyak sensor
        conn.execute("""
            CREATE TABLE IF NOT EXISTS sensors (
                unit       TEXT PRIMARY KEY,
                lat        REAL NOT NULL,
                lng        REAL NOT NULL,
                updated_at TEXT NOT NULL  -- UTC ISO-8601
            )
        """)

def add_event(unit: str, detected_at: str, peak_g=None) -> dict:
    with get_conn() as conn:
        cur = conn.execute(
            "INSERT INTO events (unit, detected_at, peak_g) VALUES (?, ?, ?)",
            (unit, detected_at, peak_g)
        )
        return with_scale({"id": cur.lastrowid, "unit": unit, "detected_at": detected_at, "peak_g": peak_g})

def get_events(limit: int = 50) -> list:
    with get_conn() as conn:
        rows = conn.execute(
            "SELECT * FROM events ORDER BY id DESC LIMIT ?", (limit,)
        ).fetchall()
        return [with_scale(dict(r)) for r in rows]


MMI_LABEL = ["", "I Tidak terasa", "II Lemah", "III Lemah", "IV Sedang", "V Agak kuat", "VI Kuat",
             "VII Sangat kuat", "VIII Merusak", "IX Hebat", "X Ekstrem", "XI Ekstrem", "XII Ekstrem"]


def estimate_scale(peak_g):
    """Percepatan puncak (g) -> intensitas MMI (Wald dkk. 1999) -> perkiraan SR (Gutenberg-Richter: M = 1 + 2/3 I).
    Perkiraan kasar: satu sensor tak tahu jarak ke pusat gempa, jadi SR dianggap sensor dekat pusat."""
    if not peak_g or peak_g <= 0:
        return None
    pga = peak_g * 980.665  # cm/s^2
    mmi = 3.66 * math.log10(pga) - 1.66
    if mmi < 5:
        mmi = 2.20 * math.log10(pga) + 1.00
    mmi = min(max(mmi, 1.0), 12.0)
    return {"mmi": round(mmi, 1), "mmi_label": MMI_LABEL[int(round(mmi))], "sr": round(1 + 2 * mmi / 3, 1)}


def with_scale(e: dict) -> dict:
    e["scale"] = estimate_scale(e.get("peak_g"))
    return e

def get_recipients() -> list:
    with get_conn() as conn:
        rows = conn.execute("SELECT * FROM recipients ORDER BY id").fetchall()
        return [dict(r) for r in rows]

def add_recipient(name: str, chat_id: str, type_: str) -> dict:
    with get_conn() as conn:
        cur = conn.execute(
            "INSERT INTO recipients (name, chat_id, type) VALUES (?, ?, ?)",
            (name, chat_id, type_)
        )
        return {"id": cur.lastrowid, "name": name, "chat_id": chat_id, "type": type_}

def delete_recipient(rid: int):
    with get_conn() as conn:
        conn.execute("DELETE FROM recipients WHERE id = ?", (rid,))


def get_sensors() -> list:
    with get_conn() as conn:
        return [dict(r) for r in conn.execute("SELECT * FROM sensors ORDER BY unit").fetchall()]

def set_sensor(unit: str, lat: float, lng: float) -> dict:
    now = datetime.now(timezone.utc).isoformat(timespec="seconds")
    with get_conn() as conn:
        conn.execute(
            "INSERT INTO sensors (unit, lat, lng, updated_at) VALUES (?, ?, ?, ?) "
            "ON CONFLICT(unit) DO UPDATE SET lat=excluded.lat, lng=excluded.lng, updated_at=excluded.updated_at",
            (unit, lat, lng, now)
        )
    return {"unit": unit, "lat": lat, "lng": lng, "updated_at": now}


# Pengaturan kapan WA gempa dikirim. Event tetap selalu tersimpan dan tampil di dashboard.
#   verbose: setiap event dikirim (perilaku lama)
#   sr:      kirim bila SR berbeda >= wa_sr_delta dari SR yang terakhir dikirim; kejadian baru (jeda > 60 dtk) selalu dikirim
#   time:    kirim paling cepat tiap wa_interval_s detik
WA_MODES = ("verbose", "sr", "time")
SETTINGS_DEFAULT = {"wa_mode": "verbose", "wa_sr_delta": 0.3, "wa_interval_s": 60}
EPISODE_GAP_S = 60


def get_settings() -> dict:
    out = dict(SETTINGS_DEFAULT)
    with get_conn() as conn:
        for r in conn.execute("SELECT key, value FROM settings"):
            k = r["key"]
            if k in out:
                out[k] = type(SETTINGS_DEFAULT[k])(r["value"]) if k != "wa_mode" else r["value"]
    if out["wa_mode"] not in WA_MODES:
        out["wa_mode"] = SETTINGS_DEFAULT["wa_mode"]
    return out


def set_settings(changes: dict) -> dict:
    with get_conn() as conn:
        for k, v in changes.items():
            if k in SETTINGS_DEFAULT and v is not None:
                conn.execute("INSERT INTO settings(key, value) VALUES(?, ?) ON CONFLICT(key) DO UPDATE SET value = excluded.value", (k, str(v)))
    return get_settings()


def new_wa_state() -> dict:
    return {"last_sent": None, "last_sr": None, "last_event": None}


def should_send_wa(settings: dict, sr, now: float, state: dict) -> bool:
    """Putuskan kirim WA untuk event ini; `state` diperbarui di tempat. `sr` None = besaran tak diketahui."""
    new_episode = state["last_event"] is None or now - state["last_event"] > EPISODE_GAP_S
    state["last_event"] = now
    mode = settings["wa_mode"]
    if mode == "time":
        ok = state["last_sent"] is None or now - state["last_sent"] >= settings["wa_interval_s"]
    elif mode == "sr":
        ok = sr is None or new_episode or state["last_sr"] is None or abs(sr - state["last_sr"]) >= settings["wa_sr_delta"] - 1e-9
    else:
        ok = True
    if ok:
        state["last_sent"] = now
        if sr is not None:
            state["last_sr"] = sr
    return ok


if __name__ == "__main__":  # cek cepat: python database.py
    assert estimate_scale(None) is None and estimate_scale(0) is None
    lo, hi = estimate_scale(0.02), estimate_scale(0.3)
    assert lo["mmi"] < hi["mmi"] and lo["sr"] < hi["sr"], (lo, hi)
    assert estimate_scale(0.15)["mmi_label"].startswith("VI"), estimate_scale(0.15)
    assert estimate_scale(50)["mmi"] == 12.0
    print("estimate_scale OK", lo, hi)
    S = lambda **k: {**SETTINGS_DEFAULT, **k}
    # verbose: semua dikirim
    st = new_wa_state(); assert all(should_send_wa(S(), 5.0, t, st) for t in (0, 1, 2))
    # waktu 30 dtk: kirim di 0, lewati 10 dan 29, kirim di 30, lewati 31
    st = new_wa_state(); m = S(wa_mode="time", wa_interval_s=30)
    assert [should_send_wa(m, 5.0, t, st) for t in (0, 10, 29, 30, 31)] == [True, False, False, True, False]
    # selisih SR 0.3: sr 5.0 kirim, 5.1 lewati, 5.2 lewati (selisih dari terakhir DIKIRIM = 0.2), 5.3 kirim, 4.9 kirim (turun 0.4)
    st = new_wa_state(); m = S(wa_mode="sr", wa_sr_delta=0.3)
    assert [should_send_wa(m, x, i, st) for i, x in enumerate((5.0, 5.1, 5.2, 5.3, 4.9))] == [True, False, False, True, True]
    # kejadian baru (jeda > 60 dtk) selalu dikirim walau SR sama; SR tak diketahui selalu dikirim
    assert should_send_wa(m, 4.9, 200, st) is True and should_send_wa(m, None, 201, st) is True
    print("should_send_wa OK")
