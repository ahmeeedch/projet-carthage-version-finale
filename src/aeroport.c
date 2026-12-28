/*
 * aeroport.c - module 6 « Gestion des aéroports » (un seul .c, un seul .h)
 *
 *   1. back                    aeroports.txt et vols.txt
 *   2. espace administrateur   liste, fiche, affectation à un vol, statistiques, charge du jour
 *   3. espace passager         recherche par ville ou code IATA
 */
#include "aeroport.h"
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"

/* #####################################################################
 * 1. BACK : fonctions sur les fichiers .txt
 * ##################################################################### */

int convertir_entier_aeroport(char *texte)
{
    int i = 0;
    int nombre = 0;
    int signe = 1;

    if (texte[0] == '-')
    {
        signe = -1;
        i = 1;
    }

    for (; texte[i] != '\0'; i++)
        nombre = nombre * 10 + signe * (texte[i] - '0');

    return nombre;
}

int entier_positif_aeroport(char *texte, int maximum)
{
    int i;
    int chiffre;
    int nombre = 0;

    if (texte[0] == '\0')
        return 0;

    for (i = 0; texte[i] != '\0'; i++)
    {
        if (texte[i] < '0' || texte[i] > '9')
            return 0;

        chiffre = texte[i] - '0';

        if (nombre > maximum / 10 ||
            (nombre == maximum / 10 && chiffre > maximum % 10))
            return 0;

        nombre = nombre * 10 + chiffre;
    }

    return 1;
}

static int texte_aeroport_valide(char *s, int taille)
{
    int i;

    for (i = 0; i < taille; i++)
    {
        if (s[i] == '\0')
        {
            if (i == 0)
                return 0;

            return 1;
        }

        if (s[i] == '\t' || s[i] == '\r' || s[i] == '\n')
            return 0;
    }

    return 0;
}

static int aeroport_valide(aeroport a)
{
    if (a.id == -1 || a.capacite < 0)
        return 0;

    if (texte_aeroport_valide(a.code, sizeof(a.code)) == 0)
        return 0;

    if (strlen(a.code) != 3 || strchr(a.code, ' ') != NULL)
        return 0;

    if (texte_aeroport_valide(a.nom, sizeof(a.nom)) == 0)
        return 0;

    if (texte_aeroport_valide(a.ville, sizeof(a.ville)) == 0)
        return 0;

    if (texte_aeroport_valide(a.pays, sizeof(a.pays)) == 0)
        return 0;

    if (texte_aeroport_valide(a.type, sizeof(a.type)) == 0)
        return 0;

    if (strcmp(a.type, "National") != 0 &&
        strcmp(a.type, "International") != 0)
        return 0;

    if (strcmp(a.statut, "Ouvert") == 0 ||
        strcmp(a.statut, "Fermé") == 0 ||
        strcmp(a.statut, "En travaux") == 0)
        return 1;

    return 0;
}

static int espace_aeroport(char c)
{
    return c == ' ' || c == '\t' || c == '\r' ||
           c == '\n' || c == '\v' || c == '\f';
}

static int lire_nombre_aeroport(char *ligne, int *pos, int *nombre)
{
    int signe = 1;
    int longueur = 0;
    int chiffres = 0;
    int chiffre;
    int limite = -INT_MAX;

    *nombre = 0;

    while (espace_aeroport(ligne[*pos]) == 1)
        (*pos)++;

    if (ligne[*pos] == '-' || ligne[*pos] == '+')
    {
        if (ligne[*pos] == '-')
        {
            signe = -1;
            limite = INT_MIN;
        }

        (*pos)++;
        longueur++;
    }

    while (ligne[*pos] >= '0' &&
           ligne[*pos] <= '9' &&
           longueur < 10)
    {
        chiffre = ligne[*pos] - '0';

        if (*nombre < limite / 10 ||
            (*nombre == limite / 10 && chiffre > -(limite % 10)))
            return 0;

        *nombre = *nombre * 10 - chiffre;

        (*pos)++;
        longueur++;
        chiffres++;
    }

    if (chiffres == 0)
        return 0;

    if (signe == 1)
        *nombre = -*nombre;

    return 1;
}

static int separateur_aeroport(char *ligne, int *pos, int tabulation)
{
    if (ligne[*pos] == '\t' ||
        (tabulation == 0 && ligne[*pos] == ' '))
    {
        (*pos)++;
        return 1;
    }

    return 0;
}

static int lire_champ_aeroport(char *ligne, int *pos,
                       char *champ, int taille, int tabulation)
{
    int i = 0;

    if (tabulation == 0)
    {
        while (espace_aeroport(ligne[*pos]) == 1)
            (*pos)++;
    }

    while (ligne[*pos] != '\0' && i < taille - 1)
    {
        if (tabulation == 1 && ligne[*pos] == '\t')
            break;

        if (tabulation == 0 &&
            espace_aeroport(ligne[*pos]) == 1)
            break;

        champ[i] = ligne[*pos];
        i++;
        (*pos)++;
    }

    champ[i] = '\0';

    if (i == 0)
        return 0;

    return 1;
}

static int lire_format_aeroport(char *ligne, aeroport *a,
                        int tabulation, int *id,
                        int *capacite, int *pos)
{
    *pos = 0;

    if (lire_nombre_aeroport(ligne, pos, id) == 0 ||
        separateur_aeroport(ligne, pos, tabulation) == 0 ||
        lire_champ_aeroport(ligne, pos, a->code,
                           sizeof(a->code), tabulation) == 0 ||
        separateur_aeroport(ligne, pos, tabulation) == 0 ||
        lire_champ_aeroport(ligne, pos, a->nom,
                           sizeof(a->nom), tabulation) == 0 ||
        separateur_aeroport(ligne, pos, tabulation) == 0 ||
        lire_champ_aeroport(ligne, pos, a->ville,
                           sizeof(a->ville), tabulation) == 0 ||
        separateur_aeroport(ligne, pos, tabulation) == 0 ||
        lire_champ_aeroport(ligne, pos, a->pays,
                           sizeof(a->pays), tabulation) == 0 ||
        separateur_aeroport(ligne, pos, tabulation) == 0 ||
        lire_nombre_aeroport(ligne, pos, capacite) == 0)
        return 0;

    if (ligne[*pos] != '\0' &&
        strchr(" \t\r\n", ligne[*pos]) == NULL)
        return 0;

    return 1;
}

static int lire_aeroport(FILE *f, aeroport *a, char *original)
{
    char ligne[256];
    int id, capacite;
    int pos;
    int longueur;

    if (fgets(ligne, sizeof(ligne), f) == NULL)
    {
        if (ferror(f) != 0)
            return -1;

        return 0;
    }

    if (strlen(ligne) == sizeof(ligne) - 1)
        return -1;

    if (lire_format_aeroport(ligne, a, 1, &id,
                             &capacite, &pos) == 0)
    {
        if (lire_format_aeroport(ligne, a, 0, &id,
                                 &capacite, &pos) == 0)
            return -1;
    }

    if (capacite < 0)
        return -1;

    strcpy(a->statut, "Ouvert");      /* ancien fichier sans statut */

    while (espace_aeroport(ligne[pos]) == 1)
        pos++;

    if (ligne[pos] == '\0')
        strcpy(a->type, "National");
    else
    {
        if (lire_champ_aeroport(ligne, &pos, a->type,
                               sizeof(a->type), 0) == 0)
            return -1;

        while (espace_aeroport(ligne[pos]) == 1)
            pos++;

        /* le reste de la ligne est le statut ("En travaux" contient un espace) */
        if (ligne[pos] != '\0')
        {
            longueur = strcspn(&ligne[pos], "\t\r\n");

            if (longueur >= (int)sizeof(a->statut))
                return -1;

            strncpy(a->statut, &ligne[pos], longueur);
            a->statut[longueur] = '\0';
            pos += longueur;

            while (espace_aeroport(ligne[pos]) == 1)
                pos++;

            if (ligne[pos] != '\0')
                return -1;
        }
    }

    if (original != NULL)
        strcpy(original, ligne);

    a->id = id;
    a->capacite = capacite;

    if (aeroport_valide(*a) == 1)
        return 1;

    return -1;
}

