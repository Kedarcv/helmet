---
marp: true
paginate: true
theme: default
class: lead
---

# Smart Mining Helmet
### Real‑time Safety for Underground Miners

Presenter: [Your Name]
Date: [Month YYYY]

---

## Problem

- Underground mining is hazardous: falling objects, heat, humidity, and limited visibility.
- Communication gaps delay response to incidents.
- Existing solutions are expensive, siloed, or hard to deploy in small operations.

---

## Solution

An affordable, connected helmet that continuously monitors:
- Location (GPS), temperature, humidity
- Proximity for falling objects (ultrasonic)
- Motion (activity/stillness)
- Automated visual + audible alerts

Live data goes to a dashboard for supervisors; events trigger real‑time notifications.

---

## Product Snapshot

- ESP32-based helmet with DHT22, HC‑SR04, PIR, GPS, LEDs, Buzzer
- Wi‑Fi uplink to on‑prem Node server (edge) → WebSocket dashboard
- Optional LoRa radio for extended range via a simple gateway

---

## Demo (Live)

- View live dashboard with telemetry and alerts
- Trigger proximity alert (object < 50cm)
- Show temperature/humidity changes
- Show motion detection and status changes

---

## Architecture (Wi‑Fi)

```mermaid
flowchart LR
  H[ESP32 Helmet] -- HTTP/JSON --> S[Node.js Express]
  S -- WebSocket --> D[Dashboard]
  S -. Health .-> H
```

---

## Architecture (LoRa Optional)

```mermaid
flowchart LR
  HL[Helmet + LoRa] -- LoRa RF --> GW[ESP32 Gateway]
  GW -- USB Serial --> S[Node Server]
  S -- WebSocket --> D[Dashboard]
```

---

## Data & Alerts

- JSON payload every ~2s: id, gps, temp/humidity, distance, motion, timestamp
- Derived status: SAFE / WARNING / DANGER
- On-helmet LEDs + buzzer; dashboard banners

---

## Why Now / Differentiation

- Commodity sensors + ESP32 lower cost dramatically
- Edge-first design runs without cloud; privacy‑preserving
- Modular radio options (Wi‑Fi today; LoRa/LTE tomorrow)
- Rapid deploy: server in minutes; no special hardware on site

---

## Market & Customers

- Small to mid‑size mines; contractors; safety integrators
- Expand to construction, tunneling, and industrial plants

---

## Business Model

- Hardware at cost + margin (helmet kit)
- Software: per‑helmet subscription for monitoring & analytics
- Optional: managed gateway and 24/7 support

---

## Go‑to‑Market

- Pilot deployments with 1–5 helmets
- Partners with safety integrators and PPE distributors
- Case studies → expand to fleets

---

## Roadmap

- Q1: Productionize hardware, OTA updates, TLS/API keys
- Q2: Cloud backend, data retention, analytics
- Q3: Edge AI for pattern detection (falls, inactivity)
- Q4: Cellular backhaul; multi‑site fleet management

---

## Traction (Example)

- Functional prototype: live telemetry & alerts
- Successful field test in controlled environment
- Interested pilot customers (N=__)

---

## Team

- Hardware/Firmware: __
- Backend/Cloud: __
- Frontend/UX: __
- Industry Advisors: __

---

## The Ask

- Funding: $___ to reach __ months runway
- Use of funds: hardware, certifications, pilots, cloud infra
- Intros to: mining operators, safety integrators, PPE partners

---

## Appendix: API (Wi‑Fi)

- POST `/api/data` → JSON { id, latitude, longitude, temp, humidity, distance, motion, objDetected, timestamp }
- GET `/health` → 200 OK
- WebSocket → broadcasts miner updates to dashboards

---

## Appendix: Risks & Mitigation

- Harsh environments → ruggedized enclosures; IP‑rated components
- Connectivity underground → LoRa/LTE fallback; store‑and‑forward
- Sensor drift → calibration routine, QA checks
- Privacy → edge processing, minimal data by default
