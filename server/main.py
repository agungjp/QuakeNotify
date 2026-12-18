from contextlib import asynccontextmanager
from fastapi import FastAPI, WebSocket, WebSocketDisconnect, HTTPException
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field
from datetime import datetime, timezone, timedelta
import asyncio
import httpx
import os
import time

from database import get_settings, set_settings, new_wa_state, should_send_wa, WA_MODES, init_db, add_event, get_events, get_recipients, add_recipient, delete_recipient, get_sensors, set_sensor

WIB = timezone(timedelta(hours=7))

WAHA_URL     = os.getenv("WAHA_URL", "http://waha:3000")
WAHA_SESSION = os.getenv("WAHA_SESSION", "default")
WAHA_API_KEY = os.getenv("WAHA_API_KEY", "quakenotify")

clients: list[WebSocket] = []
wa_state = new_wa_state()  # kapan/SR terakhir WA dikirim, untuk pengaturan kirim

@asynccontextmanager
async def lifespan(app: FastAPI):
    init_db()
    yield

app = FastAPI(title="QuakeNotify", lifespan=lifespan)

app.add_middleware(CORSMiddleware, allow_origins=["*"], allow_methods=["*"], allow_headers=["*"])

async def broadcast(data: dict):
    for ws in clients[:]:
        try:
            await ws.send_json(data)
        except Exception:
            try:
                clients.remove(ws)
            except ValueError:
                pass  # sudah diremove oleh handler lain

def build_chat_id(r: dict) -> str:
    chat_id = r["chat_id"]
    if r["type"] == "personal" and not chat_id.endswith("@c.us"):
        return f"{chat_id}@c.us"
    return chat_id

class AlertPayload(BaseModel):
    unit: str = "QuakeNotify-1"
    timestamp: int = 0
    peak_g: float | None = Field(default=None, ge=0, le=16)  # puncak percepatan dari ESP

class SettingsPayload(BaseModel):
    wa_mode: str | None = None
    wa_sr_delta: float | None = Field(default=None, ge=0.1, le=5)   # selisih SR minimum
    wa_interval_s: int | None = Field(default=None, ge=5, le=3600)  # jeda minimum antar WA, detik

class RecipientPayload(BaseModel):
    name: str
    chat_id: str
    type: str = "personal"  # personal | group

_wa_tasks = set()  # simpan referensi task supaya tidak di-GC sebelum selesai


@app.post("/api/alert")
async def receive_alert(payload: AlertPayload):
    now = datetime.now(WIB).strftime("%Y-%m-%d %H:%M:%S")
    event = add_event(payload.unit, now, payload.peak_g)
    await broadcast({"type": "alert", "event": event})
    # WA dikirim di latar: ESP timeout ~5s, kalau ditunggu ESP retry -> event dobel
    task = asyncio.create_task(send_wa_alert(payload.unit, now, event["scale"]))
    _wa_tasks.add(task)
    task.add_done_callback(_wa_tasks.discard)
    return {"status": "ok", "event": event}


async def send_wa_alert(unit: str, now: str, scale=None):
    cfg = get_settings()
    if not should_send_wa(cfg, scale["sr"] if scale else None, time.time(), wa_state):
        print(f"[WA] dilewati (mode {cfg['wa_mode']}, SR {scale['sr'] if scale else '?'})")
        return
    recipients = get_recipients()
    headers = {"X-Api-Key": WAHA_API_KEY}
    text = (
        f"🚨 *PERINGATAN GEMPA*\n\n"
        f"Terdeteksi getaran pada:\n"
        f"📅 {now} WIB\n"
        f"📍 Sensor: {unit}\n"
        + (f"📈 Perkiraan: {scale['sr']} SR · MMI {scale['mmi_label']}\n" if scale else "")
        + "\n"
        "Harap waspada dan ikuti prosedur keselamatan."
    )
    async with httpx.AsyncClient() as client:
        async def send_one(r):
            try:
                await client.post(f"{WAHA_URL}/api/sendText", headers=headers, json={
                    "session": WAHA_SESSION,
                    "chatId": build_chat_id(r),
                    "text": text
                }, timeout=10)
            except Exception as e:
                print(f"[WA] Gagal kirim ke {r['chat_id']}: {e}")

        await asyncio.gather(*[send_one(r) for r in recipients], return_exceptions=True)

@app.get("/api/settings")
def read_settings():
    return get_settings()

@app.put("/api/settings")
def update_settings(payload: SettingsPayload):
    if payload.wa_mode is not None and payload.wa_mode not in WA_MODES:
        raise HTTPException(status_code=422, detail=f"wa_mode harus salah satu dari {list(WA_MODES)}")
    return set_settings(payload.model_dump())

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

