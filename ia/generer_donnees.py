#!/usr/bin/env python3
# generer_donnees.py : fabrique un jeu de donnees SYNTHETIQUE de vols / passagers / reservations
# qui respecte les formats et les regles de prix de Carthage Airways.
#   python generer_donnees.py          -> ia/data/*.csv  (pour entrainer les modeles)
#   python generer_donnees.py --demo   -> ecrit aussi ia/data/demo/*.txt (au format de l'application C)
import csv, math, os, random, sys
from datetime import datetime, timedelta

random.seed(42)
ICI = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(ICI, "data")
os.makedirs(os.path.join(DATA, "demo"), exist_ok=True)

CAPACITE = 120
COEF = {"Economique": 1.0, "Affaires": 1.8, "Premiere": 2.7}      # comme reservation.c
# destination : (prix de base, duree sans escale en h, popularite, escales possibles)
DEST = {"Paris": (450, 2.0, 1.00, (0,)), "Lyon": (380, 2.3, 0.70, (0,)), "Marseille": (400, 1.9, 0.75, (0,)),
        "Rome": (320, 1.7, 0.85, (0,)), "Milan": (350, 2.0, 0.65, (0,)), "Madrid": (420, 2.7, 0.60, (0, 1)),
        "Istanbul": (520, 3.2, 0.80, (0, 1)), "Londres": (560, 3.3, 0.75, (0, 1)), "Francfort": (540, 2.9, 0.60, (0, 1)),
        "Le Caire": (480, 2.6, 0.55, (0, 1)), "Dubai": (1100, 6.0, 0.60, (1,)), "New York": (1900, 11.5, 0.50, (1, 2))}
DEPARTS = [("Tunis", 0.50), ("Monastir", 0.20), ("Sfax", 0.10), ("Djerba", 0.12), ("Tozeur", 0.08)]
NOMS = ["Ben Ali", "Trabelsi", "Mansour", "Gharbi", "Jlassi", "Haddad", "Mejri", "Bouazizi", "Chaabane", "Dridi",
        "Ferchichi", "Karoui", "Maaloul", "Nasri", "Sassi", "Zouari", "Belhassen", "Ayari", "Khelifi", "Slimani"]
PRENOMS = ["Ahmed", "Sarra", "Youssef", "Nizar", "Ines", "Mehdi", "Amira", "Walid", "Rim", "Karim", "Hela", "Omar",
           "Salma", "Fares", "Yasmine", "Aymen", "Mariem", "Bilel", "Nour", "Slim"]

def sigmoide(x): return 1.0 / (1.0 + math.exp(-x))
def choix_pondere(liste):
    t = random.random() * sum(p for _, p in liste); s = 0.0
    for v, p in liste:
        s += p
        if t <= s: return v
    return liste[-1][0]

# ------------------------------------------------------------------ passagers
passagers = []
for i in range(400):
    nom, prenom = random.choice(NOMS), random.choice(PRENOMS)
    passagers.append(dict(id=5001 + i, nom=nom, prenom=prenom,
        email="%s.%s%d@example.com" % (prenom.lower(), nom.lower().replace(" ", ""), i),
        p_annule=random.gauss(0, 0.8), gourmand=random.random(), p_bagage=random.random(),
        pmr=1 if random.random() < 0.04 else 0, luxe=random.random() ** 3,
        activite=random.lognormvariate(0, 0.9)))
poids_pass = [(p, p["activite"]) for p in passagers]

# ------------------------------------------------------------------ vols
vols = []
debut = datetime(2026, 1, 1)
for i in range(250):
    dep = choix_pondere(DEPARTS); arr = random.choice(list(DEST))
    base, duree, pop, escs = DEST[arr]
    esc = random.choice(escs)
    prix = int(round(base * (0.95 if dep == "Tunis" else 1.05) * random.uniform(0.92, 1.12) / 5.0) * 5)
    d = debut + timedelta(days=random.randint(0, 454), hours=random.choice([6, 8, 10, 13, 15, 18, 21]))
    h = duree + 2.5 * esc
    vols.append(dict(id=3001 + i, depart=dep, arrivee=arr, date_depart=d, date_arrivee=d + timedelta(minutes=int(h * 60)),
                     prix=prix, escales=esc, duree=round(h, 2), pop=pop))

