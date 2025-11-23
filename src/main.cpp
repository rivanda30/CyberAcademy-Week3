#include <Arduino.h>
#include <WiFi.h>
#include <ESP32Time.h>
#include "FirebaseESP32.h"
#include "addons/TokenHelper.h" // helper untuk token callback

// WIFI credentials
#define WIFI_SSID "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// Firebase credentials
#define USER_EMAIL "rivanda30@gmail.com"
#define USER_PASSWORD "rivan123"
#define FIREBASE_PROJECT_ID "week-3-test-1"
#define API_KEY "AIzaSyD38TMeyi0Hb6F9tcCIZAjg2ZRayQCgV80"
#define DATABASE_URL "https://week-3-test-1-default-rtdb.firebaseio.com/"

// Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// ADC pin — GPIO34 input-only
const int zone_1_pin = 34;

// Sensor calibration
const int dry = 2700;
const int wet = 0;

String uid = "";

// RTC
ESP32Time rtc(0); // offset seconds (GMT+0)

void connectingWifi()
{
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Try to Connecting Wi-fi");
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(1000);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();
}

void setUpFirebase()
{
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Getting User UID");
  unsigned long start = millis();
  while ((auth.token.uid == "") && (millis() - start < 15000))
  {
    Serial.print('.');
    delay(500);
  }
  uid = String(auth.token.uid.c_str());
  Serial.println();
  Serial.print("User UID: ");
  Serial.println(uid);

  if (uid != "")
    Serial.println("Sign In berhasil");
  else
    Serial.println("Warning: Tidak mendapat UID (cek cred atau koneksi)");
}

int getSensorData(int sensor_pin)
{
  return analogRead(sensor_pin);
}

int map_value(int value)
{
  return map(value, wet, dry, 100, 0);
}

void setup()
{
  Serial.begin(115200);

  // jangan set GPIO34 sebagai OUTPUT
  pinMode(zone_1_pin, INPUT);

  connectingWifi();
  setUpFirebase();

  Serial.println("Complete!!! Start the program");
}

void loop()
{
  if (Firebase.ready())
  {
    Serial.println("------------Prepare to Send Data-------------");

    int zone_1_data = getSensorData(zone_1_pin);
    int zone_1_data_percent = map_value(zone_1_data);

    // buat JSON tanpa timestamp
    FirebaseJson zone_1_json;
    zone_1_json.add("zone", "Zone 1");
    zone_1_json.add("sensor_type", "Soil Moisture");

    FirebaseJson zone_1_sensor_value;
    zone_1_sensor_value.add("raw_value", zone_1_data);
    zone_1_sensor_value.add("percent_value", zone_1_data_percent);

    zone_1_json.add("sensor_value", zone_1_sensor_value);

    // debug print
    String jsonString;
    zone_1_json.toString(jsonString);
    Serial.println(jsonString);

    // push ke Firebase
    Serial.println("------------Sending Data-------------");
    if (Firebase.pushJSON(fbdo, "/soil_zone_1", zone_1_json))
    {
      Serial.println("PASSED");
      Serial.print("PATH: ");
      Serial.println(fbdo.dataPath());
      Serial.print("TYPE: ");
      Serial.println(fbdo.dataType());
    }
    else
    {
      Serial.println("FAILED");
      Serial.print("REASON: ");
      Serial.println(fbdo.errorReason());
    }
  }
  else
  {
    Serial.println("Firebase not ready");
  }

  Serial.println("============================================");
  delay(10000); // delay 10 detik
}
