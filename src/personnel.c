/*
 * personnel.c — module 4 « Gestion du personnel navigant » (un seul .c, un seul .h)
 *
 *   1. back                      personnel.txt, vols.txt (lu seulement), affectations.txt
 *   2. espace administrateur     liste, fiche, statistiques, licences
 *   3. espace personnel          planning, vols disponibles, profil
 *
 * callbacks.c appelle les fonctions des parties 2 et 3 ; elles appellent celles de la partie 1.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "personnel.h"
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"

/* #####################################################################
 * 1. BACK : fonctions sur les fichiers .txt
 * ##################################################################### */

/* lit un membre dans le fichier ; renvoie 1 si la lecture a marche */
static int lire_membre(FILE *f, Membre *m)
{
    int n = fscanf(f, " %6[^;];%30[^;];%30[^;];%d/%d/%d;%c;%20[^;];%20[^;];%8[^;];%50[^;];%20[^;];%d/%d/%d;%20[^;];%d/%d/%d;%d",
                   m->matricule, m->nom, m->prenom, &m->naissance.jour, &m->naissance.mois, &m->naissance.annee,
                   &m->sexe, m->poste, m->base, m->tel, m->email,
                   m->licence, &m->exp_licence.jour, &m->exp_licence.mois, &m->exp_licence.annee,
                   m->qualif, &m->exp_qualif.jour, &m->exp_qualif.mois, &m->exp_qualif.annee, &m->disponible);
    if (n == 20)
        return 1;
    else
        return 0;
}

/* ecrit un membre sur une ligne du fichier */
static void ecrire_membre(FILE *f, Membre m)
{
    fprintf(f, "%s;%s;%s;%02d/%02d/%04d;%c;%s;%s;%s;%s;%s;%02d/%02d/%04d;%s;%02d/%02d/%04d;%d\n",
            m.matricule, m.nom, m.prenom, m.naissance.jour, m.naissance.mois, m.naissance.annee,
            m.sexe, m.poste, m.base, m.tel, m.email,
            m.licence, m.exp_licence.jour, m.exp_licence.mois, m.exp_licence.annee,
            m.qualif, m.exp_qualif.jour, m.exp_qualif.mois, m.exp_qualif.annee, m.disponible);
}

/* ===================== administrateur ===================== */

Membre chercher_membre(char *filename, char *matricule)
{
    Membre m;
    int tr = 0;
    FILE *f = fopen(filename, "r");
    memset(&m, 0, sizeof m);
    if (f != NULL)
    {
        while (tr == 0 && lire_membre(f, &m) == 1)
        {
            if (strcmp(m.matricule, matricule) == 0)
                tr = 1;
        }
        fclose(f);
    }
    if (tr == 0)
        strcpy(m.matricule, "-1");
    return m;
}

int ajouter_membre(char *filename, Membre m)
{
    FILE *f;
    Membre x = chercher_membre(filename, m.matricule);
    if (strcmp(x.matricule, "-1") != 0)
        return 0;                                  /* matricule deja utilise */
    f = fopen(filename, "a");
    if (f == NULL)
        return -1;
    ecrire_membre(f, m);
    fclose(f);
    return 1;
}

/* recopie le fichier dans tmp_personnel.txt ; la ligne du matricule est
   remplacee par *nouv (modification) ou sautee si nouv vaut NULL (suppression) */
static int recopier_membres(char *filename, char *matricule, Membre *nouv)
{
    int tr = 0;
    Membre m;
    FILE *f = fopen(filename, "r");
    FILE *f2 = fopen("tmp_personnel.txt", "w");
    if (f == NULL || f2 == NULL)
    {
        if (f != NULL) fclose(f);
        if (f2 != NULL) fclose(f2);
        return -1;
    }
    while (lire_membre(f, &m) == 1)
    {
        if (strcmp(m.matricule, matricule) == 0)
        {
            tr = 1;
            if (nouv != NULL)
                ecrire_membre(f2, *nouv);
        }
        else
            ecrire_membre(f2, m);
    }
    fclose(f);
    fclose(f2);
    if (tr == 1)
    {
        remove(filename);
        rename("tmp_personnel.txt", filename);
    }
    else
        remove("tmp_personnel.txt");
    return tr;
}

int modifier_membre(char *filename, char *matricule, Membre nouv)
{
    strcpy(nouv.matricule, matricule);             /* la cle ne change jamais */
    return recopier_membres(filename, matricule, &nouv);
}

int supprimer_membre(char *filename, char *matricule)
{
    return recopier_membres(filename, matricule, NULL);
}

/* ===================== controles de saisie ===================== */

int matricule_valide(char *matricule)              /* PN + 4 chiffres, ex. PN1007 */
{
    int i;
    if (strlen(matricule) != 6 || matricule[0] != 'P' || matricule[1] != 'N')
        return 0;
    for (i = 2; i < 6; i++)
    {
        if (matricule[i] < '0' || matricule[i] > '9')
            return 0;
    }
    return 1;
}

int tel_per_valide(char *tel)                      /* 8 chiffres */
{
    int i;
    if (strlen(tel) != 8)
        return 0;
    for (i = 0; i < 8; i++)
    {
        if (tel[i] < '0' || tel[i] > '9')
            return 0;
    }
    return 1;
}

int email_per_valide(char *email)                  /* texte@texte.texte, sans espace ni ; */
{
    char *a = strchr(email, '@'), *point;
    if (a == NULL || a == email || strchr(email, ' ') != NULL || strchr(email, ';') != NULL)
        return 0;
    point = strrchr(a, '.');
    if (point == NULL || point == a + 1 || point[1] == '\0')
        return 0;
    return 1;
}

int date_per_existe(DatePer d)                     /* refuse le 31/04, le 29/02 hors annee bissextile... */
{
    int jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((d.annee % 4 == 0 && d.annee % 100 != 0) || d.annee % 400 == 0)
        jours[1] = 29;
    if (d.annee < 1900 || d.mois < 1 || d.mois > 12)
        return 0;
    if (d.jour < 1 || d.jour > jours[d.mois - 1])
        return 0;
    return 1;
}

DatePer date_per_du_jour(void)
{
    DatePer d;
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    d.jour = now->tm_mday;
    d.mois = now->tm_mon + 1;
    d.annee = now->tm_year + 1900;
    return d;
}

int age_membre(DatePer n)
{
    DatePer auj = date_per_du_jour();
    int age = auj.annee - n.annee;
    if (auj.mois < n.mois || (auj.mois == n.mois && auj.jour < n.jour))
        age--;
    return age;
}

/* un nom : pas vide, pas de chiffre, pas de ; */
static int nom_correct(char *nom)
{
    int i;
    if (strlen(nom) == 0)
        return 0;
    for (i = 0; nom[i] != '\0'; i++)
    {
        if ((nom[i] >= '0' && nom[i] <= '9') || nom[i] == ';')
            return 0;
    }
    return 1;
}

int verifier_membre(Membre m, char *message)
{
    strcpy(message, "");
    if (matricule_valide(m.matricule) == 0)
        strcpy(message, "Matricule : PN suivi de 4 chiffres (ex. PN1007)");
    else if (nom_correct(m.nom) == 0)
        strcpy(message, "Nom invalide (pas de chiffre)");
    else if (nom_correct(m.prenom) == 0)
        strcpy(message, "Prénom invalide (pas de chiffre)");
    else if (date_per_existe(m.naissance) == 0)
        strcpy(message, "Date de naissance invalide");
    else if (age_membre(m.naissance) < 18)
        strcpy(message, "Date de naissance : 18 ans minimum");
    else if (groupe_poste(m.poste) == -1)
        strcpy(message, "Choisissez un poste");
    else if (strlen(m.base) == 0)
        strcpy(message, "Choisissez une base d'attache");
    else if (tel_per_valide(m.tel) == 0)
        strcpy(message, "Téléphone : 8 chiffres");
    else if (email_per_valide(m.email) == 0)
        strcpy(message, "E-mail invalide");
    if (strlen(message) == 0)
        return 1;
    return 0;
}

/* ===================== recherche, filtre et tri ===================== */

int charger_membres(char *filename, Membre t[], int max)
{
    int n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (n < max && lire_membre(f, &t[n]) == 1)
        n++;
    fclose(f);
    return n;
}

/* copie en minuscules (les lettres accentuees restent telles quelles) */
static void en_minuscules(char *source, char *dest, int taille)
{
    int i;
    for (i = 0; source[i] != '\0' && i < taille - 1; i++)
    {
        if (source[i] >= 'A' && source[i] <= 'Z')
            dest[i] = source[i] + 32;
        else
            dest[i] = source[i];
    }
    dest[i] = '\0';
}

