// Station météo IoT — ESP32 + DHT22 + écran OLED
// Projet preuve 48h : fonctionne dans le simulateur Wokwi, sans acheter de matériel.
// Bibliothèques à installer dans Arduino IDE : DHT sensor library (Adafruit), Adafruit Unified Sensor, Adafruit SSD1306, Adafruit GFX

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define DHT_PIN 4
#define DHT_TYPE DHT22
#define LED_PIN 2          // LED intégrée de l'ESP32
#define SEUIL_ALERTE 30.0 // alerte si température > 30 °C

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
DHT dht(DHT_PIN, DHT_TYPE);

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Ecran OLED introuvable");
    while (true) { delay(100); }
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Station meteo IoT");
  display.println("Demarrage...");
  display.display();
  delay(2000);
}

void loop() {
  float humidite = dht.readHumidity();
  float temperature = dht.readTemperature(); // en °C

  if (isnan(humidite) || isnan(temperature)) {
    Serial.println("Erreur de lecture du DHT22");
    delay(2000);
    return;
  }

  bool alerte = temperature > SEUIL_ALERTE;
  digitalWrite(LED_PIN, alerte ? HIGH : LOW);

  display.clearDisplay();
  display.setCursor(0, 0);
  display.setTextSize(1);
  display.println("Station meteo IoT");
  display.setTextSize(2);
  display.print(temperature, 1);
  display.println(" C");
  display.print(humidite, 0);
  display.println(" % HR");
  display.setTextSize(1);
  display.println(alerte ? "ALERTE : il fait chaud !" : "Conditions normales");
  display.display();

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print(" C | Humidite: ");
  Serial.print(humidite);
  Serial.println(" %");

  delay(2000);
}
