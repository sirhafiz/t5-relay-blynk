// Blynk 2.0 credentials
#define BLYNK_TEMPLATE_ID "xxxxxxx"
#define BLYNK_TEMPLATE_NAME "xxxxx"
#define BLYNK_AUTH_TOKEN "xxxxxxxx"

// WiFi credentials
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASSWORD "your_wifi_password"

// Include necessary libraries
#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

// Define relay pin
#define RELAY_PIN 13  // GPIO 13 for relay (active LOW)

// Variables for non-blocking delay
unsigned long relayStartTime = 0;
const unsigned long relayDuration = 5000;  // 5 seconds
bool relayActive = false;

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
}