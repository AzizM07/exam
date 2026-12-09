/*
 * ======================================================================
 *  BLOCS PRÊTS + SQUELETTES DE LOOP  —  fichier de RÉFÉRENCE
 *  ⚠ NE PAS TÉLÉVERSER TEL QUEL : ce fichier ne compile pas (les blocs
 *    sont mis bout à bout). On y COPIE les lignes dont on a besoin.
 *
 *  ZONE 1 = haut du fichier (include, identifiants, objets, variables)
 *  ZONE 2 = setup()      ZONE 3 = loop()
 *  Les noms en MAJUSCULES sont à remplacer par ceux de l'énoncé.
 * ======================================================================
 */

// ==========================================================================
// LES 2 SQUELETTES POSSIBLES
// ==========================================================================
/*
SQUELETTE A : « je lis / je mesure »
loop() {
  garder MQTT connecté + mqtt.loop()
  [événement capteur -> compter -> PUB]
  if (millis() - dernier >= X) {
     dernier = millis();
     1. LIRE   2. DÉCIDER (if)   3. ÉCRIRE
  }
}

SQUELETTE B : « j'attends un ordre »
callback(topic, payload, length) {
  1. octets -> texte -> deserializeJson
  2. agir (LED, GET, POST, mémoriser)
  3. publier le résultat
}
loop() {
  if (!connecté) { connect(); subscribe(); }
  mqtt.loop();      // pas de long delay !
}
*/

// ==========================================================================
// [WiFi]   (source : tous les fichiers (ex. 01/02))
// ==========================================================================

// ----- ZONE 1 · haut du fichier -----
#include <WiFi.h>                  // ESP8266 réel : <ESP8266WiFi.h>
const char* ssid = "Wokwi-GUEST";   // en salle : le WiFi de la salle
const char* password = "";

// ----- ZONE 2 · setup() -----
WiFi.begin(ssid, password);
Serial.print("WiFi");
while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
Serial.println(" OK");

// ==========================================================================
// [HiveMQ] publier (broker public)   (source : 06/mqtt_pub_beebotte sans token)
// ==========================================================================
// NOTE : Vérifier : client web HiveMQ (hivemq.com/demos/websocket-client) → Connect → Add New Topic Subscription → le même topic (ou lce3/#).

// ----- ZONE 1 · haut du fichier -----
#include <PubSubClient.h>
#include <ArduinoJson.h>
const char* HIVE_HOST = "broker.hivemq.com";
const char* HIVE_ID   = "esp_sujet_monnom_8231";   // UNIQUE
const char* TOPIC     = "lce3/ds/....";             // celui de l'énoncé
const char* NOM       = "monnom";
WiFiClient netHive;
PubSubClient mqttHive(netHive);

// ----- ZONE 2 · setup() -----
mqttHive.setServer(HIVE_HOST, 1883);

// ----- ZONE 3 · loop() -----
// au DÉBUT de loop :
if (!mqttHive.connected()) {
  if (mqttHive.connect(HIVE_ID)) Serial.println("HiveMQ OK");   // SANS user/mdp
}
mqttHive.loop();

// LÀ OÙ l'énoncé dit de publier :
JsonDocument doc;
doc["nom_prenom"] = NOM;
doc["champ"]      = valeur;              // nombre : sans guillemets
doc["heure"]      = "10:42";             // texte : avec guillemets
char msg[200];
serializeJson(doc, msg, sizeof(msg));
mqttHive.publish(TOPIC, msg);
Serial.print("PUB -> "); Serial.println(msg);

// ==========================================================================
// [SUB] recevoir des messages (callback)   (source : 03/05_mqtt_subscribe_lampe · 04/05)
// ==========================================================================
// NOTE : Message retenu (retained) : gardé par le broker, reçu dès le subscribe. Côté ESP : rien à faire. Pour tester : client HiveMQ → Publish → cocher Retain.

// ----- ZONE 1 · haut du fichier -----
// à écrire AU-DESSUS de setup() (obligatoire dans PlatformIO)
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  Serial.print(topic); Serial.print(" : "); Serial.println(msg);
  JsonDocument doc;
  if (deserializeJson(doc, msg)) return;
  String t = String(topic);
  if (t == "canal/ressource") {
    String d = doc["data"].as<String>();
    int val = (d == "1" || d == "true") ? 1 : 0;     // "0" en texte = piège !
    digitalWrite(LED, val);
  }
}

// ----- ZONE 2 · setup() -----
mqtt.setCallback(callback);
mqtt.setBufferSize(512);      // si les messages sont longs

