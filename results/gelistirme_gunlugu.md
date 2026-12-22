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

## 11. Makine öğrenmesi: zemin sınıflandırma (IMU titreşimi)

### 11.1 Neden bu konu
Hoca harita kısmını yeterli buldu, projeye makine/derin öğrenme eklenmesini istedi (veri toplanıyorsa düzgün toplanmasını bekliyor). Seçilen konu: MPU6050 ham verisiyle aracın üzerinde gittiği zemini tahmin etmek. Ek sensör gerekmedi, haritalama için takılı IMU ikinci bir amaçla kullanıldı. Elenen alternatifler: otoenkoderle anomali tespiti (etiketsiz, başarı ölçülemez), dead-reckoning hatası regresyonu (her tur için elle gerçek mesafe ölçümü gerekir), ultrasonik yankıdan nesne türü (bilgi çok az).

### 11.2 Veri toplama düzeneği
- Kartta `kayit:1` komutuyla MPU6050'den 14 baytlık tek okumayla ax, ay, az, gx, gy, gz ~100 Hz örneklenir, 10 örnek tek MQTT mesajında `o20/imu` konusuna yayınlanır (MQTT arabellek boyutu 1024 bayta çıkarıldı). Her örnekle birlikte zaman damgası ve o anki komut karakteri (f/s/e...) gelir.
- Laptopta `tools/veri_kaydet.py`: sifir, kayit:1, ileri (5 sn), kayit:0 sırasını kendisi yürütür, etiketi komut satırından alır, `data/ham/<zemin>_t<tur>.csv` dosyasına yazar.
- Protokol: her tur araç çizgide düz, aynı PWM (200), aynı yol (~1 m, 5 sn). Zeminler: parke (10 tur), fayans (11 tur), ince halı (10 tur, okuldaki halıfleks benzeri), kalın halı (10 tur). Toplam 41 tur, ~100 Hz'de tur başına ~590 örnek.

