#!/usr/bin/env python3
# service_ia.py : le pont entre l'application C (GTK) et les modeles Python.
# L'application lance :  python ia/service_ia.py <commande> [arguments] --sortie FICHIER
# et lit le resultat (une information par ligne, separee par des tabulations) dans FICHIER.
#   admin                           -> risque d'annulation + alertes de chaque reservation, prevision de chaque vol
#   comprendre "phrase"             -> intention + champs (assistant)
#   suggerer "debut de phrase"      -> mots suivants + completion (meilleur mini-LLM)
#   options idPassager idVol classe -> probabilite de prendre repas / bagage
#   revenus                         -> par vol : places, confirmees, risques d'annulation, remplissage prevu (surreservation, prix conseille)
#   expliquer idReservation         -> pourquoi le modele donne ce risque (IA explicable)
#   fraude                          -> carte 2D des reservations (ACP) avec les alertes
#   qr "texte"                      -> matrice du QR code (carte d'embarquement)
#   reentrainer                     -> apprentissage continu du modele d'annulation
#   vocal                           -> enregistre 5 s au micro et transcrit (Vosk, hors ligne)
#   llm "question"                  -> reponse du vrai petit LLM (llama.cpp) a partir des regles de la compagnie
import os
import subprocess
import sys

ICI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, ICI)
import donnees_reelles as dr

NOMS_LISIBLES = {"delai_jours": "réservé longtemps à l'avance", "coef_classe": "classe du billet", "prix": "prix du billet",
                 "escales": "nombre d'escales", "duree_h": "durée du vol", "repas": "repas choisi", "pmr": "assistance PMR",
                 "bagages": "bagages supplémentaires", "nuit": "réservé la nuit", "weekend_res": "réservé le week-end",
                 "jour_depart": "jour du départ", "mois_depart": "mois du départ", "nb_avant": "réservations passées du passager",
                 "taux_annul_passe": "annulations passées du passager", "taux_repas_passe": "habitude de prendre le repas",
                 "bag_moy_passe": "habitude de prendre des bagages"}


def table_complete():
    """reservations reelles + vol + historique du passager + risque d'annulation + caracteristiques d'anomalie"""
    import joblib
    import numpy as np
    import outils_ia as oi
    r, v = dr.tables()
    if len(r) == 0: return None, r, v
    d = oi.table_reservations(r, v).merge(v[["id", "prix"]].rename(columns={"id": "id_vol", "prix": "prix_vol"}), on="id_vol")
    d = d.sort_values(["date_reservation", "id"]).reset_index(drop=True)
    gb = joblib.load(oi.MODELES + "/annulation_gb.joblib")
    d["risque"] = gb.predict_proba(d[oi.FEATURES_ANNULATION].values.astype(float))[:, 1]
    attendu = d["prix_vol"] * d["coef_classe"] + 25.0 * d["repas"] + 30.0 * d["bagages"]
    d["ecart_prix"] = (d["prix"] - attendu).abs() / attendu
    d["minutes_meme_vol"] = d.groupby(["id_passager", "id_vol"])["date_reservation"].diff().dt.total_seconds().div(60).fillna(1e5).clip(upper=1e4)
    d["minutes_depuis_prec"] = d.groupby("id_passager")["date_reservation"].diff().dt.total_seconds().div(60).fillna(1e5).clip(upper=1e4)
    d["log_prec"] = np.log1p(d["minutes_depuis_prec"])
    d["log_meme_vol"] = np.log1p(d["minutes_meme_vol"])
    d["dernier_moment"] = (d["delai_jours"] < 1).astype(int) * d["bagages"]
    iso = joblib.load(oi.MODELES + "/anomalies.joblib")
    d["bizarre"] = iso.predict(d[FEAT_ANOMALIES].values.astype(float)) == -1
    d["raisons"] = [raisons(x) for _, x in d.iterrows()]
    return d, r, v


FEAT_ANOMALIES = ["ecart_prix", "bagages", "dernier_moment", "log_meme_vol", "log_prec"]


def raisons(x):
    rs = []
    if x["ecart_prix"] > 0.10: rs.append("prix incoherent")
    if x["minutes_meme_vol"] < 60: rs.append("doublon")
    elif x["minutes_depuis_prec"] <= 2: rs.append("rafale")
    if x["bagages"] >= 7: rs.append("bagages")
    if x["bizarre"] and not rs: rs.append("profil inhabituel")
    return ", ".join(rs)


