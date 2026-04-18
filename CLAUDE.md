# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

QuakeNotify adalah sistem monitoring gempa IoT sederhana:
- **Sensor getar** (kontak mekanik) → **Buzzer** → **ESP32** baca pin GPIO → kirim HTTP ke server
- **Server** (FastAPI) terima alert → simpan ke SQLite → kirim WA via Waha
- **Dashboard** (single-page HTML) untuk live monitoring dan manajemen penerima WA

## Commands

### Firmware (ESP32)

```bash
cd firmware

# Compile
pio run

# Upload ke ESP32 (port: /dev/cu.SLAB_USBtoUART)
pio run --target upload

# Monitor serial
pio device monitor

# Compile + upload + monitor sekaligus
pio run --target upload && pio device monitor
```

### Server & Dashboard

```bash
# Jalankan semua (server + waha)
docker compose up -d

# Build ulang setelah ubah server/
docker compose up --build -d

# Lihat log server
docker compose logs -f server

# Lihat log waha
docker compose logs -f waha

# Stop semua
docker compose down
```

### Test Alert Manual (simulasi trigger dari ESP32)

```bash
curl -X POST http://localhost:8000/api/alert \
  -H "Content-Type: application/json" \
  -d '{"unit": "QuakeNotify-1"}'
```

## Architecture

### Data Flow

```
GPIO 4 (HIGH saat buzzer aktif)
    → ESP32 deteksi rising edge
    → HTTP POST /api/alert {unit, timestamp}
    → FastAPI simpan ke SQLite (events table)
    → Broadcast via WebSocket ke semua browser yang buka dashboard
    → HTTP POST ke Waha /api/sendText untuk setiap recipient
```

### Server (`server/`)

- `main.py` — FastAPI app. Tiga tanggung jawab: terima alert dari ESP32, broadcast WebSocket ke browser, kirim WA via Waha. Static files (`web/`) di-serve dari mount `/`.
- `database.py` — SQLite wrapper tipis. Dua tabel: `events` (riwayat alert) dan `recipients` (nomor WA tujuan).
- Database persistent di volume `./data/quakenotify.db`.

### Frontend (`web/index.html`)

Single HTML file, Alpine.js + Tailwind CDN. Tidak ada build step. WebSocket ke `/ws` untuk live update alert tanpa reload.

### Waha (WhatsApp)

Container `devlikeapro/waha:noweb-arm` (ARM64 untuk Apple Silicon). Setelah `docker compose up`, buka `http://localhost:3000/dashboard` dan scan QR WA sekali. Session tersimpan di `./waha-data/`.

Format nomor WA: `628xxxxxxx` (tanpa `+`, tanpa spasi).

**Group ID yang sudah diketahui:**
- INFOBLAST: `120363424388370982@g.us`

**Waha credentials:**
- API Key: `quakenotify`
- Dashboard: `http://localhost:3000/dashboard` (user: quakenotify / pass: quakenotify)
- Session WA: nomor `6282119661621` (Agung Julian Perkasa)

### Firmware (`firmware/src/main.cpp`)

- Pin `GPIO_4` dibaca setiap 50ms
- Deteksi rising edge (LOW → HIGH) dengan debounce 500ms
- Buzzer output 0.7V — **perlu voltage divider atau transistor** sebelum masuk GPIO ESP32 (GPIO butuh min 2.5V untuk baca HIGH)
- Config WiFi dan `SERVER_URL` hardcoded di atas file, ganti sebelum upload

## Environment Variables

Lihat `.env.example`. Variable yang perlu diset:
- `WAHA_URL` — default `http://waha:3000` (sudah benar untuk docker compose)
- `WAHA_SESSION` — default `default`
- `DB_PATH` — default `/data/quakenotify.db`

<!-- GSD:project-start source:PROJECT.md -->
## Project

**QuakeNotify**

QuakeNotify adalah sistem monitoring gempa IoT berbasis ESP32 yang mengirim notifikasi WhatsApp secara otomatis saat sensor getar aktif. Server berjalan di PC via Docker, firmware di-flash ke ESP32, dan dashboard web diakses lewat browser. Tujuan milestone ini: sistem stabil dipakai dan mudah diinstall oleh orang non-tech di Windows.

