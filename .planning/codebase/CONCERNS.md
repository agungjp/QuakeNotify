# Codebase Concerns

**Analysis Date:** 2026-04-18

## Tech Debt

**Duplicate global variable declarations in `server/main.py`:**
- Issue: `last_wa_sent` and `WA_COOLDOWN` are both declared twice. First declaration sets `WA_COOLDOWN = 60`, second immediately overrides to `WA_COOLDOWN = 30`. This is a leftover from an edit that was never cleaned up.
- Files: `server/main.py` lines 21-24
- Impact: The intended cooldown value is unclear — 30s is active but 60s remains as dead code creating confusion about the real intent.
- Fix approach: Remove the duplicate declarations. Decide on one cooldown value and define it once. Consider making it an env var.

**Hardcoded WiFi credentials and server IP in firmware:**
- Issue: `WIFI_SSID`, `WIFI_PASSWORD`, and `SERVER_URL` are hardcoded strings at the top of `firmware/src/main.cpp` lines 7-9.
- Files: `firmware/src/main.cpp`
- Impact: Credentials committed to version control. Changing network requires recompile and re-flash. Cannot be deployed to multiple environments without code changes.
- Fix approach: Use a `credentials.h` in `.gitignore`, or implement WiFi provisioning (e.g., SmartConfig or a captive portal on first boot).

**WA status always shown as "WORKING" in dashboard — hardcoded:**
- Issue: The WhatsApp session status card in `web/index.html` line 499-501 always displays a green "WORKING" dot with hardcoded phone number `6282119661621`. There is no actual API call to check Waha session health.
- Files: `web/index.html`
- Impact: Dashboard misleads operators — WA may be disconnected/logged out but status shows healthy. Silent WA delivery failures.
- Fix approach: Add a `/api/waha/status` endpoint that proxies `GET {WAHA_URL}/api/sessions/{session}` and poll it from the dashboard on load and periodically.