/* champs separes par des tabulations : un nom peut contenir des espaces */
static int ecrire_aeroport(FILE *f, aeroport a)
{
    return fprintf(f, "%d\t%s\t%s\t%s\t%s\t%d\t%s\t%s\n",
                   a.id, a.code, a.nom, a.ville,
                   a.pays, a.capacite, a.type, a.statut) > 0;
}

static int enregistrer_aeroport(char *fichier, int id,
                         aeroport *nouveau)
{
    char temporaire[4096];
    char ligne[256];
    aeroport a;

    int trouve = 0;
    int ok = 1;
    int lecture;
    int longueur;

    FILE *f;
    FILE *sortie;

    if (nouveau != NULL && aeroport_valide(*nouveau) == 0)
        return 0;

    longueur = snprintf(temporaire, sizeof(temporaire),
                        "%s.tmp", fichier);

    if (longueur < 0 ||
        longueur >= (int)sizeof(temporaire))
        return 0;

    f = fopen(fichier, "r");

    if (f == NULL)
    {
        if (id != -1 || errno != ENOENT)
            return 0;
    }

    sortie = fopen(temporaire, "w");

    if (sortie == NULL)
    {
        if (f != NULL)
            fclose(f);

        return 0;
    }

    while (ok == 1 && f != NULL)
    {
        lecture = lire_aeroport(f, &a, ligne);

        if (lecture == -1)
            ok = 0;

        if (lecture != 1)
            break;

        if (a.id == id)
        {
            if (trouve == 1)
                ok = 0;

            else if (nouveau != NULL)
                ok = ecrire_aeroport(sortie, *nouveau);

            trouve = 1;
        }
        else
        {
            if (nouveau != NULL)
            {
                if (a.id == nouveau->id ||
                    g_ascii_strcasecmp(a.code,
                                       nouveau->code) == 0)
                {
                    ok = 0;
                    break;
                }
            }

            if (fputs(ligne, sortie) == EOF)
                ok = 0;

            else if (strchr(ligne, '\n') == NULL)
            {
                if (fputc('\n', sortie) == EOF)
                    ok = 0;
            }
        }
    }

    if (f != NULL && fclose(f) != 0)
        ok = 0;

    if (ok == 1 && id == -1 && nouveau != NULL)
        trouve = ecrire_aeroport(sortie, *nouveau);

    if (fclose(sortie) != 0)
        ok = 0;

    if (ok == 1 && trouve == 1 &&
        rename(temporaire, fichier) == 0)
        return 1;

    remove(temporaire);

    return 0;
}

int ajouter_aeroport(char *fichier, aeroport a)
{
    return enregistrer_aeroport(fichier, -1, &a);
}

int modifier_aeroport(char *fichier, int id,
                      aeroport nouveau)
{
    if (id == -1)
        return 0;

    return enregistrer_aeroport(fichier, id, &nouveau);
}

int supprimer_aeroport(char *fichier, int id)
{
    if (id == -1)
        return 0;

    return enregistrer_aeroport(fichier, id, NULL);
}

static aeroport chercher_dans_fichier_aeroport(char *fichier,
                                      int id, char *code)
{
    aeroport a;
    aeroport absent = {0};

    FILE *f;

    absent.id = -1;

    f = fopen(fichier, "r");

    if (f == NULL)
        return absent;

    while (lire_aeroport(f, &a, NULL) == 1)
    {
        if ((code == NULL && a.id == id) ||
            (code != NULL &&
             g_ascii_strcasecmp(a.code, code) == 0))
        {
            fclose(f);
            return a;
        }
    }

    fclose(f);

    return absent;
}

aeroport chercher_aeroport(char *fichier, int id)
{
    return chercher_dans_fichier_aeroport(fichier,
                                         id, NULL);
}

aeroport chercher_code(char *fichier, char *code)
{
    return chercher_dans_fichier_aeroport(fichier,
                                         -1, code);
}

int charger_aeroports(char *fichier, aeroport t[], int max)
{
    int n = 0;

    FILE *f;

    f = fopen(fichier, "r");

    if (f == NULL)
        return 0;

    while (n < max && lire_aeroport(f, &t[n], NULL) == 1)
        n++;

    fclose(f);

    return n;
}

static int aeroport_deja_affiche(GtkListStore *liste, aeroport a)
{
    GtkTreeModel *modele = GTK_TREE_MODEL(liste);
    GtkTreeIter ligne;

    gboolean existe;

    existe = gtk_tree_model_get_iter_first(modele,
                                           &ligne);

    while (existe)
    {
        char *id;
        char *code;
        int doublon;

        gtk_tree_model_get(modele, &ligne,
                           0, &id, 1, &code, -1);

        doublon = convertir_entier_aeroport(id) == a.id ||
                  g_ascii_strcasecmp(code, a.code) == 0;

        g_free(id);
        g_free(code);

        if (doublon == 1)
            return 1;

        existe = gtk_tree_model_iter_next(modele,
                                          &ligne);
    }

    return 0;
}

static void ajouter_ligne_aeroport(GtkListStore *liste,
                           aeroport a)
{
    GtkTreeIter ligne;

    char id[16];
    char capacite[16];

    if (aeroport_deja_affiche(liste, a) == 1)
        return;

    snprintf(id, sizeof(id), "%d", a.id);

    snprintf(capacite, sizeof(capacite),
             "%d", a.capacite);

    gtk_list_store_append(liste, &ligne);

    gtk_list_store_set(liste, &ligne,
                       0, id,
                       1, a.code,
                       2, a.nom,
                       3, a.ville,
                       4, a.pays,
                       5, capacite,
                       6, a.type,
                       7, a.statut,
                       -1);
}

int rechercher_ville(char *fichier, char *ville,
                     GtkListStore *liste)
{
    aeroport a;

    int lecture;
    int nombre = 0;
    int trouve;

    char *mot = NULL;
    char *nom;

    FILE *f;

    if (liste != NULL)
        gtk_list_store_clear(liste);

    f = fopen(fichier, "r");

    if (f == NULL)
    {
        if (errno == ENOENT)
            return 0;

        return -1;
    }

    if (ville != NULL && liste != NULL)
        mot = g_utf8_casefold(ville, -1);

    while (1)
    {
        lecture = lire_aeroport(f, &a, NULL);

        if (lecture != 1)
            break;

        trouve = 1;

        if (ville != NULL)
        {
            if (liste != NULL)
            {
                nom = g_utf8_casefold(a.ville, -1);

                trouve = strstr(nom, mot) != NULL;

                g_free(nom);
            }
            else
            {
                trouve = strcmp(a.ville, ville) == 0;
            }
        }

        if (trouve == 0)
            continue;

        if (liste != NULL)
            ajouter_ligne_aeroport(liste, a);
        else
            printf("%d %s %s %s %s %d %s\n",
                   a.id, a.code, a.nom, a.ville,
                   a.pays, a.capacite, a.type);

        nombre++;
    }

    g_free(mot);
    fclose(f);

    if (lecture < 0)
        return -1;

    if (liste != NULL)
        return gtk_tree_model_iter_n_children(
                   GTK_TREE_MODEL(liste), NULL);

    return nombre;
}

int afficher_aeroport(char *fichier, GtkListStore *liste)
{
    return rechercher_ville(fichier, NULL, liste);
}

