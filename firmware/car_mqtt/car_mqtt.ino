// O20 araç yazılımı: MQTT ile kumanda + telemetri + engel koruması.
//
// Konular:
//   o20/komut   (araç dinler)   ileri | geri | sol | sag | dur
//                               süreli: ileri:2000 (ms) -> o kadar süre hareket eder
//   o20/mesafe  (araç yayınlar) cm cinsinden mesafe, -1 = okuma yok
//   o20/durum   (araç yayınlar) son komut + engel bilgisi
//   o20/yaw     (araç yayınlar) yön açısı (derece), MPU6050 jiroskopundan
// LED (kart üstü, mavi): hızlı yanıp sönme = Wi-Fi bağlanıyor, yavaş yanıp sönme = MQTT bağlanıyor, sabit = hazır.
//   o20/konum   (araç yayınlar) "x,y,yaw" (cm, cm, derece), tahmini konum (dead reckoning)
//   o20/komut ayrıca: yontutac | yontutkapa (jiroskoplu yön tutmayı aç/kapat, karşılaştırma için)
//   o20/komut ayrıca: sifir (yön açısını 0 yap) | kalibre (jiroskop ofsetini yeniden ölç, araç kıpırdamasın)
//
// Güvenlik: komut KOMUT_ZAMAN_ASIMI ms içinde tekrar gelmezse araç durur.
// Kumanda tarafı basılı tutulduğu sürece komutu tekrar tekrar göndermelidir.
// Kütüphane: PubSubClient (Nick O'Leary)
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include "secrets.h"

// --- Pinler ---
#define TRIG 12
#define ECHO 34
#define ENA_ENB 32
#define IN1 25
#define IN2 26
#define IN3 27
#define IN4 33
#define LED_PIN 2        // kart üstündeki mavi LED

// --- Ayarlar ---
float engelCm = 10.0;                           // ileri giderken bu mesafede dur (komutla değişir: engel:15)
bool engelAktif = true;        // komutla: engelkapa / engelac (kart yeniden başlayınca açık)
const unsigned long KOMUT_ZAMAN_ASIMI = 600;    // ms
const unsigned long MESAFE_ARALIK = 100;        // ms, ölçüm
const unsigned long YAYIN_ARALIK = 500;         // ms, telemetri
const int BAZ_HIZ = 200;                        // ileri giderken temel PWM (0-255), düzeltmeye pay bırakır
const float HIZ_ILERI = 21.0;                   // cm/s, BAZ_HIZ ile ileri (results/kalibrasyon.md)
const float HIZ_GERI = 21.0;                    // cm/s, tam PWM ile geri (yaklaşık, ayrıca ölçülecek)
const float KP = 3.0;                // yön hatası başına PWM düzeltmesi (PWM / derece)
const float GYRO_OLCEK = 1.045;       // araç jiroskopun gösterdiğinden ~%5 fazla dönüyor (360° ve kare testi)
const float DON_TOL = 2.5;                      // derece, açıyla dönüşte kabul edilen hata
const int DON_MIN = 140;                        // dönüşte en düşük PWM (motorlar bunun altında yavaş/duruyor olabilir)
const int DON_MAX = 200;                        // dönüşte en yüksek PWM
const float DON_KP = 4.0;                       // hata başına PWM (yaklaşırken yavaşlama)
const unsigned long DON_ZAMAN_ASIMI = 6000;     // ms, dönüş bitmezse dur
float hedefDon = 0;                             // dönüşte hedef yaw (derece)

// --- MPU6050 (yön) ---
#define MPU_ADRES 0x68
#define SDA_PIN 13
#define SCL_PIN 14
bool mpuVar = false;
float gzOfset = 0;            // ham değer, durağan ofset
float yaw = 0;                // derece
unsigned long sonYawZamani = 0;
float sonGzHam = 0;            // son ham gz okuması (duruşta ofset takibi için)
unsigned long durBasla = 0;   // araç ne zamandır duruyor (ms), 0 = hareket ediyor

