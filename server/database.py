import sqlite3
import os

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

def add_event(unit: str, detected_at: str) -> dict:
    with get_conn() as conn:
        cur = conn.execute(
            "INSERT INTO events (unit, detected_at) VALUES (?, ?)",
            (unit, detected_at)
        )
        return {"id": cur.lastrowid, "unit": unit, "detected_at": detected_at}

def get_events(limit: int = 50) -> list:
    with get_conn() as conn:
        rows = conn.execute(
            "SELECT * FROM events ORDER BY id DESC LIMIT ?", (limit,)
        ).fetchall()
        return [dict(r) for r in rows]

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
