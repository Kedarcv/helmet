# Smart Mining Helmet — Demo Script

Use this script to run a smooth demo end‑to‑end. Keep the server terminal visible to show live logs.

---

## Pre‑demo checklist

- Hardware
  - ESP32 helmet wired: DHT22, Ultrasonic, PIR, GPS, LEDs, Buzzer.
  - 5V power (USB) and a stable Wi‑Fi network (or Mac Hotspot).
- Software
  - `server.js` running; it prints the LAN URL (e.g., `http://172.20.10.5:3001`).
  - `dashboard.html` opened in a browser tab; connected to WebSocket.
  - `helmet_wifi.ino` flashed with correct `ssid`, `password`, and `serverHost`.
- Environment
  - macOS Firewall allows incoming for Node/Terminal (or disabled temporarily).
  - ESP32 and server on the same SSID/subnet.

---

## Demo flow (5–7 minutes)

1) Story and problem (30s)
- Mining safety challenges: heat, humidity, falling objects, communication gaps.

2) Show the hardware (30s)
- Point out sensors and indicators on the helmet.

3) Start the system (1 min)
- Show server terminal: `Server running` and `LAN access` line.
- Open `dashboard.html` (or the React app) — show it’s connected.

4) Live telemetry (1–2 min)
- Move the helmet to trigger motion; show motion toggling.
- Place an object near the ultrasonic sensor (< 50cm) to trigger ALERT.
- Warm the DHT sensor slightly (breath) to show temp/humidity change.

5) Location (30s)
- If GPS fix available, show coordinates updating; otherwise explain indoor limitation and fallback behavior.

6) Alerts & actuation (30–60s)
- Demonstrate LEDs and buzzer behavior for WARNING and DANGER states.
- Point to dashboard alert banners.

7) Wrap‑up (30s)
- Summarize benefits, extensibility (cloud, storage, analytics, AI), and next steps.

---

## Troubleshooting quick hits

- ESP32 logs "connection refused" or `-1`: verify same SSID, server at 0.0.0.0, test `/health` from phone, check Firewall.
- DHT reads 0.0/0.0: verify wiring (3.3V, GND, data pin), pull‑up resistor, sensor type.
- GPS not moving: indoor; take near a window or mock coordinates on server for demo.
- Dashboard not updating: ensure WebSocket connects to `ws://<Mac_IP>:3001`.

---

## Callouts during demo

- Designed for harsh environments; minimal latency; modular sensors.
- Works locally (edge) but cloud‑ready for fleet deployments.
- Safety-first design: simple thresholds now, upgradeable to AI‑based detection.
