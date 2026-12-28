# entrainer_intention.py : IDEE 5 (1/3) - le modele qui comprend l'INTENTION d'une phrase
import joblib
import pandas as pd
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import accuracy_score
from sklearn.model_selection import train_test_split
from sklearn.pipeline import make_pipeline, make_union
from sklearn.svm import LinearSVC
from sklearn.calibration import CalibratedClassifierCV
import outils_ia as oi

# phrases ECRITES A LA MAIN, jamais vues par le modele : c'est le vrai test
TEST_MANUEL = [
    ("salut, je cherche un billet pour rome vendredi", "rechercher_vol"),
    ("des avions pour istanbul la semaine prochaine ?", "rechercher_vol"),
    ("je pars de djerba pour paris le 20 decembre en affaires", "rechercher_vol"),
    ("y'a un vol direct tunis londres demain", "rechercher_vol"),
    ("billet d'avion monastir lyon", "rechercher_vol"),
    ("ou sont mes billets deja payes", "mes_reservations"),
    ("je voudrais consulter mes reservations", "mes_reservations"),
    ("est ce que ma reservation est confirmee", "mes_reservations"),
    ("je ne peux plus voyager, annule ma reservation 14", "annuler"),
    ("annulez la numero 7 svp", "annuler"),
    ("je veux me faire rembourser la reservation 230", "annuler"),
    ("j'aimerais etre assis en 18F", "changer_siege"),
    ("changez ma place pour la 5B", "changer_siege"),
    ("ca fait combien le vol 2101 en premiere", "calculer_prix"),
    ("quel tarif pour le vol 2004 avec deux bagages", "calculer_prix"),
    ("montre les reservations annulees du passager 1001", "filtrer_admin"),
    ("je veux voir les reservations en affaires de plus de 700 dt", "filtrer_admin"),
    ("liste des reservations confirmees pour le vol 2001", "filtrer_admin"),
    ("comment je fais pour reserver ?", "aide"),
    ("que sais tu faire", "aide"),
    ("bonjour", "autre"),
    ("merci c'est gentil", "autre"),
    ("tu aimes le cinema ?", "autre"),
    ("quelle heure est il", "autre"),
]

d = pd.read_csv(oi.DATA + "/phrases.csv")
Xa, Xt, ya, yt = train_test_split(d["texte"], d["intention"], test_size=0.2, random_state=1, stratify=d["intention"])


def vectoriseur():
    return make_union(TfidfVectorizer(analyzer="word", ngram_range=(1, 2), sublinear_tf=True),
                      TfidfVectorizer(analyzer="char_wb", ngram_range=(2, 4), sublinear_tf=True))


modeles = {"Regression logistique": make_pipeline(vectoriseur(), LogisticRegression(C=20, max_iter=2000)),
           "SVM lineaire (calibre)": make_pipeline(vectoriseur(), CalibratedClassifierCV(LinearSVC(C=1.0), cv=3))}
mt, it = zip(*TEST_MANUEL)
meilleur, score_max = None, -1.0
for nom, m in modeles.items():
    m.fit(Xa, ya)
    s1 = accuracy_score(yt, m.predict(Xt))
    s2 = accuracy_score(it, m.predict(list(mt)))
    print("%-24s phrases generees : %.3f | phrases ecrites a la main : %.3f" % (nom, s1, s2))
    if s2 + s1 > score_max: meilleur, score_max, nom_m = m, s2 + s1, nom

print("\nmodele retenu :", nom_m)
meilleur.fit(d["texte"], d["intention"])                     # reentraine sur toutes les phrases
print("Erreurs sur les phrases ecrites a la main :")
rate = 0
for t, i in TEST_MANUEL:
    p = meilleur.predict([t])[0]
    if p != i:
        rate += 1
        print("  '%s' -> %s (attendu : %s)" % (t, p, i))
if rate == 0: print("  aucune")
joblib.dump(meilleur, oi.MODELES + "/intention.joblib")
print("\nmodele enregistre dans", oi.MODELES)
