# patch_assistant.py : branche assistant_outils.py dans le service IA et ajuste 2 lignes du C
import os, re, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def lire(p): return open(os.path.join(R, p), encoding="utf-8").read()
def ecrire(p, s): open(os.path.join(R, p), "w", encoding="utf-8").write(s)
ok = True

# 1. service_ia.py : l'autocompletion passe par assistant_outils.suggerer
s = lire("ia/service_ia.py")
i, j = s.find("def cmd_suggerer(texte, sortie):"), s.find("def cmd_options(")
if i < 0 or j < 0: print("service_ia.py : cmd_suggerer introuvable"); ok = False
else:
    s = s[:i] + ('def cmd_suggerer(texte, sortie):\n'
                 '    import assistant_outils as ao\n'
                 '    ao.suggerer(texte, sortie)                    # villes corrigees, mot en cours complete, suite prudente\n\n\n') + s[j:]
# 2. service_ia.py : le bouton LLM repond d'abord avec les donnees (vols, prix, reservation)
if "ao.repondre_donnees" not in s:
    k = s.find("def cmd_llm(question, sortie):\n")
    if k < 0: print("service_ia.py : cmd_llm introuvable"); ok = False
    else:
        k += len("def cmd_llm(question, sortie):\n")
        s = s[:k] + ('    import assistant_outils as ao\n'
                     '    donnees = ao.repondre_donnees(question)       # vols, prix, reservation : reponse calculee (outil)\n'
                     '    if donnees:\n'
                     '        sortie.append("reponse\\tAssistant (donnees) : " + donnees.replace("\\n", "\\\\n")); return\n') + s[k:]
ecrire("ia/service_ia.py", s)

# 3. llm_regles.py : « reservation » ne suffit plus pour choisir une regle
s = lire("ia/llm_regles.py")
if 'm.startswith("reserv")' not in s:
    if "        if m in VIDES: continue" in s:
        s = s.replace("        if m in VIDES: continue", '        if m in VIDES or m.startswith("reserv"): continue', 1)
        ecrire("ia/llm_regles.py", s)
    else: print("llm_regles.py : ligne VIDES introuvable"); ok = False

# 4. vue_ia.c : Tab accepte aussi une correction de meme longueur (« qunad » -> « quand »)
s = lire("src/vue_ia.c")
a = "a->completion != NULL && strlen(a->completion) > strlen(gtk_entry_get_text(GTK_ENTRY(w)))"
b = "a->completion != NULL && strcmp(a->completion, gtk_entry_get_text(GTK_ENTRY(w))) != 0"
if a in s: ecrire("src/vue_ia.c", s.replace(a, b))
elif b not in s: print("vue_ia.c : condition de la touche Tab introuvable"); ok = False

# 5. vue_passager_plus.c : pas de « LLM : » devant une reponse calculee a partir des donnees
s = lire("src/vue_passager_plus.c")
a = 't = g_strconcat("LLM : ", r ? r : "", NULL);'
b = 't = (r && g_str_has_prefix(r, "Assistant")) ? g_strdup(r) : g_strconcat("LLM : ", r ? r : "", NULL);'
if a in s: ecrire("src/vue_passager_plus.c", s.replace(a, b))
elif b not in s: print("vue_passager_plus.c : ligne LLM introuvable"); ok = False

print("PATCH_ASSISTANT OK" if ok else "PATCH_ASSISTANT INCOMPLET : envoie-moi ce message")