bool mpuYaz(uint8_t reg, uint8_t deger) {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(reg);
  Wire.write(deger);
  return Wire.endTransmission() == 0;
}

uint8_t mpuOku(uint8_t reg) {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADRES, 1);
  return Wire.available() ? Wire.read() : 0xFF;
}

bool mpuBaslat() {
  Wire.setClock(50000);                    // yavaş I2C, kablo gürültüsüne dayanıklı
  bool uyandi = false;
  for (int deneme = 1; deneme <= 3 && !uyandi; deneme++) {
    Wire.beginTransmission(MPU_ADRES);
    Wire.write(0x6B);
    Wire.write(0x01);                      // uyandır, saat kaynağı = gyro PLL
    uint8_t hata = Wire.endTransmission();
    uint8_t o0 = mpuOku(0x6B);             // hemen
    delay(5);
    uint8_t o5 = mpuOku(0x6B);             // 5 ms sonra
    delay(50);
    uint8_t o50 = mpuOku(0x6B);            // 55 ms sonra
    Serial.print("Deneme ");
    Serial.print(deneme);
    Serial.print(": hata=");
    Serial.print(hata);
    Serial.print(" PWR_MGMT_1 hemen=0x");
    Serial.print(o0, HEX);
    Serial.print(" 5ms=0x");
    Serial.print(o5, HEX);
    Serial.print(" 55ms=0x");
    Serial.println(o50, HEX);
    uyandi = (hata == 0) && ((o50 & 0x40) == 0);
  }
  mpuYaz(0x6C, 0x00);                      // tüm eksenler aktif
  mpuYaz(0x1B, 0x00);                      // gyro ±250 °/s (131 LSB per °/s)
  delay(50);
  Serial.print("MPU WHO_AM_I: 0x");
  Serial.println(mpuOku(0x75), HEX);
  return uyandi;
}

bool gzHam(int16_t &gz) {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x47);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADRES, 2) != 2) return false;
  gz = (Wire.read() << 8) | Wire.read();
  return true;
}

// ---- IMU ham veri kaydı (zemin sınıflandırma için) ----
// "kayit:1" ile açılır, "kayit:0" ile kapanır. Açıkken ~100 Hz örnekleme,
// 10 örnek tek MQTT mesajında "o20/imu" konusuna gider.
bool kayitAcik = false;
unsigned long sonImuUs = 0;
const unsigned long IMU_ARALIK_US = 10000;   // 100 Hz
const int IMU_PAKET = 10;
char imuTampon[900];
int imuAdet = 0;
int imuUzun = 0;

bool imuHam(int16_t v[6]) {
  Wire.beginTransmission(MPU_ADRES);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADRES, 14) != 14) return false;
  v[0] = (Wire.read() << 8) | Wire.read();   // ax
  v[1] = (Wire.read() << 8) | Wire.read();   // ay
  v[2] = (Wire.read() << 8) | Wire.read();   // az
  Wire.read(); Wire.read();                  // sıcaklık (atla)
  v[3] = (Wire.read() << 8) | Wire.read();   // gx
  v[4] = (Wire.read() << 8) | Wire.read();   // gy
  v[5] = (Wire.read() << 8) | Wire.read();   // gz
  return true;
}

