# Architecture

**Analysis Date:** 2026-04-18

## Pattern Overview

**Overall:** Event-Driven IoT Pipeline with Real-Time Push

**Key Characteristics:**
- Hardware sensor triggers HTTP POST to server; no polling from server to device
- Server fans out each alert simultaneously to WebSocket clients (browser) and WhatsApp recipients
- No service layer abstraction — logic lives directly in FastAPI route handlers
- Single-process server handles HTTP, WebSocket, and external HTTP calls in one asyncio event loop
- Frontend is a zero-build SPA; state management is Alpine.js reactive object

## Layers

**Firmware (Edge):**
- Purpose: Read physical sensor signal, debounce, send HTTP alert
- Location: `firmware/src/main.cpp`
- Contains: Arduino setup/loop, ADC read, WiFi management, HTTP POST
- Depends on: WiFi, HTTPClient, ArduinoJson (PlatformIO libs)
- Used by: Nothing — this is the event source

**Server (API + Broker):**
- Purpose: Receive alerts, persist to DB, fan out to WebSocket clients and WhatsApp
- Location: `server/main.py`
- Contains: FastAPI routes, WebSocket connection manager, Waha HTTP client calls, WA cooldown logic
- Depends on: `server/database.py`, Waha container at `WAHA_URL`
- Used by: ESP32 (POST /api/alert), browser (WebSocket /ws, REST /api/*)

**Database (Persistence):**
- Purpose: Store event history and WA recipients
- Location: `server/database.py`
- Contains: SQLite wrapper functions — no ORM, raw sqlite3 with Row factory
- Depends on: SQLite file at `DB_PATH` (`/data/quakenotify.db`)
- Used by: `server/main.py` exclusively

**Frontend (Dashboard):**
- Purpose: Live monitoring display and recipient management
- Location: `web/index.html`
- Contains: Alpine.js app(), WebSocket client, REST API calls, Canvas seismograph, all CSS
- Depends on: Server REST API and WebSocket `/ws`
- Used by: Operators via browser

**WhatsApp Gateway (Waha):**
- Purpose: Send WhatsApp messages via the `devlikeapro/waha` service
- Location: External container, session data at `waha-data/`
- Contains: WA session, QR auth state
- Depends on: Linked WhatsApp account (session `6282119661621`)
- Used by: `server/main.py` via `httpx.AsyncClient` POST to `/api/sendText`

## Data Flow

**Alert Flow (hardware trigger):**

1. Buzzer output voltage detected on ESP32 `GPIO_34` via ADC (analog read every 50ms)
2. ADC value `> ADC_THRESHOLD (800)` increments `confirmCount`; must reach `CONFIRM_COUNT (3)` consecutively
3. Debounce: minimum `DEBOUNCE_MS (2000ms)` between triggers
4. ESP32 sends `HTTP POST /api/alert` with `{"unit": "QuakeNotify-1", "timestamp": millis()}`
5. FastAPI `receive_alert()` calls `add_event()` → writes row to `events` table in SQLite
6. `broadcast()` iterates `clients[]` list, sends `{"type": "alert", "event": {...}}` to each WebSocket
7. If WA cooldown elapsed (`WA_COOLDOWN = 30s`), iterates `recipients` from DB, sends `POST /api/sendText` to Waha for each recipient via `httpx.AsyncClient`

**Dashboard Initialization:**

1. Browser loads `web/index.html` served as static files from FastAPI mount at `/`
2. Alpine.js `init()` fires: parallel fetch `/api/events` and `/api/recipients`
3. `connectWs()` opens WebSocket to `ws://{host}/ws`
4. Server appends WebSocket to `clients[]` list
5. All subsequent alerts arrive via WebSocket without page reload

**WebSocket Connection Management:**

- `clients: list[WebSocket]` is a module-level mutable list in `server/main.py`
- On disconnect: client removed from list inside `broadcast()` (exception catch) or `websocket_endpoint()` disconnect handler
- Reconnect: frontend retries after 3000ms on close

**State Management (Frontend):**
- Single Alpine.js `app()` object holds all reactive state: `events[]`, `recipients[]`, `online`, `lastEvent`, `alertFlash`, form fields
- No external state library; computed properties (`todayCount`, `lastEventTime`) are Alpine getters

## Key Abstractions

**AlertPayload (Pydantic model):**
- Purpose: Validates ESP32 POST body
- Location: `server/main.py` line 39
- Pattern: Pydantic BaseModel with defaults — `unit` defaults to `"QuakeNotify-1"`, `timestamp` to `0`

**RecipientPayload (Pydantic model):**
- Purpose: Validates recipient creation body
- Location: `server/main.py` line 43
- Pattern: `type` field discriminates `personal` vs `group` routing for chat_id suffix logic

**build_chat_id() helper:**
- Purpose: Normalizes WA chat ID format — appends `@c.us` for personal if missing, passes group IDs as-is
- Location: `server/main.py` line 33

**database.py functions:**
- Pattern: Each function opens its own connection via `get_conn()`, no connection pooling. Transactions via `with get_conn() as conn` context manager.
- Functions: `init_db`, `add_event`, `get_events`, `get_recipients`, `add_recipient`, `delete_recipient`

**Seismograph (Canvas):**
- Purpose: Visual waveform animation simulating seismic activity
- Location: `web/index.html` script block, `drawSeismo()` function
- Pattern: requestAnimationFrame loop, maintains `seismoData[]` ring buffer of canvas width. Normal mode: low-amplitude sine noise. Alert mode: high-amplitude random noise for 3 seconds.

## Entry Points

**ESP32 Firmware:**
- Location: `firmware/src/main.cpp`
- Triggers: Power-on; `setup()` runs once, `loop()` runs indefinitely at ~50ms intervals
- Responsibilities: Sensor read, debounce, WiFi management, HTTP alert dispatch

**FastAPI Application:**
- Location: `server/main.py`, ASGI app `app = FastAPI(...)`
- Triggers: `uvicorn main:app` via `server/Dockerfile` CMD
- Responsibilities: All HTTP routes, WebSocket endpoint, static file serving, DB init on startup

**Docker Compose:**
- Location: `docker-compose.yml`
- Triggers: `docker compose up -d`
- Responsibilities: Orchestrates `server` (port 8000) and `waha` (port 3000) containers, mounts `./data` and `./web` as volumes

**Dashboard SPA:**
- Location: `web/index.html`
- Triggers: Browser navigation to `http://localhost:8000`
- Responsibilities: Alpine.js `init()` bootstraps data fetch + WebSocket, renders reactive UI

## Error Handling

**Strategy:** Best-effort with silent failure for non-critical paths; no global error middleware.

**Patterns:**
- WA send failures: `try/except` per recipient in loop, logs `[WA] Gagal kirim ke {chat_id}: {e}` to stdout, continues to next recipient
- WebSocket broadcast failures: exception in `broadcast()` removes dead client from list, continues
- WiFi disconnected on firmware: `sendAlert()` returns early with `[WARN]` serial log, no retry
- ESP32 WiFi connect: 20 attempts × 500ms = 10s timeout, continues without WiFi if exhausted

## Cross-Cutting Concerns

**Logging:** `print()` to stdout — prefixed with `[WA]`, `[HTTP]`, `[ADC]`, `[ALERT]`. No structured logging library. Docker captures stdout via `docker compose logs`.

**Validation:** Pydantic models on POST bodies only (`AlertPayload`, `RecipientPayload`). No validation on GET query params.

**Authentication:** None on server API. Waha API protected by `X-Api-Key: quakenotify` header sent by server.

**WA Rate Limiting:** In-memory `last_wa_sent` float + `WA_COOLDOWN = 30` seconds. Resets on container restart.

---

*Architecture analysis: 2026-04-18*