def prevision_remplissage(v):
    import json
    import joblib
    import numpy as np
    import pandas as pd
    import outils_ia as oi
    meta = json.load(open(oi.MODELES + "/remplissage_meta.json"))
    rem = joblib.load(oi.MODELES + "/remplissage.joblib")
    X = pd.DataFrame({"prix": v["prix"], "escales": v["escales"], "duree_h": v["duree_h"], "mois": v["date_depart"].dt.month,
                      "jour": v["date_depart"].dt.weekday, "heure": v["date_depart"].dt.hour,
                      "week_end": (v["date_depart"].dt.weekday >= 4).astype(int),
                      "ete_fetes": v["date_depart"].dt.month.isin([6, 7, 8, 12]).astype(int)})
    for ville in meta["villes"]: X["vers_" + ville] = (v["arrivee"] == ville).astype(int)
    return np.clip(rem.predict(X[meta["colonnes"]]), 0, 1)


def cmd_admin(sortie):
    d, r, v = table_complete()
    if d is None:
        sortie.append("erreur\tAucune reservation lisible dans " + dr.dossier()); return
    nb_alertes = 0
    for _, x in d.iterrows():
        nb_alertes += bool(x["raisons"])
        risque = "-" if x["statut"] == "ANNULEE" else "%d" % round(100 * x["risque"])
        sortie.append("R\t%d\t%d\t%d\t%s\t%.2f\t%s\t%s\t%s" % (x["id"], x["id_passager"], x["id_vol"], x["classe"], x["prix"],
                                                            x["statut"], risque, x["raisons"]))
    prev = prevision_remplissage(v)
    conf = r[r["statut"] == "CONFIRMEE"].groupby("id_vol").size()
    pleins = 0
    for (_, x), p in zip(v.iterrows(), prev):
        pleins += p >= 0.85
        sortie.append("V\t%d\t%s - %s\t%s\t%d\t%d" % (x["id"], x["depart"], x["arrivee"], x["date_depart"].strftime("%Y-%m-%d %H:%M"),
                                                   conf.get(x["id"], 0), round(100 * p)))
    actives = d[d["statut"] != "ANNULEE"]
    sortie.append("S\treservations\t%d" % len(d))
    sortie.append("S\trisque_moyen\t%d" % (round(100 * actives["risque"].mean()) if len(actives) else 0))
    sortie.append("S\talertes\t%d" % nb_alertes)
    sortie.append("S\tvols_pleins\t%d" % pleins)


def cmd_revenus(sortie):
    from datetime import datetime
    d, r, v = table_complete()
    prev = prevision_remplissage(v) if len(v) else []
    maintenant = datetime.now()
    for (_, x), p in zip(v.iterrows(), prev):
        jours = (x["date_depart"] - maintenant).total_seconds() / 86400.0
        risques = []
        if d is not None:
            dv = d[(d["id_vol"] == x["id"]) & (d["statut"] != "ANNULEE")]
            risques = ["%.3f" % q for q in dv["risque"]]
        sortie.append("F\t%d\t%s - %s\t%s\t%d\t%d\t%.3f\t%.1f\t%.2f\t%s" % (
            x["id"], x["depart"], x["arrivee"], x["date_depart"].strftime("%Y-%m-%d %H:%M"), x["capacite"], len(risques),
            p, jours, x["prix"], ",".join(risques)))


def cmd_expliquer(id_res, sortie):
    import joblib
    import numpy as np
    import outils_ia as oi
    d, _, _ = table_complete()
    if d is None or int(id_res) not in set(d["id"]):
        sortie.append("erreur\treservation %s introuvable" % id_res); return
    x = d[d["id"] == int(id_res)].iloc[0]
    lr = joblib.load(oi.MODELES + "/annulation_lr.joblib")
    sc, reg = lr.named_steps["standardscaler"], lr.named_steps["logisticregression"]
    F = oi.FEATURES_ANNULATION
    z = (x[F].values.astype(float) - sc.mean_) / sc.scale_
    logit = reg.intercept_[0] + (z * reg.coef_[0]).sum()
    p = 1.0 / (1.0 + np.exp(-logit))
    sortie.append("risque\t%d" % round(100 * x["risque"]))
    sortie.append("risque_lineaire\t%d" % round(100 * p))
    sortie.append("moyenne\t%d" % round(100 / (1 + np.exp(-reg.intercept_[0]))))
    contrib = []
    for i, f in enumerate(F):
        sans = logit - z[i] * reg.coef_[0][i]                    # meme reservation, mais ce facteur a sa valeur moyenne
        delta = p - 1.0 / (1.0 + np.exp(-sans))
        contrib.append((delta, f, x[f]))
    contrib.sort(key=lambda c: -abs(c[0]))
    for delta, f, val in contrib[:6]:
        sortie.append("facteur\t%s\t%s\t%+.1f" % (NOMS_LISIBLES.get(f, f), ("%.2f" % val).rstrip("0").rstrip("."), 100 * delta))


