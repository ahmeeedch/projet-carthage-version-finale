# donnees_reelles.py : lit les VRAIS fichiers de l'application (data/*.txt) sous forme de tableaux pandas
import os

ICI = os.path.dirname(os.path.abspath(__file__))
PROJET = os.path.dirname(ICI)


def dossier():
    """data/ du projet, ou le dossier donne par CA_DONNEES (ex. ia/data/demo pour une demonstration)"""
    d = os.environ.get("CA_IA_DONNEES") or os.environ.get("CA_DONNEES") or "data"
    return d if os.path.isabs(d) else os.path.join(PROJET, d)


def lire_txt(nom, nb_champs):
    lignes = []
    chemin = os.path.join(dossier(), nom)
    if not os.path.exists(chemin): return lignes
    with open(chemin, encoding="utf-8", errors="replace") as f:
        for l in f:
            c = l.rstrip("\n").split(";")
            if len(c) >= nb_champs: lignes.append(c[:nb_champs])
    return lignes


def capacites():
    cap = {}
    for c in lire_txt("capacites.txt", 2):
        try: cap[int(c[0])] = int(c[1])
        except ValueError: pass
    return cap


def tables():
    import pandas as pd
    v = pd.DataFrame(lire_txt("vols.txt", 7), columns=["id", "depart", "arrivee", "date_depart", "date_arrivee", "prix", "escales"])
    r = pd.DataFrame(lire_txt("reservations.txt", 11), columns=["id", "id_passager", "id_vol", "classe", "siege", "repas", "pmr",
                                                              "bagages", "prix", "statut", "date_reservation"])
    for c in ("id", "prix", "escales"): v[c] = pd.to_numeric(v[c], errors="coerce")
    for c in ("date_depart", "date_arrivee"): v[c] = pd.to_datetime(v[c], errors="coerce")
    v = v.dropna()
    v["duree_h"] = ((v["date_arrivee"] - v["date_depart"]).dt.total_seconds() / 3600).clip(lower=0.5)
    cap = capacites()
    v["capacite"] = [cap.get(int(i), 120) for i in v["id"]]
    for c in ("id", "id_passager", "id_vol", "repas", "pmr", "bagages", "prix"): r[c] = pd.to_numeric(r[c], errors="coerce")
    r["date_reservation"] = pd.to_datetime(r["date_reservation"], errors="coerce")
    r = r.dropna()
    r = r[r["id_vol"].isin(v["id"])].copy()
    r["_anomalie"] = 0
    return r, v
