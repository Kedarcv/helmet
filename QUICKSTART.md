# ⚡ Quick Start Guide - Real-Time Dashboard

## 🎯 What You Need

1. **Gateway ESP32** with LoRa module (connected to your Mac via USB)
2. **Helmet ESP32** with LoRa module and sensors (running on battery)
3. **Node.js** installed on your Mac
4. **This project** files

---

## 🚀 5-Minute Setup

### 1. Install Dependencies (First Time Only)
```bash
cd /Users/mnkomo/projects/personal/helmet
npm install
```

### 2. Connect Gateway
- Plug in your gateway ESP32 via USB
- It will auto-detect (look for Silicon Labs, FTDI, or CH340 device)

### 3. Start Server
```bash
npm start
```

You should see:
```
✓ Serial port opened successfully
Listening for helmet data...
```

### 4. Start Dashboard
Open `mininghelmet.tsx` in your React app and run:
```bash
npm run dev  # or npm start
```

### 5. Power On Helmet
Turn on your helmet ESP32 (battery or USB) and watch the dashboard come alive! 🎉

---

## ✅ Verify It's Working

**Check these indicators:**

1. **Server Console:**
   ```
   📡 Helmet 1: Temp=28.5°C, Humid=65.2%, Motion=true, Alert=false
   ```

2. **Dashboard Top-Right:**
   - Green "Live" indicator
   - Shows "1 helmet online"

3. **Map:**
   - Miner icon appears
   - Click to see details

4. **Real-Time Updates:**
   - Temperature changes every 2 seconds
   - Status colors match helmet conditions

---

## 🧪 Quick Tests

### Test Falling Object Detection
- Hold hand 20cm above ultrasonic sensor
- **Expected**: Red alert on dashboard + buzzer sound

### Test Temperature Alert  
- Gently heat DHT22 sensor
- **Expected**: Yellow warning at 35°C, Red at 38°C

### Test Motion Detection
- Keep helmet still for 30 seconds
- **Expected**: "No motion" warning

---

## 🐛 Troubleshooting

### Server won't start
```bash
# Check if port 3001 is in use
lsof -ti:3001 | xargs kill -9

# Try again
npm start
```

### No helmet data
1. Check helmet is powered on
2. Verify LoRa antennas connected
3. Check gateway serial monitor (115200 baud)

### Dashboard shows "Connecting..."
1. Is server running? Check http://localhost:3001
2. Check browser console (F12) for errors

---

## 📖 Full Documentation

See **SETUP_REALTIME.md** for complete instructions, troubleshooting, and advanced features.

---

## 🎊 Success!

When working correctly, you'll see:
- ✅ Real-time temperature updates
- ✅ Live location on map
- ✅ Motion detection status
- ✅ Instant falling object alerts
- ✅ Color-coded safety indicators

**Your helmet is now connected to the surface dashboard!** ⛑️ → 📊
