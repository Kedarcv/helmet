# Smart Mining Helmet - Complete Setup Guide

> **🚀 NEW: Real-Time Dashboard Integration!**  
> The system now streams live data from physical helmets to a web dashboard.  
> See **[QUICKSTART.md](QUICKSTART.md)** for 5-minute setup or **[SETUP_REALTIME.md](SETUP_REALTIME.md)** for full details.

---

## � Docs & Slides

- Architecture overview: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- Pitch deck (Marp Markdown): [slides/pitch-deck.md](slides/pitch-deck.md)
- Demo script: [docs/DEMO_SCRIPT.md](docs/DEMO_SCRIPT.md)

Use the Marp VS Code extension or `@marp-team/marp-cli` to export the deck to PDF if needed.

---

## �📋 Components List

### Core Components
- **ESP32 DevKit V1** - Main controller
- **LoRa Module (SX1276/RFM95)** - Long-range communication
- **GPS Module (NEO-6M/7M/8M)** - Location tracking
- **DHT22** - Temperature & humidity sensor
- **HC-SR04 Ultrasonic Sensor** - Falling object detection
- **PIR Motion Sensor (HC-SR501)** - Motion detection
- **LED Strip** - Traffic light indicator (Red, Yellow, Green)
- **Active Buzzer** - Alarm
- **Power supply** - 3.7V LiPo battery with 5V boost converter

---

## 🔌 Wiring Connections

### ESP32 Pin Assignments

#### LoRa Module (SPI Interface)
```
LoRa Module    →    ESP32
---------------------------------
VCC            →    3.3V
GND            →    GND
SCK            →    GPIO 18
MISO           →    GPIO 19
MOSI           →    GPIO 23
NSS (CS)       →    GPIO 5
RST            →    GPIO 14
DIO0 (IRQ)     →    GPIO 2
```

#### GPS Module (UART)
```
GPS Module     →    ESP32
---------------------------------
VCC            →    5V (or 3.3V depending on module)
GND            →    GND
TX             →    GPIO 16 (RX2)
RX             →    GPIO 17 (TX2)
```

#### DHT22 Sensor
```
DHT22          →    ESP32
---------------------------------
VCC            →    3.3V
GND            →    GND
DATA           →    GPIO 4
```
*Note: Add 10kΩ pull-up resistor between DATA and VCC*

#### Ultrasonic Sensor (HC-SR04)
```
HC-SR04        →    ESP32
---------------------------------
VCC            →    5V
GND            →    GND
TRIG           →    GPIO 25
ECHO           →    GPIO 26
```
*Note: Use voltage divider (1kΩ + 2kΩ) on ECHO pin if using 5V sensor*

#### PIR Motion Sensor
```
PIR Sensor     →    ESP32
---------------------------------
VCC            →    5V
GND            →    GND
OUT            →    GPIO 27
```

#### LED Strip (Traffic Light)
```
LED Strip      →    ESP32
---------------------------------
RED Cathode    →    GPIO 32 (via 220Ω resistor)
YELLOW Cathode →    GPIO 33 (via 220Ω resistor)
GREEN Cathode  →    GPIO 15 (via 220Ω resistor)
Common Anode   →    3.3V (or use common cathode to GND)
```

#### Buzzer
```
Buzzer         →    ESP32
---------------------------------
Positive (+)   →    GPIO 13
Negative (-)   →    GND
```

#### Power Supply
```
Battery System →    ESP32
---------------------------------
LiPo Battery   →    5V Boost Converter → ESP32 VIN + GND
3.7V 2500mAh recommended for 8-12 hour operation
```

---

## 🏗️ System Architecture

### Communication Flow (Real-Time Implementation)
```
┌─────────────────┐
│  Helmet Sensor  │  ← ESP32 with sensors (helmet.ino)
│  Units (ESP32)  │     Transmits every 2 seconds
└────────┬────────┘
         │
         │ LoRa (915MHz/868MHz)
         │ Range: 2-10km underground
         ▼
┌─────────────────┐
│  LoRa Gateway   │  ← ESP32 receiver (gateway.ino)
│  (Surface Unit) │     Connected via USB
└────────┬────────┘
         │
         │ USB Serial (115200 baud)
         ▼
┌─────────────────┐
│  Node.js Server │  ← WebSocket server (server.js)
│  localhost:3001 │     Parses & broadcasts data
└────────┬────────┘
         │
         │ WebSocket (Real-time)
         ▼
┌─────────────────┐
│  React Dashboard│  ← Web UI (mininghelmet.tsx)
│  (Browser)      │     Live monitoring & alerts
└─────────────────┘
```

