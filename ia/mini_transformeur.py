# mini_transformeur.py : MINI-LLM AMELIORE - un petit TRANSFORMEUR ecrit a la main en numpy.
#   Difference avec mini_llm.py : au lieu de regarder seulement les 3 derniers mots, chaque mot peut « regarder »
#   tous les mots precedents de la phrase grace au mecanisme d'ATTENTION (le coeur de GPT).
#   Architecture : embeddings + positions -> 1 couche d'attention causale -> petit reseau (MLP) -> softmax.
#   python mini_transformeur.py verifier     -> verifie la retropropagation (gradient numerique)
#   python mini_transformeur.py entrainer    -> apprend, compare avec mini_llm, enregistre modeles/mini_transformeur.npz
#   python mini_transformeur.py "je veux un" -> autocompletion
import sys
import time
import numpy as np
import mini_llm as ml
import outils_ia as oi

T_MAX, DIM, CACHE = 16, 32, 64
FICHIER = oi.MODELES + "/mini_transformeur.npz"


def initialiser(V, rng, dim=DIM, cache=CACHE, tmax=T_MAX):
    s = 1.0 / np.sqrt(dim)
    return {"E": rng.randn(V, dim) * 0.1, "P": rng.randn(tmax, dim) * 0.1,
            "Wq": rng.randn(dim, dim) * s, "Wk": rng.randn(dim, dim) * s, "Wv": rng.randn(dim, dim) * s, "Wo": rng.randn(dim, dim) * s,
            "W1": rng.randn(dim, cache) * s, "b1": np.zeros(cache), "W2": rng.randn(cache, dim) / np.sqrt(cache), "b2": np.zeros(dim),
            "Wout": rng.randn(dim, V) * s, "bout": np.zeros(V)}


def softmax(z, axe=-1):
    z = z - z.max(axis=axe, keepdims=True)
    e = np.exp(z)
    return e / e.sum(axis=axe, keepdims=True)


def propager(P, X):
    """X : (B, T) indices de mots. Renvoie les probabilites (B, T, V) et un cache pour la retropropagation."""
    B, T = X.shape
    d = P["E"].shape[1]
    h0 = P["E"][X] + P["P"][:T]
    Q, K, Vv = h0 @ P["Wq"], h0 @ P["Wk"], h0 @ P["Wv"]
    S = Q @ K.transpose(0, 2, 1) / np.sqrt(d)
    S = S + np.triu(np.full((T, T), -1e9), 1)                 # masque causal : un mot ne voit pas les mots suivants
    A = softmax(S)                                             # poids d'attention
    C = A @ Vv
    h1 = h0 + C @ P["Wo"]                                      # connexion residuelle
    U = np.tanh(h1 @ P["W1"] + P["b1"])
    h2 = h1 + U @ P["W2"] + P["b2"]
    Pr = softmax(h2 @ P["Wout"] + P["bout"])
    return Pr, (X, h0, Q, K, Vv, A, C, h1, U, h2)


def perte_et_gradients(P, X, Y, M):
    Pr, (X, h0, Q, K, Vv, A, C, h1, U, h2) = propager(P, X)
    B, T = X.shape
    d = P["E"].shape[1]
    n = M.sum()
    bb, tt = np.meshgrid(np.arange(B), np.arange(T), indexing="ij")
    perte = -(np.log(Pr[bb, tt, Y] + 1e-12) * M).sum() / n
    G = {}
    dL = Pr.copy(); dL[bb, tt, Y] -= 1; dL *= (M / n)[:, :, None]
    G["Wout"] = np.einsum("btd,btv->dv", h2, dL); G["bout"] = dL.sum((0, 1))
    dh2 = dL @ P["Wout"].T
    G["W2"] = np.einsum("bth,btd->hd", U, dh2); G["b2"] = dh2.sum((0, 1))
    dZ1 = (dh2 @ P["W2"].T) * (1 - U ** 2)
    G["W1"] = np.einsum("btd,bth->dh", h1, dZ1); G["b1"] = dZ1.sum((0, 1))
    dh1 = dh2 + dZ1 @ P["W1"].T
    G["Wo"] = np.einsum("btd,bte->de", C, dh1)
    dC = dh1 @ P["Wo"].T
    dA = dC @ Vv.transpose(0, 2, 1)
    dVv = A.transpose(0, 2, 1) @ dC
    dS = A * (dA - (dA * A).sum(-1, keepdims=True)) / np.sqrt(d)   # derivee du softmax de l'attention
    dQ, dK = dS @ K, dS.transpose(0, 2, 1) @ Q
    G["Wq"] = np.einsum("btd,bte->de", h0, dQ); G["Wk"] = np.einsum("btd,bte->de", h0, dK); G["Wv"] = np.einsum("btd,bte->de", h0, dVv)
    dh0 = dh1 + dQ @ P["Wq"].T + dK @ P["Wk"].T + dVv @ P["Wv"].T
    G["E"] = np.zeros_like(P["E"]); np.add.at(G["E"], X, dh0)
    G["P"] = np.zeros_like(P["P"]); G["P"][:T] = dh0.sum(0)
    return perte, G


