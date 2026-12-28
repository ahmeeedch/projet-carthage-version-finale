# assistant_outils.py : rend l'assistant passager plus utile
#   suggerer(texte)        -> autocompletion : corrige les villes, complete le mot en cours, et propose une suite
#                             qui n'ajoute pas ce qui est deja dans la phrase (pas de 3e ville, pas de 2e date...)
#   repondre_donnees(q)    -> « outils » de l'assistant : si la question porte sur des VOLS, un PRIX ou une RESERVATION,
#                             la reponse est calculee a partir des vrais fichiers (data/) au lieu d'etre inventee.
#                             Le LLM reste reserve aux questions sur les regles de la compagnie.
import os
import re
from datetime import datetime
import comprendre as c
import donnees_reelles as dr

COEF = {"Economique": 1.0, "Affaires": 1.8, "Premiere": 2.7}
CLASSES = {"Economique": "Économique", "Affaires": "Affaires", "Premiere": "Première"}
MOTS_DATE = {"demain", "aujourd'hui", "aujourd", "hui", "apres", "apres-demain", "lundi", "mardi", "mercredi", "jeudi",
             "vendredi", "samedi", "dimanche", "prochain", "prochaine", "ce", "cette", "dans", "semaine", "le"} | set(c.MOIS)
MOTS_CLASSE = {"en", "affaires", "affaire", "economique", "eco", "premiere", "business", "classe"}
MOTS_ESCALE = {"direct", "escale", "escales", "sans"}
MOTS_SENS = {"vers", "a", "pour", "de", "depuis", "destination", "au", "d"}
PETITS = {"a", "de", "en", "avec", "le", "la", "un", "une", "et", "du", "d", "les", "des", "pour"}


# ------------------------------------------------------------------ autocompletion
def _module():
    import outils_ia as oi
    ch = os.path.join(oi.MODELES, "meilleur_llm.txt")
    nom = "mini_transformeur" if os.path.exists(ch) and open(ch).read().strip() == "mini_transformeur" else "mini_llm"
    return __import__(nom)


def _interdits(phrase):
    """mots que la suite ne doit pas proposer, car l'information est deja dans la phrase"""
    ch = c.extraire(phrase, "rechercher_vol", datetime.now().date())
    villes = [v for v, _ in c.trouver_villes(phrase)]
    bloques = set(m for m in phrase.split() if m not in PETITS)                 # pas de repetition
    if len(villes) >= 2: bloques |= set(c.VILLES) | MOTS_SENS
    else: bloques |= set(k for k, v in c.VILLES.items() if v in villes)
    if "date" in ch: bloques |= MOTS_DATE
    if "classe" in ch: bloques |= MOTS_CLASSE
    if "escales" in ch: bloques |= MOTS_ESCALE
    if "repas" in ch: bloques.add("repas")
    if "bagages" in ch: bloques |= {"bagage", "bagages"}
    if not phrase.endswith("new"): bloques.add("york")
    return bloques


# mots bien ecrits du domaine : le corpus d'entrainement contient exprès des fautes (« chaneg », « channger »),
# l'autocompletion ne doit jamais les proposer
PROPRES = """je j veux voudrais aimerais peux pouvez reserver reservation reservations reserve annuler annule annulation
changer change siege sieges place places vol vols billet billets prix combien coute coutent tarif bagage bagages valise
repas menu economique affaires premiere classe escale escales direct sans avec pour vers depuis destination demain
aujourd'hui apres prochain prochaine semaine jours jour heures matin soir lundi mardi mercredi jeudi vendredi samedi
dimanche mes mon ma moi un une le la les des du de en au aux et est il y a quel quelle quels quand comment rembourse
remboursement remboursee numero liste attente complet aide afficher voir montrer cherche chercher trouve trouver
partir aller depart arrivee pmr fauteuil assistance supplementaire supplementaires plus moins cher confirmees
annulees confirmee annulee carte embarquement enregistrement""".split()


def _propre(m):
    """faux si le mot ressemble a un mot du domaine sans en etre un (faute du corpus)"""
    if m in PROPRES or m in c.VILLES: return True
    return not any(abs(len(m) - len(p)) <= 2 and p[0] == m[0] and c.distance(m, p) <= (1 if len(p) <= 6 else 2) for p in PROPRES)


def corriger_mot(m):
    """'qunad' -> 'quand', 'reservaton' -> 'reservation' (le mot du domaine le plus proche)"""
    if _propre(m) or any(ch.isdigit() for ch in m): return m
    notes = sorted((c.distance(m, p), p) for p in PROPRES if p[0] == m[0] and abs(len(m) - len(p)) <= 2)
    return notes[0][1] if notes and notes[0][0] <= (1 if len(m) <= 5 else 2) else m


def _est_valeur(m):
    """ville, date ou nombre : l'autocompletion ne les invente jamais (c'est a l'utilisateur de choisir)"""
    return m in c.VILLES or m in MOTS_DATE or m.startswith("[") or any(ch.isdigit() for ch in m)


