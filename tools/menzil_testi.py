"""Menzil: araç sabit dururken laptop sürekli komut yollar; araçtan gelen RSSI ve komut yanıtı kaydedilir.
Aracı (ya da laptopu) kademeli uzaklaştırırken çalıştır, her mesafeyi `--etiket` ile adlandır.

Çalıştır:  python tools\\menzil_testi.py --etiket 5m --sure 15
Çıktı: results/menzil.csv'ye bir satır eklenir (etiket, ort RSSI, min RSSI, komut yanıt oranı).
"""
import argparse, csv, os, statistics as st, time
import paho.mqtt.client as mqtt

ap = argparse.ArgumentParser()
ap.add_argument("--etiket", required=True, help="örn. 5m")
ap.add_argument("--sure", type=float, default=15.0)
ap.add_argument("--host", default="localhost")
ap.add_argument("--port", type=int, default=1884)
a = ap.parse_args()

rssi, ack, gonderilen = [], 0, 0
def on_msg(c, u, m):
    global ack
    if m.topic == "o20/rssi":
        try: rssi.append(int(m.payload.decode()))
        except ValueError: pass
    elif m.topic == "o20/ack": ack += 1

try:
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    c = mqtt.Client()
c.on_message = on_msg
c.connect(a.host, a.port); c.subscribe([("o20/rssi", 0), ("o20/ack", 0)]); c.loop_start()
b = time.time()
while time.time() - b < a.sure:
    c.publish("o20/komut", "dur"); gonderilen += 1; time.sleep(0.2)
time.sleep(1.0); c.loop_stop()

oran = 100 * ack / gonderilen if gonderilen else 0
ort = st.mean(rssi) if rssi else float("nan"); mn = min(rssi) if rssi else float("nan")
print(f"{a.etiket}: RSSI ort {ort:.0f} dBm, min {mn:.0f} dBm, komut yanıt oranı %{oran:.0f} ({ack}/{gonderilen})")
os.makedirs("results", exist_ok=True)
yeni = not os.path.exists("results/menzil.csv")
with open("results/menzil.csv", "a", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    if yeni: w.writerow(["etiket", "ort_rssi_dbm", "min_rssi_dbm", "yanit_orani_yuzde", "gonderilen"])
    w.writerow([a.etiket, round(ort, 1), mn, round(oran, 1), gonderilen])