**New Files:**
- `server.js` - Node.js backend with WebSocket
- `gateway.ino` - Surface receiver code
- `mininghelmet.tsx` - Real-time React dashboard
- `SETUP_REALTIME.md` - Complete integration guide
- `QUICKSTART.md` - 5-minute setup guide

### Data Packet Structure
Each helmet transmits every 2 seconds:
```
Helmet_ID, Latitude, Longitude, Temp, Humidity, Distance, Motion, Alert, Timestamp
Example: 1,37.774929,-122.419416,28.5,65.2,120,1,0,1234567890
```

---

## ⚙️ Configuration Steps

### 1. Arduino IDE Setup
```bash
1. Install ESP32 board support:
   - File → Preferences → Additional Board URLs
   - Add: https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json

2. Install Libraries:
   - LoRa by Sandeep Mistry
   - TinyGPS++ by Mikal Hart
   - DHT sensor library by Adafruit
```

### 2. Library Installation
Open Arduino IDE → Tools → Manage Libraries, search and install:
- `LoRa`
- `TinyGPSPlus`
- `DHT sensor library`
- `Adafruit Unified Sensor`

### 3. Upload Code
```
1. Connect ESP32 via USB
2. Select Board: ESP32 Dev Module
3. Select Port: (your COM port)
4. Upload Speed: 115200
5. Click Upload
```

### 4. Surface Gateway Setup
For the surface unit (receiver):
```cpp
// Same hardware, but configured as gateway
LoRa.onReceive(onReceive);
LoRa.receive();  // Put in receive mode

// Forward data to server via Serial/WiFi
void onReceive(int packetSize) {
  String data = "";
  while (LoRa.available()) {
    data += (char)LoRa.read();
  }
  // Send to server
  Serial.println(data);
}
```

---

## 🔋 Power Management

### Battery Life Optimization
```cpp
// Add to setup()
setCpuFrequencyMhz(80);  // Reduce from 240MHz to 80MHz

// Add deep sleep for stationary periods
esp_sleep_enable_timer_wakeup(30 * 1000000);  // 30 seconds
esp_light_sleep_start();
```

### Battery Monitoring
```cpp
#define BATTERY_PIN 35  // ADC pin
float batteryVoltage = analogRead(BATTERY_PIN) * (3.3 / 4095.0) * 2;
// Send in data packet for low battery alerts
```

---

## 🛡️ Safety Features

### 1. Falling Object Detection
- **Ultrasonic sensor** mounted on top of helmet
- Detects objects within 50cm
- Triggers immediate RED alert + buzzer

### 2. Environmental Monitoring
- **Temperature Warning**: >35°C
- **Temperature Critical**: >38°C  
- **Humidity Warning**: >80%
- Automatic LED status update

### 3. Motion Detection
- **No motion for 30 seconds** triggers warning
- Indicates potential miner collapse or unconsciousness
- Surface team receives immediate alert

### 4. Light Automation
- Auto-on when motion detected
- Auto-off after 60 seconds of no motion
- Conserves battery life

### 5. Real-Time Location
- GPS coordinates transmitted every 2 seconds
- Even without GPS signal, LoRa mesh can triangulate position
- Surface dashboard shows all miner positions

---

## 📡 LoRa Configuration for Underground

### Optimal Settings
```cpp
LoRa.setSpreadingFactor(12);      // Max range (SF12)
LoRa.setSignalBandwidth(125E3);   // 125kHz bandwidth
LoRa.setCodingRate4(8);           // Error correction
LoRa.setTxPower(20);              // 20dBm (100mW max)
```

### Expected Range
- **Open air**: 10-15km
- **Underground (light obstruction)**: 2-5km
- **Deep underground (heavy rock)**: 500m-2km
- Use **mesh networking** with repeater nodes for extended coverage

