# Komut Kılavuzu (cmd)

Her komut ayrı bir cmd penceresinde çalışır. Mosquitto PATH'te olmadığı için tam yolla çağrılır.

## 1. Broker'ı başlat (pencere açık kalmalı)

```
"C:\Program Files\mosquitto\mosquitto.exe" -c "C:\Users\VICTUS\OneDrive\Masaüstü\o20-iot-terrain-vehicle\tools\mosquitto.conf" -v
```

Port 1884'te dinler. Araç bağlanınca logda "New client connected" görünür.
Araç bağlanmıyorsa (seri monitörde `MQTT hata, kod: -2`): broker'ı kapatıp yeniden aç, bilgisayardan `ping 192.168.1.125` at.

## 2. Verileri izle (abone ol)

Konum (x, y, yaw):
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/konum -v
```
Format: `x_cm, y_cm, yaw_derece`. x = ileri, y = yan; yaw sola dönünce artar, sağa dönünce azalır.

Mesafe sensörü:
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/mesafe -v
```
Yaw:
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/yaw -v
```
Durum (`s` = duruyor, `f engel` = ileri giderken engel gördü):
```
"C:\Program Files\mosquitto\mosquitto_sub.exe" -h localhost -p 1884 -t o20/durum -v
```
Hepsini tek pencerede: `-t "o20/#"`

## 3. Komut gönder (yayınla)

Genel biçim:
```
"C:\Program Files\mosquitto\mosquitto_pub.exe" -h localhost -p 1884 -t o20/komut -m KOMUT
```

`KOMUT` yerine yazılacaklar:

| Komut | Ne yapar |
|---|---|
| `ileri` / `geri` / `sol` / `sag` | Hareket eder. Yeni komut gelmezse 600 ms sonra güvenlik için durur. |
| `ileri:3000` | 3000 ms (3 sn) ileri gider ve durur. Süre en fazla 10000 ms. `geri:2000` gibi diğerlerinde de olur. |
| `dur` | Hemen durur. |
| `don:90` / `don:-90` | Jiroskopla 90° sola / sağa döner (olduğu yerde). Açı −360...360 arası olabilir, 6 sn içinde bitmezse durur. Bitince seri monitörde "Donus bitti, yaw: ..." yazar. |
| `engel:10` | İleri giderken durma mesafesini cm olarak ayarlar (3-100). Varsayılan 10 cm. Dar alanda küçült, hızlı giderken büyüt. Kart yeniden başlayınca varsayılana döner. |
| `sifir` | Konumu ve yaw'ı sıfırlar (x=0, y=0, yaw=0). Her testten önce gönder. |
| `kalibre` | Jiroskop ofsetini yeniden ölçer. **Araç hareketsiz ve düz dururken** gönder. |
| `yontutac` / `yontutkapa` | Yön tutmayı açar / kapatır (karşılaştırma ölçümü için). |

## 4. Test sırası (ileri mesafe ölçümü)

1. Aracı başlangıç çizgisine **düz** hizala, ön tekerleğin ucunu çizgiye getir.
2. `sifir` gönder, konum penceresinde `0.0,0.0,0.0` gör.
3. `ileri:3000` gönder.
4. Araç durunca not al: konum penceresindeki son satır, cetvelle ilerleme mesafesi (cm), yan sapma (cm, sağ/sol).
5. 3 kez tekrarla, ortalama al.

## 5. Notlar

- Hız (v = mesafe / süre): powerbank takılıyken ≈ 20.3 cm/s (ön ölçüm, yeniden ölçülecek). Powerbank'siz 24.5 cm/s.
- Karttaki kodda hız değeri güncel değilse ekrandaki x gerçekle uyuşmaz. Gerçek hareket değişmez, cetvel ölçümü geçerlidir.
- Windows Wi-Fi profili **Özel (Private)** olmalı, yoksa güvenlik duvarı araç bağlantısını engeller.