/* membres dont le matricule, le nom, le prenom ou le poste contient le mot (mot vide = tous) */
int rechercher_membres(char *filename, char *mot, Membre r[])
{
    Membre m;
    int k = 0;
    char cle[64], texte[128], bas[128];
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    en_minuscules(mot, cle, 64);
    while (k < MAX_MEMBRES && lire_membre(f, &m) == 1)
    {
        sprintf(texte, "%s %s %s %s %s", m.matricule, m.nom, m.prenom, m.nom, m.poste);
        en_minuscules(texte, bas, 128);
        if (strstr(bas, cle) != NULL)
        {
            r[k] = m;
            k++;
        }
    }
    fclose(f);
    return k;
}

/* tri a bulles sur le nom, puis sur le prenom si les noms sont egaux */
void trier_membres_nom(Membre t[], int n, int croissant)
{
    int i, j, c;
    Membre aux;
    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            c = strcmp(t[j].nom, t[j + 1].nom);
            if (c == 0)
                c = strcmp(t[j].prenom, t[j + 1].prenom);
            if ((croissant == 1 && c > 0) || (croissant == 0 && c < 0))
            {
                aux = t[j];
                t[j] = t[j + 1];
                t[j + 1] = aux;
            }
        }
    }
}

/* liste des bases differentes du fichier (pour la combo box dynamique) */
int bases_membres(char *filename, char bases[][21], int max)
{
    Membre m;
    int n = 0, i, existe;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (lire_membre(f, &m) == 1)
    {
        existe = 0;
        for (i = 0; i < n; i++)
        {
            if (strcmp(bases[i], m.base) == 0)
                existe = 1;
        }
        if (existe == 0 && n < max)
        {
            strcpy(bases[n], m.base);
            n++;
        }
    }
    fclose(f);
    return n;
}

/* ===================== espace personnel ===================== */

int modifier_coordonnees_membre(char *filename, char *matricule, char *tel, char *email, int disponible)
{
    Membre m = chercher_membre(filename, matricule);
    if (strcmp(m.matricule, "-1") == 0)
        return 0;
    if (tel_per_valide(tel) == 0 || email_per_valide(email) == 0 || strlen(email) > 50)
        return 0;
    strcpy(m.tel, tel);
    strcpy(m.email, email);
    m.disponible = disponible;
    return modifier_membre(filename, matricule, m);
}

/* ===================== vols (fichier du module 2, lu seulement) ===================== */

/* une ligne : id;depart;arrivee;AAAA-MM-JJ HH:MM;AAAA-MM-JJ HH:MM;prix;escales */
int charger_vols_per(char *filename, VolPer t[], int max)
{
    char ligne[512];
    int n = 0;
    VolPer v;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (n < max && fgets(ligne, 512, f) != NULL)
    {
        if (sscanf(ligne, "%d;%40[^;];%40[^;];%16[^;];%16[^;\n]", &v.id, v.depart, v.arrivee, v.date_dep, v.date_arr) == 5)
        {
            /* le numero est le 8e champ ; s'il manque, on l'ecrit a partir de l'id */
            if (sscanf(ligne, "%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%11[^;\n]", v.numero) != 1)
                sprintf(v.numero, "TU%d", v.id);
            t[n] = v;
            n++;
        }
    }
    fclose(f);
    return n;
}

VolPer chercher_vol_per(char *filename, int id)
{
    static VolPer t[MAX_VOLS_PER];
    VolPer v;
    int i, n = charger_vols_per(filename, t, MAX_VOLS_PER);
    memset(&v, 0, sizeof v);
    v.id = -1;
    for (i = 0; i < n; i++)
    {
        if (t[i].id == id)
            v = t[i];
    }
    return v;
}

/* "AAAA-MM-JJ HH:MM" -> nombre de secondes, pour calculer une difference */
static time_t en_secondes(char *texte)
{
    struct tm d;
    memset(&d, 0, sizeof d);
    sscanf(texte, "%d-%d-%d %d:%d", &d.tm_year, &d.tm_mon, &d.tm_mday, &d.tm_hour, &d.tm_min);
    d.tm_year = d.tm_year - 1900;
    d.tm_mon = d.tm_mon - 1;
    d.tm_isdst = -1;
    return mktime(&d);
}

int duree_vol_per(VolPer v)
{
    return (int)(difftime(en_secondes(v.date_arr), en_secondes(v.date_dep)) / 60);
}

void maintenant(char *texte)
{
    time_t t = time(NULL);
    strftime(texte, 17, "%Y-%m-%d %H:%M", localtime(&t));
}

/* tri a bulles des vols par date de depart */
static void trier_vols_date(VolPer t[], int n)
{
    int i, j;
    VolPer aux;
    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (strcmp(t[j].date_dep, t[j + 1].date_dep) > 0)
            {
                aux = t[j];
                t[j] = t[j + 1];
                t[j + 1] = aux;
            }
        }
    }
}

/* ===================== fonction specifique : affectations ===================== */

/* equipage d'un vol : 1 pilote, 1 copilote, 1 chef de cabine, 3 hotesses/stewards */
int groupe_poste(char *poste)
{
    if (strcmp(poste, "Pilote") == 0)
        return 0;
    if (strcmp(poste, "Copilote") == 0)
        return 1;
    if (strcmp(poste, "Chef de cabine") == 0)
        return 2;
    if (strcmp(poste, "Hôtesse") == 0 || strcmp(poste, "Steward") == 0)
        return 3;
    return -1;
}

int places_poste(char *poste)
{
    int g = groupe_poste(poste);
    if (g == 3)
        return 3;
    if (g == -1)
        return 0;
    return 1;
}

int est_affecte(char *fic_affect, char *matricule, int id_vol)
{
    char m[7];
    int id, tr = 0;
    FILE *f = fopen(fic_affect, "r");
    if (f == NULL)
        return 0;
    while (fscanf(f, " %6[^;];%d", m, &id) == 2)
    {
        if (id == id_vol && strcmp(m, matricule) == 0)
            tr = 1;
    }
    fclose(f);
    return tr;
}

/* combien de membres du meme groupe de poste sont deja sur ce vol ? */
int compter_poste_vol(char *fic_affect, char *fic_personnel, int id_vol, char *poste)
{
    char mat[7];
    int id, n = 0;
    Membre m;
    FILE *f = fopen(fic_affect, "r");
    if (f == NULL)
        return 0;
    while (fscanf(f, " %6[^;];%d", mat, &id) == 2)
    {
        if (id == id_vol)
        {
            m = chercher_membre(fic_personnel, mat);
            if (strcmp(m.matricule, "-1") != 0 && groupe_poste(m.poste) == groupe_poste(poste))
                n++;
        }
    }
    fclose(f);
    return n;
}

/* la date d'expiration couvre-t-elle le jour d'arrivee du vol ? */
static int valable_le(DatePer d, char *date_vol)
{
    char texte[40];
    sprintf(texte, "%04d-%02d-%02d", d.annee, d.mois, d.jour);
    if (strncmp(texte, date_vol, 10) >= 0)
        return 1;
    return 0;
}

/* 1 = possible ; sinon un code expliquant le refus (voir message_affectation) */
static int controler_affectation(char *fic_affect, char *fic_personnel, char *fic_vols, Membre m, VolPer v)
{
    static VolPer mes_vols[MAX_VOLS_PER];
    char now[17];
    int i, n;
    if (v.id == -1 || strcmp(m.matricule, "-1") == 0)
        return 0;
    maintenant(now);
    if (strcmp(v.date_dep, now) <= 0)
        return -2;                                 /* vol deja parti */
    if (m.disponible == 0)
        return -3;
    if (strcmp(m.licence, "-") == 0 || strcmp(m.qualif, "-") == 0
        || valable_le(m.exp_licence, v.date_arr) == 0 || valable_le(m.exp_qualif, v.date_arr) == 0)
        return -4;                                 /* licence ou qualification expiree ce jour-la */
    if (est_affecte(fic_affect, m.matricule, v.id) == 1)
        return -5;
    if (compter_poste_vol(fic_affect, fic_personnel, v.id, m.poste) >= places_poste(m.poste))
        return -6;                                 /* plus de place pour ce poste */
    n = planning_membre(fic_affect, fic_vols, m.matricule, mes_vols);
    for (i = 0; i < n; i++)
    {
        /* deux vols se chevauchent si chacun commence avant la fin de l'autre */
        if (strcmp(v.date_dep, mes_vols[i].date_arr) < 0 && strcmp(mes_vols[i].date_dep, v.date_arr) < 0)
            return -7;
    }
    return 1;
}

int affecter_membre(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule, int id_vol)
{
    Membre m = chercher_membre(fic_personnel, matricule);
    VolPer v = chercher_vol_per(fic_vols, id_vol);
    int code = controler_affectation(fic_affect, fic_personnel, fic_vols, m, v);
    FILE *f;
    if (code != 1)
        return code;
    f = fopen(fic_affect, "a");
    if (f == NULL)
        return -1;
    fprintf(f, "%s;%d\n", matricule, id_vol);
    fclose(f);
    return 1;
}

