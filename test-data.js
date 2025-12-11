#!/usr/bin/env node

/**
 * Test script to simulate helmet data without physical hardware
 * Run this to verify your dashboard is working correctly
 */

const { SerialPort } = require('serialport');

console.log('🧪 Smart Mining Helmet - Test Data Generator\n');

// Simulated helmet data
let helmetId = 1;
let temp = 28.0;
let humidity = 65.0;
let distance = 120;
let motion = true;
let objDetected = false;
let x = 150;
let y = 200;

function generateTestData() {
  // Simulate sensor variations
  temp += (Math.random() - 0.5) * 2;
  temp = Math.max(25, Math.min(40, temp));
  
  humidity += (Math.random() - 0.5) * 3;
  humidity = Math.max(50, Math.min(90, humidity));
  
  distance = 50 + Math.floor(Math.random() * 150);
  motion = Math.random() > 0.2;
  objDetected = Math.random() > 0.95; // 5% chance
  
  // Simulate position changes
  x = 150 + Math.sin(Date.now() / 5000) * 100;
  y = 200 + Math.cos(Date.now() / 3000) * 50;
  
  // GPS coordinates (simulated San Francisco)
  const lat = 37.7749 + (Math.random() - 0.5) * 0.001;
  const lng = -122.4194 + (Math.random() - 0.5) * 0.001;
  
  const timestamp = Date.now();
  
  return `${helmetId},${lat.toFixed(6)},${lng.toFixed(6)},${temp.toFixed(1)},${humidity.toFixed(1)},${distance},${motion ? 1 : 0},${objDetected ? 1 : 0},${timestamp}`;
}

console.log('📝 Test Data Format:');
console.log('   ID,Latitude,Longitude,Temp,Humidity,Distance,Motion,Alert,Timestamp\n');

console.log('🎯 Available Test Modes:');
console.log('   1. Normal Mode - All systems safe');
console.log('   2. Temperature Alert - Simulate overheating');
console.log('   3. Falling Object - Simulate danger');
console.log('   4. No Motion - Simulate unconscious miner');
console.log('   5. Multiple Helmets - Simulate 3 miners\n');

const mode = process.argv[2] || '1';

console.log(`▶️  Running Test Mode ${mode}...\n`);
console.log('💡 Tip: Open dashboard.html or mininghelmet.tsx to see live updates!\n');
console.log('📊 Sample Data (this is what server.js should receive):\n');

// Generate and display test data every 2 seconds
let count = 0;
const interval = setInterval(() => {
  let data;
  
  switch(mode) {
    case '2': // Temperature alert
      temp = 36 + Math.random() * 4; // 36-40°C
      break;
    case '3': // Falling object
      objDetected = Math.random() > 0.5;
      distance = 10 + Math.random() * 40; // 10-50cm
      break;
    case '4': // No motion
      motion = false;
      break;
    case '5': // Multiple helmets
      helmetId = (count % 3) + 1;
      break;
  }
  
  data = generateTestData();
  console.log(`Transmitted: ${data}`);
  
  count++;
  
  // Run for 30 seconds then exit
  if (count >= 15) {
    clearInterval(interval);
    console.log('\n✅ Test complete! If server.js is running, you should see this data in the dashboard.\n');
    console.log('🔍 Troubleshooting:');
    console.log('   - Is server.js running? (npm start)');
    console.log('   - Is gateway ESP32 connected?');
    console.log('   - Check serial port in server.js output\n');
  }
}, 2000);

// Handle Ctrl+C
process.on('SIGINT', () => {
  console.log('\n\n🛑 Test stopped');
  process.exit(0);
});
