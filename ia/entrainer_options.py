# entrainer_options.py : IDEE 3 - recommander des options (repas, bagages) selon le profil du passager
import json
import joblib
from sklearn.ensemble import GradientBoostingClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import roc_auc_score
from sklearn.neighbors import KNeighborsClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
import outils_ia as oi

r, v = oi.charger()
d = oi.table_reservations(r, v)
d = d[d["_anomalie"] == 0].merge(v[["id", "prix"]].rename(columns={"id": "id_vol", "prix": "prix_vol"}), on="id_vol")
d = d.sort_values(["date_reservation", "id"]).reset_index(drop=True)
FEAT = ["coef_classe", "duree_h", "escales", "prix_vol", "pmr", "nb_avant", "taux_repas_passe", "bag_moy_passe"]
X = d[FEAT].values.astype(float)
coupure = int(len(d) * 0.8)
Xa, Xt = X[:coupure], X[coupure:]
print("apprentissage :", coupure, "| test :", len(d) - coupure)

print("\n--- Le passager va-t-il prendre le REPAS ? (reference : toujours 'oui' ou 'non' = %.0f %% de reussite)" %
      (100 * max(d["repas"].mean(), 1 - d["repas"].mean())))
ya, yt = d["repas"].values[:coupure], d["repas"].values[coupure:]
clf = {"Regression logistique": make_pipeline(StandardScaler(), LogisticRegression(max_iter=1000)),
       "k plus proches voisins (k=25)": make_pipeline(StandardScaler(), KNeighborsClassifier(n_neighbors=25)),
       "Gradient boosting": GradientBoostingClassifier(n_estimators=120, max_depth=3, random_state=1)}
for nom, m in clf.items():
    m.fit(Xa, ya)
    p = m.predict_proba(Xt)[:, 1]
    print("%-30s AUC %.3f | exactitude %.3f" % (nom, roc_auc_score(yt, p), ((p >= 0.5) == yt).mean()))

print("\n--- Le passager va-t-il prendre AU MOINS UN bagage supplementaire ? (reference : %.0f %% de reussite)" %
      (100 * max((d["bagages"] > 0).mean(), 1 - (d["bagages"] > 0).mean())))
ba, bt = (d["bagages"].values[:coupure] > 0).astype(int), (d["bagages"].values[coupure:] > 0).astype(int)
for nom, m in {"Regression logistique": make_pipeline(StandardScaler(), LogisticRegression(max_iter=1000)),
               "Gradient boosting": GradientBoostingClassifier(n_estimators=120, max_depth=3, random_state=1)}.items():
    m.fit(Xa, ba)
    p = m.predict_proba(Xt)[:, 1]
    print("%-30s AUC %.3f | exactitude %.3f" % (nom, roc_auc_score(bt, p), ((p >= 0.5) == bt).mean()))

joblib.dump(clf["Gradient boosting"].fit(X, d["repas"].values), oi.MODELES + "/option_repas.joblib")
joblib.dump(GradientBoostingClassifier(n_estimators=120, max_depth=3, random_state=1).fit(X, (d["bagages"].values > 0).astype(int)), oi.MODELES + "/option_bagages.joblib")
json.dump({"features": FEAT}, open(oi.MODELES + "/options_meta.json", "w"))
print("\nmodeles enregistres dans", oi.MODELES)