@app.get("/api/waha/status")
async def waha_status():
    headers = {"X-Api-Key": WAHA_API_KEY}
    try:
        async with httpx.AsyncClient() as client:
            r = await client.get(f"{WAHA_URL}/api/sessions", headers=headers, timeout=5)
        r.raise_for_status()
        sessions = r.json()
        for s in sessions:
            if s.get("name") == WAHA_SESSION:
                status = s.get("status", "UNKNOWN")
                me = s.get("me", {})
                return {
                    "status": status,
                    "session": WAHA_SESSION,
                    "phone": me.get("id", "").replace("@c.us", "") if me else ""
                }
        return {"status": "NOT_FOUND", "session": WAHA_SESSION, "phone": ""}
    except httpx.RequestError as e:
        print(f"[WAHA] Status check gagal: {e}")
        return {"status": "UNREACHABLE", "session": WAHA_SESSION, "phone": ""}
    except httpx.HTTPStatusError as e:
        print(f"[WAHA] Status HTTP error {e.response.status_code}")
        return {"status": "ERROR", "session": WAHA_SESSION, "phone": ""}

@app.get("/api/groups/search")
async def search_groups(q: str = ""):
    headers = {"X-Api-Key": WAHA_API_KEY}
    try:
        async with httpx.AsyncClient() as client:
            r = await client.get(
                f"{WAHA_URL}/api/{WAHA_SESSION}/groups?exclude=participants",
                headers=headers, timeout=15
            )
        r.raise_for_status()
    except httpx.RequestError as e:
        print(f"[GROUPS] Koneksi ke Waha gagal: {e}")
        raise HTTPException(status_code=503, detail={"error": "waha_unreachable", "detail": str(e)})
    except httpx.HTTPStatusError as e:
        print(f"[GROUPS] Waha error {e.response.status_code}: {e.response.text}")
        raise HTTPException(status_code=502, detail={"error": "waha_error", "detail": f"Waha returned {e.response.status_code}"})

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
    if not code:
        raise HTTPException(status_code=400, detail={"error": "invalid_code", "detail": "Code tidak boleh kosong"})
    headers = {"X-Api-Key": WAHA_API_KEY}
    try:
        async with httpx.AsyncClient() as client:
            r = await client.post(
                f"{WAHA_URL}/api/{WAHA_SESSION}/groups/join",
                headers=headers,
                json={"code": code},
                timeout=15
            )
        r.raise_for_status()
    except httpx.RequestError as e:
        print(f"[GROUPS] Koneksi ke Waha gagal: {e}")
        raise HTTPException(status_code=503, detail={"error": "waha_unreachable", "detail": str(e)})
    except httpx.HTTPStatusError as e:
        print(f"[GROUPS] Join gagal {e.response.status_code}: {e.response.text}")
        raise HTTPException(status_code=502, detail={"error": "join_failed", "detail": f"Waha returned {e.response.status_code}"})

    data = r.json()
    return {"id": data.get("id"), "status": "ok"}

@app.post("/api/test")
async def test_wa():
    recipients = get_recipients()
    if not recipients:
        return {"status": "no recipients"}
    headers = {"X-Api-Key": WAHA_API_KEY}
    async with httpx.AsyncClient() as client:
        async def send_test(r):
            try:
                await client.post(f"{WAHA_URL}/api/sendText", headers=headers, json={
                    "session": WAHA_SESSION,
                    "chatId": build_chat_id(r),
                    "text": "✅ QuakeNotify test — sistem aktif dan terhubung."
                }, timeout=10)
            except Exception as e:
                print(f"[WA] Gagal kirim ke {r['chat_id']}: {e}")

        await asyncio.gather(*[send_test(r) for r in recipients], return_exceptions=True)
    return {"status": "sent", "count": len(recipients)}

class SensorPayload(BaseModel):
    lat: float = Field(ge=-90, le=90)
    lng: float = Field(ge=-180, le=180)

@app.get("/api/sensors")
def list_sensors():
    return get_sensors()

@app.put("/api/sensors/{unit}")
def update_sensor(unit: str, payload: SensorPayload):
    return set_sensor(unit, payload.lat, payload.lng)

class ReadingPayload(BaseModel):
    unit: str = "QuakeNotify-1"
    x: int = Field(ge=0, le=4095)
    y: int = Field(ge=0, le=4095)
    z: int = Field(ge=0, le=4095)
    delta: int = Field(default=0, ge=0)
    base: list[int] = Field(default_factory=list, max_length=3)  # baseline x,y,z hasil kalibrasi
    thr: int | None = None                                      # ambang alarm (hitungan)

@app.post("/api/reading")
async def receive_reading(payload: ReadingPayload):
    # bacaan mentah sensor untuk kalibrasi di dashboard: disiarkan lewat WS, tidak disimpan
    await broadcast({"type": "reading", **payload.model_dump(), "ts": time.time()})
    return {"status": "ok"}

@app.websocket("/ws")
async def websocket_endpoint(ws: WebSocket):
    await ws.accept()
    clients.append(ws)
    try:
        while True:
            await ws.receive_text()
    except WebSocketDisconnect:
        try:
            clients.remove(ws)
        except ValueError:
            pass

app.mount("/", StaticFiles(directory="/web", html=True), name="web")
