#ifndef PASSAGER_H_INCLUDED
#define PASSAGER_H_INCLUDED
#include <stdio.h>
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 1 : gestion des passagers
 * VERSION ENCADRANTS : un seul .h (ce fichier) et un seul .c (passager.c) pour tout le module.
 *   1. back                     structure Passager + fonctions sur passagers.txt
 *   2. espace authentification  connexion + compte suspendu
 *   3. espace administrateur    liste, fiche, statistiques, comptes bloques
 *   4. espace passager          fidelite + profil
 * ui_theme / ui_anim / ui_shell : design commun a tous les modules (fichiers a part).
 */

#define MAX_PASSAGERS 1000

/* fichiers de donnees : dans le dossier d'ou l'on lance ./src/carthage (racine du projet) */
#define FICHIER_PASSAGERS    "data/passagers.txt"
#define FICHIER_RESERVATIONS "data/reservations.txt"
#define FICHIER_NUMEROS "data/correspondance_cin.txt"
typedef struct
{
    int jour, mois, annee;
} Date;

typedef struct
{
    char cin[9];
    char nom[61];
    char prenom[61];
    Date naissance;
    char sexe;
    char nationalite[41];
    char tel[9];
    char email[51];
    int newsletter;
    int points;
    int bloque;
    char motif[201];
    Date date_blocage;
} Passager;

/* ===================== 1. back ===================== */

// le type de retour int indique si la tache a reussi : 1 oui, 0 non, -1 fichier introuvable

// administrateur
int ajouter_passager(char *filename, Passager p);
int modifier_passager(char *filename, char *cin, Passager nouv);
int supprimer_passager(char *filename, char *cin);
Passager chercher_passager(char *filename, char *cin);
int afficher_passagers(char *filename);

// controles de saisie
int verifier_passager(Passager p, char *message);
int cin_valide(char *cin);
int date_valide(Date d);
Date date_du_jour(void);
int calculer_age(Date naissance);

// recherche et tri
int charger_passagers(char *filename, Passager t[], int max);
int rechercher_passagers(char *filename, char *mot, Passager r[]);
void trier_passagers_nom(Passager t[], int n, int croissant);
void afficher_un_passager(Passager p);
int nationalites_passagers(char *filename, char nat[][41], int max);

// espace passager
int modifier_coordonnees(char *filename, char *cin, char *tel, char *email, int newsletter);

// fonction specifique : fidelite
int niveau_passager(int points);
char *nom_niveau(int niveau);
float remise_passager(char *filename, char *cin);
int crediter_points(char *filename, char *cin, float prix_dt);
int debiter_points(char *filename, char *cin, float prix_dt);

// option 1 : statistiques
int statistiques_age(char *filename, int nb[4]);
int statistiques_niveau(char *filename, int nb[4]);
int compter_reservations(char *fichier_reservations, char *cin);
int classement_passagers(char *fichier_passagers, char *fichier_reservations, Passager top[], int nb_resa[], int max);

// option 2 : blocage
int est_bloque(char *filename, char *cin);
int bloquer_passager(char *filename, char *cin, char *motif);
int reactiver_passager(char *filename, char *cin);

/* ===================== 2. espace authentification ===================== */
#define FICHIER_USERS "data/users.txt"   /* identifiant;mot_de_passe;role (admin ou passager) */

/* 1 = identifiant et mot de passe corrects (role rempli), 0 = incorrects, -1 = fichier introuvable */
int  verifier_utilisateur(char *filename, char *login, char *mdp, char *role);

void connexion_ouvrir(void);      /* au démarrage (main.c) */
void connexion_revenir(void);     /* après une déconnexion */
void connexion_valider(void);     /* bouton « Se connecter » ou Entrée dans le mot de passe */
void connexion_focus_mdp(void);   /* Entrée dans l'identifiant */
void bloque_fermer(void);         /* bouton « Retour à la connexion » de window_compte_bloque */

void personnel_ouvrir(char *login);
void personnel_fermer(void);

/* ===================== 3. espace administrateur ===================== */
void     admin_ouvrir(void);
void     admin_fermer(void);                       /* destroy de window_admin */
gboolean admin_touche(GdkEventKey *e);             /* Ctrl+B / Ctrl+T / Ctrl+1..6 / Alt+1..4 */

void admin_onglet(GtkWidget *onglet);              /* clic sur un des 4 onglets */
void admin_recherche(void);
void admin_filtre_nationalite(void);              /* combo box dynamique pas_combo_f_nat */
void admin_trier(gboolean croissant);
void admin_nouveau(void);
void admin_ligne_activee(GtkTreePath *chemin);
void admin_enregistrer(void);
void admin_vider(void);
void admin_supprimer(void);
void admin_bloques_selection(void);
void admin_reactiver(void);
void admin_bloquer(void);

/* ===================== 4. espace passager ===================== */
void     espace_ouvrir(const char *identifiant);   /* CIN du passager connecté */
void     espace_fermer(void);              /* destroy de window_passager */
void     espace_recharger(void);
gboolean espace_touche(GdkEventKey *e);
void     espace_enregistrer_profil(void);

#endif // PASSAGER_H_INCLUDED
