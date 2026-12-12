# Bağlantı şeması (ESP32 38 pin DevKit)

## Pin tablosu

| Parça | Parça pini | ESP32 / bağlantı |
|---|---|---|
| L298N | ENA + ENB (köprülü) | GPIO32 |
| L298N | IN1 | GPIO25 |
| L298N | IN2 | GPIO26 |
| L298N | IN3 | GPIO27 |
| L298N | IN4 | GPIO33 |
| MPU6050 | SDA | GPIO13 (`Wire.begin(13, 14)`) |
| MPU6050 | SCL | GPIO14 |
| HC-SR04 | Trig | GPIO12 |
| HC-SR04 | Echo | GPIO34, bölücü üzerinden |
| HC-SR04 | Vcc | 5V |
| Ortak GND | ESP32, MPU6050, HC-SR04, L298N, pil | L298N ortadaki GND vidası |

## Echo gerilim bölücü

Echo 5V verir, ESP32 pinleri 3.3V'a dayanır.

    Echo --[1k]--+--[1k]--[1k]-- GND
                 |
               GPIO34     (~3.3V)

## Güç

- Motorlar: 4xAA (6V) -> L298N 12V vidası. 5V vidası çıkıştır, oraya pil bağlanmaz.
- ESP32: şimdilik USB, ileride powerbank.

## Notlar

- GPIO12 açılışta düşük olmalı (strapping pini). Trig pini sensörde yukarı çekilmediği için sorun çıkmıyor.
- Kartın üst sırasında "D2, D3, CMD" yazan pinler flash pinleridir (GPIO9-11), kullanılmaz. Gerçek GPIO2 alt sırada.
- Önce ortak GND, sonra güç bağla. Kablo değiştirirken USB ve pili çıkar.
