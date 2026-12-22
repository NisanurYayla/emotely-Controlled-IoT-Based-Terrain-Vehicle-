"""Klasik modelleri aynı özniteliklerle karşılaştırır (tur-bazlı GroupKFold)."""
import numpy as np, warnings
warnings.filterwarnings("ignore")
import egit_rf as E
from sklearn.ensemble import RandomForestClassifier, ExtraTreesClassifier, HistGradientBoostingClassifier
from sklearn.svm import SVC
from sklearn.neighbors import KNeighborsClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.model_selection import GroupKFold, cross_val_predict
from sklearn.metrics import accuracy_score, f1_score, confusion_matrix

def calis(pencere, adim):
    E.PENCERE, E.ADIM = pencere, adim
    return E.yukle()

modeller = {
 "RandomForest": RandomForestClassifier(300, random_state=0, n_jobs=-1),
 "ExtraTrees": ExtraTreesClassifier(300, random_state=0, n_jobs=-1),
 "HistGradBoost": HistGradientBoostingClassifier(random_state=0),
 "SVM(RBF)": make_pipeline(StandardScaler(), SVC(C=10)),
 "kNN(5)": make_pipeline(StandardScaler(), KNeighborsClassifier(5)),
 "LogReg": make_pipeline(StandardScaler(), LogisticRegression(max_iter=3000)),
 "MLP": make_pipeline(StandardScaler(), MLPClassifier((64, 32), max_iter=2000, random_state=0)),
}
for pen, adim in [(100, 50), (50, 25), (200, 50)]:
    X, y, g, _ = calis(pen, adim)
    print(f"\n== pencere {pen} ornek ({pen/100:.1f} sn), {len(y)} pencere ==")
    for ad, m in modeller.items():
        p = cross_val_predict(m, X, y, groups=g, cv=GroupKFold(5))
        sert = np.isin(y, ["parke", "fayans"])
        # 3 sınıf: parke+fayans birleşik
        y3 = np.where(sert, "sert", y); p3 = np.where(np.isin(p, ["parke", "fayans"]), "sert", p)
        print(f"{ad:14s} 4 sinif acc={accuracy_score(y,p):.3f} F1={f1_score(y,p,average='macro'):.3f} | 3 sinif acc={accuracy_score(y3,p3):.3f}")
