"""Zemin sınıflandırma için etiketli IMU verisi kaydeder.

Kullanım (araç başlangıç çizgisinde, kalibre+sifir yapılmış olmalı):
    python tools/veri_kaydet.py parke --tur 1
    python tools/veri_kaydet.py fayans --tur 1 --sure 5

Betik: kayit:1 -> ileri:<sure> -> veriyi topla -> kayit:0 -> CSV yaz.
Çıktı: data/ham/<etiket>_t<tur>.csv  (ms, komut, ax, ay, az, gx, gy, gz)
"""
import argparse, os, time
import paho.mqtt.client as mqtt

ap = argparse.ArgumentParser()
ap.add_argument("etiket", help="zemin: parke / fayans / hali / saçaklı ...")
ap.add_argument("--tur", type=int, required=True, help="tur numarası")
ap.add_argument("--sure", type=float, default=5.0, help="sürüş süresi (sn)")
ap.add_argument("--host", default="localhost")
ap.add_argument("--port", type=int, default=1884)
a = ap.parse_args()

satirlar = []

def on_message(c, u, m):
    for s in m.payload.decode().split(";"):
        if s:
            satirlar.append(s)

try:
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    c = mqtt.Client()
c.on_message = on_message
c.connect(a.host, a.port)
c.subscribe("o20/imu")
c.loop_start()

c.publish("o20/komut", "sifir"); time.sleep(0.3)
c.publish("o20/komut", "kayit:1"); time.sleep(0.7)   # duran araçtan başla
c.publish("o20/komut", f"ileri:{int(a.sure*1000)}")
time.sleep(a.sure + 0.7)                             # durduktan sonra da biraz kayıt
c.publish("o20/komut", "kayit:0"); time.sleep(0.5)
c.loop_stop()

os.makedirs("data/ham", exist_ok=True)
yol = f"data/ham/{a.etiket}_t{a.tur}.csv"
with open(yol, "w", encoding="utf-8") as f:
    f.write("ms,komut,ax,ay,az,gx,gy,gz\n")
    f.write("\n".join(satirlar) + "\n")
print(f"{len(satirlar)} örnek -> {yol}  (beklenen ~{int((a.sure+0.7)*100)})")
