// Station IoT de surveillance de température – ESP32 + DHT22 + MQTT
// Omar Koronfol – GSR3

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ---------- Broches ----------
#define DHT_PIN     4    // DATA du DHT22
#define DHT_TYPE    DHT22
#define LED_VERTE   2    // température normale (20 à 30 °C)
#define LED_ROUGE   5    // alerte (> 30 °C)
#define BOUTON      18   // bouton vers GND, entrée en pull-up

// ---------- Seuils ----------
const float SEUIL_BAS   = 20.0;
const float SEUIL_HAUT  = 30.0;
const float TEMP_TEST   = 35.0;   // valeur imposée en mode test d'alerte
const unsigned long PERIODE = 2000;  // une mesure toutes les 2 s

// ---------- Réseau ----------
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "iotmonitor/omar-koronfol/temperature";
const char* DEVICE_ID     = "esp32-labo-01";

WiFiClient espClient;
PubSubClient mqtt(espClient);
DHT dht(DHT_PIN, DHT_TYPE);

bool modeTest = false;            // false = simulation normale, true = test d'alerte
int  dernierEtatBouton = HIGH;
unsigned long derniereMesure = 0;
unsigned long dernierAppui = 0;

void connecterWiFi() {
  Serial.print("Connexion Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Wi-Fi connecté");
}

void connecterMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connexion MQTT...");
    String clientId = "esp32-" + String(random(0, 9999));
    if (mqtt.connect(clientId.c_str())) {
      Serial.println(" MQTT connecté");
    } else {
      Serial.print(" échec, code : ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

// Un appui (passage de HIGH à LOW) change de mode.
// Anti-rebond : on ignore les fronts qui arrivent moins de 250 ms après le dernier changement.
void lireBouton() {
  int etat = digitalRead(BOUTON);
  if (etat == LOW && dernierEtatBouton == HIGH && millis() - dernierAppui > 250) {
    dernierAppui = millis();
    modeTest = !modeTest;
    Serial.println(modeTest ? ">>> Mode TEST D'ALERTE activé" : ">>> Mode SIMULATION NORMALE activé");
  }
  dernierEtatBouton = etat;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_ROUGE, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);
  dht.begin();

  Serial.println("ESP32 IoT Monitor prêt");
  connecterWiFi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!mqtt.connected()) {
    connecterMQTT();
  }
  mqtt.loop();
  lireBouton();

  // Mesure toutes les 2 s sans bloquer le bouton
  if (millis() - derniereMesure < PERIODE) return;
  derniereMesure = millis();

  float temperature = dht.readTemperature();
  float humidite = dht.readHumidity();
  if (isnan(temperature) || isnan(humidite)) {
    Serial.println("Erreur de lecture du capteur DHT22");
    return;
  }
  if (modeTest) {
    temperature = TEMP_TEST;   // on force une température d'alerte
  }

  bool alerte = temperature > SEUIL_HAUT;
  bool normal = temperature >= SEUIL_BAS && temperature <= SEUIL_HAUT;
  digitalWrite(LED_VERTE, normal ? HIGH : LOW);
  digitalWrite(LED_ROUGE, alerte ? HIGH : LOW);

  Serial.print("[");
  Serial.print(modeTest ? "TEST" : "NORMAL");
  Serial.print("] Température : ");
  Serial.print(temperature, 1);
  Serial.print(" °C | Humidité : ");
  Serial.print(humidite, 1);
  Serial.println(" %");
  if (alerte) {
    Serial.println("!!! ALERTE : température supérieure à 30 °C !!!");
  }

  String message = "{\"deviceId\":\"" + String(DEVICE_ID) + "\","
                   "\"temperature\":" + String(temperature, 1) + ","
                   "\"humidity\":" + String(humidite, 1) + ","
                   "\"unit\":\"C\","
                   "\"alert\":" + String(alerte ? "true" : "false") + ","
                   "\"mode\":\"" + String(modeTest ? "test" : "normal") + "\"}";
  mqtt.publish(MQTT_TOPIC, message.c_str());
  Serial.print("Publié sur ");
  Serial.print(MQTT_TOPIC);
  Serial.print(" : ");
  Serial.println(message);
}