char *message_affectation(int code)
{
    if (code == 1)
        return "Affectation confirmée";
    else if (code == 0)
        return "Vol ou membre introuvable";
    else if (code == -2)
        return "Ce vol est déjà parti";
    else if (code == -3)
        return "Vous êtes indisponible (voir Mon profil)";
    else if (code == -4)
        return "Licence ou qualification expirée à cette date";
    else if (code == -5)
        return "Vous êtes déjà sur ce vol";
    else if (code == -6)
        return "Plus de place pour votre poste sur ce vol";
    else if (code == -7)
        return "Ce vol chevauche un autre de vos vols";
    else
        return "Erreur d'accès à affectations.txt";
}

/* recopie affectations.txt sans certaines lignes ; id_vol = -1 : tous les vols du membre */
static int recopier_affectations(char *fic_affect, char *matricule, int id_vol)
{
    char m[7];
    int id, nb = 0;
    FILE *f = fopen(fic_affect, "r");
    FILE *f2 = fopen("tmp_affectations.txt", "w");
    if (f == NULL || f2 == NULL)
    {
        if (f != NULL) fclose(f);
        if (f2 != NULL) fclose(f2);
        return -1;
    }
    while (fscanf(f, " %6[^;];%d", m, &id) == 2)
    {
        if (strcmp(m, matricule) == 0 && (id_vol == -1 || id == id_vol))
            nb++;
        else
            fprintf(f2, "%s;%d\n", m, id);
    }
    fclose(f);
    fclose(f2);
    remove(fic_affect);
    rename("tmp_affectations.txt", fic_affect);
    return nb;                                     /* nombre de lignes retirees */
}

int retirer_affectation(char *fic_affect, char *matricule, int id_vol)
{
    return recopier_affectations(fic_affect, matricule, id_vol);
}

int supprimer_affectations_membre(char *fic_affect, char *matricule)
{
    return recopier_affectations(fic_affect, matricule, -1);
}

/* tous les vols du membre (passes et a venir), tries par date */
int planning_membre(char *fic_affect, char *fic_vols, char *matricule, VolPer r[])
{
    static VolPer t[MAX_VOLS_PER];
    int i, k = 0, n = charger_vols_per(fic_vols, t, MAX_VOLS_PER);
    for (i = 0; i < n; i++)
    {
        if (est_affecte(fic_affect, matricule, t[i].id) == 1)
        {
            r[k] = t[i];
            k++;
        }
    }
    trier_vols_date(r, k);
    return k;
}

/* vols a venir ou il reste une place pour le poste du membre et ou il n'est pas deja */
int vols_disponibles(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule, VolPer r[])
{
    static VolPer t[MAX_VOLS_PER];
    char now[17];
    int i, k = 0, n = charger_vols_per(fic_vols, t, MAX_VOLS_PER);
    Membre m = chercher_membre(fic_personnel, matricule);
    maintenant(now);
    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].date_dep, now) > 0
            && est_affecte(fic_affect, matricule, t[i].id) == 0
            && compter_poste_vol(fic_affect, fic_personnel, t[i].id, m.poste) < places_poste(m.poste))
        {
            r[k] = t[i];
            k++;
        }
    }
    trier_vols_date(r, k);
    return k;
}

/* ===================== option 1 : statistiques ===================== */

/* minutes de vol deja effectuees : seulement les vols arrives */
int minutes_vol(char *fic_affect, char *fic_vols, char *matricule)
{
    static VolPer t[MAX_VOLS_PER];
    char now[17];
    int i, total = 0, n = planning_membre(fic_affect, fic_vols, matricule, t);
    maintenant(now);
    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].date_arr, now) <= 0)
            total = total + duree_vol_per(t[i]);
    }
    return total;
}

/* pourcentage de jours sans vol sur les 30 prochains jours (0 si le membre ne peut pas voler) */
int taux_disponibilite(char *fic_affect, char *fic_personnel, char *fic_vols, char *matricule)
{
    static VolPer t[MAX_VOLS_PER];
    char jour[11];
    int i, j, occupe, libres = 0, n;
    time_t maint = time(NULL), x;
    struct tm d;
    Membre m = chercher_membre(fic_personnel, matricule);
    if (strcmp(m.matricule, "-1") == 0 || m.disponible == 0 || etat_membre(m) == 0)
        return 0;
    n = planning_membre(fic_affect, fic_vols, matricule, t);
    for (j = 0; j < 30; j++)
    {
        d = *localtime(&maint);
        d.tm_mday = d.tm_mday + j;                 /* mktime corrige les fins de mois */
        d.tm_isdst = -1;
        x = mktime(&d);
        strftime(jour, 11, "%Y-%m-%d", localtime(&x));
        occupe = 0;
        for (i = 0; i < n; i++)
        {
            if (strncmp(t[i].date_dep, jour, 10) <= 0 && strncmp(jour, t[i].date_arr, 10) <= 0)
                occupe = 1;
        }
        if (occupe == 0)
            libres++;
    }
    return libres * 100 / 30;
}

int statistiques_poste(char *filename, int nb[NB_POSTES])
{
    Membre m;
    int i, total = 0;
    FILE *f = fopen(filename, "r");
    for (i = 0; i < NB_POSTES; i++)
        nb[i] = 0;
    if (f == NULL)
        return 0;
    while (lire_membre(f, &m) == 1)
    {
        i = groupe_poste(m.poste);
        if (i != -1)
            nb[i]++;
        total++;
    }
    fclose(f);
    return total;
}

int statistiques_base(char *filename, int nb[NB_BASES])
{
    char *bases[NB_BASES] = {"Tunis", "Monastir", "Djerba", "Sfax"};
    Membre m;
    int i, total = 0;
    FILE *f = fopen(filename, "r");
    for (i = 0; i < NB_BASES; i++)
        nb[i] = 0;
    if (f == NULL)
        return 0;
    while (lire_membre(f, &m) == 1)
    {
        for (i = 0; i < NB_BASES; i++)
        {
            if (strcmp(m.base, bases[i]) == 0)
                nb[i]++;
        }
        total++;
    }
    fclose(f);
    return total;
}

/* ===================== option 2 : licences ===================== */

/* jours entre aujourd'hui et la date d ; negatif si elle est passee */
int jours_restants(DatePer d)
{
    char a[40], b[40];
    DatePer auj = date_per_du_jour();
    double s;
    sprintf(a, "%04d-%02d-%02d 12:00", d.annee, d.mois, d.jour);
    sprintf(b, "%04d-%02d-%02d 12:00", auj.annee, auj.mois, auj.jour);
    s = difftime(en_secondes(a), en_secondes(b));
    if (s >= 0)
        return (int)((s + 43200) / 86400);         /* + 12 h : arrondi, change d'heure compris */
    else
        return (int)((s - 43200) / 86400);
}

int etat_licence(char *numero, DatePer expiration)
{
    int j;
    if (strcmp(numero, "-") == 0)
        return 0;
    j = jours_restants(expiration);
    if (j < 0)
        return 0;
    if (j <= JOURS_ALERTE)
        return 1;
    return 2;
}

int etat_membre(Membre m)
{
    int a = etat_licence(m.licence, m.exp_licence);
    int b = etat_licence(m.qualif, m.exp_qualif);
    if (a < b)
        return a;
    return b;
}

char *nom_etat(int etat)
{
    if (etat == 2)
        return "Valide";
    else if (etat == 1)
        return "À renouveler";
    else
        return "Expirée";
}

int mettre_a_jour_licence(char *filename, char *matricule, char *licence, DatePer exp_licence, char *qualif, DatePer exp_qualif)
{
    Membre m = chercher_membre(filename, matricule);
    if (strcmp(m.matricule, "-1") == 0)
        return 0;
    strcpy(m.licence, licence);
    m.exp_licence = exp_licence;
    strcpy(m.qualif, qualif);
    m.exp_qualif = exp_qualif;
    return modifier_membre(filename, matricule, m);
}

/* #####################################################################
 * 2. ESPACE ADMINISTRATEUR
 * ##################################################################### */

static GtkWidget *fen_adm = NULL;
static void (*suite_admin)(Shell *s, int index) = NULL;
static gboolean alerte_vue = FALSE;
static UiOnglets *onglets_adm = NULL;
static gboolean tri_croissant = TRUE;
static gboolean alertes_seules = FALSE;
static Membre tab_adm[MAX_MEMBRES];       /* static : trop gros pour la pile d'une fonction */

