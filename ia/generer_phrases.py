# generer_phrases.py : fabrique des phrases d'entrainement (francais, avec fautes, sans accents...) pour l'assistant
import csv, os, random
random.seed(7)
DATA = os.path.join(os.path.dirname(os.path.abspath(__file__)), "data")

DEP = ["Tunis", "Monastir", "Sfax", "Djerba", "Tozeur"]
ARR = ["Paris", "Lyon", "Marseille", "Rome", "Milan", "Madrid", "Istanbul", "Londres", "Francfort", "Le Caire", "Dubai", "New York"]
DATES = ["demain", "aujourd'hui", "apres demain", "le 15 novembre", "le 3 decembre", "lundi", "vendredi prochain", "dans 3 jours",
         "le 2026-11-20", "le 24/12", "samedi", "le 1er janvier", "dans une semaine", "le 12 mars"]
CLASSES = ["en classe affaires", "en affaires", "en business", "en premiere classe", "en premiere", "en eco", "en economique", "en classe economique"]
ESC = ["direct", "sans escale", "avec une escale", "avec escale", "avec 2 escales", "sans escales"]
OPT = ["avec repas", "avec un repas", "sans repas", "avec assistance pmr", "avec 2 bagages", "avec un bagage supplementaire", "avec 3 bagages en plus"]
SIEGES = ["12A", "14C", "20B", "3F", "7D", "25E", "9A"]
STATUTS = ["annulees", "confirmees", "annulee", "confirmee"]

def ou(l): return random.choice(l)
def sans_accents(s):
    for a, b in zip("éèêëàâîïôùûç", "eeeeaaiiouuc"): s = s.replace(a, b)
    return s
def faute(s):
    if len(s) < 6 or random.random() > 0.25: return s
    i = random.randint(1, len(s) - 2)
    t = random.choice(["supprime", "double", "echange"])
    if t == "supprime": return s[:i] + s[i + 1:]
    if t == "double": return s[:i] + s[i] + s[i:]
    return s[:i] + s[i + 1] + s[i] + s[i + 2:]

def vol():
    d, a = ou(DEP), ou(ARR)
    morceaux = []
    if random.random() < 0.8: morceaux.append(ou(DATES))
    if random.random() < 0.4: morceaux.append(ou(CLASSES))
    if random.random() < 0.3: morceaux.append(ou(ESC))
    if random.random() < 0.3: morceaux.append(ou(OPT))
    random.shuffle(morceaux)
    debut = ou(["je veux un vol", "je cherche un vol", "trouve moi un vol", "un vol", "des vols", "y a t il un vol", "est ce qu'il y a des vols",
                "je voudrais voyager", "je veux partir", "recherche vol", "montre moi les vols", "je souhaite reserver un vol", "vol", "on peut aller"])
    trajet = ou(["de %s vers %s" % (d, a), "de %s a %s" % (d, a), "%s %s" % (d, a), "depuis %s pour %s" % (d, a), "%s - %s" % (d, a),
                 "%s vers %s" % (d, a), "au depart de %s a destination de %s" % (d, a)])
    return debut + " " + trajet + " " + " ".join(morceaux)

def mes_res():
    return ou(["montre mes reservations", "quelles sont mes reservations", "affiche mes billets", "liste de mes vols reserves",
               "je veux voir mes reservations", "mes reservations", "voir mes billets", "ou en sont mes reservations", "historique de mes reservations",
               "montre moi ce que j'ai reserve", "mes vols", "est ce que j'ai des reservations", "afficher mes reservations %s" % ou(STATUTS)])

def annuler():
    n = random.randint(1, 9000)
    return ou(["annule la reservation %d", "je veux annuler ma reservation %d", "supprime mon billet numero %d", "annulation reservation %d",
               "rembourse moi la reservation %d", "peux tu annuler la reservation numero %d", "annuler reservation %d s'il te plait",
               "je souhaite etre rembourse pour la reservation %d", "annule ma reservation %d et rembourse moi", "stop la reservation %d"]) % n

def siege():
    s = ou(SIEGES)
    return ou(["change mon siege en %s", "je veux le siege %s", "mettre ma place au %s", "changer de siege pour %s", "je prefere la place %s",
               "modifie mon siege : %s", "peux tu me mettre en %s", "nouveau siege %s", "deplace moi au siege %s"]) % s

def prix():
    n = random.randint(2001, 2102)
    base = ou(["combien coute le vol %d", "quel est le prix du vol %d", "prix du vol %d", "calcule le prix du vol %d", "tarif pour le vol %d",
               "ca coute combien le vol %d", "donne moi le prix du vol %d"]) % n
    return base + " " + " ".join(x for x in [ou(CLASSES) if random.random() < 0.6 else "", ou(OPT) if random.random() < 0.5 else ""] if x)

def admin():
    parts = ["les reservations", ou(STATUTS) if random.random() < 0.6 else ""]
    if random.random() < 0.4: parts.append("du passager %d" % random.randint(1001, 5400))
    if random.random() < 0.3: parts.append("du vol %d" % random.randint(2001, 3250))
    if random.random() < 0.4: parts.append(ou(CLASSES))
    if random.random() < 0.4: parts.append(ou(["de plus de %d dt", "de moins de %d dt", "superieures a %d dinars", "inferieures a %d dt", "au dessus de %d dt"]) % ou([200, 300, 500, 800, 1000, 1500]))
    if random.random() < 0.15: parts.append("entre 300 et 700 dt")
    return ou(["montre", "affiche", "filtre", "liste", "cherche", "donne moi", "trouve"]) + " " + " ".join(p for p in parts if p)

def aide():
    return ou(["aide", "que peux tu faire", "comment reserver", "comment ca marche", "help", "aide moi", "qu'est ce que tu sais faire",
               "quelles sont les commandes", "j'ai besoin d'aide", "comment annuler un vol", "explique moi comment utiliser l'application"])

def autre():
    return ou(["bonjour", "salut", "merci beaucoup", "quel temps fait il", "raconte moi une blague", "quelle est la capitale de la france", "ok",
               "qui es tu", "a demain", "je m'ennuie", "donne moi une recette de couscous", "combien font 2 plus 2", "bonne soiree", "c'est qui le president",
               "il pleut aujourd'hui", "parle moi de football", "t'es la ?", "joue de la musique"])

GEN = {"rechercher_vol": vol, "mes_reservations": mes_res, "annuler": annuler, "changer_siege": siege, "calculer_prix": prix,
       "filtrer_admin": admin, "aide": aide, "autre": autre}
POIDS = {"rechercher_vol": 900, "mes_reservations": 350, "annuler": 450, "changer_siege": 400, "calculer_prix": 400,
         "filtrer_admin": 500, "aide": 250, "autre": 350}
lignes = set()
for intention, n in POIDS.items():
    while sum(1 for _ in lignes if _[1] == intention) < n:
        t = " ".join(faute(sans_accents(m)) if random.random() < 0.7 else m for m in GEN[intention]().lower().split())
        lignes.add((t, intention))
lignes = sorted(lignes)
random.shuffle(lignes)
with open(os.path.join(DATA, "phrases.csv"), "w", newline="") as f:
    w = csv.writer(f); w.writerow(["texte", "intention"]); w.writerows(lignes)
print(len(lignes), "phrases ecrites dans data/phrases.csv")
for t, i in lignes[:6]: print("  %-17s %s" % (i, t))
