#include <ESP8266WiFi.h>
#include <SPI.h> 
#include <RFID.h>
#include "FirebaseESP8266.h"  


#define FIREBASE_HOST "mqtt-585b9-default-rtdb.firebaseio.com" 
#define FIREBASE_AUTH "YU3AVsUEtuW7mn0YvY62tFELcBPfkKPh1dhJ4FLl"
RFID rfid(15, 16);       
unsigned char str[MAX_LEN]; 

const char ssid[] = "attendance";
const char pass[] = "11111112";

String uidPath= "/";
FirebaseConfig config;
FirebaseAuth auth;
FirebaseData firebaseData;

void connect() {
  Serial.print("Checking WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("\nConnected!");
}

void setup()
{
  Serial.begin(115200);
  WiFi.begin(ssid, pass);

  SPI.begin();
  rfid.init();
  
  connect();

  // Configure Firebase
  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  
  // Start Firebase connection
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void pushUser (String temp)    //Function to check if an identified tag is registered to allow access
{ 
   Serial.println("PUSHING USER ID: "+temp);

   if (Firebase.setInt(firebaseData, uidPath + "users/" + temp, 0)) {
      Serial.println("Data pushed successfully.");
   } else {
      Serial.println("Failed to push data. Error: " + firebaseData.errorReason());
   }
}

void loop() {
  if (rfid.findCard(PICC_REQIDL, str) == MI_OK)   //Wait for a tag to be placed near the reader
  { 
    Serial.println("Card found"); 
    String temp = "";                             //Temporary variable to store the read RFID number
    if (rfid.anticoll(str) == MI_OK)              //Anti-collision detection, read tag serial number 
    { 
      Serial.print("The card's ID number is : "); 
      for (int i = 0; i < 4; i++)                 //Record and display the tag serial number 
      { 
        temp = temp + (0x0F & (str[i] >> 4)); 
        temp = temp + (0x0F & str[i]); 
      } 
      Serial.println(temp);
      pushUser(temp);     //Push the tag UID to Firebase
    } 
    rfid.selectTag(str); //Lock card to prevent a redundant read, removing the line will make the sketch read cards continually
  }
  rfid.halt();
}
