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


if __name__ == "__main__":  # cek cepat: python database.py
    assert estimate_scale(None) is None and estimate_scale(0) is None
    lo, hi = estimate_scale(0.02), estimate_scale(0.3)
    assert lo["mmi"] < hi["mmi"] and lo["sr"] < hi["sr"], (lo, hi)
    assert estimate_scale(0.15)["mmi_label"].startswith("VI"), estimate_scale(0.15)
    assert estimate_scale(50)["mmi"] == 12.0
    print("estimate_scale OK", lo, hi)
