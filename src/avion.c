/*
 * avion.c - module 5 « Gestion des avions » (un seul .c, un seul .h)
 *
 *   1. back                   avions.txt, interventions.txt, vols.txt, reservations.txt (lu seulement)
 *   2. espace administrateur  liste, fiche, disponibilité, maintenance
 *   3. espace personnel       consultation des avions
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include "avion.h"
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"

/* #####################################################################
 * 1. BACK : fonctions sur les fichiers .txt
 * ##################################################################### */

static char message[120] = "";

char *messageAvion(void)
{
    return message;
}

/* garde la raison du refus et retourne 0 : return refuser("..."); */
static int refuser(const char *texte)
{
    snprintf(message, sizeof(message), "%s", texte);
    return 0;
}

static void aujourdhui(char jour[])                  /* "AAAA-MM-JJ" */
{
    time_t t = time(NULL);
    strftime(jour, 11, "%Y-%m-%d", localtime(&t));
}

/* un champ de avions.txt ne contient pas d'espace : "A320 neo" casserait toute la lecture */
static int motValide(const char *texte)
{
    int i;

    if (texte[0] == '\0')
        return 0;

    for (i = 0; texte[i] != '\0'; i++)
    {
        if (texte[i] == ' ' || texte[i] == '\t' || texte[i] == ';')
            return 0;
    }

    return 1;
}

int dateValide(const char *date)
{
    char complete[20];

    if (strlen(date) != 10)
        return 0;

    sprintf(complete, "%s 00:00", date);

    return convertirDate(complete) != -1;
}

long long convertirDate(char date[])
{
    int annee, mois, jour, heure, minute;
    int joursMois = 31;
    int i;
    long long valeur;

    if (date == NULL || strlen(date) != 16)
        return -1;

    if (date[4] != '-' || date[7] != '-' ||
        date[10] != ' ' || date[13] != ':')
        return -1;

    for (i = 0; i < 16; i++)
    {
        if (i != 4 && i != 7 && i != 10 && i != 13 &&
            (date[i] < '0' || date[i] > '9'))
            return -1;
    }

    if (sscanf(date, "%d-%d-%d %d:%d",
               &annee, &mois, &jour, &heure, &minute) != 5)
        return -1;

    if (annee < 1903 || mois < 1 || mois > 12 ||
        heure > 23 || minute > 59)
        return -1;

    if (mois == 4 || mois == 6 || mois == 9 || mois == 11)
        joursMois = 30;
    else if (mois == 2)
    {
        joursMois = 28;
        if (annee % 400 == 0 ||
            (annee % 4 == 0 && annee % 100 != 0))
            joursMois = 29;
    }

    if (jour < 1 || jour > joursMois)
        return -1;

    valeur = annee;
    valeur = valeur * 13 + mois;
    valeur = valeur * 32 + jour;
    valeur = valeur * 24 + heure;
    valeur = valeur * 60 + minute;

    return valeur;
}

int verifierAvion(Avion a)
{
    char jour[11];
    int i;

    aujourdhui(jour);

    if (strlen(a.id) != 5 || a.id[0] != 'A' || a.id[1] != 'V')
        return refuser("ID : format AV001");

    for (i = 2; i < 5; i++)
    {
        if (a.id[i] < '0' || a.id[i] > '9')
            return refuser("ID : format AV001");
    }

    if (strlen(a.immatriculation) < 5 || strlen(a.immatriculation) > 10 ||
        strncmp(a.immatriculation, "TS-", 3) != 0 || motValide(a.immatriculation) == 0)
        return refuser("Immatriculation : format TS-IMA");

    if (motValide(a.modele) == 0)
        return refuser("Modèle : un seul mot, ex. A320-neo");

    if (motValide(a.constructeur) == 0)
        return refuser("Constructeur à choisir");

    if (a.capacite < 1 || a.capacite > 600)
        return refuser("Capacité : entre 1 et 600");

    if (a.annee < 1903 || a.annee > atoi(jour))
        return refuser("Année de service : pas dans le futur");

    if (strcmp(a.etat, "Operationnel") != 0 && strcmp(a.etat, "En_Maintenance") != 0 &&
        strcmp(a.etat, "Hors_Service") != 0)
        return refuser("État à choisir");

    if (a.heures_vol < 0)
        return refuser("Heures de vol : nombre positif");

    if (dateValide(a.prochaine_revision) == 0 || atoi(a.prochaine_revision) < a.annee)
        return refuser("Révision : jj/mm/aaaa");

    if (strcmp(a.etat, "Operationnel") == 0 && strcmp(a.prochaine_revision, jour) <= 0)
        return refuser("Révision dépassée : l'avion ne peut pas être opérationnel");

    return 1;
}

/* ---------- lire et ecrire avions.txt ---------- */

/* 1 = avion lu, 0 = fin du fichier, -1 = ligne fausse */
static int lireAvion(FILE *f, Avion *a)
{
    int lecture = fscanf(f, "%19s %29s %49s %49s %d %d %29s %d %19s",
                         a->id, a->immatriculation, a->modele,
                         a->constructeur, &a->capacite, &a->annee,
                         a->etat, &a->heures_vol, a->prochaine_revision);

    if (lecture == 9)
        return 1;

    return lecture == EOF ? 0 : -1;
}

static int ecrireAvion(FILE *f, Avion a)
{
    return fprintf(f, "%s %s %s %s %d %d %s %d %s\n",
                   a.id, a.immatriculation, a.modele,
                   a.constructeur, a.capacite, a.annee,
                   a.etat, a.heures_vol, a.prochaine_revision) > 0;
}

int actualiserAvions(Avion tab[], int max)
{
    FILE *fichier;
    Avion a;
    int n = 0;
    int lecture;

    fichier = fopen(FICHIER_AVIONS, "r");

    if (fichier == NULL)
        return errno == ENOENT ? 0 : -1;             /* pas encore de fichier : 0 avion */

    while ((lecture = lireAvion(fichier, &a)) == 1 && n < max)
    {
        tab[n] = a;
        n++;
    }

    fclose(fichier);

    return lecture == -1 ? -1 : n;
}

int ajouterAvion(Avion a)
{
    static Avion tab[MAX_AVIONS];
    FILE *fichier;
    int i, n;

    if (verifierAvion(a) == 0)
        return 0;

    n = actualiserAvions(tab, MAX_AVIONS);

    if (n == -1)
        return refuser("avions.txt est illisible");

    if (n == MAX_AVIONS)
        return refuser("Liste pleine");

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, a.id) == 0)
            return refuser("ID déjà utilisé");

        if (strcmp(tab[i].immatriculation, a.immatriculation) == 0)
            return refuser("Immatriculation déjà utilisée");
    }

    fichier = fopen(FICHIER_AVIONS, "a");

    if (fichier == NULL)
        return refuser("Erreur d'accès à avions.txt");

    ecrireAvion(fichier, a);

    if (fclose(fichier) != 0)
        return refuser("Erreur d'accès à avions.txt");

    return 1;
}

/* Recopie le fichier en remplaçant l'avion (ou en le sautant, si nouveau vaut NULL). */
static int reecrireAvions(const char *id, Avion *nouveau)
{
    FILE *fichier, *temp;
    Avion b;
    int trouve = 0;
    int lecture;

    fichier = fopen(FICHIER_AVIONS, "r");

    if (fichier == NULL)
        return refuser("Erreur d'accès à avions.txt");

    temp = fopen(FICHIER_AVIONS ".tmp", "w");

    if (temp == NULL)
    {
        fclose(fichier);
        return refuser("Erreur d'accès à avions.txt");
    }

    while ((lecture = lireAvion(fichier, &b)) == 1)
    {
        if (strcmp(b.id, id) == 0)
        {
            trouve = 1;

            if (nouveau != NULL)
                ecrireAvion(temp, *nouveau);
        }
        else
            ecrireAvion(temp, b);
    }

    fclose(fichier);

    if (fclose(temp) != 0 || lecture == -1 || trouve == 0)
    {
        remove(FICHIER_AVIONS ".tmp");
        return refuser(trouve == 0 && lecture != -1 ? "Avion introuvable" : "avions.txt est illisible");
    }

    if (rename(FICHIER_AVIONS ".tmp", FICHIER_AVIONS) != 0)
        return refuser("Erreur d'accès à avions.txt");

    return 1;
}