def suggerer(texte, sortie, max_mots=3, seuil=0.45):
    mod = _module()
    vocab = set(mod.charger()["vocab"])
    fin_espace = texte.endswith(" ")
    mots = c.corriger(texte).split()
    mots = [corriger_mot(m) for m in mots[:-1]] + ([corriger_mot(mots[-1])] if mots and fin_espace else mots[-1:])
    # 1. mot en cours de frappe : « vol de tunis a pa » -> « paris », « mes res » -> « reservations »
    if mots and not fin_espace and mots[-1] not in c.VILLES and (mots[-1] not in vocab or (len(mots) > 1 and mots[-2] in MOTS_SENS)):
        dernier, avant = mots[-1], mots[:-1]
        villes = sorted(k for k in c.VILLES if k.startswith(dernier) and " " not in k and k != dernier)
        if len(villes) > 1:
            for k in villes[:4]: sortie.append("mot\t%s\t%d" % (k, round(100.0 / len(villes))))
            return
        if villes: mots[-1] = villes[0]
        else:
            proba = dict(mod.mots_suivants(" ".join(avant), 2000))          # le mot le plus probable ici...
            cand = sorted(((proba.get(m, 0.0), m) for m in set(PROPRES) | vocab
                           if m.startswith(dernier) and m != dernier and not m.startswith("<") and _propre(m)), reverse=True)
            if cand and dernier not in vocab: mots[-1] = cand[0][1]                # ... parmi les mots bien ecrits
    phrase = " ".join(mots)
    # 2. mots suivants probables, sans ce qui est deja dit (pas de 3e ville, pas de 2e date...)
    bloques = _interdits(phrase)
    for m, p in [(m, p) for m, p in mod.mots_suivants(phrase, 25) if m not in bloques and not m.startswith("[") and _propre(m)][:3]:
        if m != "<fin>" and p >= 0.03: sortie.append("mot\t%s\t%d" % (m, round(100 * p)))
    # 3. completion prudente : seulement les mots presque certains, jamais une ville / date / nombre inventee
    suite = phrase.split()
    for _ in range(max_mots):
        bloques = _interdits(" ".join(suite))
        cand = [(m, p) for m, p in mod.mots_suivants(" ".join(suite), 25) if m not in bloques and (m == "<fin>" or _propre(m))]
        if not cand or cand[0][0] == "<fin>" or cand[0][1] < seuil or _est_valeur(cand[0][0]): break
        suite.append(cand[0][0])
    while len(suite) > len(mots) and suite[-1] in PETITS: suite.pop()           # pas de « avec une » qui pend
    suite = " ".join(suite)
    if suite != c.normaliser(texte).strip(): sortie.append("completion\t" + suite)
    sortie.append("modele\t" + mod.__name__)


# ------------------------------------------------------------------ reponses a partir des donnees
def _h(d): return d.strftime("%d/%m à %H:%M")


def _dt(x): return ("%.2f" % x).replace(".", ",").replace(",00", "") + " DT"


def _places(v, r):
    conf = r[r["statut"] == "CONFIRMEE"].groupby("id_vol").size()
    return {int(i): int(cap) - int(conf.get(i, 0)) for i, cap in zip(v["id"], v["capacite"])}


def _vols(a, r, v, maintenant):
    ch = a["champs"]
    f = v[v["date_depart"] > maintenant]
    if "depart" in ch and "arrivee" in ch: titre = "%s → %s" % (ch["depart"], ch["arrivee"])
    elif "arrivee" in ch: titre = "vers %s" % ch["arrivee"]
    elif "depart" in ch: titre = "au départ de %s" % ch["depart"]
    else: titre = "à venir"
    if "depart" in ch: f = f[f["depart"].str.lower() == ch["depart"].lower()]
    if "arrivee" in ch: f = f[f["arrivee"].str.lower() == ch["arrivee"].lower()]
    if "escales" in ch: f = f[f["escales"] == int(ch["escales"])]
    if len(f) == 0:
        autres = sorted(set(v[(v["date_depart"] > maintenant) & (v["depart"].str.lower() == ch.get("depart", "").lower())]["arrivee"]))
        msg = "Aucun vol %s n'est prévu pour le moment." % titre
        if "depart" in ch and "arrivee" in ch:
            retour = v[(v["date_depart"] > maintenant) & (v["depart"].str.lower() == ch["arrivee"].lower())
                       & (v["arrivee"].str.lower() == ch["depart"].lower())]
            if len(retour): msg += " En revanche, il y a %d vol%s %s → %s." % (len(retour), "s" if len(retour) > 1 else "", ch["arrivee"], ch["depart"])
        if autres: msg += " Depuis %s, vous pouvez aller à : %s." % (ch["depart"], ", ".join(autres))
        return msg
    note = ""
    if "date" in ch:
        jour = datetime.strptime(ch["date"], "%Y-%m-%d").date()
        ce_jour = f[f["date_depart"].dt.date == jour]
        if len(ce_jour): f = ce_jour
        else:
            f = f[f["date_depart"].dt.date >= jour]
            note = " Aucun vol le %s ; voici les suivants." % jour.strftime("%d/%m")
            if len(f) == 0: return "Aucun vol %s le %s ni après." % (titre, jour.strftime("%d/%m"))
    classe = ch.get("classe", "Economique")
    supp = (25 if ch.get("repas") == "oui" else 0) + 30 * int(ch.get("bagages", 0))
    places = _places(v, r)
    f = f.sort_values("date_depart")
    lignes = []
    for _, x in f.head(3).iterrows():
        libre = places.get(int(x["id"]), 0)
        dispo = "complet (liste d'attente possible)" if libre <= 0 else "%d places libres" % libre
        esc = "direct" if x["escales"] == 0 else "%d escale%s" % (x["escales"], "s" if x["escales"] > 1 else "")
        lignes.append("• Vol %d, %s → %s, le %s, %s : %s en %s — %s" % (x["id"], x["depart"], x["arrivee"], _h(x["date_depart"]),
                      esc, _dt(x["prix"] * COEF[classe] + supp), CLASSES[classe], dispo))
    moins = f.loc[f["prix"].idxmin()]
    msg = "J'ai trouvé %d vol%s %s.%s\n%s" % (len(f), "s" if len(f) > 1 else "", titre, note, "\n".join(lignes))
    if not ({"depart", "arrivee", "date"} & set(ch)): msg = "Voici les prochains vols. Précisez la ville de départ, la destination ou la date pour affiner.\n" + "\n".join(lignes)
    if len(f) > 3: msg += "\nLe moins cher : vol %d le %s à %s." % (moins["id"], _h(moins["date_depart"]), _dt(moins["prix"] * COEF[classe] + supp))
    msg += "\nAppuyez sur « Demander » (ou Entrée) pour remplir la recherche avec ces critères."
    return msg


