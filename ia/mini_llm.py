# mini_llm.py : IDEE 5 (3/3) - un MINI MODELE DE LANGAGE ecrit a la main en numpy (aucune bibliotheque de deep learning)
#   Il lit les 3 mots precedents et predit le mot suivant (architecture de Bengio 2003 : embeddings + couche cachee + softmax).
#   python mini_llm.py entrainer        -> apprend sur data/phrases.csv, enregistre modeles/mini_llm.npz
#   python mini_llm.py "je veux un"     -> propose des fins de phrase (autocompletion)
import csv
import difflib
import re
import sys
import time
import numpy as np
import outils_ia as oi

CONTEXTE, DIM, CACHE = 3, 32, 128            # 3 mots de contexte, vecteurs de 32 nombres, 128 neurones caches
DEBUT, FIN, INCONNU = "<debut>", "<fin>", "<?>"
NOMBRE, SIEGE = "[numero]", "[siege]"                       # on ne fait pas apprendre des numeros precis
FICHIER = oi.MODELES + "/mini_llm.npz"


def jeton(m):
    if re.fullmatch(r"\d+", m): return NOMBRE
    if re.fullmatch(r"\d{1,2}[a-f]", m): return SIEGE
    return m


def lire_phrases():
    with open(oi.DATA + "/phrases.csv") as f:
        return [[jeton(m) for m in ligne["texte"].split()] for ligne in csv.DictReader(f)]


def corriger_phrases(phrases, frequent=15):
    """les phrases d'entrainement contiennent des fautes : on remplace chaque mot rare par le mot frequent le plus proche"""
    compte = {}
    for p in phrases:
        for m in p: compte[m] = compte.get(m, 0) + 1
    bons = [m for m, n in compte.items() if n >= frequent]
    corr = {}
    for m in compte:
        if compte[m] >= frequent: corr[m] = m
        else:
            proche = difflib.get_close_matches(m, bons, n=1, cutoff=0.8)
            corr[m] = proche[0] if proche else m
    return [[corr[m] for m in p] for p in phrases]


def construire_vocabulaire(phrases, minimum=3):
    compte = {}
    for p in phrases:
        for m in p: compte[m] = compte.get(m, 0) + 1
    mots = sorted(m for m, n in compte.items() if n >= minimum)
    return [DEBUT, FIN, INCONNU] + mots


def exemples(phrases, index):
    X, Y = [], []
    for p in phrases:
        ids = [index[DEBUT]] * CONTEXTE + [index.get(m, index[INCONNU]) for m in p] + [index[FIN]]
        for i in range(CONTEXTE, len(ids)):
            X.append(ids[i - CONTEXTE:i]); Y.append(ids[i])
    return np.array(X), np.array(Y)


def propager(P, X):
    E = P["E"][X].reshape(len(X), CONTEXTE * DIM)          # on colle les 3 vecteurs de mots
    H = np.tanh(E @ P["W1"] + P["b1"])                      # couche cachee
    Z = H @ P["W2"] + P["b2"]                               # un score par mot du vocabulaire
    Z = Z - Z.max(axis=1, keepdims=True)
    S = np.exp(Z); S /= S.sum(axis=1, keepdims=True)        # softmax : des probabilites
    return E, H, S


