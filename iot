/* ============================================================================
 *  MODELE COMPLET  -  ESP32  -  CONTIENT TOUT
 *  Garde ce dont tu as besoin, SUPPRIME le reste. Chaque bloc est etiquete.
 *
 *  Pour adapter :
 *   1) Supprime les includes/objets/fonctions inutiles (cherche [SUPPR])
 *   2) Remplis la CONFIG
 *   3) Dans loop(), appelle les fonctions dans l'ordre de l'enonce
 *
 *  ESP8266 : <WiFi.h>->  <ESP8266WiFi.h>  ;  <HTTPClient.h>-> <ESP8266HTTPClient.h>
 * ========================================================================== */

// ========================= INCLUDES =========================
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

// ========================= CONFIG =========================
const char* ssid = "Wokwi-GUEST";
const char* pwd  = "";

// --- ThingSpeak ---
const String TS_ID    = "VOTRE_ID";
const String TS_READ  = "VOTRE_READ_KEY";
const String TS_WRITE = "VOTRE_WRITE_KEY";
const String TS_GET   = "https://api.thingspeak.com/channels/" + TS_ID +
                        "/feeds.json?api_key=" + TS_READ + "&results=1";

// --- API web (ex. ISS) ---
const char* API_URL = "https://api.wheretheiss.at/v1/satellites/25544";

// --- API PHP (prof) ---
const String PHP_GET  = "http://labs-iot.echaieb.com/getvalue.php?user_id=5";
const String PHP_POST = "http://labs-iot.echaieb.com/insert_data.php";

// --- Beebotte (MQTT #1) ---
const char* BB_BROKER = "mqtt.beebotte.com";
const char* BB_TOKEN  = "token_VOTRE_TOKEN";
const char* BB_CLIENT = "esp_bb_01";
const char* BB_CHAN   = "smartcity";        // topic = BB_CHAN "/" resource

// --- Broker public HiveMQ (MQTT #2) ---
const char* HM_BROKER = "broker.hivemq.com";
const char* HM_CLIENT = "esp_hm_01";        // unique
const char* HM_TOPIC  = "lce3/ds/iss";
const char* NOM       = "Mehri Mohamed Aziz";

// --- Condition ---
const float SEUIL = 30.0;

// --- GPIO ---
const int LED = 26;

// ========================= OBJETS =========================
WiFiClientSecure httpsNet;              // [SUPPR si pas https]
WiFiClient       netBB, netHM;          // netHM [SUPPR si un seul broker]
HTTPClient       http;
PubSubClient     mqtt(netBB);           // Beebotte   [SUPPR si pas MQTT]
PubSubClient     mqtt2(netHM);          // HiveMQ     [SUPPR si un seul broker]
DHTesp           dht;                   // [SUPPR si pas capteur]
LiquidCrystal_I2C lcd(0x27, 16, 2);     // [SUPPR si pas LCD]
Adafruit_SSD1306  oled(128, 64, &Wire); // [SUPPR si pas OLED]
DynamicJsonDocument doc(2048);          // 4096 si results=5

// ========================= CALLBACK (si SUB) =========================
// [SUPPR tout ce bloc si pas d'abonnement]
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

// ========================= SETUP =========================
void setup() {
  Serial.begin(115200);
  pinMode(LED, OUTPUT);                       // [SUPPR si pas LED]
  dht.setup(15, DHTesp::DHT22);               // [SUPPR si pas capteur]

  // LCD   [SUPPR si pas LCD]
  Wire.begin(); lcd.init(); lcd.backlight(); lcd.clear();

  // OLED  [SUPPR si pas OLED]
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE);

  // WiFi
  WiFi.begin(ssid, pwd);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi OK");

  httpsNet.setInsecure();                      // [SUPPR si pas https]
  mqtt.setServer(BB_BROKER, 1883);             // [SUPPR si pas Beebotte]
  mqtt2.setServer(HM_BROKER, 1883);            // [SUPPR si un seul broker]
  mqtt.setCallback(callback);                  // [SUPPR si pas SUB]
}

// ========================= LOOP =========================
void loop() {
  // --- Ecris ici l'enchainement de l'enonce. Exemple complet ci-dessous. ---

  // 1) LIRE
  String p = getData(TS_GET, true);            // ThingSpeak
  if (p == "") { delay(15000); return; }

  // 2) EXTRAIRE   (voir les formes en bas)
  deserializeJson(doc, p);
  float temp = extractTS(doc, "field1");       // ThingSpeak = texte -> toFloat

  // 3) AFFICHER (optionnel)
  showOLED(temp, 0);                           // ou showLCD(temp, 0);

  // 4) TESTER + ECRIRE
  if (temp > SEUIL) pubBeebotte("alert", "TEMP_HIGH");

  // 5) s'abonner : rien ici, tout est dans callback()
  if (!mqtt.connected()) { mqtt.connect(BB_CLIENT, BB_TOKEN, ""); mqtt.subscribe("smartcity/lamp1"); }
  mqtt.loop();

  delay(15000);   // 15s si ThingSpeak, 10s si demande
}

