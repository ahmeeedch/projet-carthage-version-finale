#ifndef PERSONNEL_H_INCLUDED
#define PERSONNEL_H_INCLUDED
#include <stdio.h>
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 4 : gestion du personnel navigant
 * Un seul .h (ce fichier) et un seul .c (personnel.c) pour tout le module.
 *   1. back                     structures + fonctions sur les fichiers .txt
 *   2. espace administrateur    liste, fiche, statistiques, licences
 *   3. espace personnel         planning, vols disponibles, profil
 * ui_theme / ui_anim / ui_shell : design commun a tous les modules (fichiers a part).
 */

#define MAX_MEMBRES 500
#define MAX_VOLS_PER 500
#define JOURS_ALERTE 60        /* licence "a renouveler" si elle expire dans 60 jours ou moins */
#define NB_POSTES 4            /* pilote, copilote, chef de cabine, hotesse/steward */
#define NB_BASES 4             /* Tunis, Monastir, Djerba, Sfax */

/* Fichiers de donnees. A la fusion, le Makefile peut donner d'autres chemins (-DFICHIER_VOLS=...). */
#ifndef FICHIER_PERSONNEL
#define FICHIER_PERSONNEL    "data/personnel.txt"
#endif
#ifndef FICHIER_VOLS
#define FICHIER_VOLS         "data/vols.txt"           /* fichier commun aux modules 2, 3, 4 et 6 (lu seulement ici) */
#endif
#ifndef FICHIER_AFFECTATIONS
#define FICHIER_AFFECTATIONS "data/affectations.txt"   /* matricule;id_vol */
#endif

typedef struct
{
    int jour, mois, annee;
} DatePer;

typedef struct
{
    char matricule[7];         /* cle unique : PN + 4 chiffres */
    char nom[31];
    char prenom[31];
    DatePer naissance;
    char sexe;                 /* H ou F */
    char poste[21];            /* Pilote, Copilote, Chef de cabine, Hotesse, Steward */
    char base[21];
    char tel[9];
    char email[51];
    char licence[21];          /* "-" = pas encore saisie */
    DatePer exp_licence;
    char qualif[21];
    DatePer exp_qualif;
    int disponible;            /* 1 = peut voler, 0 = conge, maladie... */
} Membre;

typedef struct
{
    int id;
    char numero[12];           /* TU101 */
    char depart[41];
    char arrivee[41];
    char date_dep[17];         /* "AAAA-MM-JJ HH:MM" : strcmp suffit pour comparer deux dates */
    char date_arr[17];
} VolPer;

/* ===================== 1. back ===================== */

// sauf indication : 1 = reussi, 0 = non, -1 = fichier inaccessible

// administrateur
int ajouter_membre(char *filename, Membre m);
int modifier_membre(char *filename, char *matricule, Membre nouv);
int supprimer_membre(char *filename, char *matricule);
Membre chercher_membre(char *filename, char *matricule);      // matricule "-1" si introuvable

// controles de saisie
int verifier_membre(Membre m, char *message);
int matricule_valide(char *matricule);
int tel_per_valide(char *tel);
int email_per_valide(char *email);
int date_per_existe(DatePer d);
DatePer date_per_du_jour(void);
int age_membre(DatePer naissance);

// recherche, filtre et tri
int charger_membres(char *filename, Membre t[], int max);
int rechercher_membres(char *filename, char *mot, Membre r[]);
void trier_membres_nom(Membre t[], int n, int croissant);
int bases_membres(char *filename, char bases[][21], int max);

// espace personnel
int modifier_coordonnees_membre(char *filename, char *matricule, char *tel, char *email, int disponible);

// vols
int charger_vols_per(char *filename, VolPer t[], int max);
VolPer chercher_vol_per(char *filename, int id);              // id -1 si introuvable
int duree_vol_per(VolPer v);                                  // en minutes
void maintenant(char *texte);                                 // "AAAA-MM-JJ HH:MM"

// fonction specifique : affectations
int groupe_poste(char *poste);                                // 0 a 3, -1 si inconnu
int places_poste(char *poste);                                // nombre de membres de ce poste par vol
int est_affecte(char *fic_affect, char *matricule, int id_vol);
int compter_poste_vol(char *fic_affect, char *fic_personnel, int id_vol, char *poste);
int affecter_membre(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule, int id_vol);
char *message_affectation(int code);
int retirer_affectation(char *fic_affect, char *matricule, int id_vol);
int supprimer_affectations_membre(char *fic_affect, char *matricule);
int planning_membre(char *fic_affect, char *fic_vols, char *matricule, VolPer r[]);
int vols_disponibles(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule, VolPer r[]);

// option 1 : statistiques
int minutes_vol(char *fic_affect, char *fic_vols, char *matricule);
int taux_disponibilite(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule);
int statistiques_poste(char *filename, int nb[NB_POSTES]);
int statistiques_base(char *filename, int nb[NB_BASES]);

// option 2 : licences
int jours_restants(DatePer d);
int etat_licence(char *numero, DatePer expiration);           // 0 expiree ou absente, 1 bientot, 2 valide
int etat_membre(Membre m);                                    // le pire des deux : licence et qualification
char *nom_etat(int etat);
int mettre_a_jour_licence(char *filename, char *matricule, char *licence, DatePer exp_licence, char *qualif, DatePer exp_qualif);

/* ===================== 2. espace administrateur ===================== */

void per_admin_ouvrir(GtkWidget *fenetre);         /* apres ui_habiller() et shell_attacher() */

void per_admin_rafraichir_liste(void);             /* recherche, filtre de base (combo DYNAMIQUE) */
void per_admin_trier(gboolean croissant);
void per_admin_nouveau(void);
void per_admin_ligne_activee(GtkTreePath *chemin);
void per_admin_enregistrer(void);
void per_admin_vider(void);
void per_admin_supprimer(void);
void per_admin_alertes(void);                      /* toutes les licences / seulement les alertes */
void per_admin_licence_choisie(void);
void per_admin_maj_licence(void);

/* ===================== 3. espace personnel ===================== */

void per_espace_ouvrir(GtkWidget *fenetre, char *matricule);
void per_espace_rafraichir_vols(void);         /* recherche par ville, filtre destination */
void per_espace_affecter(void);
void per_espace_retirer(void);
void per_espace_enregistrer_profil(void);

#endif // PERSONNEL_H_INCLUDED
