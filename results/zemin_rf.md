# Zemin sınıflandırma: Random Forest

- Pencere: 100 örnek (~1 sn), adım 50; 270 pencere, 41 tur
- Doğrulama: tur-bazlı 5 katlı GroupKFold (aynı tur hem eğitimde hem testte olmaz)
- Doğruluk: 0.833, makro F1: 0.828

Karışıklık matrisi (satır: gerçek, sütun: tahmin)

| | fayans | hali_ince | hali_kalin | parke |
|---|---|---|---|---|
| fayans | 44 | 1 | 2 | 20 |
| hali_ince | 0 | 69 | 0 | 0 |
| hali_kalin | 0 | 0 | 69 | 0 |
| parke | 22 | 0 | 0 | 43 |