int modifierAvion(const char *id, Avion nouveau)
{
    static Avion tab[MAX_AVIONS];
    int i, n;

    snprintf(nouveau.id, sizeof(nouveau.id), "%s", id);

    if (verifierAvion(nouveau) == 0)
        return 0;

    n = actualiserAvions(tab, MAX_AVIONS);

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) != 0 && strcmp(tab[i].immatriculation, nouveau.immatriculation) == 0)
            return refuser("Immatriculation déjà utilisée");

        /* vols.txt garde l'immatriculation : la changer couperait le lien avec les vols */
        if (strcmp(tab[i].id, id) == 0 && strcmp(tab[i].immatriculation, nouveau.immatriculation) != 0 &&
            compterVolsAvion(tab[i].immatriculation, 0) > 0)
            return refuser("Immatriculation utilisée par des vols : elle ne peut pas changer");
    }

    return reecrireAvions(id, &nouveau);
}

int supprimerAvion(const char *id)
{
    Avion a;

    if (trouverAvion(id, &a) == 0)
        return refuser("Avion introuvable");

    if (compterVolsAvion(a.immatriculation, 1) > 0)
        return refuser("Avion affecté à des vols à venir : suppression impossible");

    if (reecrireAvions(a.id, NULL) == 0)
        return 0;

    supprimerInterventions(a.id);

    return 1;
}

/* ---------- recherche et tri ---------- */

/* 1 si "texte" contient "mot", sans tenir compte des majuscules */
static int contient(const char *texte, const char *mot)
{
    char *a = g_utf8_strdown(texte, -1), *b = g_utf8_strdown(mot, -1);
    int oui = strstr(a, b) != NULL;

    g_free(a);
    g_free(b);

    return oui;
}

int chercherAvion(Critere c, Avion tab[], int max)
{
    int i, n, nb = 0;

    n = actualiserAvions(tab, max);

    for (i = 0; i < n; i++)
    {
        if ((contient(tab[i].id, c.id) || contient(tab[i].immatriculation, c.id)) &&

            contient(tab[i].modele, c.modele) &&

            (strcmp(c.constructeur, "Tous") == 0 ||
             strcmp(tab[i].constructeur, c.constructeur) == 0) &&

            (strcmp(c.etat, "Tous") == 0 ||
             strcmp(tab[i].etat, c.etat) == 0) &&

            tab[i].capacite >= c.capacite_min)
        {
            tab[nb] = tab[i];
            nb++;
        }
    }

    return n == -1 ? -1 : nb;
}

int chercherAvionConsultation(char texte[], Avion tab[], int max)
{
    int i, n, nb = 0;

    n = actualiserAvions(tab, max);

    for (i = 0; i < n; i++)
    {
        if (contient(tab[i].id, texte) || contient(tab[i].immatriculation, texte) ||
            contient(tab[i].modele, texte))
        {
            tab[nb] = tab[i];
            nb++;
        }
    }

    return n == -1 ? -1 : nb;
}

int trouverAvion(const char *id, Avion *a)
{
    static Avion tab[MAX_AVIONS];
    int i, n = actualiserAvions(tab, MAX_AVIONS);

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].id, id) == 0 || strcmp(tab[i].immatriculation, id) == 0)
        {
            *a = tab[i];
            return 1;
        }
    }

    return 0;
}

int listerConstructeurs(char noms[][50], int max)
{
    static Avion tab[MAX_AVIONS];
    int i, j, nb = 0, n = actualiserAvions(tab, MAX_AVIONS);

    for (i = 0; i < n; i++)
    {
        for (j = 0; j < nb; j++)
        {
            if (strcmp(noms[j], tab[i].constructeur) == 0)
                break;
        }

        if (j == nb && nb < max)                     /* pas encore dans la liste */
        {
            strcpy(noms[nb], tab[i].constructeur);
            nb++;
        }
    }

    return nb;
}

void trierParID(Avion tab[], int n)
{
    int i, j;
    Avion temp;

    for (i = 0; i < n - 1; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            if (strcmp(tab[i].id, tab[j].id) > 0)
            {
                temp = tab[i];
                tab[i] = tab[j];
                tab[j] = temp;
            }
        }
    }
}

void trierParCapacite(Avion tab[], int n)
{
    int i, j;
    Avion temp;

    for (i = 0; i < n - 1; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            if (tab[i].capacite > tab[j].capacite)
            {
                temp = tab[i];
                tab[i] = tab[j];
                tab[j] = temp;
            }
        }
    }
}

void trierParHeures(Avion tab[], int n)
{
    int i, j;
    Avion temp;

    for (i = 0; i < n - 1; i++)
    {
        for (j = i + 1; j < n; j++)
        {
            if (tab[i].heures_vol > tab[j].heures_vol)
            {
                temp = tab[i];
                tab[i] = tab[j];
                tab[j] = temp;
            }
        }
    }
}

/* ---------- vols : fichier commun ----------
   id;depart;arrivee;date_dep;date_arr;prix;escales;numero;passagers;avion;iata_dep;iata_arr */

static int decouper(char *ligne, char *champs[], int max)   /* coupe "a;b;c" en 3 champs */
{
    int n = 0;
    char *p = ligne;

    ligne[strcspn(ligne, "\r\n")] = '\0';

    while (n < max && p != NULL)
    {
        champs[n] = p;
        n++;
        p = strchr(p, ';');

        if (p != NULL)
        {
            *p = '\0';
            p++;
        }
    }

    return n;
}

int chargerVolsAvion(DemandeVol tab[], int max)
{
    char ligne[512];
    char *c[12];
    int n = 0;
    int nb;
    FILE *f;

    f = fopen(FICHIER_VOLS, "r");

    if (f == NULL)
        return 0;

    while (n < max && fgets(ligne, sizeof(ligne), f) != NULL)
    {
        nb = decouper(ligne, c, 12);

        if (nb < 5 || atoi(c[0]) <= 0)
            continue;

        tab[n].id = atoi(c[0]);
        g_strlcpy(tab[n].ville_dep, c[1], sizeof(tab[n].ville_dep));
        g_strlcpy(tab[n].ville_arr, c[2], sizeof(tab[n].ville_arr));
        g_strlcpy(tab[n].depart, c[3], sizeof(tab[n].depart));
        g_strlcpy(tab[n].arrivee, c[4], sizeof(tab[n].arrivee));

        if (nb > 7 && c[7][0] != '\0')
            g_strlcpy(tab[n].numero, c[7], sizeof(tab[n].numero));
        else
            snprintf(tab[n].numero, sizeof(tab[n].numero), "TU%d", tab[n].id);

        tab[n].passagers = nb > 8 ? atoi(c[8]) : 0;
        g_strlcpy(tab[n].avion, nb > 9 && c[9][0] != '\0' ? c[9] : "-", sizeof(tab[n].avion));
        n++;
    }

    fclose(f);

    return n;
}