static GtkWidget *Wa(const char *nom) { return ui_w(fen_adm, nom); }
static void toast_adm(gboolean ok, const char *txt) { anim_toast(&shell_de(fen_adm)->toast, ok, txt); }

/* ---------- petits outils communs aux deux espaces ---------- */

/* copie un champ texte en retirant les espaces au début et à la fin */
static void texte_de(GtkWidget *entry, char *dest, size_t taille)
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(entry)), taille);
    g_strstrip(dest);
}

static void date_texte(DatePer d, char *out, size_t taille)
{
    g_snprintf(out, taille, "%02d/%02d/%04d", d.jour, d.mois, d.annee);
}

/* "2027-01-14 09:30" -> "14/01/2027 09:30" */
static void date_vol_texte(char *d, char *out, size_t taille)
{
    g_snprintf(out, taille, "%.2s/%.2s/%.4s %.5s", d + 8, d + 5, d, d + 11);
}

static void duree_texte(int minutes, char *out, size_t taille)
{
    g_snprintf(out, taille, "%dh%02d", minutes / 60, minutes % 60);
}

/* choisit dans une combo box la ligne dont le texte est « texte » (rien si absent) */
static void combo_choisir(GtkWidget *combo, const char *texte)
{
    GtkTreeModel *m = gtk_combo_box_get_model(GTK_COMBO_BOX(combo));
    GtkTreeIter it;
    gchar *t;
    int i = 0, trouve = -1;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);
    while (ok) {
        gtk_tree_model_get(m, &it, 0, &t, -1);
        if (t != NULL && strcmp(t, texte) == 0) trouve = i;
        g_free(t);
        i++;
        ok = gtk_tree_model_iter_next(m, &it);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), trouve);
}

/* texte choisi dans une combo box ("" si rien) */
static void combo_texte(GtkWidget *combo, char *dest, size_t taille)
{
    gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo));
    g_strlcpy(dest, t != NULL ? t : "", taille);
    g_free(t);
}

/* date des 3 spin buttons per_spin_jour<suffixe>, per_spin_mois<suffixe>, per_spin_annee<suffixe> */
static DatePer date_lire(const char *suffixe)
{
    DatePer d;
    char nom[40];
    g_snprintf(nom, sizeof nom, "per_spin_jour%s", suffixe);
    d.jour = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa(nom)));
    g_snprintf(nom, sizeof nom, "per_spin_mois%s", suffixe);
    d.mois = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa(nom)));
    g_snprintf(nom, sizeof nom, "per_spin_annee%s", suffixe);
    d.annee = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa(nom)));
    return d;
}

static void date_ecrire(const char *suffixe, int jour, int mois, int annee)
{
    char nom[40];
    g_snprintf(nom, sizeof nom, "per_spin_jour%s", suffixe);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa(nom)), jour);
    g_snprintf(nom, sizeof nom, "per_spin_mois%s", suffixe);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa(nom)), mois);
    g_snprintf(nom, sizeof nom, "per_spin_annee%s", suffixe);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa(nom)), annee);
}

static const char *couleur_etat(int etat)         /* vert, doré ou rouge */
{
    if (etat == 2) return theme_couleur(C_SUCCES);
    if (etat == 1) return theme_couleur(C_OR);
    return theme_couleur(C_ERREUR);
}

/* =====================================================================
 * Liste
 * ===================================================================== */

enum { L_MAT, L_NOM, L_PRENOM, L_POSTE, L_BASE, L_TEL, L_LIC, L_LIC_COUL, L_DISPO, L_DISPO_COUL, L_N };

/* 1. membres qui contiennent le mot cherché   2. tri par nom
 * 3. filtre par base (combo DYNAMIQUE)        4. une ligne du GtkListStore par membre gardé */
void per_admin_rafraichir_liste(void)
{
    GtkListStore *st = gtk_list_store_new(L_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkTreeIter it;
    char mot[64], base[64] = "", compte[64];
    int n, i, e, k = 0;

    texte_de(Wa("per_entry_recherche"), mot, sizeof mot);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(Wa("per_combo_f_base"))) > 0)      /* 0 = « Toutes les bases » */
        combo_texte(Wa("per_combo_f_base"), base, sizeof base);

    n = rechercher_membres(FICHIER_PERSONNEL, mot, tab_adm);
    trier_membres_nom(tab_adm, n, tri_croissant ? 1 : 0);
    for (i = 0; i < n; i++) {
        Membre m = tab_adm[i];
        if (base[0] != '\0' && strcmp(m.base, base) != 0) continue;
        e = etat_membre(m);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, L_MAT, m.matricule, L_NOM, m.nom, L_PRENOM, m.prenom, L_POSTE, m.poste,
                           L_BASE, m.base, L_TEL, m.tel, L_LIC, nom_etat(e), L_LIC_COUL, couleur_etat(e),
                           L_DISPO, m.disponible ? "Disponible" : "Indisponible",
                           L_DISPO_COUL, theme_couleur(m.disponible ? C_SUCCES : C_TEXTE2), -1);
        k++;
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("per_table_liste")), GTK_TREE_MODEL(st));
    g_object_unref(st);
    if (k == 0) g_strlcpy(compte, "Aucun membre", sizeof compte);
    else g_snprintf(compte, sizeof compte, "%d membre%s", k, k > 1 ? "s" : "");
    gtk_label_set_text(GTK_LABEL(Wa("per_t2_compte")), compte);
    ui_renommer(Wa("per_btn_tri_asc"), tri_croissant ? "ca-btn-actif" : "ca-btn");
    ui_renommer(Wa("per_btn_tri_desc"), tri_croissant ? "ca-btn" : "ca-btn-actif");
}

void per_admin_trier(gboolean croissant)
{
    tri_croissant = croissant;
    per_admin_rafraichir_liste();
}

/* combo box DYNAMIQUE : vide dans Glade, remplie avec les bases lues dans personnel.txt */
static void filtre_bases_remplir(void)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa("per_combo_f_base"));
    char bases[20][21], avant[64];
    int n, i, garder = 0;
    combo_texte(Wa("per_combo_f_base"), avant, sizeof avant);          /* choix actuel, gardé si possible */
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));  /* 1. vider                  */
    gtk_combo_box_append_text(c, "Toutes les bases");                  /* 2. la ligne fixe          */
    n = bases_membres(FICHIER_PERSONNEL, bases, 20);                   /* 3. les bases du fichier   */
    for (i = 0; i < n; i++) {
        gtk_combo_box_append_text(c, bases[i]);
        if (strcmp(avant, bases[i]) == 0) garder = i + 1;
    }
    gtk_combo_box_set_active(c, garder);                               /* 4. déclenche « changed »  */
}

/* =====================================================================
 * Fiche (ajouter / modifier)
 * ===================================================================== */

static void licences_rafraichir(void);

static gboolean mode_modification(void) { return !gtk_widget_get_sensitive(Wa("per_entry_matricule")); }

void per_admin_vider(void)
{
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_matricule")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_nom")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_prenom")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_tel")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_email")), "");
    date_ecrire("", 1, 1, 1990);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("per_coche_homme")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("per_coche_dispo")), TRUE);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("per_combo_poste")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("per_combo_base")), 0);
    gtk_widget_set_sensitive(Wa("per_entry_matricule"), TRUE);
    gtk_widget_hide(Wa("per_align_infos"));
    ui_bouton_actif(Wa("per_btnd_supprimer"), FALSE);          /* rien à supprimer tant qu'aucune fiche n'est ouverte */
    gtk_label_set_text(GTK_LABEL(Wa("per_stitre_fiche")), "Nouveau membre");
    gtk_label_set_text(GTK_LABEL(Wa("per_t2_fiche")), "Tous les champs sont obligatoires. Licences : onglet « Licences ».");
}

void per_admin_nouveau(void)
{
    per_admin_vider();
    ui_onglets_choisir(onglets_adm, 1);
    gtk_widget_grab_focus(Wa("per_entry_matricule"));
}

