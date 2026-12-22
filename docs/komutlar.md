# Komut Kılavuzu (cmd)

Her kutudaki TEK satırı olduğu gibi kopyalayıp cmd'ye yapıştır, Enter'a bas.
Her komut ayrı bir cmd penceresinde çalışır (yalnızca "komut gönderenler" aynı pencerede arka arkaya kullanılabilir).
Mosquitto PATH'te olmadığı için tam yolla yazıldı. Hepsi hazır, değiştirecek bir şey yok.

## 0. Her oturumda sırayla

1. Telefonda hotspot (HONOR 200) aç, laptopu ve arabayı ona bağla.
2. Laptop IP'si değiştiyse `firmware\car_mqtt\secrets.h` içindeki `MQTT_HOST` değerini güncelle, karta yükle.
3. Admin PowerShell'de (bir kez):
```
Set-NetConnectionProfile -Name "HONOR 200" -NetworkCategory Private
```
4. Broker'ı başlat (aşağıda, 1). Arabayı aç, motor pilinin düğmesini de aç.
5. Araç sabitken `kalibre`, sonra `sifir` gönder (aşağıda, 3).

## 1. Broker'ı başlat (pencere açık kalmalı)

```
"C:\Program Files\mosquitto\mosquitto.exe" -c "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle\tools\mosquitto.conf" -v
```
Araç bağlanınca logda "New client connected" görünür. Seri monitörde `MQTT hata, kod: -2` varsa broker kapalı ya da `MQTT_HOST` yanlıştır.

## 2. Verileri izle (her biri ayrı cmd penceresi)

Konum (x_cm, y_cm, yaw_derece):
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/konum -v
```
Mesafe sensörü:
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/mesafe -v
```
Yaw:
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/yaw -v
```
Durum (`s` duruyor, `f engel` ileri giderken engel gördü):
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/durum -v
```
Hepsi tek pencerede:
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t "o20/#" -v
```

## 3. Komut gönder (her satır tek başına çalışır)

Hazırlık:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m kalibre
```
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m sifir
```
`kalibre`: araç hareketsiz ve düz dururken gönder (jiroskop ofseti). `sifir`: x, y, yaw = 0, her testten önce.

Hareket:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m ileri:3000
```
3 sn ileri gider ve durur (en fazla 10000 ms).
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m geri:2000
```
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m dur
```
Yerinde dönüş (jiroskopla, 6 sn içinde biter):
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m don:90
```
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m don:-90
```
`don:90` sola, `don:-90` sağa.