// ----- ZONE 3 · loop() -----
if (!mqtt.connected()) {
  if (mqtt.connect(ID)) {          // Beebotte : connect(ID, TOKEN, "")
    mqtt.subscribe("canal/ressource");   // APRÈS connect, à chaque reconnexion
  } else { delay(2000); return; }
}
mqtt.loop();                       // c'est lui qui appelle callback()

// ==========================================================================
// [Beebotte MQTT] publier une valeur   (source : 03/02_mqtt_publish_dht22_v2)
// ==========================================================================
// NOTE : La ressource doit exister dans la console Beebotte avec le même nom (casse !) et le bon type (number, string, boolean, GPS).

// ----- ZONE 1 · haut du fichier -----
const char* BB_TOKEN = "token_XXXXXXXX";
const char* BB_ID    = "esp_bb_monnom_8231";
WiFiClient netBB;
PubSubClient mqttBB(netBB);

// ----- ZONE 2 · setup() -----
mqttBB.setServer("mqtt.beebotte.com", 1883);

// ----- ZONE 3 · loop() -----
if (!mqttBB.connected()) mqttBB.connect(BB_ID, BB_TOKEN, "");   // token = username
mqttBB.loop();

JsonDocument b;
b["data"]  = valeur;                 // nombre, texte ou true/false
// GPS :  b["data"]["latitude"] = lat;  b["data"]["longitude"] = lon;
b["write"] = true;                   // sinon rien dans l'historique
char m[200];
serializeJson(b, m, sizeof(m));
mqttBB.publish("canal/ressource", m);    // ex. "iss/position"

// ==========================================================================
// [Beebotte REST] écrire / lire en HTTP   (source : 06/http_beebotte_write_read · 04/04)
// ==========================================================================

// ----- ZONE 1 · haut du fichier -----
#include <HTTPClient.h>
WiFiClient netHttp;
HTTPClient http;

// ----- ZONE 3 · loop() -----
// ÉCRIRE une ressource
JsonDocument d;  d["data"] = valeur;
String corps;    serializeJson(d, corps);
http.begin(netHttp, "http://api.beebotte.com/v1/data/write/CANAL/RESSOURCE");
http.addHeader("Content-Type", "application/json");
http.addHeader("X-Auth-Token", BB_TOKEN);
int code = http.POST(corps);           // 200 = OK
http.end();
// plusieurs ressources : URL .../write/CANAL  +  d["records"][0]["resource"]="temp"; d["records"][0]["data"]=t;

// LIRE une ressource
http.begin(netHttp, "http://api.beebotte.com/v1/data/read/CANAL/RESSOURCE?limit=1");
http.addHeader("X-Auth-Token", BB_TOKEN);
if (http.GET() == 200) {
  JsonDocument r;  deserializeJson(r, http.getString());
  float v = r[0]["data"];              // réponse = TABLEAU -> [0]
}
http.end();

// ==========================================================================
// [ThingSpeak] écrire (POST) toutes les X secondes   (source : 02/01_http_post_thingspeak_urlencoded)
// ==========================================================================
// NOTE : En JSON : URL /update.json, Content-Type: application/json, corps {"api_key":"…","field1":22.5} (06/http_thingspeak_json).

// ----- ZONE 1 · haut du fichier -----
#include <HTTPClient.h>
const String WRITE_KEY = "XXXXXXXX";      // WRITE, pas Read
WiFiClient netHttp;
HTTPClient http;
unsigned long dernierTS = 0;

// ----- ZONE 3 · loop() -----
if (millis() - dernierTS >= 60000) {          // >= 15000 obligatoire
  dernierTS = millis();
  http.begin(netHttp, "http://api.thingspeak.com/update");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  String corps = "api_key=" + WRITE_KEY + "&field1=" + String(a) + "&field2=" + String(b);
  int code = http.POST(corps);
  Serial.print("ThingSpeak "); Serial.print(code);
  if (code > 0) { Serial.print(" entry="); Serial.print(http.getString()); }   // "0" = refusé
  Serial.println();
  http.end();
}

// ==========================================================================
// [GET + JSON] lire une API / ThingSpeak (https)   (source : 01/04 (https) · 04/03 · 01/03)
// ==========================================================================
// NOTE : Texte « 101 » (API PHP) : pas de JSON → rep.trim(); rep[0]=='1' (apostrophes simples).

// ----- ZONE 1 · haut du fichier -----
#include <HTTPClient.h>
#include <WiFiClientSecure.h>        // seulement si l'URL est https://
#include <ArduinoJson.h>
const char* URL = "https://....";     // copiée de l'énoncé, testée dans le navigateur
WiFiClientSecure httpsClient;         // http:// -> WiFiClient
HTTPClient http;