/* ============================================================================
 *  FONCTIONS PRETES  (supprime celles que tu n'utilises pas)
 * ========================================================================== */

// LIRE : GET (ThingSpeak / API). https=true si l'URL commence par https://
String getData(const String &url, bool https) {
  if (https) http.begin(httpsNet, url);
  else       http.begin(netBB, url);
  int code = http.GET();
  String out = (code > 0) ? http.getString() : "";
  http.end();
  Serial.print("GET "); Serial.println(code);
  return (code == 200) ? out : "";
}

// EXTRAIRE ThingSpeak (valeur = texte)
float extractTS(JsonDocument &d, const char* field) {
  return String(d["feeds"][0][field].as<const char*>()).toFloat();
}

// ECRIRE : POST ThingSpeak. ex: postTS("field1=25.5&field2=60")
void postTS(const String &fields) {
  http.begin(httpsNet, "https://api.thingspeak.com/update");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.POST("api_key=" + TS_WRITE + "&" + fields);
  http.end();
}

// ECRIRE : POST API PHP. ex: postPHP(PHP_POST, "temp=25&hum=60")
void postPHP(const String &url, const String &fields) {
  http.begin(netBB, url);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.POST(fields);
  http.end();
}

// ECRIRE : publier Beebotte (data = texte "TEMP_HIGH" ou nombre "25.5")
void pubBeebotte(const char* resource, const String &data) {
  if (!mqtt.connected()) { mqtt.connect(BB_CLIENT, BB_TOKEN, ""); delay(200); }
  mqtt.loop();
  StaticJsonDocument<96> r;
  r["data"] = data; r["write"] = true;
  char buf[96]; serializeJson(r, buf, sizeof(buf));
  char topic[64]; sprintf(topic, "%s/%s", BB_CHAN, resource);
  mqtt.publish(topic, buf);
  Serial.print("PUB "); Serial.print(topic); Serial.print(" "); Serial.println(buf);
}

// ECRIRE : publier Beebotte GPS (resource type GPS : {latitude, longitude})
void pubBeebotteGPS(const char* resource, float lat, float lng) {
  if (!mqtt.connected()) mqtt.connect(BB_CLIENT, BB_TOKEN, "");
  mqtt.loop();
  StaticJsonDocument<128> r;
  JsonObject d = r.createNestedObject("data");
  d["latitude"] = lat; d["longitude"] = lng;
  r["write"] = true;
  char buf[128]; serializeJson(r, buf, sizeof(buf));
  char topic[64]; sprintf(topic, "%s/%s", BB_CHAN, resource);
  mqtt.publish(topic, buf);
}

// ECRIRE : publier sur HiveMQ (broker public, sans auth)
void pubHive(const char* json) {
  if (!mqtt2.connected()) mqtt2.connect(HM_CLIENT);
  mqtt2.loop();
  mqtt2.publish(HM_TOPIC, json);
}

// LIRE : capteur DHT
void readDHT(float &t, float &h) {
  t = dht.getTemperature();
  h = dht.getHumidity();
}

// AFFICHER : OLED
void showOLED(float a, float b) {
  oled.clearDisplay(); oled.setCursor(0, 0);
  oled.print("V1:"); oled.println(a);
  oled.print("V2:"); oled.println(b);
  oled.display();                              // obligatoire
}

// AFFICHER : LCD
void showLCD(float a, float b) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("V1:"); lcd.print(a);
  lcd.setCursor(0, 1); lcd.print("V2:"); lcd.print(b);
}

/* ============================================================================
 *  EXTRACTION JSON  -  selon le 1er caractere de la reponse
 *    {"feeds"   -> doc["feeds"][0]["field1"]   + .toFloat()   (ThingSpeak)
 *    {"field1"  -> doc["field1"]               + .toFloat()   (last.json)
 *    {"latitude"-> doc["latitude"]             (nombre, PAS toFloat)  (API web)
 *    [          -> doc[0]["data"]              (Beebotte REST)
 *    {"data"    -> doc["data"]                 (Beebotte MQTT callback)
 *    {"allow"   -> doc["allow"]                (API PHP JSON)
 *    101        -> payload[0], payload[1]      (API PHP texte brut)
 * ========================================================================== */
