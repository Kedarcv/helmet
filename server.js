const express = require('express');
const http = require('http');
const WebSocket = require('ws');
const { SerialPort } = require('serialport');
const { ReadlineParser } = require('@serialport/parser-readline');
const cors = require('cors');

const app = express();
const server = http.createServer(app);
const wss = new WebSocket.Server({ server });

app.use(cors());
app.use(express.json());

// Store connected clients and helmet data
const clients = new Set();
const helmetData = new Map();

// Serial port configuration
// You'll need to update this to match your gateway's port
// On macOS: /dev/cu.usbserial-* or /dev/tty.usbserial-*
// On Linux: /dev/ttyUSB* or /dev/ttyACM*
// On Windows: COM1, COM2, etc.
let serialPort = null;
let parser = null;

// Function to initialize serial port
function initSerialPort(portPath) {
  try {
    serialPort = new SerialPort({
      path: portPath,
      baudRate: 115200
    });

    parser = serialPort.pipe(new ReadlineParser({ delimiter: '\n' }));

    serialPort.on('open', () => {
      console.log(`✓ Serial port ${portPath} opened successfully`);
      console.log('Listening for helmet data...');
    });

    parser.on('data', (line) => {
      // Parse incoming data from helmet
      // Expected format: ID,Lat,Lng,Temp,Humidity,Distance,Motion,Alert,Timestamp
      if (line.includes('Transmitted:') || line.includes('Received:')) {
        const dataMatch = line.match(/(?:Transmitted:|Received:)\s*(.+?)(?:\s*\(RSSI:)?/);
        if (dataMatch) {
          parseHelmetData(dataMatch[1].trim());
        }
      } else if (!line.includes('Smart Mining') && !line.includes('initialized') && 
                 !line.includes('Testing') && !line.includes('System ready')) {
        // Try parsing directly
        parseHelmetData(line.trim());
      }
    });

    serialPort.on('error', (err) => {
      console.error('Serial port error:', err.message);
    });

    serialPort.on('close', () => {
      console.log('Serial port closed');
    });

  } catch (err) {
    console.error('Failed to open serial port:', err.message);
  }
}

// Parse helmet data packet
function parseHelmetData(data) {
  try {
    const parts = data.split(',');
    if (parts.length >= 9) {
      const helmetId = parseInt(parts[0]);
      const helmetInfo = {
        id: helmetId,
        name: `Miner ${String.fromCharCode(64 + helmetId)}`, // A, B, C...
        latitude: parseFloat(parts[1]),
        longitude: parseFloat(parts[2]),
        temp: parseFloat(parts[3]),
        humidity: parseFloat(parts[4]),
        distance: parseInt(parts[5]),
        motion: parts[6] === '1',
        objDetected: parts[7] === '1',
        timestamp: parseInt(parts[8]),
        status: 'safe'
      };

      // Determine safety status
      if (helmetInfo.objDetected || helmetInfo.temp > 38) {
        helmetInfo.status = 'danger';
      } else if (helmetInfo.temp > 35 || helmetInfo.humidity > 80 || !helmetInfo.motion) {
        helmetInfo.status = 'warning';
      }

      // Convert GPS to pixel coordinates (simplified)
      // In production, you'd use actual tunnel mapping
      helmetInfo.x = 150 + (helmetId - 1) * 150;
      helmetInfo.y = 180 + Math.sin(helmetInfo.timestamp / 1000) * 30;

      // Store helmet data
      helmetData.set(helmetId, helmetInfo);

      console.log(`📡 Helmet ${helmetId}: Temp=${helmetInfo.temp}°C, Humid=${helmetInfo.humidity}%, Motion=${helmetInfo.motion}, Alert=${helmetInfo.objDetected}`);

      // Broadcast to all connected clients
      broadcastData();
    }
  } catch (err) {
    console.error('Error parsing helmet data:', err.message);
  }
}

// Broadcast data to all WebSocket clients
function broadcastData() {
  const data = {
    type: 'helmetUpdate',
    miners: Array.from(helmetData.values())
  };

  const message = JSON.stringify(data);
  clients.forEach(client => {
    if (client.readyState === WebSocket.OPEN) {
      client.send(message);
    }
  });
}

// WebSocket connection handling
wss.on('connection', (ws) => {
  console.log('🔌 New dashboard connected');
  clients.add(ws);

  // Send current helmet data to new client
  if (helmetData.size > 0) {
    ws.send(JSON.stringify({
      type: 'helmetUpdate',
      miners: Array.from(helmetData.values())
    }));
  }

  ws.on('message', (message) => {
    try {
      const data = JSON.parse(message);
      
      // Handle commands from dashboard
      if (data.type === 'command' && serialPort && serialPort.isOpen) {
        const cmd = `CMD:${data.helmetId}:${data.command}\n`;
        serialPort.write(cmd);
        console.log(`📤 Sent command: ${cmd.trim()}`);
      }
    } catch (err) {
      console.error('Error handling message:', err.message);
    }
  });

  ws.on('close', () => {
    console.log('🔌 Dashboard disconnected');
    clients.delete(ws);
  });
});

// REST API endpoints
app.get('/api/miners', (req, res) => {
  res.json(Array.from(helmetData.values()));
});

// Simple health check to verify server is reachable from ESP32
app.get('/health', (req, res) => {
  res.json({ ok: true, time: Date.now() });
});

// NEW: Accept data from WiFi-enabled helmet
app.post('/api/data', (req, res) => {
  try {
    // Log remote client details for debugging
    console.log(`➡️  /api/data from ${req.ip || 'unknown'} body:`, req.body);
    const data = req.body;
    
    // Convert to our format
    const helmetInfo = {
      id: data.id,
      name: `Miner ${String.fromCharCode(64 + data.id)}`,
      latitude: data.latitude,
      longitude: data.longitude,
      temp: data.temp,
      humidity: data.humidity,
      distance: data.distance,
      motion: data.motion,
      objDetected: data.objDetected,
      timestamp: data.timestamp,
      status: 'safe'
    };

    // Determine safety status
    if (helmetInfo.objDetected || helmetInfo.temp > 38) {
      helmetInfo.status = 'danger';
    } else if (helmetInfo.temp > 35 || helmetInfo.humidity > 80 || !helmetInfo.motion) {
      helmetInfo.status = 'warning';
    }

    // Convert GPS to pixel coordinates (simplified)
    helmetInfo.x = 150 + (helmetInfo.id - 1) * 150;
    helmetInfo.y = 180 + Math.sin(helmetInfo.timestamp / 1000) * 30;

    // Store helmet data
    helmetData.set(helmetInfo.id, helmetInfo);

  console.log(`📡 WiFi Helmet ${helmetInfo.id}: Temp=${helmetInfo.temp}°C, Humid=${helmetInfo.humidity}%, Motion=${helmetInfo.motion}, Alert=${helmetInfo.objDetected}`);

    // Broadcast to all connected clients
    broadcastData();

    res.json({ success: true, message: 'Data received' });
  } catch (err) {
    console.error('Error processing helmet data:', err.message);
    res.status(400).json({ error: err.message });
  }
});

app.get('/api/ports', async (req, res) => {
  try {
    const ports = await SerialPort.list();
    res.json(ports.map(p => ({
      path: p.path,
      manufacturer: p.manufacturer,
      serialNumber: p.serialNumber
    })));
  } catch (err) {
    res.status(500).json({ error: err.message });
  }
});

app.post('/api/connect', (req, res) => {
  const { port } = req.body;
  if (!port) {
    return res.status(400).json({ error: 'Port path required' });
  }

  if (serialPort && serialPort.isOpen) {
    serialPort.close();
  }

  initSerialPort(port);
  res.json({ message: `Connecting to ${port}...` });
});

// Start server
const PORT = process.env.PORT || 3001;
// Bind to all interfaces so ESP32 on LAN can reach the server
server.listen(PORT, '0.0.0.0', () => {
  console.log(`
╔════════════════════════════════════════════════════════╗
║     Smart Mining Helmet - Surface Server               ║
║     Real-time Data Gateway                             ║
╚════════════════════════════════════════════════════════╝

🌐 Server running on: http://localhost:${PORT}
🌐 LAN access (use your Mac's IP): http://${require('os').networkInterfaces()?.en0?.find(i=>i.family==='IPv4')?.address || 'YOUR_IP'}:${PORT}
🔌 WebSocket available on: ws://<your-ip>:${PORT}
📡 Waiting for serial connection...

To connect your LoRa gateway:
1. Connect ESP32 gateway via USB
2. Find port: GET http://localhost:${PORT}/api/ports
3. Connect: POST http://localhost:${PORT}/api/connect 
   Body: { "port": "/dev/cu.usbserial-XXXX" }

Or set PORT environment variable and restart:
   PORT=/dev/cu.usbserial-XXXX node server.js
  `);

  // Auto-detect and connect to serial port
  SerialPort.list().then(ports => {
    console.log('\n📋 Available serial ports:');
    ports.forEach(port => {
      console.log(`  - ${port.path} ${port.manufacturer || ''}`);
    });

    // Try to auto-connect to ESP32
    const esp32Port = ports.find(p => 
      p.manufacturer && (
        p.manufacturer.includes('Silicon Labs') ||
        p.manufacturer.includes('FTDI') ||
        p.manufacturer.includes('CH340')
      )
    );

    if (esp32Port) {
      console.log(`\n🔄 Auto-connecting to ${esp32Port.path}...`);
      initSerialPort(esp32Port.path);
    } else {
      console.log('\n⚠️  No ESP32 detected. Please connect manually.');
    }
  });
});

// Handle graceful shutdown
process.on('SIGINT', () => {
  console.log('\n\n🛑 Shutting down server...');
  if (serialPort && serialPort.isOpen) {
    serialPort.close();
  }
  server.close(() => {
    console.log('✓ Server closed');
    process.exit(0);
  });
});
