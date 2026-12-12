// Engel algılayınca duran araç: ileri gider, 20 cm'den yakın engelde durur.
#define TRIG 12
#define ECHO 34
#define ENA_ENB 32
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 33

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

void ileri() {
  digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
}

void dur() {
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  pinMode(ENA_ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  digitalWrite(ENA_ENB, HIGH);
  dur();
  delay(5000); // başlamadan önce 5 sn bekle
}

void loop() {
  float cm = mesafeOku();
  Serial.println(cm);
  // -1 (okuma yok) olunca da güvenli tarafta kal: dur
  if (cm < 0 || cm < 20) dur();
  else ileri();
  delay(60);
}