/* remplit la fiche avec le membre de ce matricule (mode modification : matricule grisé) */
static void fiche_charger(char *matricule)
{
    Membre m = chercher_membre(FICHIER_PERSONNEL, matricule);
    char txt[128], duree[16];
    gchar *maj;
    if (strcmp(m.matricule, "-1") == 0) { toast_adm(FALSE, "Membre introuvable dans personnel.txt"); return; }
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_matricule")), m.matricule);
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_nom")), m.nom);
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_prenom")), m.prenom);
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_tel")), m.tel);
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_email")), m.email);
    date_ecrire("", m.naissance.jour, m.naissance.mois, m.naissance.annee);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa(m.sexe == 'F' ? "per_coche_femme" : "per_coche_homme")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("per_coche_dispo")), m.disponible);
    combo_choisir(Wa("per_combo_poste"), m.poste);
    combo_choisir(Wa("per_combo_base"), m.base);

    gtk_widget_set_sensitive(Wa("per_entry_matricule"), FALSE);   /* la clé ne change pas en modification */
    maj = g_utf8_strup(m.poste, -1);
    gtk_label_set_text(GTK_LABEL(Wa("per_chiptxt_poste")), maj);
    g_free(maj);
    duree_texte(minutes_vol(FICHIER_AFFECTATIONS, FICHIER_VOLS, m.matricule), duree, sizeof duree);
    g_snprintf(txt, sizeof txt, "%s DE VOL", duree);
    gtk_label_set_text(GTK_LABEL(Wa("per_chiptxt_heures")), txt);
    gtk_label_set_text(GTK_LABEL(Wa("per_chiptxt_statut")), m.disponible ? "DISPONIBLE" : "INDISPONIBLE");
    ui_renommer(Wa("per_chipok_statut"), m.disponible ? "ca-chip-ok" : "ca-chip-err");
    gtk_widget_show(Wa("per_align_infos"));
    ui_bouton_actif(Wa("per_btnd_supprimer"), TRUE);
    g_snprintf(txt, sizeof txt, "%s %s", m.prenom, m.nom);
    gtk_label_set_text(GTK_LABEL(Wa("per_stitre_fiche")), txt);
    gtk_label_set_text(GTK_LABEL(Wa("per_t2_fiche")), "Le matricule ne peut pas être modifié.");
}

/* double-clic sur une ligne de la liste : matricule de la ligne -> fiche */
void per_admin_ligne_activee(GtkTreePath *chemin)
{
    GtkTreeModel *mod = gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("per_table_liste")));
    GtkTreeIter it;
    gchar *mat;
    if (!gtk_tree_model_get_iter(mod, &it, chemin)) return;
    gtk_tree_model_get(mod, &it, L_MAT, &mat, -1);
    fiche_charger(mat);
    g_free(mat);
    ui_onglets_choisir(onglets_adm, 1);
}

/* message du back -> champ à marquer en rouge */
static void marquer_selon_message(const char *msg)
{
    if (g_str_has_prefix(msg, "Matricule")) ui_marquer_erreur(Wa("per_entry_matricule"));
    else if (g_str_has_prefix(msg, "Nom")) ui_marquer_erreur(Wa("per_entry_nom"));
    else if (g_str_has_prefix(msg, "Prénom")) ui_marquer_erreur(Wa("per_entry_prenom"));
    else if (g_str_has_prefix(msg, "Téléphone")) ui_marquer_erreur(Wa("per_entry_tel"));
    else if (g_str_has_prefix(msg, "E-mail")) ui_marquer_erreur(Wa("per_entry_email"));
    else if (g_str_has_prefix(msg, "Date")) gtk_widget_grab_focus(Wa("per_spin_jour"));
}

/* recharge tout ce qui dépend de personnel.txt */
static void tout_rafraichir(void)
{
    filtre_bases_remplir();
    per_admin_rafraichir_liste();
    licences_rafraichir();
}

/*
 * Bouton « Enregistrer » :
 *   1. lire chaque widget de la fiche dans un Membre m
 *   2. verifier_membre(m, message) : règles du back
 *   3. matricule actif -> ajouter_membre  (0 = matricule déjà utilisé)
 *      matricule grisé -> modifier_membre (licences recopiées de l'ancienne fiche)
 */
void per_admin_enregistrer(void)
{
    char nom[128], prenom[128], email[256], txt[200], message[100];
    Membre m, ancien;
    int r;

    memset(&m, 0, sizeof m);                                        /* 1. formulaire -> structure */
    texte_de(Wa("per_entry_matricule"), m.matricule, sizeof m.matricule);
    texte_de(Wa("per_entry_tel"), m.tel, sizeof m.tel);
    texte_de(Wa("per_entry_nom"), nom, sizeof nom);
    texte_de(Wa("per_entry_prenom"), prenom, sizeof prenom);
    texte_de(Wa("per_entry_email"), email, sizeof email);
    for (r = 0; m.matricule[r] != '\0'; r++)                        /* pn1007 -> PN1007 */
        m.matricule[r] = g_ascii_toupper(m.matricule[r]);
    if (strlen(nom) > 30) { ui_marquer_erreur(Wa("per_entry_nom")); toast_adm(FALSE, "Nom trop long"); return; }
    if (strlen(prenom) > 30) { ui_marquer_erreur(Wa("per_entry_prenom")); toast_adm(FALSE, "Prénom trop long"); return; }
    if (strlen(email) > 50) { ui_marquer_erreur(Wa("per_entry_email")); toast_adm(FALSE, "E-mail trop long"); return; }
    strcpy(m.nom, nom);
    strcpy(m.prenom, prenom);
    strcpy(m.email, email);
    m.naissance = date_lire("");                                                                   /* spin  */
    m.sexe = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa("per_coche_femme"))) ? 'F' : 'H';   /* radio */
    m.disponible = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa("per_coche_dispo")));         /* case  */
    combo_texte(Wa("per_combo_poste"), m.poste, sizeof m.poste);                          /* combo STATIQUE */
    combo_texte(Wa("per_combo_base"), m.base, sizeof m.base);                             /* combo STATIQUE */

    if (verifier_membre(m, message) == 0) {                         /* 2. contrôles du back */
        marquer_selon_message(message);
        toast_adm(FALSE, message);
        return;
    }
    if (mode_modification()) {                                      /* 3a. modification */
        ancien = chercher_membre(FICHIER_PERSONNEL, m.matricule);
        if (strcmp(ancien.matricule, "-1") == 0) { toast_adm(FALSE, "Ce membre n'existe plus dans le fichier"); return; }
        strcpy(m.licence, ancien.licence);
        m.exp_licence = ancien.exp_licence;
        strcpy(m.qualif, ancien.qualif);
        m.exp_qualif = ancien.exp_qualif;
        r = modifier_membre(FICHIER_PERSONNEL, m.matricule, m);
        if (r != 1) { toast_adm(FALSE, r == 0 ? "Membre introuvable" : "Erreur d'accès à personnel.txt"); return; }
        g_snprintf(txt, sizeof txt, "Fiche de %s %s mise à jour", prenom, nom);
        fiche_charger(m.matricule);
    } else {                                                        /* 3b. ajout */
        strcpy(m.licence, "-");
        strcpy(m.qualif, "-");
        r = ajouter_membre(FICHIER_PERSONNEL, m);
        if (r == 0) { ui_marquer_erreur(Wa("per_entry_matricule")); toast_adm(FALSE, "Ce matricule est déjà utilisé"); return; }
        if (r == -1) { toast_adm(FALSE, "Erreur d'accès à personnel.txt"); return; }
        g_snprintf(txt, sizeof txt, "%s %s ajouté(e) · licence à saisir", prenom, nom);
        per_admin_vider();
    }
    toast_adm(TRUE, txt);
    tout_rafraichir();
}

void per_admin_supprimer(void)
{
    GtkWidget *dlg;
    int r;
    char mat[16], txt[100];
    if (!mode_modification()) { toast_adm(FALSE, "Ouvrez d'abord une fiche (double-clic dans la liste)"); return; }
    texte_de(Wa("per_entry_matricule"), mat, sizeof mat);
    dlg = gtk_message_dialog_new(GTK_WINDOW(fen_adm), GTK_DIALOG_MODAL, GTK_MESSAGE_OTHER, GTK_BUTTONS_NONE,
                                 "Supprimer définitivement %s ?", gtk_label_get_text(GTK_LABEL(Wa("per_stitre_fiche"))));
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "Sa fiche et ses affectations aux vols seront effacées.");
    gtk_window_set_title(GTK_WINDOW(dlg), "Confirmation");
    gtk_container_set_border_width(GTK_CONTAINER(dlg), 12);
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dlg), "Annuler", GTK_RESPONSE_NO), "ca-btn-fantome");
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dlg), "Supprimer", GTK_RESPONSE_YES), "ca-btn-danger");
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_NO);
    r = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (r != GTK_RESPONSE_YES) return;

    r = supprimer_membre(FICHIER_PERSONNEL, mat);
    if (r != 1) { toast_adm(FALSE, r == 0 ? "Membre introuvable" : "Erreur d'accès à personnel.txt"); return; }
    supprimer_affectations_membre(FICHIER_AFFECTATIONS, mat);       /* libère ses places sur les vols */
    g_snprintf(txt, sizeof txt, "Membre %s supprimé", mat);
    toast_adm(TRUE, txt);
    per_admin_vider();
    tout_rafraichir();
    ui_onglets_choisir(onglets_adm, 0);
}

/* =====================================================================
 * Statistiques (option 1)
 * ===================================================================== */

