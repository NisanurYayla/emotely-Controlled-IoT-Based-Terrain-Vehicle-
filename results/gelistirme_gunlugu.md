# Geliştirme Günlüğü (rapor için ham not)

Bu dosya final raporunun "Uygulama", "Deneyler" ve "Karşılaşılan Sorunlar" bölümlerinin malzemesidir.
Yeni ölçüm ve sorun çıktıkça sona eklenir.

## 1. Deney koşulları

- Zemin: düz parke. Başlangıç çizgisi bantla işaretli, mesafe cetvelle ölçüldü (ön tekerlek ucu başlangıç çizgisinde).
- Motor beslemesi: 4×AA çinko-karbon pil (~6 V), kendi düğmesi var. Kullandıkça gerilim düşüyor, hız etkileniyor.
- Kontrol kartı beslemesi: Xiaomi 10000 mAh powerbank (tek basış normal mod), araca takılı.
- Sürüş: PWM tabanı 200 (255 üzerinden), iki tekerlekli (2WD) şasi, yön tutma açık (P kontrol, KP=3.0, jiroskop yaw geri beslemesi).
- Haberleşme: ESP32 → Wi-Fi (ev ağı, 2.4 GHz) → Mosquitto (laptop, port 1884) → mosquitto_pub/sub ile komut ve izleme.
- Zamanlı komut: `ileri:3000` = 3 sn ileri gider ve durur. Her denemeden önce `sifir` (konum ve yaw sıfırlanır).
- Encoder yok. Konum, hız sabiti × süre ve jiroskop yaw'ından hesaplanıyor (dead reckoning).

## 2. Ölçüm sonuçları

### 2.1 Yön tutma etkisi (powerbank elde tutulurken)
- Yön tutma kapalı, 57 cm'de yan sapma ≈ 12 cm.
- Yön tutma açık: yan sapma ≈ 0-1.5 cm (73-74 cm ilerlemede).

### 2.2 Hız kalibrasyonu, powerbank elde (ağırlıksız)
| Süre | Mesafe | Hız |
|---|---|---|
| 1.5 s | 36.7 cm | 24.5 cm/s |
| 3.0 s | 73.5 cm | 24.5 cm/s |
Mesafe süreyle doğrusal, kalkış kaybı belirgin değil.

### 2.3 Hız kalibrasyonu, powerbank araçta (gerçek koşul)
İlk denemeler (hizalama gözle, aceleyle): 61, 58.5, 60.5, 61.5, 65.5 cm. Sapmalar 1.5-2.5 cm sol/sağ.
Düzeltilmiş denemeler (`sifir` + `ileri:3000`):
| Deneme | İlerleme | Yan sapma | Ekranda konum (x, y, yaw) |
|---|---|---|---|
| 1 | 63.0 cm | 3.7 cm sol | 73.5, 0.0, -2.1 |
| 2 | 63.2 cm | 1.2 cm sağ | 73.5, -2.0, -0.4 |
| 3 | 63.1 cm | 2.3 cm sağ | 73.5, 0.0, -2.2 |
Ortalama 63.1 cm → v ≈ 21.0 cm/s (ağırlık hızı 24.5'ten 21.0'a düşürdü, yaklaşık %14).
Karttaki kodda hâlâ 24.5 olduğu için ekranda x = 73.5. Gerçek 63.1 cm. Yeni değer yüklenince eşleşecek.

### 2.4 Jiroskop
- Elle 90° sağa çevirme: yaw 61.3 → -31.4 = -92.7° (~%3 hata). Sağa dönüş yaw'ı azaltır.
- Duruşta yaw sabit (2.3° civarı), kayma gözlenmedi.

### 2.5 Dead reckoning doğrulaması
- 4 deneme arka arkaya (sıfırlamadan): ekranda x = 291.2 cm ≈ 4 × 3 s × 24.5 cm/s. Hesap kodda doğru çalışıyor, hata sadece hız sabitinin gerçeği yansıtmamasından geliyordu.

### 2.6 Henüz yapılmayanlar
Geri hız (kodda tahmini 27.5 cm/s), açıyla dönüş hatası, harita hatası, kontrol gecikmesi, menzil.

## 3. Karşılaşılan sorunlar ve çözümleri