def cmd_fraude(sortie):
    import numpy as np
    from sklearn.decomposition import PCA
    from sklearn.preprocessing import StandardScaler
    d, _, _ = table_complete()
    if d is None or len(d) < 3:
        sortie.append("erreur\tpas assez de reservations pour la carte (il en faut 3)"); return
    X = StandardScaler().fit_transform(d[FEAT_ANOMALIES].values.astype(float) + 1e-9 * np.random.RandomState(0).randn(len(d), len(FEAT_ANOMALIES)))
    acp = PCA(n_components=2).fit(X)
    xy = acp.transform(X)
    sortie.append("variance\t%d" % round(100 * acp.explained_variance_ratio_.sum()))
    garder = np.ones(len(d), bool)
    if len(d) > 3000:                                            # on garde toutes les alertes + un echantillon du reste
        rng = np.random.RandomState(0)
        garder = (d["raisons"] != "").values | (rng.rand(len(d)) < 3000.0 / len(d))
    for (_, x), (a, b), g in zip(d.iterrows(), xy, garder):
        if g: sortie.append("P\t%d\t%.4f\t%.4f\t%s" % (x["id"], a, b, x["raisons"]))


def cmd_qr(texte, sortie):
    import qrcode
    q = qrcode.QRCode(border=0, error_correction=qrcode.constants.ERROR_CORRECT_M)
    q.add_data(texte)
    q.make(fit=True)
    for ligne in q.get_matrix():
        sortie.append("Q\t" + "".join("1" if c else "0" for c in ligne))


def cmd_reentrainer(sortie):
    import apprentissage_continu as ac
    auc, auc_reel, n = ac.reentrainer(afficher=lambda m: None)
    sortie.append("auc\t%.3f" % auc)
    sortie.append("auc_reel\t%s" % (auc_reel or "-"))
    sortie.append("reelles\t%d" % n)
    for h in ac.historique():
        sortie.append("H\t%s\t%s\t%s\t%s" % (h["date"], h["vraies_reservations"], h["auc_test"], h.get("auc_reel_ancien_modele") or "-"))


def cmd_vocal(sortie, secondes=5):
    import json
    import tempfile
    import wave
    modele = os.path.join(ICI, "vocal", "modele")
    if not os.path.isdir(modele):
        sortie.append("erreur\tmodele vocal absent : voir l'etape Vosk du guide (ia/vocal/modele)"); return
    wav = tempfile.mktemp(suffix=".wav")
    try:
        subprocess.run(["arecord", "-q", "-d", str(secondes), "-f", "S16_LE", "-r", "16000", "-c", "1", wav], check=True, timeout=secondes + 5)
    except Exception as e:
        sortie.append("erreur\tmicro indisponible (arecord) : %s" % e); return
    from vosk import KaldiRecognizer, Model, SetLogLevel
    SetLogLevel(-1)
    rec = KaldiRecognizer(Model(modele), 16000)
    with wave.open(wav, "rb") as w:
        while True:
            data = w.readframes(4000)
            if not data: break
            rec.AcceptWaveform(data)
    os.remove(wav)
    sortie.append("texte\t" + json.loads(rec.FinalResult()).get("text", ""))


