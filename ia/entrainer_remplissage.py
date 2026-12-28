# entrainer_remplissage.py : IDEE 2 - taux de remplissage prevu d'un vol (reservations confirmees / places)
import json
import joblib
import numpy as np
import pandas as pd
from sklearn.ensemble import GradientBoostingRegressor, RandomForestRegressor
from sklearn.linear_model import Ridge
from sklearn.metrics import mean_absolute_error, r2_score
from sklearn.model_selection import train_test_split
import outils_ia as oi

r, v = oi.charger()
r = r[r["_anomalie"] == 0]
conf = r[r["statut"] == "CONFIRMEE"].groupby("id_vol").size()
v = v.copy()
v["taux"] = v["id"].map(conf).fillna(0) / v["capacite"]


def caracteristiques(v):
    X = pd.DataFrame({"prix": v["prix"], "escales": v["escales"], "duree_h": v["duree_h"],
                      "mois": v["date_depart"].dt.month, "jour": v["date_depart"].dt.weekday,
                      "heure": v["date_depart"].dt.hour,
                      "week_end": (v["date_depart"].dt.weekday >= 4).astype(int),
                      "ete_fetes": v["date_depart"].dt.month.isin([6, 7, 8, 12]).astype(int)})
    for ville in VILLES:
        X["vers_" + ville] = (v["arrivee"] == ville).astype(int)
    return X


VILLES = sorted(v["arrivee"].unique())
X = caracteristiques(v)
y = v["taux"].values
Xa, Xt, ya, yt = train_test_split(X, y, test_size=0.25, random_state=3)
print("vols pour apprendre :", len(ya), "| vols pour tester :", len(yt))
print("erreur si on predit toujours la moyenne : %.3f\n" % mean_absolute_error(yt, np.full(len(yt), ya.mean())))

modeles = {"Regression lineaire (Ridge)": Ridge(alpha=1.0),
           "Foret aleatoire": RandomForestRegressor(n_estimators=150, max_depth=8, random_state=1),
           "Gradient boosting": GradientBoostingRegressor(n_estimators=150, max_depth=3, random_state=1)}
meilleur, mae_min = None, 9.0
for nom, m in modeles.items():
    m.fit(Xa, ya)
    p = m.predict(Xt)
    mae = mean_absolute_error(yt, p)
    print("%-28s erreur moyenne %.3f (soit %.1f points de %%) | R2 %.3f" % (nom, mae, 100 * mae, r2_score(yt, p)))
    if mae < mae_min: meilleur, mae_min, nom_m = m, mae, nom

print("\nmeilleur modele :", nom_m)
rf = modeles["Foret aleatoire"]
imp = sorted(zip(rf.feature_importances_, X.columns), reverse=True)[:6]
print("Ce qui compte le plus pour la prevision (foret aleatoire) :")
for w, n in imp: print("  %.2f  %s" % (w, n))

joblib.dump(meilleur, oi.MODELES + "/remplissage.joblib")
json.dump({"colonnes": list(X.columns), "villes": VILLES, "modele": nom_m, "mae": mae_min},
          open(oi.MODELES + "/remplissage_meta.json", "w"), indent=1)
print("\nmodele enregistre dans", oi.MODELES)