void gyroKalibre() {
  if (!mpuVar) return;
  // Araç hareket ederken ölçülen ofset yanlış olur (yaw durmadan kayar).
  // Okumalar çok dalgalanıyorsa araç hareket ediyor demektir: ölçümü tekrarla.
  for (int deneme = 1; deneme <= 5; deneme++) {
    long toplam = 0;
    int adet = 0;
    int16_t mn = 32767, mx = -32768;
    for (int i = 0; i < 400; i++) {
      int16_t gz;
      if (gzHam(gz)) {
        toplam += gz; adet++;
        if (gz < mn) mn = gz;
        if (gz > mx) mx = gz;
      }
      delay(3);
    }
    Serial.print("Kalibrasyon ");
    Serial.print(deneme);
    Serial.print(": okuma ");
    Serial.print(adet);
    Serial.print("/400, aralik ");
    Serial.println(adet > 0 ? (mx - mn) : -1);
    if (adet > 0) gzOfset = (float)toplam / adet;
    bool sabit = adet > 300 && (mx - mn) < 500;      // sabit sensörde aralık küçüktür
    if (sabit) break;
    Serial.println("Arac sabit degil, kalibrasyon tekrarlaniyor...");
    delay(500);
  }
  yaw = 0;
  sonYawZamani = micros();
  Serial.print("Gyro ofset: ");
  Serial.println(gzOfset);
}

void yawGuncelle() {
  if (!mpuVar) return;
  int16_t gz;
  if (!gzHam(gz)) return;
  sonGzHam = gz;
  unsigned long simdiUs = micros();
  float dt = (simdiUs - sonYawZamani) / 1000000.0;
  sonYawZamani = simdiUs;
  float dps = (gz - gzOfset) / 131.0 * GYRO_OLCEK;   // derece/saniye
  if (fabs(dps) > 0.5) yaw += dps * dt;     // küçük gürültüyü yok say
}

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

char komut = 's';              // f, b, l, r, s
unsigned long sonKomutZamani = 0;
unsigned long komutSuresi = KOMUT_ZAMAN_ASIMI;   // o anki komutun geçerlilik süresi (ms)
unsigned long sonOlcum = 0, sonYayin = 0, sonDeneme = 0;
float mesafe = -1;
bool engelli = false;
float sonGecerliMesafe = 100;   // son yankı alınan ölçüm (cm)
int bosSayac = 0;              // ileri giderken ardışık yankısız (-1) ölçüm sayısı
float engelMesafe = 100;       // engel kararında kullanılan, yankı kayıpları süzülmüş mesafe (cm)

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

// --- PWM (L298N IN pinleri üzerinden hız ayarı; ENA/ENB sürekli HIGH) ---
// Sol motor = IN1/IN2, sağ motor = IN3/IN4
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  void pwmKur(int pin, int kanal) { ledcAttach(pin, 2000, 8); }
  void pwmYaz(int pin, int kanal, int duty) { ledcWrite(pin, duty); }
#else
  void pwmKur(int pin, int kanal) { ledcSetup(kanal, 2000, 8); ledcAttachPin(pin, kanal); }
  void pwmYaz(int pin, int kanal, int duty) { ledcWrite(kanal, duty); }
#endif

void pwmBaslat() {
  pwmKur(IN1, 0); pwmKur(IN2, 1);
  pwmKur(IN3, 2); pwmKur(IN4, 3);
}

// hız: -255 (tam geri) ... +255 (tam ileri)
void motorPwm(int sol, int sag) {
  sol = constrain(sol, -255, 255);
  sag = constrain(sag, -255, 255);
  pwmYaz(IN1, 0, sol > 0 ? sol : 0);
  pwmYaz(IN2, 1, sol < 0 ? -sol : 0);
  pwmYaz(IN3, 2, sag > 0 ? sag : 0);
  pwmYaz(IN4, 3, sag < 0 ? -sag : 0);
}

// eski gösterim: her motor için 0/1 ileri-geri bayrakları
void motor(int a, int b, int c, int d) {
  motorPwm(a ? 255 : (b ? -255 : 0), c ? 255 : (d ? -255 : 0));
}

float konumX = 0, konumY = 0;  // cm, başlangıç = (0,0), +x = başlangıçtaki ileri yön, +y = sol
unsigned long sonKonumZamani = 0;

