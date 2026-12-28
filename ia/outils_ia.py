# outils_ia.py : chargement des donnees + calcul des "caracteristiques" (features) communes a tous les modeles
import os
import pandas as pd

ICI = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(ICI, "data")
MODELES = os.path.join(ICI, "modeles")
os.makedirs(MODELES, exist_ok=True)
COEF_CLASSE = {"Economique": 1.0, "Affaires": 1.8, "Premiere": 2.7}


def charger():
    r = pd.read_csv(os.path.join(DATA, "reservations_synth.csv"), parse_dates=["date_reservation"])
    v = pd.read_csv(os.path.join(DATA, "vols_synth.csv"), parse_dates=["date_depart", "date_arrivee"])
    return r, v


FEATURES_ANNULATION = ["delai_jours", "coef_classe", "prix", "escales", "duree_h", "repas", "pmr", "bagages",
                       "nuit", "weekend_res", "jour_depart", "mois_depart", "nb_avant", "taux_annul_passe",
                       "taux_repas_passe", "bag_moy_passe"]


def table_reservations(r, v):
    """une ligne par reservation, avec le vol associe et l'historique du passager AVANT cette reservation"""
    vv = v[["id", "arrivee", "date_depart", "escales", "duree_h"]].rename(columns={"id": "id_vol"})
    d = r.merge(vv, on="id_vol").sort_values(["date_reservation", "id"]).reset_index(drop=True)
    d["annule"] = (d["statut"] == "ANNULEE").astype(int)
    d["delai_jours"] = (d["date_depart"] - d["date_reservation"]).dt.total_seconds() / 86400.0
    d["coef_classe"] = d["classe"].map(COEF_CLASSE)
    d["nuit"] = (d["date_reservation"].dt.hour <= 5).astype(int)
    d["weekend_res"] = (d["date_reservation"].dt.weekday >= 5).astype(int)
    d["jour_depart"] = d["date_depart"].dt.weekday
    d["mois_depart"] = d["date_depart"].dt.month
    g = d.groupby("id_passager")
    d["nb_avant"] = g.cumcount()
    # moyennes "lissees" : on part d'une valeur par defaut puis on s'ajuste avec l'historique reel
    d["taux_annul_passe"] = ((g["annule"].cumsum() - d["annule"]) + 0.2 * 3) / (d["nb_avant"] + 3)
    d["taux_repas_passe"] = ((g["repas"].cumsum() - d["repas"]) + 0.5 * 2) / (d["nb_avant"] + 2)
    d["bag_moy_passe"] = ((g["bagages"].cumsum() - d["bagages"]) + 1.0 * 2) / (d["nb_avant"] + 2)
    return d
