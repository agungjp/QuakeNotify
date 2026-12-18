# Coding Conventions

**Analysis Date:** 2026-04-18

## Naming Patterns

**Files:**
- Python: `snake_case.py` — e.g., `main.py`, `database.py`
- C++ firmware: single file `main.cpp` under `src/`
- Frontend: single `index.html` under `web/`

**Functions (Python):**
- `snake_case` for all functions — e.g., `get_conn()`, `add_event()`, `init_db()`, `build_chat_id()`
- Verb prefix pattern: `get_`, `add_`, `delete_`, `init_`, `build_`

**Functions (C++):**
- `camelCase` for firmware functions — e.g., `connectWifi()`, `sendAlert()`
- Standard Arduino entry points: `setup()`, `loop()`

**Functions (JavaScript/Alpine.js):**
- `camelCase` for all methods — e.g., `loadEvents()`, `addRecipient()`, `connectWs()`, `triggerAlert()`, `showToast()`
- Verb prefix pattern: `load*`, `add*`, `delete*`, `connect*`, `trigger*`, `show*`, `search*`, `join*`, `simulate*`

**Variables (Python):**
- `snake_case` for local and module-level vars — e.g., `last_wa_sent`, `now_ts`, `chat_id`
- Constants: `UPPER_SNAKE_CASE` — e.g., `WA_COOLDOWN`, `WAHA_URL`, `WAHA_SESSION`, `DB_PATH`

**Variables (C++):**
- `#define` constants: `UPPER_SNAKE_CASE` — e.g., `PIN_BUZZER`, `DEBOUNCE_MS`, `ADC_THRESHOLD`, `CONFIRM_COUNT`
- Module-level state: `camelCase` — e.g., `lastState`, `lastTrigger`, `confirmCount`

**Variables (JavaScript):**
- `camelCase` for all variables — e.g., `seismoData`, `alertMode`, `animFrame`
- `UPPER_CASE` for top-level constants — e.g., `TODAY`

**Pydantic Models:**
- `PascalCase` with `Payload` suffix — e.g., `AlertPayload`, `RecipientPayload`

## Code Style

**Formatting (Python):**
- No linter config file detected — style is informal/consistent by convention
- 4-space indentation
- Single blank line between top-level function definitions
- Imports grouped: stdlib → third-party → local (observed in `main.py`)

**Formatting (C++):**
- 2-space indentation inside functions
- Visual alignment of assignments using spaces for readability:
  ```cpp
  const char* WIFI_SSID     = "Hole";
  const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
  const char* SERVER_URL    = "http://...";
  ```
- Section dividers using `// ── Label ──` comment style

**Formatting (JavaScript/HTML):**
- 2-space indentation
- No build step, no bundler, no transpiler — plain vanilla JS in `<script>` tags
- Alpine.js state managed via `x-data="app()"` function returning an object literal

## Import Organization

**Python (`main.py`):**
```python
# 1. FastAPI/framework
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.staticfiles import StaticFiles
from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel

# 2. Standard library
from datetime import datetime
import httpx
import os
import time

# 3. Local modules
from database import init_db, add_event, get_events, get_recipients, add_recipient, delete_recipient
```

**C++ (`main.cpp`):**
```cpp
#include <Arduino.h>     // Core first
#include <WiFi.h>        // Platform libs
#include <HTTPClient.h>
#include <ArduinoJson.h> // Third-party libs last
```

**Path Aliases:** None — flat module structure in both Python and firmware.

## Error Handling

**Python (server):**
- HTTP calls to Waha wrapped in `try/except Exception as e` with `print()` logging:
  ```python
  except Exception as e:
      print(f"[WA] Gagal kirim ke {r['chat_id']}: {e}")
  ```
- WebSocket disconnection caught with `except WebSocketDisconnect` and client removed from list
- No custom exception classes — bare `Exception` catches used throughout
- Database errors not explicitly caught — SQLite exceptions propagate to FastAPI (returns 500)
- No HTTP error status checking on Waha responses (only checked for `data.id` presence in join endpoint)

