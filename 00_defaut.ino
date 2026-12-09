/*
 * MODELE PAR DEFAUT  -  ESP32  -  CONTIENT TOUT
 *
 * POUR TON DEVOIR :
 *  1) Supprime les lignes marquees [SUPPR ...] que tu n'utilises pas
 *  2) Remplis la ZONE 2 (config) avec tes cles
 *  3) Dans la ZONE 6 (loop), garde/copie les etapes dont tu as besoin
 *     -> tous les blocs prets sont dans la BANQUE tout en bas (a copier)
 *
 * ESP8266 : <WiFi.h> -> <ESP8266WiFi.h>  ;  <HTTPClient.h> -> <ESP8266HTTPClient.h>
 */

// ======================= ZONE 1 : INCLUDES =======================
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>      // [SUPPR si pas de https]
#include <PubSubClient.h>          // [SUPPR si pas de MQTT]
#include <ArduinoJson.h>
#include "DHTesp.h"                // [SUPPR si pas de capteur]
#include <Wire.h>                  // [SUPPR si pas d'ecran]
#include <LiquidCrystal_I2C.h>     // [SUPPR si pas de LCD]
#include <Adafruit_GFX.h>          // [SUPPR si pas d'OLED]
#include <Adafruit_SSD1306.h>      // [SUPPR si pas d'OLED]

// ======================= ZONE 2 : CONFIG =======================
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// ThingSpeak
const String TS_ID    = "VOTRE_ID";
const String TS_READ  = "VOTRE_READ_KEY";
const String TS_WRITE = "VOTRE_WRITE_KEY";

// API web (ex. ISS)
const char* API_URL = "https://api.wheretheiss.at/v1/satellites/25544";

// API PHP (prof)
const String PHP_GET  = "http://labs-iot.echaieb.com/getvalue.php";
const String PHP_POST = "http://labs-iot.echaieb.com/insert_data.php";

// Beebotte
const char* BB_BROKER = "mqtt.beebotte.com";
const char* BB_TOKEN  = "token_VOTRE_TOKEN";
const char* BB_CLIENT = "esp_bb_01";

// HiveMQ (broker public)
const char* HM_BROKER = "broker.hivemq.com";
const char* HM_CLIENT = "esp_hm_01";
const char* NOM       = "Mehri Mohamed Aziz";

const float SEUIL = 30.0;     // condition
const int   LED   = 26;       // GPIO LED

// ======================= ZONE 3 : OBJETS =======================
WiFiClientSecure httpsNet;               // [SUPPR si pas https]
WiFiClient       netBB, netHM;           // netHM [SUPPR si un seul broker]
HTTPClient       http;
PubSubClient     mqtt(netBB);            // Beebotte  [SUPPR si pas MQTT]
PubSubClient     mqtt2(netHM);           // HiveMQ    [SUPPR si un seul broker]
DHTesp           dht;                    // [SUPPR si pas capteur]
LiquidCrystal_I2C lcd(0x27, 16, 2);      // [SUPPR si pas LCD]
Adafruit_SSD1306  oled(128, 64, &Wire);  // [SUPPR si pas OLED]
DynamicJsonDocument doc(2048);

// ============ ZONE 4 : CALLBACK (seulement si SUB) ============
// [SUPPR tout ce bloc si tu ne t'abonnes pas]
void callback(char* topic, byte* payload, unsigned int len) {
  char msg[len + 1];
  for (unsigned int i = 0; i < len; i++) msg[i] = (char)payload[i];
  msg[len] = '\0';
  Serial.print("RECU "); Serial.print(topic); Serial.print(" "); Serial.println(msg);

  StaticJsonDocument<128> in;
  deserializeJson(in, msg);
  bool state = in["data"];
  digitalWrite(LED, state ? HIGH : LOW);
}

// ======================= ZONE 5 : SETUP =======================
void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);                        // [SUPPR si pas LED]
  dht.setup(15, DHTesp::DHT22);                // [SUPPR si pas capteur]

  Wire.begin();                                // [SUPPR si pas d'ecran]
  lcd.init(); lcd.backlight(); lcd.clear();    // [SUPPR si pas LCD]
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);      // [SUPPR si pas OLED]
  oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);  // [SUPPR si pas OLED]

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK");

  httpsNet.setInsecure();                      // [SUPPR si pas https]
  mqtt.setServer(BB_BROKER, 1883);             // [SUPPR si pas Beebotte]
  mqtt2.setServer(HM_BROKER, 1883);            // [SUPPR si un seul broker]
  mqtt.setCallback(callback);                  // [SUPPR si pas SUB]
}

// ======================= ZONE 6 : LOOP =======================
// Ecris ici les etapes de TON enonce, dans l'ordre.
// Copie les blocs depuis la BANQUE tout en bas.
void loop() {

  // ---- 6.1  LIRE (exemple : ThingSpeak) ----
  http.begin(httpsNet, "https://api.thingspeak.com/channels/" + TS_ID +
                       "/feeds.json?api_key=" + TS_READ + "&results=1");
  int code = http.GET();
  String payload = (code > 0) ? http.getString() : "";
  http.end();
  if (code != 200) { delay(15000); return; }

  // ---- 6.2  EXTRAIRE ----
  deserializeJson(doc, payload);
  float temp = String(doc["feeds"][0]["field1"].as<const char*>()).toFloat();
  Serial.print("temp = "); Serial.println(temp);

  // ---- 6.3  TESTER + ECRIRE (exemple : Beebotte si > seuil) ----
  if (temp > SEUIL) {
    if (!mqtt.connected()) mqtt.connect(BB_CLIENT, BB_TOKEN, "");
    mqtt.loop();
    StaticJsonDocument<96> r;
    r["data"] = "TEMP_HIGH"; r["write"] = true;
    char buf[96]; serializeJson(r, buf, sizeof(buf));
    mqtt.publish("smartcity/alert", buf);
  }

  delay(15000);   // 15s si ThingSpeak, 10s si demande
}


