---
plan: 02-04
phase: 02-server-cleanup-dashboard
status: complete
completed: 2026-04-18
requirements:
  - DASH-01
---

# Summary: WA Status Dashboard (DASH-01)

## What Was Built

Endpoint baru `GET /api/waha/status` di server yang proxy ke Waha `/api/sessions`. Dashboard Alpine.js polling endpoint ini setiap 30 detik — status WA tidak lagi hardcoded "WORKING".

## Changes Made

| File | Change |
|------|--------|
| `server/main.py` | Added `GET /api/waha/status` endpoint — proxies Waha sessions API, returns `{status, session, phone}`, always HTTP 200 |
| `web/index.html` | Added `waStatus` state, `pollWaStatus()` method, `setInterval` polling 30s; replaced hardcoded status dot dengan reactive Alpine.js binding |

## Status Colors

| Status | Color |
|--------|-------|
| WORKING | Hijau |
| SCAN_QR / NOT_FOUND / LOADING | Kuning (amber) |
| UNREACHABLE / FAILED / ERROR | Merah |

## Verification Results

- `/api/waha/status` endpoint ada ✓
- `api/sessions` Waha call ada ✓
- `UNREACHABLE` / `NOT_FOUND` fallback ada ✓
- `waStatus` state ada di Alpine.js ✓
- `pollWaStatus()` method ada, dipanggil di `init()` + `setInterval(30000)` ✓
- Hardcoded `status-dot online` tidak ada di blok STATUS WA SESSION ✓
- `x-text="waStatus.status"` binding ada ✓