**C++ (firmware):**
- WiFi failure handled with fallback: continues without WiFi
- HTTP POST result checked via return code `int code = http.POST(body)` but not validated for success
- No retry logic on failed HTTP sends

**JavaScript (frontend):**
- No try/catch used — fetch calls assume success
- Form validation is inline guard returns:
  ```javascript
  if (!this.newName.trim()) { this.formError = 'Nama wajib diisi'; return }
  ```
- Error state shown via `formError` bound string variable
- API errors checked via `res.ok` boolean, no status code inspection

## Logging

**Python:**
- `print()` used exclusively — no logging framework
- Consistent prefix format for context:
  - `[WA]` — WhatsApp-related messages
  - `[HTTP]` — HTTP calls (firmware side)
  - `[ALERT]` — alert detection (firmware side)
  - `[ADC]` — ADC readings (firmware side)
- Pattern: `print(f"[PREFIX] message: {variable}")`

**C++ firmware:**
- `Serial.printf()` for formatted output
- `Serial.println()` for single-line messages
- Consistent log prefix: `[ALERT]`, `[HTTP]`, `[ADC]`, `[WARN]`

## Comments

**Python:**
- Inline comments for context: `# response adalah object {id: {...}} bukan array`
- No docstrings on functions — lean style
- Inline comments on configuration values: `# detik minimum antar WA`

**C++:**
- Section separators: `// ── Konfigurasi ──`, `// ── State ──`, `// ── Fungsi ──`
- Inline hardware notes: `// GPIO 34 input-only pin — tidak perlu pinMode`
- `#define` comments explain hardware reason

**JavaScript:**
- Minimal comments — self-describing variable names used instead
- Section markers in HTML via `<!-- SECTION NAME -->` comments

## Function Design

**Python:**
- Functions are short and single-purpose (3-15 lines typical)
- Database functions follow exact CRUD pattern — each does one thing
- Async functions used only where I/O requires it (`async def` for routes with `httpx` or WebSocket)
- Sync `def` for pure DB operations that use SQLite (blocking but acceptable at this scale)

**C++:**
- Two functions only: `connectWifi()` and `sendAlert()` — keeping firmware minimal
- All state in global variables (Arduino idiom)

**JavaScript:**
- Alpine.js component methods average 5-10 lines
- Async/await used for all fetch calls
- Computed properties via `get` keyword:
  ```javascript
  get todayCount() { return this.events.filter(e => ...).length }
  get lastEventTime() { ... }
  get lastEventDate() { ... }
  ```

## Module Design

**Python:**
- Two modules only: `main.py` (FastAPI app + routes) and `database.py` (SQLite layer)
- `database.py` exports plain functions (no class wrappers)
- `main.py` imports individual functions explicitly — no wildcard imports

**Frontend:**
- Single `index.html` — all CSS, HTML, and JS in one file
- No module system — CDN-loaded Alpine.js and Tailwind

## Pydantic Model Conventions

```python
class AlertPayload(BaseModel):
    unit: str = "QuakeNotify-1"   # always include defaults
    timestamp: int = 0

class RecipientPayload(BaseModel):
    name: str
    chat_id: str
    type: str = "personal"  # inline comment explaining options: personal | group
```

- All request bodies use `BaseModel` subclasses with `Payload` suffix
- Default values provided where sensor/client may omit fields
- Type annotations always present

## Database Layer Conventions

```python
def get_conn():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row   # enables dict-like row access
    return conn

def add_event(unit: str, detected_at: str) -> dict:
    with get_conn() as conn:         # context manager for auto-commit
        cur = conn.execute(...)
        return {"id": cur.lastrowid, ...}  # return plain dict, not Row
```

- All DB functions return `dict` or `list[dict]` — never raw `sqlite3.Row`
- Context manager (`with`) used for all connections (auto-commit/rollback)
- New connection per call (no connection pooling — acceptable for SQLite)
- Return value includes all inserted fields for immediate use by caller

---

*Convention analysis: 2026-04-18*
