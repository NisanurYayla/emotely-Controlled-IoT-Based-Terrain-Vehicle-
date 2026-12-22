"""Zemin sınıflandırma: küçük 1D-CNN (ham IMU penceresi), tur-bazlı 5 katlı çapraz doğrulama.

Gereksinim:  pip install torch scikit-learn numpy
Çalıştır (proje klasöründen):  python tools\\egit_cnn.py
Çıktı: results/zemin_cnn.md  (+ results/zemin_cnn.pt: tüm veriyle eğitilmiş model)
"""
import glob, os, csv
import numpy as np
import torch, torch.nn as nn
from sklearn.model_selection import GroupKFold
from sklearn.metrics import confusion_matrix, accuracy_score, f1_score

PENCERE, ADIM = 100, 25
ATLA_BAS, ATLA_SON = 40, 20
DURAN_ESIK = 150
KANAL = ["ax", "ay", "az", "gx", "gy", "gz"]
EPOK, LR = 40, 1e-3
torch.manual_seed(0); np.random.seed(0)

def yukle():
    X, y, g = [], [], []
    for yol in sorted(glob.glob("data/ham/*_t*.csv")):
        ad = os.path.basename(yol)[:-4]
        etiket, _ = ad.rsplit("_t", 1)
        satir = list(csv.DictReader(open(yol, encoding="utf-8")))
        v = np.array([[int(r[k]) for k in KANAL] for r in satir if r["komut"] == "f"], dtype=np.float32)
        if len(v) < ATLA_BAS + ATLA_SON + PENCERE: continue
        v = v[ATLA_BAS:-ATLA_SON]
        for i in range(0, len(v) - PENCERE + 1, ADIM):
            w = v[i:i + PENCERE]
            if w[:, 2].std() < DURAN_ESIK: continue
            X.append(w - w.mean(0)); y.append(etiket); g.append(ad)   # DC bileşeni çıkar
    return np.array(X), np.array(y), np.array(g)

class Ag(nn.Module):
    def __init__(self, n):
        super().__init__()
        self.f = nn.Sequential(
            nn.Conv1d(6, 16, 7, padding=3), nn.BatchNorm1d(16), nn.ReLU(), nn.MaxPool1d(2),
            nn.Conv1d(16, 32, 5, padding=2), nn.BatchNorm1d(32), nn.ReLU(), nn.MaxPool1d(2),
            nn.Conv1d(32, 64, 3, padding=1), nn.BatchNorm1d(64), nn.ReLU(),
            nn.AdaptiveAvgPool1d(1), nn.Flatten(), nn.Dropout(0.3), nn.Linear(64, n))
    def forward(self, x): return self.f(x)

def egit(Xtr, ytr, n):
    m = Ag(n); opt = torch.optim.Adam(m.parameters(), lr=LR, weight_decay=1e-4)
    Xt = torch.tensor(Xtr).permute(0, 2, 1); yt = torch.tensor(ytr)
    for _ in range(EPOK):
        m.train(); perm = torch.randperm(len(Xt))
        for i in range(0, len(Xt), 32):
            b = perm[i:i + 32]
            opt.zero_grad(); nn.functional.cross_entropy(m(Xt[b]), yt[b]).backward(); opt.step()
    return m

def tahmin(m, X):
    m.eval()
    with torch.no_grad(): return m(torch.tensor(X).permute(0, 2, 1)).argmax(1).numpy()

if __name__ == "__main__":
    X, y, g = yukle()
    siniflar = sorted(set(y)); idx = {s: i for i, s in enumerate(siniflar)}
    yi = np.array([idx[s] for s in y])
    std = X.reshape(-1, 6).std(0) + 1e-6; X = X / std                 # kanal ölçekleme
    print("pencere:", len(y), {s: int((y == s).sum()) for s in siniflar})
    p = np.zeros_like(yi)
    for k, (tr, te) in enumerate(GroupKFold(5).split(X, yi, g)):
        m = egit(X[tr], yi[tr], len(siniflar)); p[te] = tahmin(m, X[te])
        print(f"kat {k+1}: dogruluk {accuracy_score(yi[te], p[te]):.3f}")
    acc = accuracy_score(yi, p); f1 = f1_score(yi, p, average="macro")
    cm = confusion_matrix(yi, p)
    print(f"\nDogruluk {acc:.3f}  Makro F1 {f1:.3f}"); print(siniflar); print(cm)
    os.makedirs("results", exist_ok=True)
    with open("results/zemin_cnn.md", "w", encoding="utf-8") as f:
        f.write("# Zemin sınıflandırma: 1D-CNN\n\n")
        f.write(f"- {len(y)} pencere ({PENCERE} örnek, adım {ADIM}), tur-bazlı 5 katlı GroupKFold\n")
        f.write(f"- Doğruluk: {acc:.3f}, makro F1: {f1:.3f}\n\n| | " + " | ".join(siniflar) + " |\n|" + "---|" * (len(siniflar) + 1) + "\n")
        for s, satir in zip(siniflar, cm): f.write(f"| {s} | " + " | ".join(map(str, satir)) + " |\n")
    m = egit(X, yi, len(siniflar))
    torch.save({"durum": m.state_dict(), "siniflar": siniflar, "olcek": std}, "results/zemin_cnn.pt")
