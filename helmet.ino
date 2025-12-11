/*
 * SMART MINING HELMET SYSTEM
 * ESP32 DevKit V1 based safety helmet for underground miners
 * Features: Real-time tracking, environmental monitoring, falling object detection
 */

#include <LoRa.h>
#include <TinyGPS++.h>
#include <DHT.h>

// ===== PIN DEFINITIONS =====
// LoRa Module (SPI)
#define LORA_SCK 18
#define LORA_MISO 19
#define LORA_MOSI 23
#define LORA_CS 5
#define LORA_RST 14
#define LORA_IRQ 2

// GPS Module (Serial2)
#define GPS_RX 16
#define GPS_TX 17

// Sensors
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define ULTRASONIC_TRIG 25
#define ULTRASONIC_ECHO 26
#define PIR_PIN 27

// LED Strip (Traffic Light)
#define LED_RED 32
#define LED_YELLOW 33
#define LED_GREEN 15

// Buzzer
#define BUZZER_PIN 13

// ===== CONFIGURATION =====
#define HELMET_ID 1  // Unique ID for each miner
#define LORA_FREQUENCY 915E6  // 915MHz (US) or 868E6 (EU)
#define ULTRASONIC_THRESHOLD 50  // cm - distance for falling object alert
#define TEMP_WARNING 35  // Celsius
#define TEMP_CRITICAL 38
#define HUMIDITY_WARNING 80  // %
#define MOTION_TIMEOUT 30000  // 30 seconds without motion triggers alert

// ===== GLOBAL OBJECTS =====
DHT dht(DHT_PIN, DHT_TYPE);
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);

// ===== STATE VARIABLES =====
struct HelmetData {
  int helmetId;
  float latitude;
  float longitude;
  float temperature;
  float humidity;
  int distance;
  bool motionDetected;
  bool objectAlert;
  unsigned long timestamp;
} helmetData;

unsigned long lastMotionTime = 0;
unsigned long lastTransmit = 0;
unsigned long lastSensorRead = 0;
const unsigned long TRANSMIT_INTERVAL = 2000;  // Send data every 2 seconds
const unsigned long SENSOR_INTERVAL = 1000;    // Read sensors every second

enum SafetyStatus {
  SAFE,
  WARNING,
  DANGER
};

SafetyStatus currentStatus = SAFE;

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  Serial.println("Smart Mining Helmet Initializing...");

  // Initialize pins
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(ULTRASONIC_TRIG, OUTPUT);
  pinMode(ULTRASONIC_ECHO, INPUT);

  // Initial LED test
  testLEDs();

  // Initialize DHT22
  dht.begin();
  Serial.println("DHT22 initialized");

  // Initialize GPS
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("GPS initialized");

  // Initialize LoRa (OPTIONAL - comment out if no LoRa module)
  // NOTE: If you don't have LoRa, comment out this entire section
  /*
  LoRa.setPins(LORA_CS, LORA_RST, LORA_IRQ);
  if (!LoRa.begin(LORA_FREQUENCY)) {
    Serial.println("LoRa initialization failed!");
    while (1) {
      blinkError();
    }
  }
  LoRa.setSpreadingFactor(12);  // Max range
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(8);
  LoRa.setTxPower(20);  // Max power
  Serial.println("LoRa initialized successfully");
  */
  Serial.println("LoRa disabled - using USB Serial only");

  helmetData.helmetId = HELMET_ID;
  setLED(SAFE);
  Serial.println("System ready!");
}

// ===== MAIN LOOP =====
void loop() {
  unsigned long currentMillis = millis();

  // Read sensors periodically
  if (currentMillis - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = currentMillis;
    readSensors();
    evaluateSafety();
  }

  // Transmit data periodically
  if (currentMillis - lastTransmit >= TRANSMIT_INTERVAL) {
    lastTransmit = currentMillis;
    transmitData();
  }

  // Update GPS continuously
  updateGPS();

  // Check for incoming messages
  receiveData();
}

// ===== SENSOR FUNCTIONS =====
void readSensors() {
  // Read temperature and humidity
  helmetData.temperature = dht.readTemperature();
  helmetData.humidity = dht.readHumidity();

  // Check for NaN
  if (isnan(helmetData.temperature)) helmetData.temperature = 0;
  if (isnan(helmetData.humidity)) helmetData.humidity = 0;

  // Read PIR motion sensor
  helmetData.motionDetected = digitalRead(PIR_PIN);
  if (helmetData.motionDetected) {
    lastMotionTime = millis();
  }

  // Read ultrasonic distance (falling object detection)
  helmetData.distance = getDistance();
  helmetData.objectAlert = (helmetData.distance > 0 && helmetData.distance < ULTRASONIC_THRESHOLD);

  helmetData.timestamp = millis();

  // Debug output
  Serial.printf("Temp: %.1f°C | Humid: %.1f%% | Dist: %dcm | Motion: %d | Alert: %d\n",
                helmetData.temperature, helmetData.humidity, helmetData.distance,
                helmetData.motionDetected, helmetData.objectAlert);
}