1. **HC-SR04 Trig pini:** Kartın üst sırasındaki "D2/D3/CMD" etiketli pinler flash pinleri (GPIO9/10/11), kullanılmaz. Trig GPIO12'ye alındı.
2. **Echo seviyesi:** Sensör 5 V ile çalışıyor, ESP32 girişi 3.3 V. 1k+1k+1k direnç zinciriyle bölücü yapıldı, Echo GPIO34'e.
3. **Fiziksel kablo/pin karışıklığı:** Yanlış sütundan GND alınması (direnç bölücünün ortası) MPU6050'nin sıfırlanmasına neden oldu. GND ortak 25. sütuna taşınınca çözüldü.
4. **Brownout (ESP32 yeniden başlıyor):** Powerbank ve kablo/port değişimiyle düzelmedi, kart arızalı çıktı. Yedek ESP32'ye geçildi.
5. **Powerbank'in düşük akım modu:** Çift basış modu kartı beslemekte sorun çıkarıyor. Tek basış normal mod kullanıldı.
6. **MQTT bağlantı hatası (-2):** Windows hizmeti 1883'ü tuttuğu için broker 1884'e alındı. Wi-Fi profili "Özel" yapıldı. ESP32'ye ping atmak bağlanmayı hızlandırıyor, `WiFi.setSleep(false)` eklendi.
7. **Sol/sağ sapma (mekanik):** İlk testte araç sağa saptı. Sebep tekerlek bağlantısındaki sıkılık/vidaya değme. Tekerlekler gevşetilince sola saptı. Mekanik tolerans yazılımla yön tutmaya bırakıldı.
8. **Powerbank ağırlığı:** Hız 24.5 → 21.0 cm/s düştü. Kalibrasyon gerçek yük altında yapılmalı.
9. **Sensör -1.0 (yankı yok):** Mesafe okunamayınca kod "engel var" sayıp ileri gitmeyi durduruyor (emniyet davranışı). Kablo/yerleşim kontrolüyle çözüldü.
10. **Tekrarlanabilirlik:** Yan sapma ±3 cm. Yaw sonda küçük kalıyor (-0.4...-2.2°), yani yön tutma çalışıyor. Sapma aracın elle hizalanma açısından geliyor (başlangıç yönü korunuyor, çizgi değil).
11. **Pil gerilimi:** Çinko-karbon piller kullanıldıkça zayıflıyor, hızda ve mesafede dağılım yapıyor (58.5-65.5 cm). Aynı pil setiyle kısa sürede ölçüm yapıldı.
12. **Arduino IDE kullanım hataları:** Debug butonuna basıldığında hata (Upload kullanılmalı), seri monitör açılış mesajları sadece bir kez basıyor (kartı resetle).

## 4. Sınırlamalar (raporda belirtilecek)
- Encoder yok. Mesafe hız modeline dayalı, tekerlek kaymasını görmüyor.
- Geri ve dönüşler açık çevrim (yön tutma sadece ileri).
- Çinko-karbon pil gerilim düşüşü hızı zamanla değiştiriyor.
- Mesafe sensörü tek yönlü ve dar açılı (HC-SR04).

## 5. Geri yönde yön tutma (eklendi)
Geri giderken yön tutma yoktu (açık çevrim, tam PWM). Araç geride belirgin kayıyordu. İleri yöndeki P kontrolün aynısı geri için eklendi (düzeltme işareti ters, BAZ_HIZ=200). HIZ_GERI başlangıç değeri 21.0, ölçümle kesinleşecek. Karta yüklenip test edilecek.

## 6. Geri yön tutma sonuçları ve karar
Geri, yön tutma açık: yaw +12.7° ve −1.2°. Kapalı: yaw +9.3°. Sapmalar 3-8 cm sağ/sol, yön tutmanın geride belirgin fark yaratmadığı görüldü. Sebep olarak: ön küçük tekerleğin geri giderken aracı önden itip savurması ve düzeltme payının (PWM farkı ±55) az olması düşünülüyor. Geri hareket haritalamada az kullanılacağı ve konum hesabı jiroskop yaw'ını kullandığı için geri gerçek mesafe ayrıca ölçülmeden bırakıldı (HIZ_GERI = 21.0 varsayım). Raporda sınırlama olarak belirtilecek.

