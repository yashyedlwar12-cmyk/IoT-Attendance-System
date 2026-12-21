#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_Fingerprint.h>

const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// Google Apps Script Web App URL
const char* scriptURL = "YOUR_WEB_APP_URL";

HardwareSerial fingerSerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fingerSerial);

LiquidCrystal_I2C lcd(0x27, 16, 2);

int lastID = -1;

void setup() {
  Serial.begin(115200);

  fingerSerial.begin(57600, SERIAL_8N1, 16, 17);
  finger.begin(57600);

  lcd.init();
  lcd.backlight();
  lcd.print("Attendance Sys");

  if (!finger.verifyPassword()) {
    lcd.clear();
    lcd.print("Sensor Error");
    while (true) delay(1000);
  }

  WiFi.begin(ssid, password);
  lcd.clear();
  lcd.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  lcd.clear();
  lcd.print("Place Finger");
}

void loop() {
  int id = getFingerprintID();

  if (id > 0 && id != lastID) {
    lcd.clear();
    lcd.print("ID: ");
    lcd.print(id);

    sendAttendance(id);

    lastID = id;
    delay(3000);

    lcd.clear();
    lcd.print("Place Finger");
  }

  if (id == -1) {
    lastID = -1;
  }

  delay(100);
}

int getFingerprintID() {
  uint8_t p = finger.getImage();

  if (p != FINGERPRINT_OK)
    return -1;

  p = finger.image2Tz();

  if (p != FINGERPRINT_OK)
    return -1;

  p = finger.fingerSearch();

  if (p != FINGERPRINT_OK)
    return -1;

  return finger.fingerID;
}

void sendAttendance(int id) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String url = String(scriptURL) + "?id=" + String(id);

    http.begin(url);
    int response = http.GET();

    Serial.print("Server response: ");
    Serial.println(response);

    http.end();
  }
}