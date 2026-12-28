# Carthage Airways · Module 1 « Gestion des passagers » · VERSION ENCADRANTS

**Un seul `.c`, un seul `.h`, un seul `callbacks.c`** pour tout le module.

Projet Glade 2 (GTK 2.24, Ubuntu 18). **Front et back sont branchés** : les écrans lisent et écrivent `passagers.txt`.

## Compiler et lancer

```sh
cd v1_un_seul_fichier
make -f Makefile.simple          # ou : chmod +x autogen.sh && ./autogen.sh && make
./src/carthage                   # TOUJOURS depuis ce dossier (les .txt y sont) ; --nuit pour le thème Nuit
```

| Identifiant | Mot de passe | Écran ouvert |
|---|---|---|
| `admin` | `admin123` | Administration, page Passagers |
| un CIN de `passagers.txt` (ex. `22950174`) | `1234` | Espace passager |
| un CIN bloqué (ex. `16984302`) | `1234` | Fenêtre « Compte suspendu » avec motif et date |

`users.txt` est **provisoire** (format `identifiant;mot_de_passe;role`) : il sera remplacé par ton `auth.c` / `users.txt`.

## Fichiers de données (dans ce dossier)

| Fichier | Contenu |
|---|---|
| `passagers.txt` | 1 ligne par passager, champs séparés par `;` (13 champs, format du back) |
| `reservations.txt` | utilisé seulement pour le classement des statistiques (`compter_reservations`) |
| `users.txt` | comptes de connexion (provisoire) |

## Fichiers du code (`src/`)

| Fichier | Rôle |
|---|---|
| **`passager.h`** | la structure `Passager` + **tous** les prototypes du module (back et 3 espaces) |
| **`passager.c`** | tout le module, en 4 parties repérées par des bandeaux `####` : 1. back · 2. espace authentification · 3. espace administrateur · 4. espace passager |
| **`callbacks.c`** | une fonction par signal Glade ; chacune appelle une fonction de `passager.c` |
| `main.c`, `interface.c/.h`, `support.c/.h`, `callbacks.h` | générés par Glade 2 |
| `ui_theme.c`, `ui_anim.c`, `ui_shell.c` | design commun à tous les modules (couleurs, animations, menu) — ne font pas partie du module 1 |

`src/Makefile.am` : `main.c support.c interface.c callbacks.c ui_theme.c ui_anim.c ui_shell.c passager.c` (+ les `.h`).

## Ce que fait chaque bouton

| Écran | Bouton / widget | Fonction du back appelée |
|---|---|---|
| Connexion | Se connecter | `verifier_utilisateur` (users.txt) puis `chercher_passager` (bloqué → fenêtre suspendue) |
| Admin · Liste | recherche, A→Z / Z→A | `rechercher_passagers`, `trier_passagers_nom` |
| Admin · Liste | filtre Nationalité (**combo dynamique**) | `nationalites_passagers` |
| Admin · Liste | double-clic sur une ligne | `chercher_passager` → fiche remplie, CIN grisé |
| Admin · Fiche | Enregistrer | `verifier_passager` puis `ajouter_passager` ou `modifier_passager` |
| Admin · Fiche | Supprimer (avec confirmation) | `supprimer_passager` |
| Admin · Statistiques | (à l'ouverture de l'onglet) | `statistiques_age`, `statistiques_niveau`, `classement_passagers` |
| Admin · Comptes bloqués | Bloquer / Réactiver | `bloquer_passager`, `reactiver_passager` |
| Passager · Fidélité | (à l'ouverture) | `chercher_passager`, `niveau_passager`, `nom_niveau` |
| Passager · Profil | Enregistrer | `modifier_coordonnees` (+ nationalité par `modifier_passager`) |

## Après un « Construire » dans Glade 2

Glade réécrit `interface.c` et ajoute les nouveaux callbacks à la fin de `callbacks.c` sans toucher au reste.
Vérifier ensuite que `src/Makefile.am` contient bien la liste ci-dessus (Glade peut la réécrire), puis `./autogen.sh` et `make`.

Raccourcis : `Ctrl+B` replier le menu · `Ctrl+T` Jour / Nuit · `Ctrl+1…6` changer de page · `Alt+1…4` onglets de l'admin.