int filtrer_aeroports(char *fichier, GtkListStore *liste,
                     char *texte, char *type, char *pays)
{
    GtkTreeModel *modele = GTK_TREE_MODEL(liste);
    GtkTreeIter ligne;
    gboolean existe;

    aeroport resultat = {0};

    char *mot = g_strdup(texte);
    char *caractere;

    int chiffres = 1;
    int nombre;

    resultat.id = -1;

    g_strstrip(mot);

    if (mot[0] == '\0')
        chiffres = 0;

    for (caractere = mot;
         *caractere != '\0';
         caractere++)
    {
        if (*caractere < '0' || *caractere > '9')
        {
            chiffres = 0;
            break;
        }
    }

    if (chiffres == 1)
    {
        gtk_list_store_clear(liste);

        if (entier_positif_aeroport(mot, INT_MAX) == 1)
            resultat = chercher_aeroport(
                fichier, convertir_entier_aeroport(mot));
    }
    else
    {
        if (mot[0] == '\0')
            nombre = afficher_aeroport(fichier, liste);
        else
            nombre = rechercher_ville(fichier, mot, liste);

        if (nombre < 0)
        {
            g_free(mot);
            return -1;
        }

        if (strlen(mot) == 3)
            resultat = chercher_code(fichier, mot);
    }

    g_free(mot);

    if (resultat.id != -1)
        ajouter_ligne_aeroport(liste, resultat);

    existe = gtk_tree_model_get_iter_first(modele,
                                           &ligne);

    while (existe)
    {
        char *pays_ligne;
        char *type_ligne;

        int garder = 1;

        gtk_tree_model_get(modele, &ligne,
                           4, &pays_ligne,
                           6, &type_ligne,
                           -1);

        if (type != NULL &&
            strcmp(type, type_ligne) != 0)
            garder = 0;

        if (pays != NULL &&
            strcmp(pays, pays_ligne) != 0)
            garder = 0;

        g_free(pays_ligne);
        g_free(type_ligne);

        if (garder == 1)
            existe = gtk_tree_model_iter_next(modele, &ligne);
        else
            existe = gtk_list_store_remove(liste, &ligne);
    }

    return gtk_tree_model_iter_n_children(modele, NULL);
}

/* ---------- vols : fichier commun ----------
   id;depart;arrivee;date_dep;date_arr;prix;escales;numero;passagers;avion;iata_dep;iata_arr */

/* coupe "a;b;c" en 3 champs ; retourne leur nombre */
static int decouper_ligne(char *ligne, char *champs[], int max)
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

int charger_vols_ae(char *fic_vols, vol_ae t[], int max)
{
    char ligne[512];
    char *c[12];
    int n = 0;
    int nb;

    FILE *f;

    f = fopen(fic_vols, "r");

    if (f == NULL)
        return 0;

    while (n < max && fgets(ligne, sizeof(ligne), f) != NULL)
    {
        nb = decouper_ligne(ligne, c, 12);

        if (nb < 5 || atoi(c[0]) <= 0)
            continue;

        t[n].id = atoi(c[0]);
        g_strlcpy(t[n].ville_dep, c[1], sizeof(t[n].ville_dep));
        g_strlcpy(t[n].ville_arr, c[2], sizeof(t[n].ville_arr));
        g_strlcpy(t[n].date_dep, c[3], sizeof(t[n].date_dep));
        g_strlcpy(t[n].date_arr, c[4], sizeof(t[n].date_arr));

        if (nb > 7 && c[7][0] != '\0')
            g_strlcpy(t[n].numero, c[7], sizeof(t[n].numero));
        else
            snprintf(t[n].numero, sizeof(t[n].numero), "TU%d", t[n].id);

        strcpy(t[n].iata_dep, "-");
        strcpy(t[n].iata_arr, "-");

        if (nb > 10 && c[10][0] != '\0')
            g_strlcpy(t[n].iata_dep, c[10], sizeof(t[n].iata_dep));

        if (nb > 11 && c[11][0] != '\0')
            g_strlcpy(t[n].iata_arr, c[11], sizeof(t[n].iata_arr));

        n++;
    }

    fclose(f);

    return n;
}

vol_ae chercher_vol_ae(char *fic_vols, int id)
{
    static vol_ae t[MAX_VOLS_AE];
    vol_ae absent = {0};
    int i;
    int n;

    absent.id = -1;
    n = charger_vols_ae(fic_vols, t, MAX_VOLS_AE);

    for (i = 0; i < n; i++)
    {
        if (t[i].id == id)
            return t[i];
    }

    return absent;
}

/* Un vol sans code IATA compte pour le premier aeroport enregistre dans sa ville. */
static int concerne(char *fic_aero, char *code_vol, char *ville_vol, aeroport a)
{
    static aeroport t[MAX_AEROPORTS];
    int i;
    int n;

    if (strcmp(code_vol, "-") != 0)
        return g_ascii_strcasecmp(code_vol, a.code) == 0;

    if (strcmp(ville_vol, a.ville) != 0)
        return 0;

    n = charger_aeroports(fic_aero, t, MAX_AEROPORTS);

    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].ville, ville_vol) == 0)
            return t[i].id == a.id;
    }

    return 0;
}

int depart_de(char *fic_aero, vol_ae v, aeroport a)
{
    return concerne(fic_aero, v.iata_dep, v.ville_dep, a);
}

int arrivee_a(char *fic_aero, vol_ae v, aeroport a)
{
    return concerne(fic_aero, v.iata_arr, v.ville_arr, a);
}

/* ---------- fonction specifique : affecter les aeroports a un vol ---------- */

int verifierAffectation(char *depart, char *arrivee)
{
    if (depart == NULL || arrivee == NULL)
        return 0;

    if (depart[0] == '\0' || arrivee[0] == '\0')
        return 0;

    if (g_ascii_strcasecmp(depart, arrivee) == 0)
        return 0;

    return 1;
}

/* Remplace les villes et les codes IATA du vol, garde tous les autres champs. */
static int ecrire_aeroports_vol(char *fic_vols, int id_vol, aeroport dep, aeroport arr)
{
    char ligne[512];
    char copie[512];
    char temporaire[4096];
    char *c[12];
    char *vide[12] = {"", "", "", "", "", "0", "0", "", "0", "-", "-", "-"};
    char numero[12];
    int trouve = 0;
    int nb;
    int i;

    FILE *f;
    FILE *sortie;

    snprintf(temporaire, sizeof(temporaire), "%s.tmp", fic_vols);

    f = fopen(fic_vols, "r");

    if (f == NULL)
        return 0;

    sortie = fopen(temporaire, "w");

    if (sortie == NULL)
    {
        fclose(f);
        return 0;
    }

    while (fgets(ligne, sizeof(ligne), f) != NULL)
    {
        strcpy(copie, ligne);
        nb = decouper_ligne(copie, c, 12);

        if (nb < 5 || atoi(c[0]) != id_vol)
        {
            fputs(ligne, sortie);

            if (strchr(ligne, '\n') == NULL)
                fputc('\n', sortie);

            continue;
        }

        trouve = 1;

        for (i = nb; i < 12; i++)      /* ligne courte : on complete les champs */
            c[i] = vide[i];

        if (c[7][0] == '\0')
        {
            snprintf(numero, sizeof(numero), "TU%d", id_vol);
            c[7] = numero;
        }

        c[1] = dep.ville;
        c[2] = arr.ville;
        c[10] = dep.code;
        c[11] = arr.code;

        for (i = 0; i < 12; i++)
        {
            fputs(c[i], sortie);

            if (i < 11)
                fputc(';', sortie);
            else
                fputc('\n', sortie);
        }
    }

    fclose(f);

    if (fclose(sortie) != 0)
        return 0;

    if (rename(temporaire, fic_vols) != 0)
        return 0;

    return trouve;
}

/*  1 = affecte            -1 = vol absent         -2 = meme aeroport ou meme ville
   -3 = aeroport inconnu   -4 = depart pas ouvert  -5 = arrivee pas ouverte
   -6 = depart complet     -7 = arrivee complete    0 = erreur de fichier */
int affecter_aeroports(char *fic_vols, char *fic_aero, int id_vol, char *depart, char *arrivee)
{
    vol_ae v;
    aeroport dep;
    aeroport arr;

    v = chercher_vol_ae(fic_vols, id_vol);

    if (v.id == -1)
        return -1;

    if (verifierAffectation(depart, arrivee) == 0)
        return -2;

    dep = chercher_code(fic_aero, depart);
    arr = chercher_code(fic_aero, arrivee);

    if (dep.id == -1 || arr.id == -1)
        return -3;

    if (strcmp(dep.ville, arr.ville) == 0)
        return -2;

    if (strcmp(dep.statut, "Ouvert") != 0)
        return -4;

    if (strcmp(arr.statut, "Ouvert") != 0)
        return -5;

    if (verifier_capacite(fic_vols, fic_aero, depart, v.date_dep, id_vol) == 0)
        return -6;

    if (verifier_capacite(fic_vols, fic_aero, arrivee, v.date_arr, id_vol) == 0)
        return -7;

    return ecrire_aeroports_vol(fic_vols, id_vol, dep, arr);
}