Ayarlar:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m engel:10
```
İleri giderken durma mesafesi (cm, 3-100). Dar alanda küçült, kart yeniden başlayınca 10'a döner.
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m yontutac
```
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m yontutkapa
```

## 4. İleri mesafe testi

1. Aracı çizgiye düz hizala, ön tekerlek ucunu çizgiye getir.
2. `kalibre`, sonra `sifir` gönder (konum penceresinde `0.0,0.0,0.0`).
3. `ileri:3000` gönder.
4. Durunca not al: konum penceresindeki son satır, cetvelle mesafe, yan sapma (sağ/sol).
5. 3 kez tekrarla.

## 5. Zemin verisi kaydı (ML)

Önce bir kez (normal cmd):
```
pip install paho-mqtt
```
Her seferinde proje klasörüne geç:
```
cd /d "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle"
```
Araç çizgide, kalibre + sifir yapılmış, broker açıkken tek tur kaydı (araç 5 sn ileri gider):
```
python tools\veri_kaydet.py parke --tur 1
```
Diğer zeminler için aynı komutta zemin adı ve tur numarası değişir:
```
python tools\veri_kaydet.py fayans --tur 1
```
```
python tools\veri_kaydet.py hali --tur 1
```
```
python tools\veri_kaydet.py sacakli --tur 1
```
Dosyalar `data\ham\` altına yazılır. Her turdan sonra beklenen örnek sayısı ~570 çıkar.

Elle aç/kapat (sadece denemek için):
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m kayit:1
```
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m kayit:0
```

## 6. Notlar

- İleri hız (PWM 200, powerbank takılı): 21.0 cm/s. Geri hız ölçülmedi, tahmin.
- Kart yeniden başlatılınca mutlaka `kalibre` + `sifir`.
- Windows Wi-Fi profili Özel (Private) olmalı, yoksa güvenlik duvarı araç bağlantısını engeller.

## 7. Telefondan kontrol (baştan sona, çalışan sıra)

Telefon bağlantısı denendi ve çalıştı. Laptop, araç ve telefon aynı hotspot'a (HONOR 200) bağlı olmalı.

1. Laptop IP'sini öğren (cmd):
```
ipconfig
```
"Wireless LAN adapter Wi-Fi" altındaki **IPv4 Address** değerini not al (aşağıda LAPTOP_IP). Bu adres karttaki `secrets.h` içindeki `MQTT_HOST` ile aynı olmalı. Değilse düzelt ve kartı yeniden yükle.

2. Wi-Fi profilini Özel yap (admin PowerShell, bir kez). Önce adını öğren:
```
Get-NetConnectionProfile
```
Çıkan `Name` değerini ADI yerine yazıp çalıştır:
```
Set-NetConnectionProfile -Name "ADI" -NetworkCategory Private
```

3. Broker'ı başlat (yeni cmd, pencere açık kalsın):
```
"C:\Program Files\mosquitto\mosquitto.exe" -c "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle\tools\mosquitto.conf" -v
```

4. Arabayı aç (powerbank + motor pilinin düğmesi). Serial Monitor'de "MQTT baglandi" yazmalı.

5. Web sayfasını yayınla. Yeni cmd'de önce sayfanın klasörüne geç (python sayfayı bulunduğu klasörden sunar, o yüzden bu satır şart):
```
cd /d "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle\app\web"
```
Sonra sunucuyu başlat (pencere açık kalsın):
```
python -m http.server 8000
```

6. Telefonda Chrome adres çubuğuna yaz (LAPTOP_IP yerine 1. adımdaki adres):
```
http://LAPTOP_IP:8000/index.html
```

7. Sayfadaki bağlantı kutusuna LAPTOP_IP yaz (port 9001) ve bağlan. Durum "bağlandı" olmalı.

8. Araç sabit ve düz dururken sırayla gönder: `kalibre`, sonra `sifir` (3. bölümdeki komutlar ya da sayfadaki `Konumu sıfırla` düğmesi).

9. `İleri` / `Geri` / `Sol` / `Sağ` düğmelerine basılı tutarak sür, bırakınca durur.

Takılırsan:
- Broker logunda telefonun IP'siyle "New connection" hemen ardından "disconnected" yazıyorsa sayfa dosya olarak açılmıştır, 6. adımdaki http:// adresini kullan.
- Broker logunda hiçbir şey görünmüyorsa güvenlik duvarı ya da Wi-Fi profili (2. adım) sorunudur.
- Harita hareket ediyor ama araç gitmiyorsa motor pilinin düğmesi kapalıdır.

## 8. Engel kontrolünü kapat / aç

Kalın halıda sensör yankı alamayıp (`-1.0`) aracı durduruyorsa, veri toplamak için:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m engelkapa
```
Araç önünde gerçekten engel olan yerde kullanma, çarpar. Geri açmak için:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m engelac
```
Kart yeniden başlayınca kontrol kendiliğinden açılır.

## 9. Ölçüm ve test betikleri (proje klasöründen)

Önce bir kez:
```
cd /d "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle"
```
Otomatik kare testi (araç başlangıç işaretinde düz; sonda cetvel ölçümü sorar):
```
python tools\kare_testi.py --tur 5 --kalibre --engelkapa --L 0
```
Kontrol gecikmesi:
```
python tools\gecikme_testi.py
```
Menzil (etiketi durduğun yere göre değiştir):
```
python tools\menzil_testi.py --etiket 5m_acik --sure 15
```
Canlı zemin tahmini (web sayfasında "Zemin (ML)" satırı; durdurmak için Ctrl+C):
```
python tools\canli_tahmin.py
```
Zemin verisi kaydı (etiket ve tur numarası değişir):
```
python tools\veri_kaydet.py hali_ince --tur 1
```
Modeli eğitmek / karşılaştırmak:
```
python tools\egit_rf.py
```
```
python tools\egit_cnn.py
```

Notlar: Kare testinde sağ tahrik tekerleğini başlangıç işaretine hizala ve sonda onun işarete göre konumunu ölç (`--L 0`). Kartta jiroskop ölçeği `GYRO_OLCEK = 1.045`. Piller zayıflarsa araç dönüşte takılır, taze alkalin kullan.
