"""Teşhis: canlı IMU penceresinin az std değerini, eğitim verisindeki zeminlerle karşılaştırır.
Çalıştır (broker açık, araç bağlı):  python tools\\teshis_zemin.py
Sonra aracı HALIDA en az 8 sn düz ileri sür. 12 sn sonra kendi kapanır. Araca komut göndermez."""
import sys, os, time, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import paho.mqtt.client as mqtt
import egit_rf as E

X, y, g, _ = E.yukle()
AZ_STD_IDX = 2 * 10 + 1          # az kanalı (3. kanal) öznitelik bloğu: 10 öznitelik/kanal, 2. = std
print("Eğitimde kanal ORTALAMALARI (medyan) ax ay az gx gy gz:")
for s_ in sorted(set(y)):
    print(f"  {s_:10s}", [int(np.median(X[y == s_][:, c * 10])) for c in range(6)])
print("Eğitimde az std (medyan [min-maks]):")
for s in sorted(set(y)):
    a = X[y == s][:, AZ_STD_IDX]
    print(f"  {s:10s} az std {np.median(a):7.0f} [{a.min():.0f}-{a.max():.0f}]")

tampon = collections.deque(maxlen=E.PENCERE); f_sayac = 0; sonuc = []; ort = []
def mesaj(c, u, m):
    global f_sayac
    for s in m.payload.decode().split(";"):
        p = s.split(",")
        if len(p) != 8: continue
        if p[1] != "f":
            tampon.clear(); f_sayac = 0; continue
        f_sayac += 1
        if f_sayac <= E.ATLA_BAS: continue
        tampon.append([int(v) for v in p[2:]])
        if len(tampon) == E.PENCERE and f_sayac % 25 == 0:
            w = np.array(tampon)
            sonuc.append(w[:, 2].std()); ort.append(w.mean(axis=0))
            print(f"canlı pencere: az std {w[:,2].std():.0f}, gz std {w[:,5].std():.0f}")
try: c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError: c = mqtt.Client()
c.on_message = mesaj; c.connect("localhost", 1884); c.subscribe("o20/imu"); c.loop_start()
print("Dinleniyor 12 sn... aracı halıda düz ileri sür (araç kayıt akışı açık olmalı).")
time.sleep(12); c.loop_stop()
if ort: print("Canlı kanal ortalamaları (medyan) ax ay az gx gy gz:", [int(v) for v in np.median(np.array(ort), axis=0)])
print("Canlı az std medyanı:", f"{np.median(sonuc):.0f}" if sonuc else "pencere yok")