def cmd_llm(question, sortie):
    import assistant_outils as ao
    donnees = ao.repondre_donnees(question)       # vols, prix, reservation : reponse calculee (outil)
    if donnees:
        sortie.append("reponse\tAssistant (donnees) : " + donnees.replace("\n", "\\n")); return
    import tempfile
    import llm_regles as lr
    dossier = os.path.join(ICI, "llm")
    prog, modele = os.path.join(dossier, "llama.cpp", "main"), os.path.join(dossier, "modele.gguf")
    if not (os.path.exists(prog) and os.path.exists(modele)):
        sortie.append("erreur\tllama.cpp ou le modele est absent : voir l'etape llama.cpp du guide (ia/llm)"); return
    prompt, regles, fait = lr.construire_prompt(question)
    if not regles and not fait:                              # rien dans les regles : on ne laisse pas le modele inventer
        sortie.append("reponse\tJe ne trouve pas cette information dans les regles de Carthage Airways. "
                      "Contactez le service client : service.client@carthage-airways.tn"); return
    fichier = tempfile.mktemp(suffix=".txt")
    open(fichier, "w", encoding="utf-8").write(prompt)
    try:
        res = subprocess.run([prog, "-m", modele, "-f", fichier, "-n", "70", "-c", "768", "-t", "2", "--temp", "0.1",
                              "--repeat-penalty", "1.1", "--no-display-prompt", "--log-disable", "--simple-io",
                              "-r", "<|im_end|>"], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=240)
        texte = lr.garde_fou(lr.nettoyer(res.stdout.decode("utf-8", "replace")), regles, fait, question)
    except subprocess.TimeoutExpired:
        texte = "(le modele a mis trop de temps a repondre)"
    finally:
        os.remove(fichier)
    source = fait if fait else " / ".join(regles)
    if texte.startswith("D'apres les regles"): source = ""          # la regle est deja la reponse : pas de doublon
    sortie.append("reponse\t" + (texte + ("\n\nRegle appliquee : " + source if source else "")).replace("\n", "\\n"))


def cmd_comprendre(texte, sortie):
    import comprendre
    a = comprendre.analyser(texte)
    sortie.append("intention\t" + a["intention"])
    sortie.append("confiance\t%d" % round(100 * a["confiance"]))
    for k, val in a["champs"].items(): sortie.append("%s\t%s" % (k, val))


def cmd_suggerer(texte, sortie):
    import assistant_outils as ao
    ao.suggerer(texte, sortie)                    # villes corrigees, mot en cours complete, suite prudente


def cmd_options(id_passager, id_vol, classe, sortie):
    import joblib
    import json
    import outils_ia as oi
    r, v = dr.tables()
    vol = v[v["id"] == int(id_vol)]
    if len(vol) == 0:
        sortie.append("erreur\tvol inconnu"); return
    vol = vol.iloc[0]
    h = r[r["id_passager"] == int(id_passager)]
    n = len(h)
    feats = {"coef_classe": oi.COEF_CLASSE.get(classe, 1.0), "duree_h": vol["duree_h"], "escales": vol["escales"],
             "prix_vol": vol["prix"], "pmr": int(h["pmr"].max()) if n else 0, "nb_avant": n,
             "taux_repas_passe": (h["repas"].sum() + 1.0) / (n + 2), "bag_moy_passe": (h["bagages"].sum() + 2.0) / (n + 2)}
    ordre = json.load(open(oi.MODELES + "/options_meta.json"))["features"]
    x = [[float(feats[k]) for k in ordre]]
    sortie.append("repas\t%d" % round(100 * joblib.load(oi.MODELES + "/option_repas.joblib").predict_proba(x)[0][1]))
    sortie.append("bagage\t%d" % round(100 * joblib.load(oi.MODELES + "/option_bagages.joblib").predict_proba(x)[0][1]))


def main():
    args = sys.argv[1:]
    fichier = None
    if "--sortie" in args:
        i = args.index("--sortie"); fichier = args[i + 1]; del args[i:i + 2]
    sortie = []
    try:
        cmd = args[0] if args else ""
        if cmd == "admin": cmd_admin(sortie)
        elif cmd == "comprendre": cmd_comprendre(" ".join(args[1:]), sortie)
        elif cmd == "suggerer": cmd_suggerer(" ".join(args[1:]), sortie)
        elif cmd == "options": cmd_options(args[1], args[2], args[3], sortie)
        elif cmd == "revenus": cmd_revenus(sortie)
        elif cmd == "expliquer": cmd_expliquer(args[1], sortie)
        elif cmd == "fraude": cmd_fraude(sortie)
        elif cmd == "qr": cmd_qr(" ".join(args[1:]), sortie)
        elif cmd == "reentrainer": cmd_reentrainer(sortie)
        elif cmd == "vocal": cmd_vocal(sortie)
        elif cmd == "llm": cmd_llm(" ".join(args[1:]), sortie)
        else: sortie.append("erreur\tcommande inconnue : " + cmd)
    except Exception as e:                       # l'application C affiche le message au lieu de planter
        sortie.append("erreur\t%s: %s" % (type(e).__name__, e))
    texte = "\n".join(sortie) + "\n"
    if fichier:
        with open(fichier, "w", encoding="utf-8") as f: f.write(texte)
    else:
        sys.stdout.write(texte)


if __name__ == "__main__":
    main()
