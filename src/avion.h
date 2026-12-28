#ifndef AVION_H_INCLUDED
#define AVION_H_INCLUDED
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 5 : gestion des avions
 * Un seul .h (ce fichier) et un seul .c (avion.c) pour tout le module.
 *   1. back                   structures + fonctions sur les fichiers .txt
 *   2. espace administrateur  liste, fiche, disponibilite, maintenance
 *   3. espace personnel       consultation des avions
 */

#define MAX_AVIONS 100
#define MAX_VOLS_AV 500
#define MAX_INTERVENTIONS 500

/* Fichiers de donnees. A la fusion, le Makefile peut donner d'autres chemins (-DFICHIER_VOLS=...). */
#ifndef FICHIER_AVIONS
#define FICHIER_AVIONS "data/avions.txt"                 /* id immat modele constructeur places annee etat heures revision */
#endif
#ifndef FICHIER_INTERVENTIONS
#define FICHIER_INTERVENTIONS "data/interventions.txt"   /* id_avion;date;type;duree;cout */
#endif
#ifndef FICHIER_VOLS
#define FICHIER_VOLS "data/vols.txt"                     /* fichier commun aux modules 2, 3, 4, 5 et 6 */
#endif
#ifndef FICHIER_RESAS
#define FICHIER_RESAS "data/reservations.txt"            /* module 3 : id_vol = 3e champ, statut = 10e champ */
#endif

typedef struct
{
    char id[20];                    /* AV001 : unique */
    char immatriculation[30];       /* TS-IMA : unique aussi */
    char modele[50];
    char constructeur[50];
    int capacite;
    int annee;
    char etat[30];                  /* Operationnel, En_Maintenance ou Hors_Service */
    int heures_vol;
    char prochaine_revision[20];    /* AAAA-MM-JJ */
} Avion;

typedef struct
{
    char id[50];                    /* ID ou immatriculation, "" = tous */
    char modele[50];
    char constructeur[50];          /* "Tous" = tous */
    char etat[30];
    int capacite_min;
} Critere;

typedef struct
{
    int id;
    char numero[12];                /* TU101 */
    char ville_dep[41];
    char ville_arr[41];
    char depart[17];                /* AAAA-MM-JJ HH:MM */
    char arrivee[17];
    int passagers;
    char avion[12];                 /* immatriculation, "-" = pas d'avion */
} DemandeVol;

typedef struct
{
    char id_avion[20];
    char date[11];                  /* AAAA-MM-JJ */
    char type[31];
    int duree;                      /* heures */
    double cout;                    /* DT */
} Intervention;

/* ===================== 1. back ===================== */

/* 1 = reussi, 0 = refuse ; messageAvion() donne la raison du dernier refus */
char *messageAvion(void);

int verifierAvion(Avion a);
int ajouterAvion(Avion a);
int modifierAvion(const char *id, Avion nouveau);
int supprimerAvion(const char *id);

int actualiserAvions(Avion tab[], int max);              /* nombre d'avions lus, -1 = fichier illisible */
int chercherAvion(Critere c, Avion tab[], int max);      /* recherche sur plusieurs criteres */
int chercherAvionConsultation(char texte[], Avion tab[], int max);
int trouverAvion(const char *id, Avion *a);              /* par ID ou immatriculation, 1 = trouve */
int listerConstructeurs(char noms[][50], int max);
void trierParID(Avion tab[], int n);
void trierParCapacite(Avion tab[], int n);
void trierParHeures(Avion tab[], int n);

int dateValide(const char *date);                        /* "AAAA-MM-JJ" */
long long convertirDate(char date[]);                    /* "AAAA-MM-JJ HH:MM" -> nombre, -1 si fausse */

/* fonction specifique : disponibilite sur le creneau d'un vol */
int chargerVolsAvion(DemandeVol tab[], int max);
int trouverVol(int id, DemandeVol *v);
int avionLibre(const char *immat, DemandeVol v);
int chercherAvionsDisponibles(DemandeVol v, int exclure_revision, Avion resultat[], int max);
int compterReservations(int id_vol);
int placesDisponibles(int capacite, int reservees);      /* CapaciteMax - PlacesReservees */
int affecterAvion(DemandeVol v, const char *idAvion);    /* ecrit l'avion dans vols.txt */
int compterVolsAvion(const char *immat, int a_venir);

/* option 1 : suivi de maintenance */
int revisionDepassee(Avion a);
int mettreEnMaintenance(const char *id);
int controlerMaintenance(void);                          /* nombre d'avions passes en maintenance */
int derniereRevision(const char *id, char date[]);       /* 1 = trouvee dans l'historique */

/* option 2 : historique des interventions */
int ajouterIntervention(Intervention x, const char *prochaine);   /* prochaine : pour une revision, sinon "" */
int listerInterventions(const char *id, Intervention tab[], int max);  /* id "" = tous les avions */
int supprimerInterventions(const char *id);

/* ===================== 2. espace administrateur ===================== */

void av_admin_ouvrir(GtkWidget *fenetre);    /* apres ui_habiller() et shell_attacher() */
void av_rechercher(void);
void av_tous(void);
void av_en_maintenance(void);
void av_nouveau(void);
void av_ouvrir_selection(void);
void av_ligne_activee(GtkTreePath *chemin);
void av_ajouter(void);
void av_modifier(void);
void av_vider(void);
void av_supprimer(void);
void av_vol_choisi(void);
void av_disponibles(void);
void av_avion_choisi(void);
void av_affecter(void);
void av_historique(void);
void av_type_choisi(void);
void av_intervention(void);

/* ===================== 3. espace personnel ===================== */

void av_espace_ouvrir(GtkWidget *fenetre);
void av_consulter(void);

#endif
