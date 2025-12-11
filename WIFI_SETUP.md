# 🚀 WiFi Version - Quick Setup

## ✨ Much Simpler Setup! No Gateway Needed!

With the WiFi version, your helmet connects directly to your computer over WiFi. No need for a second LoRa module or gateway ESP32!

---

## 📋 What You Need

- ✅ **1x ESP32** with sensors (your helmet)
- ✅ **WiFi network** (your home/office WiFi)
- ✅ **Computer** on same WiFi network
- ❌ **No LoRa gateway needed!**
- ❌ **No second ESP32 needed!**

---

## 🔧 Setup Steps

### 1. Find Your Computer's IP Address

```bash
# On macOS/Linux
ifconfig | grep "inet " | grep -v 127.0.0.1

# Or simpler
ipconfig getifaddr en0   # WiFi
ipconfig getifaddr en1   # Ethernet

# You'll get something like: 192.168.1.100
```

### 2. Update WiFi Credentials in helmet_wifi.ino

Open `helmet_wifi.ino` and change these lines:

```cpp
// Line 13-15
const char* ssid = "YOUR_WIFI_NAME";           // ← Your WiFi name
const char* password = "YOUR_WIFI_PASSWORD";   // ← Your WiFi password
const char* serverUrl = "http://192.168.1.100:3001/api/data"; // ← Your computer's IP
```

**Example:**
```cpp
const char* ssid = "HomeWiFi";
const char* password = "mypassword123";
const char* serverUrl = "http://192.168.1.105:3001/api/data";
```

### 3. Upload Code to ESP32

```
1. Open helmet_wifi.ino in Arduino IDE
2. Select: Tools → Board → ESP32 Dev Module
3. Select: Tools → Port → (your ESP32 port)
4. Click Upload ⬆️
```

### 4. Start the Server

```bash
cd /Users/mnkomo/projects/personal/helmet
npm start
```

You should see:
```
🌐 Server running on: http://localhost:3001
```

### 5. Open Dashboard

```bash
open dashboard.html
```

Or visit: http://localhost:3001 (if you want to serve it from the server)

### 6. Power On Helmet

Connect ESP32 via USB or battery. Open Serial Monitor (115200 baud) to see:

```
Smart Mining Helmet - WiFi Version
===================================
Initializing...
✓ DHT22 initialized
✓ GPS initialized
Connecting to WiFi: HomeWiFi
.....
✓ WiFi connected!
IP Address: 192.168.1.123

✓ System ready!
Sending data to: http://192.168.1.100:3001/api/data
=====================================

Temp: 28.5°C | Humid: 65.2% | Dist: 120cm | Motion: 1 | Alert: 0
✓ Data sent - Response: 200
```

---

## ✅ Verify It's Working

**Dashboard should show:**
- ✅ Green "Live" indicator
- ✅ "1 helmet online"
- ✅ Miner on map
- ✅ Temperature updating every 2 seconds

**Server console should show:**
```
📡 WiFi Helmet 1: Temp=28.5°C, Humid=65.2%, Motion=true, Alert=false
```

---

## 🧪 Test the System

### Test 1: Temperature Alert
- Heat DHT22 sensor with your hand
- **Expected**: Yellow warning at 35°C, red at 38°C

### Test 2: Falling Object
- Hold hand 20cm above ultrasonic sensor
- **Expected**: Red alert + buzzer + dashboard notification

### Test 3: No Motion
- Keep helmet still for 30 seconds
- **Expected**: "No motion detected" warning

---

## 🐛 Troubleshooting

### WiFi Won't Connect
```cpp
// Check credentials are correct
const char* ssid = "YourWiFiName";      // Case sensitive!
const char* password = "YourPassword";   // Exact password
```

### Server Not Receiving Data
1. Check computer IP hasn't changed
2. Make sure both on same WiFi network
3. Check firewall allows port 3001
4. Verify server is running (`npm start`)

### Dashboard Shows "Connecting..."
- Server must be running first
- Open browser console (F12) for errors
- Check WebSocket connection to localhost:3001

---

## 📊 Advantages of WiFi Version

✅ **Simpler** - No gateway ESP32 needed  
✅ **Cheaper** - Only one LoRa module (or none!)  
✅ **Easier** - Standard WiFi, no LoRa configuration  
✅ **Faster** - HTTP is simpler than serial parsing  
✅ **Bidirectional** - Easy to send commands back  

❌ **Limited Range** - WiFi range ~30-50m (vs LoRa 2-10km)  
❌ **Power Usage** - WiFi uses more battery than LoRa  
❌ **Underground** - WiFi won't work deep underground without repeaters  

---

## 💡 When to Use Each Version

### Use WiFi Version When:
- Testing in your home/office
- Development and debugging
- Short-range monitoring (<50m)
- WiFi infrastructure available
- Need easy setup

### Use LoRa Version When:
- Actual mining deployment
- Long-range needed (>100m)
- Underground without WiFi
- Battery life critical
- Harsh environments

---

## 🔋 Battery Tips for WiFi

WiFi uses more power than LoRa. To extend battery life:

```cpp
// helmet_wifi.ino - Add these optimizations

// 1. Reduce transmission rate
const unsigned long TRANSMIT_INTERVAL = 5000;  // 5 seconds instead of 2

// 2. Reduce CPU speed
void setup() {
  setCpuFrequencyMhz(80);  // Add this line (default is 240MHz)
  // ... rest of setup
}

// 3. Use WiFi sleep mode (advanced)
WiFi.setSleep(true);
```

**Expected battery life with 2500mAh:**
- Normal (2s interval): 4-6 hours
- Power save (5s interval, 80MHz): 8-10 hours
- With sleep mode: 12-15 hours

---

## 🎯 Quick Commands

```bash
# Find your IP
ipconfig getifaddr en0

# Start server
npm start

# Open dashboard
open dashboard.html

# Monitor helmet (Arduino Serial Monitor)
# Baud: 115200
```

---

## ✨ You're Done!

Your helmet now sends data directly over WiFi! Much simpler than the LoRa version for testing and development.

**Next Steps:**
1. Upload `helmet_wifi.ino` to your ESP32
2. Update WiFi credentials
3. Start server with `npm start`
4. Open `dashboard.html`
5. Watch live data! 🎉

---

**Need LoRa later?** You can always add it. The `helmet.ino` file still has all the LoRa code commented out.