char *message_affectation_ae(int code)
{
    if (code == 1)
        return "Aéroports affectés au vol";
    if (code == -1)
        return "Ce vol n'existe plus";
    if (code == -2)
        return "Choisissez deux aéroports de villes différentes";
    if (code == -3)
        return "Aéroport inconnu";
    if (code == -4)
        return "L'aéroport de départ n'est pas ouvert";
    if (code == -5)
        return "L'aéroport d'arrivée n'est pas ouvert";
    if (code == -6)
        return "Départ complet : maximum de vols atteint ce jour-là";
    if (code == -7)
        return "Arrivée complète : maximum de vols atteint ce jour-là";

    return "Erreur d'accès à vols.txt";
}

/* ---------- option 1 : statistiques ---------- */

static int dans_periode(char *date, char *debut, char *fin)
{
    if (debut[0] != '\0' && strncmp(date, debut, 10) < 0)
        return 0;

    if (fin[0] != '\0' && strncmp(date, fin, 10) > 0)
        return 0;

    return 1;
}

int compter_vols_periode(char *fic_vols, char *debut, char *fin)
{
    static vol_ae t[MAX_VOLS_AE];
    int i;
    int n;
    int nb = 0;

    n = charger_vols_ae(fic_vols, t, MAX_VOLS_AE);

    for (i = 0; i < n; i++)
    {
        if (dans_periode(t[i].date_dep, debut, fin) == 1)
            nb++;
    }

    return nb;
}

/* Retourne departs + arrivees, ou -1 si l'aeroport n'existe pas. */
int statistiques_aeroport(char *fic_vols, char *fic_aero, char *code, char *debut, char *fin,
                          int *nb_depart, int *nb_arrivee)
{
    static vol_ae t[MAX_VOLS_AE];
    aeroport a;
    int i;
    int n;

    *nb_depart = 0;
    *nb_arrivee = 0;

    a = chercher_code(fic_aero, code);

    if (a.id == -1)
        return -1;

    n = charger_vols_ae(fic_vols, t, MAX_VOLS_AE);

    for (i = 0; i < n; i++)
    {
        if (dans_periode(t[i].date_dep, debut, fin) == 1 &&
            depart_de(fic_aero, t[i], a) == 1)
            (*nb_depart)++;

        if (dans_periode(t[i].date_arr, debut, fin) == 1 &&
            arrivee_a(fic_aero, t[i], a) == 1)
            (*nb_arrivee)++;
    }

    return *nb_depart + *nb_arrivee;
}

/* ---------- option 2 : charge journaliere ---------- */

/* id_ignore : vol a ne pas compter (celui qu'on est en train de modifier), -1 = aucun */
int compter_vols_jour(char *fic_vols, char *fic_aero, char *code, char *date, int id_ignore)
{
    static vol_ae t[MAX_VOLS_AE];
    aeroport a;
    int i;
    int n;
    int nb = 0;

    a = chercher_code(fic_aero, code);

    if (a.id == -1)
        return 0;

    n = charger_vols_ae(fic_vols, t, MAX_VOLS_AE);

    for (i = 0; i < n; i++)
    {
        if (t[i].id == id_ignore)
            continue;

        if (strncmp(t[i].date_dep, date, 10) == 0 && depart_de(fic_aero, t[i], a) == 1)
            nb++;

        if (strncmp(t[i].date_arr, date, 10) == 0 && arrivee_a(fic_aero, t[i], a) == 1)
            nb++;
    }

    return nb;
}

/* 1 = il reste de la place ce jour-la */
int verifier_capacite(char *fic_vols, char *fic_aero, char *code, char *date, int id_ignore)
{
    aeroport a;

    a = chercher_code(fic_aero, code);

    if (a.id == -1)
        return 0;

    if (compter_vols_jour(fic_vols, fic_aero, code, date, id_ignore) >= a.capacite)
        return 0;

    return 1;
}

/* #####################################################################
 * 2. ESPACE ADMINISTRATEUR
 * ##################################################################### */

enum { ONG_LISTE, ONG_FICHE, ONG_AFFECT, ONG_STATS, ONG_CHARGE };

static GtkWidget *fa = NULL;                 /* fenetre administrateur */
static GtkWidget *fe = NULL;                 /* fenetre passager */
static UiOnglets *onglets_ae = NULL;
static gboolean remplissage = FALSE;         /* vrai pendant qu'on remplit une liste ou une combo */
static void (*suite_admin)(Shell *s, int index) = NULL;

static GtkWidget *Wa(const char *nom)
{
    return ui_w(fa, nom);
}

static GtkWidget *We(const char *nom)
{
    return ui_w(fe, nom);
}

static void toast_ae(gboolean ok, const char *texte)
{
    Shell *s = shell_de(fa);

    if (s != NULL)
        anim_toast(&s->toast, ok, texte);
}

static void label_ae(GtkWidget *fenetre, const char *nom, const char *texte)
{
    gtk_label_set_text(GTK_LABEL(ui_w(fenetre, nom)), texte);
}

/* date du jour + quelques jours, "AAAA-MM-JJ" */
static void jour_iso(int plus, char *iso)
{
    time_t t = time(NULL) + (time_t)plus * 86400;

    strftime(iso, 11, "%Y-%m-%d", localtime(&t));
}

static void iso_vers_texte(char *iso, char *texte)       /* "2026-11-03 08:15" -> "03/11/2026" */
{
    sprintf(texte, "%.2s/%.2s/%.4s", iso + 8, iso + 5, iso);
}

static int texte_vers_iso(char *texte, char *iso)        /* 0 si la date n'existe pas */
{
    int j, m, a;
    char reste;

    if (strlen(texte) != 10 || sscanf(texte, "%2d/%2d/%4d%c", &j, &m, &a, &reste) != 3)
        return 0;

    if (a < 2000 || a > 2100 || m < 1 || m > 12 || j < 1 || !g_date_valid_dmy(j, m, a))
        return 0;

    sprintf(iso, "%04d-%02d-%02d", a, m, j);

    return 1;
}

/* ---------- liste ---------- */

static GtkListStore *nouvelle_liste(void)
{
    return gtk_list_store_new(8, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
}

static void compteur_ae(int n)
{
    char texte[64];

    if (n < 0)
        strcpy(texte, "Erreur de lecture de aeroports.txt");
    else if (n == 0)
        strcpy(texte, "Aucun aéroport trouvé");
    else if (n == 1)
        strcpy(texte, "1 aéroport");
    else
        snprintf(texte, sizeof(texte), "%d aéroports", n);

    label_ae(fa, "ae_t2_compte", texte);
}

void ae_rechercher(void)
{
    GtkListStore *liste;
    GtkComboBox *types;
    GtkComboBox *pays;
    char *texte;
    char *type = NULL;
    char *pays_choisi = NULL;

    if (fa == NULL || remplissage)
        return;

    liste = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("ae_table_liste"))));
    types = GTK_COMBO_BOX(Wa("ae_combo_f_type"));
    pays = GTK_COMBO_BOX(Wa("ae_combo_f_pays"));
    texte = g_strdup(gtk_entry_get_text(GTK_ENTRY(Wa("ae_entry_recherche"))));

    if (gtk_combo_box_get_active(types) > 0)
        type = gtk_combo_box_get_active_text(types);

    if (gtk_combo_box_get_active(pays) > 0)
        pays_choisi = gtk_combo_box_get_active_text(pays);

    compteur_ae(filtrer_aeroports(FICHIER_AEROPORTS, liste, texte, type, pays_choisi));

    g_free(texte);
    g_free(type);
    g_free(pays_choisi);
}

