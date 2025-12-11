# 🚀 GET STARTED HERE!

## Your Smart Mining Helmet System is Ready!

This folder contains everything you need for a **complete real-time mining safety system**.

---

## ⚡ Quick Start (5 Minutes)

### 1️⃣ Install Dependencies
```bash
npm install
```

### 2️⃣ Choose Your Version

**🆕 WiFi Version (Recommended for Testing)**
- ✅ Only need 1 ESP32 (your helmet)
- ✅ No gateway required
- ✅ Easier setup
- ❌ Limited range (~50m)

👉 See **[WIFI_SETUP.md](WIFI_SETUP.md)** - Takes 5 minutes!

**📡 LoRa Version (For Production)**
- ✅ Long range (2-10km)
- ✅ Works underground
- ✅ Better battery life
- ❌ Needs 2 ESP32s (helmet + gateway)

👉 See **[QUICKSTART.md](QUICKSTART.md)** for detailed steps.

### 3️⃣ Test Without Hardware
```bash
# Terminal 1
npm start

# Terminal 2
open dashboard.html

# Terminal 3
npm test
```

---

## 📁 What's What?

### 🔧 Hardware Code (Arduino)
- **`helmet.ino`** - Upload to miner's helmet ESP32
- **`gateway.ino`** - Upload to surface receiver ESP32

### 💻 Software (Node.js + React)
- **`server.js`** - Backend server (WebSocket + Serial)
- **`mininghelmet.tsx`** - React dashboard component
- **`dashboard.html`** - Standalone HTML dashboard (no build needed!)

### 📚 Documentation
- **`QUICKSTART.md`** - ⚡ 5-minute setup guide
- **`SETUP_REALTIME.md`** - 📖 Complete 13-page guide
- **`IMPLEMENTATION_SUMMARY.md`** - ✅ What was implemented
- **`readme.md`** - 🛠️ Original hardware guide

### 🧪 Testing
- **`test-data.js`** - Simulate helmet data without hardware

---

## 🎯 Features Working

✅ **Real-time location tracking** via GPS + LoRa  
✅ **Surface communication** via WebSocket dashboard  
✅ **Falling object detection** with ultrasonic sensor  
✅ **Light automation** based on motion  
✅ **Temperature & humidity** monitoring with alerts  

---

## 🏃 Running Your System

### Option A: Test Mode (No Hardware)
```bash
npm start           # Start server
npm test            # Generate fake data
open dashboard.html # View dashboard
```

### Option B: Live Mode (With Helmets)
```bash
# 1. Upload gateway.ino to surface ESP32
# 2. Connect surface ESP32 via USB
# 3. Upload helmet.ino to miner ESP32
# 4. Power on helmet with battery
npm start           # Start server
open dashboard.html # View live data!
```

---

## 📖 Documentation Order

**First Time?** Read in this order:
1. **QUICKSTART.md** - Get running fast
2. **SETUP_REALTIME.md** - Understand the system
3. **IMPLEMENTATION_SUMMARY.md** - See what's new
4. **readme.md** - Hardware details

---

## 🆘 Need Help?

### Server Won't Start?
```bash
npm install  # Install dependencies first
```

### No Helmet Data?
1. Check helmet is powered on
2. Verify LoRa antennas connected
3. Confirm same frequency (915MHz or 868MHz)

### Dashboard Not Connecting?
- Check server is running: `npm start`
- Open browser console (F12) for errors

### More Help?
See troubleshooting sections in:
- SETUP_REALTIME.md (page 8)
- IMPLEMENTATION_SUMMARY.md (page 7)

---

## 🎊 You're All Set!

Your mining helmet system is ready to deploy!

**Next:** Open **QUICKSTART.md** to begin →

---

**Questions?** All documentation is in this folder.  
**Problems?** Check the troubleshooting guides.  
**Ready?** Run `npm start` and open `dashboard.html`!

Stay safe! ⛑️