int trouverVol(int id, DemandeVol *v)
{
    static DemandeVol tab[MAX_VOLS_AV];
    int i, n = chargerVolsAvion(tab, MAX_VOLS_AV);

    for (i = 0; i < n; i++)
    {
        if (tab[i].id == id)
        {
            *v = tab[i];
            return 1;
        }
    }

    return 0;
}

/* a_venir = 1 : seulement les vols pas encore arrivés */
int compterVolsAvion(const char *immat, int a_venir)
{
    static DemandeVol tab[MAX_VOLS_AV];
    char maintenant[17];
    time_t t = time(NULL);
    int i, nb = 0, n = chargerVolsAvion(tab, MAX_VOLS_AV);

    strftime(maintenant, sizeof(maintenant), "%Y-%m-%d %H:%M", localtime(&t));

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].avion, immat) == 0 &&
            (a_venir == 0 || strcmp(tab[i].arrivee, maintenant) > 0))
            nb++;
    }

    return nb;
}

/* ---------- fonction spécifique : disponibilité ---------- */

/* 1 si aucun autre vol n'utilise l'avion pendant le créneau */
int avionLibre(const char *immat, DemandeVol v)
{
    static DemandeVol tab[MAX_VOLS_AV];
    int i, n = chargerVolsAvion(tab, MAX_VOLS_AV);

    for (i = 0; i < n; i++)
    {
        /* deux vols se chevauchent si chacun part avant l'arrivée de l'autre */
        if (tab[i].id != v.id && strcmp(tab[i].avion, immat) == 0 &&
            strcmp(tab[i].depart, v.arrivee) < 0 && strcmp(v.depart, tab[i].arrivee) < 0)
            return 0;
    }

    return 1;
}

/* opérationnel + assez de places + libre sur le créneau ; -1 si avions.txt est illisible */
int chercherAvionsDisponibles(DemandeVol v, int exclure_revision, Avion resultat[], int max)
{
    int i, n, nb = 0;

    n = actualiserAvions(resultat, max);

    for (i = 0; i < n; i++)
    {
        if (strcmp(resultat[i].etat, "Operationnel") != 0 || revisionDepassee(resultat[i]) == 1)
            continue;

        if (resultat[i].capacite < v.passagers)
            continue;

        if (exclure_revision == 1 && strncmp(resultat[i].prochaine_revision, v.depart, 10) <= 0)
            continue;                                /* révision prévue avant le départ */

        if (avionLibre(resultat[i].immatriculation, v) == 0)
            continue;

        resultat[nb] = resultat[i];
        nb++;
    }

    return n == -1 ? -1 : nb;
}

int compterReservations(int id_vol)                  /* réservations du module 3 qui ne sont pas annulées */
{
    char ligne[512];
    char *c[16];
    int nb = 0;
    FILE *f;

    f = fopen(FICHIER_RESAS, "r");

    if (f == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        if (decouper(ligne, c, 16) >= 10 && atoi(c[2]) == id_vol && strcmp(c[9], "ANNULEE") != 0)
            nb++;
    }

    fclose(f);

    return nb;
}

int placesDisponibles(int capacite, int reservees)
{
    return capacite - reservees;
}

/* Écrit l'immatriculation (et le nombre de passagers) dans la ligne du vol. */
int affecterAvion(DemandeVol v, const char *idAvion)
{
    char ligne[512], copie[512], passagers[12], numero[12];
    char *c[12];
    char *vide[12] = {"", "", "", "", "", "0", "0", "", "0", "-", "-", "-"};
    DemandeVol ancien;
    Avion a;
    int nb, i;
    FILE *f, *temp;

    if (trouverVol(v.id, &ancien) == 0)
        return refuser("Choisissez un vol");

    if (trouverAvion(idAvion, &a) == 0)
        return refuser("Choisissez un avion dans la liste");

    if (strcmp(a.etat, "Operationnel") != 0 || revisionDepassee(a) == 1)
        return refuser("Cet avion n'est pas opérationnel");

    if (v.passagers < 1 || a.capacite < v.passagers)
        return refuser("Capacité insuffisante");

    if (placesDisponibles(a.capacite, compterReservations(v.id)) < 0)
        return refuser("Le vol a déjà plus de réservations que de places");

    if (avionLibre(a.immatriculation, ancien) == 0)
        return refuser("Avion déjà pris à ce moment");

    f = fopen(FICHIER_VOLS, "r");

    if (f == NULL)
        return refuser("Erreur d'accès à vols.txt");

    temp = fopen(FICHIER_VOLS ".tmp", "w");

    if (temp == NULL)
    {
        fclose(f);
        return refuser("Erreur d'accès à vols.txt");
    }

    snprintf(passagers, sizeof(passagers), "%d", v.passagers);

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        strcpy(copie, ligne);
        nb = decouper(copie, c, 12);

        if (nb < 5 || atoi(c[0]) != v.id)
        {
            fputs(ligne, temp);

            if (strchr(ligne, '\n') == NULL)
                fputc('\n', temp);

            continue;
        }

        for (i = nb; i < 12; i++)                    /* ligne courte : on complète les champs */
            c[i] = vide[i];

        if (c[7][0] == '\0')
        {
            snprintf(numero, sizeof(numero), "TU%d", v.id);
            c[7] = numero;
        }

        c[8] = passagers;
        c[9] = a.immatriculation;

        for (i = 0; i < 12; i++)
            fprintf(temp, "%s%c", c[i], i < 11 ? ';' : '\n');
    }

    fclose(f);

    if (fclose(temp) != 0 || rename(FICHIER_VOLS ".tmp", FICHIER_VOLS) != 0)
        return refuser("Erreur d'accès à vols.txt");

    return 1;
}

/* ---------- option 1 : suivi de maintenance ---------- */

int revisionDepassee(Avion a)                        /* 1 dès que l'échéance est atteinte */
{
    char jour[11];

    aujourdhui(jour);

    return strcmp(a.prochaine_revision, jour) <= 0;
}

int mettreEnMaintenance(const char *id)
{
    Avion a;

    if (trouverAvion(id, &a) == 0)
        return refuser("Avion introuvable");

    strcpy(a.etat, "En_Maintenance");

    return modifierAvion(a.id, a);
}

/* appelée à l'ouverture : tout avion opérationnel dont l'échéance est atteinte passe En_Maintenance */
int controlerMaintenance(void)
{
    static Avion liste[MAX_AVIONS];
    int i, nb = 0, n = actualiserAvions(liste, MAX_AVIONS);

    for (i = 0; i < n; i++)
    {
        if (strcmp(liste[i].etat, "Operationnel") == 0 && revisionDepassee(liste[i]) == 1 &&
            mettreEnMaintenance(liste[i].id) == 1)
            nb++;
    }

    return nb;
}

int derniereRevision(const char *id, char date[])
{
    static Intervention tab[MAX_INTERVENTIONS];
    int i, n = listerInterventions(id, tab, MAX_INTERVENTIONS);

    strcpy(date, "");

    for (i = 0; i < n; i++)
    {
        if (strcmp(tab[i].type, "Révision") == 0 && strcmp(tab[i].date, date) > 0)
            strcpy(date, tab[i].date);
    }

    return date[0] != '\0';
}

/* ---------- option 2 : historique des interventions ---------- */