def verifier_gradients():
    """compare la retropropagation ecrite a la main avec une derivee numerique (f(x+e) - f(x-e)) / 2e"""
    rng = np.random.RandomState(1)
    P = initialiser(7, rng, dim=4, cache=5, tmax=5)
    X = rng.randint(0, 7, (2, 5)); Y = rng.randint(0, 7, (2, 5)); M = np.ones((2, 5)); M[1, 3:] = 0
    _, G = perte_et_gradients(P, X, Y, M)
    pire = 0.0
    for nom in P:
        for idx in [tuple(rng.randint(0, s) for s in P[nom].shape) for _ in range(4)]:
            old = P[nom][idx]
            P[nom][idx] = old + 1e-5; l1, _ = perte_et_gradients(P, X, Y, M)
            P[nom][idx] = old - 1e-5; l2, _ = perte_et_gradients(P, X, Y, M)
            P[nom][idx] = old
            num = (l1 - l2) / 2e-5
            err = abs(num - G[nom][idx]) / max(1e-8, abs(num) + abs(G[nom][idx]))
            pire = max(pire, err)
    print("erreur relative maximale entre gradient calcule et gradient numerique : %.2e" % pire)
    print("retropropagation CORRECTE" if pire < 1e-4 else "ATTENTION : gradient faux")
    return pire < 1e-4


def preparer(phrases, index):
    """chaque phrase -> entree [<debut>, m1, ..., mn] et cible [m1, ..., mn, <fin>]"""
    seqs = []
    for p in phrases:
        ids = [index[ml.DEBUT]] + [index.get(m, index[ml.INCONNU]) for m in p] + [index[ml.FIN]]
        seqs.append(ids[:T_MAX + 1])
    return seqs


def lot(seqs, fin):
    T = max(len(s) for s in seqs) - 1
    X = np.full((len(seqs), T), fin); Y = np.full((len(seqs), T), fin); M = np.zeros((len(seqs), T))
    for i, s in enumerate(seqs):
        X[i, :len(s) - 1] = s[:-1]; Y[i, :len(s) - 1] = s[1:]; M[i, :len(s) - 1] = 1
    return X, Y, M


def evaluer(P, seqs, fin):
    X, Y, M = lot(seqs, fin)
    Pr, _ = propager(P, X)
    B, T = X.shape
    bb, tt = np.meshgrid(np.arange(B), np.arange(T), indexing="ij")
    perte = -(np.log(Pr[bb, tt, Y] + 1e-12) * M).sum() / M.sum()
    top1 = ((Pr.argmax(-1) == Y) * M).sum() / M.sum()
    return perte, top1


