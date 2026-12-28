# entrainer_anomalies.py : IDEE 4 - reperer des reservations suspectes SANS qu'on dise au modele ce qui est suspect
import json
import joblib
import numpy as np
from sklearn.ensemble import IsolationForest
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
import outils_ia as oi

r, v = oi.charger()
d = oi.table_reservations(r, v).merge(v[["id", "prix"]].rename(columns={"id": "id_vol", "prix": "prix_vol"}), on="id_vol")
d = d.sort_values(["date_reservation", "id"]).reset_index(drop=True)
attendu = d["prix_vol"] * d["coef_classe"] + 25.0 * d["repas"] + 30.0 * d["bagages"]      # la regle de reservation.c
d["ecart_prix"] = (d["prix"] - attendu).abs() / attendu
d["minutes_meme_vol"] = d.groupby(["id_passager", "id_vol"])["date_reservation"].diff().dt.total_seconds().div(60).fillna(1e5).clip(upper=1e4)
d["minutes_depuis_prec"] = d.groupby("id_passager")["date_reservation"].diff().dt.total_seconds().div(60).fillna(1e5).clip(upper=1e4)
d["log_prec"] = np.log1p(d["minutes_depuis_prec"])          # echelle logarithmique : 1 min et 2 min sont tres differentes, 5000 et 6000 non
d["log_meme_vol"] = np.log1p(d["minutes_meme_vol"])
d["dernier_moment"] = (d["delai_jours"] < 1).astype(int) * d["bagages"]
FEAT = ["ecart_prix", "bagages", "dernier_moment", "log_meme_vol", "log_prec"]
X = d[FEAT].values.astype(float)

modele = make_pipeline(StandardScaler(), IsolationForest(n_estimators=200, contamination=0.03, random_state=1))
modele.fit(X)
ml = modele.predict(X) == -1                          # -1 = "bizarre" selon le modele
regles = ((d["ecart_prix"] > 0.10) | (d["minutes_depuis_prec"] <= 2)).values      # regles metier simples, en complement
vrai = d["_anomalie"].values == 1
for titre, suspect in [("modele seul (Isolation Forest)", ml), ("modele + regles metier", ml | regles)]:
    print("=== %s : %d alertes sur %d reservations" % (titre, suspect.sum(), len(d)))
    print("    precision %.2f (parmi les alertes, vraies anomalies) | rappel %.2f (anomalies retrouvees)" % (vrai[suspect].mean(), suspect[vrai].mean()))
    for t in ["doublon", "prix", "bagages", "rafale"]:
        m = (d["_type"] == t).values
        print("      %-8s : %3d cas, trouves : %3d" % (t, m.sum(), (suspect & m).sum()))

joblib.dump(modele, oi.MODELES + "/anomalies.joblib")
json.dump({"features": FEAT}, open(oi.MODELES + "/anomalies_meta.json", "w"))
print("\nmodele enregistre dans", oi.MODELES)