// ----- ZONE 2 · setup() -----
httpsClient.setInsecure();            // APRÈS le WiFi

// ----- ZONE 3 · loop() -----
http.begin(httpsClient, URL);
int code = http.GET();
String rep = (code > 0) ? http.getString() : "";
http.end();
Serial.print("GET = "); Serial.println(code);
if (code == 200) {
  JsonDocument doc;
  if (deserializeJson(doc, rep)) { Serial.println("JSON invalide"); }
  else {
    float v = doc["latitude"];                     // JSON plat
    // ThingSpeak feeds.json : doc["feeds"][0]["field1"]
  }
}

// ==========================================================================
// [Minuteur] faire quelque chose toutes les X ms sans bloquer   (source : 04/06 (GET_PERIOD))
// ==========================================================================
// NOTE : Un minuteur par rythme : dernierTS (60 s), dernierAff (10 s)… chacun son nom.

// ----- ZONE 1 · haut du fichier -----
unsigned long dernier = 0;

// ----- ZONE 3 · loop() -----
if (millis() - dernier >= 10000 || dernier == 0) {   // 10 s ; "|| dernier==0" = tout de suite au 1er tour
  dernier = millis();
  // ... LIRE / ÉCRIRE ...
}

// ==========================================================================
// [Front + anti-rebond] compter un passage / un appui   (source : code de départ du prof + millis)
// ==========================================================================
// NOTE : Wokwi : bouton poussoir entre la broche et GND (INPUT_PULLUP : appuyé = LOW).

// ----- ZONE 1 · haut du fichier -----
const int PIN = 26;               // LOW = obstacle / bouton appuyé
int precedent = HIGH;
unsigned long dernierPassage = 0;
int compteur = 0;

// ----- ZONE 2 · setup() -----
pinMode(PIN, INPUT_PULLUP);

// ----- ZONE 3 · loop() -----
int etat = digitalRead(PIN);
if (precedent == HIGH && etat == LOW) {          // le moment où ça apparaît
  if (millis() - dernierPassage >= 300) {        // anti-rebond 300 ms
    dernierPassage = millis();
    compteur++;
    // ... PUB « à chaque passage » ICI ...
  }
}
precedent = etat;
delay(10);

// ==========================================================================
// [2 brokers en même temps]   (source : 05/04_azure_et_beebotte_double_publication)
// ==========================================================================

// ----- ZONE 1 · haut du fichier -----
WiFiClient netBB;    PubSubClient mqttBB(netBB);       // 2 connexions
WiFiClient netHive;  PubSubClient mqttHive(netHive);   // 2 NOMS différents

// ----- ZONE 2 · setup() -----
mqttBB.setServer("mqtt.beebotte.com", 1883);
mqttHive.setServer("broker.hivemq.com", 1883);

// ----- ZONE 3 · loop() -----
if (!mqttBB.connected())   mqttBB.connect(BB_ID, BB_TOKEN, "");
if (!mqttHive.connected()) mqttHive.connect(HIVE_ID);
mqttBB.loop();
mqttHive.loop();

// ==========================================================================
// [NTP] l'heure (pas une page web !)   (source : nouveauté — rien à installer)
// ==========================================================================

// ----- ZONE 1 · haut du fichier -----
#include <time.h>
int heureEnCours = -1;

// ----- ZONE 2 · setup() -----
configTime(3600, 0, "pool.ntp.org");     // APRÈS le WiFi ; 3600 s = GMT+1

// ----- ZONE 3 · loop() -----
struct tm t;
if (getLocalTime(&t, 10)) {
  char hm[6];
  sprintf(hm, "%02d:%02d", t.tm_hour, t.tm_min);   // "09:05"
  if (heureEnCours == -1) heureEnCours = t.tm_hour;
  if (t.tm_hour != heureEnCours) {                 // heure pleine
    heureEnCours = t.tm_hour;
    compteurHeure = 0;
  }
}
// t.tm_hour 0-23 · t.tm_min 0-59 · t.tm_mday jour du mois

// ==========================================================================
// [OLED SSD1306] écran 128×64   (source : nouveauté — fiche Wokwi du composant (?))
// ==========================================================================
// NOTE : Câblage ESP32 : GND→GND, VCC→3V3, SCL→22, SDA→21. Bibliothèques : Adafruit SSD1306 + Adafruit GFX Library.

// ----- ZONE 1 · haut du fichier -----
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
Adafruit_SSD1306 ecran(128, 64, &Wire, -1);

