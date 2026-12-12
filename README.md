# O20: Uzaktan Kumandalı IoT Arazi Aracı (Harita Çıkaran)

IoT dersi dönem projesi. ESP32 tabanlı 2WD araç Wi-Fi üzerinden uzaktan sürülür; araç yön, mesafe ve konum telemetrisini yayınlar ve bu verilerden 2B doluluk ızgarası (occupancy grid) haritası çıkarılır.

Yazar: Nisanur Yayla

## Donanım

- ESP32 DevKit (38 pin), 2WD şasi + DC motorlar
- L298N motor sürücü
- MPU6050 (jiroskop, yön için)
- HC-SR04 (mesafe)
- 4xAA pil (motorlar), USB/powerbank (ESP32)

Bağlantılar: [docs/baglanti_semasi.md](docs/baglanti_semasi.md)

## Klasör yapısı

    firmware/
      distance_test/    HC-SR04 mesafe okuma testi
      obstacle_stop/    20 cm'de duran araç
      wifi_remote/      Wi-Fi ile kumanda + engel koruması
      mqtt_test/        MQTT bağlantı testi (mesafe yayını, komut dinleme)
      car_mqtt/         Ana araç yazılımı: MQTT kumanda + telemetri + engel koruması
    app/                Telefon uygulaması / web arayüzü (ileride)
    docs/               Şema, mimari, notlar
    tools/              Yardımcı scriptler
    results/            Ölçüm sonuçları ve grafikler

## Kurulum (firmware)

1. Arduino IDE, kart: **ESP32 Dev Module**, 115200 baud.
2. Her sketch kendi klasöründe açılır (klasör adı = .ino adı).
3. `wifi_remote` için `secrets.h.example` dosyasını `secrets.h` olarak kopyala, 2.4 GHz Wi-Fi bilgilerini yaz. `secrets.h` repoya girmez.

## Durum

- [x] MPU6050 okuma, yön (yaw) entegrasyonu (testler yapıldı)
- [x] Motor sürüşü (ileri/geri/sağ/sol)
- [x] HC-SR04 mesafe ölçümü, gerilim bölücü
- [x] Engel algılayınca durma
- [x] Wi-Fi kumanda testi (ev ağı, telefon tarayıcısı)
- [x] MQTT telemetri ve MQTT ile kumanda (car_mqtt, laptopta Mosquitto)
- [x] Jiroskoplu yön tutma (sapma ~12 cm -> ~1 cm, bkz. results/kalibrasyon.md)
- [ ] Konum hesabı (dead reckoning) ve hız kalibrasyonu (ilk ölçümler yapıldı)
- [ ] Harita çizimi
- [ ] Ölçümler: kumanda gecikmesi, dönüş hatası, harita hatası, menzil

## Broker kurulumu (Windows)

    "C:\Program Files\mosquitto\mosquitto.exe" -c "<proje>\tools\mosquitto.conf" -v

- Port 1884 kullanılır (1883'ü Windows servisi tutuyor).
- Wi-Fi ağ profili "Özel" olmalı. "Genel" profilde Windows güvenlik duvarı bağlantıyı engelleyebilir.
- Hâlâ bağlanılmıyorsa yönetici komut isteminde port kuralı eklenebilir:
  `netsh advfirewall firewall add rule name="Mosquitto 1884" dir=in action=allow protocol=TCP localport=1884 profile=private,domain`
- ESP32 broker'a bağlanamazsa seri monitörde `MQTT hata, kod: -2` görünür: laptop IP'sini (`ipconfig`), güvenlik duvarını ve broker penceresinin açık olduğunu kontrol et.

## MQTT konuları

| Konu | Yön | İçerik |
|---|---|---|
| o20/komut | -> araç | ileri, geri, sol, sag, dur. Basılıyken tekrar gönderilir, 600 ms içinde gelmezse araç durur. Süreli: `ileri:2000` (ms, en fazla 10000) |
| o20/mesafe | araç -> | cm, -1 = okuma yok |
| o20/durum | araç -> | son komut (f,b,l,r,s) ve "engel" |
| o20/yaw | araç -> | yön açısı (derece, MPU6050 jiroskop entegrasyonu) |
| o20/konum | araç -> | "x,y,yaw": tahmini konum (cm, cm, derece), hız x süre ile |

Ek komutlar: `sifir` (yaw = 0), `kalibre` (jiroskop ofsetini yeniden ölç, araç hareketsiz olmalı), `yontutac` / `yontutkapa` (ileri giderken jiroskoplu yön tutmayı aç/kapat, karşılaştırma deneyleri için).

## Planlanan mimari

ESP32 <-> MQTT broker (laptopta Mosquitto, port 1884, tools/mosquitto.conf) <-> telefon uygulaması / web arayüzü
