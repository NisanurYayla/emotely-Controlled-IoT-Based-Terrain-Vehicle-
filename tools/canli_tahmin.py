"""Canlı zemin tahmini: araçtan akan IMU verisini dinler, SVM ile zemini tahmin eder,
sonucu o20/zemin konusuna yayınlar (web sayfasında "Zemin (ML)" satırı).

Çalıştır (proje klasöründen, broker açık, araç bağlı):  python tools\\canli_tahmin.py
Parke ve fayansı ayrı tahmin etmek için:  python tools\\canli_tahmin.py --4sinif
Durdurmak için Ctrl+C (kayit:0 gönderir).
Not: eğitimde 4 sınıf vardı; burada parke+fayans "sert zemin" olarak birleştirilir.
"""
import sys, os, time, collections
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import paho.mqtt.client as mqtt
from sklearn.svm import SVC
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
import egit_rf as E

AD = {"sert": "sert zemin (parke/fayans)", "hali_ince": "ince halı", "hali_kalin": "kalın halı",
      "parke": "parke", "fayans": "fayans"}
AYRI = "--4sinif" in sys.argv     # parke ve fayansı ayrı sınıf yap (daha az doğru)
HOST, PORT = "localhost", 1884

# ---- eğit (tüm veriyle, 3 sınıf) ----
X, y, g, _ = E.yukle()
# duruş eğimine bağlı özellikleri at: her kanalın ortalama, min, maks değeri (10'luk bloklarda 0,3,4)
KEEP = [i for i in range(len(X[0])) if i % 10 not in (0, 3, 4)]
X = np.array(X)[:, KEEP]
if not AYRI:
    y = np.where(np.isin(y, ["parke", "fayans"]), "sert", y)
model = make_pipeline(StandardScaler(), SVC(C=10)).fit(X, y)
print("Model eğitildi:", len(y), "pencere,", sorted(set(y)))

tampon = collections.deque(maxlen=E.PENCERE)
oy = collections.deque(maxlen=3)          # son 3 tahmin üzerinden çoğunluk
f_sayac = 0
son = ""

def mesaj(c, u, m):
    global f_sayac, son
    for s in m.payload.decode().split(";"):
        p = s.split(",")
        if len(p) != 8: continue
        if p[1] != "f":                    # sadece ileri giderken tahmin et
            tampon.clear(); f_sayac = 0; continue
        f_sayac += 1
        if f_sayac <= E.ATLA_BAS: continue # kalkış geçişini atla (eğitimdeki gibi)
        tampon.append([int(v) for v in p[2:]])
        if len(tampon) == E.PENCERE and f_sayac % 25 == 0:
            w = np.array(tampon)
            if w[:, 2].std() < E.DURAN_ESIK:
                continue                   # fiilen duran araç
            oy.append(model.predict([np.array(E.oznitelik(w))[KEEP]])[0])
            sonuc = AD[max(set(oy), key=list(oy).count)]
            if sonuc != son:
                print(time.strftime("%H:%M:%S"), "->", sonuc)
                son = sonuc
            c.publish("o20/zemin", sonuc)

try:
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    c = mqtt.Client()
c.on_message = mesaj
c.connect(HOST, PORT)
c.subscribe("o20/imu")
c.publish("o20/komut", "kayit:1")
print("Dinleniyor. Araci surunce zemin tahmini web sayfasina yazilir. Durdurmak icin Ctrl+C.")
try:
    c.loop_forever()
except KeyboardInterrupt:
    c.publish("o20/komut", "kayit:0"); time.sleep(0.3)
    print("Kapatildi.")