/* interventions.txt : id_avion;date;type;duree;cout  - la plus récente en premier dans tab */
int listerInterventions(const char *id, Intervention tab[], int max)
{
    char ligne[256];
    char *c[5];
    Intervention x;
    int i, j, n = 0;
    FILE *f;

    f = fopen(FICHIER_INTERVENTIONS, "r");

    if (f == NULL)
        return 0;

    while (n < max && fgets(ligne, sizeof(ligne), f) != NULL)
    {
        if (decouper(ligne, c, 5) != 5 || (id[0] != '\0' && strcmp(id, c[0]) != 0))
            continue;

        g_strlcpy(tab[n].id_avion, c[0], sizeof(tab[n].id_avion));
        g_strlcpy(tab[n].date, c[1], sizeof(tab[n].date));
        g_strlcpy(tab[n].type, c[2], sizeof(tab[n].type));
        tab[n].duree = atoi(c[3]);
        tab[n].cout = atof(c[4]);
        n++;
    }

    fclose(f);

    for (i = 0; i < n - 1; i++)                      /* tri à bulles */
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (strcmp(tab[j].date, tab[j + 1].date) < 0)
            {
                x = tab[j];
                tab[j] = tab[j + 1];
                tab[j + 1] = x;
            }
        }
    }

    return n;
}

/* Après une révision, l'avion reçoit sa prochaine échéance et redevient Operationnel. */
int ajouterIntervention(Intervention x, const char *prochaine)
{
    char jour[11];
    Avion a;
    FILE *f;

    aujourdhui(jour);

    if (trouverAvion(x.id_avion, &a) == 0)
        return refuser("Choisissez un avion");

    if (x.type[0] == '\0' || strchr(x.type, ';') != NULL)
        return refuser("Choisissez un type d'intervention");

    if (dateValide(x.date) == 0)
        return refuser("Date : jj/mm/aaaa");

    if (strcmp(x.date, jour) > 0)
        return refuser("Date : pas dans le futur");

    if (atoi(x.date) < a.annee)
        return refuser("Date avant la mise en service de l'avion");

    if (x.duree < 1 || x.duree > 2000)
        return refuser("Durée : entre 1 et 2000 heures");

    if (!(x.cout >= 0 && x.cout < 100000000))
        return refuser("Coût : un nombre positif");

    if (strcmp(x.type, "Révision") == 0)
    {
        if (dateValide(prochaine) == 0)
            return refuser("Prochaine révision : jj/mm/aaaa");

        if (strcmp(prochaine, jour) <= 0)
            return refuser("Prochaine révision : une date à venir");
    }

    f = fopen(FICHIER_INTERVENTIONS, "a");

    if (f == NULL)
        return refuser("Erreur d'accès à interventions.txt");

    fprintf(f, "%s;%s;%s;%d;%.2f\n", a.id, x.date, x.type, x.duree, x.cout);

    if (fclose(f) != 0)
        return refuser("Erreur d'accès à interventions.txt");

    if (strcmp(x.type, "Révision") == 0)
    {
        strcpy(a.prochaine_revision, prochaine);

        if (strcmp(a.etat, "En_Maintenance") == 0)   /* un avion Hors_Service le reste */
            strcpy(a.etat, "Operationnel");

        return modifierAvion(a.id, a);
    }

    return 1;
}

int supprimerInterventions(const char *id)
{
    char ligne[256];
    size_t n = strlen(id);
    FILE *f, *temp;

    f = fopen(FICHIER_INTERVENTIONS, "r");

    if (f == NULL)
        return 1;                                    /* pas d'historique */

    temp = fopen(FICHIER_INTERVENTIONS ".tmp", "w");

    if (temp == NULL)
    {
        fclose(f);
        return 0;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        if (strncmp(ligne, id, n) != 0 || ligne[n] != ';')
            fputs(ligne, temp);
    }

    fclose(f);

    return fclose(temp) == 0 && rename(FICHIER_INTERVENTIONS ".tmp", FICHIER_INTERVENTIONS) == 0;
}

/* #####################################################################
 * 2. ESPACE ADMINISTRATEUR
 * ##################################################################### */

enum { ONG_LISTE, ONG_FICHE, ONG_DISPO, ONG_MAINT };

/* colonnes des trois listes d'avions */
enum { A_ID, A_IMMAT, A_MODELE, A_CAP, A_ANNEE, A_ETAT, A_HEURES, A_DERNIERE, A_REVISION, A_COUL, A_REV_COUL, A_N };

static GtkWidget *fa = NULL;                 /* fenêtre administrateur */
static GtkWidget *fe = NULL;                 /* fenêtre du personnel */
static UiOnglets *onglets_av = NULL;
static gboolean remplissage = FALSE;         /* vrai pendant qu'on remplit une liste ou une combo */
static void (*suite_admin)(Shell *s, int index) = NULL;
static Avion tab_av[MAX_AVIONS];
static DemandeVol tab_vols[MAX_VOLS_AV];

static GtkWidget *Wa(const char *nom)
{
    return ui_w(fa, nom);
}

static GtkWidget *We(const char *nom)
{
    return ui_w(fe, nom);
}

static void toast_av(gboolean ok, const char *texte)
{
    Shell *s = shell_de(fa);

    if (s != NULL)
        anim_toast(&s->toast, ok, texte);
}

static void label_av(GtkWidget *fenetre, const char *nom, const char *texte)
{
    gtk_label_set_text(GTK_LABEL(ui_w(fenetre, nom)), texte);
}

/* ---------- petits outils ---------- */

static void lire_texte(const char *nom, char *dest, int taille)      /* sans espaces autour */
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(Wa(nom))), taille);
    g_strstrip(dest);
}

static void ecrire_texte(const char *nom, const char *texte)
{
    gtk_entry_set_text(GTK_ENTRY(Wa(nom)), texte);
}

static int lire_nombre(const char *nom)
{
    gtk_spin_button_update(GTK_SPIN_BUTTON(Wa(nom)));
    return gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa(nom)));
}

static gboolean coche(const char *nom)
{
    return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa(nom)));
}

static void lire_combo(const char *nom, char *dest, int taille)      /* "" si rien n'est choisi */
{
    gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa(nom)));
    g_strlcpy(dest, t != NULL ? t : "", taille);
    g_free(t);
}

static void choisir_combo(const char *nom, const char *texte)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa(nom));
    GtkTreeModel *m = gtk_combo_box_get_model(c);
    GtkTreeIter it;
    gchar *t;
    int i = 0, trouve = -1;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);

    while (ok)
    {
        gtk_tree_model_get(m, &it, 0, &t, -1);

        if (t != NULL && strcmp(t, texte) == 0)
            trouve = i;

        g_free(t);
        i++;
        ok = gtk_tree_model_iter_next(m, &it);
    }

    if (trouve == -1 && texte[0] != '\0')            /* constructeur du fichier absent de la liste de Glade */
    {
        gtk_combo_box_append_text(c, texte);
        trouve = i;
    }

    gtk_combo_box_set_active(c, trouve);
}

/* "2026-11-03 08:15" -> "03/11/2026 08:15" (marche aussi sans l'heure) */
static void iso_vers_texte(const char *iso, char *texte)
{
    if (strlen(iso) < 10)
        strcpy(texte, "—");
    else
        sprintf(texte, "%.2s/%.2s/%.4s%.6s", iso + 8, iso + 5, iso, iso + 10);
}

/* l'inverse ; "" si la date n'existe pas */
static void texte_vers_iso(const char *texte, char *iso, gboolean avec_heure)
{
    char essai[24];

    iso[0] = '\0';

    if (strlen(texte) != (avec_heure ? 16 : 10) || texte[2] != '/' || texte[5] != '/')
        return;

    sprintf(essai, "%.4s-%.2s-%.2s%s", texte + 6, texte + 3, texte, avec_heure ? texte + 10 : " 00:00");

    if (convertirDate(essai) == -1)
        return;

    if (!avec_heure)
        essai[10] = '\0';

    strcpy(iso, essai);
}

/* ---------- listes d'avions ---------- */