---

## 🧪 Testing Procedure

### 1. Component Testing
```
□ LED Strip: All colors light up
□ Buzzer: Produces tone
□ DHT22: Temperature reads room temp (±2°C)
□ Ultrasonic: Distance reading updates
□ PIR: Detects motion
□ GPS: Gets satellite lock (outdoor)
□ LoRa: Transmit/receive test
```

### 2. Integration Testing
```
□ Data packet transmits every 2 seconds
□ LEDs change with safety status
□ Buzzer activates on alerts
□ Falling object detected (<50cm)
□ Motion timeout works (30s)
□ GPS coordinates update
```

### 3. Field Testing
```
□ Underground transmission test
□ Multi-helmet coordination
□ Battery life test (8-12 hours target)
□ Impact resistance
□ Water resistance (if applicable)
```

---

## 🔧 Troubleshooting

### LoRa Not Working
- Check SPI connections (especially NSS/CS)
- Verify antenna connected
- Check frequency matches gateway (915MHz or 868MHz)
- Ensure RST pin properly connected

### GPS No Lock
- Test outdoors with clear sky view
- Wait 30-60 seconds for cold start
- Check TX/RX connections (not swapped)
- Verify baud rate: 9600

### DHT22 NaN Readings
- Check pull-up resistor (10kΩ)
- Wait 2 seconds between readings
- Verify power supply (3.3V stable)

### Ultrasonic Timeout
- Check 5V power supply
- Verify TRIG/ECHO connections
- Add voltage divider on ECHO if needed

---

## 📊 Performance Specifications

| Feature | Specification |
|---------|--------------|
| **Communication Range** | 2-10km underground |
| **Update Rate** | 2 seconds |
| **Battery Life** | 8-12 hours (2500mAh) |
| **Temperature Range** | -10°C to 50°C |
| **Object Detection** | 2cm - 400cm |
| **GPS Accuracy** | 2.5m CEP |
| **Operating Voltage** | 3.3V - 5V |
| **Weight** | ~300g (with battery) |

---

## 🚀 Advanced Features to Add

### Phase 2 Enhancements
1. **SD Card Logging**: Store data locally for retrieval
2. **Bluetooth Mesh**: Short-range backup communication
3. **Accelerometer**: Fall detection and impact sensing
4. **CO/CO2 Sensor**: Gas detection
5. **Camera Module**: Emergency visual feed
6. **OLED Display**: Show status on helmet
7. **Voice Communication**: Two-way radio

### Mesh Networking
```cpp
// Helmets relay messages for extended range
if (receivedPacket.targetID != myID) {
  LoRa.beginPacket();
  LoRa.print(receivedPacket);  // Relay
  LoRa.endPacket();
}
```

---

## 📝 Maintenance Schedule

### Daily
- ✓ Charge batteries fully
- ✓ Test LED indicators
- ✓ Verify buzzer operation

### Weekly
- ✓ Clean sensors (especially ultrasonic)
- ✓ Check all connections
- ✓ Test GPS lock
- ✓ Verify LoRa communication

### Monthly
- ✓ Replace worn components
- ✓ Update firmware if available
- ✓ Battery health check
- ✓ Calibrate sensors

---

## 📞 Support & Resources

### Datasheets
- ESP32: espressif.com
- LoRa SX1276: semtech.com
- DHT22: adafruit.com
- GPS NEO-6M: u-blox.com

### Community
- ESP32 Forum: esp32.com
- Arduino Forum: forum.arduino.cc
- LoRa Alliance: lora-alliance.org

---

## ⚠️ Safety Warnings

1. **Battery Safety**: Use protected LiPo cells with BMS
2. **Testing**: Thoroughly test in controlled environment first
3. **Certification**: Ensure compliance with mining safety standards
4. **Redundancy**: Always have backup communication systems
5. **Waterproofing**: Use IP67 rated enclosures for wet environments
6. **Emergency**: System is supplementary to standard safety equipment

---

**System Version**: 1.0  
**Last Updated**: December 2024  
**License**: Open Source Hardware (OSHW)