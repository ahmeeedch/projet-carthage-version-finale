# comprendre.py : IDEE 5 (2/3) - transforme une phrase libre en ACTION pour l'application
#   intention (modele entraine)  +  champs (villes, date, classe, options...) extraits par regles tolerantes aux fautes
import re
import sys
import unicodedata
from datetime import date, timedelta
import joblib
import outils_ia as oi

VILLES = {"tunis": "Tunis", "monastir": "Monastir", "sfax": "Sfax", "djerba": "Djerba", "tozeur": "Tozeur", "paris": "Paris",
          "lyon": "Lyon", "marseille": "Marseille", "rome": "Rome", "milan": "Milan", "madrid": "Madrid", "istanbul": "Istanbul",
          "londres": "Londres", "francfort": "Francfort", "le caire": "Le Caire", "caire": "Le Caire", "dubai": "Dubai",
          "new york": "New York", "ny": "New York"}
MOIS = {"janvier": 1, "fevrier": 2, "mars": 3, "avril": 4, "mai": 5, "juin": 6, "juillet": 7, "aout": 8, "septembre": 9,
        "octobre": 10, "novembre": 11, "decembre": 12}
JOURS = ["lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi", "dimanche"]
NOMBRES = {"un": 1, "une": 1, "deux": 2, "trois": 3, "quatre": 4}


def normaliser(t):
    t = unicodedata.normalize("NFD", t.lower())
    t = "".join(c for c in t if unicodedata.category(c) != "Mn")
    return re.sub(r"\s+", " ", re.sub(r"[^a-z0-9/'\- ]", " ", t)).strip()


def nombre(s):
    return int(s) if s.isdigit() else NOMBRES.get(s)


# noms etrangers et fautes frequentes -> nom de ville connu
ALIAS = {"london": "londres", "londre": "londres", "londra": "londres", "roma": "rome", "milano": "milan",
         "frankfurt": "francfort", "frankfort": "francfort", "cairo": "le caire", "kaire": "le caire",
         "istambul": "istanbul", "stamboul": "istanbul", "dubay": "dubai", "doubai": "dubai", "nyc": "new york",
         "newyork": "new york", "jerba": "djerba", "jarba": "djerba", "tunisie": "tunis", "tunisia": "tunis",
         "sfaks": "sfax", "mounastir": "monastir", "touzeur": "tozeur", "marseile": "marseille", "lyonn": "lyon"}
# mots francais qui ressemblent a une ville : on ne les corrige jamais
PAS_VILLE = {"pris", "prix", "parti", "partir", "partie", "mars", "mardi", "mai", "mais", "rose",
             "rame", "dome", "home", "lion", "pour", "vers", "dans", "date", "mes", "mon", "par", "sur", "sans", "avec",
             "demain", "escale", "bagage", "repas", "ville", "vol", "vols", "tous", "faire", "dubois", "milieu", "mille"}


def distance(a, b):
    """distance d'edition (Damerau-Levenshtein) : nombre de lettres a ajouter, enlever, changer ou inverser"""
    d = [[i + j if i * j == 0 else 0 for j in range(len(b) + 1)] for i in range(len(a) + 1)]
    for i in range(1, len(a) + 1):
        for j in range(1, len(b) + 1):
            d[i][j] = min(d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (a[i - 1] != b[j - 1]))
            if i > 1 and j > 1 and a[i - 1] == b[j - 2] and a[i - 2] == b[j - 1]: d[i][j] = min(d[i][j], d[i - 2][j - 2] + 1)
    return d[len(a)][len(b)]


def ville_proche(mot):
    """'pari' -> 'paris', 'london' -> 'londres', 'lond' -> 'londres' ; None si ce n'est pas une ville"""
    if mot in VILLES: return mot
    if mot in ALIAS: return ALIAS[mot]
    if len(mot) < 4 or mot in PAS_VILLE: return None
    cles = [k for k in VILLES if " " not in k and len(k) > 2]
    max_d = 1 if len(mot) <= 6 else 2
    notes = sorted((distance(mot, k), k) for k in cles if k[0] == mot[0])         # une faute rarement sur la 1re lettre
    if notes and notes[0][0] <= max_d and (len(notes) == 1 or notes[1][0] > notes[0][0]): return notes[0][1]
    debut = [k for k in cles if k.startswith(mot)]                                   # mot en cours de frappe : 'mona'
    return debut[0] if len(debut) == 1 else None