static void colonnes_avions(GtkWidget *table, gboolean avec_annee)
{
    static const char *titres[] = {"ID", "IMMAT.", "AVION", "PLACES", "ANNÉE", "ÉTAT", "HEURES",
                                   "DERN. RÉV.", "PROCH. RÉV."};
    GtkTreeView *vue = GTK_TREE_VIEW(table);
    GtkListStore *liste;
    GType types[A_N];
    int i;

    for (i = 0; i < 9; i++)
    {
        /* une seule des deux colonnes, la place manque : l'année pour le personnel,
           la dernière révision pour l'administrateur */
        if (i == (avec_annee ? A_DERNIERE : A_ANNEE))
            continue;

        ui_colonne(vue, titres[i], i, i == A_ETAT ? A_COUL : i == A_REVISION ? A_REV_COUL : -1, 0, i == A_ID || i == A_ETAT);
    }

    for (i = 0; i < A_N; i++)
        types[i] = G_TYPE_STRING;

    liste = gtk_list_store_newv(A_N, types);
    gtk_tree_view_set_model(vue, GTK_TREE_MODEL(liste));
    g_object_unref(liste);
}

static void afficher_avions(GtkWidget *table, Avion tab[], int n)
{
    GtkListStore *liste = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(table)));
    GtkTreeIter ligne;
    char avion[101], cap[12], annee[12], heures[16], derniere[20], prochaine[20], iso[11], limite[11];
    time_t t = time(NULL) + 30 * 86400;
    int i, couleur, couleur_rev;

    strftime(limite, sizeof(limite), "%Y-%m-%d", localtime(&t));
    remplissage = TRUE;
    gtk_list_store_clear(liste);

    for (i = 0; i < n; i++)
    {
        snprintf(avion, sizeof(avion), "%s %s", tab[i].constructeur, tab[i].modele);
        snprintf(cap, sizeof(cap), "%d", tab[i].capacite);
        snprintf(annee, sizeof(annee), "%d", tab[i].annee);
        ui_milliers(tab[i].heures_vol, heures, sizeof(heures));
        derniereRevision(tab[i].id, iso);
        iso_vers_texte(iso, derniere);
        iso_vers_texte(tab[i].prochaine_revision, prochaine);

        couleur = C_SUCCES;                          /* vert, doré, rouge */
        if (strcmp(tab[i].etat, "En_Maintenance") == 0) couleur = C_OR;
        else if (strcmp(tab[i].etat, "Hors_Service") == 0) couleur = C_ERREUR;

        couleur_rev = C_TEXTE;                       /* rouge = atteinte, doré = dans moins de 30 jours */
        if (revisionDepassee(tab[i])) couleur_rev = C_ERREUR;
        else if (strcmp(tab[i].prochaine_revision, limite) <= 0) couleur_rev = C_OR;

        gtk_list_store_append(liste, &ligne);
        gtk_list_store_set(liste, &ligne, A_ID, tab[i].id, A_IMMAT, tab[i].immatriculation, A_MODELE, avion,
                           A_CAP, cap, A_ANNEE, annee, A_ETAT, tab[i].etat, A_HEURES, heures,
                           A_DERNIERE, derniere, A_REVISION, prochaine,
                           A_COUL, theme_couleur(couleur), A_REV_COUL, theme_couleur(couleur_rev), -1);
    }

    remplissage = FALSE;
}

/* ID de la ligne choisie ; 0 si aucune */
static int avion_selection(const char *table, char *id)
{
    GtkTreeSelection *s = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa(table)));
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *t;

    id[0] = '\0';

    if (!gtk_tree_selection_get_selected(s, &m, &it))
        return 0;

    gtk_tree_model_get(m, &it, A_ID, &t, -1);
    g_strlcpy(id, t, 20);
    g_free(t);

    return 1;
}

/* ---------- onglet Liste ---------- */

void av_rechercher(void)
{
    Critere c;
    char texte[60];
    int i, n, nb = 0;

    if (fa == NULL || remplissage)
        return;

    memset(&c, 0, sizeof(c));
    lire_texte("av_entry_rech_id", c.id, sizeof(c.id));
    lire_texte("av_entry_rech_modele", c.modele, sizeof(c.modele));
    lire_combo("av_combo_rech_constructeur", c.constructeur, sizeof(c.constructeur));    /* combo DYNAMIQUE */
    lire_combo("av_combo_rech_etat", c.etat, sizeof(c.etat));                            /* combo STATIQUE */
    c.capacite_min = lire_nombre("av_spin_rech_capacite");

    n = chercherAvion(c, tab_av, MAX_AVIONS);

    if (n == -1)
    {
        afficher_avions(Wa("av_table_avions"), tab_av, 0);
        label_av(fa, "av_t2_compteur", "avions.txt est illisible");
        return;
    }

    if (coche("av_coche_revision_depassee"))
    {
        for (i = 0; i < n; i++)
        {
            if (revisionDepassee(tab_av[i]) == 1)
            {
                tab_av[nb] = tab_av[i];
                nb++;
            }
        }

        n = nb;
    }

    if (coche("av_coche_tri_capacite"))
        trierParCapacite(tab_av, n);
    else if (coche("av_coche_tri_heures"))
        trierParHeures(tab_av, n);
    else
        trierParID(tab_av, n);

    afficher_avions(Wa("av_table_avions"), tab_av, n);

    if (n == 0)
        strcpy(texte, "Aucun avion trouvé");
    else
        snprintf(texte, sizeof(texte), "%d avion%s", n, n > 1 ? "s" : "");

    label_av(fa, "av_t2_compteur", texte);
}

/* combo DYNAMIQUE : vide dans Glade, remplie avec les constructeurs de avions.txt */
static void remplir_constructeurs(void)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa("av_combo_rech_constructeur"));
    char noms[20][50], avant[50];
    int i, n;

    lire_combo("av_combo_rech_constructeur", avant, sizeof(avant));
    remplissage = TRUE;
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    gtk_combo_box_append_text(c, "Tous");
    gtk_combo_box_set_active(c, 0);
    n = listerConstructeurs(noms, 20);

    for (i = 0; i < n; i++)
    {
        gtk_combo_box_append_text(c, noms[i]);

        if (strcmp(noms[i], avant) == 0)
            gtk_combo_box_set_active(c, i + 1);
    }

    remplissage = FALSE;
}

/* combo DYNAMIQUE de l'onglet Maintenance : "AV001 · TS-IMA" */
static void remplir_combo_avions(void)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa("av_combo_int_avion"));
    char texte[60], avant[60];
    int i, n;

    lire_combo("av_combo_int_avion", avant, sizeof(avant));
    remplissage = TRUE;
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    gtk_combo_box_append_text(c, "Tous les avions");
    gtk_combo_box_set_active(c, 0);
    n = actualiserAvions(tab_av, MAX_AVIONS);

    for (i = 0; i < n; i++)
    {
        snprintf(texte, sizeof(texte), "%s · %s", tab_av[i].id, tab_av[i].immatriculation);
        gtk_combo_box_append_text(c, texte);

        if (strcmp(texte, avant) == 0)
            gtk_combo_box_set_active(c, i + 1);
    }

    remplissage = FALSE;
}

static void tout_rafraichir(void)
{
    remplir_constructeurs();
    remplir_combo_avions();
    av_rechercher();
}

static void filtres_effacer(int etat)                /* etat : ligne de av_combo_rech_etat */
{
    remplissage = TRUE;
    ecrire_texte("av_entry_rech_id", "");
    ecrire_texte("av_entry_rech_modele", "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_rech_constructeur")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_rech_etat")), etat);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_rech_capacite")), 0);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("av_coche_revision_depassee")), FALSE);
    remplissage = FALSE;
}

void av_tous(void)
{
    filtres_effacer(0);
    tout_rafraichir();
}

void av_en_maintenance(void)
{
    filtres_effacer(2);
    av_rechercher();
}