### 11.3 Karşılaşılan sorunlar ve çözümler
1. **Fayansta aracın ileri giderken yarıda durması / hiç gitmemesi.** Geri giderken sorun yoktu. Teşhis: kayıtta komut `f` olduğu halde titreşim sıfıra yakın düşüyordu (fayans tur 2, 3, 4, 10). `o20/mesafe` akışı izlenince sensör önünde engel yokken sık sık `-1.0` (yankı yok) döndürüyordu. Eski kod "okuma yoksa güvenli tarafta kal, dur" dediği için araç duruyordu. Çözüm: tek tük yankısız okuma yok sayılır, ardışık 5 yankısız okumada (~0,5 sn) durulur; son geçerli ölçüm 30 cm'den yakınsa eskisi gibi hemen durulur. Kayıtta engel yüzünden duran araç `e` olarak işaretlenir (`f` ile karışmaz).
2. **Kalın halıda sensör sürekli `-1.0`.** Araç hiç kıpırdamadı (tur 1 ilk deneme: 365 örneğin tamamı `e`). Olası sebep: halı tüyünün sesi yutması/dağıtması ya da aracın halıya batıp sensörün yukarı/aşağı bakması (kesin sebep doğrulanmadı). Çözüm: aracın ~130 cm önüne büyük bir karton konuldu, sensör geçerli mesafe okudu, araç gitti. Ayrıca kod tarafına gerektiğinde `engelkapa` / `engelac` komutları eklendi (kart yeniden başlayınca kontrol açık kalır).
3. **Hotspot'ta IP değişimi.** Laptopun IP'si her oturumda değişebiliyor (bugün 10.234.36.x; önceki günlerde 10.44.x, 10.149.x). Karttaki `MQTT_HOST` eşleşmeyince `MQTT hata, kod: -2`. Çözüm şimdilik elle IP düzeltme + yeniden yükleme; kalıcı çözüm (mDNS/sabit IP) planlandı.
4. **Telefondan sayfa açma.** Sayfa dosya olarak (content://) açılınca tarayıcı WebSocket'i hemen kapatıyordu. Çözüm: sayfa laptoptan `python -m http.server 8000` ile yayınlanır, telefon `http://<laptop-ip>:8000/index.html` adresinden açar (bağlantı çalıştı).
5. **Her tur başında yaw sıfırlaması:** betik kendisi `sifir` gönderir; `kalibre` yalnızca kart yeniden başlayınca gerekir.
6. **Kaydedilen veride yarıda duran turlar:** fayans tur 2, 3, 4, 10 ve parke tur 8-9 daha az ileri örnek içeriyordu. Eğitimde bunlar silinmedi: sadece `f` işaretli satırlar alındı, tur başı (0,4 sn) ve sonu (0,2 sn) kesildi, az standart sapması 150'nin altına düşen (fiilen duran) pencereler elendi.

### 11.4 Veri temizleme ve öznitelikler
- Yalnızca ileri sürüş satırları; kalkış/duruş geçişleri atıldı; fiilen duran pencereler elendi.
- 1 sn'lik (100 örnek) kayan pencereler, %50 örtüşme, 270 pencere (4 sınıf: fayans 67, ince halı 69, kalın halı 69, parke 65).
- Her kanal için ortalama, standart sapma, RMS, min, max, tepe-tepe ve FFT bant enerjileri (0,5-5, 5-15, 15-30, 30-50 Hz), toplam 60 öznitelik.
- Değerlendirme: tur bazlı 5 katlı GroupKFold (aynı tur hem eğitimde hem testte olmaz; pencere bazlı rastgele bölme sızıntı yaratırdı).
- Gözlem: titreşim şiddeti (az std) zemine göre belirgin ayrışıyor: parke/fayans ~1000-1500, ince halı ~500-900, kalın halı ~300-450.

### 11.5 Sonuçlar (tur-bazlı çapraz doğrulama)
| Model | 4 sınıf doğruluk | 3 sınıf (parke+fayans birleşik) |
|---|---|---|
| Random Forest | 0,833 | 0,989 |
| Extra Trees | 0,815 | 0,989 |
| Hist. Gradient Boosting | 0,815 | 0,967 |
| SVM (RBF) | **0,878** | **1,000** |
| kNN (5) | 0,819 | 0,989 |
| Lojistik regresyon | 0,856 | 0,993 |
| MLP (64-32) | 0,844 | 0,985 |
| 1D-CNN (ham pencere, adım 25, 511 pencere) | 0,832 (F1 0,828) | - |

- 0,5 sn'lik pencerede sonuçlar hafif düştü (SVM 0,838), 2 sn'lik pencerede hafif arttı (Extra Trees 0,889, Lojistik 0,889).
- Karışıklık (RF): ince halı ve kalın halı %100; hata yalnızca parke ile fayans arasında (RF: fayans→parke 20, parke→fayans 22 pencere; CNN: fayans→parke 59, parke→fayans 27).
- Yorum: yumuşak/sert zemin ayrımı neredeyse kusursuz; parke ve fayans titreşim olarak birbirine çok yakın (ikisi de sert ve düz). Derin öğrenme (1D-CNN) klasik yöntemleri geçmedi; veri küçük (~40 tur). Sınırın modelden değil zeminlerin benzerliğinden geldiği, farklı model ve pencere uzunluklarında sonucun aynı kalmasıyla destekleniyor, ancak kesin sebep kanıtlanmadı (daha çok veri ya da daha yüksek örnekleme denenmedi).
- Dosyalar: `results/zemin_rf.md`, `results/zemin_cnn.md`, `results/model_karsilastirma.txt`; betikler `tools/veri_kaydet.py`, `tools/egit_rf.py`, `tools/karsilastir.py`, `tools/egit_cnn.py`.

### 11.6 Yapılacaklar
- Canlı tahmin: IMU akışından 1 sn pencere, SVM ile tahmin, web sayfasında "şu an: ..." göstergesi.
- İsteğe bağlı: zemine duyarlı hız düzeltmesi ve harita hatasının ML'li/ML'siz karşılaştırması; "sıkıştı/çarptı" sınıfı.
- Geri kalan ölçümler: kare testi, kontrol gecikmesi, menzil.

### 11.7 Canlı tahmin
- `tools/canli_tahmin.py`: araç `kayit:1` ile ham IMU akışını `o20/imu`'ya yayınlar; laptop betiği ileri sürüş (`f`) sırasında 1 sn'lik pencereyi (kalkıştaki ilk 0,4 sn atılır), her 0,25 sn'de bir SVM ile sınıflar, son 3 tahminin çoğunluğunu `o20/zemin` konusuna yayınlar; web sayfasındaki telemetri kutusunda "Zemin (ML)" satırı olarak görünür. Duran araçta (az std < 150) tahmin üretilmez.
- Çevrimdışı doğrulama: eğitimde olmayan 5. turlarla canlı mantık simüle edildi, dört zemin de doğru çıktı.
- Canlı deneme (3 sınıf: sert zemin, ince halı, kalın halı): halı ve parke/fayans "çok iyi ayrıldı" (kullanıcı gözlemi).
- Canlı deneme (4 sınıf, `--4sinif`): hem parke hem fayans "fayans" olarak tahmin edildi; çapraz doğrulamadaki parke/fayans karışıklığı canlıda da doğrulandı.
- Demo kararı: okulda yalnızca fayans ve halı bulunduğundan canlı modelde parke+fayans "sert zemin" olarak birleştirildi; 4 sınıflı sonuç rapora dürüstçe yazılacak.

## 12. Değerlendirme ölçümleri (16 Aralık)

### 12.1 Kare testi (harita hatası, dead reckoning)
Parke zeminde, 4 kenar × 60 cm, her kenardan sonra `don:90` (jiroskopla). Gerçek bitiş cetvelle başlangıç işaretine göre ölçüldü; harita hatası = haritanın gösterdiği bitiş ile gerçek bitiş arasındaki uzaklık (toplam yol 240 cm).

| Deneme | Haritanın bitişi (x, y cm) | Gerçek bitiş (x, y cm) | Harita hatası |
|---|---|---|---|
| 0 (elle, 4. kenar karton ile tamamlandı) | −10,3 ; +16,6 | −20 ; −10 | 28,3 cm (%11,8) |
| 1 (`tools/kare_testi.py`, otomatik) | −3,5 ; +9,6 | −12 ; −12,5 | 23,7 cm (%9,9) |
| 2 (otomatik, taze pillerle) | +2,0 ; −6,2 | +6 ; −30 | 24,1 cm (%10,1) |

Üç denemenin ortalaması: 25,4 cm (%10,6). Haritanın kapanma hatası (araç başlangıca dönmüş görünüyor): 6,5 cm (tur 2), gerçek kapanma hatası 30,6 cm.

Gözlem: gerçek bitiş haritanın gösterdiğinden her denemede yaklaşık 22-27 cm daha sağda (y farkı −26,6 / −22,1 / −23,8 cm). Bu sistematik bir kayma; muhtemel sebep: yerinde dönüşte aracın dönme merkezinin tekerlek ekseninin ortasında olmaması (ön tekerlek sürükleniyor) ve her dönüşte birkaç cm yer değiştirmesi; dead reckoning dönüşü saf dönme sayıyor. Henüz doğrulanmadı.

Not: pil zayıflayınca (zinc-carbon AA) araç dönüşte takıldı ve kenarlar kısa kaldı; testler taze pille tekrarlandı (iptal olan iki deneme ölçüme katılmadı).

- Her kenarda mesafe doğru: 60,0 / 59,9 / 60,0 / 60,0 cm (harita), ileri hız 21 cm/s kalibrasyonu tutuyor.
- Dönüşler: ~88°, 90,1°, 89,9° (jiroskop). Dönüş açısı sorun değil.
- Her iki denemede de harita aracı başlangıcın solunda, gerçek araç sağında. Hata sistematik; her kenarda jiroskop yönü ilk 1-2 sn'de −3...−5°'ye kayıp −4,5° civarında sabitleniyor (P kontrolcünün kalıcı hatası + sağ motorun biraz güçlü olması). Kenar başına ~4 cm yan sapma.
- Olası iyileştirme (yapılmadı): yön tutucuya sabit sol-sağ denge payı ve integral terimi eklemek.
- Test sırasında araç yarıda durma sorunu: mesafe sensörü uzakta yankı alamayıp (−1) aracı durduruyordu. Kod tarafı: yankı kaybına tolerans (son geçerli ≥ 60 cm ise 3 sn), `engelkapa` komutu.

### 12.2 Kontrol gecikmesi
Yöntem: laptop `dur` komutunu yollar, araç `o20/ack` ile hemen geri yanıtlar (`tools/gecikme_testi.py`), 100 ölçüm, 0,2 sn arayla, telefon hotspot'u (2,4 GHz), broker laptopta.
- Yanıt 100/100, kayıp %0.
- Gidiş-dönüş: ortalama 35,0 ms, medyan 18,0 ms, %95: 89,2 ms, en küçük 9,0 ms, en büyük 213,3 ms.
- Tek yön tahmini (RTT/2): ortalama ~17,5 ms.
- Not: bu süre ağ + broker + kartın komutu işlemesi; motorun dönmeye başlaması ve web sayfasındaki tarayıcı gecikmesi eklenmedi.

### 12.3 Menzil (Wi-Fi, araç sabit)
Yöntem: laptop ve telefon (hotspot, 2,4 GHz) birlikte, araç kademeli uzaklaştırıldı; her noktada 15 sn boyunca saniyede 5 komut (`dur`) gönderildi (75 komut), aracın `o20/ack` yanıtları ve `o20/rssi` sinyal gücü kaydedildi (`tools/menzil_testi.py`).

| Nokta | RSSI ort. | RSSI en düşük | Komut yanıt oranı |
|---|---|---|---|
| 1 m, açık hat | −47 dBm | −63 dBm | %100 (75/75) |
| 5 m, açık hat | −57 dBm | −61 dBm | %100 (75/75) |
| 5 m, 1 duvar arkası | −62 dBm | −72 dBm | %100 (75/75) |
| 10 m, açık hat | −67 dBm | −74 dBm | %100 (75/75) |
| 10 m, 2+ duvar arkası | −82 dBm | −92 dBm | %100 (75/75) |

- Test edilen en uzak noktada (10 m, birden çok duvar) bağlantı kopmadı; menzil sınırına ulaşılmadı. Gerçek sınır bu mesafeden büyük, ancak sinyal (−92 dBm) kopma eşiğine yakın.
- Duvar etkisi: aynı mesafede duvarlar sinyali yaklaşık 5 dB (5 m, 1 duvar) ve 15 dB (10 m, 2+ duvar) düşürüyor.
- Not: ölçüm aracın sabit durduğu koşulda; hareket halinde ve motorların elektriksel gürültüsüyle ayrıca denenmedi. Menzil telefonun hotspot'una göre ölçüldü (araç ve laptop aynı AP'ye bağlı).