**Phone number hardcoded in dashboard HTML:**
- Issue: `6282119661621` (Agung's personal WA number) is embedded in the UI source at `web/index.html` line 501.
- Files: `web/index.html`
- Impact: Personal data in source code. Must edit HTML to change displayed session owner.
- Fix approach: Expose it from `/api/waha/status` and render dynamically.

**`@app.on_event("startup")` is deprecated in FastAPI:**
- Issue: `server/main.py` line 48 uses the old `@app.on_event("startup")` decorator which is deprecated since FastAPI 0.93.
- Files: `server/main.py`
- Impact: Will generate deprecation warnings in logs. Will be removed in a future FastAPI major version, breaking startup.
- Fix approach: Replace with `@app.lifespan` context manager using async generator pattern.

**`/api/groups/join` response error handling is missing:**
- Issue: `server/main.py` lines 121-133: If the Waha API call to join a group fails (e.g., invalid code, network error), `r.json()` may raise or return an error dict. No try/except, no status code check on `r`.
- Files: `server/main.py`
- Impact: Unhandled exception propagates as 500 to the dashboard. `linkLoading` stays `true` if the JS crashes on a non-`data.id` shape.
- Fix approach: Check `r.status_code`, wrap in try/except, return structured error response.

**`/api/groups/search` response assumes object shape from Waha — fragile:**
- Issue: `server/main.py` lines 103-118 iterates `raw.items()` assuming the groups response is always `{id: {...}}`. If Waha returns an array or changes format, this silently returns empty or raises `AttributeError`.
- Files: `server/main.py`
- Impact: Silent empty results or 500 crash on Waha API changes.
- Fix approach: Add isinstance guard and log unexpected shapes.

**`firmware/src/main.cpp` `timestamp` is `millis()` — not wall clock:**
- Issue: Line 52 sends `"timestamp": millis()` (milliseconds since ESP32 boot), not a Unix timestamp or ISO datetime. The server ignores this field and uses `datetime.now()` instead.
- Files: `firmware/src/main.cpp`, `server/main.py`
- Impact: Timestamp in JSON payload is meaningless/misleading. ESP32 has no RTC so without NTP, wall time is unavailable, but the field still creates confusion.
- Fix approach: Either implement NTP sync on ESP32 with `configTime()` and send real Unix time, or remove the field from the payload entirely since the server ignores it.

## Security Considerations

**No authentication on `/api/alert` endpoint:**
- Risk: Any device on the network can POST to `/api/alert` and trigger WhatsApp alerts to all recipients. The endpoint accepts any `unit` string without validation.
- Files: `server/main.py` lines 52-84
- Current mitigation: None. Relies on network isolation (Docker internal network + port 8000 exposed).
- Recommendations: Add a shared secret header (e.g., `X-Sensor-Token`) checked server-side, and validate `unit` against an allowlist.

**No authentication on any API endpoint (dashboard CRUD):**
- Risk: Anyone who can reach port 8000 can add/delete WA recipients, trigger alerts, and search/join WA groups.
- Files: `server/main.py` — all routes
- Current mitigation: None.
- Recommendations: For home/LAN use, at minimum add HTTP Basic Auth via a FastAPI dependency. Dashboard is single-page so a simple bearer token stored in localStorage would work.

**Waha API key hardcoded in `docker-compose.yml`:**
- Issue: `WHATSAPP_API_KEY: quakenotify` and dashboard credentials are committed in plaintext in `docker-compose.yml`.
- Files: `docker-compose.yml`
- Current mitigation: It's a non-secret default value, but it's the same key used in production.
- Recommendations: Use `docker-compose.override.yml` or `.env` for secrets. At minimum document that these must be changed in production.

**CORS is fully open (`allow_origins=["*"]`):**
- Risk: Any website can make cross-origin requests to the API when port 8000 is reachable.
- Files: `server/main.py` line 14
- Current mitigation: Port exposure is local/LAN.
- Recommendations: Restrict to specific origins if dashboard is ever exposed beyond LAN.

**`/api/groups/join` proxies arbitrary user-supplied URLs to Waha:**
- Risk: `payload.get("code", "").split("/")[-1]` does minimal parsing. A crafted code could potentially interact with Waha in unintended ways.
- Files: `server/main.py` lines 121-133
- Current mitigation: Parsing strips to last path component.
- Recommendations: Validate that the code matches WhatsApp invite code format (alphanumeric, ~22 chars) before forwarding.

## Performance Bottlenecks

**Sequential WA send (no concurrency) in alert path:**
- Problem: `server/main.py` lines 71-80 opens one `httpx.AsyncClient` but sends WA messages to recipients sequentially in a `for` loop with `await`.
- Files: `server/main.py`
- Cause: `await client.post(...)` in a for-loop is sequential, not concurrent.
- Improvement path: Use `asyncio.gather(*[client.post(...) for r in recipients])` to send to all recipients in parallel.

**New DB connection per query — no connection pool:**
- Problem: `database.py` `get_conn()` creates a new `sqlite3.connect()` on every function call. All read/write functions call `get_conn()` independently.
- Files: `server/database.py`
- Cause: SQLite has no connection pooling. For the current load (IoT single-sensor), this is acceptable, but each call incurs open/close overhead.
- Improvement path: For current scale, acceptable. If load increases, use `aiosqlite` with a single persistent connection or switch to SQLModel/SQLAlchemy with a pool.

**Seismograph canvas draws random noise — not real sensor data:**
- Problem: `web/index.html` lines 561-563. The seismograph visualization generates random noise (`Math.random()`) rather than plotting actual ADC readings from the sensor.
- Files: `web/index.html`
- Cause: ESP32 sends only a binary event (detected/not detected), not a continuous ADC stream.
- Improvement path: If real waveform is needed, ESP32 must stream ADC readings via WebSocket or periodic HTTP. Current architecture does not support it.

## Fragile Areas

**WebSocket client list mutation during broadcast:**
- Files: `server/main.py` lines 26-31
- Why fragile: `broadcast()` iterates `clients[:]` (a copy) but calls `clients.remove(ws)` on the original list inside the loop. If two websocket disconnections happen concurrently during broadcast, `clients.remove(ws)` could raise `ValueError` if `ws` was already removed by another coroutine.
- Safe modification: Wrap `clients.remove(ws)` in a try/except `ValueError`, or use a set with proper async locking.
- Test coverage: None.

**`build_chat_id` silently passes group IDs through without validation:**
- Files: `server/main.py` lines 33-37
- Why fragile: For `type == "group"`, it returns `chat_id` as-is. If a group ID was stored without `@g.us` suffix, messages silently fail at Waha with no retry.
- Safe modification: Add validation that group IDs end with `@g.us` before storing, or normalize on insert.

**`get_events()` limit is hardcoded at 50:**
- Files: `server/database.py` line 38, `server/main.py` line 88
- Why fragile: Dashboard `events.length` stat and `todayCount` computed in the frontend operate only on the 50 returned events. If there were more than 50 events today, `todayCount` would undercount silently.
- Safe modification: Add a separate `GET /api/events/count` endpoint for stats, or increase limit / make it configurable via query param.

**WiFi reconnection not implemented in firmware:**
- Files: `firmware/src/main.cpp`
- Why fragile: `connectWifi()` is only called once in `setup()`. `loop()` checks `WiFi.status() != WL_CONNECTED` and skips sending but never attempts reconnection. If WiFi drops after boot, the device stops alerting permanently until physical reset.
- Safe modification: Add reconnection logic in `loop()`: if WiFi is disconnected and `millis() - lastReconnectAttempt > 30000`, call `connectWifi()`.

**`/api/test` sends to ALL recipients with no rate limiting:**
- Files: `server/main.py` lines 135-151
- Why fragile: Unlike `/api/alert`, the test endpoint has no cooldown check. Rapid dashboard clicks can spam all WA recipients.
- Safe modification: Apply the same `WA_COOLDOWN` logic, or add a separate shorter cooldown for test messages.

## Missing Critical Features

**No WA session health check / auto-reconnect:**
- Problem: When the Waha WhatsApp session logs out (common: WA mobile app logout, phone change, inactivity), alerts silently fail. There is no monitoring or alerting on the WA connection state.
- Blocks: Reliable alert delivery — the core function of the system.

**No persistent alert for missed events during server downtime:**
- Problem: If the server is down when a seismic event occurs, the ESP32 HTTP POST fails silently (returns to loop after `http.end()`). The event is lost with no local buffering or retry.
- Files: `firmware/src/main.cpp` lines 41-61
- Blocks: Alert reliability in unstable network environments.

**No firmware OTA update mechanism:**
- Problem: Updating firmware requires physical USB access to the ESP32. There is no OTA (over-the-air) update endpoint.
- Blocks: Remote maintenance.

## Test Coverage Gaps

**No tests exist anywhere:**
- What's not tested: Server API endpoints, database operations, firmware logic, WebSocket behavior, WA send logic.
- Files: `server/` (no test files), `firmware/test/` (empty directory)
- Risk: Any change to `main.py` or `database.py` can silently break alert delivery with no regression detection.
- Priority: High — `/api/alert` is the critical path and has zero test coverage.

---

*Concerns audit: 2026-04-18*