# ------------------------------------------------------------------ reservations
def remplissage(v):
    d = v["date_depart"]
    f = 0.55 * v["pop"]
    f += 0.15 if d.month in (6, 7, 8, 12) else (-0.08 if d.month in (1, 2, 11) else 0.0)
    f += 0.07 if d.weekday() in (4, 5, 6) else 0.0
    f += -0.00006 * (v["prix"] - 450) - 0.06 * v["escales"] + (-0.03 if d.hour <= 8 else 0.0)
    return min(0.98, max(0.12, f + random.gauss(0, 0.07)))

lignes = []
for v in vols:
    n = int(CAPACITE * remplissage(v) * 1.1)
    sieges = set()
    for _ in range(n):
        p = choix_pondere(poids_pass)
        r = random.random()
        classe = "Premiere" if r < 0.02 + 0.10 * p["luxe"] else ("Affaires" if r < 0.14 + 0.30 * p["luxe"] else "Economique")
        delai = int(min(150, random.expovariate(1 / 25.0)))
        dres = v["date_depart"] - timedelta(days=delai, hours=random.randint(0, 23), minutes=random.randint(0, 59))
        while True:
            rang = random.randint(1, 3) if classe == "Premiere" else (random.randint(4, 8) if classe == "Affaires" else random.randint(9, 30))
            s = "%d%s" % (rang, random.choice("ABCDEF"))
            if s not in sieges: sieges.add(s); break
        repas = 1 if random.random() < sigmoide(-1.2 + 2.0 * (p["gourmand"] - 0.5) + 0.25 * v["duree"] + {"Economique": 0, "Affaires": 0.8, "Premiere": 1.5}[classe]) else 0
        lam = 0.25 + 0.9 * p["p_bagage"] + 0.15 * v["duree"] + (0.2 if v["escales"] else 0.0)
        bag = min(6, int(random.expovariate(1.0 / lam)))
        prix = v["prix"] * COEF[classe] + (25.0 if repas else 0.0) + 30.0 * bag
        lignes.append(dict(id_passager=p["id"], id_vol=v["id"], classe=classe, siege=s, repas=repas, pmr=p["pmr"],
                           bagages=bag, prix=round(prix, 2), date_reservation=dres, delai=delai, _p=p, _v=v))

lignes.sort(key=lambda l: l["date_reservation"])
histo = {}                                   # id_passager -> [nb, nb_annulees, nb_repas, nb_bagages]
for i, l in enumerate(lignes):
    p, v = l["_p"], l["_v"]
    h = histo.setdefault(p["id"], [0, 0, 0, 0])
    z = (-2.4 + 0.9 * p["p_annule"] + 0.012 * l["delai"] + {"Economique": 0.3, "Affaires": 0.0, "Premiere": -0.5}[l["classe"]]
         + 0.0012 * (l["prix"] - 500) + 0.35 * v["escales"] + (0.5 if l["date_reservation"].hour <= 5 else 0.0)
         - 0.4 * l["pmr"] - 0.2 * l["repas"] + (0.15 if l["date_reservation"].weekday() >= 5 else 0.0)
         - (0.6 if l["delai"] < 3 else 0.0))
    annule = random.random() < sigmoide(z)
    l["statut"] = "ANNULEE" if annule else "CONFIRMEE"
    h[0] += 1; h[1] += annule; h[2] += l["repas"]; h[3] += l["bagages"]
    l["id"] = i + 1
    l["_anomalie"] = 0; l["_type"] = ""

# ------------------------------------------------------------------ anomalies injectees (verite cachee, pour evaluer)
def copie(l, **chg):
    n = dict(l); n.update(chg); return n
