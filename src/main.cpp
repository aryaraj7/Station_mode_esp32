#include <WiFi.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>

// Wi-Fi credentials
const char* ssid = "Narayan 2G";
const char* password = "narayan516";

// Web server on port 80
WebServer server(80);

// LED pin
const int ledPin = 2;
bool ledState = false;

// Handle root request - serve index.html
void handleRoot() {
  File file = SPIFFS.open("/index.html", "r");
  if (!file) {
    server.send(500, "text/plain", "Failed to load index.html");
    return;
  }
  server.streamFile(file, "text/html");
  file.close();
}

// Handle LED actions via JSON POST
void handleLedAction() {
  // Read raw JSON string from POST body
  String body = server.arg("plain");

  // Parse JSON
  StaticJsonDocument<200> doc;
  DeserializationError error = deserializeJson(doc, body);

  if (error) {
    server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
    return;
  }

  // Extract "led_action" from JSON
  String action = doc["led_action"] | "";

  if (action == "toggle") {
    ledState = !ledState;
  } else if (action == "on") {
    ledState = true;
  } else if (action == "off") {
    ledState = false;
  }

  digitalWrite(ledPin, ledState);

  // Build JSON response
  StaticJsonDocument<200> resp;
  resp["status"] = ledState ? "on" : "off";

  String response;
  serializeJson(resp, response);

  server.send(200, "application/json", response);
}

// Scan and connect to Wi-Fi
void scanAndConnectWiFi() {
  Serial.println("Scanning for Wi-Fi networks...");
  int n = WiFi.scanNetworks();
  if (n == 0) {
    Serial.println("No networks found.");
    return;
  }

  for (int i = 0; i < n; ++i) {
    String foundSSID = WiFi.SSID(i);
    Serial.printf("Found network: %s\n", foundSSID.c_str());
    if (foundSSID == ssid) {
      Serial.printf("Connecting to %s...\n", ssid);
      WiFi.begin(ssid, password);
      while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.print(".");
      }
      Serial.println("\nConnected to Wi-Fi!");
      Serial.print("IP Address: ");
      Serial.println(WiFi.localIP());
      return;
    }
  }

  Serial.println("Specified network not found. Please check your SSID.");
}

void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, ledState);

  if (!SPIFFS.begin()) {
    Serial.println("Failed to mount SPIFFS");
    return;
  }

  scanAndConnectWiFi();

  // Routes
  server.on("/", HTTP_GET, handleRoot);
  server.on("/led", HTTP_POST, handleLedAction);

  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();
}