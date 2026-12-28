# tests_ia.py : tests automatiques de la partie IA (lances par « make test »)
#   chaque test affiche OK ou ECHEC ; le code de sortie = nombre d'echecs
import os
import subprocess
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
echecs, total = 0, 0


def verifier(condition, nom):
    global echecs, total
    total += 1
    print(("  OK      " if condition else "  ECHEC   ") + nom)
    if not condition: echecs += 1


def service(*args):
    r = subprocess.run([sys.executable, os.path.join(ICI, "service_ia.py")] + list(args), stdout=subprocess.PIPE, cwd=os.path.dirname(ICI))
    lignes = r.stdout.decode("utf-8").splitlines()
    return lignes, dict(l.split("\t", 1) for l in lignes if "\t" in l)


print("Assistant (comprehension de phrases)")
_, d = service("comprendre", "je veux un vol de tunis vers paris demain en affaires avec repas")
verifier(d.get("intention") == "rechercher_vol", "intention : rechercher un vol")
verifier(d.get("depart") == "Tunis" and d.get("arrivee") == "Paris", "villes de depart et d'arrivee")
verifier(d.get("classe") == "Affaires" and d.get("repas") == "oui", "classe et repas")
_, d = service("comprendre", "annule la reservation 12")
verifier(d.get("intention") == "annuler" and d.get("reservation") == "12", "annulation avec numero")
_, d = service("comprendre", "montre les reservations annulees du passager 1002 de plus de 500 dt")
verifier(d.get("intention") == "filtrer_admin" and d.get("statut") == "ANNULEE" and d.get("prix_min") == "500", "filtre administrateur")
_, d = service("comprendre", "quel temps fait il")
verifier(d.get("intention") == "autre", "phrase hors sujet reconnue")

print("Mini-LLM et transformeur")
import mini_transformeur
verifier(mini_transformeur.verifier_gradients(), "retropropagation du transformeur verifiee numeriquement")
lignes, d = service("suggerer", "annule la")
verifier(any(l.startswith("mot\treservation") for l in lignes), "apres « annule la », le mot propose est « reservation »")
verifier(d.get("completion", "").startswith("annule la reservation"), "completion coherente")

print("Carte d'embarquement")
lignes, _ = service("qr", "CA2001-3-12A-1002")
q = [l[2:] for l in lignes if l.startswith("Q\t")]
verifier(len(q) >= 21 and all(len(x) == len(q) for x in q), "QR code carre (%d x %d)" % (len(q), len(q[0]) if q else 0))

print("Analyses sur les donnees de l'application")
lignes, d = service("admin")
if "erreur" in d:
    print("  (donnees absentes : %s) -> tests sautes" % d["erreur"])
else:
    r = [l.split("\t") for l in lignes if l.startswith("R\t")]
    verifier(len(r) > 0, "risque calcule pour %d reservation(s)" % len(r))
    verifier(all(x[7] == "-" or 0 <= int(x[7]) <= 100 for x in r), "risques entre 0 et 100 %")
    lignes, _ = service("revenus")
    verifier(any(l.startswith("F\t") for l in lignes), "donnees de surreservation par vol")
    lignes, d = service("expliquer", r[0][1])
    verifier("risque" in d and sum(1 for l in lignes if l.startswith("facteur\t")) >= 3, "explication du risque (IA explicable)")
    lignes, d = service("fraude")
    verifier("erreur" in d or any(l.startswith("P\t") for l in lignes), "carte de fraude (ACP)")

print("\n%d tests, %d echec(s)" % (total, echecs))
sys.exit(echecs)
