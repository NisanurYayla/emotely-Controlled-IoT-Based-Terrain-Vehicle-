// MQTT testi: mesafeyi "o20/mesafe" konusuna yayınlar, "o20/komut" konusunu dinler.
// Kütüphane: PubSubClient (Nick O'Leary)
#include <WiFi.h>
#include <PubSubClient.h>
#include "secrets.h"

#define TRIG 12
#define ECHO 34

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
unsigned long sonYayin = 0;
unsigned long sonDeneme = 0;

float mesafeOku() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long sure = pulseIn(ECHO, HIGH, 30000);
  if (sure == 0) return -1;
  return sure * 0.0343 / 2.0;
}

void gelenMesaj(char* konu, byte* veri, unsigned int uzunluk) {
  String m;
  for (unsigned int i = 0; i < uzunluk; i++) m += (char)veri[i];
  Serial.print("Gelen [");
  Serial.print(konu);
  Serial.print("]: ");
  Serial.println(m);
}

void baglan() {
  if (mqtt.connect("o20-arac")) {
    Serial.println("MQTT baglandi");
    mqtt.subscribe("o20/komut");
  } else {
    Serial.print("MQTT hata, kod: ");
    Serial.println(mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);

  WiFi.begin(WIFI_SSID, WIFI_SIFRE);
  Serial.print("Wi-Fi baglaniyor");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("ESP32 adresi: ");
  Serial.println(WiFi.localIP());

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(gelenMesaj);
}

void loop() {
  if (!mqtt.connected()) {
    if (millis() - sonDeneme > 3000) {
      sonDeneme = millis();
      baglan();
    }
  } else {
    mqtt.loop();
    if (millis() - sonYayin > 500) {
      sonYayin = millis();
      char buf[16];
      dtostrf(mesafeOku(), 1, 1, buf);
      mqtt.publish("o20/mesafe", buf);
    }
  }
}