/* ############################################################################
 * #                 BANQUE DE BLOCS  -  a copier dans loop()                 #
 * #           (tout en ligne, pas de fonctions : copie-colle le bloc)        #
 * ############################################################################

 // ========== LIRE : GET API web (ISS) ==========
 http.begin(httpsNet, API_URL);
 int code = http.GET();
 String payload = (code > 0) ? http.getString() : "";
 http.end();
 if (code != 200) { delay(10000); return; }
 deserializeJson(doc, payload);
 float lat = doc["latitude"];     // API = nombre, PAS de toFloat
 float lng = doc["longitude"];
 float alt = doc["altitude"];

 // ========== ECRIRE : POST ThingSpeak ==========
 http.begin(httpsNet, "https://api.thingspeak.com/update");
 http.addHeader("Content-Type", "application/x-www-form-urlencoded");
 http.POST("api_key=" + TS_WRITE + "&field1=" + String(temp) + "&field2=" + String(hum));
 http.end();

 // ========== LIRE : GET API PHP (reponse texte "101") ==========
 http.begin(netBB, PHP_GET);
 http.GET();
 String s = http.getString();
 http.end();
 digitalWrite(23, s[0] == '1' ? HIGH : LOW);
 digitalWrite(22, s[1] == '1' ? HIGH : LOW);
 digitalWrite(21, s[2] == '1' ? HIGH : LOW);

 // ========== ECRIRE : POST API PHP ==========
 http.begin(netBB, PHP_POST);
 http.addHeader("Content-Type", "application/x-www-form-urlencoded");
 http.POST("temp=" + String(temp) + "&hum=" + String(hum));
 http.end();

 // ========== ECRIRE : PUBLIER Beebotte (texte ou nombre) ==========
 if (!mqtt.connected()) mqtt.connect(BB_CLIENT, BB_TOKEN, "");
 mqtt.loop();
 StaticJsonDocument<96> r;
 r["data"] = temp; r["write"] = true;
 char buf[96]; serializeJson(r, buf, sizeof(buf));
 mqtt.publish("smartcity/temp", buf);

 // ========== ECRIRE : PUBLIER Beebotte GPS (type GPS) ==========
 if (!mqtt.connected()) mqtt.connect(BB_CLIENT, BB_TOKEN, "");
 mqtt.loop();
 StaticJsonDocument<256> g;
 JsonObject data = g.createNestedObject("data");
 data["latitude"] = lat; data["longitude"] = lng;
 g["write"] = true;
 char gbuf[256]; serializeJson(g, gbuf);
 mqtt.publish("ISS/position", gbuf);

 // ========== ECRIRE : PUBLIER HiveMQ (format impose) ==========
 if (!mqtt2.connected()) mqtt2.connect(HM_CLIENT);   // sans auth
 mqtt2.loop();
 StaticJsonDocument<256> h;
 h["nom_prenom"] = NOM;
 JsonObject iss = h.createNestedObject("iss");
 iss["latitude"] = lat; iss["longitude"] = lng; iss["altitude"] = alt;
 char hbuf[256]; serializeJson(h, hbuf);
 mqtt2.publish("lce3/ds/iss", hbuf);

 // ========== S'ABONNER (SUB) ==========
 // dans setup : mqtt.setCallback(callback);
 if (!mqtt.connected()) { mqtt.connect(BB_CLIENT, BB_TOKEN, ""); mqtt.subscribe("smartcity/lamp1"); }
 mqtt.loop();   // le traitement est dans la ZONE 4 (callback)

 // ========== LIRE : capteur DHT ==========
 float temp = dht.getTemperature();
 float hum  = dht.getHumidity();

 // ========== AFFICHER : OLED ==========
 oled.clearDisplay();
 oled.setCursor(0, 0);
 oled.print("T:"); oled.println(temp);
 oled.print("H:"); oled.println(hum);
 oled.display();   // obligatoire

 // ========== AFFICHER : LCD ==========
 lcd.clear();
 lcd.setCursor(0, 0); lcd.print("T:"); lcd.print(temp);
 lcd.setCursor(0, 1); lcd.print("H:"); lcd.print(hum);

 // ========== EXTRACTION JSON (selon 1er caractere de la reponse) ==========
 // {"feeds"    -> doc["feeds"][0]["field1"]  + .toFloat()   (ThingSpeak)
 // {"field1"   -> doc["field1"]              + .toFloat()   (last.json)
 // {"latitude" -> doc["latitude"]            (nombre)       (API web)
 // [           -> doc[0]["data"]             (Beebotte REST)
 // {"data"     -> doc["data"]                (Beebotte MQTT, callback)
 // {"allow"    -> doc["allow"]               (API PHP JSON)
 // 101         -> payload[0], payload[1]     (API PHP texte)

 ############################################################################ */