/* ---------- onglet Ajouter / Modifier ---------- */

static void mode_fiche(gboolean modification)
{
    gtk_widget_set_sensitive(Wa("av_entry_id"), !modification);      /* la clé ne change pas */
    ui_bouton_actif(Wa("av_btnp_ajouter"), !modification);
    ui_bouton_actif(Wa("av_btn_modifier"), modification);
    ui_bouton_actif(Wa("av_btnd_supprimer"), modification);
    label_av(fa, "av_stitre_fiche", modification ? "Modifier un avion" : "Nouvel avion");
    label_av(fa, "av_t2_fiche", modification ? "L'ID ne peut pas être modifié."
                                             : "Double-clic sur une ligne de la liste pour charger un avion.");
}

void av_vider(void)
{
    ecrire_texte("av_entry_id", "");
    ecrire_texte("av_entry_immat", "");
    ecrire_texte("av_entry_modele", "");
    ecrire_texte("av_entry_echeance", "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_constructeur")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_etat")), 0);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_capacite")), 180);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_annee")), 2020);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_heures")), 0);
    mode_fiche(FALSE);
}

void av_nouveau(void)
{
    av_vider();
    ui_onglets_choisir(onglets_av, ONG_FICHE);
    gtk_widget_grab_focus(Wa("av_entry_id"));
}

void av_ouvrir_selection(void)
{
    char id[20], date[20];
    Avion a;

    if (avion_selection("av_table_avions", id) == 0)
    {
        toast_av(FALSE, "Choisissez d'abord un avion");
        return;
    }

    if (trouverAvion(id, &a) == 0)
    {
        toast_av(FALSE, "Cet avion n'existe plus");
        return;
    }

    ecrire_texte("av_entry_id", a.id);
    ecrire_texte("av_entry_immat", a.immatriculation);
    ecrire_texte("av_entry_modele", a.modele);
    iso_vers_texte(a.prochaine_revision, date);
    ecrire_texte("av_entry_echeance", date);
    choisir_combo("av_combo_constructeur", a.constructeur);
    choisir_combo("av_combo_etat", a.etat);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_capacite")), a.capacite);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_annee")), a.annee);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_heures")), a.heures_vol);
    mode_fiche(TRUE);
    ui_onglets_choisir(onglets_av, ONG_FICHE);
}

void av_ligne_activee(GtkTreePath *chemin)
{
    gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("av_table_avions"))), chemin);
    av_ouvrir_selection();
}

static Avion lire_fiche(void)                        /* formulaire -> structure */
{
    Avion a;
    char date[24];
    int i;

    memset(&a, 0, sizeof(a));
    lire_texte("av_entry_id", a.id, sizeof(a.id));
    lire_texte("av_entry_immat", a.immatriculation, sizeof(a.immatriculation));
    lire_texte("av_entry_modele", a.modele, sizeof(a.modele));

    for (i = 0; a.id[i] != '\0'; i++)                /* av011 -> AV011 */
        a.id[i] = g_ascii_toupper(a.id[i]);

    for (i = 0; a.immatriculation[i] != '\0'; i++)
        a.immatriculation[i] = g_ascii_toupper(a.immatriculation[i]);

    lire_combo("av_combo_constructeur", a.constructeur, sizeof(a.constructeur));         /* combo STATIQUE */
    lire_combo("av_combo_etat", a.etat, sizeof(a.etat));                                 /* combo STATIQUE */
    a.capacite = lire_nombre("av_spin_capacite");
    a.annee = lire_nombre("av_spin_annee");
    a.heures_vol = lire_nombre("av_spin_heures");
    lire_texte("av_entry_echeance", date, sizeof(date));
    texte_vers_iso(date, a.prochaine_revision, FALSE);

    return a;
}

/* message du back -> champ à marquer en rouge */
static void signaler(void)
{
    const char *m = messageAvion();

    if (g_str_has_prefix(m, "ID")) ui_marquer_erreur(Wa("av_entry_id"));
    else if (g_str_has_prefix(m, "Immatriculation")) ui_marquer_erreur(Wa("av_entry_immat"));
    else if (g_str_has_prefix(m, "Modèle")) ui_marquer_erreur(Wa("av_entry_modele"));
    else if (g_str_has_prefix(m, "Révision")) ui_marquer_erreur(Wa("av_entry_echeance"));

    toast_av(FALSE, m);
}

static void fiche_terminee(const char *texte)
{
    av_vider();
    tout_rafraichir();
    ui_onglets_choisir(onglets_av, ONG_LISTE);
    toast_av(TRUE, texte);
}

void av_ajouter(void)
{
    if (ui_bouton_est_off(Wa("av_btnp_ajouter")))
        return;

    if (ajouterAvion(lire_fiche()) == 1)
        fiche_terminee("Avion ajouté");
    else
        signaler();
}

void av_modifier(void)
{
    Avion a = lire_fiche();

    if (ui_bouton_est_off(Wa("av_btn_modifier")))
        return;

    if (modifierAvion(a.id, a) == 1)
        fiche_terminee("Avion modifié");
    else
        signaler();
}

void av_supprimer(void)
{
    GtkWidget *d;
    char id[20];
    int r;

    if (ui_bouton_est_off(Wa("av_btnd_supprimer")))
        return;

    lire_texte("av_entry_id", id, sizeof(id));
    d = gtk_message_dialog_new(GTK_WINDOW(fa), GTK_DIALOG_MODAL, GTK_MESSAGE_OTHER, GTK_BUTTONS_NONE,
                               "Supprimer l'avion %s ?", id);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "Sa fiche et son historique seront effacés.");
    gtk_window_set_title(GTK_WINDOW(d), "Confirmation");
    gtk_container_set_border_width(GTK_CONTAINER(d), 12);
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(d), "Annuler", GTK_RESPONSE_NO), "ca-btn-fantome");
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(d), "Supprimer", GTK_RESPONSE_YES), "ca-btn-danger");
    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_NO);
    r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);

    if (r != GTK_RESPONSE_YES)
        return;

    if (supprimerAvion(id) == 1)
        fiche_terminee("Avion supprimé");
    else
        toast_av(FALSE, messageAvion());
}

/* ---------- onglet Disponibilité (fonction spécifique) ---------- */

/* identifiants des lignes de av_combo_vol ; la ligne 0 est « Créneau libre » */
static int id_vols[MAX_VOLS_AV];

/* combo DYNAMIQUE : les vols à venir de vols.txt, du plus proche au plus lointain */
static void remplir_combo_vols(int garder)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa("av_combo_vol"));
    char texte[120], maintenant[17];
    time_t t = time(NULL);
    DemandeVol x;
    int i, j, n, nb = 1, choix = 0;

    strftime(maintenant, sizeof(maintenant), "%Y-%m-%d %H:%M", localtime(&t));
    n = chargerVolsAvion(tab_vols, MAX_VOLS_AV);

    for (i = 0; i < n - 1; i++)                      /* tri à bulles par date de départ */
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (strcmp(tab_vols[j].depart, tab_vols[j + 1].depart) > 0)
            {
                x = tab_vols[j];
                tab_vols[j] = tab_vols[j + 1];
                tab_vols[j + 1] = x;
            }
        }
    }

    remplissage = TRUE;
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    gtk_combo_box_append_text(c, "Créneau libre");
    id_vols[0] = 0;

    for (i = 0; i < n && nb < MAX_VOLS_AV; i++)
    {
        if (strcmp(tab_vols[i].depart, maintenant) <= 0)
            continue;

        snprintf(texte, sizeof(texte), "%s · %s → %s", tab_vols[i].numero, tab_vols[i].ville_dep, tab_vols[i].ville_arr);
        gtk_combo_box_append_text(c, texte);
        id_vols[nb] = tab_vols[i].id;

        if (tab_vols[i].id == garder)
            choix = nb;

        nb++;
    }

    gtk_combo_box_set_active(c, choix);
    remplissage = FALSE;
}

