# esp32-iot-monitor-koronfol-omar

TP « Commencer avec Wokwi et l'ESP32 » – Android pour l'IoT
Omar Koronfol – GSR3 – ENSA Tanger

Station IoT de surveillance de température simulée sur Wokwi : un ESP32 lit un capteur DHT22,
signale l'état avec deux LED et publie les mesures en MQTT sur le broker public HiveMQ.

- Projet Wokwi : https://wokwi.com/projects/482979929051579393
- Topic MQTT : `iotmonitor/omar-koronfol/temperature` (broker.hivemq.com, port 1883)

## Câblage

| Composant | Broche ESP32 |
|---|---|
| DHT22 (DATA) | GPIO 4 (VCC sur 3V3, GND sur GND) |
| LED verte + résistance 220 Ω | GPIO 2 |
| LED rouge + résistance 220 Ω | GPIO 5 |
| Bouton poussoir (vers GND) | GPIO 18 en `INPUT_PULLUP` |

## Fonctionnement

- Une mesure toutes les 2 s, affichée dans le moniteur série.
- Entre 20 et 30 °C : LED verte allumée.
- Au-dessus de 30 °C : LED rouge allumée et message `!!! ALERTE`.
- Le bouton bascule entre le mode normal et un mode test d'alerte qui force 35 °C.
- Chaque mesure est publiée en JSON, par exemple :

```json
{"deviceId":"esp32-labo-01","temperature":24.0,"humidity":45.0,"unit":"C","alert":false,"mode":"normal"}
```

## Fichiers

- `sketch.ino` : programme Arduino de l'ESP32
- `diagram.json` : schéma du circuit Wokwi
- `libraries.txt` : bibliothèques utilisées (DHT sensor library, Adafruit Unified Sensor, PubSubClient)