void konumGuncelle() {
  unsigned long simdi = millis();
  float dt = (simdi - sonKonumZamani) / 1000.0;
  sonKonumZamani = simdi;
  float v = 0;
  if (komut == 'f' && !engelli) v = HIZ_ILERI;
  else if (komut == 'b') v = -HIZ_GERI;
  if (v == 0) return;
  float aci = yaw * PI / 180.0;             // yaw: sola dönüş pozitif
  konumX += v * dt * cos(aci);
  konumY += v * dt * sin(aci);
}

bool yonTut = true;           // jiroskoplu yön tutma
float hedefYaw = 0;
char oncekiKomut = 's';

void uygula() {
  engelli = false;
  if (komut == 'f') {
    // okuma yoksa (-1) güvenli tarafta kal: dur
    if (engelAktif && (engelMesafe < 0 || engelMesafe < engelCm)) { engelli = true; motor(0, 0, 0, 0); }
    else {
      if (oncekiKomut != 'f') hedefYaw = yaw;      // yeni ileri hareket: o anki yönü hedef al
      int sol = BAZ_HIZ, sag = BAZ_HIZ;
      if (yonTut && mpuVar) {
        float hata = hedefYaw - yaw;               // + ise araç sağa kaymış, sola dönmeli
        float duz = KP * hata;
        int pay = 255 - BAZ_HIZ;
        duz = constrain(duz, -pay, pay);
        sol = BAZ_HIZ - (int)duz;
        sag = BAZ_HIZ + (int)duz;
      }
      motorPwm(sol, sag);
    }
  }
  else if (komut == 'b') {
    if (oncekiKomut != 'b') hedefYaw = yaw;          // yeni geri hareket: o anki yönü hedef al
    int sol = BAZ_HIZ, sag = BAZ_HIZ;
    if (yonTut && mpuVar) {
      float hata = hedefYaw - yaw;                   // + ise yaw azalmış, araç sola (yaw artacak) dönmeli
      float duz = KP * hata;
      int pay = 255 - BAZ_HIZ;
      duz = constrain(duz, -pay, pay);
      sol = BAZ_HIZ + (int)duz;                      // geri giderken sol motor hızlı = sola dönüş
      sag = BAZ_HIZ - (int)duz;
    }
    motorPwm(-sol, -sag);
  }
  else if (komut == 't') {
    // açıyla dönüş: hedef yaw'a varana kadar olduğu yerde dön
    float hata = hedefDon - yaw;                     // + ise sola dön (yaw artmalı)
    if (fabs(hata) < DON_TOL) {
      komut = 's';
      motor(0, 0, 0, 0);
      Serial.print("Donus bitti, yaw: ");
      Serial.println(yaw);
    } else {
      int p = constrain((int)(DON_KP * fabs(hata)), DON_MIN, DON_MAX);
      if (hata > 0) motorPwm(-p, p);
      else          motorPwm(p, -p);
    }
  }
  else if (komut == 'l') motor(0, 1, 1, 0);
  else if (komut == 'r') motor(1, 0, 0, 1);
  else motor(0, 0, 0, 0);
  oncekiKomut = komut;
}

unsigned long sonLed = 0;
void ledDurum() {
  unsigned long simdi = millis();
  if (WiFi.status() != WL_CONNECTED) {                 // Wi-Fi yok: hızlı
    if (simdi - sonLed > 150) { sonLed = simdi; digitalWrite(LED_PIN, !digitalRead(LED_PIN)); }
  } else if (!mqtt.connected()) {                      // MQTT yok: yavaş
    if (simdi - sonLed > 700) { sonLed = simdi; digitalWrite(LED_PIN, !digitalRead(LED_PIN)); }
  } else {
    digitalWrite(LED_PIN, HIGH);                       // hazır: sabit
  }
}