/* 4 jauges « nb · % » : per_val_<code>1..4 et per_jauge_<code>1..4 */
static void jauges_remplir(const char *code, int nb[4], int total)
{
    char nom[40], val[32];
    int i;
    for (i = 0; i < 4; i++) {
        g_snprintf(nom, sizeof nom, "per_val_%s%d", code, i + 1);
        g_snprintf(val, sizeof val, "%d · %d %%", nb[i], total > 0 ? (nb[i] * 100 + total / 2) / total : 0);
        gtk_label_set_text(GTK_LABEL(Wa(nom)), val);
        g_snprintf(nom, sizeof nom, "per_jauge_%s%d", code, i + 1);
        anim_barre(Wa(nom), total > 0 ? (double) nb[i] / total : 0, i * 90);
    }
}

static void stats_remplir(void)
{
    GtkListStore *st = gtk_list_store_new(6, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkTreeIter it;
    int postes[NB_POSTES], bases[NB_BASES], minutes[MAX_MEMBRES];
    int total, n, i, j, x, somme = 0, dispo = 0, suivre = 0;
    char nom[80], duree[16], taux[16], nb[16];
    Membre aux;
    static VolPer vols[MAX_VOLS_PER];

    total = statistiques_poste(FICHIER_PERSONNEL, postes);
    statistiques_base(FICHIER_PERSONNEL, bases);
    n = charger_membres(FICHIER_PERSONNEL, tab_adm, MAX_MEMBRES);
    for (i = 0; i < n; i++) {
        minutes[i] = minutes_vol(FICHIER_AFFECTATIONS, FICHIER_VOLS, tab_adm[i].matricule);
        somme += minutes[i];
        if (tab_adm[i].disponible && etat_membre(tab_adm[i]) != 0) dispo++;
        if (etat_membre(tab_adm[i]) != 2) suivre++;
    }
    anim_compteur(Wa("per_chiffre_kpi_total"), total, "");
    anim_compteur(Wa("per_chiffre_kpi_dispo"), dispo, "");
    anim_compteur(Wa("per_chiffre_kpi_licences"), suivre, "");
    anim_compteur(Wa("per_chiffre_kpi_heures"), somme / 60, " h");
    jauges_remplir("fct", postes, total);
    jauges_remplir("base", bases, total);

    for (i = 0; i < n - 1; i++)                          /* tri à bulles : plus d'heures en premier */
        for (j = 0; j < n - 1 - i; j++)
            if (minutes[j] < minutes[j + 1]) {
                x = minutes[j]; minutes[j] = minutes[j + 1]; minutes[j + 1] = x;
                aux = tab_adm[j]; tab_adm[j] = tab_adm[j + 1]; tab_adm[j + 1] = aux;
            }
    for (i = 0; i < n; i++) {
        g_snprintf(nom, sizeof nom, "%s %s", tab_adm[i].prenom, tab_adm[i].nom);
        g_snprintf(nb, sizeof nb, "%d", planning_membre(FICHIER_AFFECTATIONS, FICHIER_VOLS, tab_adm[i].matricule, vols));
        duree_texte(minutes[i], duree, sizeof duree);
        g_snprintf(taux, sizeof taux, "%d %%", taux_disponibilite(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, FICHIER_VOLS, tab_adm[i].matricule));
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, 0, tab_adm[i].matricule, 1, nom, 2, tab_adm[i].poste, 3, nb, 4, duree, 5, taux, -1);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("per_table_heures")), GTK_TREE_MODEL(st));
    g_object_unref(st);
}

/* =====================================================================
 * Licences (option 2)
 * ===================================================================== */

enum { C_MAT, C_NOMC, C_LIC, C_LICEXP, C_QUA, C_QUAEXP, C_ETAT, C_ETAT_COUL, C_NCOL };

static int nb_alertes(void)
{
    int i, k = 0, n = charger_membres(FICHIER_PERSONNEL, tab_adm, MAX_MEMBRES);
    for (i = 0; i < n; i++)
        if (etat_membre(tab_adm[i]) != 2) k++;
    return k;
}

/* expirées d'abord, puis à renouveler, puis valides */
static void licences_rafraichir(void)
{
    GtkListStore *st = gtk_list_store_new(C_NCOL, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkTreeIter it;
    char nom[80], d1[16], d2[16], txt[60];
    int e, i, n = charger_membres(FICHIER_PERSONNEL, tab_adm, MAX_MEMBRES);
    trier_membres_nom(tab_adm, n, 1);
    for (e = 0; e <= (alertes_seules ? 1 : 2); e++)
        for (i = 0; i < n; i++) {
            Membre m = tab_adm[i];
            if (etat_membre(m) != e) continue;
            g_snprintf(nom, sizeof nom, "%s %s", m.prenom, m.nom);
            date_texte(m.exp_licence, d1, sizeof d1);
            date_texte(m.exp_qualif, d2, sizeof d2);
            if (strcmp(m.licence, "-") == 0) strcpy(d1, "-");
            if (strcmp(m.qualif, "-") == 0) strcpy(d2, "-");
            gtk_list_store_append(st, &it);
            gtk_list_store_set(st, &it, C_MAT, m.matricule, C_NOMC, nom, C_LIC, m.licence, C_LICEXP, d1, C_QUA, m.qualif,
                               C_QUAEXP, d2, C_ETAT, strcmp(m.licence, "-") == 0 ? "À saisir" : nom_etat(e),
                               C_ETAT_COUL, couleur_etat(e), -1);
        }
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("per_table_licences")), GTK_TREE_MODEL(st));
    g_object_unref(st);
    n = nb_alertes();
    g_snprintf(txt, sizeof txt, "LICENCES ET QUALIFICATIONS · %d ALERTE%s", n, n > 1 ? "S" : "");
    ui_surtitre(Wa("per_sur_licences"), txt);
    ui_renommer(Wa("per_btn_alertes"), alertes_seules ? "ca-btn-actif" : "ca-btn");
}

void per_admin_alertes(void)
{
    alertes_seules = !alertes_seules;
    licences_rafraichir();
}

/* clic sur une ligne : ses valeurs passent dans le formulaire du bas */
void per_admin_licence_choisie(void)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("per_table_licences")));
    GtkTreeModel *mod;
    GtkTreeIter it;
    gchar *mat;
    Membre m;
    if (!gtk_tree_selection_get_selected(sel, &mod, &it)) return;
    gtk_tree_model_get(mod, &it, C_MAT, &mat, -1);
    m = chercher_membre(FICHIER_PERSONNEL, mat);
    g_free(mat);
    if (strcmp(m.matricule, "-1") == 0) return;
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_mat_lic")), m.matricule);
    gtk_entry_set_text(GTK_ENTRY(Wa("per_entry_licence")), strcmp(m.licence, "-") == 0 ? "" : m.licence);
    combo_choisir(Wa("per_combo_qualif"), m.qualif);
    if (strcmp(m.licence, "-") != 0) date_ecrire("_lic", m.exp_licence.jour, m.exp_licence.mois, m.exp_licence.annee);
    if (strcmp(m.qualif, "-") != 0) date_ecrire("_qual", m.exp_qualif.jour, m.exp_qualif.mois, m.exp_qualif.annee);
}

void per_admin_maj_licence(void)
{
    char mat[16], licence[64], qualif[21], txt[160];
    DatePer d1 = date_lire("_lic"), d2 = date_lire("_qual");
    Membre m;
    int i;
    texte_de(Wa("per_entry_mat_lic"), mat, sizeof mat);
    texte_de(Wa("per_entry_licence"), licence, sizeof licence);
    combo_texte(Wa("per_combo_qualif"), qualif, sizeof qualif);
    for (i = 0; mat[i] != '\0'; i++) mat[i] = g_ascii_toupper(mat[i]);

    m = chercher_membre(FICHIER_PERSONNEL, mat);
    if (strcmp(m.matricule, "-1") == 0) { ui_marquer_erreur(Wa("per_entry_mat_lic")); toast_adm(FALSE, "Aucun membre avec ce matricule"); return; }
    if (strlen(licence) < 3 || strlen(licence) > 20 || strchr(licence, ';') != NULL) {
        ui_marquer_erreur(Wa("per_entry_licence"));
        toast_adm(FALSE, "N° de licence invalide (3 à 20 caractères)");
        return;
    }
    if (qualif[0] == '\0') { toast_adm(FALSE, "Choisissez une qualification"); return; }
    if (date_per_existe(d1) == 0) { gtk_widget_grab_focus(Wa("per_spin_jour_lic")); toast_adm(FALSE, "Date de la licence invalide"); return; }
    if (date_per_existe(d2) == 0) { gtk_widget_grab_focus(Wa("per_spin_jour_qual")); toast_adm(FALSE, "Date de la qualification invalide"); return; }
    if (mettre_a_jour_licence(FICHIER_PERSONNEL, mat, licence, d1, qualif, d2) != 1) { toast_adm(FALSE, "Erreur d'accès à personnel.txt"); return; }
    m = chercher_membre(FICHIER_PERSONNEL, mat);
    g_snprintf(txt, sizeof txt, "%s %s : %s", m.prenom, m.nom, nom_etat(etat_membre(m)));
    toast_adm(etat_membre(m) != 0, txt);
    per_admin_rafraichir_liste();
    licences_rafraichir();
}