/* combo box DYNAMIQUE : vide dans Glade, remplie avec les pays lus dans aeroports.txt */
static void remplir_pays(void)
{
    static aeroport t[MAX_AEROPORTS];
    GtkComboBox *pays = GTK_COMBO_BOX(Wa("ae_combo_f_pays"));
    char *avant = gtk_combo_box_get_active_text(pays);
    int i, j, n;
    int ligne = 0;
    int garder = 0;

    remplissage = TRUE;
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(pays)));
    gtk_combo_box_append_text(pays, "Tous les pays");
    n = charger_aeroports(FICHIER_AEROPORTS, t, MAX_AEROPORTS);

    for (i = 0; i < n; i++)
    {
        for (j = 0; j < i; j++)
        {
            if (strcmp(t[i].pays, t[j].pays) == 0)
                break;
        }

        if (j < i)                 /* pays deja dans la combo */
            continue;

        gtk_combo_box_append_text(pays, t[i].pays);
        ligne++;

        if (avant != NULL && strcmp(avant, t[i].pays) == 0)
            garder = ligne;
    }

    gtk_combo_box_set_active(pays, garder);
    g_free(avant);
    remplissage = FALSE;
}

static void tout_rafraichir(void)
{
    remplir_pays();
    ae_rechercher();
}

void ae_reinitialiser(void)
{
    remplissage = TRUE;
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_recherche")), "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("ae_combo_f_type")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("ae_combo_f_pays")), 0);
    remplissage = FALSE;
    tout_rafraichir();
}

/* identifiant de la ligne choisie, -1 si aucune */
static int selection_ae(void)
{
    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("ae_table_liste")));
    GtkTreeModel *modele;
    GtkTreeIter ligne;
    char *texte;
    int id;

    if (gtk_tree_selection_get_selected(selection, &modele, &ligne) == 0)
        return -1;

    gtk_tree_model_get(modele, &ligne, 0, &texte, -1);
    id = convertir_entier_aeroport(texte);
    g_free(texte);

    return id;
}

/* ---------- fiche ---------- */

/* id de la fiche ouverte (0 = nouvel aeroport), garde dans le champ identifiant */
static int id_ouvert(void)
{
    return GPOINTER_TO_INT(g_object_get_data(G_OBJECT(Wa("ae_entry_id")), "id-original"));
}

static void fiche_remplir(aeroport a, gboolean modification)
{
    char id[16] = "";
    int statut = 0;

    if (modification)
        snprintf(id, sizeof(id), "%d", a.id);

    if (strcmp(a.statut, "Fermé") == 0)
        statut = 1;
    else if (strcmp(a.statut, "En travaux") == 0)
        statut = 2;

    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_id")), id);
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_iata")), a.code);
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_nom")), a.nom);
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_ville")), a.ville);
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_pays")), a.pays);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("ae_spin_vols")), a.capacite);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("ae_combo_statut")), statut);

    if (strcmp(a.type, "International") == 0)
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("ae_radio_international")), TRUE);
    else
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("ae_radio_national")), TRUE);

    g_object_set_data(G_OBJECT(Wa("ae_entry_id")), "id-original",
                      GINT_TO_POINTER(modification ? a.id : 0));
    gtk_widget_set_sensitive(Wa("ae_entry_id"), !modification);      /* la cle ne change pas */
    ui_bouton_actif(Wa("ae_btnd_supprimer"), modification);
    label_ae(fa, "ae_stitre_fiche", modification ? "Modifier un aéroport" : "Nouvel aéroport");
}

void ae_vider(void)
{
    aeroport vide = {0};

    vide.capacite = 40;
    fiche_remplir(vide, FALSE);
}

void ae_nouveau(void)
{
    ae_vider();
    ui_onglets_choisir(onglets_ae, ONG_FICHE);
    gtk_widget_grab_focus(Wa("ae_entry_id"));
}

void ae_modifier(void)
{
    aeroport a;
    int id = selection_ae();

    if (id == -1)
    {
        toast_ae(FALSE, "Choisissez d'abord un aéroport");
        return;
    }

    a = chercher_aeroport(FICHIER_AEROPORTS, id);

    if (a.id == -1)
    {
        toast_ae(FALSE, "Cet aéroport n'existe plus");
        return;
    }

    fiche_remplir(a, TRUE);
    ui_onglets_choisir(onglets_ae, ONG_FICHE);
}

void ae_ligne_activee(GtkTreePath *chemin)
{
    gtk_tree_selection_select_path(gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("ae_table_liste"))), chemin);
    ae_modifier();
}

/* lit un champ texte sans espaces autour ; 0 si vide, trop long ou avec tabulation */
static int lire_texte_ae(char *nom, char *dest, int taille)
{
    char *texte = g_strdup(gtk_entry_get_text(GTK_ENTRY(Wa(nom))));
    int ok = 0;

    g_strstrip(texte);

    if (texte[0] != '\0' && (int)strlen(texte) < taille && strchr(texte, '\t') == NULL && strchr(texte, ';') == NULL)
    {
        strcpy(dest, texte);
        ok = 1;
    }

    g_free(texte);

    return ok;
}

static void erreur_champ(char *nom, char *message)
{
    ui_marquer_erreur(Wa(nom));
    toast_ae(FALSE, message);
}

void ae_enregistrer(void)
{
    aeroport a = {0};
    aeroport autre;
    char id[16] = "";
    char *statut;
    int i;
    int ok;

    if (id_ouvert() > 0)
        a.id = id_ouvert();
    else
    {
        if (lire_texte_ae("ae_entry_id", id, sizeof(id)) == 0 ||
            entier_positif_aeroport(id, INT_MAX) == 0 || convertir_entier_aeroport(id) == 0)
        {
            erreur_champ("ae_entry_id", "Identifiant : un nombre entier positif");
            return;
        }

        a.id = convertir_entier_aeroport(id);
    }

    ok = lire_texte_ae("ae_entry_iata", a.code, sizeof(a.code));

    if (strlen(a.code) != 3)
        ok = 0;

    for (i = 0; ok == 1 && i < 3; i++)
    {
        if (g_ascii_isalpha(a.code[i]) == 0)
            ok = 0;

        a.code[i] = g_ascii_toupper(a.code[i]);      /* tun -> TUN */
    }

    if (ok == 0)
    {
        erreur_champ("ae_entry_iata", "Code IATA : trois lettres");
        return;
    }

    if (lire_texte_ae("ae_entry_nom", a.nom, sizeof(a.nom)) == 0)
    {
        erreur_champ("ae_entry_nom", "Nom vide, trop long ou invalide");
        return;
    }

    if (lire_texte_ae("ae_entry_ville", a.ville, sizeof(a.ville)) == 0)
    {
        erreur_champ("ae_entry_ville", "Ville vide, trop longue ou invalide");
        return;
    }

    if (lire_texte_ae("ae_entry_pays", a.pays, sizeof(a.pays)) == 0)
    {
        erreur_champ("ae_entry_pays", "Pays vide, trop long ou invalide");
        return;
    }

    gtk_spin_button_update(GTK_SPIN_BUTTON(Wa("ae_spin_vols")));
    a.capacite = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa("ae_spin_vols")));

    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa("ae_radio_international"))))
        strcpy(a.type, "International");
    else
        strcpy(a.type, "National");

    statut = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa("ae_combo_statut")));      /* combo STATIQUE */
    g_strlcpy(a.statut, statut != NULL ? statut : "Ouvert", sizeof(a.statut));
    g_free(statut);

    autre = chercher_code(FICHIER_AEROPORTS, a.code);

    if (autre.id != -1 && autre.id != id_ouvert())
    {
        erreur_champ("ae_entry_iata", "Ce code IATA est déjà utilisé");
        return;
    }

    if (id_ouvert() > 0)
    {
        if (modifier_aeroport(FICHIER_AEROPORTS, a.id, a) == 0)
        {
            toast_ae(FALSE, "Modification impossible : aéroport absent ou erreur de fichier");
            return;
        }

        toast_ae(TRUE, "Aéroport modifié");
    }
    else
    {
        if (chercher_aeroport(FICHIER_AEROPORTS, a.id).id != -1)
        {
            erreur_champ("ae_entry_id", "Cet identifiant est déjà utilisé");
            return;
        }

        if (ajouter_aeroport(FICHIER_AEROPORTS, a) == 0)
        {
            toast_ae(FALSE, "Erreur d'accès à aeroports.txt");
            return;
        }

        toast_ae(TRUE, "Aéroport ajouté");
    }

    ae_vider();
    tout_rafraichir();
    ui_onglets_choisir(onglets_ae, ONG_LISTE);
}