## 7. Açıyla dönüş (eklendi)
`don:90` / `don:-90` komutu eklendi: olduğu yerde jiroskoplu dönüş (hedef yaw'a varana kadar, ±1.5° tolerans, yaklaşırken yavaşlar). Karta yüklenip dönüş hatası ölçülecek (90°, −90°, 180°).

### 7.1 Açıyla dönüş ölçümleri (gyro yaw, `sifir` sonrası, araca dokunmadan)
| Komut | Hedef | Ölçülen yaw | Hata |
|---|---|---|---|
| don:90 (sol) | +90° | +93.5° | +3.5° (%3.9) |
| don:-90 (sağ) | −90° | −92.5° | −2.5° (%2.8) |
Dönüş sonrası yaw kaymıyor (sabit). Aşım motor ataletinden. Düzeltme planı: durma toleransını erkene çekmek (DON_TOL).
Not: ilk denemelerde (yaw 187° / −97°) komutlar arka arkaya gönderildiği ya da araç elle çevrildiği için sonuçlar geçersiz sayıldı. Jiroskop elle çevirmeyi de sayar, dönüş testinde araca dokunulmamalı.
Gerçek (fiziksel) açı henüz cetvel/transportörle doğrulanmadı, gyro ölçümü kendi kendini ölçüyor.

## 8. Web kontrol ve harita sayfası (app/web)
Tek HTML sayfası: MQTT over WebSocket (broker 9001), araç izi + engel noktaları haritası, basılı tutarak sürüş, telemetri. Laptoptaki tarayıcıda çalışıyor. Telefon için tek dosyalık sürüm (o20_tek_dosya.html) hazırlandı.

### 8.1 Telefondan erişim sorunu (çözülemedi, ertelendi)
- Telefon (5 GHz, aynı ağ, 192.168.1.129) laptopun 1884/9001/8000 portlarına ulaşamadı. Laptoptan aynı sayfa sorunsuz.
- Bulgular: Wi-Fi ağ profili Windows tarafından Public'e dönebiliyor; Windows güvenlik duvarında Private için port kuralları eklendi ("O20 web 8000", "O20 mqtt"). Kural eklenince araç (2.4 GHz ESP32) broker'a tekrar bağlandı, telefon yine bağlanamadı.
- Şüpheler: modemin 5 GHz ↔ 2.4 GHz izolasyonu ya da başka güvenlik duvarı kuralı. Okul demosunda telefon hotspot'u kullanılacağı için ayrıca denenecek.
- İşin sonunda silinecek kurallar: `netsh advfirewall firewall delete rule name="O20 web 8000"` ve `name="O20 mqtt"`.

## 9. Jiroskop ofseti bozulması (sürüş sırasında yanlış yön)
Belirti: ileri giderken telemetri aracı onlarca derece sola dönmüş gösterirken araç gerçekte ~6-13 cm sağa kaydı. Araç duruyorken bile yaw saniyede ~6.4° artıyordu (656 → 685 sürekli).
Sebep: Kart yeniden başladığında (güç/bağlantı kesintisi) jiroskop kalibrasyonu araç hareket ederken ya da elle tutulurken yapılmış, ofset yanlış kalmış. Yön tutma da yanlış yaw'a güvenip sapmayı büyüttü.
Çözüm: `kalibre` komutu (araç sabitken). Sonrasında duruşta yaw sabit kaldı (-4.0), `sifir` + yön tutma açıkken ileri sapma 2.5 cm.
Yazılım önlemi: kalibrasyon artık okuma aralığına bakıyor, araç hareket ediyorsa (aralık ≥ 500) en fazla 5 kez tekrarlıyor. Karta bir sonraki yüklemede gidecek.
Not: Test sırası: her oturum başında araç sabitken `kalibre`, sonra `sifir`.

## 10. Kod güncellemesi (hotspot geçişiyle birlikte yüklenecek)
- Engel durma mesafesi 20 cm → 10 cm varsayılan, `engel:N` komutuyla ayarlanabilir (3-100 cm). Gerekçe: 21 cm/s hızda ölçüm aralığı (100 ms) + frenleme payı ≈ 4 cm, HC-SR04 kör bölgesi 2-3 cm; dar alanda 20 cm gereksiz duruyordu.
- Dönüş toleransı 1.5° → 2.5° (durma anındaki ataletten gelen +2.5...3.5° aşımı azaltmak için).
- Duruşta jiroskop ofset takibi: araç ≥1.5 sn duruyorsa ve okuma ofsete yakınsa (<3 °/s) ofset yavaşça güncelleniyor. Hareket/dönüş sırasında dokunulmuyor.
- Kalibrasyon hareket kontrolü (bkz. bölüm 9).
- Hız: HIZ_ILERI = 21.0 (powerbank takılı).
- Ağ: telefon hotspot'u (HONOR 200, 2.4 GHz), laptop IP 10.149.218.86 (hotspot'ta IP değişebilir).