def entrainer(epoques=10, lot=128, pas=0.003):
    rng = np.random.RandomState(0)
    phrases = corriger_phrases(lire_phrases())
    rng.shuffle(phrases)
    vocab = construire_vocabulaire(phrases)
    index = {m: i for i, m in enumerate(vocab)}
    V = len(vocab)
    coupe = int(len(phrases) * 0.9)
    Xa, Ya = exemples(phrases[:coupe], index)
    Xt, Yt = exemples(phrases[coupe:], index)
    print("vocabulaire : %d mots | exemples : %d pour apprendre, %d pour tester" % (V, len(Ya), len(Yt)))
    P = {"E": rng.randn(V, DIM) * 0.1,
         "W1": rng.randn(CONTEXTE * DIM, CACHE) / np.sqrt(CONTEXTE * DIM), "b1": np.zeros(CACHE),
         "W2": rng.randn(CACHE, V) / np.sqrt(CACHE), "b2": np.zeros(V)}
    print("parametres a apprendre : %d" % sum(p.size for p in P.values()))
    M = {k: np.zeros_like(v) for k, v in P.items()}          # optimiseur Adam (moments)
    R = {k: np.zeros_like(v) for k, v in P.items()}
    t, meilleure = 0, (9e9, None)
    for ep in range(1, epoques + 1):
        debut = time.time()
        ordre = rng.permutation(len(Ya))
        for k in range(0, len(ordre), lot):
            b = ordre[k:k + lot]
            X, Y = Xa[b], Ya[b]
            E, H, S = propager(P, X)
            dZ = S; dZ[np.arange(len(Y)), Y] -= 1; dZ /= len(Y)          # derivee de l'entropie croisee
            G = {"W2": H.T @ dZ, "b2": dZ.sum(0)}
            dH = (dZ @ P["W2"].T) * (1 - H ** 2)                          # retropropagation a travers tanh
            G["W1"] = E.T @ dH; G["b1"] = dH.sum(0)
            dE = (dH @ P["W1"].T).reshape(len(X), CONTEXTE, DIM)
            G["E"] = np.zeros_like(P["E"]); np.add.at(G["E"], X, dE)
            t += 1
            for n in P:
                M[n] = 0.9 * M[n] + 0.1 * G[n]
                R[n] = 0.999 * R[n] + 0.001 * G[n] ** 2
                P[n] -= pas * (M[n] / (1 - 0.9 ** t)) / (np.sqrt(R[n] / (1 - 0.999 ** t)) + 1e-8)
        _, _, St = propager(P, Xt)
        perte = -np.log(St[np.arange(len(Yt)), Yt] + 1e-12).mean()
        top1 = (St.argmax(1) == Yt).mean()
        top3 = (np.argsort(-St, 1)[:, :3] == Yt[:, None]).any(1).mean()
        print("epoque %2d | perte test %.3f | perplexite %6.1f | mot suivant devine : %.0f %% (dans le top 3 : %.0f %%) | %.0fs"
              % (ep, perte, np.exp(perte), 100 * top1, 100 * top3, time.time() - debut))
        if perte < meilleure[0]: meilleure = (perte, {k: v.copy() for k, v in P.items()}, ep)
    print("on garde l'epoque %d (la meilleure sur le test, avant le sur-apprentissage)" % meilleure[2])
    P = meilleure[1]
    np.savez(FICHIER, vocab=np.array(vocab), **P)
    print("modele enregistre :", FICHIER)


_P = None


def charger():
    global _P
    if _P is None:
        z = np.load(FICHIER)
        _P = {k: z[k] for k in ("E", "W1", "b1", "W2", "b2")}
        _P["vocab"] = list(z["vocab"]); _P["index"] = {m: i for i, m in enumerate(_P["vocab"])}
    return _P


def mots_suivants(debut_phrase, n=5):
    """les n mots les plus probables apres le debut de phrase"""
    P = charger(); idx = P["index"]
    ids = [idx[DEBUT]] * CONTEXTE + [idx.get(jeton(m), idx[INCONNU]) for m in debut_phrase.lower().split()]
    _, _, S = propager(P, np.array([ids[-CONTEXTE:]]))
    ordre = np.argsort(-S[0])
    return [(P["vocab"][i], float(S[0][i])) for i in ordre if P["vocab"][i] not in (DEBUT, INCONNU)][:n]


def completer(debut_phrase, max_mots=10, temperature=0.0, graine=None):
    """complete la phrase mot par mot ; temperature 0 = toujours le plus probable"""
    P = charger(); idx = P["index"]; rng = np.random.RandomState(graine)
    mots = debut_phrase.lower().split()
    ids = [idx[DEBUT]] * CONTEXTE + [idx.get(jeton(m), idx[INCONNU]) for m in mots]
    for _ in range(max_mots):
        _, _, S = propager(P, np.array([ids[-CONTEXTE:]]))
        p = S[0].copy(); p[idx[DEBUT]] = p[idx[INCONNU]] = 0
        if temperature > 0:
            p = p ** (1.0 / temperature); p /= p.sum(); i = rng.choice(len(p), p=p)
        else:
            i = int(p.argmax())
        if i == idx[FIN]: break
        ids.append(i); mots.append(P["vocab"][i])
    return " ".join(mots)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "entrainer":
        entrainer()
    elif len(sys.argv) > 1:
        debut = " ".join(sys.argv[1:])
        print("mots suivants probables :", ", ".join("%s (%.0f %%)" % (m, 100 * p) for m, p in mots_suivants(debut)))
        print("completion la plus probable :", completer(debut))
        for g in range(3): print("variante %d :" % (g + 1), completer(debut, temperature=0.8, graine=g))
