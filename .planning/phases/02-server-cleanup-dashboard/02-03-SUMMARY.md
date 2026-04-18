---
plan: 02-03
phase: 02-server-cleanup-dashboard
status: complete
completed: 2026-04-18
requirements:
  - SRV-03
---

# Summary: Group API Error Handling (SRV-03)

## What Was Built

`/api/groups/search` dan `/api/groups/join` kini mengembalikan structured JSON error saat Waha unreachable atau error — tidak lagi crash 500. Juga ditambahkan validasi `code` kosong di join endpoint.

## Changes Made

| File | Change |
|------|--------|
| `server/main.py` | Added `HTTPException` to imports; wrapped both group endpoints with `try/except httpx.RequestError` and `httpx.HTTPStatusError`; added `r.raise_for_status()`; added empty code validation (HTTP 400) |

## Error Responses

| Scenario | HTTP Status | Response |
|----------|------------|---------|
| Waha tidak bisa dijangkau | 503 | `{"error": "waha_unreachable", "detail": "..."}` |
| Waha mengembalikan error | 502 | `{"error": "waha_error"/"join_failed", "detail": "..."}` |
| Code kosong (join) | 400 | `{"error": "invalid_code", "detail": "..."}` |

## Verification Results

- `HTTPException` ada ✓
- `raise_for_status()` ada 2x ✓
- `httpx.RequestError` ada ✓
- `httpx.HTTPStatusError` ada ✓
- `waha_unreachable` error code ada ✓
- HTTP 503 response ada ✓