def _prix(a, v):
    ch = a["champs"]
    x = v[v["id"] == int(ch["vol"])]
    if len(x) == 0: return "Le vol %s n'existe pas." % ch["vol"]
    x = x.iloc[0]
    classe = ch.get("classe", "Economique")
    repas, bag = (25 if ch.get("repas") == "oui" else 0), int(ch.get("bagages", 0))
    total = x["prix"] * COEF[classe] + repas + 30 * bag
    detail = "%s × %s (%s)" % (_dt(x["prix"]), ("%g" % COEF[classe]).replace(".", ","), CLASSES[classe])
    if repas: detail += " + repas 25 DT"
    if bag: detail += " + %d bagage%s × 30 DT" % (bag, "s" if bag > 1 else "")
    return "Vol %d %s → %s du %s : %s = %s." % (x["id"], x["depart"], x["arrivee"], _h(x["date_depart"]), detail, _dt(total))


def _annulation(num, r, v, maintenant):
    x = r[r["id"] == num]
    if len(x) == 0: return "Je ne trouve pas la réservation %d." % num
    x = x.iloc[0]
    vol = v[v["id"] == x["id_vol"]].iloc[0]
    if x["statut"] == "ANNULEE": return "La réservation %d est déjà annulée." % num
    h = (vol["date_depart"] - maintenant).total_seconds() / 3600
    if h <= 0: return "Le vol %d de la réservation %d est déjà parti : l'annulation n'est plus possible." % (vol["id"], num)
    pct = 100 if h > 48 else (50 if h >= 24 else 0)
    delai = "%d h" % h if h < 72 else "%d jours" % (h // 24)
    return ("Réservation %d : vol %d %s → %s, départ le %s (dans %s). Si vous annulez maintenant, vous serez remboursé de %d %%, "
            "soit %s sur %s. Pour annuler, ouvrez « Mes réservations »." % (num, vol["id"], vol["depart"], vol["arrivee"],
            _h(vol["date_depart"]), delai, pct, _dt(x["prix"] * pct / 100.0), _dt(x["prix"])))


def repondre_donnees(question):
    """la reponse calculee a partir des fichiers, ou None si la question porte sur les regles (-> LLM)"""
    a = c.analyser(question)
    ch, q = a["champs"], c.normaliser(question)
    m = re.search(r"\b(?:reservation|billet|resa)\s*(?:numero|n|no)?\s*(\d+)\b", q)
    import llm_regles as lr
    criteres = {"depart", "arrivee", "date"} & set(ch)
    if a["intention"] == "rechercher_vol" and (criteres or not lr.regles_utiles(question)): genre = "vols"
    elif a["intention"] == "calculer_prix" and "vol" in ch: genre = "prix"
    elif m and re.search(r"annul|rembours", q) and not re.search(r"\d+\s*(h\b|heures?|jours?)", q): genre = "annulation"
    else: return None
    r, v = dr.tables()
    maintenant = datetime.now()
    if genre == "vols": texte = _vols(a, r, v, maintenant)
    elif genre == "prix": texte = _prix(a, v)
    else: texte = _annulation(int(m.group(1)), r, v, maintenant)
    return texte + "\n\nSource : fichiers de la compagnie (réponse calculée, sans invention ; le LLM sert aux questions sur les règles)."