static int vol_courant(void)                         /* 0 = créneau libre */
{
    int i = gtk_combo_box_get_active(GTK_COMBO_BOX(Wa("av_combo_vol")));
    return i > 0 ? id_vols[i] : 0;
}

static int lire_creneau(DemandeVol *v)               /* 0 si une date est fausse */
{
    char t[24];

    memset(v, 0, sizeof(*v));
    v->id = vol_courant();
    lire_texte("av_entry_depart_dispo", t, sizeof(t));
    texte_vers_iso(t, v->depart, TRUE);
    lire_texte("av_entry_arrivee_dispo", t, sizeof(t));
    texte_vers_iso(t, v->arrivee, TRUE);
    v->passagers = lire_nombre("av_spin_passagers_prevus");

    if (v->depart[0] == '\0')
    {
        ui_marquer_erreur(Wa("av_entry_depart_dispo"));
        toast_av(FALSE, "Départ : jj/mm/aaaa hh:mm");
        return 0;
    }

    if (v->arrivee[0] == '\0' || strcmp(v->arrivee, v->depart) <= 0)
    {
        ui_marquer_erreur(Wa("av_entry_arrivee_dispo"));
        toast_av(FALSE, v->arrivee[0] == '\0' ? "Arrivée : jj/mm/aaaa hh:mm" : "L'arrivée doit suivre le départ");
        return 0;
    }

    return 1;
}

void av_disponibles(void)
{
    static Avion dispo[MAX_AVIONS];
    GtkTreeModel *m;
    GtkTreeIter it;
    DemandeVol v, vol;
    gboolean ok;
    gchar *t;
    int n;

    if (fa == NULL || remplissage)
        return;

    if (lire_creneau(&v) == 0)
    {
        afficher_avions(Wa("av_table_dispo"), dispo, 0);
        av_avion_choisi();
        return;
    }

    n = chercherAvionsDisponibles(v, coche("av_coche_exclure_revision"), dispo, MAX_AVIONS);

    if (n < 0)
        n = 0;

    if (coche("av_coche_moins_heures"))
        trierParHeures(dispo, n);
    else
        trierParCapacite(dispo, n);

    afficher_avions(Wa("av_table_dispo"), dispo, n);

    /* choisir l'avion déjà affecté au vol, sinon le premier */
    m = gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("av_table_dispo")));
    ok = gtk_tree_model_get_iter_first(m, &it);

    if (ok)
        gtk_tree_selection_select_iter(gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("av_table_dispo"))), &it);

    if (v.id != 0 && trouverVol(v.id, &vol) == 1)
    {
        for (; ok; ok = gtk_tree_model_iter_next(m, &it))
        {
            gtk_tree_model_get(m, &it, A_IMMAT, &t, -1);

            if (strcmp(t, vol.avion) == 0)
                gtk_tree_selection_select_iter(gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("av_table_dispo"))), &it);

            g_free(t);
        }
    }

    av_avion_choisi();
}

void av_vol_choisi(void)                             /* remplit le créneau avec le vol choisi */
{
    DemandeVol v;
    char t[24];

    if (fa == NULL || remplissage)
        return;

    if (vol_courant() != 0 && trouverVol(vol_courant(), &v) == 1)
    {
        remplissage = TRUE;
        iso_vers_texte(v.depart, t);
        ecrire_texte("av_entry_depart_dispo", t);
        iso_vers_texte(v.arrivee, t);
        ecrire_texte("av_entry_arrivee_dispo", t);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("av_spin_passagers_prevus")), v.passagers > 0 ? v.passagers : 1);
        remplissage = FALSE;
        av_disponibles();
    }

    /* les heures d'un vol existant se changent dans le module Vols */
    gtk_widget_set_sensitive(Wa("av_entry_depart_dispo"), vol_courant() == 0);
    gtk_widget_set_sensitive(Wa("av_entry_arrivee_dispo"), vol_courant() == 0);
    av_avion_choisi();
}

static gboolean remplie(const char *table)
{
    GtkTreeIter it;
    return gtk_tree_model_get_iter_first(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa(table))), &it);
}

/* PlacesDisponibles = CapaciteMax - PlacesReservees */
void av_avion_choisi(void)
{
    char id[20], t[200];
    DemandeVol v;
    Avion a;
    int reservees;
    gboolean ok;

    if (fa == NULL || remplissage)
        return;

    ok = avion_selection("av_table_dispo", id) == 1 && trouverAvion(id, &a) == 1;
    ui_bouton_actif(Wa("av_btn_selectionner_avion"), ok && vol_courant() != 0);

    if (!ok)
    {
        label_av(fa, "av_t2_resume_dispo", remplie("av_table_dispo") ? "Choisissez un avion dans la liste." : "Aucun avion disponible sur ce créneau.");
        return;
    }

    if (vol_courant() != 0 && trouverVol(vol_courant(), &v) == 1)
    {
        reservees = compterReservations(v.id);
        snprintf(t, sizeof(t), "%s : %d places − %d réservées = %d disponibles%s", a.immatriculation, a.capacite, reservees,
                 placesDisponibles(a.capacite, reservees), strcmp(v.avion, a.immatriculation) == 0 ? " · avion actuel du vol" : "");
    }
    else
        snprintf(t, sizeof(t), "%s : %d places. Choisissez un vol pour affecter l'avion.", a.immatriculation, a.capacite);

    label_av(fa, "av_t2_resume_dispo", t);
}

void av_affecter(void)
{
    char id[20], t[80];
    DemandeVol v;

    if (ui_bouton_est_off(Wa("av_btn_selectionner_avion")) || lire_creneau(&v) == 0)
        return;

    avion_selection("av_table_dispo", id);

    if (affecterAvion(v, id) == 0)
    {
        toast_av(FALSE, messageAvion());
        return;
    }

    trouverVol(v.id, &v);
    snprintf(t, sizeof(t), "%s affecté au vol %s", v.avion, v.numero);
    toast_av(TRUE, t);
    av_disponibles();
}

/* ---------- onglet Maintenance (options 1 et 2) ---------- */

static void avion_intervention(char *id)             /* "AV001 · TS-IMA" -> "AV001", "" = tous */
{
    char t[60];

    lire_combo("av_combo_int_avion", t, sizeof(t));
    g_strlcpy(id, g_str_has_prefix(t, "AV") ? t : "", 6);
}

void av_historique(void)
{
    static Intervention tab[MAX_INTERVENTIONS];
    GtkListStore *liste;
    GtkTreeIter ligne;
    char id[6], date[20], duree[16], cout[32], t[100];
    double total = 0;
    int i, n;

    if (fa == NULL || remplissage)
        return;

    avion_intervention(id);
    n = listerInterventions(id, tab, MAX_INTERVENTIONS);
    liste = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("av_table_histo"))));
    gtk_list_store_clear(liste);

    for (i = 0; i < n; i++)
    {
        iso_vers_texte(tab[i].date, date);
        snprintf(duree, sizeof(duree), "%d h", tab[i].duree);
        ui_montant(tab[i].cout, cout, sizeof(cout));
        total = total + tab[i].cout;
        gtk_list_store_append(liste, &ligne);
        gtk_list_store_set(liste, &ligne, 0, tab[i].id_avion, 1, date, 2, tab[i].type, 3, duree, 4, cout, -1);
    }

    if (n == 0)
        strcpy(t, "Aucune intervention enregistrée");
    else
    {
        ui_montant(total, cout, sizeof(cout));
        snprintf(t, sizeof(t), "%d intervention%s · coût total %s", n, n > 1 ? "s" : "", cout);
    }

    label_av(fa, "av_t2_histo", t);
}

