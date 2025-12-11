/*
 * SMART MINING HELMET SYSTEM - WiFi Version
 * ESP32 DevKit V1 based safety helmet for underground miners
 * Uses WiFi instead of LoRa - No gateway needed!
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPS++.h>
#include <DHT.h>

// ===== WiFi CONFIGURATION =====
const char* ssid = "MLUNGISI";        // Change to your WiFi name
const char* password = "12345678";    // Change to your WiFi password

// Server configuration (use your Mac's LAN IP)
const char* serverHost = "172.20.10.5";   // <— Your Mac's IP
const uint16_t serverPort = 3001;
const char* dataPath = "/api/data";
const char* healthPath = "/health";

// ===== PIN DEFINITIONS =====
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
#define ULTRASONIC_THRESHOLD 50  // cm - distance for falling object alert
#define TEMP_WARNING 35  // Celsius
#define TEMP_CRITICAL 38
#define HUMIDITY_WARNING 80  // %
#define MOTION_TIMEOUT 30000  // 30 seconds without motion triggers alert

// ===== GLOBAL OBJECTS =====
DHT dht(DHT_PIN, DHT_TYPE);
TinyGPSPlus gps;
HardwareSerial gpsSerial(2);
HTTPClient http;
WiFiClient client;
bool serverVerified = false;  // set true after successful health check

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
  Serial.println("\n\nSmart Mining Helmet - WiFi Version");
  Serial.println("===================================");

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
  Serial.println("✓ DHT22 initialized");

  // Initialize GPS
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  Serial.println("✓ GPS initialized");

  // Connect to WiFi
  connectWiFi();

  helmetData.helmetId = HELMET_ID;
  setLED(SAFE);
  Serial.println("\n✓ System ready!");
  Serial.println("Sending data to: http://" + String(serverHost) + ":" + String(serverPort) + String(dataPath));
  Serial.println("=====================================\n");
}

// ===== WiFi CONNECTION =====
void connectWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✓ WiFi connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n✗ WiFi connection failed!");
    Serial.println("Will retry...");
  }
}

// ===== MAIN LOOP =====
void loop() {
  unsigned long currentMillis = millis();

  // Check WiFi connection
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected! Reconnecting...");
    connectWiFi();
  }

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

  long duration = pulseIn(ULTRASONIC_ECHO, HIGH, 30000);
  if (duration == 0) return -1;

  int distance = duration * 0.034 / 2;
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

  if (helmetData.objectAlert) {
    newStatus = DANGER;
    soundAlarm(3);
  } else if (helmetData.temperature > TEMP_CRITICAL) {
    newStatus = DANGER;
    soundAlarm(2);
  } else if (helmetData.temperature > TEMP_WARNING || 
             helmetData.humidity > HUMIDITY_WARNING ||
             (millis() - lastMotionTime > MOTION_TIMEOUT)) {
    newStatus = WARNING;
    soundAlarm(1);
  }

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

// ===== BUZZER CONTROL =====
void soundAlarm(int urgency) {
  static unsigned long lastBeep = 0;
  unsigned long interval = 0;

  switch (urgency) {
    case 1: interval = 2000; break;
    case 2: interval = 1000; break;
    case 3: interval = 300; break;
  }

  if (millis() - lastBeep > interval) {
    tone(BUZZER_PIN, 2000, 200);
    lastBeep = millis();
  }
}

// ===== WiFi COMMUNICATION =====
void transmitData() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("✗ WiFi not connected - skipping transmission");
    return;
  }

  // Log current WiFi state and IP to aid debugging
  Serial.printf("WiFi status: %s | Local IP: %s\n",
                WiFi.status() == WL_CONNECTED ? "connected" : "disconnected",
                WiFi.localIP().toString().c_str());

  // One-time server health check (GET /health)
  if (!serverVerified) {
    Serial.println("Pinging server /health...");
    // Prefer explicit host/port/path overload to avoid any URL parsing quirks
    http.begin(client, serverHost, serverPort, String(healthPath));
    http.setTimeout(7000);
    int hc = http.GET();
    if (hc == 200) {
      Serial.println("✓ Server health OK");
      serverVerified = true;
    } else {
      Serial.printf("✗ Server health failed: %d\n", hc);
    }
    http.end();
  }

  // Create JSON payload
  String jsonData = "{";
  jsonData += "\"id\":" + String(helmetData.helmetId) + ",";
  jsonData += "\"latitude\":" + String(helmetData.latitude, 6) + ",";
  jsonData += "\"longitude\":" + String(helmetData.longitude, 6) + ",";
  jsonData += "\"temp\":" + String(helmetData.temperature, 1) + ",";
  jsonData += "\"humidity\":" + String(helmetData.humidity, 1) + ",";
  jsonData += "\"distance\":" + String(helmetData.distance) + ",";
  jsonData += "\"motion\":" + String(helmetData.motionDetected ? "true" : "false") + ",";
  jsonData += "\"objDetected\":" + String(helmetData.objectAlert ? "true" : "false") + ",";
  jsonData += "\"timestamp\":" + String(helmetData.timestamp);
  jsonData += "}";

  // Send HTTP POST request
  // Prefer explicit host/port/path overload
  http.begin(client, serverHost, serverPort, String(dataPath));
  http.setTimeout(7000);  // increase timeout to avoid premature failures
  http.addHeader("Content-Type", "application/json");
  
  int httpResponseCode = http.POST(jsonData);
  
  if (httpResponseCode > 0) {
    Serial.print("✓ Data sent - Response: ");
    Serial.println(httpResponseCode);
    if (httpResponseCode == 200) {
      serverVerified = true;
    }
  } else {
    Serial.print("✗ Error sending data: ");
    Serial.println(http.errorToString(httpResponseCode));
    // If POST failed, force re-verify on next attempt
    serverVerified = false;
  }
  
  http.end();
}