ajouts = []
for l in random.sample(lignes, 140):
    t = random.choice(["doublon", "prix", "bagages", "rafale"])
    if t == "doublon":
        ajouts.append(copie(l, siege=l["siege"], date_reservation=l["date_reservation"] + timedelta(minutes=random.randint(1, 6)), _anomalie=1, _type=t))
    elif t == "prix":
        l["prix"] = round(l["prix"] * random.choice([0.2, 0.3, 2.5, 3.0]), 2); l["_anomalie"] = 1; l["_type"] = t
    elif t == "bagages":
        l["bagages"] = random.randint(8, 12); l["prix"] = round(l["prix"] + 30.0 * (l["bagages"]), 2)
        l["date_reservation"] = l["_v"]["date_depart"] - timedelta(hours=random.randint(2, 20)); l["delai"] = 0
        l["_anomalie"] = 1; l["_type"] = t
    else:
        autres = random.sample(vols, 7)
        for k, v2 in enumerate(autres):
            ajouts.append(copie(l, id_vol=v2["id"], _v=v2, siege="%d%s" % (random.randint(9, 30), random.choice("ABCDEF")),
                                prix=round(v2["prix"] + 0.0, 2), date_reservation=l["date_reservation"] + timedelta(minutes=k),
                                delai=max(0, (v2["date_depart"] - l["date_reservation"]).days), _anomalie=1, _type=t))
lignes += ajouts
lignes.sort(key=lambda l: l["date_reservation"])
for i, l in enumerate(lignes): l["id"] = i + 1

# ------------------------------------------------------------------ ecriture CSV
F = "%Y-%m-%d %H:%M"
with open(os.path.join(DATA, "passagers_synth.csv"), "w", newline="") as f:
    w = csv.writer(f); w.writerow(["id", "nom", "prenom", "email"])
    for p in passagers: w.writerow([p["id"], p["nom"], p["prenom"], p["email"]])
with open(os.path.join(DATA, "vols_synth.csv"), "w", newline="") as f:
    w = csv.writer(f); w.writerow(["id", "depart", "arrivee", "date_depart", "date_arrivee", "prix", "escales", "duree_h", "capacite"])
    for v in vols: w.writerow([v["id"], v["depart"], v["arrivee"], v["date_depart"].strftime(F), v["date_arrivee"].strftime(F), v["prix"], v["escales"], v["duree"], CAPACITE])
with open(os.path.join(DATA, "reservations_synth.csv"), "w", newline="") as f:
    w = csv.writer(f); w.writerow(["id", "id_passager", "id_vol", "classe", "siege", "repas", "pmr", "bagages", "prix", "statut", "date_reservation", "_anomalie", "_type"])
    for l in lignes: w.writerow([l["id"], l["id_passager"], l["id_vol"], l["classe"], l["siege"], l["repas"], l["pmr"], l["bagages"], "%.2f" % l["prix"], l["statut"], l["date_reservation"].strftime(F), l["_anomalie"], l["_type"]])

if "--demo" in sys.argv:                      # fichiers au format exact de l'application C
    d = os.path.join(DATA, "demo")
    with open(os.path.join(d, "passagers.txt"), "w") as f:
        for p in passagers: f.write("%d;%s;%s;%s\n" % (p["id"], p["nom"], p["prenom"], p["email"]))
    with open(os.path.join(d, "vols.txt"), "w") as f:
        for v in vols: f.write("%d;%s;%s;%s;%s;%d;%d\n" % (v["id"], v["depart"], v["arrivee"], v["date_depart"].strftime(F), v["date_arrivee"].strftime(F), v["prix"], v["escales"]))
    with open(os.path.join(d, "reservations.txt"), "w") as f:
        for l in lignes: f.write("%d;%d;%d;%s;%s;%d;%d;%d;%.2f;%s;%s\n" % (l["id"], l["id_passager"], l["id_vol"], l["classe"], l["siege"], l["repas"], l["pmr"], l["bagages"], l["prix"], l["statut"], l["date_reservation"].strftime(F)))

na = sum(1 for l in lignes if l["statut"] == "ANNULEE")
print("passagers :", len(passagers), "| vols :", len(vols), "| reservations :", len(lignes))
print("taux d'annulation : %.1f %%" % (100.0 * na / len(lignes)), "| anomalies injectees :", sum(l["_anomalie"] for l in lignes))
