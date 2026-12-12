# Hız ve yön kalibrasyonu ölçümleri

Pil: 4xAA çinko-karbon (gerilim düştükçe hız değişir, tekrar ölçülecek). Zemin: parke.

## 1. Yön tutma yok, tam PWM (255), ileri:2000

| Deneme | İleri (cm) | Yan sapma |
|---|---|---|
| 1 | 57 | 12 cm sağa (tekerlerin vidaya sürtmesi) |
| 2 | ~55 | ~2 cm |
| 3 | ~54.5 | ~2 cm |
| 4 | ~54.5 | ~2 cm |

Ortalama hız ≈ 27.5 cm/s. Tekerlek bağlantılarının gevşetilmesi/sıkılması sapmanın yönünü değiştirdi: mekanik sapma elle ayarlanamıyor, yazılımla yön tutma gerekiyor.

## 2. Jiroskoplu yön tutma açık, BAZ_HIZ=200, KP=3.0, ileri:3000

| Deneme | İleri (cm) | Yan sapma |
|---|---|---|
| 1 | 73 | ~0 cm |
| 2 | 74 | ~1.5 cm |

Hız ≈ 24.5 cm/s. Sapma yaklaşık 1° civarına indi.

## Jiroskop yön ölçümü

Elle 90° sağa çevirme: yaw 61.3 -> -31.4 = -92.7° (~%3 hata). Sağa dönüş yaw'ı azaltır.

## 3. Doğrusallık (yön tutma açık, BAZ_HIZ=200)

| Süre | Mesafe | Hız |
|---|---|---|
| 1.5 s | 36.7 cm | 24.5 cm/s |
| 3.0 s | 73.5 cm | 24.5 cm/s |

Kalkış kaybı yok, mesafe süreyle doğrusal: **v = 24.5 cm/s** (PWM 200, çinko-karbon pil). Konum hesabında kullanılacak.

## 4. Powerbank araçta takılıyken (ek ağırlık)

Komut: `sifir` + `ileri:3000`, yön tutma açık, BAZ_HIZ=200. Mesafe cetvelle ölçüldü.

| Deneme | Gerçek ilerleme | Yan sapma | Ekrandaki konum (x, y, yaw) |
|---|---|---|---|
| 1 | 63.0 cm | 3.7 cm sol | 73.5, 0.0, -2.1 |
| 2 | 63.2 cm | 1.2 cm sağ | 73.5, -2.0, -0.4 |
| 3 | 63.1 cm | 2.3 cm sağ | 73.5, 0.0, -2.2 |

Ortalama 63.1 cm / 3 s = **v ≈ 21.0 cm/s** (powerbank takılı). Mesafe tekrarlanabilir (±0.1 cm). Ekrandaki x 73.5 çünkü karttaki kod hâlâ 24.5 kullanıyor. HIZ_ILERI 21.0 yapıldı, bir sonraki yüklemede karta gidecek.

Yan sapma ±3 cm civarında değişiyor. Yaw sonda -0.4...-2.2° kalıyor, yani yön tutma çalışıyor. Sapma büyük ihtimalle aracın başlangıçta elle hizalanma açısından geliyor.

Not: önceki yorgun-pil ölçümleri (58.5-65.5 cm) dağınıktı, pil/hizalama etkisi.
