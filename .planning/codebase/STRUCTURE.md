# Codebase Structure

**Analysis Date:** 2026-04-18

## Directory Layout

```
QuakeNotify/
├── firmware/               # ESP32 C++ firmware (PlatformIO project)
│   ├── src/
│   │   └── main.cpp        # All firmware logic — sensor, WiFi, HTTP
│   ├── include/            # Empty — no custom headers
│   ├── lib/                # Empty — no local libraries
│   ├── test/               # Empty — no firmware tests
│   ├── platformio.ini      # PlatformIO build config (board, libs, ports)
│   └── .pio/               # PlatformIO build artifacts (generated, not committed)
├── server/                 # FastAPI server (Python)
│   ├── main.py             # FastAPI app — all routes, WebSocket, WA integration
│   ├── database.py         # SQLite wrapper — thin functions, no ORM
│   ├── requirements.txt    # Python dependencies (pinned versions)
│   └── Dockerfile          # python:3.12-slim, uvicorn entry point
├── web/                    # Frontend dashboard
│   └── index.html          # Single-file SPA — Alpine.js + Tailwind CDN
├── data/                   # SQLite database volume (runtime, gitignored contents)
│   └── quakenotify.db      # SQLite file (created on first server startup)
├── waha-data/              # Waha WA session persistence (volume mount)
│   ├── noweb/              # Session data for noweb engine
│   └── webjs/              # Session data for webjs engine (unused)
├── .planning/              # GSD planning artifacts
│   └── codebase/           # Codebase analysis documents
├── .playwright-mcp/        # Playwright MCP logs (dev tooling, not production)
├── docker-compose.yml      # Orchestrates server + waha containers
├── .env.example            # Template for environment variables
├── CLAUDE.md               # Project guidance for Claude Code
└── README.md               # Project documentation
```

## Directory Purposes

**`firmware/`:**
- Purpose: PlatformIO C++ project targeting ESP32
- Contains: Single source file `main.cpp` with all firmware logic
- Key files: `firmware/src/main.cpp`, `firmware/platformio.ini`

**`server/`:**
- Purpose: FastAPI application container source
- Contains: Python application code and Dockerfile
- Key files: `server/main.py` (routes + logic), `server/database.py` (SQLite), `server/requirements.txt`

**`web/`:**
- Purpose: Static frontend served by FastAPI at mount `/`
- Contains: Single `index.html` — no build step, no bundler, no separate JS/CSS files
- Key files: `web/index.html`
- Note: Mounted as Docker volume `./web:/web`, so changes to `index.html` take effect without container rebuild

**`data/`:**
- Purpose: Persistent SQLite database storage
- Contains: `quakenotify.db` (auto-created by `init_db()` on server startup)
- Mounted as Docker volume `./data:/data`
- Generated: Yes (at runtime)
- Committed: Directory committed, `quakenotify.db` not committed (runtime data)

**`waha-data/`:**
- Purpose: Waha WhatsApp session persistence across container restarts
- Contains: WA auth session for phone `6282119661621`
- Mounted as Docker volume `./waha-data:/app/.sessions`
- Generated: Yes (by Waha container after QR scan)
- Committed: No

**`.planning/codebase/`:**
- Purpose: GSD codebase analysis documents for AI-assisted development
- Generated: Yes (by `/gsd-map-codebase`)
- Committed: Yes

## Key File Locations

**Entry Points:**
- `firmware/src/main.cpp`: ESP32 firmware — `setup()` and `loop()`
- `server/main.py`: FastAPI ASGI app — `app = FastAPI(title="QuakeNotify")`
- `web/index.html`: SPA entry point — `x-data="app()"` Alpine root
- `docker-compose.yml`: Container orchestration entry point

**Configuration:**
- `firmware/platformio.ini`: Board (`esp32dev`), upload port (`/dev/cu.SLAB_USBtoUART`), lib deps
- `firmware/src/main.cpp` lines 7-9: Hardcoded `WIFI_SSID`, `WIFI_PASSWORD`, `SERVER_URL` — must edit before flash
- `firmware/src/main.cpp` lines 11-14: Hardware constants `PIN_BUZZER (34)`, `DEBOUNCE_MS (2000)`, `ADC_THRESHOLD (800)`, `CONFIRM_COUNT (3)`
- `server/Dockerfile`: Base image, start command
- `docker-compose.yml`: Service env vars, port mappings, volume mounts
- `.env.example`: Documents `WAHA_URL`, `WAHA_SESSION`, `DB_PATH`

**Core Logic:**
- `server/main.py`: All API routes, WebSocket handler, WA notification logic
- `server/database.py`: SQLite CRUD — `init_db`, `add_event`, `get_events`, `add_recipient`, `delete_recipient`

## Naming Conventions

**Files:**
- Python modules: `snake_case.py` — `main.py`, `database.py`
- Firmware source: `main.cpp` — single file, no naming convention needed
- Docker: Standard `Dockerfile`, `docker-compose.yml`

**Python Functions:**
- Database functions: `verb_noun` pattern — `add_event`, `get_events`, `get_recipients`, `delete_recipient`
- API handlers: `verb_noun` pattern — `receive_alert`, `list_events`, `create_recipient`, `remove_recipient`
- Async helpers: prefixed naturally — `broadcast()`, `startup()`

**API Routes:**
- Pattern: `/api/{resource}` for REST endpoints
- Resources: `alert`, `events`, `recipients`, `groups`, `test`
- WebSocket: `/ws` (no `/api` prefix)

**JavaScript (Alpine.js):**
- App methods: `camelCase` — `loadEvents`, `loadRecipients`, `connectWs`, `triggerAlert`, `addRecipient`, `deleteRecipient`, `testWa`, `simulateAlert`, `showToast`
- State properties: `camelCase` — `alertFlash`, `newAlert`, `testLoading`, `groupSearching`, `groupSearched`
- Standalone functions: `camelCase` — `drawSeismo`, `resizeCanvas`

**C++ (Firmware):**
- Constants: `UPPER_SNAKE_CASE` — `WIFI_SSID`, `PIN_BUZZER`, `DEBOUNCE_MS`, `ADC_THRESHOLD`
- Variables: `camelCase` — `lastState`, `lastTrigger`, `confirmCount`
- Functions: `camelCase` — `connectWifi`, `sendAlert`

## Where to Add New Code

**New API endpoint:**
- Add route handler to `server/main.py`
- If new DB operation needed, add function to `server/database.py`
- No additional files needed — follow existing inline pattern

**New database table or query:**
- Add `CREATE TABLE` in `database.py` `init_db()` function
- Add CRUD functions in `server/database.py` following `get_conn()` pattern

**New frontend feature:**
- Edit `web/index.html` directly — add to Alpine `app()` object for state/methods, add HTML inline
- No build step; changes reflect immediately (volume-mounted in Docker)

**New firmware sensor or behavior:**
- All firmware logic stays in `firmware/src/main.cpp`
- No separate header files needed for this scale

**New environment variable:**
- Read via `os.getenv()` in `server/main.py` at module level (see `WAHA_URL`, `WAHA_SESSION`, `WAHA_API_KEY` pattern)
- Document in `.env.example`
- Add to `docker-compose.yml` `environment:` block

## Special Directories

**`firmware/.pio/`:**
- Purpose: PlatformIO build cache, compiled artifacts, downloaded library deps
- Generated: Yes (by `pio run`)
- Committed: No (in `.gitignore`)

**`.playwright-mcp/`:**
- Purpose: Playwright MCP server logs from browser automation during development
- Generated: Yes
- Committed: No (development artifact)

---

*Structure analysis: 2026-04-18*