def trouver_villes(t):
    """renvoie [(ville, mot qui la precede)] dans l'ordre ; tolere les fautes ('pari', 'londre', 'london')"""
    trouvees = []
    mots = t.replace("'", " ").replace("-", " ").split()
    i = 0
    while i < len(mots):
        groupe = " ".join(mots[i:i + 2])
        if len(mots[i:i + 2]) == 2 and (groupe in VILLES or groupe.replace(" ", "") in ALIAS):
            cle, taille = (groupe if groupe in VILLES else ALIAS[groupe.replace(" ", "")]), 2
        else:
            cle, taille = ville_proche(mots[i]), 1
        if cle:
            if VILLES[cle] not in [x[0] for x in trouvees]: trouvees.append((VILLES[cle], mots[i - 1] if i > 0 else ""))
            i += taille
        else:
            i += 1
    return trouvees


def corriger(t):
    """la phrase normalisee avec les villes corrigees : 'vol de pari a london' -> 'vol de paris a londres'"""
    mots, sortie, i = normaliser(t).split(), [], 0
    while i < len(mots):
        groupe = " ".join(mots[i:i + 2])
        if len(mots[i:i + 2]) == 2 and (groupe in VILLES or groupe.replace(" ", "") in ALIAS):
            sortie.append(groupe if groupe in VILLES else ALIAS[groupe.replace(" ", "")]); i += 2; continue
        sortie.append(ville_proche(mots[i]) or mots[i]); i += 1
    return " ".join(sortie)


def trouver_date(t, aujourdhui):
    if "apres demain" in t or "apres-demain" in t: return aujourdhui + timedelta(days=2)
    if re.search(r"\bdemain\b", t): return aujourdhui + timedelta(days=1)
    if re.search(r"aujourd", t): return aujourdhui
    m = re.search(r"\b(20\d\d)-(\d\d)-(\d\d)\b", t)
    if m: return date(int(m.group(1)), int(m.group(2)), int(m.group(3)))
    m = re.search(r"\b(\d{1,2})/(\d{1,2})(?:/(20\d\d))?\b", t)
    if m:
        a = int(m.group(3)) if m.group(3) else aujourdhui.year
        d = date(a, int(m.group(2)), int(m.group(1)))
        return d if (m.group(3) or d >= aujourdhui) else date(a + 1, d.month, d.day)
    m = re.search(r"\b(\d{1,2})(?:er)? (" + "|".join(MOIS) + r")(?: (20\d\d))?\b", t)
    if m:
        a = int(m.group(3)) if m.group(3) else aujourdhui.year
        d = date(a, MOIS[m.group(2)], int(m.group(1)))
        return d if (m.group(3) or d >= aujourdhui) else date(a + 1, d.month, d.day)
    m = re.search(r"\bdans (\w+) (jour|jours|semaine|semaines)\b", t)
    if m and nombre(m.group(1)):
        return aujourdhui + timedelta(days=nombre(m.group(1)) * (7 if m.group(2).startswith("semaine") else 1))
    for i, j in enumerate(JOURS):
        if re.search(r"\b" + j + r"\b", t):
            delta = (i - aujourdhui.weekday()) % 7
            return aujourdhui + timedelta(days=delta + (7 if (delta == 0 or "prochain" in t) else 0))
    return None


