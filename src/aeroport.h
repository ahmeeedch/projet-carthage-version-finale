#ifndef AEROPORT_H_INCLUDED
#define AEROPORT_H_INCLUDED

#include <stdio.h>
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 6 : gestion des aeroports
 * Un seul .h (ce fichier) et un seul .c (aeroport.c) pour tout le module.
 *   1. back                    structures + fonctions sur les fichiers .txt
 *   2. espace administrateur   liste, fiche, affectation a un vol, statistiques, charge du jour
 *   3. espace passager         recherche par ville ou code IATA
 */

#define MAX_AEROPORTS 100
#define MAX_VOLS_AE 500

/* Fichiers de donnees. A la fusion, le Makefile peut donner d'autres chemins (-DFICHIER_VOLS=...). */
#ifndef FICHIER_AEROPORTS
#define FICHIER_AEROPORTS "data/aeroports.txt"   /* id code nom ville pays capacite type statut */
#endif
#ifndef FICHIER_VOLS
#define FICHIER_VOLS "data/vols.txt"             /* fichier commun aux modules 2, 3, 4 et 6 */
#endif

typedef struct
{
    int id;
    int capacite;              /* nombre maximum de vols par jour */
    char code[4];              /* code IATA, en majuscules */
    char nom[50];
    char ville[30];
    char pays[30];
    char type[14];             /* National ou International */
    char statut[14];           /* Ouvert, Fermé ou En travaux */
} aeroport;

typedef struct
{
    int id;
    char numero[12];
    char ville_dep[41];
    char ville_arr[41];
    char date_dep[17];         /* "AAAA-MM-JJ HH:MM" */
    char date_arr[17];
    char iata_dep[4];          /* "-" = pas encore choisi */
    char iata_arr[4];
} vol_ae;

/* ===================== 1. back ===================== */

int convertir_entier_aeroport(char *texte);
int entier_positif_aeroport(char *texte, int maximum);

/* 1 = reussi, 0 = refuse (doublon, absent, fiche fausse ou erreur de fichier) */
int ajouter_aeroport(char *fichier, aeroport a);
int modifier_aeroport(char *fichier, int id, aeroport nouveau);
int supprimer_aeroport(char *fichier, int id);

aeroport chercher_aeroport(char *fichier, int id);      /* id -1 si absent */
aeroport chercher_code(char *fichier, char *code);      /* id -1 si absent */
int charger_aeroports(char *fichier, aeroport t[], int max);

int afficher_aeroport(char *fichier, GtkListStore *liste);
int rechercher_ville(char *fichier, char *ville, GtkListStore *liste);
int filtrer_aeroports(char *fichier, GtkListStore *liste,
                     char *texte, char *type, char *pays);

/* vols (fichier commun) */
int charger_vols_ae(char *fic_vols, vol_ae t[], int max);
vol_ae chercher_vol_ae(char *fic_vols, int id);         /* id -1 si absent */
int depart_de(char *fic_aero, vol_ae v, aeroport a);    /* 1 = le vol part de cet aeroport */
int arrivee_a(char *fic_aero, vol_ae v, aeroport a);

/* fonction specifique : affecter les aeroports de depart et d'arrivee a un vol */
int verifierAffectation(char *depart, char *arrivee);
int affecter_aeroports(char *fic_vols, char *fic_aero, int id_vol, char *depart, char *arrivee);
char *message_affectation_ae(int code);

/* option 1 : statistiques ; dates "AAAA-MM-JJ", "" = pas de limite */
int statistiques_aeroport(char *fic_vols, char *fic_aero, char *code, char *debut, char *fin,
                          int *nb_depart, int *nb_arrivee);
int compter_vols_periode(char *fic_vols, char *debut, char *fin);

/* option 2 : charge journaliere */
int compter_vols_jour(char *fic_vols, char *fic_aero, char *code, char *date, int id_ignore);
int verifier_capacite(char *fic_vols, char *fic_aero, char *code, char *date, int id_ignore);

/* ===================== 2. espace administrateur ===================== */

void ae_admin_ouvrir(GtkWidget *fenetre);     /* apres ui_habiller() et shell_attacher() */
void ae_rechercher(void);
void ae_nouveau(void);
void ae_modifier(void);
void ae_ligne_activee(GtkTreePath *chemin);
void ae_vider(void);
void ae_enregistrer(void);
void ae_supprimer(void);
void ae_reinitialiser(void);
void ae_vol_choisi(void);
void ae_controler_affectation(void);
void ae_affecter(void);
void ae_statistiques(void);
void ae_charge(void);

/* ===================== 3. espace passager ===================== */

void ae_espace_ouvrir(GtkWidget *fenetre);
void ae_espace_rechercher(void);
void ae_espace_details(void);

#endif