int getDistance() {
  digitalWrite(ULTRASONIC_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_TRIG, LOW);

  long duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000);  // 30ms timeout
  if (duration == 0) return -1;  // No echo

  int distance = duration * 0.034 / 2;  // Convert to cm
  return distance;
}

void updateGPS() {
  while (gpsSerial.available() > 0) {
    if (gps.encode(gpsSerial.read())) {
      if (gps.location.isValid()) {
        helmetData.latitude = gps.location.lat();
        helmetData.longitude = gps.location.lng();
      }
    }
  }
}

// ===== SAFETY EVALUATION =====
void evaluateSafety() {
  SafetyStatus newStatus = SAFE;

  // Check for critical conditions
  if (helmetData.objectAlert) {
    newStatus = DANGER;
    soundAlarm(3);  // Urgent alarm
  } else if (helmetData.temperature > TEMP_CRITICAL) {
    newStatus = DANGER;
    soundAlarm(2);
  } else if (helmetData.temperature > TEMP_WARNING || 
             helmetData.humidity > HUMIDITY_WARNING ||
             (millis() - lastMotionTime > MOTION_TIMEOUT)) {
    newStatus = WARNING;
    soundAlarm(1);
  }

  // Update LED if status changed
  if (newStatus != currentStatus) {
    currentStatus = newStatus;
    setLED(currentStatus);
  }
}

// ===== LED CONTROL =====
void setLED(SafetyStatus status) {
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_GREEN, LOW);

  switch (status) {
    case SAFE:
      digitalWrite(LED_GREEN, HIGH);
      break;
    case WARNING:
      digitalWrite(LED_YELLOW, HIGH);
      break;
    case DANGER:
      digitalWrite(LED_RED, HIGH);
      break;
  }
}

void testLEDs() {
  Serial.println("Testing LEDs...");
  digitalWrite(LED_RED, HIGH);
  delay(300);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_YELLOW, HIGH);
  delay(300);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_GREEN, HIGH);
  delay(300);
  digitalWrite(LED_GREEN, LOW);
}

void blinkError() {
  digitalWrite(LED_RED, HIGH);
  delay(200);
  digitalWrite(LED_RED, LOW);
  delay(200);
}

// ===== BUZZER CONTROL =====
void soundAlarm(int urgency) {
  static unsigned long lastBeep = 0;
  unsigned long interval = 0;

  switch (urgency) {
    case 1:  // Warning
      interval = 2000;
      break;
    case 2:  // Critical
      interval = 1000;
      break;
    case 3:  // Emergency
      interval = 300;
      break;
  }

  if (millis() - lastBeep > interval) {
    tone(BUZZER_PIN, 2000, 200);
    lastBeep = millis();
  }
}

// ===== LORA COMMUNICATION =====
void transmitData() {
  // Create data packet
  String packet = String(helmetData.helmetId) + "," +
                  String(helmetData.latitude, 6) + "," +
                  String(helmetData.longitude, 6) + "," +
                  String(helmetData.temperature, 1) + "," +
                  String(helmetData.humidity, 1) + "," +
                  String(helmetData.distance) + "," +
                  String(helmetData.motionDetected) + "," +
                  String(helmetData.objectAlert) + "," +
                  String(helmetData.timestamp);

  // Send via USB Serial (for direct connection)
  Serial.print("Transmitted: ");
  Serial.println(packet);
  
  // OPTIONAL: Uncomment below if you add LoRa module later
  // Send via LoRa
  // LoRa.beginPacket();
  // LoRa.print(packet);
  // LoRa.endPacket();
}

void receiveData() {
  // Check for commands via USB Serial
  if (Serial.available()) {
    String received = Serial.readStringUntil('\n');
    received.trim();
    Serial.println("Received command: " + received);
    processCommand(received);
  }
  
  // OPTIONAL: Uncomment if you add LoRa module later
  /*
  int packetSize = LoRa.parsePacket();
  if (packetSize) {
    String received = "";
    while (LoRa.available()) {
      received += (char)LoRa.read();
    }
    
    int rssi = LoRa.packetRssi();
    Serial.printf("Received: %s (RSSI: %d)\n", received.c_str(), rssi);
    processCommand(received);
  }
  */
}

void processCommand(String cmd) {
  if (cmd.startsWith("CMD:" + String(HELMET_ID))) {
    if (cmd.indexOf("LIGHT_AUTO") > 0) {
      Serial.println("Light automation activated");
      // Implement light automation based on motion
    } else if (cmd.indexOf("STATUS_REQ") > 0) {
      transmitData();  // Send immediate status update
    }
  }
}

// ===== LIGHT AUTOMATION =====
// This function can be called to control helmet light based on motion
void autoLight() {
  if (helmetData.motionDetected) {
    // Turn on helmet light (connect to relay or LED driver)
    Serial.println("Light ON - Motion detected");
  } else {
    // Turn off after timeout to save battery
    if (millis() - lastMotionTime > 60000) {  // 1 minute
      Serial.println("Light OFF - No motion");
    }
  }
}