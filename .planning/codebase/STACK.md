# Technology Stack

**Analysis Date:** 2026-04-18

## Languages

**Primary:**
- Python 3.12 - Server/backend (`server/main.py`, `server/database.py`)
- C++ (Arduino framework) - ESP32 firmware (`firmware/src/main.cpp`)
- HTML/CSS/JavaScript - Frontend dashboard (`web/index.html`)

**Secondary:**
- None

## Runtime

**Environment:**
- Python 3.12-slim (Docker container via `server/Dockerfile`)
- ESP32 microcontroller running Arduino framework (PlatformIO)
- Browser (no build step for frontend — CDN-only)

**Package Manager:**
- pip (Python) — `server/requirements.txt` present, no lockfile
- PlatformIO — `firmware/platformio.ini` manages C++ library dependencies
- No Node.js/npm — frontend uses CDN assets only

## Frameworks

**Core:**
- FastAPI 0.115.0 - HTTP API + WebSocket server (`server/main.py`)
- Uvicorn 0.30.6 (standard extras) - ASGI server, runs FastAPI
- Arduino (via PlatformIO espressif32) - Firmware framework for ESP32

**Frontend:**
- Alpine.js 3.x (CDN: `cdn.jsdelivr.net`) - Reactive UI without build step
- Tailwind CSS (CDN: `cdn.tailwindcss.com`) - Utility-first CSS
- Google Fonts (CDN) - Share Tech Mono, Barlow Condensed typefaces
- Canvas API (native browser) - Seismograph animation

**Testing:**
- None detected

**Build/Dev:**
- PlatformIO - ESP32 firmware compile, upload, monitor
- Docker Compose - Container orchestration for server + Waha
- No build step for Python server or frontend

## Key Dependencies

**Critical:**
- `fastapi==0.115.0` - Core web framework; WebSocket support for live dashboard
- `uvicorn[standard]==0.30.6` - ASGI server; `[standard]` includes websockets extras
- `websockets==12.0` - WebSocket protocol support
- `httpx==0.27.2` - Async HTTP client; used to call Waha API from server
- `pydantic==2.9.2` - Request body validation (AlertPayload, RecipientPayload models)
- `bblanchon/ArduinoJson@^7.0.0` - JSON serialization in firmware for HTTP POST body

**Infrastructure:**
- `sqlite3` (Python stdlib) - Database, no ORM, raw SQL via `server/database.py`
- `os` (Python stdlib) - Environment variable access
- `WiFi.h`, `HTTPClient.h` (Arduino SDK) - Network connectivity in firmware

## Configuration

**Environment:**
- Configured via environment variables in `docker-compose.yml`
- Key vars: `WAHA_URL`, `WAHA_SESSION`, `WAHA_API_KEY`, `DB_PATH`
- `.env.example` present with 3 vars; no `.env` committed
- Firmware config is hardcoded constants at top of `firmware/src/main.cpp` (WIFI_SSID, WIFI_PASSWORD, SERVER_URL) — must be changed before upload

**Build:**
- `server/Dockerfile` - Python 3.12-slim, copies requirements + source, runs uvicorn
- `docker-compose.yml` - Two services: `server` (port 8000) and `waha` (port 3000)
- `firmware/platformio.ini` - Board: esp32dev, upload port: /dev/cu.SLAB_USBtoUART, baud: 115200

## Platform Requirements

**Development:**
- Docker + Docker Compose (for server + Waha)
- PlatformIO CLI (for firmware)
- ESP32 dev board connected via USB (Silicon Labs CP210x driver: /dev/cu.SLAB_USBtoUART)
- macOS (upload port path is macOS-specific)

**Production:**
- Docker Compose (single host deployment)
- Persistent volume at `./data/quakenotify.db` (SQLite)
- Persistent volume at `./waha-data/` (WhatsApp session storage)
- ARM64 host required for Waha image (`devlikeapro/waha:noweb-arm`)

---

*Stack analysis: 2026-04-18*