/* =====================================================================
 * Ouverture / fermeture
 * ===================================================================== */

static void theme_change_adm(void)          /* les couleurs sont écrites dans les listes */
{
    if (fen_adm == NULL) return;
    per_admin_rafraichir_liste();
    licences_rafraichir();
}

static void onglet_montre(GtkNotebook *nb, gpointer page, guint i, gpointer d)
{
    if (i == 2) stats_remplir();             /* recalculées à chaque ouverture de l'onglet */
}

static void colonnes_adm(void)               /* Glade 2 ne définit aucune colonne : une seule fois, ici */
{
    GtkTreeView *tv = GTK_TREE_VIEW(Wa("per_table_liste"));
    ui_colonne(tv, "MATRICULE", L_MAT, -1, 0, FALSE);
    ui_colonne(tv, "NOM", L_NOM, -1, 0, TRUE);
    ui_colonne(tv, "PRÉNOM", L_PRENOM, -1, 0, FALSE);
    ui_colonne(tv, "POSTE", L_POSTE, -1, 0, FALSE);
    ui_colonne(tv, "BASE", L_BASE, -1, 0, FALSE);
    ui_colonne(tv, "TÉLÉPHONE", L_TEL, -1, 0, FALSE);
    ui_colonne(tv, "LICENCE", L_LIC, L_LIC_COUL, 0, TRUE);
    ui_colonne(tv, "STATUT", L_DISPO, L_DISPO_COUL, 0, TRUE);
    tv = GTK_TREE_VIEW(Wa("per_table_heures"));
    ui_colonne(tv, "MATRICULE", 0, -1, 0, FALSE);
    ui_colonne(tv, "MEMBRE", 1, -1, 0, TRUE);
    ui_colonne(tv, "POSTE", 2, -1, 0, FALSE);
    ui_colonne(tv, "VOLS", 3, -1, 1, FALSE);
    ui_colonne(tv, "HEURES", 4, -1, 1, FALSE);
    ui_colonne(tv, "DISPONIBILITÉ 30 J", 5, -1, 0, FALSE);
    tv = GTK_TREE_VIEW(Wa("per_table_licences"));
    ui_colonne(tv, "MATRICULE", C_MAT, -1, 0, FALSE);
    ui_colonne(tv, "MEMBRE", C_NOMC, -1, 0, TRUE);
    ui_colonne(tv, "LICENCE", C_LIC, -1, 0, FALSE);
    ui_colonne(tv, "EXPIRE LE", C_LICEXP, -1, 0, FALSE);
    ui_colonne(tv, "QUALIFICATION", C_QUA, -1, 0, FALSE);
    ui_colonne(tv, "EXPIRE LE", C_QUAEXP, -1, 0, FALSE);
    ui_colonne(tv, "ÉTAT", C_ETAT, C_ETAT_COUL, 0, TRUE);
}

/* appelée par la coquille quand on change de page dans le menu */
static void page_montree(Shell *s, int index)
{
    char txt[100];
    int n;
    if (suite_admin != NULL) suite_admin(s, index);            /* la fonction d'un autre module, s'il y en a une */
    if (fen_adm == NULL || gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->pages), index) != Wa("per_vbox_module")) return;
    if (ui_onglets_actif(onglets_adm) == 2) stats_remplir();   /* un autre module a pu changer vols.txt */
    n = nb_alertes();                                          /* option 2 : alerte automatique, une seule fois */
    if (n > 0 && !alerte_vue) {
        g_snprintf(txt, sizeof txt, "%d licence%s à renouveler (onglet Licences)", n, n > 1 ? "s" : "");
        toast_adm(FALSE, txt);
    }
    alerte_vue = TRUE;
}

static void fermeture_admin(GtkWidget *w, gpointer d)
{
    theme_oublier(theme_change_adm);
    onglets_adm = NULL;                                        /* libéré avec la fenêtre */
    fen_adm = NULL;
}

void per_admin_ouvrir(GtkWidget *fenetre)
{
    static const char *onglets[] = {"liste", "fiche", "stats", "licences"};
    Shell *s;

    fen_adm = fenetre;
    onglets_adm = ui_onglets_attacher(fen_adm, "per", onglets, 4);
    g_signal_connect(Wa("per_notebook_onglets"), "switch-page", G_CALLBACK(onglet_montre), NULL);
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_admin), NULL);

    colonnes_adm();
    ui_indice(Wa("per_entry_matricule"), "PN + 4 chiffres");
    ui_indice(Wa("per_entry_recherche"), "Nom, poste, matricule");
    gtk_widget_set_tooltip_text(Wa("per_entry_recherche"), "La liste se filtre à chaque lettre");
    alertes_seules = FALSE;
    alerte_vue = FALSE;
    per_admin_vider();
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("per_combo_qualif")), 0);
    tout_rafraichir();
    theme_ecouter(theme_change_adm);

    s = shell_de(fenetre);
    if (s != NULL) {
        suite_admin = s->montree;                              /* on garde la fonction déjà branchée */
        s->montree = page_montree;
    }
}

/* #####################################################################
 * 3. ESPACE PERSONNEL
 * ##################################################################### */

static GtkWidget *fen_esp = NULL;
static Membre moi;                         /* le membre connecté, lu dans personnel.txt */
static VolPer tab_vols[MAX_VOLS_PER];

static GtkWidget *We(const char *nom) { return ui_w(fen_esp, nom); }
static void toast_esp(gboolean ok, const char *txt) { anim_toast(&shell_de(fen_esp)->toast, ok, txt); }

enum { V_NUM, V_DEP, V_ARR, V_DATE, V_FIN, V_DUREE, V_INFO, V_INFO_COUL, V_ID, V_N };

/* id du vol de la ligne choisie, -1 si aucune */
static int vol_choisi(const char *table)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(We(table)));
    GtkTreeModel *mod;
    GtkTreeIter it;
    int id;
    if (!gtk_tree_selection_get_selected(sel, &mod, &it)) return -1;
    gtk_tree_model_get(mod, &it, V_ID, &id, -1);
    return id;
}

/* ---------------- page 1 : mon planning ---------------- */

static void vol_ajouter_ligne(GtkListStore *st, VolPer v, const char *info, const char *couleur)
{
    GtkTreeIter it;
    char d1[24], d2[24], duree[16];
    date_vol_texte(v.date_dep, d1, sizeof d1);
    date_vol_texte(v.date_arr, d2, sizeof d2);
    duree_texte(duree_vol_per(v), duree, sizeof duree);
    gtk_list_store_append(st, &it);
    gtk_list_store_set(st, &it, V_NUM, v.numero, V_DEP, v.depart, V_ARR, v.arrivee, V_DATE, d1, V_FIN, d2,
                       V_DUREE, duree, V_INFO, info, V_INFO_COUL, couleur, V_ID, v.id, -1);
}

