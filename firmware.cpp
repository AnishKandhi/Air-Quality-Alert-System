
//const char* supabaseUrl = "https://iklghydwprmzeqlfjcyx.supabase.co/rest/v1/readings";
//const char* supabaseKey = "sb_publishable_yJguqcjUHwjODlLhFM6LCw_zGUp86b3";

#include <Wire.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SensirionI2cScd4x.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

const char* ssid = "SRIR"; 
const char* password = "ANISH123!";
const char* ntfyUrl = "https://ntfy.sh";

// --- Supabase BaaS Settings ---
const char* supabaseUrl = "https://iklghydwprmzeqlfjcyx.supabase.co/rest/v1/readings";
const char* supabaseKey = "sb_publishable_yJguqcjUHwjODlLhFM6LCw_zGUp86b3";
const char* deviceKey = "Akandhi123#"; 

const uint16_t CO2_THRESHOLD = 1000;        
const unsigned long COOLDOWN = 15 * 60000;  
unsigned long lastAlert = 0;
bool firstAlert = false;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
SensirionI2cScd4x scd4x;

bool ensureWifi() {
  if (WiFi.status() == WL_CONNECTED) return true;
  Serial.println("WiFi disconnected! Reconnecting...");
  WiFi.disconnect();
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.begin(ssid, password);
  int tries = 0;
  while (WiFi.status() != WL_CONNECTED && tries < 20) {
    delay(500);
    Serial.print(".");
    tries++;
  }
  Serial.println();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Reconnect failed.");
    return false;
  }
  return true;
}

void logToSupabase(uint16_t co2, float temp, float hum) {
  if (!ensureWifi()) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  if (http.begin(client, supabaseUrl)) {
    http.addHeader("Content-Type", "application/json");
    http.addHeader("apikey", supabaseKey);
    http.addHeader("Prefer", "return=minimal");

    String payload = "{\"co2\":" + String(co2) +
                     ",\"temp\":" + String(temp, 2) +
                     ",\"hum\":" + String(hum, 2) +
                     ",\"device_key\":\"" + String(deviceKey) + "\"}";

    int httpResponseCode = http.POST(payload);
    Serial.print("Supabase HTTP Response: ");
    Serial.println(httpResponseCode); 
    if (httpResponseCode != 201) {
      Serial.println(http.getString());
    }
    http.end();
  }
}

bool sendNtfyAlert(uint16_t co2, float temp, float hum) {
  if (!ensureWifi()) return false;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  if (http.begin(client, ntfyUrl)) {
    http.addHeader("Content-Type", "application/json");

    String payload = "{\"topic\":\"frisco_alerts_123\","
                     "\"title\":\"Poor Air Quality Alert\","
                     "\"priority\":4,"
                     "\"tags\":[\"warning\",\"wind_face\"],"
                     "\"message\":\"CO2 is high: " + String(co2) + " ppm | Temp: " + String(temp, 1) + " C | Hum: " + String(hum, 1) + "%\"}";

    int httpResponseCode = http.POST(payload);
    Serial.print("ntfy HTTP Response: ");
    Serial.println(httpResponseCode);
    if (httpResponseCode != 200) {
      Serial.println(http.getString());
    }
    http.end();
    return (httpResponseCode >= 200 && httpResponseCode < 300);
  }

  return false;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Wire.begin(21, 22);
  delay(1000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (1);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Connecting WiFi...");
  display.display();

  WiFi.mode(WIFI_STA);
  WiFi.setTxPower(WIFI_POWER_11dBm);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  int retries = 0;
  while (WiFi.status() != WL_CONNECTED && retries < 30) {
    delay(500);
    Serial.print(".");
    retries++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nWiFi connected! IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.print("\nWiFi FAILED! Status: ");
    Serial.println(WiFi.status());
  }

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("Initializing SCD40...");
  display.display();

  scd4x.begin(Wire, 0x62);
  
  uint16_t error;
  char errorMessage[256];
  
  scd4x.stopPeriodicMeasurement();
  delay(500);

  scd4x.setSensorAltitude(235);

  error = scd4x.startPeriodicMeasurement();
  if (error) {
    errorToString(error, errorMessage, sizeof(errorMessage));
    Serial.print("Start Error: ");
    Serial.println(errorMessage);
    
    display.setCursor(0, 16);
    display.println("SCD40 Error:");
    display.println(errorMessage);
    display.display();
    while (1);
  }
}

void loop() {
  uint16_t error;
  char errorMessage[256];
  
  delay(5000);

  bool isDataReady = false;
  error = scd4x.getDataReadyStatus(isDataReady);
  if (error) {
    Serial.print("Error getting data ready flag: ");
    errorToString(error, errorMessage, sizeof(errorMessage));
    Serial.println(errorMessage);
    return;
  }

  if (isDataReady) {
    uint16_t co2 = 0;
    float temperature = 0.0f;
    float humidity = 0.0f;
    
    error = scd4x.readMeasurement(co2, temperature, humidity);
    if (error) {
      Serial.print("Error reading measurement: ");
      errorToString(error, errorMessage, sizeof(errorMessage));
      Serial.println(errorMessage);
    } else if (co2 == 0) {
      Serial.println("Invalid sample detected.");
    } else {
      Serial.print("CO2: ");
      Serial.print(co2);
      Serial.print(" ppm, Temp: ");
      Serial.print(temperature);
      Serial.print(" C, Hum: ");
      Serial.print(humidity);
      Serial.println(" %");

      // 1. Log every reading to Supabase for live website graphs
      logToSupabase(co2, temperature, humidity);

      // 2. Check threshold and send alert
      if (co2 >= CO2_THRESHOLD) {
        if (!firstAlert || (millis() - lastAlert >= COOLDOWN)) {
          if (sendNtfyAlert(co2, temperature, humidity)) {
            lastAlertTime = millis();
            firstAlertSent = true;
          }
        }
      } else if (co2 < CO2_ALERT_THRESHOLD - 100) {
        firstAlertSent = false;
      }

      display.clearDisplay();
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println(F("--- SCD40 AIR SENSOR ---"));

      display.setTextSize(2);
      display.setCursor(0, 16);
      display.print(co2);
      display.setTextSize(1);
      display.print(" ppm");

      display.setTextSize(1);
      display.setCursor(0, 40);
      display.print("Temp: ");
      display.print(temperature, 1);
      display.print(" C");

      display.setCursor(0, 52);
      display.print("Hum:  ");
      display.print(humidity, 1);
      display.print(" %");

      display.display();
    }
  }
}