void av_type_choisi(void)                            /* la prochaine échéance ne concerne qu'une révision */
{
    char type[31];

    if (fa == NULL || remplissage)
        return;

    lire_combo("av_combo_int_type", type, sizeof(type));                                 /* combo STATIQUE */
    gtk_widget_set_sensitive(Wa("av_entry_int_prochaine"), strcmp(type, "Révision") == 0);
}

void av_intervention(void)
{
    Intervention x;
    char t[32], prochaine[24], *fin;
    const char *m;
    int i;

    memset(&x, 0, sizeof(x));
    avion_intervention(x.id_avion);
    lire_combo("av_combo_int_type", x.type, sizeof(x.type));
    lire_texte("av_entry_int_date", t, sizeof(t));
    texte_vers_iso(t, x.date, FALSE);
    x.duree = lire_nombre("av_spin_duree");
    lire_texte("av_entry_cout", t, sizeof(t));

    for (i = 0; t[i] != '\0'; i++)
    {
        if (t[i] == ',')
            t[i] = '.';
    }

    x.cout = strtod(t, &fin);

    if (t[0] == '\0' || *fin != '\0')
        x.cout = -1;                                 /* refusé par le back */

    lire_texte("av_entry_int_prochaine", t, sizeof(t));
    texte_vers_iso(t, prochaine, FALSE);

    if (ajouterIntervention(x, prochaine) == 0)
    {
        m = messageAvion();

        if (g_str_has_prefix(m, "Date")) ui_marquer_erreur(Wa("av_entry_int_date"));
        else if (g_str_has_prefix(m, "Coût")) ui_marquer_erreur(Wa("av_entry_cout"));
        else if (g_str_has_prefix(m, "Prochaine")) ui_marquer_erreur(Wa("av_entry_int_prochaine"));

        toast_av(FALSE, m);
        return;
    }

    ecrire_texte("av_entry_cout", "");
    ecrire_texte("av_entry_int_prochaine", "");
    toast_av(TRUE, "Intervention enregistrée");
    tout_rafraichir();
    av_historique();
}

/* ---------- ouverture ---------- */

/* relit les fichiers : un autre module a pu les changer */
static void onglet_montre(GtkNotebook *carnet, gpointer page, guint i, gpointer d)
{
    if (fa == NULL)
        return;

    if (i == ONG_LISTE)
        av_rechercher();
    else if (i == ONG_DISPO)
    {
        remplir_combo_vols(vol_courant());

        if (vol_courant() != 0)
            av_vol_choisi();
        else
            av_avion_choisi();
    }
    else if (i == ONG_MAINT)
        av_historique();
}

static void page_montree(Shell *s, int index)        /* appelée par la coquille quand on change de page */
{
    char t[90];
    int n;

    if (suite_admin != NULL)
        suite_admin(s, index);                       /* la fonction d'un autre module, s'il y en a une */

    if (fa == NULL || gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->pages), index) != Wa("av_vbox_module"))
        return;

    n = controlerMaintenance();                      /* option 1 : échéance atteinte -> En_Maintenance */

    if (n > 0)
    {
        snprintf(t, sizeof(t), "%d avion%s passé%s en maintenance (révision atteinte)", n, n > 1 ? "s" : "", n > 1 ? "s" : "");
        toast_av(FALSE, t);
    }

    onglet_montre(NULL, NULL, ui_onglets_actif(onglets_av), NULL);
}

static void theme_change_av(void)                    /* les couleurs sont écrites dans les listes */
{
    if (fa != NULL)
        onglet_montre(NULL, NULL, ui_onglets_actif(onglets_av), NULL);
}

static void fermeture_admin(GtkWidget *w, gpointer d)
{
    theme_oublier(theme_change_av);
    fa = NULL;
    onglets_av = NULL;                               /* libéré avec la fenêtre */
}

void av_admin_ouvrir(GtkWidget *fenetre)
{
    static const char *codes[] = {"liste", "fiche", "dispo", "maint"};
    static const char *titres[] = {"AVION", "DATE", "TYPE", "DURÉE", "COÛT"};
    GtkListStore *liste;
    char jour[11], t[20];
    Shell *s;
    int i;

    fa = fenetre;
    onglets_av = ui_onglets_attacher(fa, "av", codes, 4);
    g_signal_connect(Wa("av_notebook_onglets"), "switch-page", G_CALLBACK(onglet_montre), NULL);
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_admin), NULL);

    remplissage = TRUE;
    colonnes_avions(Wa("av_table_avions"), FALSE);
    colonnes_avions(Wa("av_table_dispo"), FALSE);

    for (i = 0; i < 5; i++)
        ui_colonne(GTK_TREE_VIEW(Wa("av_table_histo")), titres[i], i, -1, 0, i == 0);

    liste = gtk_list_store_new(5, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("av_table_histo")), GTK_TREE_MODEL(liste));
    g_object_unref(liste);

    ui_indice(Wa("av_entry_id"), "AV001");
    ui_indice(Wa("av_entry_immat"), "TS-IMA");
    ui_indice(Wa("av_entry_modele"), "A320-neo");
    ui_indice(Wa("av_entry_echeance"), "jj/mm/aaaa");
    ui_indice(Wa("av_entry_depart_dispo"), "jj/mm/aaaa hh:mm");
    ui_indice(Wa("av_entry_arrivee_dispo"), "jj/mm/aaaa hh:mm");
    ui_indice(Wa("av_entry_int_date"), "jj/mm/aaaa");
    ui_indice(Wa("av_entry_int_prochaine"), "jj/mm/aaaa");
    ui_indice(Wa("av_entry_cout"), "ex. 4500");
    aujourdhui(jour);
    iso_vers_texte(jour, t);
    ecrire_texte("av_entry_int_date", t);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_int_type")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_rech_etat")), 0);
    remplissage = FALSE;

    av_vider();
    remplir_combo_vols(0);
    remplissage = TRUE;
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("av_combo_vol")), 1);      /* le prochain vol, s'il existe */
    remplissage = FALSE;
    tout_rafraichir();
    av_avion_choisi();
    theme_ecouter(theme_change_av);

    s = shell_de(fenetre);

    if (s != NULL)
    {
        suite_admin = s->montree;                    /* on garde la fonction déjà branchée */
        s->montree = page_montree;
    }
}

/* #####################################################################
 * 3. ESPACE PERSONNEL : consultation, lecture seule
 * ##################################################################### */

void av_consulter(void)
{
    static Avion tab[MAX_AVIONS];
    char mot[60];
    Shell *s;
    int n;

    if (fe == NULL)
        return;

    g_strlcpy(mot, gtk_entry_get_text(GTK_ENTRY(We("av_entry_consultation_recherche"))), sizeof(mot));
    g_strstrip(mot);
    n = chercherAvionConsultation(mot, tab, MAX_AVIONS);
    afficher_avions(We("av_table_consultation"), tab, n > 0 ? n : 0);
    s = shell_de(fe);

    if (n <= 0 && s != NULL)
        anim_toast(&s->toast, FALSE, n == 0 ? "Aucun avion trouvé" : "avions.txt est illisible");
}

static void fermeture_espace(GtkWidget *w, gpointer d)
{
    fe = NULL;
}

void av_espace_ouvrir(GtkWidget *fenetre)
{
    fe = fenetre;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_espace), NULL);
    colonnes_avions(We("av_table_consultation"), TRUE);
    ui_indice(We("av_entry_consultation_recherche"), "AV001, TS-IMA ou A320");
    av_consulter();
}
