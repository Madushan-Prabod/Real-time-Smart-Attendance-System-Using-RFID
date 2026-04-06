#include <ESP8266WiFi.h>
#include <Wire.h> 
#include <LiquidCrystal_I2C.h>
#include <SPI.h> 
#include <RFID.h>
#include "FirebaseESP8266.h"  
#include <NTPClient.h>
#include <WiFiUdp.h>

#define FIREBASE_HOST "mqtt-585b9-default-rtdb.firebaseio.com"
#define FIREBASE_AUTH "YU3AVsUEtuW7mn0YvY62tFELcBPfkKPh1dhJ4FLl"

RFID rfid(15, 16);  // D8: SDA, D0: RST 
unsigned char str[MAX_LEN]; 
LiquidCrystal_I2C lcd(0x27, 16, 2);  

WiFiUDP ntpUDP;
const long utcOffsetInSeconds = 19800; 
NTPClient timeClient(ntpUDP, "pool.ntp.org");

const char ssid[] = "attendance";
const char pass[] = "11111112";

String uidPath = "/";
FirebaseConfig config;
FirebaseAuth auth;
FirebaseData firebaseData;

unsigned long lastMillis = 0;
const int red = 2;  // D4
const int green = 0;  // D3
String alertMsg;
String device_id = "device11";
boolean checkIn = true;

void connect() {
  Serial.print("Checking WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("\nConnected!");
}

void setup() {
  Serial.begin(9600);
  WiFi.begin(ssid, pass);

  pinMode(red, OUTPUT);
  pinMode(green, OUTPUT);
  lcd.init();
  lcd.clear();
  lcd.backlight();

  SPI.begin();
  rfid.init();

  timeClient.begin();
  timeClient.setTimeOffset(utcOffsetInSeconds);
  connect();

  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void checkAccess(String temp) {
  FirebaseJson json;  // Declare the FirebaseJson object

  lcd.setCursor(1, 0);   
  lcd.print("SCAN YOUR RFID");

  if (Firebase.getInt(firebaseData, uidPath + "/users/" + temp)) {
    String formattedDate;

    time_t epochTime = timeClient.getEpochTime();
    struct tm *ptm = gmtime((time_t *)&epochTime);
    formattedDate = String(ptm->tm_year + 1900) + "-" +
                    String(ptm->tm_mon + 1) + "-" +
                    String(ptm->tm_mday) + " " +
                    timeClient.getFormattedTime();

    if (firebaseData.intData() == 0) {  
      alertMsg = "CHECKING IN";
      lcd.setCursor(2, 1);   
      lcd.print(alertMsg);
      delay(1000);

      json.add("time", formattedDate);
      json.add("id", device_id);
      json.add("uid", temp);
      json.add("status", 1);

      Firebase.setInt(firebaseData, uidPath + "/users/" + temp, 1);
      Firebase.pushJSON(firebaseData, uidPath + "/attendence", json);
    } else if (firebaseData.intData() == 1) {
      alertMsg = "CHECKING OUT";
      lcd.setCursor(2, 1);   
      lcd.print(alertMsg);
      delay(1000);

      Firebase.setInt(firebaseData, uidPath + "/users/" + temp, 0);

      json.add("time", formattedDate);
      json.add("id", device_id);
      json.add("uid", temp);
      json.add("status", 0);
      Firebase.pushJSON(firebaseData, uidPath + "/attendence", json);
    }
  } else {
    Serial.println("FAILED");
    Serial.println("REASON: " + firebaseData.errorReason());
  }
}

void loop() {
  timeClient.update();
  if (rfid.findCard(PICC_REQIDL, str) == MI_OK) {
    String temp = "";
    if (rfid.anticoll(str) == MI_OK) { 
      for (int i = 0; i < 4; i++) {
        temp = temp + (0x0F & (str[i] >> 4)); 
        temp = temp + (0x0F & str[i]); 
      }
      checkAccess(temp);
    }
    rfid.selectTag(str);
  }
  rfid.halt();

  lcd.setCursor(1, 0);   
  lcd.print("SCAN YOUR RFID");
  lcd.setCursor(2, 1);   
  lcd.print("GATE CLOSE");
  delay(500);
  lcd.clear();
}
