// HC-SR04 mesafe testi (ESP32)
// Echo, 1k + 2k bölücü üzerinden GPIO34'e bağlı (5V -> ~3.3V).
#define TRIG 12
#define ECHO 34

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);
}

float mesafeOku() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  long sure = pulseIn(ECHO, HIGH, 30000); // 30 ms zaman aşımı
  if (sure == 0) return -1;               // yankı gelmedi
  return sure * 0.0343 / 2.0;             // cm
}

void loop() {
  float cm = mesafeOku();
  if (cm < 0) Serial.println("Okuma yok");
  else {
    Serial.print("Mesafe: ");
    Serial.print(cm, 1);
    Serial.println(" cm");
  }
  delay(300);
}
