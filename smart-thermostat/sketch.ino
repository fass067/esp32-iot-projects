#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define RELAY_PIN 26
#define LED_PIN 27
#define BTN_PIN 14
#define TEMP_THRESHOLD 28.0

const char* SSID = "Wokwi-GUEST";
const char* PASSWORD = "";

DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
WebServer server(80);

bool autoMode = true;
bool relayState = false;
bool lastBtnState = HIGH;
float currentTemp = 0.0;
float currentHum = 0.0;
unsigned long lastRead = 0;

void updateOutputs() {
  digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);
  digitalWrite(LED_PIN, relayState ? HIGH : LOW);
}

void drawOLED() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("ESP32 IoT Controller");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  display.setCursor(0, 16);
  display.printf("Temp:  %.1f C", currentTemp);
  display.setCursor(0, 28);
  display.printf("Hum:   %.1f %%", currentHum);
  display.setCursor(0, 40);
  display.printf("Mode:  %s", autoMode ? "AUTO (28C)" : "MANUAL");
  display.setCursor(0, 52);
  display.printf("Relay: %s | WiFi:%s", relayState ? "ON " : "OFF", WiFi.status() == WL_CONNECTED ? "OK" : "..");
  display.display();
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta http-equiv='refresh' content='5'><title>ESP32 IoT</title></head>"
                "<body style='font-family:sans-serif;max-width:400px;margin:2rem auto;'>"
                "<h2>ESP32 Smart Controller</h2>"
                "<p><b>Temperature:</b> " + String(currentTemp, 1) + " &deg;C</p>"
                "<p><b>Humidity:</b> " + String(currentHum, 1) + " %</p>"
                "<p><b>Mode:</b> " + String(autoMode ? "AUTO" : "MANUAL") + "</p>"
                "<p><b>Relay:</b> " + String(relayState ? "ON" : "OFF") + "</p>"
                "<a href='/toggle'><button>Toggle Relay (Manual)</button></a> "
                "<a href='/auto'><button>Auto Mode</button></a>"
                "</body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
    while (true) delay(1000);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 20);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(SSID, PASSWORD, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.printf("\nWiFi Connected | IP: %s\n", WiFi.localIP().toString().c_str());

  server.on("/", handleRoot);
  server.on("/toggle", []() {
    autoMode = false;
    relayState = !relayState;
    updateOutputs();
    drawOLED();
    server.sendHeader("Location", "/");
    server.send(303);
  });
  server.on("/auto", []() {
    autoMode = true;
    server.sendHeader("Location", "/");
    server.send(303);
  });
  server.begin();
}

void loop() {
  server.handleClient();

  bool btn = digitalRead(BTN_PIN);
  if (lastBtnState == HIGH && btn == LOW) {
    autoMode = !autoMode;
    if (!autoMode) relayState = !relayState;
    updateOutputs();
    drawOLED();
    Serial.printf("[BTN] Mode=%s | Relay=%s\n", autoMode ? "AUTO" : "MANUAL", relayState ? "ON" : "OFF");
    delay(200);
  }
  lastBtnState = btn;

  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t) && !isnan(h)) {
      currentTemp = t;
      currentHum = h;
      if (autoMode) {
        relayState = (currentTemp >= TEMP_THRESHOLD);
        updateOutputs();
      }
      drawOLED();
      Serial.printf("{\"temp\":%.1f,\"hum\":%.1f,\"mode\":\"%s\",\"relay\":\"%s\"}\n",
                    currentTemp, currentHum, autoMode ? "AUTO" : "MANUAL", relayState ? "ON" : "OFF");
    }
  }
}