**Core Value:** Alert WhatsApp terkirim setiap kali sensor getar aktif — tanpa putus, tanpa perlu intervensi manual.

### Constraints

- **Platform**: Windows target untuk server — Docker Desktop + WSL2
- **User skill**: Non-tech — installer harus minimal terminal, maksimal double-click
- **Hardware**: ESP32 dev board + sensor getar mekanik (buzzer output ~0.7V via voltage divider)
- **WA Gateway**: Waha `noweb-arm` image — perlu emulasi ARM di Windows Docker
- **Firmware**: PlatformIO untuk compile+upload — masih butuh developer untuk flash pertama kali
<!-- GSD:project-end -->

<!-- GSD:stack-start source:codebase/STACK.md -->
## Technology Stack

## Languages
- Python 3.12 - Server/backend (`server/main.py`, `server/database.py`)
- C++ (Arduino framework) - ESP32 firmware (`firmware/src/main.cpp`)
- HTML/CSS/JavaScript - Frontend dashboard (`web/index.html`)
- None
## Runtime
- Python 3.12-slim (Docker container via `server/Dockerfile`)
- ESP32 microcontroller running Arduino framework (PlatformIO)
- Browser (no build step for frontend — CDN-only)
- pip (Python) — `server/requirements.txt` present, no lockfile
- PlatformIO — `firmware/platformio.ini` manages C++ library dependencies
- No Node.js/npm — frontend uses CDN assets only
## Frameworks
- FastAPI 0.115.0 - HTTP API + WebSocket server (`server/main.py`)
- Uvicorn 0.30.6 (standard extras) - ASGI server, runs FastAPI
- Arduino (via PlatformIO espressif32) - Firmware framework for ESP32
- Alpine.js 3.x (CDN: `cdn.jsdelivr.net`) - Reactive UI without build step
- Tailwind CSS (CDN: `cdn.tailwindcss.com`) - Utility-first CSS
- Google Fonts (CDN) - Share Tech Mono, Barlow Condensed typefaces
- Canvas API (native browser) - Seismograph animation
- None detected
- PlatformIO - ESP32 firmware compile, upload, monitor
- Docker Compose - Container orchestration for server + Waha
- No build step for Python server or frontend
## Key Dependencies
- `fastapi==0.115.0` - Core web framework; WebSocket support for live dashboard
- `uvicorn[standard]==0.30.6` - ASGI server; `[standard]` includes websockets extras
- `websockets==12.0` - WebSocket protocol support
- `httpx==0.27.2` - Async HTTP client; used to call Waha API from server
- `pydantic==2.9.2` - Request body validation (AlertPayload, RecipientPayload models)
- `bblanchon/ArduinoJson@^7.0.0` - JSON serialization in firmware for HTTP POST body
- `sqlite3` (Python stdlib) - Database, no ORM, raw SQL via `server/database.py`
- `os` (Python stdlib) - Environment variable access
- `WiFi.h`, `HTTPClient.h` (Arduino SDK) - Network connectivity in firmware
## Configuration
- Configured via environment variables in `docker-compose.yml`
- Key vars: `WAHA_URL`, `WAHA_SESSION`, `WAHA_API_KEY`, `DB_PATH`
- `.env.example` present with 3 vars; no `.env` committed
- Firmware config is hardcoded constants at top of `firmware/src/main.cpp` (WIFI_SSID, WIFI_PASSWORD, SERVER_URL) — must be changed before upload
- `server/Dockerfile` - Python 3.12-slim, copies requirements + source, runs uvicorn
- `docker-compose.yml` - Two services: `server` (port 8000) and `waha` (port 3000)
- `firmware/platformio.ini` - Board: esp32dev, upload port: /dev/cu.SLAB_USBtoUART, baud: 115200
## Platform Requirements
- Docker + Docker Compose (for server + Waha)
- PlatformIO CLI (for firmware)
- ESP32 dev board connected via USB (Silicon Labs CP210x driver: /dev/cu.SLAB_USBtoUART)
- macOS (upload port path is macOS-specific)
- Docker Compose (single host deployment)
- Persistent volume at `./data/quakenotify.db` (SQLite)
- Persistent volume at `./waha-data/` (WhatsApp session storage)
- ARM64 host required for Waha image (`devlikeapro/waha:noweb-arm`)
<!-- GSD:stack-end -->