/* nombre de vols a venir de cet aeroport */
static int vols_a_venir(aeroport a)
{
    char jour[11];
    int dep, arr;

    jour_iso(0, jour);

    if (statistiques_aeroport(FICHIER_VOLS, FICHIER_AEROPORTS, a.code, jour, "", &dep, &arr) == -1)
        return 0;

    return dep + arr;
}

void ae_supprimer(void)
{
    GtkWidget *dialogue;
    aeroport a;
    int reponse;
    int nb;

    if (id_ouvert() == 0)
    {
        toast_ae(FALSE, "Ouvrez d'abord une fiche (double-clic dans la liste)");
        return;
    }

    a = chercher_aeroport(FICHIER_AEROPORTS, id_ouvert());

    if (a.id == -1)
    {
        toast_ae(FALSE, "Cet aéroport n'existe plus");
        return;
    }

    nb = vols_a_venir(a);

    if (nb > 0)                    /* sinon des vols partiraient d'un aeroport qui n'existe plus */
    {
        char texte[120];

        snprintf(texte, sizeof(texte), "%s a encore %d vol%s à venir : suppression impossible", a.code, nb, nb > 1 ? "s" : "");
        toast_ae(FALSE, texte);
        return;
    }

    dialogue = gtk_message_dialog_new(GTK_WINDOW(fa), GTK_DIALOG_MODAL, GTK_MESSAGE_OTHER, GTK_BUTTONS_NONE,
                                      "Supprimer l’aéroport %s (%s) ?", a.nom, a.code);
    gtk_window_set_title(GTK_WINDOW(dialogue), "Confirmation");
    gtk_container_set_border_width(GTK_CONTAINER(dialogue), 12);
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dialogue), "Cette action est définitive.");
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dialogue), "Annuler", GTK_RESPONSE_NO), "ca-btn-fantome");
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dialogue), "Supprimer", GTK_RESPONSE_YES), "ca-btn-danger");
    gtk_dialog_set_default_response(GTK_DIALOG(dialogue), GTK_RESPONSE_NO);
    reponse = gtk_dialog_run(GTK_DIALOG(dialogue));
    gtk_widget_destroy(dialogue);

    if (reponse != GTK_RESPONSE_YES)
        return;

    if (supprimer_aeroport(FICHIER_AEROPORTS, a.id) == 0)
    {
        toast_ae(FALSE, "Suppression impossible : erreur de fichier");
        return;
    }

    ae_vider();
    tout_rafraichir();
    ui_onglets_choisir(onglets_ae, ONG_LISTE);
    toast_ae(TRUE, "Aéroport supprimé");
}

/* ---------- affecter les aeroports a un vol ---------- */

enum { V_NUM, V_TRAJET, V_DATE, V_DEP, V_ARR, V_ID, V_N };

static int vol_selection(void)
{
    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("ae_table_vols")));
    GtkTreeModel *modele;
    GtkTreeIter ligne;
    int id;

    if (gtk_tree_selection_get_selected(selection, &modele, &ligne) == 0)
        return -1;

    gtk_tree_model_get(modele, &ligne, V_ID, &id, -1);

    return id;
}

/* code IATA au debut du texte choisi ("TUN · Tunis-Carthage"), "" si rien */
static void code_choisi(char *combo, char *code)
{
    char *texte = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa(combo)));

    code[0] = '\0';

    if (texte != NULL)
        g_strlcpy(code, texte, 4);

    g_free(texte);
}

/* combo DYNAMIQUE : les aeroports ouverts ; choisit celui du vol (code, sinon ville) */
static void remplir_combo_aeroports(char *combo, char *code, char *ville)
{
    static aeroport t[MAX_AEROPORTS];
    GtkComboBox *c = GTK_COMBO_BOX(Wa(combo));
    char texte[100];
    int i, n;
    int ligne = 0;
    int choix = -1;

    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(c)));
    n = charger_aeroports(FICHIER_AEROPORTS, t, MAX_AEROPORTS);

    for (i = 0; i < n; i++)
    {
        if (strcmp(t[i].statut, "Ouvert") != 0)
            continue;

        snprintf(texte, sizeof(texte), "%s · %s", t[i].code, t[i].nom);
        gtk_combo_box_append_text(c, texte);

        if (strcmp(t[i].code, code) == 0)
            choix = ligne;
        else if (strcmp(code, "-") == 0 && choix == -1 && strcmp(t[i].ville, ville) == 0)
            choix = ligne;

        ligne++;
    }

    gtk_combo_box_set_active(c, choix);
}

void ae_controler_affectation(void)
{
    char dep[4];
    char arr[4];
    aeroport a, b;

    if (fa == NULL || remplissage)
        return;

    code_choisi("ae_combo_aff_dep", dep);
    code_choisi("ae_combo_aff_arr", arr);

    if (vol_selection() == -1)
        label_ae(fa, "ae_t2_aff_msg", "");
    else if (dep[0] == '\0' || arr[0] == '\0')
        label_ae(fa, "ae_t2_aff_msg", "✗ Choisissez les deux aéroports");
    else
    {
        a = chercher_code(FICHIER_AEROPORTS, dep);
        b = chercher_code(FICHIER_AEROPORTS, arr);

        if (verifierAffectation(dep, arr) == 0 || strcmp(a.ville, b.ville) == 0)
            label_ae(fa, "ae_t2_aff_msg", "✗ Départ et arrivée doivent être différents");
        else
            label_ae(fa, "ae_t2_aff_msg", "✓ Aéroports différents et ouverts");
    }
}

void ae_vol_choisi(void)
{
    vol_ae v;
    char texte[160];
    char jour[11];
    int id;

    if (fa == NULL || remplissage)
        return;

    id = vol_selection();
    v = chercher_vol_ae(FICHIER_VOLS, id);
    ui_bouton_actif(Wa("ae_btnp_affecter"), v.id != -1);

    if (id == -1 || v.id == -1)
    {
        label_ae(fa, "ae_t2_aff_vol", "Aucun vol choisi");
        ae_controler_affectation();
        return;
    }

    iso_vers_texte(v.date_dep, jour);
    snprintf(texte, sizeof(texte), "Vol %s du %s à %.5s\n%s → %s", v.numero, jour, v.date_dep + 11, v.ville_dep, v.ville_arr);
    label_ae(fa, "ae_t2_aff_vol", texte);

    remplissage = TRUE;
    remplir_combo_aeroports("ae_combo_aff_dep", v.iata_dep, v.ville_dep);
    remplir_combo_aeroports("ae_combo_aff_arr", v.iata_arr, v.ville_arr);
    remplissage = FALSE;
    ae_controler_affectation();
}

static void remplir_vols(int garder)         /* vols a venir ; garder = id a choisir */
{
    static vol_ae t[MAX_VOLS_AE];
    GtkTreeView *vue = GTK_TREE_VIEW(Wa("ae_table_vols"));
    GtkListStore *liste = GTK_LIST_STORE(gtk_tree_view_get_model(vue));
    GtkTreeIter ligne, choix;
    char jour[11], trajet[90], date[24];
    int i, j, n;
    int nb = 0;
    vol_ae x;

    jour_iso(0, jour);
    n = charger_vols_ae(FICHIER_VOLS, t, MAX_VOLS_AE);

    for (i = 0; i < n - 1; i++)              /* tri a bulles par date de depart */
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (strcmp(t[j].date_dep, t[j + 1].date_dep) > 0)
            {
                x = t[j];
                t[j] = t[j + 1];
                t[j + 1] = x;
            }
        }
    }

    remplissage = TRUE;
    gtk_list_store_clear(liste);

    for (i = 0; i < n; i++)
    {
        if (strncmp(t[i].date_dep, jour, 10) < 0)
            continue;

        snprintf(trajet, sizeof(trajet), "%s → %s", t[i].ville_dep, t[i].ville_arr);
        iso_vers_texte(t[i].date_dep, date);
        strcat(date, " ");
        strncat(date, t[i].date_dep + 11, 5);
        gtk_list_store_append(liste, &ligne);
        gtk_list_store_set(liste, &ligne, V_NUM, t[i].numero, V_TRAJET, trajet, V_DATE, date,
                           V_DEP, t[i].iata_dep, V_ARR, t[i].iata_arr, V_ID, t[i].id, -1);

        if (nb == 0 || t[i].id == garder)
            choix = ligne;

        nb++;
    }

    if (nb > 0)
        gtk_tree_selection_select_iter(gtk_tree_view_get_selection(vue), &choix);

    remplissage = FALSE;
    ae_vol_choisi();
}

