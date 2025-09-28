// Blynk 2.0 credentials
#define BLYNK_TEMPLATE_ID "TMPL6vSjZ49Ui"
#define BLYNK_TEMPLATE_NAME "fish feeder"
#define BLYNK_AUTH_TOKEN "66dSoihYU7yJNsf7GeJuDKeYJ_-Or2uF"

// WiFi credentials
#define WIFI_SSID "Redmi13"
#define WIFI_PASSWORD "ha.fiz123"

// Include necessary libraries
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Define pins
#define RELAY_PIN 13    // GPIO 13 for relay (active LOW)
#define TDS_PIN 35      // GPIO 35 for TDS sensor (analog)
#define TEMP_PIN 15     // GPIO 15 for DS18B20 temperature sensor

// Thresholds for events
#define TEMP_HIGH_THRESHOLD 28.0  // Temperature threshold for high (°C)
#define TDS_HIGH_THRESHOLD 500.0  // TDS threshold for high (ppm)
#define EC_CONVERSION_FACTOR 0.64 // TDS to EC conversion factor

// Variables for non-blocking delay (relay)
unsigned long relayStartTime = 0;
const unsigned long relayDuration = 5000;  // 5 seconds
bool relayActive = false;

// Variables for sensor readings
unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 2000;  // Read sensors every 2 seconds

// Setup OneWire and DallasTemperature for DS18B20
OneWire oneWire(TEMP_PIN);
DallasTemperature sensors(&oneWire);

// Blynk virtual pin handler for V0 (switch in app)
BLYNK_WRITE(V0) {
  int value = param.asInt();  // Get value from Blynk (0 = OFF, 1 = ON)
  if (value == 1 && !relayActive) {  // Only trigger if relay is not already active
    digitalWrite(RELAY_PIN, LOW);    // Turn relay ON (active LOW)
    Serial.println("Relay ON");
    relayStartTime = millis();       // Record start time
    relayActive = true;              // Mark relay as active
  }
}

void setup() {
  // Initialize serial for debugging
  Serial.begin(115200);
  
  // Set relay pin as output and initial state OFF
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // OFF initially (active LOW)
  
  // Initialize DS18B20 sensor
  sensors.begin();
  
  // Connect to WiFi
  Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected! IP: " + WiFi.localIP().toString());
  
  // Initialize Blynk with credentials
  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  Blynk.run();  // Handle Blynk communication
  
  // Check if relay is active and 5 seconds have passed
  if (relayActive && (millis() - relayStartTime >= relayDuration)) {
    digitalWrite(RELAY_PIN, HIGH);  // Turn relay OFF
    Serial.println("Relay OFF");
    relayActive = false;            // Reset relay state
  }
  
  // Read sensors every 2 seconds
  if (millis() - lastSensorRead >= sensorInterval) {
    // Read TDS sensor (analog value, 0-4095 for ESP32)
    int tdsValue = analogRead(TDS_PIN);
    // Convert to approximate ppm (example calibration, adjust as needed)
    float tdsPpm = map(tdsValue, 0, 4095, 0, 1000);  // Adjust range based on sensor
    
    // Calculate EC (µS/cm) from TDS
    float ecValue = tdsPpm * EC_CONVERSION_FACTOR;
    
    // Read DS18B20 temperature
    sensors.requestTemperatures();
    float temperature = sensors.getTempCByIndex(0);  // Get temperature in Celsius
    
    // Send sensor data to Blynk
    Blynk.virtualWrite(V1, tdsPpm);      // Send TDS to virtual pin V1
    Blynk.virtualWrite(V2, temperature);  // Send temperature to virtual pin V2
    Blynk.virtualWrite(V3, ecValue);      // Send EC to virtual pin V3
    
    // Trigger Blynk events based on thresholds
    if (temperature > TEMP_HIGH_THRESHOLD) {
      Blynk.logEvent("high_temperature", String("Temperature is high: ") + temperature + " °C");
    } else {
      Blynk.logEvent("normal_temperature", String("Temperature is normal: ") + temperature + " °C");
    }
    
    if (tdsPpm > TDS_HIGH_THRESHOLD) {
      Blynk.logEvent("high_tds", String("TDS is high: ") + tdsPpm + " ppm");
    } else {
      Blynk.logEvent("normal_tds", String("TDS is normal: ") + tdsPpm + " ppm");
    }
    
    // Print sensor data to Serial
    Serial.print("TDS: ");
    Serial.print(tdsPpm);
    Serial.println(" ppm");
    Serial.print("EC: ");
    Serial.print(ecValue);
    Serial.println(" µS/cm");
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" °C");
    
    lastSensorRead = millis();  // Update last read time
  }
}