static GtkListStore *vols_modele(void)
{
    return gtk_list_store_new(V_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
}

/* vols à venir d'abord, puis les vols déjà effectués */
static void planning_rafraichir(void)
{
    GtkListStore *st = vols_modele();
    char now[17];
    int i, avenir = 0, jours, n = planning_membre(FICHIER_AFFECTATIONS, FICHIER_VOLS, moi.matricule, tab_vols);
    maintenant(now);
    for (i = 0; i < n; i++)
        if (strcmp(tab_vols[i].date_arr, now) > 0) {
            vol_ajouter_ligne(st, tab_vols[i], strcmp(tab_vols[i].date_dep, now) > 0 ? "Confirmé" : "En vol", theme_couleur(C_SUCCES));
            avenir++;
        }
    for (i = n - 1; i >= 0; i--)
        if (strcmp(tab_vols[i].date_arr, now) <= 0)
            vol_ajouter_ligne(st, tab_vols[i], "Effectué", theme_couleur(C_TEXTE2));
    gtk_tree_view_set_model(GTK_TREE_VIEW(We("per_table_planning")), GTK_TREE_MODEL(st));
    g_object_unref(st);

    anim_compteur(We("per_chiffre_kpp_total"), avenir, "");
    anim_compteur(We("per_chiffre_kpp_dispo"), minutes_vol(FICHIER_AFFECTATIONS, FICHIER_VOLS, moi.matricule) / 60, " h");
    anim_compteur(We("per_chiffre_kpp_licences"), taux_disponibilite(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, FICHIER_VOLS, moi.matricule), " %");
    jours = MIN(jours_restants(moi.exp_licence), jours_restants(moi.exp_qualif));     /* la première des deux qui expire */
    if (strcmp(moi.licence, "-") == 0 || strcmp(moi.qualif, "-") == 0 || jours < 0) jours = 0;
    anim_compteur(We("per_chiffre_kpp_heures"), jours, "");
    gtk_label_set_text(GTK_LABEL(We("per_t3_kpp_heures")), jours == 0 ? "expirée ou à saisir" : "jours avant expiration");
}

void per_espace_retirer(void)
{
    int id = vol_choisi("per_table_planning");
    char now[17], txt[80];
    VolPer v;
    if (id == -1) { toast_esp(FALSE, "Sélectionnez d'abord un vol dans la liste"); return; }
    v = chercher_vol_per(FICHIER_VOLS, id);
    maintenant(now);
    if (strcmp(v.date_dep, now) <= 0) { toast_esp(FALSE, "Ce vol est déjà parti"); return; }
    if (retirer_affectation(FICHIER_AFFECTATIONS, moi.matricule, id) < 1) { toast_esp(FALSE, "Erreur d'accès à affectations.txt"); return; }
    g_snprintf(txt, sizeof txt, "Vous n'êtes plus sur le vol %s", v.numero);
    toast_esp(TRUE, txt);
    planning_rafraichir();
    per_espace_rafraichir_vols();
}

/* ---------------- page 2 : vols disponibles pour mon poste ---------------- */

/* combo box DYNAMIQUE : les destinations des vols disponibles */
static void filtre_destinations_remplir(void)
{
    GtkComboBox *c = GTK_COMBO_BOX(We("per_combo_f_dest"));
    int i, j, deja, n = vols_disponibles(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, FICHIER_VOLS, moi.matricule, tab_vols);
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    gtk_combo_box_append_text(c, "Toutes destinations");
    for (i = 0; i < n; i++) {
        deja = 0;
        for (j = 0; j < i; j++)
            if (strcmp(tab_vols[j].arrivee, tab_vols[i].arrivee) == 0) deja = 1;
        if (deja == 0) gtk_combo_box_append_text(c, tab_vols[i].arrivee);
    }
    gtk_combo_box_set_active(c, 0);
}

/* recherche (ville de départ, d'arrivée ou n° de vol) + filtre par destination */
void per_espace_rafraichir_vols(void)
{
    GtkListStore *st = vols_modele();
    char mot[64], cle[64], dest[64] = "", texte[128], bas[128], info[24], compte[64];
    int i, libres, k = 0, n = vols_disponibles(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, FICHIER_VOLS, moi.matricule, tab_vols);
    texte_de(We("per_entry_ville"), mot, sizeof mot);
    en_minuscules(mot, cle, 64);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(We("per_combo_f_dest"))) > 0)
        combo_texte(We("per_combo_f_dest"), dest, sizeof dest);
    for (i = 0; i < n; i++) {
        g_snprintf(texte, sizeof texte, "%s %s %s", tab_vols[i].numero, tab_vols[i].depart, tab_vols[i].arrivee);
        en_minuscules(texte, bas, 128);
        if (strstr(bas, cle) == NULL) continue;
        if (dest[0] != '\0' && strcmp(dest, tab_vols[i].arrivee) != 0) continue;
        libres = places_poste(moi.poste) - compter_poste_vol(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, tab_vols[i].id, moi.poste);
        g_snprintf(info, sizeof info, "%d place%s", libres, libres > 1 ? "s" : "");
        vol_ajouter_ligne(st, tab_vols[i], info, theme_couleur(C_SUCCES));
        k++;
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(We("per_table_vols")), GTK_TREE_MODEL(st));
    g_object_unref(st);
    if (k == 0) g_strlcpy(compte, "Aucun vol", sizeof compte);
    else g_snprintf(compte, sizeof compte, "%d vol%s", k, k > 1 ? "s" : "");
    gtk_label_set_text(GTK_LABEL(We("per_t2_compte_v")), compte);
}

/* bouton « M'affecter à ce vol » : tous les contrôles sont dans affecter_membre() */
void per_espace_affecter(void)
{
    int code, id = vol_choisi("per_table_vols");
    char txt[120];
    if (id == -1) { toast_esp(FALSE, "Sélectionnez d'abord un vol dans la liste"); return; }
    code = affecter_membre(FICHIER_AFFECTATIONS, FICHIER_PERSONNEL, FICHIER_VOLS, moi.matricule, id);
    if (code == 1) g_snprintf(txt, sizeof txt, "%s : vol %s", message_affectation(code), chercher_vol_per(FICHIER_VOLS, id).numero);
    else g_strlcpy(txt, message_affectation(code), sizeof txt);
    toast_esp(code == 1, txt);
    if (code == 1) {
        planning_rafraichir();
        per_espace_rafraichir_vols();
    }
}

/* ---------------- page 3 : mon profil ---------------- */

static void profil_remplir(void)
{
    char naiss[16];
    date_texte(moi.naissance, naiss, sizeof naiss);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_mat")), moi.matricule);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_poste")), moi.poste);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_nom")), moi.nom);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_prenom")), moi.prenom);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_naiss")), naiss);
    gtk_label_set_text(GTK_LABEL(We("per_val_i_base")), moi.base);
    gtk_entry_set_text(GTK_ENTRY(We("per_entry_tel_pr")), moi.tel);
    gtk_entry_set_text(GTK_ENTRY(We("per_entry_email_pr")), moi.email);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(We("per_coche_dispo_pr")), moi.disponible);
}

void per_espace_enregistrer_profil(void)
{
    char tel[64], email[256];
    texte_de(We("per_entry_tel_pr"), tel, sizeof tel);
    texte_de(We("per_entry_email_pr"), email, sizeof email);
    if (tel_per_valide(tel) == 0) { ui_marquer_erreur(We("per_entry_tel_pr")); toast_esp(FALSE, "Téléphone : 8 chiffres"); return; }
    if (email_per_valide(email) == 0 || strlen(email) > 50) { ui_marquer_erreur(We("per_entry_email_pr")); toast_esp(FALSE, "E-mail invalide"); return; }
    if (modifier_coordonnees_membre(FICHIER_PERSONNEL, moi.matricule, tel, email,
                                    gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(We("per_coche_dispo_pr")))) != 1) {
        toast_esp(FALSE, "Enregistrement impossible (personnel.txt)");
        return;
    }
    moi = chercher_membre(FICHIER_PERSONNEL, moi.matricule);     /* l'écran reflète le fichier */
    planning_rafraichir();
    toast_esp(TRUE, "Coordonnées enregistrées");
}

/* ---------------- ouverture / fermeture ---------------- */

static void colonnes_vols(const char *table, const char *derniere)
{
    GtkTreeView *tv = GTK_TREE_VIEW(We(table));
    ui_colonne(tv, "VOL", V_NUM, -1, 0, FALSE);
    ui_colonne(tv, "DÉPART", V_DEP, -1, 0, TRUE);
    ui_colonne(tv, "ARRIVÉE", V_ARR, -1, 0, TRUE);
    ui_colonne(tv, "DÉCOLLAGE", V_DATE, -1, 0, FALSE);
    ui_colonne(tv, "ATTERRISSAGE", V_FIN, -1, 0, FALSE);
    ui_colonne(tv, "DURÉE", V_DUREE, -1, 0, FALSE);
    ui_colonne(tv, derniere, V_INFO, V_INFO_COUL, 0, TRUE);
}

static void theme_change_esp(void)
{
    if (fen_esp == NULL) return;
    planning_rafraichir();
    per_espace_rafraichir_vols();
}

static void fermeture_espace(GtkWidget *w, gpointer d)
{
    theme_oublier(theme_change_esp);
    fen_esp = NULL;
}

void per_espace_ouvrir(GtkWidget *fenetre, char *matricule)
{
    int e;

    moi = chercher_membre(FICHIER_PERSONNEL, matricule);         /* la fiche du membre connecté */
    fen_esp = fenetre;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_espace), NULL);
    gtk_label_set_text(GTK_LABEL(We("epn_t3_role")), moi.poste);

    colonnes_vols("per_table_planning", "ÉTAT");
    colonnes_vols("per_table_vols", "POUR VOTRE POSTE");
    ui_indice(We("per_entry_ville"), "Ville ou n° de vol");
    profil_remplir();
    filtre_destinations_remplir();
    per_espace_rafraichir_vols();
    theme_ecouter(theme_change_esp);
    planning_rafraichir();

    e = etat_membre(moi);                                        /* option 2 : alerte automatique */
    if (e != 2) toast_esp(FALSE, e == 1 ? "Votre licence expire bientôt" : "Licence expirée : affectation impossible");
}