<!-- GSD:conventions-start source:CONVENTIONS.md -->
## Conventions

## Naming Patterns
- Python: `snake_case.py` — e.g., `main.py`, `database.py`
- C++ firmware: single file `main.cpp` under `src/`
- Frontend: single `index.html` under `web/`
- `snake_case` for all functions — e.g., `get_conn()`, `add_event()`, `init_db()`, `build_chat_id()`
- Verb prefix pattern: `get_`, `add_`, `delete_`, `init_`, `build_`
- `camelCase` for firmware functions — e.g., `connectWifi()`, `sendAlert()`
- Standard Arduino entry points: `setup()`, `loop()`
- `camelCase` for all methods — e.g., `loadEvents()`, `addRecipient()`, `connectWs()`, `triggerAlert()`, `showToast()`
- Verb prefix pattern: `load*`, `add*`, `delete*`, `connect*`, `trigger*`, `show*`, `search*`, `join*`, `simulate*`
- `snake_case` for local and module-level vars — e.g., `last_wa_sent`, `now_ts`, `chat_id`
- Constants: `UPPER_SNAKE_CASE` — e.g., `WA_COOLDOWN`, `WAHA_URL`, `WAHA_SESSION`, `DB_PATH`
- `#define` constants: `UPPER_SNAKE_CASE` — e.g., `PIN_BUZZER`, `DEBOUNCE_MS`, `ADC_THRESHOLD`, `CONFIRM_COUNT`
- Module-level state: `camelCase` — e.g., `lastState`, `lastTrigger`, `confirmCount`
- `camelCase` for all variables — e.g., `seismoData`, `alertMode`, `animFrame`
- `UPPER_CASE` for top-level constants — e.g., `TODAY`
- `PascalCase` with `Payload` suffix — e.g., `AlertPayload`, `RecipientPayload`
## Code Style
- No linter config file detected — style is informal/consistent by convention
- 4-space indentation
- Single blank line between top-level function definitions
- Imports grouped: stdlib → third-party → local (observed in `main.py`)
- 2-space indentation inside functions
- Visual alignment of assignments using spaces for readability:
- Section dividers using `// ── Label ──` comment style
- 2-space indentation
- No build step, no bundler, no transpiler — plain vanilla JS in `<script>` tags
- Alpine.js state managed via `x-data="app()"` function returning an object literal
## Import Organization
#include <Arduino.h>     // Core first
#include <WiFi.h>        // Platform libs
#include <HTTPClient.h>
#include <ArduinoJson.h> // Third-party libs last
## Error Handling
- HTTP calls to Waha wrapped in `try/except Exception as e` with `print()` logging:
- WebSocket disconnection caught with `except WebSocketDisconnect` and client removed from list
- No custom exception classes — bare `Exception` catches used throughout
- Database errors not explicitly caught — SQLite exceptions propagate to FastAPI (returns 500)
- No HTTP error status checking on Waha responses (only checked for `data.id` presence in join endpoint)
- WiFi failure handled with fallback: continues without WiFi
- HTTP POST result checked via return code `int code = http.POST(body)` but not validated for success
- No retry logic on failed HTTP sends
- No try/catch used — fetch calls assume success
- Form validation is inline guard returns:
- Error state shown via `formError` bound string variable
- API errors checked via `res.ok` boolean, no status code inspection
## Logging
- `print()` used exclusively — no logging framework
- Consistent prefix format for context:
- Pattern: `print(f"[PREFIX] message: {variable}")`
- `Serial.printf()` for formatted output
- `Serial.println()` for single-line messages
- Consistent log prefix: `[ALERT]`, `[HTTP]`, `[ADC]`, `[WARN]`
## Comments
- Inline comments for context: `# response adalah object {id: {...}} bukan array`
- No docstrings on functions — lean style
- Inline comments on configuration values: `# detik minimum antar WA`
- Section separators: `// ── Konfigurasi ──`, `// ── State ──`, `// ── Fungsi ──`
- Inline hardware notes: `// GPIO 34 input-only pin — tidak perlu pinMode`
- `#define` comments explain hardware reason
- Minimal comments — self-describing variable names used instead
- Section markers in HTML via `<!-- SECTION NAME -->` comments
## Function Design
- Functions are short and single-purpose (3-15 lines typical)
- Database functions follow exact CRUD pattern — each does one thing
- Async functions used only where I/O requires it (`async def` for routes with `httpx` or WebSocket)
- Sync `def` for pure DB operations that use SQLite (blocking but acceptable at this scale)
- Two functions only: `connectWifi()` and `sendAlert()` — keeping firmware minimal
- All state in global variables (Arduino idiom)
- Alpine.js component methods average 5-10 lines
- Async/await used for all fetch calls
- Computed properties via `get` keyword:
## Module Design
- Two modules only: `main.py` (FastAPI app + routes) and `database.py` (SQLite layer)
- `database.py` exports plain functions (no class wrappers)
- `main.py` imports individual functions explicitly — no wildcard imports
- Single `index.html` — all CSS, HTML, and JS in one file
- No module system — CDN-loaded Alpine.js and Tailwind
## Pydantic Model Conventions
- All request bodies use `BaseModel` subclasses with `Payload` suffix
- Default values provided where sensor/client may omit fields
- Type annotations always present
## Database Layer Conventions
- All DB functions return `dict` or `list[dict]` — never raw `sqlite3.Row`
- Context manager (`with`) used for all connections (auto-commit/rollback)
- New connection per call (no connection pooling — acceptable for SQLite)
- Return value includes all inserted fields for immediate use by caller
<!-- GSD:conventions-end -->