def extraire(texte, intention, aujourdhui):
    t = normaliser(texte)
    c = {}
    if intention == "rechercher_vol":
        neutres = []                                                   # villes sans mot qui indique le sens
        for ville, avant in trouver_villes(t):
            if avant in ("vers", "pour", "a", "destination", "au", "en") and "arrivee" not in c: c["arrivee"] = ville
            elif avant in ("de", "depuis", "du", "d") and "depart" not in c: c["depart"] = ville
            else: neutres.append(ville)
        if len(neutres) >= 2 and not c: c["depart"], c["arrivee"] = neutres[0], neutres[1]   # « tunis paris »
        else:
            for ville in neutres:                                      # « prochain vol paris » : paris = destination
                if "arrivee" not in c: c["arrivee"] = ville
                elif "depart" not in c: c["depart"] = ville
    d = trouver_date(t, aujourdhui) if intention in ("rechercher_vol", "filtrer_admin") else None
    if d and intention == "rechercher_vol": c["date"] = d.isoformat()
    if re.search(r"\b(affaires?|business)\b", t): c["classe"] = "Affaires"
    elif re.search(r"\bpremiere?\b|first", t): c["classe"] = "Premiere"
    elif re.search(r"\beco\w*|economy", t): c["classe"] = "Economique"
    if re.search(r"\bdirect\b|sans escales?", t): c["escales"] = "0"
    else:
        m = re.search(r"\b(?:avec )?(\w+) escales?\b", t)
        if m and nombre(m.group(1)): c["escales"] = str(nombre(m.group(1)))
        elif re.search(r"avec (une )?escale", t): c["escales"] = "1"
    if re.search(r"sans repas", t): c["repas"] = "non"
    elif re.search(r"\brepas\b|\bmenu\b", t): c["repas"] = "oui"
    if re.search(r"\bpmr\b|mobilite reduite|fauteuil", t): c["pmr"] = "oui"
    m = re.search(r"\b(\w+) bagages?\b", t)
    if m and nombre(m.group(1)) is not None and "bagages" not in c: c["bagages"] = str(nombre(m.group(1)))
    elif re.search(r"\bbagage supplementaire\b", t): c["bagages"] = "1"
    if intention in ("changer_siege", "calculer_prix", "rechercher_vol"):
        m = re.search(r"\b(\d{1,2}) ?([a-f])\b", t)
        if m and intention == "changer_siege": c["siege"] = m.group(1) + m.group(2).upper()
    if intention == "annuler":
        m = re.search(r"\b(?:reservation|billet|numero|n|la)\s*(?:numero|n)?\s*(\d+)\b", t) or re.search(r"\b(\d+)\b", t)
        if m: c["reservation"] = m.group(1)
    if intention in ("calculer_prix", "filtrer_admin"):
        m = re.search(r"\bvol (\d{4})\b", t)
        if m: c["vol"] = m.group(1)
    if intention == "filtrer_admin":
        m = re.search(r"\bpassager (\d{4,5})\b", t)
        if m: c["passager"] = m.group(1)
        if re.search(r"annulee?s?", t): c["statut"] = "ANNULEE"
        elif re.search(r"confirmee?s?", t): c["statut"] = "CONFIRMEE"
        m = re.search(r"entre (\d+) et (\d+)", t)
        if m: c["prix_min"], c["prix_max"] = m.group(1), m.group(2)
        else:
            m = re.search(r"(?:plus de|superieures? a|au dessus de) (\d+)", t)
            if m: c["prix_min"] = m.group(1)
            m = re.search(r"(?:moins de|inferieures? a|en dessous de) (\d+)", t)
            if m: c["prix_max"] = m.group(1)
    if intention == "mes_reservations":
        if re.search(r"annulee?s?", t): c["statut"] = "ANNULEE"
        elif re.search(r"confirmee?s?", t): c["statut"] = "CONFIRMEE"
    return c


_modele = None


def analyser(texte, aujourdhui=None):
    global _modele
    if _modele is None: _modele = joblib.load(oi.MODELES + "/intention.joblib")
    aujourdhui = aujourdhui or date.today()
    probas = _modele.predict_proba([corriger(texte)])[0]            # le modele lit la phrase aux villes corrigees
    k = probas.argmax()
    intention, conf = _modele.classes_[k], float(probas[k])
    if conf < 0.45: intention = "autre"
    return {"intention": intention, "confiance": round(conf, 2), "champs": extraire(texte, intention, aujourdhui)}


if __name__ == "__main__":
    if len(sys.argv) > 1:
        print(analyser(" ".join(sys.argv[1:])))
    else:
        print("Ecris une phrase (ligne vide pour quitter).")
        while True:
            s = input("> ").strip()
            if not s: break
            print("  ", analyser(s))
