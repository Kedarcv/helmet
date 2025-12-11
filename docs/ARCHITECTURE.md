# Smart Mining Helmet – System Architecture

This document describes the end-to-end architecture for the Smart Mining Helmet system, including components, data flows, deployment views, and API contracts. It covers the primary Wi‑Fi path (single ESP32 device) and an optional LoRa gateway path for future expansion.

---

## 1. Executive overview

- Goal: Real‑time safety monitoring for miners with location, environment (temp/humidity), motion, proximity (falling object), lighting automation, and alerts; data streamed live to a dashboard.
- Primary path (recommended): ESP32 helmet over Wi‑Fi → Node server (WebSocket broadcast) → Dashboard (web UI).
- Optional path: Helmet with LoRa radio → LoRa gateway ESP32 → USB Serial → Node server → Dashboard.

---

## 2. Components

- Helmet device (ESP32 DevKit V1)
  - Sensors: DHT22 (temperature, humidity), Ultrasonic HC‑SR04 (distance/objects), PIR (motion), GPS (+ TinyGPS++), LED stack (red/yellow/green), Buzzer.
  - Firmware: `helmet_wifi.ino` (Wi‑Fi) or `helmet.ino` (LoRa). Uses HTTP POST to send JSON or serial/Lora uplink.
- Node.js server (`server.js`)
  - Express REST API for data ingestion (`POST /api/data`), status (`GET /health`), and querying (`GET /api/miners`).
  - WebSocket server broadcasting live data to connected dashboards.
  - Optional: SerialPort ingestion from LoRa gateway.
- Dashboards
  - `dashboard.html` (standalone browser UI). No build needed.
  - `mininghelmet.tsx` (React client). Consumes WebSocket stream for live updates.

---

## 3. High‑level architecture (Wi‑Fi path)

```mermaid
flowchart LR
  subgraph Helmet[ESP32 Helmet]
    S1[DHT22
  Temp/Humidity]
    S2[Ultrasonic
  HC-SR04]
    S3[PIR Motion]
    S4[GPS]
    Act1[LEDs/Buzzer]
    FW[helmet_wifi.ino]
  end

  FW -- HTTP POST JSON --> API[(Node Express
  /api/data)]
  API -- Broadcast --> WS[WebSocket Server]
  WS -- Live Data --> UI1[dashboard.html]
  WS -- Live Data --> UI2[mininghelmet.tsx]

  API -. Health .-> HC[GET /health]
```

---

## 4. High‑level architecture (LoRa optional path)

```mermaid
flowchart LR
  H1[Helmet with LoRa
  (helmet.ino)] -- LoRa RF --> GW[ESP32 LoRa Gateway
  (gateway.ino)]
  GW -- USB Serial --> SV[Node Server Serial Ingest]
  SV -- Normalize JSON --> API[(Express /api/data)]
  API -- Broadcast --> WS[WebSocket]
  WS --> UI1[dashboard.html]
  WS --> UI2[mininghelmet.tsx]
```

---

## 5. Deployment view

```mermaid
graph TD
  subgraph Field Network
    ESP[ESP32 Helmet]
    AP[Wi‑Fi AP / Hotspot]
    ESP -- 2.4GHz Wi‑Fi --> AP
  end

  subgraph Operator Laptop (macOS)
    S[Node.js Server: Express + WebSocket]
    D[Browser Dashboard]
  end

  AP -->|LAN| S
  S -->|WebSocket| D
```

- Server binds to 0.0.0.0; reachable at http://<Mac_IP>:3001.
- ESP32 posts to `http://<Mac_IP>:3001/api/data`.
- Dashboards connect via WebSocket to `ws://<Mac_IP>:3001`.

---

## 6. Data model (helmet → server)

JSON payload posted by `helmet_wifi.ino` to `/api/data`:

```json
{
  "id": 1,
  "latitude": -33.123456,
  "longitude": 18.654321,
  "temp": 27.5,
  "humidity": 62.0,
  "distance": 45,
  "motion": true,
  "objDetected": false,
  "timestamp": 1733852345123
}
```

Derived status on the helmet and/or server:
- SAFE, WARNING, DANGER (based on thresholds: temperature, humidity, falling object proximity, motion timeout).

---

## 7. API contracts

- Health
  - GET `/health` → 200 OK, `{ status: "ok" }` (or simple string) to validate reachability from ESP32.
- Data ingest
  - POST `/api/data` with JSON body (see schema above). Returns 200 on success.
- Dashboard data
  - WebSocket messages: server broadcasts normalized miner updates with the same fields as payload, plus computed status when applicable.
- Optional: GET `/api/miners` → returns the latest known state for all miners.

---

## 8. Sequence (Wi‑Fi)

```mermaid
sequenceDiagram
  autonumber
  participant H as ESP32 Helmet
  participant S as Node Server (Express)
  participant W as WebSocket Hub
  participant D as Dashboard Client

  H->>S: GET /health
  S-->>H: 200 OK
  loop every 2s
    H->>S: POST /api/data (JSON)
    S->>W: broadcast miner update
    W-->>D: miner update (WebSocket)
  end
```

---

## 9. Non‑functional requirements

- Reliability: ESP32 uses timeouts, retries (POST every 2s); server runs on LAN; dashboards auto‑reconnect.
- Latency: Sub‑second WS broadcast; 2s telemetry cadence by default.
- Security (MVP): LAN‑only. For production, add TLS, auth tokens, signed payloads, and rate limiting.
- Scalability: Server supports multiple helmet devices and dashboard clients; can be deployed to a small cloud VM or edge box.
- Observability: Console logs for health/ingest; add metrics/structured logging later.

---

## 10. Hardware interfaces

- DHT22 at `DHT_PIN=4` with DHT22 library.
- Ultrasonic HC‑SR04: TRIG=25, ECHO=26.
- PIR: GPIO 27.
- LEDs: RED=32, YELLOW=33, GREEN=15; Buzzer=13.
- GPS via `HardwareSerial(2)` RX=16 TX=17 and TinyGPS++.

---

## 11. Edge cases and mitigations

- No Wi‑Fi (“connection refused” / `-1`): ensure same SSID, server on 0.0.0.0, firewall disabled/allowed; ESP32 retries.
- Invalid sensor reads (NaN): clamped to 0; consider retries/averaging.
- GPS not fixed: leave last known or 0/0; flag validity.
- Motion timeout false positives: debounce and configurable time threshold.
- Falling object detection noise: median filter or multi-sample confirmation.

---

## 12. Roadmap and extensions

- Add TLS + API key auth.
- Store time‑series to a database; historical analytics.
- Offline buffering on ESP32.
- OTA firmware updates for helmet.
- Multi‑radio support (LoRa + Wi‑Fi, LTE backhaul).
- Edge AI for event detection on-device.

---

## 13. References (repo files)

- Firmware: `helmet_wifi.ino`, `helmet.ino`, `gateway.ino`
- Server: `server.js`, `package.json`
- UI: `dashboard.html`, `mininghelmet.tsx`
- Setup: `START_HERE.md`, `QUICKSTART.md`, `WIFI_SETUP.md`, `SETUP_REALTIME.md`, `WIFI_VS_LORA.md`, `IMPLEMENTATION_SUMMARY.md`
