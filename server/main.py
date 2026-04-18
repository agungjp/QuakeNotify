from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel
from datetime import datetime, timezone, timedelta

WIB = timezone(timedelta(hours=7))
import httpx
import os
import time

from database import init_db, add_event, get_events, get_recipients, add_recipient, delete_recipient

app = FastAPI(title="QuakeNotify")

app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])

WAHA_URL     = os.getenv("WAHA_URL", "http://waha:3000")
WAHA_SESSION = os.getenv("WAHA_SESSION", "default")
WAHA_API_KEY = os.getenv("WAHA_API_KEY", "quakenotify")

clients: list[WebSocket] = []
last_wa_sent: float = 0
WA_COOLDOWN = 60  # detik minimum antar WA
last_wa_sent: float = 0
WA_COOLDOWN = 30  # detik minimum antar WA

async def broadcast(data: dict):
    for ws in clients[:]:
        try:
            await ws.send_json(data)
        except Exception:
            clients.remove(ws)

def build_chat_id(r: dict) -> str:
    chat_id = r["chat_id"]
    if r["type"] == "personal" and not chat_id.endswith("@c.us"):
        return f"{chat_id}@c.us"
    return chat_id

class AlertPayload(BaseModel):
    unit: str = "QuakeNotify-1"
    timestamp: int = 0

class RecipientPayload(BaseModel):
    name: str
    chat_id: str
    type: str = "personal"  # personal | group

@app.on_event("startup")
async def startup():
    init_db()

@app.post("/api/alert")
async def receive_alert(payload: AlertPayload):
    now = datetime.now(WIB).strftime("%Y-%m-%d %H:%M:%S")
    event = add_event(payload.unit, now)
    await broadcast({"type": "alert", "event": event})

    global last_wa_sent
    now_ts = time.time()
    if now_ts - last_wa_sent >= WA_COOLDOWN:
        last_wa_sent = now_ts
        recipients = get_recipients()
        headers = {"X-Api-Key": WAHA_API_KEY}
        text = (
            f"🚨 *PERINGATAN GEMPA*\n\n"
            f"Terdeteksi getaran pada:\n"
            f"📅 {now} WIB\n"
            f"📍 Sensor: {payload.unit}\n\n"
            f"Harap waspada dan ikuti prosedur keselamatan."
        )
        async with httpx.AsyncClient() as client:
            for r in recipients:
                try:
                    await client.post(f"{WAHA_URL}/api/sendText", headers=headers, json={
                        "session": WAHA_SESSION,
                        "chatId": build_chat_id(r),
                        "text": text
                    }, timeout=10)
                except Exception as e:
                    print(f"[WA] Gagal kirim ke {r['chat_id']}: {e}")
    else:
        print(f"[WA] Cooldown aktif, skip kirim ({int(WA_COOLDOWN - (now_ts - last_wa_sent))}s lagi)")

    return {"status": "ok", "event": event}

@app.get("/api/events")
def list_events():
    return get_events()

@app.get("/api/recipients")
def list_recipients():
    return get_recipients()

@app.post("/api/recipients")
def create_recipient(payload: RecipientPayload):
    return add_recipient(payload.name, payload.chat_id, payload.type)

@app.delete("/api/recipients/{rid}")
def remove_recipient(rid: int):
    delete_recipient(rid)
    return {"status": "ok"}

@app.get("/api/groups/search")
async def search_groups(q: str = ""):
    headers = {"X-Api-Key": WAHA_API_KEY}
    async with httpx.AsyncClient() as client:
        r = await client.get(
            f"{WAHA_URL}/api/{WAHA_SESSION}/groups?exclude=participants",
            headers=headers, timeout=15
        )
    raw = r.json()
    # response adalah object {id: {...}} bukan array
    groups = []
    for gid, data in raw.items():
        subject = data.get("subject", "") if isinstance(data, dict) else ""
        if q.lower() in subject.lower():
            groups.append({"id": gid, "subject": subject, "size": data.get("size", 0)})
    groups.sort(key=lambda x: x["subject"].lower())
    return groups

@app.post("/api/groups/join")
async def join_group_by_link(payload: dict):
    code = payload.get("code", "").split("/")[-1].split("?")[0]
    headers = {"X-Api-Key": WAHA_API_KEY}
    async with httpx.AsyncClient() as client:
        r = await client.post(
            f"{WAHA_URL}/api/{WAHA_SESSION}/groups/join",
            headers=headers,
            json={"code": code},
            timeout=15
        )
    data = r.json()
    return {"id": data.get("id"), "status": "ok"}

@app.post("/api/test")
async def test_wa():
    recipients = get_recipients()
    if not recipients:
        return {"status": "no recipients"}
    headers = {"X-Api-Key": WAHA_API_KEY}
    async with httpx.AsyncClient() as client:
        for r in recipients:
            try:
                await client.post(f"{WAHA_URL}/api/sendText", headers=headers, json={
                    "session": WAHA_SESSION,
                    "chatId": build_chat_id(r),
                    "text": "✅ QuakeNotify test — sistem aktif dan terhubung."
                }, timeout=10)
            except Exception as e:
                print(f"[WA] Gagal kirim ke {r['chat_id']}: {e}")
    return {"status": "sent", "count": len(recipients)}

@app.websocket("/ws")
async def websocket_endpoint(ws: WebSocket):
    await ws.accept()
    clients.append(ws)
    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        clients.remove(ws)

app.mount("/", StaticFiles(directory="/web", html=True), name="web")