### 12.4 Harita hatasının kaynağı: jiroskop ölçeği ve ölçüm referans noktası
- 360° yerinde dönüş testi (`don:360`): ön tekerlek ucu başlangıç işaretinden ~3,5-4 cm sola kaydı. Ön uç, tahrik aksı ortasından L = 11 cm önde olduğundan bu ≈ 3,75/11 rad ≈ 19,5° fazla dönüş, yani 360°'nin ~%5,4'ü (gözle de "fazla dönüyor" gözlemi vardı).
- Bağımsız kontrol: kare testi 1 ve 2'nin kayıtlı konum akışlarında jiroskop yönü ölçeği s ve ön uç mesafesi L, gerçek bitişi en iyi açıklayacak şekilde ayarlandı: en iyi s ≈ 1,05, L ≈ 13,5 cm (L=11 için s ≈ 1,05). Bu düzeltmeyle hatalar 23,7 ve 24,1 cm'den 4-6 cm'ye düşüyor (model iki denemeye uydurulmuş, yeni denemelerle doğrulanması gerek).
- İki ayrı yöntemin uyumu: araç, jiroskopun gösterdiğinden yaklaşık %5 fazla dönüyor (etkin duyarlılık nominal 131 LSB/(°/s) yerine ~125).
- Ayrıca ölçüm referansı: harita tahrik aksı ortasını izliyor, cetvel ölçümü ön tekerlek ucundan yapıldığı için net dönüş açısı yüzünden ek fark oluşuyor. `tools/kare_testi.py` artık ön uç mesafesine göre düzeltilmiş hatayı da yazıyor (`--L 11`).
- Düzeltme: kartta `GYRO_OLCEK = 1.05` (dönüş hızı bu çarpanla büyütülüyor). Yüklemeden sonra kare testi tekrarlanacak.
- Pil notu: zinc-carbon AA piller akşam testlerinden sonra zayıflayınca araç dönüşte takıldı, kenarlar kısa kaldı; taze pillerle düzeldi.

