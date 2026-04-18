# External Integrations

**Analysis Date:** 2026-04-18

## APIs & External Services

**WhatsApp Messaging:**
- Waha (WhatsApp HTTP API) - Sends WhatsApp notifications to registered recipients and groups
  - SDK/Client: `httpx.AsyncClient` (async HTTP POST to `/api/sendText`)
  - Auth: `X-Api-Key` header with value from env var `WAHA_API_KEY`
  - Base URL: env var `WAHA_URL` (default: `http://waha:3000`, Docker internal network)
  - Session: env var `WAHA_SESSION` (default: `default`)
  - Endpoints used:
    - `POST /api/sendText` — send message to personal or group chat
    - `GET /api/{session}/groups?exclude=participants` — list all joined groups
    - `POST /api/{session}/groups/join` — join group via invite code
  - Docker image: `devlikeapro/waha:noweb-arm` (ARM64, noweb engine — no Puppeteer/Chromium)
  - Dashboard: `http://localhost:3000/dashboard` (scan QR once to connect WA session)

**CDN Assets (frontend only, no API key required):**
- Tailwind CSS CDN (`cdn.tailwindcss.com`) - CSS framework, loaded at browser runtime
- Alpine.js CDN (`cdn.jsdelivr.net/npm/alpinejs@3.x.x`) - JS framework, loaded at browser runtime
- Google Fonts CDN (`fonts.googleapis.com`) - Share Tech Mono + Barlow Condensed

## Data Storage

**Databases:**
- SQLite (via Python stdlib `sqlite3`)
  - Connection: env var `DB_PATH` (default: `/data/quakenotify.db`)
  - Client: Raw SQL, no ORM — wrapper in `server/database.py`
  - Tables:
    - `events` — seismic event log (id, unit TEXT, detected_at TEXT)
    - `recipients` — WhatsApp notification targets (id, name TEXT, chat_id TEXT UNIQUE, type TEXT)
  - Persistence: Docker volume mount `./data:/data`

**File Storage:**
- Local filesystem only — static web assets mounted as Docker volume (`./web:/web`)

**Caching:**
- None — in-memory only (`clients: list[WebSocket]` for active WS connections)

## Authentication & Identity

**Auth Provider:**
- None — no user authentication on the FastAPI server
- CORS is fully open (`allow_origins=["*"]`) in `server/main.py`
- Waha protected by API key (`WAHA_API_KEY`) and dashboard credentials (username/password in `docker-compose.yml`)

## Monitoring & Observability

**Error Tracking:**
- None — errors printed to stdout via `print()` in `server/main.py`

**Logs:**
- Server: stdout/stderr via Docker (`docker compose logs -f server`)
- Firmware: Serial output at 115200 baud (`pio device monitor`)

## CI/CD & Deployment

**Hosting:**
- Docker Compose on a single host (local network, direct IP access from ESP32)
- No cloud deployment detected

**CI Pipeline:**
- None detected

## Environment Configuration

**Required env vars (server):**
- `WAHA_URL` — Waha container base URL (default: `http://waha:3000`)
- `WAHA_SESSION` — WhatsApp session name (default: `default`)
- `WAHA_API_KEY` — API key for Waha authentication (default: `quakenotify`)
- `DB_PATH` — SQLite file path (default: `/data/quakenotify.db`)

**Required env vars (Waha container):**
- `WHATSAPP_API_KEY` — sets Waha API key
- `WAHA_DASHBOARD_USERNAME` — Waha dashboard login
- `WAHA_DASHBOARD_PASSWORD` — Waha dashboard password
- `NOWEB_STORE_ENABLED` — enables persistent session storage

**Secrets location:**
- All credentials set inline in `docker-compose.yml` (no separate secrets management)
- `.env.example` documents server-side vars only

## Webhooks & Callbacks

**Incoming:**
- `POST /api/alert` — called by ESP32 firmware when seismic event detected
  - Payload: `{"unit": "QuakeNotify-1", "timestamp": <millis>}`
  - Triggers: SQLite insert, WebSocket broadcast to all dashboard clients, Waha WA send

**Outgoing:**
- Waha API calls from server on each alert (rate-limited by 30s cooldown via `WA_COOLDOWN`)

## Hardware Integration

**ESP32 Firmware → Server:**
- Protocol: HTTP POST (plain HTTP, no TLS)
- Target: `SERVER_URL` hardcoded in `firmware/src/main.cpp` (e.g., `http://192.168.18.97:8000/api/alert`)
- Library: Arduino `HTTPClient.h` + `ArduinoJson` 7.x
- Trigger: GPIO 34 ADC reads > threshold 800 for 3 consecutive 50ms polls, with 2000ms debounce

**Server → Browser:**
- Protocol: WebSocket (`/ws` endpoint)
- Reconnect: Auto-reconnect every 3000ms on disconnect (client-side in `web/index.html`)
- Message format: `{"type": "alert", "event": {"id": N, "unit": "...", "detected_at": "..."}}`

---

*Integration audit: 2026-04-18*
