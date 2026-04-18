# Testing Patterns

**Analysis Date:** 2026-04-18

## Test Framework

**Runner:** None — no automated test suite exists in this codebase.

**Config:** Not present. No `pytest.ini`, `setup.cfg`, `pyproject.toml`, `jest.config.*`, or `vitest.config.*` detected.

**Run Commands:**
```bash
# No test commands available — manual testing only
# See manual test patterns below
```

## Test File Organization

**Location:** No test files exist.

- `firmware/test/` directory is present but empty (contains only the PlatformIO placeholder `README`)
- No Python test files (`test_*.py` or `*_test.py`) in `server/`
- No JavaScript test files (`*.test.*` or `*.spec.*`) in `web/`

**PlatformIO test scaffold exists at:** `firmware/test/README`
This is the default PlatformIO Unit Testing directory — usable with `pio test` once test files are added.

## Manual Testing Approach

This codebase is tested exclusively through manual integration testing. The documented approach:

**HTTP endpoint simulation (from `CLAUDE.md`):**
```bash
# Simulate ESP32 trigger
curl -X POST http://localhost:8000/api/alert \
  -H "Content-Type: application/json" \
  -d '{"unit": "QuakeNotify-1"}'
```

**Frontend test trigger:**
- "Simulasi Alarm" button in dashboard UI calls `POST /api/alert` with `unit: 'QuakeNotify-SIM'`
- "Test Kirim WA" button calls `POST /api/test` to verify WhatsApp delivery

**Serial monitor (firmware):**
```bash
pio device monitor
```
Firmware logs to serial at 115200 baud with structured prefixes (`[ADC]`, `[ALERT]`, `[HTTP]`, `[WARN]`).

## Coverage

**Requirements:** None enforced.

**Current Coverage:** 0% automated — no tests exist.

## Test Types

**Unit Tests:** Not implemented.

**Integration Tests:** Not implemented as automated tests. Manual curl-based integration testing is the only approach documented.

**E2E Tests:** Not used. Playwright MCP artifacts exist in `.playwright-mcp/` (session logs and page snapshots) indicating the developer used Playwright MCP interactively for ad-hoc UI testing, but no automated Playwright test scripts exist.

**Hardware Tests:** Manual only — connect ESP32, trigger buzzer, observe Serial output and server logs.

## What Would Need Testing (if added)

**Server (`server/`):**
- `database.py`: `init_db()`, `add_event()`, `get_events()`, `get_recipients()`, `add_recipient()`, `delete_recipient()`
- `main.py`: All FastAPI route handlers, WebSocket broadcast, WA cooldown logic, `build_chat_id()` helper
- Edge cases: duplicate `chat_id` insert (UNIQUE constraint), WA cooldown boundary (30-second window), empty recipients list on alert

**Firmware (`firmware/src/main.cpp`):**
- ADC threshold logic and confirm-count debounce
- Rising edge detection state machine (`lastState` + `confirmCount` + `DEBOUNCE_MS`)
- Would require PlatformIO Unit Testing framework (`Unity`) under `firmware/test/`

**Frontend (`web/index.html`):**
- Alpine.js component methods: `addRecipient()` validation, `connectWs()` reconnect logic, `triggerAlert()` timeout chains
- WebSocket message handling for `type: 'alert'` events

## Adding Tests (Recommended Approach)

**Python server — pytest:**
```bash
pip install pytest pytest-asyncio httpx
```

Test file location: `server/test_main.py` or `server/tests/`

```python
# Pattern for FastAPI testing with TestClient
from fastapi.testclient import TestClient
from main import app

client = TestClient(app)

def test_receive_alert():
    response = client.post("/api/alert", json={"unit": "test-unit"})
    assert response.status_code == 200
    assert response.json()["status"] == "ok"
```

**Database unit tests (in-memory SQLite):**
```python
import os
os.environ["DB_PATH"] = ":memory:"  # override before importing
from database import init_db, add_event, get_events

def test_add_and_get_event():
    init_db()
    event = add_event("test-unit", "2026-01-01 00:00:00")
    assert event["unit"] == "test-unit"
    events = get_events()
    assert len(events) == 1
```

**Firmware — PlatformIO Unity:**
Test files go in `firmware/test/test_main/` using the Unity framework:
```cpp
// firmware/test/test_main/test_debounce.cpp
#include <unity.h>

void test_confirm_count_resets_on_low_signal() {
    // Test the confirm-count debounce logic
    TEST_ASSERT_EQUAL(0, confirmCount);
}

void setup() { UNITY_BEGIN(); }
void loop() {
    RUN_TEST(test_confirm_count_resets_on_low_signal);
    UNITY_END();
}
```

Run with: `pio test -e esp32dev`

## Mocking

**Not applicable** — no test suite exists.

If added, recommended mocking targets for Python:
- `httpx.AsyncClient.post` — mock Waha HTTP calls so tests don't need a live Waha instance
- `sqlite3.connect` — replace with `:memory:` via env var override (no mock needed)
- WebSocket `send_json` — use FastAPI `TestClient` with WebSocket support

## Fixtures and Factories

**Not applicable** — no test suite exists.

If added, recommended fixture pattern for Python:
```python
import pytest
import os

@pytest.fixture(autouse=True)
def in_memory_db(monkeypatch):
    monkeypatch.setenv("DB_PATH", ":memory:")
    from database import init_db
    init_db()
    yield
```

---

*Testing analysis: 2026-04-18*
