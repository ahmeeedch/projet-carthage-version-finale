# llm_regles.py : aide le petit LLM (0,5 milliard de parametres) a repondre JUSTE.
#   Un modele aussi petit se perd quand on lui donne toutes les regles d'un coup. On fait donc comme les vrais
#   assistants d'entreprise (« RAG » = generation augmentee par recherche) :
#     1. on RETROUVE les 1 ou 2 regles qui concernent la question (recherche par mots-cles) ;
#     2. si la question contient un delai (ex. « 30 heures »), on CALCULE le remboursement en Python (fait exact) ;
#     3. le LLM ne fait que FORMULER la reponse a partir de ces elements, et on affiche la regle utilisee (source).
import os
import re
import unicodedata

ICI = os.path.dirname(os.path.abspath(__file__))
SYNONYMES = {"rembours": "annul", "rate": "rate", "manque": "rate", "loupe": "rate", "place": "siege", "fauteuil": "pmr",
             "handicap": "pmr", "valise": "bagag", "repas": "repas", "manger": "repas", "complet": "attente", "embarquement": "embarq",
             "contact": "client", "telephone": "client", "mail": "client", "prix": "classe", "tarif": "classe", "coute": "classe"}
VIDES = {"les", "des", "une", "est", "pour", "que", "qui", "dans", "avec", "sur", "pas", "plus", "mon", "ton", "son", "mes",
         "vous", "nous", "elle", "suis", "sont", "fait", "faire", "peut", "quoi", "quel", "quelle", "comment", "combien", "avant",
         "vol", "vols", "depart", "passager", "billet", "heures", "jours", "coute", "prix"}


def normaliser(t):
    t = unicodedata.normalize("NFD", t.lower())
    return "".join(c for c in t if unicodedata.category(c) != "Mn")


def racines(texte):
    mots = re.findall(r"[a-z]{3,}", normaliser(texte))
    r = set()
    for m in mots:
        if m in VIDES or m.startswith("reserv"): continue
        r.add(m[:5])                                         # racine : « annule », « annulation » -> « annul »
        for cle, syn in SYNONYMES.items():
            if m.startswith(cle): r.add(syn[:5])
    return r


def lire_regles():
    texte = open(os.path.join(ICI, "llm", "regles_compagnie.txt"), encoding="utf-8").read()
    regles = [l[2:].strip() for l in texte.splitlines() if l.startswith("- ")]
    return regles


def regles_utiles(question, n=2):
    q = racines(question)
    notes = []
    for r in lire_regles():
        score = len(q & racines(r))
        if score > 0: notes.append((score, r))
    notes.sort(key=lambda x: -x[0])
    choisies = [r for s, r in notes[:n] if s >= max(1, notes[0][0] - 1)] if notes else []
    if any("annul" in normaliser(r) for r in choisies) and "annul" in racines(question):    # les 3 regles d'annulation vont ensemble
        choisies = [r for r in lire_regles() if normaliser(r).startswith("annulation")]
    return choisies


def fait_calcule(question):
    """« 30 heures », « 2 jours », « 12h » + annulation -> pourcentage exact de remboursement"""
    q = normaliser(question)
    if not re.search(r"annul|rembours", q): return None
    m = re.search(r"(\d+(?:[.,]\d+)?)\s*(h\b|heures?|jours?)", q)
    if not m: return None
    v = float(m.group(1).replace(",", "."))
    heures = v * 24 if m.group(2).startswith("jour") else v
    pct = 100 if heures > 48 else (50 if heures >= 24 else 0)
    return "Annulation %g heures avant le depart : remboursement de %d %%." % (heures, pct)


def construire_prompt(question):
    regles = regles_utiles(question)
    fait = fait_calcule(question)
    if fait:                                                 # on ne garde que LA regle qui s'applique au delai
        pct = re.search(r"(\d+) %", fait).group(1)
        cle = {"100": "plus de 48", "50": "entre 24 et 48", "0": "moins de 24"}[pct]
        regles = [r for r in lire_regles() if cle in normaliser(r)]
    contexte = "\n".join("- " + r for r in regles) if regles else "(aucune regle ne correspond)"
    if fait: contexte += "\nCalcul exact : " + fait
    systeme = ("Tu es l'assistant de Carthage Airways. Reponds en francais, en 1 ou 2 phrases courtes, "
               "en utilisant SEULEMENT les informations ci-dessous, sans inventer de montant en DT. "
               "Si elles ne suffisent pas, dis de contacter le service client.\n"
               "Informations :\n" + contexte)
    exemple_q = "Combien coute un bagage en plus ?"
    exemple_r = "Chaque bagage supplementaire coute 30 DT."
    prompt = ("<|im_start|>system\n%s<|im_end|>\n<|im_start|>user\n%s<|im_end|>\n<|im_start|>assistant\n%s<|im_end|>\n"
              "<|im_start|>user\n%s<|im_end|>\n<|im_start|>assistant\n" % (systeme, exemple_q, exemple_r, question.strip()))
    return prompt, regles, fait


def nettoyer(texte):
    for fin in ("<|im_end|>", "[end of text]", "<|endoftext|>", "<|im_start|>"): texte = texte.split(fin)[0]
    texte = " ".join(texte.split())
    phrases = re.split(r"(?<=[.!?])\s+", texte)
    return " ".join(phrases[:2]).strip()                     # 2 phrases maximum : un petit modele divague ensuite


def garde_fou(texte, regles, fait, question):
    """refuse une reponse qui contient un nombre absent des regles (ex. un montant invente « 120 DT »)"""
    autorise = set(re.findall(r"\d+", " ".join(regles) + " " + (fait or "") + " " + question))
    inventes = [n for n in re.findall(r"\d+", texte) if n not in autorise]
    communs = racines(texte) & racines(" ".join(regles) + " " + (fait or ""))   # mots importants partages avec la regle
    complete = texte.rstrip().endswith((".", "!", "?"))
    if texte and not inventes and len(communs) >= 2 and complete: return texte
    return "D'apres les regles de Carthage Airways : " + (fait if fait else " ".join(regles))


if __name__ == "__main__":
    for q in ["Si j'annule 30 heures avant le depart, combien suis-je rembourse ?", "j'annule 3 jours avant, je recupere combien ?",
              "que se passe-t-il si je rate mon vol ?", "je suis en fauteuil roulant, c'est payant ?", "combien coute une valise en plus ?",
              "le vol est complet, que faire ?", "quelle est la capitale du japon ?"]:
        p, r, f = construire_prompt(q)
        print(q, "\n   regles :", r, "\n   fait :", f)
    print("hors sujet :", garde_fou("Cela depend de nombreux facteurs tels que la taille de votre voyage.", ["Passager qui rate son vol : le billet n'est pas rembourse ; il peut reserver un autre vol."], None, "si je rate mon vol"))
    print("garde-fou :", garde_fou("Le remboursement de 50% est de 120DT.", [], "Annulation 30 heures avant le depart : remboursement de 50 %.", "j'annule 30 heures avant"))