void ae_affecter(void)
{
    char dep[4];
    char arr[4];
    int id = vol_selection();
    int r;

    code_choisi("ae_combo_aff_dep", dep);
    code_choisi("ae_combo_aff_arr", arr);
    r = affecter_aeroports(FICHIER_VOLS, FICHIER_AEROPORTS, id, dep, arr);
    toast_ae(r == 1, message_affectation_ae(r));

    if (r == 1)
        remplir_vols(id);
}

/* ---------- statistiques (option 1) ---------- */

/* combo STATIQUE ae_combo_periode -> dates de debut et de fin */
static void periode(char *debut, char *fin)
{
    int choix = gtk_combo_box_get_active(GTK_COMBO_BOX(Wa("ae_combo_periode")));

    debut[0] = '\0';
    fin[0] = '\0';

    if (choix >= 1 && choix <= 3)
    {
        jour_iso(0, debut);
        jour_iso(choix == 1 ? 0 : choix == 2 ? 7 : 30, fin);
    }
    else if (choix == 4)                     /* ce mois : du 01 au 31, strcmp suffit */
    {
        jour_iso(0, debut);
        strcpy(fin, debut);
        strcpy(debut + 8, "01");
        strcpy(fin + 8, "31");
    }
    else if (choix == 5)                     /* cette annee */
    {
        jour_iso(0, debut);
        strcpy(fin, debut);
        strcpy(debut + 5, "01-01");
        strcpy(fin + 5, "12-31");
    }
    else if (choix == 6)                     /* vols passes */
        jour_iso(-1, fin);
}

enum { S_CODE, S_NOM, S_VILLE, S_DEP, S_ARR, S_TOTAL, S_PART, S_N };

void ae_statistiques(void)
{
    static aeroport t[MAX_AEROPORTS];
    static int dep[MAX_AEROPORTS], arr[MAX_AEROPORTS];
    GtkListStore *liste;
    GtkTreeIter ligne;
    aeroport x;
    char debut[11], fin[11], d[12], a[12], tot[12], texte[80];
    int i, j, k, n;
    int max = 0;
    int ouverts = 0;

    if (fa == NULL || remplissage)
        return;

    periode(debut, fin);
    n = charger_aeroports(FICHIER_AEROPORTS, t, MAX_AEROPORTS);

    for (i = 0; i < n; i++)
    {
        statistiques_aeroport(FICHIER_VOLS, FICHIER_AEROPORTS, t[i].code, debut, fin, &dep[i], &arr[i]);

        if (dep[i] + arr[i] > max)
            max = dep[i] + arr[i];

        if (strcmp(t[i].statut, "Ouvert") == 0)
            ouverts++;
    }

    for (i = 0; i < n - 1; i++)              /* tri a bulles : le plus actif en premier */
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (dep[j] + arr[j] < dep[j + 1] + arr[j + 1])
            {
                x = t[j]; t[j] = t[j + 1]; t[j + 1] = x;
                k = dep[j]; dep[j] = dep[j + 1]; dep[j + 1] = k;
                k = arr[j]; arr[j] = arr[j + 1]; arr[j + 1] = k;
            }
        }
    }

    anim_compteur(Wa("ae_chiffre_kpi_total"), n, "");
    anim_compteur(Wa("ae_chiffre_kpi_ouverts"), ouverts, "");
    anim_compteur(Wa("ae_chiffre_kpi_vols"), compter_vols_periode(FICHIER_VOLS, debut, fin), "");
    label_ae(fa, "ae_chiffre_kpi_charge", max > 0 ? t[0].code : "—");
    snprintf(texte, sizeof(texte), "%d départs et arrivées", max);
    label_ae(fa, "ae_t3_kpi_charge", max > 0 ? texte : "aucun vol");

    liste = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("ae_table_stats"))));
    gtk_list_store_clear(liste);

    for (i = 0; i < n; i++)
    {
        snprintf(d, sizeof(d), "%d", dep[i]);
        snprintf(a, sizeof(a), "%d", arr[i]);
        snprintf(tot, sizeof(tot), "%d", dep[i] + arr[i]);
        gtk_list_store_append(liste, &ligne);
        gtk_list_store_set(liste, &ligne, S_CODE, t[i].code, S_NOM, t[i].nom, S_VILLE, t[i].ville,
                           S_DEP, d, S_ARR, a, S_TOTAL, tot,
                           S_PART, max > 0 ? (dep[i] + arr[i]) * 100 / max : 0, -1);
    }
}

/* ---------- charge du jour (option 2) ---------- */

enum { J_CODE, J_NOM, J_DEP, J_ARR, J_TOTAL, J_CAP, J_ETAT, J_COUL, J_N };

void ae_charge(void)
{
    static aeroport t[MAX_AEROPORTS];
    GtkListStore *liste;
    GtkTreeIter ligne;
    char texte[24], iso[11], d[12], a[12], tot[12], cap[12], resume[90];
    const char *etat;
    int i, n, dep, arr, total, couleur;
    int complets = 0;
    int vols = 0;

    if (fa == NULL || remplissage)
        return;

    g_strlcpy(texte, gtk_entry_get_text(GTK_ENTRY(Wa("ae_entry_jour"))), sizeof(texte));
    g_strstrip(texte);

    if (texte_vers_iso(texte, iso) == 0)
    {
        erreur_champ("ae_entry_jour", "Date : jj/mm/aaaa");
        return;
    }

    liste = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("ae_table_charge"))));
    gtk_list_store_clear(liste);
    n = charger_aeroports(FICHIER_AEROPORTS, t, MAX_AEROPORTS);

    for (i = 0; i < n; i++)
    {
        total = statistiques_aeroport(FICHIER_VOLS, FICHIER_AEROPORTS, t[i].code, iso, iso, &dep, &arr);
        vols += dep;
        etat = "Normal";
        couleur = C_SUCCES;

        if (strcmp(t[i].statut, "Ouvert") != 0)
        {
            etat = t[i].statut;
            couleur = C_TEXTE3;
        }
        else if (total >= t[i].capacite)
        {
            etat = "Complet";
            couleur = C_ERREUR;
            complets++;
        }
        else if (total * 10 >= t[i].capacite * 8)
        {
            etat = "Presque complet";
            couleur = C_OR;
        }

        snprintf(d, sizeof(d), "%d", dep);
        snprintf(a, sizeof(a), "%d", arr);
        snprintf(tot, sizeof(tot), "%d", total);
        snprintf(cap, sizeof(cap), "%d", t[i].capacite);
        gtk_list_store_append(liste, &ligne);
        gtk_list_store_set(liste, &ligne, J_CODE, t[i].code, J_NOM, t[i].nom, J_DEP, d, J_ARR, a, J_TOTAL, tot,
                           J_CAP, cap, J_ETAT, etat, J_COUL, theme_couleur(couleur), -1);
    }

    snprintf(resume, sizeof(resume), "%d vol%s au départ · %d aéroport%s complet%s", vols, vols > 1 ? "s" : "",
             complets, complets > 1 ? "s" : "", complets > 1 ? "s" : "");
    label_ae(fa, "ae_t2_charge", resume);

    if (complets > 0)
        toast_ae(FALSE, "Alerte : capacité maximale atteinte");
}

/* ---------- ouverture ---------- */

static void onglet_montre(GtkNotebook *carnet, gpointer page, guint i, gpointer d)
{
    if (fa == NULL)
        return;

    if (i == ONG_AFFECT)                     /* relus a chaque ouverture : vols.txt a pu changer */
        remplir_vols(vol_selection());
    else if (i == ONG_STATS)
        ae_statistiques();
    else if (i == ONG_CHARGE)
        ae_charge();
}

