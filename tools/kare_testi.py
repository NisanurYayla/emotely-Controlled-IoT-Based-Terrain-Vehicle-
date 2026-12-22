"""Otomatik kare testi: araç 4 kenarı ve 3 (+1) dönüşü kendisi yapar, konum akışı kaydedilir,
sonda cetvel ölçümünü sorar ve harita hatasını hesaplar.

Hazırlık: araç başlangıç işaretinde düz, broker açık, araç bağlı.
Çalıştır:   python tools\\kare_testi.py --tur 1
Seçenekler: --kalibre      (başta kalibre gönderir; araç sabitken)
            --kenar 60     (kenar uzunluğu, cm)
            --engelkapa    (yalnızca güncel kartta: engel kontrolünü kapatır)
Çıktı: results/kare_t<tur>.csv (zaman akışı), results/kare_testleri.csv (özet satırı)
"""
import argparse, csv, math, os, time
import paho.mqtt.client as mqtt

ap = argparse.ArgumentParser()
ap.add_argument("--tur", type=int, required=True)
ap.add_argument("--kenar", type=float, default=60.0)
ap.add_argument("--hiz", type=float, default=21.0)
ap.add_argument("--L", type=float, default=11.0, help="tahrik aksı ortasından işaretlenen ön uca mesafe (cm)")
ap.add_argument("--kalibre", action="store_true")
ap.add_argument("--engelkapa", action="store_true")
ap.add_argument("--host", default="localhost")
ap.add_argument("--port", type=int, default=1884)
a = ap.parse_args()

durum, konum = "?", (0.0, 0.0, 0.0)
engel_goruldu = False
akis = []
t0 = time.time()

def on_msg(c, u, m):
    global durum, konum, engel_goruldu
    s = m.payload.decode()
    if m.topic == "o20/durum":
        durum = s
        if "engel" in s: engel_goruldu = True
    elif m.topic == "o20/konum":
        try:
            x, y, yaw = [float(v) for v in s.split(",")]
            konum = (x, y, yaw)
            akis.append((round(time.time() - t0, 2), x, y, yaw, durum))
        except ValueError:
            pass

try:
    c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    c = mqtt.Client()
c.on_message = on_msg
c.connect(a.host, a.port)
c.subscribe([("o20/konum", 0), ("o20/durum", 0)])
c.loop_start()
time.sleep(1.5)
if durum == "?":
    raise SystemExit("Araçtan veri gelmiyor (durum yok). Araç bağlı mı?")

def gonder(k): c.publish("o20/komut", k)

def bekle_basla(harf, zaman=3.0):
    b = time.time()
    while time.time() - b < zaman:
        if durum.startswith(harf): return True
        time.sleep(0.05)
    return False

def bekle_dur(zaman=14.0):
    b = time.time(); ardisik = 0
    while time.time() - b < zaman:
        ardisik = ardisik + 1 if durum == "s" else 0
        if ardisik >= 10: return True      # ~1 sn boyunca 's'
        time.sleep(0.1)
    return False

if a.kalibre:
    print("Kalibre ediliyor (araç kıpırdamasın)..."); gonder("kalibre"); time.sleep(6)
if a.engelkapa:
    gonder("engelkapa"); time.sleep(0.5)
gonder("sifir"); time.sleep(1.0)
print(f"Başladı: kenar {a.kenar:.0f} cm, süre {int(a.kenar / a.hiz * 1000)} ms")

ms = int(a.kenar / a.hiz * 1000)
for k in range(1, 5):
    x0, y0, _ = konum
    engel_goruldu = False
    gonder(f"ileri:{ms}")
    bekle_basla("f")
    bekle_dur(14.0)
    engelli = engel_goruldu
    time.sleep(0.5)
    x1, y1, yw = konum
    d = math.hypot(x1 - x0, y1 - y0)
    print(f"Kenar {k}: {d:.1f} cm  (x={x1:.1f}, y={y1:.1f}, yaw={yw:.1f})")
    if engelli or d < 0.8 * a.kenar:
        gonder("dur")
        raise SystemExit("Araç kenarı tamamlamadan durdu (engel kontrolü?). Testi iptal ettim, "
                         "aracı başlangıca koyup tekrar çalıştır.")
    if k < 4:
        gonder("don:90")
        bekle_basla("t"); bekle_dur()
        time.sleep(0.3)
        print(f"  dönüş sonrası yaw = {konum[2]:.1f}")
c.loop_stop()

x, y, yaw = konum
kapanma_harita = math.hypot(x, y)
print(f"\nHarita bitişi: x={x:.1f}, y={y:.1f}, yaw={yaw:.1f}  (başlangıca {kapanma_harita:.1f} cm)")

os.makedirs("results", exist_ok=True)
with open(f"results/kare_t{a.tur}.csv", "w", newline="", encoding="utf-8") as f:
    w = csv.writer(f); w.writerow(["sn", "x", "y", "yaw", "durum"]); w.writerows(akis)

print("\nŞimdi cetvelle ölç (aracın başladığı yöne göre, işaretin ortasından ortasına):")
geride = float(input("  Kaç cm GERİDE? (ileride ise eksi yaz): ").replace(",", "."))
sagda = float(input("  Kaç cm SAĞDA?  (solda ise eksi yaz):   ").replace(",", "."))
gx, gy = -geride, -sagda                     # +y = sol
hata = math.hypot(x - gx, y - gy)
yol = 4 * a.kenar
kapanma_gercek = math.hypot(gx, gy)
print(f"\nGerçek bitiş: x={gx:.1f}, y={gy:.1f}  (başlangıca {kapanma_gercek:.1f} cm)")
print(f"HARİTA HATASI: {hata:.1f} cm  (yolun %{100*hata/yol:.1f}'i)")
psi = math.radians(yaw)                       # ön uç, aks ortasından L kadar önde
tx, ty = x + a.L * (math.cos(psi) - 1), y + a.L * math.sin(psi)
hata_L = math.hypot(tx - gx, ty - gy)
print(f"ÖN UÇ DÜZELTMELİ HATA (L={a.L:.0f} cm): {hata_L:.1f} cm  (yolun %{100*hata_L/yol:.1f}'i)")
yeni = not os.path.exists("results/kare_testleri.csv")
with open("results/kare_testleri.csv", "a", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    if yeni: w.writerow(["tur", "harita_x", "harita_y", "harita_yaw", "gercek_x", "gercek_y",
                         "harita_hatasi_cm", "yol_cm", "hata_yuzde", "kapanma_gercek_cm"])
    w.writerow([a.tur, x, y, yaw, gx, gy, round(hata, 1), yol, round(100*hata/yol, 1), round(kapanma_gercek, 1)])
with open("results/kare_testleri_L.csv", "a", newline="", encoding="utf-8") as f:
    w = csv.writer(f)
    if os.path.getsize("results/kare_testleri_L.csv") == 0 if os.path.exists("results/kare_testleri_L.csv") else True:
        w.writerow(["tur", "L_cm", "hata_L_cm", "hata_L_yuzde"])
    w.writerow([a.tur, a.L, round(hata_L, 1), round(100*hata_L/yol, 1)])
