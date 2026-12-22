"""Zemin sınıflandırma: pencereleme + öznitelik + Random Forest (tur-bazlı çapraz doğrulama).

Çalıştır:  python tools/egit_rf.py
Girdi: data/ham/<zemin>_t<n>.csv   Çıktı: results/zemin_rf.md
"""
import glob, os, re, csv
import numpy as np
from sklearn.ensemble import RandomForestClassifier
from sklearn.model_selection import GroupKFold
from sklearn.metrics import confusion_matrix, accuracy_score, f1_score

PENCERE, ADIM = 100, 50          # 1 sn pencere, %50 örtüşme (~100 Hz)
ATLA_BAS, ATLA_SON = 40, 20      # kalkış ve duruş geçişlerini at
DURAN_ESIK = 150                 # az std bunun altındaysa araç gerçekte durmuş
KANAL = ["ax", "ay", "az", "gx", "gy", "gz"]
BANTLAR = [(0.5, 5), (5, 15), (15, 30), (30, 50)]

def oznitelik(w):                # w: (PENCERE, 6)
    f = []
    for c in range(6):
        x = w[:, c].astype(float)
        d = x - x.mean()
        f += [x.mean(), d.std(), np.sqrt((d ** 2).mean()), x.min(), x.max(), np.ptp(x)]
        sp = np.abs(np.fft.rfft(d)) ** 2
        fr = np.fft.rfftfreq(len(d), d=0.01)
        top = sp.sum() + 1e-9
        f += [sp[(fr >= a) & (fr < b)].sum() / top for a, b in BANTLAR]
    return f

def yukle():
    X, y, g, dosya = [], [], [], 0
    for yol in sorted(glob.glob("data/ham/*_t*.csv")):
        ad = os.path.basename(yol)[:-4]
        etiket, tur = ad.rsplit("_t", 1)
        satir = [r for r in csv.DictReader(open(yol, encoding="utf-8"))]
        # sadece araç ileri giderken (f), engel (e) ve duruş (s) dışarıda
        v = np.array([[int(r[k]) for k in KANAL] for r in satir if r["komut"] == "f"])
        if len(v) < ATLA_BAS + ATLA_SON + PENCERE: continue
        v = v[ATLA_BAS:-ATLA_SON]
        for i in range(0, len(v) - PENCERE + 1, ADIM):
            w = v[i:i + PENCERE]
            if w[:, 2].std() < DURAN_ESIK: continue     # fiilen duran pencere
            X.append(oznitelik(w)); y.append(etiket); g.append(ad)
        dosya += 1
    return np.array(X), np.array(y), np.array(g), dosya

if __name__ == "__main__":
    X, y, g, dosya = yukle()
    siniflar = sorted(set(y))
    print("dosya:", dosya, " pencere:", len(y))
    for s in siniflar: print(f"  {s}: {(y == s).sum()} pencere, {len(set(g[y == s]))} tur")
    gkf = GroupKFold(n_splits=5)
    tahmin = np.empty_like(y)
    for tr, te in gkf.split(X, y, g):
        m = RandomForestClassifier(n_estimators=300, random_state=0, n_jobs=-1)
        m.fit(X[tr], y[tr]); tahmin[te] = m.predict(X[te])
    acc = accuracy_score(y, tahmin); f1 = f1_score(y, tahmin, average="macro")
    cm = confusion_matrix(y, tahmin, labels=siniflar)
    print(f"\nDogruluk: {acc:.3f}   Makro F1: {f1:.3f}")
    print(siniflar); print(cm)
    os.makedirs("results", exist_ok=True)
    with open("results/zemin_rf.md", "w", encoding="utf-8") as f:
        f.write("# Zemin sınıflandırma: Random Forest\n\n")
        f.write(f"- Pencere: {PENCERE} örnek (~1 sn), adım {ADIM}; {len(y)} pencere, {dosya} tur\n")
        f.write("- Doğrulama: tur-bazlı 5 katlı GroupKFold (aynı tur hem eğitimde hem testte olmaz)\n")
        f.write(f"- Doğruluk: {acc:.3f}, makro F1: {f1:.3f}\n\n")
        f.write("Karışıklık matrisi (satır: gerçek, sütun: tahmin)\n\n")
        f.write("| | " + " | ".join(siniflar) + " |\n|" + "---|" * (len(siniflar) + 1) + "\n")
        for s, satir in zip(siniflar, cm):
            f.write(f"| {s} | " + " | ".join(map(str, satir)) + " |\n")
