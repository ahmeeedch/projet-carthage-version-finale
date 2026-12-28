# entrainer_annulation.py : IDEE 1 - probabilite qu'une reservation soit annulee
import json
import joblib
import numpy as np
from sklearn.ensemble import GradientBoostingClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import accuracy_score, confusion_matrix, precision_score, recall_score, roc_auc_score
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
import outils_ia as oi

r, v = oi.charger()
d = oi.table_reservations(r, v)
d = d[d["_anomalie"] == 0]                       # on nettoie les anomalies avant d'entrainer
X = d[oi.FEATURES_ANNULATION].values.astype(float)
y = d["annule"].values
coupure = int(len(d) * 0.8)                      # 80 % les plus anciennes pour apprendre, 20 % recentes pour tester
Xa, Xt, ya, yt = X[:coupure], X[coupure:], y[:coupure], y[coupure:]
print("apprentissage :", len(ya), "| test :", len(yt), "| annulations dans le test : %.1f %%" % (100 * yt.mean()))
print("reference (toujours dire 'confirmee') : precision %.3f\n" % (1 - yt.mean()))

modeles = {
    "Regression logistique": make_pipeline(StandardScaler(), LogisticRegression(C=1.0, max_iter=1000)),
    "Reseau de neurones (MLP)": make_pipeline(StandardScaler(), MLPClassifier(hidden_layer_sizes=(16, 8), max_iter=400, random_state=1)),
    "Gradient boosting": GradientBoostingClassifier(n_estimators=150, max_depth=3, random_state=1),
}
resultats = {}
for nom, m in modeles.items():
    m.fit(Xa, ya)
    p = m.predict_proba(Xt)[:, 1]
    pred = (p >= 0.35).astype(int)
    resultats[nom] = roc_auc_score(yt, p)
    print("%-26s AUC %.3f | precision %.3f | rappel %.3f | exactitude %.3f" % (
        nom, resultats[nom], precision_score(yt, pred), recall_score(yt, pred), accuracy_score(yt, pred)))
    print("   matrice de confusion (lignes : reel, colonnes : predit)\n  ", confusion_matrix(yt, pred).tolist())

lr = modeles["Regression logistique"]
noms = oi.FEATURES_ANNULATION
coefs = lr.named_steps["logisticregression"].coef_[0]
print("\nFacteurs qui AUGMENTENT le risque (regression logistique) :")
for i in np.argsort(-coefs)[:5]: print("  +%.2f  %s" % (coefs[i], noms[i]))
print("Facteurs qui le DIMINUENT :")
for i in np.argsort(coefs)[:4]: print("  %.2f  %s" % (coefs[i], noms[i]))

# sauvegardes : modele Python + fichier texte lisible par le programme C
joblib.dump(modeles["Gradient boosting"], oi.MODELES + "/annulation_gb.joblib")
joblib.dump(lr, oi.MODELES + "/annulation_lr.joblib")
sc = lr.named_steps["standardscaler"]
with open(oi.MODELES + "/annulation.txt", "w") as f:
    f.write("intercept %.8f\n" % lr.named_steps["logisticregression"].intercept_[0])
    for i, n in enumerate(noms): f.write("%s %.8f %.8f %.8f\n" % (n, sc.mean_[i], sc.scale_[i], coefs[i]))
json.dump({"features": noms, "auc": resultats}, open(oi.MODELES + "/annulation_meta.json", "w"), indent=1)
print("\nmodeles enregistres dans", oi.MODELES)
