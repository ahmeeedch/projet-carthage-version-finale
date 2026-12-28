# apprentissage_continu.py : re-entraine le modele d'annulation avec les donnees synthetiques + les VRAIES reservations.
#   Une vraie reservation ne sert d'exemple que si son resultat est definitif :
#     - ANNULEE  -> exemple « annule »
#     - CONFIRMEE et vol deja parti -> exemple « non annule »
#     - CONFIRMEE et vol a venir -> on ne sait pas encore : ignoree
#   Les anciens modeles sont archives dans modeles/archives/, l'historique est ajoute a modeles/historique_entrainement.csv
import csv
import os
import shutil
from datetime import datetime
import joblib
import numpy as np
from sklearn.ensemble import GradientBoostingClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import roc_auc_score
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
import donnees_reelles as dr
import outils_ia as oi

POIDS_REEL = 20.0          # une vraie reservation compte comme 20 reservations synthetiques
HISTO = os.path.join(oi.MODELES, "historique_entrainement.csv")


def reentrainer(afficher=print):
    rs, vs = oi.charger()
    ds = oi.table_reservations(rs[rs["_anomalie"] == 0], vs)
    rr, vr = dr.tables()
    dreel = oi.table_reservations(rr, vr) if len(rr) else ds.iloc[0:0]
    maintenant = datetime.now()
    definitif = (dreel["statut"] == "ANNULEE") | (dreel["date_depart"] < maintenant)
    dreel = dreel[definitif]
    F = oi.FEATURES_ANNULATION
    coupe = int(len(ds) * 0.8)
    Xa = np.vstack([ds[F].values[:coupe], dreel[F].values]).astype(float)
    ya = np.concatenate([ds["annule"].values[:coupe], dreel["annule"].values])
    poids = np.concatenate([np.ones(coupe), np.full(len(dreel), POIDS_REEL)])
    Xt, yt = ds[F].values[coupe:].astype(float), ds["annule"].values[coupe:]
    afficher("exemples synthetiques : %d | vraies reservations definitives : %d" % (coupe, len(dreel)))

    auc_reel = ""                                # mesure HONNETE : l'ancien modele, sur des vraies reservations qu'il n'a jamais vues
    ancien = os.path.join(oi.MODELES, "annulation_gb.joblib")
    if len(dreel) >= 5 and dreel["annule"].nunique() == 2 and os.path.exists(ancien):
        auc_reel = "%.3f" % roc_auc_score(dreel["annule"], joblib.load(ancien).predict_proba(dreel[F].values.astype(float))[:, 1])
    gb = GradientBoostingClassifier(n_estimators=150, max_depth=3, random_state=1).fit(Xa, ya, sample_weight=poids)
    lr = make_pipeline(StandardScaler(), LogisticRegression(max_iter=1000))
    lr.fit(Xa, ya, logisticregression__sample_weight=poids)
    auc = roc_auc_score(yt, gb.predict_proba(Xt)[:, 1])
    afficher("AUC sur le test synthetique : %.3f %s" % (auc, ("| AUC de l'ancien modele sur les vraies donnees : " + auc_reel) if auc_reel else ""))

    archives = os.path.join(oi.MODELES, "archives")
    os.makedirs(archives, exist_ok=True)
    horodatage = maintenant.strftime("%Y%m%d_%H%M%S")
    for nom in ("annulation_gb.joblib", "annulation_lr.joblib", "annulation.txt"):
        src = os.path.join(oi.MODELES, nom)
        if os.path.exists(src): shutil.copy(src, os.path.join(archives, horodatage + "_" + nom))
    joblib.dump(gb, os.path.join(oi.MODELES, "annulation_gb.joblib"))
    joblib.dump(lr, os.path.join(oi.MODELES, "annulation_lr.joblib"))
    sc, coefs = lr.named_steps["standardscaler"], lr.named_steps["logisticregression"].coef_[0]
    with open(os.path.join(oi.MODELES, "annulation.txt"), "w") as f:
        f.write("intercept %.8f\n" % lr.named_steps["logisticregression"].intercept_[0])
        for i, n in enumerate(F): f.write("%s %.8f %.8f %.8f\n" % (n, sc.mean_[i], sc.scale_[i], coefs[i]))
    nouveau = not os.path.exists(HISTO)
    with open(HISTO, "a", newline="") as f:
        w = csv.writer(f, delimiter=";")
        if nouveau: w.writerow(["date", "exemples_synthetiques", "vraies_reservations", "auc_test", "auc_reel_ancien_modele"])
        w.writerow([maintenant.strftime("%Y-%m-%d %H:%M"), coupe, len(dreel), "%.3f" % auc, auc_reel])
    return auc, auc_reel, len(dreel)


def historique():
    if not os.path.exists(HISTO): return []
    with open(HISTO) as f:
        return list(csv.DictReader(f, delimiter=";"))


if __name__ == "__main__":
    reentrainer()
    for h in historique(): print(h)