/* appelee par la coquille quand on change de page dans le menu */
static void page_montree(Shell *s, int index)
{
    if (suite_admin != NULL)
        suite_admin(s, index);               /* la fonction d'un autre module, s'il y en a une */

    if (fa != NULL && gtk_notebook_get_nth_page(GTK_NOTEBOOK(s->pages), index) == Wa("ae_vbox_module"))
        onglet_montre(NULL, NULL, ui_onglets_actif(onglets_ae), NULL);
}

static void theme_change_ae(void)            /* couleurs ecrites dans le tableau de charge */
{
    if (fa != NULL && ui_onglets_actif(onglets_ae) == ONG_CHARGE)
        ae_charge();
}

static void fermeture_admin(GtkWidget *w, gpointer d)
{
    theme_oublier(theme_change_ae);
    fa = NULL;
    onglets_ae = NULL;                       /* libere avec la fenetre */
}

static void poser_liste(char *table, GtkListStore *liste, const char *titres[], int n, int etat, int couleur)
{
    GtkTreeView *vue = GTK_TREE_VIEW(Wa(table));
    int i;

    for (i = 0; i < n; i++)
        ui_colonne(vue, titres[i], i, i == etat ? couleur : -1, 0, i == 0 || i == etat);

    gtk_tree_view_set_model(vue, GTK_TREE_MODEL(liste));
    g_object_unref(liste);
}

static const char *TITRES_LISTE[] = {"ID", "CODE", "NOM", "VILLE", "PAYS", "VOLS / JOUR", "TYPE", "STATUT"};

void ae_admin_ouvrir(GtkWidget *fenetre)
{
    static const char *codes[] = {"liste", "fiche", "affect", "stats", "charge"};
    static const char *t_vols[] = {"N° VOL", "TRAJET", "DÉPART", "DE", "VERS"};
    static const char *t_stats[] = {"CODE", "AÉROPORT", "VILLE", "DÉPARTS", "ARRIVÉES", "TOTAL"};
    static const char *t_charge[] = {"CODE", "AÉROPORT", "DÉPARTS", "ARRIVÉES", "TOTAL", "MAXIMUM", "ÉTAT"};
    GtkTreeViewColumn *colonne;
    GtkCellRenderer *barre;
    Shell *s;
    char iso[11], jour[11];

    fa = fenetre;
    onglets_ae = ui_onglets_attacher(fa, "ae", codes, 5);
    g_signal_connect(Wa("ae_notebook_onglets"), "switch-page", G_CALLBACK(onglet_montre), NULL);
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_admin), NULL);

    poser_liste("ae_table_liste", nouvelle_liste(), TITRES_LISTE, 8, -1, -1);
    poser_liste("ae_table_vols", gtk_list_store_new(V_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT), t_vols, 5, -1, -1);
    poser_liste("ae_table_stats", gtk_list_store_new(S_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT), t_stats, 6, -1, -1);
    ui_colonne(GTK_TREE_VIEW(Wa("ae_table_stats")), "ACTIVITÉ", S_PART, -1, 0, FALSE);
    colonne = gtk_tree_view_get_column(GTK_TREE_VIEW(Wa("ae_table_stats")), 6);
    barre = gtk_cell_renderer_progress_new();              /* petit graphique : une barre par aeroport */
    gtk_cell_layout_clear(GTK_CELL_LAYOUT(colonne));
    gtk_cell_layout_pack_start(GTK_CELL_LAYOUT(colonne), barre, TRUE);
    gtk_cell_layout_add_attribute(GTK_CELL_LAYOUT(colonne), barre, "value", S_PART);
    gtk_tree_view_column_set_min_width(colonne, 130);
    poser_liste("ae_table_charge", gtk_list_store_new(J_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING), t_charge, 7, J_ETAT, J_COUL);

    ui_indice(Wa("ae_entry_recherche"), "ID, code IATA ou ville");
    ui_indice(Wa("ae_entry_jour"), "jj/mm/aaaa");
    jour_iso(0, iso);
    iso_vers_texte(iso, jour);
    remplissage = TRUE;
    gtk_entry_set_text(GTK_ENTRY(Wa("ae_entry_jour")), jour);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("ae_combo_f_type")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("ae_combo_periode")), 0);
    remplissage = FALSE;

    ae_vider();
    tout_rafraichir();
    theme_ecouter(theme_change_ae);

    s = shell_de(fenetre);

    if (s != NULL)
    {
        suite_admin = s->montree;            /* on garde la fonction deja branchee */
        s->montree = page_montree;
    }
}

/* #####################################################################
 * 3. ESPACE PASSAGER
 * ##################################################################### */

void ae_espace_details(void)
{
    GtkTreeSelection *selection;
    GtkTreeModel *modele;
    GtkTreeIter ligne;
    aeroport a = {0};
    char *code;
    char jour[11], texte[60];
    int dep, arr;

    if (fe == NULL)
        return;

    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(We("ae_table_e_liste")));

    if (gtk_tree_selection_get_selected(selection, &modele, &ligne) == 0)
    {
        gtk_widget_hide(We("ae_carte_e_fiche"));
        return;
    }

    gtk_tree_model_get(modele, &ligne, 1, &code, -1);
    a = chercher_code(FICHIER_AEROPORTS, code);
    g_free(code);

    if (a.id == -1)
        return;

    label_ae(fe, "ae_stitre_e_nom", a.nom);
    label_ae(fe, "ae_val_e_code", a.code);
    label_ae(fe, "ae_val_e_ville", a.ville);
    label_ae(fe, "ae_val_e_pays", a.pays);
    label_ae(fe, "ae_val_e_type", a.type);
    label_ae(fe, "ae_val_e_statut", a.statut);
    jour_iso(0, jour);
    statistiques_aeroport(FICHIER_VOLS, FICHIER_AEROPORTS, a.code, jour, jour, &dep, &arr);
    snprintf(texte, sizeof(texte), "%d départ%s, %d arrivée%s", dep, dep > 1 ? "s" : "", arr, arr > 1 ? "s" : "");
    label_ae(fe, "ae_val_e_jour", texte);
    gtk_widget_show(We("ae_carte_e_fiche"));
}

void ae_espace_rechercher(void)              /* par ville ou par code IATA */
{
    GtkTreeView *vue;
    GtkTreeModel *modele;
    GtkTreeIter ligne;
    char *mot;
    char texte[60];
    int n;

    if (fe == NULL)
        return;

    vue = GTK_TREE_VIEW(We("ae_table_e_liste"));
    modele = gtk_tree_view_get_model(vue);
    mot = g_strdup(gtk_entry_get_text(GTK_ENTRY(We("ae_entry_e_mot"))));
    n = filtrer_aeroports(FICHIER_AEROPORTS, GTK_LIST_STORE(modele), mot, NULL, NULL);
    g_free(mot);

    if (n < 0)
        strcpy(texte, "Erreur de lecture de aeroports.txt");
    else if (n == 0)
        strcpy(texte, "Aucun aéroport trouvé");
    else
        snprintf(texte, sizeof(texte), "%d aéroport%s", n, n > 1 ? "s" : "");

    label_ae(fe, "ae_t2_e_compte", texte);

    if (gtk_tree_model_get_iter_first(modele, &ligne))
        gtk_tree_selection_select_iter(gtk_tree_view_get_selection(vue), &ligne);

    ae_espace_details();
}

static void fermeture_espace(GtkWidget *w, gpointer d)
{
    fe = NULL;
}

void ae_espace_ouvrir(GtkWidget *fenetre)
{
    static const int COLONNES[] = {1, 2, 3, 4};      /* code, nom, ville, pays ; le reste est dans la carte */
    GtkTreeView *vue;
    GtkListStore *liste = nouvelle_liste();
    int i;

    fe = fenetre;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(fermeture_espace), NULL);
    vue = GTK_TREE_VIEW(We("ae_table_e_liste"));

    for (i = 0; i < 4; i++)
        ui_colonne(vue, TITRES_LISTE[COLONNES[i]], COLONNES[i], -1, 0, i == 0);

    gtk_tree_view_set_model(vue, GTK_TREE_MODEL(liste));
    g_object_unref(liste);
    ui_indice(We("ae_entry_e_mot"), "Ville ou code IATA");
    ae_espace_rechercher();
}