<!-- GSD:architecture-start source:ARCHITECTURE.md -->
## Architecture

## Pattern Overview
- Hardware sensor triggers HTTP POST to server; no polling from server to device
- Server fans out each alert simultaneously to WebSocket clients (browser) and WhatsApp recipients
- No service layer abstraction — logic lives directly in FastAPI route handlers
- Single-process server handles HTTP, WebSocket, and external HTTP calls in one asyncio event loop
- Frontend is a zero-build SPA; state management is Alpine.js reactive object
## Layers
- Purpose: Read physical sensor signal, debounce, send HTTP alert
- Location: `firmware/src/main.cpp`
- Contains: Arduino setup/loop, ADC read, WiFi management, HTTP POST
- Depends on: WiFi, HTTPClient, ArduinoJson (PlatformIO libs)
- Used by: Nothing — this is the event source
- Purpose: Receive alerts, persist to DB, fan out to WebSocket clients and WhatsApp
- Location: `server/main.py`
- Contains: FastAPI routes, WebSocket connection manager, Waha HTTP client calls, WA cooldown logic
- Depends on: `server/database.py`, Waha container at `WAHA_URL`
- Used by: ESP32 (POST /api/alert), browser (WebSocket /ws, REST /api/*)
- Purpose: Store event history and WA recipients
- Location: `server/database.py`
- Contains: SQLite wrapper functions — no ORM, raw sqlite3 with Row factory
- Depends on: SQLite file at `DB_PATH` (`/data/quakenotify.db`)
- Used by: `server/main.py` exclusively
- Purpose: Live monitoring display and recipient management
- Location: `web/index.html`
- Contains: Alpine.js app(), WebSocket client, REST API calls, Canvas seismograph, all CSS
- Depends on: Server REST API and WebSocket `/ws`
- Used by: Operators via browser
- Purpose: Send WhatsApp messages via the `devlikeapro/waha` service
- Location: External container, session data at `waha-data/`
- Contains: WA session, QR auth state
- Depends on: Linked WhatsApp account (session `6282119661621`)
- Used by: `server/main.py` via `httpx.AsyncClient` POST to `/api/sendText`
## Data Flow
- `clients: list[WebSocket]` is a module-level mutable list in `server/main.py`
- On disconnect: client removed from list inside `broadcast()` (exception catch) or `websocket_endpoint()` disconnect handler
- Reconnect: frontend retries after 3000ms on close
- Single Alpine.js `app()` object holds all reactive state: `events[]`, `recipients[]`, `online`, `lastEvent`, `alertFlash`, form fields
- No external state library; computed properties (`todayCount`, `lastEventTime`) are Alpine getters
## Key Abstractions
- Purpose: Validates ESP32 POST body
- Location: `server/main.py` line 39
- Pattern: Pydantic BaseModel with defaults — `unit` defaults to `"QuakeNotify-1"`, `timestamp` to `0`
- Purpose: Validates recipient creation body
- Location: `server/main.py` line 43
- Pattern: `type` field discriminates `personal` vs `group` routing for chat_id suffix logic
- Purpose: Normalizes WA chat ID format — appends `@c.us` for personal if missing, passes group IDs as-is
- Location: `server/main.py` line 33
- Pattern: Each function opens its own connection via `get_conn()`, no connection pooling. Transactions via `with get_conn() as conn` context manager.
- Functions: `init_db`, `add_event`, `get_events`, `get_recipients`, `add_recipient`, `delete_recipient`
- Purpose: Visual waveform animation simulating seismic activity
- Location: `web/index.html` script block, `drawSeismo()` function
- Pattern: requestAnimationFrame loop, maintains `seismoData[]` ring buffer of canvas width. Normal mode: low-amplitude sine noise. Alert mode: high-amplitude random noise for 3 seconds.
## Entry Points
- Location: `firmware/src/main.cpp`
- Triggers: Power-on; `setup()` runs once, `loop()` runs indefinitely at ~50ms intervals
- Responsibilities: Sensor read, debounce, WiFi management, HTTP alert dispatch
- Location: `server/main.py`, ASGI app `app = FastAPI(...)`
- Triggers: `uvicorn main:app` via `server/Dockerfile` CMD
- Responsibilities: All HTTP routes, WebSocket endpoint, static file serving, DB init on startup
- Location: `docker-compose.yml`
- Triggers: `docker compose up -d`
- Responsibilities: Orchestrates `server` (port 8000) and `waha` (port 3000) containers, mounts `./data` and `./web` as volumes
- Location: `web/index.html`
- Triggers: Browser navigation to `http://localhost:8000`
- Responsibilities: Alpine.js `init()` bootstraps data fetch + WebSocket, renders reactive UI
## Error Handling
- WA send failures: `try/except` per recipient in loop, logs `[WA] Gagal kirim ke {chat_id}: {e}` to stdout, continues to next recipient
- WebSocket broadcast failures: exception in `broadcast()` removes dead client from list, continues
- WiFi disconnected on firmware: `sendAlert()` returns early with `[WARN]` serial log, no retry
- ESP32 WiFi connect: 20 attempts × 500ms = 10s timeout, continues without WiFi if exhausted
## Cross-Cutting Concerns
<!-- GSD:architecture-end -->

<!-- GSD:skills-start source:skills/ -->
## Project Skills

No project skills found. Add skills to any of: `.claude/skills/`, `.agents/skills/`, `.cursor/skills/`, or `.github/skills/` with a `SKILL.md` index file.
<!-- GSD:skills-end -->

<!-- GSD:workflow-start source:GSD defaults -->
## GSD Workflow Enforcement

Before using Edit, Write, or other file-changing tools, start work through a GSD command so planning artifacts and execution context stay in sync.

Use these entry points:
- `/gsd-quick` for small fixes, doc updates, and ad-hoc tasks
- `/gsd-debug` for investigation and bug fixing
- `/gsd-execute-phase` for planned phase work

Do not make direct repo edits outside a GSD workflow unless the user explicitly asks to bypass it.
<!-- GSD:workflow-end -->

<!-- GSD:profile-start -->
## Developer Profile

> Profile not yet configured. Run `/gsd-profile-user` to generate your developer profile.
> This section is managed by `generate-claude-profile` -- do not edit manually.
<!-- GSD:profile-end -->