### 12.5 Bağımsız doğrulama: sağ tahrik tekerleği referansıyla kare testi (eski kodla)
- Aynı kare testi, bu kez işaret olarak **sağ tahrik tekerleğinin zemine değdiği nokta** kullanılarak (eski kod, ölçek düzeltmesi yok) yapıldı. Haritanın gösterdiği bitiş (4,2 ; −4,2), yön 271,6°. Gerçek: tekerlek işaretten 5 cm ileride, 9 cm sağda. (`results/kare_testleri.csv`'de `2b_sagteker`.)
- Betik bunu "4,9 cm" hata olarak yazıyor, ama bu yanıltıcı: izlenen nokta aks ortası, ölçülen nokta tekerlek (aks ortasından yarım iz genişliği ≈ 6,5 cm yanda). Referans noktası farkı hesaba katılınca ve ölçek düzeltmesi yokken hata ~13 cm.
- Jiroskop ölçeği s için iki bağımsız referansla (ön uç L=11 cm: tur 1; sağ tekerlek h≈6,5 cm: bu deneme) en iyi eşleşme s ≈ 1,04-1,05: hatalar ~13 cm'den ~4 cm'ye iniyor. Her iki referans da aynı ölçekte uzlaşıyor. 360° testi ise %5,4 gösteriyor. Karta `GYRO_OLCEK = 1.045` yazıldı.
- Özet: ilk testlerdeki ~24 cm'lik hatanın yaklaşık yarısı ölçüm referansından (ön uç vs. aks ortası), yarısı jiroskop ölçeğinden (~%4,5-5 az okuma) geliyordu.

### 12.6 Kare testi, jiroskop ölçeği düzeltmesi sonrası (`GYRO_OLCEK = 1.045`)
Sağ tahrik tekerleği referansı, 4 × 60 cm kenar, jiroskopla 90° dönüşler, taze piller, parke zemin. (Aynı akşam pil açılmadığı için yapılan ilk deneme geçersiz sayıldı: araç hiç hareket etmedi.)
- Kenarlar: 60,0 / 60,1 / 60,0 / 60,0 cm. Dönüşler (jiroskop): 89,2° → 90,3° (85,7 → 180,2) → 94,5° (176,1 → 270,6).
- Haritanın bitişi: (1,1 ; −1,6), başlangıca 1,9 cm; yön 266,4°.
- Gerçek: sağ tekerlek işaretten 5 cm geride, 4 cm solda.
- Harita hatası (referans düzeltmesiz, betik çıktısı): **8,3 cm, yolun %3,5'i**.
- Tekerleğin aks ortasından yarım iz genişliği (h ≈ 6,5 cm) hesaba katılınca hata ≈ 1,4 cm (h = 5,5-7,5 cm için 0,7-3 cm).

| Aşama | Harita hatası (240 cm yolda) |
|---|---|
| Düzeltme öncesi, ön uç referanslı ölçüm (3 deneme ortalaması) | 25,4 cm (%10,6) |
| Referans noktası düzeltmesi (analiz) | ~13 cm |
| Jiroskop ölçeği düzeltmesi sonrası, ham betik hatası | 8,3 cm (%3,5) |
| Aynı, tekerlek yarım iz genişliği düzeltmeli | ~1-3 cm (<%1,5) |

Not: düzeltme sonrası yalnızca bir tam deneme var; iz genişliği (h) ölçülmedi, 6,5 cm varsayıldı.

### 12.7 Ek notlar ve karar kayıtları (16-17 Aralık)
- İz genişliği: tahrik tekerlekleri en dıştan 16 cm; zemine değen noktalar arası ≈ 13,5 cm (h ≈ 6,75 cm). Bu değerle kare testi (12.6) düzeltilmiş hatası ≈ 2 cm. Ön uç (aks ortasından ön tekerlek ucuna) mesafesi L = 11 cm.
- Düzeltme sonrası kare testi tek tam denemedir (ikinci doğrulama denemesi yapılmadı, rapora "tek deneme" notuyla yazılacak).
- Kare testi için kullanılan zemin: parke. Test başı: kalibre + sıfırla, engel kontrolü kapalı (`--engelkapa`), taze piller.
- Güç tüketimi ölçülmedi (USB ölçer yok). Rapora tahmin olarak yazılacak, açıkça "ölçülmedi" notuyla (ESP32 Wi-Fi açıkken tipik akım, powerbank kapasitesi, 4×AA motor paketi).
- Açık sorular: MQTT'nin zorunlu olup olmadığı ve uygulama projesinde literatür beklentisi (asistan Büşra Yıldırım'a sorulacak, öncelik düşük).
- Bekleyen işler: README ve komut dosyasının güncellenmesi, hotspot IP değişimi için kalıcı çözüm (mDNS/sabit IP), sunum günü hazırlığı (taze alkalin pil, salonda deneme), rapor (Word) ve sunum, proje sonunda güvenlik duvarı kurallarının silinmesi (`O20 web 8000`, `O20 mqtt`).
- Sunum önerisi: kare testi canlı yerine ölçülmüş sonuç ve video olarak; canlı gösterim: web sayfasından sürüş, harita, zemin tahmini.
