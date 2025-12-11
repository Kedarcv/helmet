/*
 * LORA GATEWAY - Surface Receiver
 * Upload this code to your surface ESP32 (Gateway)
 * This receives data from mining helmets and forwards to computer via USB Serial
 */

#include <LoRa.h>

// ===== PIN DEFINITIONS (Same as helmet) =====
#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS 5
#define LORA_RST 14
#define LORA_IRQ 2

// ===== CONFIGURATION =====
#define LORA_FREQUENCY 915E6  // Must match helmet frequency (915MHz US, 868MHz EU)

void setup() {
  // Initialize Serial for communication with computer
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("Smart Mining Helmet - LoRa Gateway");
  Serial.println("===================================");
  Serial.println("Initializing...");
  
  // Initialize LoRa module
  LoRa.setPins(LORA_CS, LORA_RST, LORA_IRQ);
  
  if (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println("LoRa initialization failed!");
    Serial.println("Check connections:");
    Serial.println("  - LoRa module connected?");
    Serial.println("  - Antenna attached?");
    Serial.println("  - Power supply stable?");
    while (1) {
      delay(1000);
    }
  }
  
  // Configure LoRa settings (MUST match helmet settings)
  LoRa.setSpreadingFactor(12);      // Max range
  LoRa.setSignalBandwidth(125E3);   // 125kHz
  LoRa.setCodingRate4(8);           // Error correction
  LoRa.setTxPower(20);              // 20dBm (100mW)
  
  Serial.println("LoRa Gateway Ready!");
  Serial.println("Listening for helmets...");
  Serial.println("----------------------------------------------");
}

void loop() {
  // Check for incoming LoRa packets
  int packetSize = LoRa.parsePacket();
  
  if (packetSize) {
    String received = "";
    
    // Read the entire packet
    while (LoRa.available()) {
      received += (char)LoRa.read();
    }
    
    // Get signal quality metrics
    int rssi = LoRa.packetRssi();       // Signal strength
    float snr = LoRa.packetSnr();       // Signal-to-noise ratio
    
    // Forward data to computer via Serial
    // This is what server.js reads and parses
    Serial.print("Received: ");
    Serial.print(received);
    Serial.print(" (RSSI: ");
    Serial.print(rssi);
    Serial.print(" dBm, SNR: ");
    Serial.print(snr);
    Serial.println(" dB)");
    
    // Optional: Send acknowledgment back to helmet
    // Uncomment if you want bidirectional communication
    // sendAcknowledgment(received);
  }
  
  // Check for commands from computer (via Serial)
  if (Serial.available()) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    
    if (command.startsWith("CMD:")) {
      // Forward command to helmet via LoRa
      LoRa.beginPacket();
      LoRa.print(command);
      LoRa.endPacket();
      Serial.println("Sent: " + command);
    }
  }
}

// Optional: Send acknowledgment to helmet
void sendAcknowledgment(String data) {
  // Extract helmet ID from data (first field)
  int commaIndex = data.indexOf(',');
  String helmetId = data.substring(0, commaIndex);
  
  // Send ACK back to helmet
  LoRa.beginPacket();
  LoRa.print("ACK:" + helmetId);
  LoRa.endPacket();
}

// Function to check signal quality
void printSignalQuality(int rssi, float snr) {
  Serial.print("Signal Quality: ");
  
  if (rssi > -50) {
    Serial.print("Excellent");
  } else if (rssi > -60) {
    Serial.print("Very Good");
  } else if (rssi > -70) {
    Serial.print("Good");
  } else if (rssi > -80) {
    Serial.print("Fair");
  } else if (rssi > -90) {
    Serial.print("Weak");
  } else {
    Serial.print("Very Weak");
  }
  
  Serial.print(" (RSSI: ");
  Serial.print(rssi);
  Serial.print(" dBm, SNR: ");
  Serial.print(snr);
  Serial.println(" dB)");
}

/*
 * EXPECTED DATA FORMAT FROM HELMETS:
 * ----------------------------------
 * ID,Latitude,Longitude,Temp,Humidity,Distance,Motion,Alert,Timestamp
 * 
 * Example:
 * 1,37.774929,-122.419416,28.5,65.2,120,1,0,1234567890
 * 
 * Fields:
 * - ID: Helmet number (1, 2, 3...)
 * - Latitude: GPS decimal degrees
 * - Longitude: GPS decimal degrees  
 * - Temp: Temperature in Celsius
 * - Humidity: Relative humidity %
 * - Distance: Ultrasonic reading in cm
 * - Motion: 1=detected, 0=none
 * - Alert: 1=falling object, 0=clear
 * - Timestamp: Milliseconds since boot
 * 
 * SIGNAL STRENGTH REFERENCE:
 * --------------------------
 * RSSI (Received Signal Strength Indicator):
 *   > -50 dBm: Excellent (0-10m)
 *   -50 to -60: Very Good (10-100m)
 *   -60 to -70: Good (100-500m)
 *   -70 to -80: Fair (500-1000m)
 *   -80 to -90: Weak (1-2km)
 *   < -90 dBm: Very Weak (2km+)
 * 
 * SNR (Signal-to-Noise Ratio):
 *   > 10 dB: Excellent
 *   5 to 10: Good
 *   0 to 5: Fair
 *   < 0: Poor (but still receivable)
 * 
 * TROUBLESHOOTING:
 * ---------------
 * 1. No data received?
 *    - Check helmet is powered on
 *    - Verify same frequency (915MHz/868MHz)
 *    - Confirm antennas connected
 *    - Check spreading factor matches
 * 
 * 2. Weak signal?
 *    - Add/improve antennas
 *    - Reduce obstructions
 *    - Add repeater nodes
 *    - Increase TX power (max 20dBm)
 * 
 * 3. Data corruption?
 *    - Check power supply stability
 *    - Reduce transmission rate
 *    - Increase coding rate
 *    - Check for interference
 */