void gelenMesaj(char* konu, byte* veri, unsigned int uzunluk) {
  String m;
  for (unsigned int i = 0; i < uzunluk; i++) m += (char)veri[i];
  m.trim();
  mqtt.publish("o20/ack", m.c_str());   // gecikme ölçümü: alınan komutu hemen geri bildir

  // "engelkapa" / "engelac" -> engel kontrolünü kapat/aç (veri toplama için; dikkatli kullan)
  if (m == "engelkapa") { engelAktif = false; Serial.println("ENGEL KONTROLU KAPALI"); return; }
  if (m == "engelac")   { engelAktif = true;  Serial.println("Engel kontrolu acik");   return; }

  // "kayit:1" / "kayit:0" -> IMU ham veri yayını aç/kapat
  if (m.startsWith("kayit:")) {
    kayitAcik = m.substring(6).toInt() == 1;
    imuAdet = 0; imuUzun = 0;
    Serial.println(kayitAcik ? "IMU kayit ACIK" : "IMU kayit KAPALI");
    return;
  }

  // "engel:10" -> ileri giderken durma mesafesi (cm), 3-100 arası
  if (m.startsWith("engel:")) {
    float cm = m.substring(6).toFloat();
    if (cm >= 3 && cm <= 100) {
      engelCm = cm;
      Serial.print("Engel mesafesi: ");
      Serial.print(engelCm);
      Serial.println(" cm");
    }
    return;
  }

  // "don:90" -> 90 derece sola, "don:-90" -> 90 derece sağa (jiroskopla)
  if (m.startsWith("don:")) {
    float aci = m.substring(4).toFloat();
    if (aci != 0 && fabs(aci) <= 360) {
      hedefDon = yaw + aci;
      komut = 't';
      komutSuresi = DON_ZAMAN_ASIMI;
      sonKomutZamani = millis();
      Serial.print("Donus: ");
      Serial.print(aci);
      Serial.print(" derece, hedef yaw: ");
      Serial.println(hedefDon);
    }
    return;
  }

  // "ileri:2000" -> komut + süre (ms). Süre yoksa varsayılan zaman aşımı geçerli.
  unsigned long sure = KOMUT_ZAMAN_ASIMI;
  int ayrac = m.indexOf(':');
  if (ayrac > 0) {
    long ms = m.substring(ayrac + 1).toInt();
    if (ms > 0 && ms <= 10000) sure = ms;   // en fazla 10 sn
    m = m.substring(0, ayrac);
  }

  if (m == "yontutac")   { yonTut = true;  Serial.println("Yon tutma ACIK");  return; }
  if (m == "yontutkapa") { yonTut = false; Serial.println("Yon tutma KAPALI"); return; }
  if (m == "sifir")  { yaw = 0; konumX = 0; konumY = 0; Serial.println("Yaw ve konum sifirlandi"); return; }
  if (m == "kalibre") { komut = 's'; motor(0, 0, 0, 0); gyroKalibre(); return; }

  if      (m == "ileri") komut = 'f';
  else if (m == "geri")  komut = 'b';
  else if (m == "sol")   komut = 'l';
  else if (m == "sag")   komut = 'r';
  else if (m == "dur")   komut = 's';
  else return; // bilinmeyen komutu yok say
  komutSuresi = sure;
  sonKomutZamani = millis();
  Serial.print("Komut: ");
  Serial.print(m);
  Serial.print(" sure(ms): ");
  Serial.println(sure);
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
  pinMode(ENA_ENB, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pwmBaslat();
  digitalWrite(ENA_ENB, HIGH);
  motor(0, 0, 0, 0);

  Wire.begin(SDA_PIN, SCL_PIN);
  mpuVar = mpuBaslat();
  if (mpuVar) {
    Serial.println("MPU6050 bulundu, kalibre ediliyor: araci kipirdatma");
    gyroKalibre();
  } else {
    Serial.println("MPU6050 YOK: baglantiyi kontrol et");
  }

  WiFi.begin(WIFI_SSID, WIFI_SIFRE);
  WiFi.setSleep(false);   // Wi-Fi uyku modu kapalı: düşük gecikme, daha güvenilir bağlantı
  Serial.print("Wi-Fi baglaniyor");
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    delay(150);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("ESP32 adresi: ");
  Serial.println(WiFi.localIP());

  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(1024);
  mqtt.setCallback(gelenMesaj);
}

void loop() {
  if (!mqtt.connected()) {
    komut = 's';   // bağlantı yoksa dur
    if (millis() - sonDeneme > 3000) {
      sonDeneme = millis();
      baglan();
    }
  } else {
    mqtt.loop();
  }

  yawGuncelle();
  // Duruyorken ofseti yavaşça takip et: ısınma/kalibrasyon hatasından oluşan yaw kaymasını önler.
  // Hareket ya da dönüş varken (ve durduktan sonraki 1.5 sn içinde) dokunma.
  if (komut == 's') {
    if (durBasla == 0) durBasla = millis();
    if (millis() - durBasla > 1500 && fabs(sonGzHam - gzOfset) / 131.0 < 3.0)
      gzOfset += 0.0005 * (sonGzHam - gzOfset);
  } else {
    durBasla = 0;
  }
  ledDurum();

  unsigned long simdi = millis();

  if (simdi - sonOlcum >= MESAFE_ARALIK) {
    sonOlcum = simdi;
    float m = mesafeOku();
    mesafe = m;                                    // telemetri/harita her zaman ham okumayı görür
    if (m >= 0) {
      engelMesafe = m;
      sonGecerliMesafe = m;
      bosSayac = 0;
    } else if (komut != 'f') {
      bosSayac = 0;                                // dururken ya da dönerken sayma
      engelMesafe = sonGecerliMesafe;
    } else {
      // ileri giderken yankı yok (-1): tek tük kaybı yok say. Yakında bir cisim görmüşsek
      // (son geçerli < 30 cm) hemen dur; uzaktaysa (>= 60 cm) 3 sn, aradaysa 0,5 sn tolerans ver.
      bosSayac++;
      int tolerans = (sonGecerliMesafe >= 60) ? 30 : 5;
      if (sonGecerliMesafe < 30 || bosSayac >= tolerans) engelMesafe = -1;
    }
  }

  // komut tazeliği: zaman aşımında dur
  if (simdi - sonKomutZamani > komutSuresi) komut = 's';

  uygula();
  konumGuncelle();

  // IMU ham veri: her satır "ms,komut,ax,ay,az,gx,gy,gz", satırlar ';' ile ayrılır
  if (kayitAcik && mqtt.connected() && mpuVar && (micros() - sonImuUs >= IMU_ARALIK_US)) {
    sonImuUs = micros();
    int16_t v[6];
    if (imuHam(v)) {
      imuUzun += snprintf(imuTampon + imuUzun, sizeof(imuTampon) - imuUzun,
                          "%lu,%c,%d,%d,%d,%d,%d,%d;", millis(), (komut == 'f' && engelli) ? 'e' : komut,
                          v[0], v[1], v[2], v[3], v[4], v[5]);
      if (++imuAdet >= IMU_PAKET) {
        mqtt.publish("o20/imu", imuTampon);
        imuAdet = 0; imuUzun = 0;
      }
    }
  }

  if (mqtt.connected() && simdi - sonYayin >= YAYIN_ARALIK) {
    sonYayin = simdi;
    char buf[16];
    dtostrf(mesafe, 1, 1, buf);
    mqtt.publish("o20/mesafe", buf);
    char durum[32];
    snprintf(durum, sizeof(durum), "%c%s", komut, engelli ? " engel" : "");
    mqtt.publish("o20/durum", durum);
    char yb[16];
    dtostrf(yaw, 1, 1, yb);
    mqtt.publish("o20/yaw", yb);
    char kb[40];
    snprintf(kb, sizeof(kb), "%.1f,%.1f,%.1f", konumX, konumY, yaw);
    mqtt.publish("o20/konum", kb);
    char rb[12];
    snprintf(rb, sizeof(rb), "%d", WiFi.RSSI());
    mqtt.publish("o20/rssi", rb);
  }
}