def entrainer(epoques=12, taille_lot=64, pas=0.004):
    rng = np.random.RandomState(0)
    phrases = ml.corriger_phrases(ml.lire_phrases())
    rng.shuffle(phrases)                                       # meme melange que mini_llm.py -> meme jeu de test
    vocab = ml.construire_vocabulaire(phrases)
    index = {m: i for i, m in enumerate(vocab)}
    coupe = int(len(phrases) * 0.9)
    sa, st = preparer(phrases[:coupe], index), preparer(phrases[coupe:], index)
    fin = index[ml.FIN]
    P = initialiser(len(vocab), rng)
    print("vocabulaire : %d mots | parametres : %d" % (len(vocab), sum(p.size for p in P.values())))
    Mo = {k: np.zeros_like(v) for k, v in P.items()}; Ro = {k: np.zeros_like(v) for k, v in P.items()}
    t, meilleure = 0, (9e9, None, 0)
    for ep in range(1, epoques + 1):
        debut = time.time()
        ordre = rng.permutation(len(sa))
        for k in range(0, len(ordre), taille_lot):
            X, Y, M = lot([sa[i] for i in ordre[k:k + taille_lot]], fin)
            _, G = perte_et_gradients(P, X, Y, M)
            t += 1
            for n in P:                                            # optimiseur Adam
                Mo[n] = 0.9 * Mo[n] + 0.1 * G[n]; Ro[n] = 0.999 * Ro[n] + 0.001 * G[n] ** 2
                P[n] -= pas * (Mo[n] / (1 - 0.9 ** t)) / (np.sqrt(Ro[n] / (1 - 0.999 ** t)) + 1e-8)
        perte, top1 = evaluer(P, st, fin)
        print("epoque %2d | perte test %.3f | perplexite %5.2f | mot suivant devine : %.0f %% | %.0fs" % (ep, perte, np.exp(perte), 100 * top1, time.time() - debut))
        if perte < meilleure[0]: meilleure = (perte, {k: v.copy() for k, v in P.items()}, ep)
    print("on garde l'epoque %d" % meilleure[2])
    np.savez(FICHIER, vocab=np.array(vocab), **meilleure[1])
    # comparaison honnete avec le mini-LLM a 3 mots, sur les memes phrases de test (meme cible : tous les mots + <fin>)
    Pm = ml.charger()
    Xt, Yt = ml.exemples(phrases[coupe:], index)
    _, _, St = ml.propager(Pm, Xt)
    perte_ml = -np.log(St[np.arange(len(Yt)), Yt] + 1e-12).mean()
    print("\nCOMPARAISON sur les memes phrases de test :")
    print("  mini_llm (3 mots de contexte)     perplexite %.2f" % np.exp(perte_ml))
    print("  mini_transformeur (attention)     perplexite %.2f" % np.exp(meilleure[0]))
    gagnant = "mini_transformeur" if meilleure[0] < perte_ml else "mini_llm"
    open(oi.MODELES + "/meilleur_llm.txt", "w").write(gagnant + "\n")
    print("  -> l'autocompletion utilisera :", gagnant)


_P = None


def charger():
    global _P
    if _P is None:
        z = np.load(FICHIER)
        _P = {k: z[k] for k in z.files if k != "vocab"}
        _P["vocab"] = list(z["vocab"]); _P["index"] = {m: i for i, m in enumerate(_P["vocab"])}
    return _P


def _probas(ids):
    P = charger()
    ids = ids[-T_MAX:]
    Pr, _ = propager(P, np.array([ids]))
    return Pr[0, -1]


def mots_suivants(debut_phrase, n=5):
    P = charger(); idx = P["index"]
    ids = [idx[ml.DEBUT]] + [idx.get(ml.jeton(m), idx[ml.INCONNU]) for m in debut_phrase.lower().split()]
    p = _probas(ids)
    ordre = np.argsort(-p)
    return [(P["vocab"][i], float(p[i])) for i in ordre if P["vocab"][i] not in (ml.DEBUT, ml.INCONNU)][:n]


def completer(debut_phrase, max_mots=10, temperature=0.0, graine=None):
    P = charger(); idx = P["index"]; rng = np.random.RandomState(graine)
    mots = debut_phrase.lower().split()
    ids = [idx[ml.DEBUT]] + [idx.get(ml.jeton(m), idx[ml.INCONNU]) for m in mots]
    for _ in range(max_mots):
        p = _probas(ids).copy(); p[idx[ml.DEBUT]] = p[idx[ml.INCONNU]] = 0
        if temperature > 0:
            p = p ** (1.0 / temperature); p /= p.sum(); i = rng.choice(len(p), p=p)
        else:
            i = int(p.argmax())
        if i == idx[ml.FIN]: break
        ids.append(i); mots.append(P["vocab"][i])
    return " ".join(mots)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "verifier":
        verifier_gradients()
    elif len(sys.argv) > 1 and sys.argv[1] == "entrainer":
        if verifier_gradients(): entrainer()
    elif len(sys.argv) > 1:
        debut = " ".join(sys.argv[1:])
        print("mots suivants probables :", ", ".join("%s (%.0f %%)" % (m, 100 * p) for m, p in mots_suivants(debut)))
        print("completion la plus probable :", completer(debut))
        for g in range(3): print("variante %d :" % (g + 1), completer(debut, temperature=0.8, graine=g))
