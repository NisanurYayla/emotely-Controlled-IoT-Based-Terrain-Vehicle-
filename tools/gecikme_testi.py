"""Kontrol gecikmesi: laptop komut yollar, araç o20/ack ile geri yanıtlar, gidiş-dönüş süresi ölçülür.

Çalıştır (proje klasöründen, araç bağlı, güncel kart kodu yüklü):  python tools\\gecikme_testi.py
Seçenek: --adet 200  --aralik 0.2
Not: Gönderilen komut zararsız `dur`. Tek yön gecikme ~ gidiş-dönüş / 2 (+ motorun dönmesi için birkaç ms).
Çıktı: results/gecikme.csv (her ölçüm), özet ekrana ve results/gecikme_ozet.md dosyasına yazılır.
"""
import argparse, csv, os, statistics as st, time
import paho.mqtt.client as mqtt

ap = argparse.ArgumentParser()
ap.add_argument("--adet", type=int, default=100)
ap.add_argument("--aralik", type=float, default=0.2)
ap.add_argument("--host", default="localhost")
ap.add_argument("--port", type=int, default=1884)
a = ap.parse_args()

bekleyen, sonuc = {}, []

def on_msg(c, u, m):
    t = time.perf_counter()
    k = m.payload.decode()
    if k in bekleyen:
        sonuc.append((k, (t - bekleyen.pop(k)) * 1000))

try:
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    c = mqtt.Client()
c.on_message = on_msg
c.connect(a.host, a.port); c.subscribe("o20/ack"); c.loop_start(); time.sleep(0.5)

for i in range(a.adet):
    k = "dur"                          # ack içeriği komutun kendisi; ardışık göndermede karışmasın diye ölçümleri sırayla yap
    bekleyen[k] = time.perf_counter()
    c.publish("o20/komut", k)
    b = time.time()
    while k in bekleyen and time.time() - b < 1.0: time.sleep(0.001)
    if k in bekleyen: bekleyen.pop(k)            # kayıp
    time.sleep(a.aralik)
c.loop_stop()

ms = [r[1] for r in sonuc]
kayip = a.adet - len(ms)
os.makedirs("results", exist_ok=True)
with open("results/gecikme.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f); w.writerow(["no", "rtt_ms"]); w.writerows((i + 1, round(v, 1)) for i, v in enumerate(ms))
if ms:
    ms.sort()
    ozet = (f"Gönderilen {a.adet}, yanıt {len(ms)}, kayıp {kayip} (%{100*kayip/a.adet:.1f})\n"
            f"Gidiş-dönüş (ms): ortalama {st.mean(ms):.1f}, medyan {st.median(ms):.1f}, "
            f"%95 {ms[int(0.95*(len(ms)-1))]:.1f}, en küçük {ms[0]:.1f}, en büyük {ms[-1]:.1f}\n"
            f"Tek yön tahmini (RTT/2): ortalama {st.mean(ms)/2:.1f} ms")
else:
    ozet = "Hiç yanıt gelmedi: araç güncel kodla mı çalışıyor?"
print(ozet)
open("results/gecikme_ozet.md", "w", encoding="utf-8").write("# Kontrol gecikmesi\n\n" + ozet.replace("\n", "\n\n") + "\n")