// ----- ZONE 2 · setup() -----
ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
ecran.setTextSize(1);
ecran.setTextColor(SSD1306_WHITE);      // obligatoire

// ----- ZONE 3 · loop() -----
ecran.clearDisplay();
ecran.setCursor(0, 0);                  // x, y en PIXELS (ligne = 8 px)
ecran.println("Titre");
ecran.print("Lat : "); ecran.println(lat, 2);    // 2 décimales
ecran.display();                         // SANS ÇA : écran noir

// ===== Équivalences LCD -> OLED =====
// LCD 16×2 (fichier 04/06)  |  OLED SSD1306
// #include <LiquidCrystal_I2C.h>  |  <Adafruit_GFX.h> + <Adafruit_SSD1306.h>
// LiquidCrystal_I2C lcd(0x27, 16, 2);  |  Adafruit_SSD1306 ecran(128, 64, &Wire, -1);
// lcd.init(); lcd.backlight();  |  ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C); + setTextSize/Color
// lcd.clear();  |  ecran.clearDisplay();
// lcd.setCursor(col, ligne);  |  ecran.setCursor(x, y); en pixels
// lcd.print(...) (affiche tout de suite)  |  ecran.print(...) puis ecran.display();

// ==========================================================================
// [LED / buzzer / capteur DHT]   (source : séances 1 · 02/01)
// ==========================================================================

// ----- ZONE 1 · haut du fichier -----
#include "DHTesp.h"
const int LED = 2;
const int BUZZER = 15;
DHTesp dht;

// ----- ZONE 2 · setup() -----
pinMode(LED, OUTPUT);  pinMode(BUZZER, OUTPUT);
dht.setup(15, DHTesp::DHT22);            // réel : DHT11

// ----- ZONE 3 · loop() -----
digitalWrite(LED, HIGH);  delay(2000);  digitalWrite(LED, LOW);
tone(BUZZER, 1000);  delay(100);  noTone(BUZZER);           // bip court (500 = long)
float t = dht.getTemperature();  float h = dht.getHumidity();
if (isnan(t) || isnan(h)) return;

// ==========================================================================
// [RFID RC522] lire un badge   (source : nouveauté — #include donné par l'énoncé)
// ==========================================================================
// NOTE : Sans lecteur sur Wokwi : if (!Serial.available()) return; String uid = Serial.readStringUntil('\n'); uid.trim(); (je tape l'UID). Câblage : SDA 5, SCK 18, MOSI 23, MISO 19, RST 22, 3.3V (jamais 5 V).

// ----- ZONE 1 · haut du fichier -----
#include <SPI.h>
#include <MFRC522.h>
MFRC522 rfid(5, 22);          // SS, RST : garder ceux du code de départ
String lireUID() {
  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";      // 2 chiffres par octet
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();          // "01020304"
  return uid;
}

// ----- ZONE 2 · setup() -----
SPI.begin();
rfid.PCD_Init();

// ----- ZONE 3 · loop() -----
if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;
String uid = lireUID();
Serial.print("UID = "); Serial.println(uid);
// ... décision, bips, PUB ...
rfid.PICC_HaltA();

// ==========================================================================
// [JSON] écrire = même syntaxe que lire
// ==========================================================================


// ==========================================================================
// [Azure IoT Hub] (si demandé)   (source : 05/01 (ESP32) · 05/02 (ESP8266) · tools/generer_sas_token.py)
// ==========================================================================
// NOTE : Recevoir : devices/<id>/messages/devicebound/# (C2D) · $iothub/twin/PATCH/properties/desired/# (Twin) · $iothub/methods/POST/# (Direct Method → répondre $iothub/methods/res/200/?$rid=<id>). SAS expiré (24 h) → rc=5.

// ----- ZONE 1 · haut du fichier -----
#include <WiFiClientSecure.h>
const char* HUB = "monhub.azure-devices.net";
const char* DEVICE_ID = "esp-tp";
const char* SAS_TOKEN = "SharedAccessSignature sr=...&sig=...&se=...";
const char* TOPIC_AZ  = "devices/esp-tp/messages/events/";   // même ID !
WiFiClientSecure azNet;  PubSubClient azure(azNet);

// ----- ZONE 2 · setup() -----
azNet.setInsecure();
azure.setServer(HUB, 8883);           // TLS
azure.setBufferSize(512);

// ----- ZONE 3 · loop() -----
String user = String(HUB) + "/" + DEVICE_ID + "/?api-version=2021-04-12";
if (!azure.connected()) azure.connect(DEVICE_ID, user.c_str(), SAS_TOKEN);
azure.loop();
azure.publish(TOPIC_AZ, json);
