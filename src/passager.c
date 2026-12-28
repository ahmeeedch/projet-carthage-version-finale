/*
 * passager.c — module 1 « Gestion des passagers » · VERSION ENCADRANTS (un seul .c, un seul .h)
 *
 *   1. back                      lecture / écriture de passagers.txt
 *   2. espace authentification   connexion (users.txt) + fenêtre « Compte suspendu »
 *   3. espace administrateur     liste, fiche, statistiques, comptes bloqués
 *   4. espace passager           carte de fidélité + profil
 *
 * callbacks.c appelle les fonctions des parties 2, 3 et 4 ; elles appellent celles de la partie 1.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include <gdk/gdkkeysyms.h>
#include "passager.h"
#include "interface.h"
#include "support.h"
#include "ui_theme.h"
#include "ui_anim.h"
#include "ui_shell.h"
#include "vol.h"
#include "pont_reservations.h"
#include "personnel.h"
#include "avion.h"
#include "aeroport.h"

/* #####################################################################
 * 1. BACK : fonctions sur passagers.txt
 * ##################################################################### */

/* lit un passager dans le fichier ; renvoie 1 si la lecture a marche */
int lire(FILE *f, Passager *p)
{
    int n = fscanf(f, " %8[^;];%60[^;];%60[^;];%d/%d/%d;%c;%40[^;];%8[^;];%50[^;];%d;%d;%d;%200[^;];%d/%d/%d",
                   p->cin, p->nom, p->prenom, &p->naissance.jour, &p->naissance.mois, &p->naissance.annee,
                   &p->sexe, p->nationalite, p->tel, p->email, &p->newsletter, &p->points, &p->bloque,
                   p->motif, &p->date_blocage.jour, &p->date_blocage.mois, &p->date_blocage.annee);
    if (n == 17)
        return 1;
    else
        return 0;
}

/* ecrit un passager sur une ligne du fichier */
void ecrire(FILE *f, Passager p)
{
    fprintf(f, "%s;%s;%s;%02d/%02d/%04d;%c;%s;%s;%s;%d;%d;%d;%s;%02d/%02d/%04d\n",
            p.cin, p.nom, p.prenom, p.naissance.jour, p.naissance.mois, p.naissance.annee,
            p.sexe, p.nationalite, p.tel, p.email, p.newsletter, p.points, p.bloque,
            p.motif, p.date_blocage.jour, p.date_blocage.mois, p.date_blocage.annee);
}

/* ===================== administrateur ===================== */

Passager chercher_passager(char *filename, char *cin)
{
    Passager p;
    int tr = 0;
    FILE *f = fopen(filename, "r");
    if (f != NULL)
    {
        while (tr == 0 && lire(f, &p) == 1)
        {
            if (strcmp(p.cin, cin) == 0)
                tr = 1;
        }
        fclose(f);
    }
    if (tr == 0)
        strcpy(p.cin, "-1");
    return p;
}

int ajouter_passager(char *filename, Passager p)
{
    Passager x = chercher_passager(filename, p.cin);
    if (strcmp(x.cin, "-1") != 0)
        return 0;
    FILE *f = fopen(filename, "a");
    if (f != NULL)
    {
        ecrire(f, p);
        fclose(f);
        return 1;
    }
    else
        return -1;
}

int modifier_passager(char *filename, char *cin, Passager nouv)
{
    int tr = 0;
    Passager p;
    FILE *f = fopen(filename, "r");
    FILE *f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL)
    {
        if (f != NULL) fclose(f);
        if (f2 != NULL) fclose(f2);
        return -1;
    }
    strcpy(nouv.cin, cin);
    while (lire(f, &p) == 1)
    {
        if (strcmp(p.cin, cin) == 0)
        {
            ecrire(f2, nouv);
            tr = 1;
        }
        else
            ecrire(f2, p);
    }
    fclose(f);
    fclose(f2);
    if (tr == 1)
    {
        remove(filename);
        rename("nouv.txt", filename);
    }
    else
        remove("nouv.txt");
    return tr;
}

int supprimer_passager(char *filename, char *cin)
{
    int tr = 0;
    Passager p;
    FILE *f = fopen(filename, "r");
    FILE *f2 = fopen("nouv.txt", "w");
    if (f == NULL || f2 == NULL)
    {
        if (f != NULL) fclose(f);
        if (f2 != NULL) fclose(f2);
        return -1;
    }
    while (lire(f, &p) == 1)
    {
        if (strcmp(p.cin, cin) == 0)
            tr = 1;
        else
            ecrire(f2, p);
    }
    fclose(f);
    fclose(f2);
    if (tr == 1)
    {
        remove(filename);
        rename("nouv.txt", filename);
    }
    else
        remove("nouv.txt");
    return tr;
}

void afficher_un_passager(Passager p)
{
    printf("%s  %s %s  %02d/%02d/%04d  %c  %s  %d points  %s",
           p.cin, p.nom, p.prenom, p.naissance.jour, p.naissance.mois, p.naissance.annee,
           p.sexe, p.tel, p.points, nom_niveau(niveau_passager(p.points)));
    if (p.bloque == 1)
        printf("  BLOQUE");
    printf("\n");
}

int afficher_passagers(char *filename)
{
    Passager p;
    int n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (lire(f, &p) == 1)
    {
        afficher_un_passager(p);
        n++;
    }
    fclose(f);
    return n;
}

/* ===================== controles de saisie ===================== */

int cin_valide(char *cin)
{
    int i;
    if (strlen(cin) != 8)
        return 0;
    for (i = 0; i < 8; i++)
    {
        if (cin[i] < '0' || cin[i] > '9')
            return 0;
    }
    return 1;
}

Date date_du_jour(void)
{
    Date d;
    time_t t = time(NULL);
    struct tm *now = localtime(&t);
    d.jour = now->tm_mday;
    d.mois = now->tm_mon + 1;
    d.annee = now->tm_year + 1900;
    return d;
}

int calculer_age(Date n)
{
    Date auj = date_du_jour();
    int age = auj.annee - n.annee;
    if (auj.mois < n.mois)
        age--;
    else if (auj.mois == n.mois && auj.jour < n.jour)
        age--;
    return age;
}

int date_valide(Date d)
{
    int jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    Date auj = date_du_jour();
    if (d.annee % 4 == 0)
        jours[1] = 29;
    if (d.annee < 1900 || d.annee > auj.annee)
        return 0;
    if (d.mois < 1 || d.mois > 12)
        return 0;
    if (d.jour < 1 || d.jour > jours[d.mois - 1])
        return 0;
    if (calculer_age(d) < 0)
        return 0;
    return 1;
}

int verifier_passager(Passager p, char *message)
{
    int i;
    strcpy(message, "");
    if (cin_valide(p.cin) == 0)
    {
        strcpy(message, "CIN : 8 chiffres");
        return 0;
    }
    if (strlen(p.nom) == 0 || strlen(p.prenom) == 0)
    {
        strcpy(message, "Nom et prenom obligatoires");
        return 0;
    }
    for (i = 0; p.nom[i] != '\0'; i++)
    {
        if (isdigit(p.nom[i]) || p.nom[i] == ';')
        {
            strcpy(message, "Le nom ne doit pas contenir de chiffre");
            return 0;
        }
    }
    if (date_valide(p.naissance) == 0)
    {
        strcpy(message, "Date de naissance invalide");
        return 0;
    }
    if (p.sexe != 'H' && p.sexe != 'F')
    {
        strcpy(message, "Sexe : H ou F");
        return 0;
    }
    if (strlen(p.nationalite) == 0)
    {
        strcpy(message, "Nationalite obligatoire");
        return 0;
    }
    if (strlen(p.tel) != 8 || cin_valide(p.tel) == 0)
    {
        strcpy(message, "Telephone : 8 chiffres");
        return 0;
    }
    if (strchr(p.email, '@') == NULL || strchr(p.email, '.') == NULL)
    {
        strcpy(message, "Email invalide");
        return 0;
    }
    return 1;
}

/* ===================== recherche et tri ===================== */

int charger_passagers(char *filename, Passager t[], int max)
{
    int n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (n < max && lire(f, &t[n]) == 1)
        n++;
    fclose(f);
    return n;
}

/* met une chaine en minuscules dans une copie */
void minuscules(char *source, char *dest)
{
    int i;
    for (i = 0; source[i] != '\0'; i++)
        dest[i] = tolower(source[i]);
    dest[i] = '\0';
}

int rechercher_passagers(char *filename, char *mot, Passager r[])
{
    Passager p;
    int k = 0;
    char m[64], nom[61], prenom[61];
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    minuscules(mot, m);
    while (k < MAX_PASSAGERS && lire(f, &p) == 1)
    {
        minuscules(p.nom, nom);
        minuscules(p.prenom, prenom);
        if (strstr(nom, m) != NULL || strstr(prenom, m) != NULL || strstr(p.cin, m) != NULL)
        {
            r[k] = p;
            k++;
        }
    }
    fclose(f);
    return k;
}

/* tri a bulles sur le nom */
void trier_passagers_nom(Passager t[], int n, int croissant)
{
    int i, j, comparaison;
    Passager aux;
    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            comparaison = strcmp(t[j].nom, t[j + 1].nom);
            if ((croissant == 1 && comparaison > 0) || (croissant == 0 && comparaison < 0))
            {
                aux = t[j];
                t[j] = t[j + 1];
                t[j + 1] = aux;
            }
        }
    }
}

/* liste des nationalites differentes du fichier (pour la combo box dynamique) */
int nationalites_passagers(char *filename, char nat[][41], int max)
{
    Passager p;
    int n = 0, i, existe;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return 0;
    while (lire(f, &p) == 1)
    {
        existe = 0;
        for (i = 0; i < n; i++)
        {
            if (strcmp(nat[i], p.nationalite) == 0)
                existe = 1;
        }
        if (existe == 0 && n < max)
        {
            strcpy(nat[n], p.nationalite);
            n++;
        }
    }
    fclose(f);
    return n;
}

/* ===================== espace passager ===================== */

int modifier_coordonnees(char *filename, char *cin, char *tel, char *email, int newsletter)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") == 0)
        return 0;
    if (strlen(tel) != 8 || cin_valide(tel) == 0 || strchr(email, '@') == NULL)
        return 0;
    strcpy(p.tel, tel);
    strcpy(p.email, email);
    p.newsletter = newsletter;
    return modifier_passager(filename, cin, p);
}

/* ===================== fidelite ===================== */

int niveau_passager(int points)
{
    if (points >= 3000)
        return 3;
    else if (points >= 1500)
        return 2;
    else if (points >= 500)
        return 1;
    else
        return 0;
}

char *nom_niveau(int niveau)
{
    if (niveau == 1)
        return "Silver";
    else if (niveau == 2)
        return "Gold";
    else if (niveau == 3)
        return "Platinum";
    else
        return "Standard";
}

float remise_passager(char *filename, char *cin)
{
    Passager p = chercher_passager(filename, cin);
    int niveau;
    if (strcmp(p.cin, "-1") == 0)
        return 0;
    niveau = niveau_passager(p.points);
    if (niveau == 1)
        return 0.05;
    else if (niveau == 2)
        return 0.10;
    else if (niveau == 3)
        return 0.15;
    else
        return 0;
}

int crediter_points(char *filename, char *cin, float prix_dt)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") == 0 || prix_dt < 0)
        return 0;
    p.points = p.points + (int)(prix_dt / 10);
    return modifier_passager(filename, cin, p);
}

int debiter_points(char *filename, char *cin, float prix_dt)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") == 0 || prix_dt < 0)
        return 0;
    p.points = p.points - (int)(prix_dt / 10);
    if (p.points < 0)
        p.points = 0;
    return modifier_passager(filename, cin, p);
}

/* ===================== option 1 : statistiques ===================== */

int statistiques_age(char *filename, int nb[4])
{
    Passager p;
    int age, total = 0;
    FILE *f = fopen(filename, "r");
    nb[0] = 0;
    nb[1] = 0;
    nb[2] = 0;
    nb[3] = 0;
    if (f == NULL)
        return 0;
    while (lire(f, &p) == 1)
    {
        age = calculer_age(p.naissance);
        if (age < 18)
            nb[0]++;
        else if (age <= 30)
            nb[1]++;
        else if (age <= 50)
            nb[2]++;
        else
            nb[3]++;
        total++;
    }
    fclose(f);
    return total;
}

int statistiques_niveau(char *filename, int nb[4])
{
    Passager p;
    int total = 0;
    FILE *f = fopen(filename, "r");
    nb[0] = 0;
    nb[1] = 0;
    nb[2] = 0;
    nb[3] = 0;
    if (f == NULL)
        return 0;
    while (lire(f, &p) == 1)
    {
        nb[niveau_passager(p.points)]++;
        total++;
    }
    fclose(f);
    return total;
}

/* compte les reservations confirmees d'un passager dans le fichier du module 3 */
int compter_reservations(char *fichier_reservations, char *cin)
{
    char ligne[256], c[9];
    int n = 0;
    FILE *f = fopen(fichier_reservations, "r");
    if (f == NULL)
        return 0;
    while (fgets(ligne, 256, f) != NULL)
    {
        if (sscanf(ligne, "%*[^;];%8[^;]", c) == 1)
        {
            if (strcmp(c, cin) == 0 && strstr(ligne, "ANNULEE") == NULL)
                n++;
        }
    }
    fclose(f);
    return n;
}

static int numero_passager(char *cin, char *numero)
{
    char c[9], n[9];
    int trouve = 0;
    FILE *f = fopen(FICHIER_NUMEROS, "r");
    strcpy(numero, "-");
    if (f == NULL) return 0;
    while (trouve == 0 && fscanf(f, " %8[^;];%8s", c, n) == 2)
        if (strcmp(c, cin) == 0) { strcpy(numero, n); trouve = 1; }
    fclose(f);
    return trouve;
}

int classement_passagers(char *fichier_passagers, char *fichier_reservations, Passager top[], int nb_resa[], int max)
{
    char numero[9];
    Passager t[MAX_PASSAGERS], aux;
    int nb[MAX_PASSAGERS];
    int n, i, j, x, k = 0;
    n = charger_passagers(fichier_passagers, t, MAX_PASSAGERS);
    for (i = 0; i < n; i++)
    {
        numero_passager(t[i].cin, numero);
        nb[i] = compter_reservations(fichier_reservations, numero);
    }
    for (i = 0; i < n - 1; i++)
    {
        for (j = 0; j < n - 1 - i; j++)
        {
            if (nb[j] < nb[j + 1])
            {
                x = nb[j];
                nb[j] = nb[j + 1];
                nb[j + 1] = x;
                aux = t[j];
                t[j] = t[j + 1];
                t[j + 1] = aux;
            }
        }
    }
    for (i = 0; i < n && i < max; i++)
    {
        if (nb[i] > 0)
        {
            top[k] = t[i];
            nb_resa[k] = nb[i];
            k++;
        }
    }
    return k;
}
/* ===================== option 2 : blocage ===================== */

int est_bloque(char *filename, char *cin)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") != 0 && p.bloque == 1)
        return 1;
    else
        return 0;
}

int bloquer_passager(char *filename, char *cin, char *motif)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") == 0 || p.bloque == 1 || strlen(motif) == 0)
        return 0;
    p.bloque = 1;
    strcpy(p.motif, motif);
    p.date_blocage = date_du_jour();
    return modifier_passager(filename, cin, p);
}

int reactiver_passager(char *filename, char *cin)
{
    Passager p = chercher_passager(filename, cin);
    if (strcmp(p.cin, "-1") == 0 || p.bloque == 0)
        return 0;
    p.bloque = 0;
    strcpy(p.motif, "-");
    p.date_blocage.jour = 0;
    p.date_blocage.mois = 0;
    p.date_blocage.annee = 0;
    return modifier_passager(filename, cin, p);
}

/* #####################################################################
 * 2. ESPACE AUTHENTIFICATION
 * ##################################################################### */

/*
 * auth.c — espace AUTHENTIFICATION : écran de connexion + fenêtre « Compte suspendu »
 *
 * Le panneau bordeaux est un GtkFixed dessiné dans Glade :
 *   cnx_img_fond   GtkImage  fond_connexion_jour.png / _nuit.png (dégradé, cercles, trajectoire pâle)
 *   cnx_img_avion  GtkImage  un des 22 PNG avion_00..21.png (l'avion tourné de 5° en 5°)
 *   cnx_or_marque, cnx_blanc_bienvenue, cnx_blancp_slogan : GtkLabel posés sur l'image
 *
 * Animation « décollage » : à chaque image (16 ms), l'avion est déplacé le long de la
 * courbe avec gtk_fixed_move() et on choisit le PNG dont l'angle suit la trajectoire.
 * La partie déjà parcourue est repassée en doré vif par-dessus le fond (cairo).
 *
 * BRANCHEMENT SUR LES FICHIERS :
 *   users.txt     identifiant;mot_de_passe;role   -> verifier_utilisateur()
 *   passagers.txt la fiche du passager            -> chercher_passager() (passager.h)
 *   rôle admin -> window_admin · passager bloqué -> window_compte_bloque (motif + date)
 *   autre passager -> window_passager
 */

#define NB_AVIONS 22          /* avion_00.png = -70°, avion_21.png = +35° */

static GtkWidget *fen_cnx = NULL, *fen_bloque = NULL;
static GdkPixbuf *avions[NB_AVIONS], *fond_jour = NULL, *fond_nuit = NULL;
static double avion_t = 0;
static guint avion_id = 0;
static int avion_image = -1;
static gboolean en_cours = FALSE;

static GtkWidget *Wc(const char *nom) { return ui_w(fen_cnx, nom); }

/* ---------- lecture de users.txt ----------
 * À REMPLACER par la fonction de ton auth.c (même rôle : identifiant + mot de passe -> rôle).
 * Format provisoire, une ligne par compte :  identifiant;mot_de_passe;role
 */
int verifier_utilisateur(char *filename, char *login, char *mdp, char *role)
{
    char id[32], mp[32], r[16];
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return -1;
    while (fscanf(f, " %31[^;];%31[^;];%15[^\n]", id, mp, r) == 3)
    {
        if (strcmp(id, login) == 0 && strcmp(mp, mdp) == 0)
        {
            strcpy(role, r);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* même courbe que outils/generer_png.c (Bézier quadratique sur un panneau W x H) */
static void point_courbe(double t, double *x, double *y, double *angle)
{
    const double Wp = 380, Hp = 540;
    double x0 = 34, y0 = Hp - 150, x1 = Wp * 0.50, y1 = Hp * 0.12, x2 = Wp - 44, y2 = 150, u = 1 - t;
    *x = u * u * x0 + 2 * u * t * x1 + t * t * x2;
    *y = u * u * y0 + 2 * u * t * y1 + t * t * y2;
    *angle = atan2(2 * u * (y1 - y0) + 2 * t * (y2 - y1), 2 * u * (x1 - x0) + 2 * t * (x2 - x1));
}

static double avion_progression(void)    /* accélère puis ralentit (ease-in-out) */
{
    return avion_t < 0.5 ? 4 * avion_t * avion_t * avion_t : 1 - pow(-2 * avion_t + 2, 3) / 2;
}

/* trajectoire déjà parcourue, dessinée APRÈS le PNG de fond (connect_after) */
static gboolean trace_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    static const double tirets[] = {2.0, 7.0};
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(e->window);
    double x, y, ang, t, fin = avion_progression();
    gtk_widget_get_allocation(w, &a);
    gdk_cairo_region(cr, e->region);
    cairo_clip(cr);
    cairo_translate(cr, a.x, a.y);
    cairo_set_line_width(cr, 1.6);
    cairo_set_dash(cr, tirets, 2, 0);
    for (t = 0; t <= fin + 0.0001; t += 0.02) {
        point_courbe(t, &x, &y, &ang);
        if (t == 0) cairo_move_to(cr, x, y); else cairo_line_to(cr, x, y);
    }
    cairo_set_source_rgba(cr, 0.92, 0.80, 0.55, 0.85);
    cairo_stroke(cr);
    cairo_destroy(cr);
    return FALSE;
}

static void avion_placer(void)
{
    double x, y, ang;
    int k;
    point_courbe(avion_progression(), &x, &y, &ang);
    k = (int) lround((ang * 180.0 / M_PI + 70.0) / 5.0);
    k = CLAMP(k, 0, NB_AVIONS - 1);
    if (k != avion_image && avions[k] != NULL) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(Wc("cnx_img_avion")), avions[k]);
        avion_image = k;
    }
    gtk_fixed_move(GTK_FIXED(Wc("cnx_fixed_panneau")), Wc("cnx_img_avion"), (int) x - 22, (int) y - 22);
    gtk_widget_queue_draw(Wc("cnx_img_fond"));
}

static gboolean avion_tick(gpointer d)
{
    avion_t += 1.0 / 130;                       /* ≈ 2 secondes de vol */
    if (avion_t >= 1) { avion_t = 1; avion_id = 0; avion_placer(); return FALSE; }
    avion_placer();
    return TRUE;
}

static void avion_decoller(void)
{
    avion_t = 0;
    avion_placer();
    if (avion_id == 0) avion_id = g_timeout_add(16, avion_tick, NULL);
}

static void theme_change_cnx(void)                  /* le panneau a sa version Nuit */
{
    GdkPixbuf *p = theme_est_nuit() ? fond_nuit : fond_jour;
    if (fen_cnx != NULL && p != NULL) gtk_image_set_from_pixbuf(GTK_IMAGE(Wc("cnx_img_fond")), p);
}

static void afficher_comptes(char *filename);
void connexion_ouvrir(void)
{
    int i;
    char nom[32];

    fen_cnx = create_window_connexion();
    ui_habiller(fen_cnx);

    for (i = 0; i < NB_AVIONS; i++) {
        g_snprintf(nom, sizeof nom, "avion_%02d.png", i);
        avions[i] = create_pixbuf(nom);
    }
    fond_jour = create_pixbuf("fond_connexion_jour.png");
    fond_nuit = create_pixbuf("fond_connexion_nuit.png");
    theme_change_cnx();
    theme_ecouter(theme_change_cnx);
    g_signal_connect_after(Wc("cnx_img_fond"), "expose-event", G_CALLBACK(trace_expose), NULL);

    ui_indice(Wc("cnx_entry_login"), "admin ou votre CIN");
    afficher_comptes(FICHIER_USERS);
    gtk_widget_show(fen_cnx);
    gtk_widget_grab_focus(Wc("cnx_entry_login"));
    anim_titre(Wc("cnx_titre_connexion"), "Connexion");
    avion_decoller();
}

/* affiche les 4 premiers comptes de users.txt en bas de la fenetre (demonstration) */
static void afficher_comptes(char *filename)
{
    char ligne[128], login[32], mdp[32], role[20], une[100], texte[500] = "Comptes de test :";
    int i, n = 0;
    FILE *f = fopen(filename, "r");
    if (f == NULL)
        return;
    while (n < 4 && fgets(ligne, sizeof ligne, f) != NULL)
    {
        for (i = 0; ligne[i] != '\0'; i++)      /* remplace les ; par des espaces */
            if (ligne[i] == ';')
                ligne[i] = ' ';
        if (sscanf(ligne, "%31s %31s %19s", login, mdp, role) == 3)
        {
            sprintf(une, "\n%-9s %-9s %s", login, mdp, role);
            strcat(texte, une);
            n++;
        }
    }
    fclose(f);
    gtk_label_set_text(GTK_LABEL(Wc("cnx_mono_essais")), texte);
}

void connexion_revenir(void)
{
    if (fen_cnx == NULL) return;
    gtk_entry_set_text(GTK_ENTRY(Wc("cnx_entry_mdp")), "");
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), "");
    gtk_widget_show(fen_cnx);
    gtk_window_present(GTK_WINDOW(fen_cnx));
    gtk_widget_grab_focus(Wc("cnx_entry_login"));
    anim_titre(Wc("cnx_titre_connexion"), "Connexion");
    avion_decoller();
}

void connexion_focus_mdp(void) { gtk_widget_grab_focus(Wc("cnx_entry_mdp")); }

static void erreur(const char *message, const char *champ)
{
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), message);
    ui_marquer_erreur(Wc(champ));
    anim_secouer(fen_cnx);
}

/* ouverture différée de 350 ms : on voit le bouton s'enfoncer avant le changement de fenêtre */
static gboolean ouvrir_espace(gpointer data)
{
    char *identifiant = data;              /* NULL = administrateur */
    if (identifiant == NULL) admin_ouvrir();
    else { espace_ouvrir(identifiant); g_free(identifiant); }
    gtk_widget_hide(fen_cnx);
    en_cours = FALSE;
    return FALSE;
}

/* ---------- fenêtre Compte suspendu ---------- */

static void bloque_afficher(Passager p)
{
    char date[16];
    fen_bloque = create_window_compte_bloque();
    ui_habiller(fen_bloque);
    gtk_window_set_transient_for(GTK_WINDOW(fen_bloque), GTK_WINDOW(fen_cnx));
    /* motif et date de blocage lus dans passagers.txt */
    g_snprintf(date, sizeof date, "%02d/%02d/%04d", p.date_blocage.jour, p.date_blocage.mois, p.date_blocage.annee);
    gtk_label_set_text(GTK_LABEL(ui_w(fen_bloque, "blq_val_motif")), p.motif);
    gtk_label_set_text(GTK_LABEL(ui_w(fen_bloque, "blq_val_date")), date);
    gtk_widget_show(fen_bloque);
    gtk_window_set_focus(GTK_WINDOW(fen_bloque), NULL);
    anim_titre(ui_w(fen_bloque, "blq_titreerr_titre"), "Compte suspendu");
}

void bloque_fermer(void)
{
    if (fen_bloque != NULL) gtk_widget_destroy(fen_bloque);
    fen_bloque = NULL;
    connexion_revenir();
}

/* ---------- validation ---------- */

static Shell *shell_pn = NULL;

void personnel_ouvrir(char *login)
{
    static const char *codes[] = {"pl", "vo", "pr", "av"};
    static const char *sous[] = {"Vos vols confirmés et vos heures de vol",
                                 "Vols à venir qui recherchent votre poste",
                                 "Identité et coordonnées", "Recherche d'un avion"};
    char nom[80], ini[3];
    Membre m = chercher_membre(FICHIER_PERSONNEL, login);
    GtkWidget *fen = create_window_personnel();

    ui_habiller(fen);
    sprintf(nom, "%s %s", m.prenom, m.nom);
    sprintf(ini, "%c%c", m.prenom[0], m.nom[0]);
    shell_pn = shell_attacher(fen, "epn", codes, sous, 4, nom, ini);
    per_espace_ouvrir(fen, login);
    av_espace_ouvrir(fen);
    shell_montrer(shell_pn);
}

void personnel_fermer(void)
{
    if (shell_pn == NULL) return;
    shell_liberer(shell_pn);
    shell_pn = NULL;
    connexion_revenir();
}
void connexion_valider(void)
{
    char login[32], mdp[32], role[16];
    Passager p;
    int r;

    if (en_cours) return;
    g_strlcpy(login, gtk_entry_get_text(GTK_ENTRY(Wc("cnx_entry_login"))), sizeof login);
    g_strlcpy(mdp, gtk_entry_get_text(GTK_ENTRY(Wc("cnx_entry_mdp"))), sizeof mdp);
    g_strstrip(login);
    gtk_entry_set_text(GTK_ENTRY(Wc("cnx_entry_mdp")), "");

    if (login[0] == '\0' || mdp[0] == '\0') {
        erreur("Saisissez votre identifiant et votre mot de passe.", login[0] ? "cnx_entry_mdp" : "cnx_entry_login");
        return;
    }
    r = verifier_utilisateur(FICHIER_USERS, login, mdp, role);       /* 1. le compte existe-t-il ? */
    if (r == -1) { erreur("Fichier users.txt introuvable (lancer depuis la racine du projet).", "cnx_entry_login"); return; }
    if (r == 0)  { erreur("Identifiant ou mot de passe incorrect.", "cnx_entry_mdp"); return; }
    gtk_label_set_text(GTK_LABEL(Wc("cnx_err_message")), "");

    if (strcmp(role, "admin") == 0) {                                  /* 2. administrateur */
        en_cours = TRUE;
        g_timeout_add(350, ouvrir_espace, NULL);
        return;
    }
    p = chercher_passager(FICHIER_PASSAGERS, login); 
    if (strcmp(role, "personnel") == 0) {
        if (strcmp(chercher_membre(FICHIER_PERSONNEL, login).matricule, "-1") == 0) {
            erreur("Aucune fiche pour ce matricule.", "cnx_entry_login");
            return;
        }
        personnel_ouvrir(login);
        gtk_widget_hide(fen_cnx);
        return;
    }                  /* 3. passager : sa fiche */
    if (strcmp(p.cin, "-1") == 0) { erreur("Aucune fiche passager pour cet identifiant.", "cnx_entry_login"); return; }
    if (p.bloque == 1) { bloque_afficher(p); return; }                 /* 4. compte suspendu */
    en_cours = TRUE;
    g_timeout_add(350, ouvrir_espace, g_strdup(login));
}

/* #####################################################################
 * 3. ESPACE ADMINISTRATEUR
 * ##################################################################### */

/*
 * espace_admin.c — espace ADMINISTRATEUR du module 1 : liste, fiche, statistiques, comptes bloqués
 *
 * Tous les widgets viennent de Glade (fenêtre window_admin) ; on les récupère
 * par leur nom avec Wa("pas_...") = lookup_widget().
 * Les données viennent de passagers.txt par les fonctions du back (passager.h) :
 *   liste          rechercher_passagers + filtre nationalité + trier_passagers_nom
 *   fiche          chercher_passager, verifier_passager, ajouter_passager, modifier_passager,
 *                  supprimer_passager
 *   statistiques   statistiques_age, statistiques_niveau, classement_passagers
 *   comptes        bloquer_passager, reactiver_passager
 */

static GtkWidget *fen_adm = NULL;
static Shell *shell_adm = NULL;
static gboolean tri_croissant = TRUE;

static GtkWidget *Wa(const char *nom) { return ui_w(fen_adm, nom); }
static void toast_adm(gboolean ok, const char *txt) { anim_toast(&shell_adm->toast, ok, txt); }

#define MAX_NATIONALITES 40

static Passager tab_adm[MAX_PASSAGERS];   /* static : trop gros pour la pile d'une fonction */

/* copie un champ texte en retirant les espaces au début et à la fin (g_strstrip) */
static void texte_de(const char *champ, char *dest, size_t taille)
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(Wa(champ))), taille);
    g_strstrip(dest);
}

/* champ obligatoire vide : bord rouge + message ; renvoie TRUE s'il est rempli */
static gboolean rempli(const char *champ, const char *texte, const char *nom)
{
    char m[96];
    if (texte[0] != '\0') return TRUE;
    ui_marquer_erreur(Wa(champ));
    g_snprintf(m, sizeof m, "Le champ « %s » est obligatoire", nom);
    toast_adm(FALSE, m);
    return FALSE;
}

/* le ; sépare les champs dans passagers.txt : il est interdit dans un texte */
static gboolean sans_point_virgule(const char *champ, const char *texte)
{
    if (strchr(texte, ';') == NULL) return TRUE;
    ui_marquer_erreur(Wa(champ));
    toast_adm(FALSE, "Le caractère « ; » n'est pas autorisé");
    return FALSE;
}

/* choisit dans une combo box la ligne dont le texte est « texte » (sinon la dernière : « Autre ») */
static void combo_choisir(GtkComboBox *c, const char *texte)
{
    GtkTreeModel *m = gtk_combo_box_get_model(c);
    GtkTreeIter it;
    gchar *t;
    int i = 0, trouve = -1;
    gboolean ok = gtk_tree_model_get_iter_first(m, &it);
    while (ok) {
        gtk_tree_model_get(m, &it, 0, &t, -1);
        if (trouve < 0 && t != NULL && strcmp(t, texte) == 0) trouve = i;
        g_free(t);
        i++;
        ok = gtk_tree_model_iter_next(m, &it);
    }
    gtk_combo_box_set_active(c, trouve >= 0 ? trouve : i - 1);
}

static void date_texte(Date d, char *out, size_t taille)
{
    g_snprintf(out, taille, "%02d/%02d/%04d", d.jour, d.mois, d.annee);
}

static void bloques_rafraichir(void);
static void filtre_nationalites_remplir(void);

/* =====================================================================
 * Onglets « segmentés » : une pastille glisse sous l'onglet actif
 * ===================================================================== */

static const char *ONGLETS[] = {"pas_onglet_liste", "pas_onglet_fiche", "pas_onglet_stats", "pas_onglet_bloques"};

static struct {
    int actif, x0, w0, x1, w1, px, pw, etape;
    guint anim;
} ong;

static void stats_animer(void);

static void onglet_position(int i, int *x, int *w)
{
    GtkAllocation a, b;
    gtk_widget_get_allocation(Wa(ONGLETS[i]), &a);
    gtk_widget_get_allocation(Wa("pas_piste_onglets"), &b);
    *x = a.x - b.x;
    *w = a.width;
}

static gboolean piste_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(e->window);
    gtk_widget_get_allocation(w, &a);
    ui_arrondi(cr, a.x, a.y, a.width, a.height, a.height / 2.0);
    ui_source(cr, C_SURFACE2, 1);
    cairo_fill(cr);
    if (ong.pw > 0) {
        double x = a.x + ong.px + 1, y = a.y + 4, ww = ong.pw - 2, h = a.height - 8;
        cairo_set_source_rgba(cr, 0.15, 0.05, 0.08, theme_est_nuit() ? 0.3 : 0.08);
        ui_arrondi(cr, x, y + 1.5, ww, h, h / 2);
        cairo_fill(cr);
        ui_arrondi(cr, x, y, ww, h, h / 2);
        ui_source(cr, theme_est_nuit() ? C_LIGNE : C_SURFACE, 1);
        cairo_fill(cr);
    }
    cairo_destroy(cr);
    return FALSE;
}

static gboolean pastille_tick(gpointer data)
{
    double t = 1 - pow(1 - ++ong.etape / 15.0, 3);
    ong.px = ong.x0 + (int) ((ong.x1 - ong.x0) * t);
    ong.pw = ong.w0 + (int) ((ong.w1 - ong.w0) * t);
    gtk_widget_queue_draw(Wa("pas_piste_onglets"));
    if (ong.etape >= 15) { ong.anim = 0; return FALSE; }
    return TRUE;
}

static void onglets_activer(int i)
{
    if (i < 0 || i > 3) return;
    gtk_widget_set_state(Wa(ONGLETS[ong.actif]), GTK_STATE_NORMAL);
    ong.actif = i;
    gtk_widget_set_state(Wa(ONGLETS[i]), GTK_STATE_SELECTED);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(Wa("pas_notebook_onglets")), i);
    if (ong.anim) g_source_remove(ong.anim);
    ong.x0 = ong.px;
    ong.w0 = ong.pw;
    onglet_position(i, &ong.x1, &ong.w1);
    ong.etape = 0;
    ong.anim = g_timeout_add(16, pastille_tick, NULL);
    if (i == 2) stats_animer();
}

static void piste_alloc(GtkWidget *w, GtkAllocation *a, gpointer d)
{
    if (ong.anim == 0) onglet_position(ong.actif, &ong.px, &ong.pw);
}

void admin_onglet(GtkWidget *onglet)
{
    onglets_activer(GPOINTER_TO_INT(g_object_get_data(G_OBJECT(onglet), "index")));
}

/* =====================================================================
 * Liste
 * ===================================================================== */

enum { L_CIN, L_NOM, L_PRENOM, L_NAISS, L_NAT, L_POINTS, L_NIVEAU, L_NIV_COUL, L_STATUT, L_STAT_COUL, L_N };

/*
 * Liste : 1. les passagers qui contiennent le mot cherché (mot vide = tous)
 *         2. tri par nom (croissant ou décroissant)
 *         3. filtre par nationalité (combo box dynamique)
 *         4. une ligne du GtkListStore par passager gardé
 */
static void liste_rafraichir(void)
{
    GtkListStore *st = gtk_list_store_new(L_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING);
    GtkTreeIter it;
    char mot[64], naiss[16], pts[24], compte[64];
    gchar *nat = NULL;
    int n, i, nv, k = 0;

    texte_de("pas_entry_recherche", mot, sizeof mot);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(Wa("pas_combo_f_nat"))) > 0)      /* 0 = « Toutes » */
        nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa("pas_combo_f_nat")));

    n = rechercher_passagers(FICHIER_PASSAGERS, mot, tab_adm);
    trier_passagers_nom(tab_adm, n, tri_croissant ? 1 : 0);
    for (i = 0; i < n; i++) {
        Passager p = tab_adm[i];
        if (nat != NULL && strcmp(p.nationalite, nat) != 0) continue;
        nv = niveau_passager(p.points);
        date_texte(p.naissance, naiss, sizeof naiss);
        ui_milliers(p.points, pts, sizeof pts);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, L_CIN, p.cin, L_NOM, p.nom, L_PRENOM, p.prenom, L_NAISS, naiss,
                           L_NAT, p.nationalite, L_POINTS, pts,
                           L_NIVEAU, nom_niveau(nv), L_NIV_COUL, theme_couleur_niveau(nv),
                           L_STATUT, p.bloque ? "Bloqué" : "Actif",
                           L_STAT_COUL, theme_couleur(p.bloque ? C_ERREUR : C_SUCCES), -1);
        k++;
    }
    g_free(nat);
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("pas_table_liste")), GTK_TREE_MODEL(st));
    g_object_unref(st);
    if (k == 0) g_strlcpy(compte, "Aucun passager", sizeof compte);
    else g_snprintf(compte, sizeof compte, "%d passager%s", k, k > 1 ? "s" : "");
    gtk_label_set_text(GTK_LABEL(Wa("pas_t2_compte")), compte);
    ui_renommer(Wa("pas_btn_tri_asc"), tri_croissant ? "ca-btn-actif" : "ca-btn");
    ui_renommer(Wa("pas_btn_tri_desc"), tri_croissant ? "ca-btn" : "ca-btn-actif");
}

void admin_recherche(void)
{
    liste_rafraichir();                                       /* le mot est relu dans liste_rafraichir() */
}

void admin_trier(gboolean croissant) { tri_croissant = croissant; liste_rafraichir(); }

/* =====================================================================
 * Combo box DYNAMIQUE : filtre « Nationalité » (pas_combo_f_nat)
 * Dans Glade sa liste est VIDE ; c'est ce code qui la remplit, à l'ouverture
 * de la fenêtre. Comparer avec pas_combo_nationalite (STATIQUE) : sa liste
 * est écrite une fois pour toutes dans la propriété « Éléments » de Glade.
 * ===================================================================== */

static void filtre_nationalites_remplir(void)
{
    GtkComboBox *c = GTK_COMBO_BOX(Wa("pas_combo_f_nat"));
    GtkTreeModel *m = gtk_combo_box_get_model(c);
    char nat[MAX_NATIONALITES][41];
    gchar *avant = gtk_combo_box_get_active_text(c);           /* choix actuel, gardé si possible */
    int n, i, garder = 0;

    gtk_list_store_clear(GTK_LIST_STORE(m));                  /* 1. vider l'ancienne liste      */
    gtk_combo_box_append_text(c, "Toutes les nationalités");  /* 2. la ligne fixe du filtre     */
    n = nationalites_passagers(FICHIER_PASSAGERS, nat, MAX_NATIONALITES);   /* 3. lues dans le fichier */
    for (i = 0; i < n; i++) {
        gtk_combo_box_append_text(c, nat[i]);
        if (avant != NULL && strcmp(avant, nat[i]) == 0) garder = i + 1;
    }
    g_free(avant);
    gtk_combo_box_set_active(c, garder);                      /* 4. « Toutes » ou l'ancien choix */
}

void admin_filtre_nationalite(void)
{
    gchar *nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa("pas_combo_f_nat")));  /* texte choisi (à libérer) */
    if (nat == NULL) return;                                  /* pendant le remplissage : rien de choisi */
    g_free(nat);
    liste_rafraichir();
}

/* =====================================================================
 * Fiche (ajouter / modifier)
 * ===================================================================== */

static gboolean mode_modification(void) { return !gtk_widget_get_sensitive(Wa("pas_entry_cin")); }

void admin_vider(void)
{
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_cin")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_nom")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_prenom")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_tel")), "");
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_email")), "");
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_jour")), 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_mois")), 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_annee")), 2000);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("pas_coche_homme")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("pas_coche_newsletter")), FALSE);
    gtk_combo_box_set_active(GTK_COMBO_BOX(Wa("pas_combo_nationalite")), 0);
    gtk_widget_set_sensitive(Wa("pas_entry_cin"), TRUE);
    gtk_widget_hide(Wa("pas_align_infos"));
    ui_bouton_actif(Wa("pas_btnd_supprimer"), FALSE);          /* rien à supprimer tant qu'aucune fiche n'est ouverte */
    gtk_label_set_text(GTK_LABEL(Wa("pas_stitre_fiche")), "Nouveau passager");
    gtk_label_set_text(GTK_LABEL(Wa("pas_t2_fiche")), "Tous les champs sont obligatoires, sauf la newsletter.");
}

void admin_nouveau(void) { admin_vider(); onglets_activer(1); gtk_widget_grab_focus(Wa("pas_entry_cin")); }

/* remplit la fiche avec le passager de ce CIN (mode modification : CIN grisé) */
static void fiche_charger(char *cin)
{
    Passager p = chercher_passager(FICHIER_PASSAGERS, cin);
    char txt[128], pts[24];
    gchar *maj;

    if (strcmp(p.cin, "-1") == 0) { toast_adm(FALSE, "Passager introuvable dans passagers.txt"); return; }
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_cin")), p.cin);
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_nom")), p.nom);
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_prenom")), p.prenom);
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_tel")), p.tel);
    gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_email")), p.email);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_jour")), p.naissance.jour);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_mois")), p.naissance.mois);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(Wa("pas_spin_annee")), p.naissance.annee);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa(p.sexe == 'F' ? "pas_coche_femme" : "pas_coche_homme")), TRUE);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(Wa("pas_coche_newsletter")), p.newsletter);
    combo_choisir(GTK_COMBO_BOX(Wa("pas_combo_nationalite")), p.nationalite);

    gtk_widget_set_sensitive(Wa("pas_entry_cin"), FALSE);     /* la clé ne change pas en modification */
    maj = g_utf8_strup(nom_niveau(niveau_passager(p.points)), -1);
    gtk_label_set_text(GTK_LABEL(Wa("pas_chiptxt_niveau")), maj);
    g_free(maj);
    ui_milliers(p.points, pts, sizeof pts);
    g_snprintf(txt, sizeof txt, "%s PTS", pts);
    gtk_label_set_text(GTK_LABEL(Wa("pas_chiptxt_points")), txt);
    gtk_label_set_text(GTK_LABEL(Wa("pas_chiptxt_statut")), p.bloque ? "BLOQUÉ" : "ACTIF");
    ui_renommer(Wa("pas_chipok_statut"), p.bloque ? "ca-chip-err" : "ca-chip-ok");
    gtk_widget_show(Wa("pas_align_infos"));
    ui_bouton_actif(Wa("pas_btnd_supprimer"), TRUE);
    g_snprintf(txt, sizeof txt, "%s %s", p.prenom, p.nom);
    gtk_label_set_text(GTK_LABEL(Wa("pas_stitre_fiche")), txt);
    gtk_label_set_text(GTK_LABEL(Wa("pas_t2_fiche")), "Le CIN ne peut pas être modifié. « Vider » pour une nouvelle fiche.");
}

/* double-clic sur une ligne de la liste : CIN de la ligne -> fiche */
void admin_ligne_activee(GtkTreePath *chemin)
{
    GtkTreeModel *m = gtk_tree_view_get_model(GTK_TREE_VIEW(Wa("pas_table_liste")));
    GtkTreeIter it;
    gchar *cin;
    if (!gtk_tree_model_get_iter(m, &it, chemin)) return;
    gtk_tree_model_get(m, &it, L_CIN, &cin, -1);
    fiche_charger(cin);
    g_free(cin);
    onglets_activer(1);
}

/* message du back -> champ à marquer en rouge */
static void marquer_selon_message(const char *msg)
{
    if (strncmp(msg, "CIN", 3) == 0) ui_marquer_erreur(Wa("pas_entry_cin"));
    else if (strncmp(msg, "Nom", 3) == 0 || strncmp(msg, "Le nom", 6) == 0) ui_marquer_erreur(Wa("pas_entry_nom"));
    else if (strncmp(msg, "Telephone", 9) == 0) ui_marquer_erreur(Wa("pas_entry_tel"));
    else if (strncmp(msg, "Email", 5) == 0) ui_marquer_erreur(Wa("pas_entry_email"));
    else if (strncmp(msg, "Date", 4) == 0) gtk_widget_grab_focus(Wa("pas_spin_jour"));
}

/*
 * Bouton « Enregistrer » :
 *   1. lire chaque widget de la fiche dans un Passager p
 *   2. verifier_passager(p, message) : règles du back (8 chiffres, date réelle, e-mail...)
 *   3. CIN actif  -> ajouter_passager   (0 = CIN déjà utilisé)
 *      CIN grisé  -> modifier_passager  (points, blocage et motif recopiés de l'ancienne fiche)
 */
void admin_enregistrer(void)
{
    char cin[16], nom[64], prenom[64], tel[16], email[64], message[100], m[200];
    Passager p, ancien;
    gchar *nat;
    int r;

    texte_de("pas_entry_cin", cin, sizeof cin);
    texte_de("pas_entry_nom", nom, sizeof nom);
    texte_de("pas_entry_prenom", prenom, sizeof prenom);
    texte_de("pas_entry_tel", tel, sizeof tel);
    texte_de("pas_entry_email", email, sizeof email);
    if (!rempli("pas_entry_cin", cin, "CIN") || !rempli("pas_entry_nom", nom, "Nom")
        || !rempli("pas_entry_prenom", prenom, "Prénom") || !rempli("pas_entry_tel", tel, "Téléphone")
        || !rempli("pas_entry_email", email, "E-mail"))
        return;
    if (!sans_point_virgule("pas_entry_nom", nom) || !sans_point_virgule("pas_entry_prenom", prenom)
        || !sans_point_virgule("pas_entry_email", email))
        return;
    if (strlen(cin) > 8) { ui_marquer_erreur(Wa("pas_entry_cin")); toast_adm(FALSE, "CIN : 8 chiffres"); return; }
    if (strlen(tel) > 8) { ui_marquer_erreur(Wa("pas_entry_tel")); toast_adm(FALSE, "Telephone : 8 chiffres"); return; }

    memset(&p, 0, sizeof p);                                  /* 1. formulaire -> structure */
    g_strlcpy(p.cin, cin, sizeof p.cin);
    g_strlcpy(p.nom, nom, sizeof p.nom);
    g_strlcpy(p.prenom, prenom, sizeof p.prenom);
    g_strlcpy(p.tel, tel, sizeof p.tel);
    g_strlcpy(p.email, email, sizeof p.email);
    p.naissance.jour = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa("pas_spin_jour")));    /* spin */
    p.naissance.mois = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa("pas_spin_mois")));
    p.naissance.annee = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(Wa("pas_spin_annee")));
    p.sexe = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa("pas_coche_femme"))) ? 'F' : 'H';  /* radio */
    p.newsletter = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(Wa("pas_coche_newsletter")));  /* case */
    nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(Wa("pas_combo_nationalite")));          /* combo STATIQUE */
    g_strlcpy(p.nationalite, nat ? nat : "", sizeof p.nationalite);
    g_free(nat);

    if (!verifier_passager(p, message)) {                     /* 2. contrôles du back */
        marquer_selon_message(message);
        toast_adm(FALSE, message);
        return;
    }

    if (mode_modification()) {                                /* 3a. modification */
        ancien = chercher_passager(FICHIER_PASSAGERS, cin);
        if (strcmp(ancien.cin, "-1") == 0) { toast_adm(FALSE, "Ce passager n'existe plus dans le fichier"); return; }
        p.points = ancien.points;
        p.bloque = ancien.bloque;
        strcpy(p.motif, ancien.motif);
        p.date_blocage = ancien.date_blocage;
        r = modifier_passager(FICHIER_PASSAGERS, cin, p);
        if (r == 1) {
            g_snprintf(m, sizeof m, "Fiche de %s %s mise à jour", prenom, nom);
            toast_adm(TRUE, m);
            fiche_charger(cin);
        } else toast_adm(FALSE, r == 0 ? "Passager introuvable" : "Erreur d'accès à passagers.txt");
    } else {                                                  /* 3b. ajout */
        p.points = 0;
        p.bloque = 0;
        strcpy(p.motif, "-");
        p.date_blocage.jour = p.date_blocage.mois = p.date_blocage.annee = 0;
        r = ajouter_passager(FICHIER_PASSAGERS, p);
        if (r == 1) {
            g_snprintf(m, sizeof m, "%s %s ajouté(e)", prenom, nom);
            toast_adm(TRUE, m);
            admin_vider();
        } else if (r == 0) {
            ui_marquer_erreur(Wa("pas_entry_cin"));
            toast_adm(FALSE, "Ce CIN est déjà utilisé");
            return;
        } else { toast_adm(FALSE, "Erreur d'accès à passagers.txt"); return; }
    }
    filtre_nationalites_remplir();                            /* une nouvelle nationalité apparaît */
    liste_rafraichir();
    bloques_rafraichir();
}

void admin_supprimer(void)
{
    GtkWidget *dlg;
    int r;
    char cin[16], m[160];
    if (!mode_modification()) { toast_adm(FALSE, "Ouvrez d'abord une fiche (double-clic dans la liste)"); return; }
    g_strlcpy(cin, gtk_entry_get_text(GTK_ENTRY(Wa("pas_entry_cin"))), sizeof cin);
    dlg = gtk_message_dialog_new(GTK_WINDOW(fen_adm), GTK_DIALOG_MODAL, GTK_MESSAGE_OTHER, GTK_BUTTONS_NONE,
                                 "Supprimer définitivement %s %s ?", gtk_entry_get_text(GTK_ENTRY(Wa("pas_entry_prenom"))),
                                 gtk_entry_get_text(GTK_ENTRY(Wa("pas_entry_nom"))));
    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(dlg), "Sa fiche sera effacée de passagers.txt.");
    gtk_window_set_title(GTK_WINDOW(dlg), "Confirmation");
    gtk_container_set_border_width(GTK_CONTAINER(dlg), 12);
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dlg), "Annuler", GTK_RESPONSE_NO), "ca-btn-fantome");
    ui_bouton_style(gtk_dialog_add_button(GTK_DIALOG(dlg), "Supprimer", GTK_RESPONSE_YES), "ca-btn-danger");
    gtk_dialog_set_default_response(GTK_DIALOG(dlg), GTK_RESPONSE_NO);
    r = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if (r != GTK_RESPONSE_YES) return;

    r = supprimer_passager(FICHIER_PASSAGERS, cin);
    if (r != 1) { toast_adm(FALSE, r == 0 ? "Passager introuvable" : "Erreur d'accès à passagers.txt"); return; }
    g_snprintf(m, sizeof m, "Passager %s supprimé", cin);
    toast_adm(TRUE, m);
    admin_vider();
    filtre_nationalites_remplir();
    liste_rafraichir();
    bloques_rafraichir();
    onglets_activer(0);
}

/* =====================================================================
 * Statistiques
 * ===================================================================== */

/* chiffres clés, jauges par âge et par niveau, classement par réservations */
static void stats_animer(void)
{
    int ages[4], nivs[4], nb_resa[5], total, n, i, k, bloques = 0, somme = 0;
    Passager top[5];
    char nom[32], val[32];
    GString *cl;

    total = statistiques_age(FICHIER_PASSAGERS, ages);
    statistiques_niveau(FICHIER_PASSAGERS, nivs);
    n = charger_passagers(FICHIER_PASSAGERS, tab_adm, MAX_PASSAGERS);
    for (i = 0; i < n; i++) {
        bloques += tab_adm[i].bloque;
        somme += tab_adm[i].points;
    }
    anim_compteur(Wa("pas_chiffre_kpi_total"), total, "");
    anim_compteur(Wa("pas_chiffre_kpi_bloques"), bloques, "");
    anim_compteur(Wa("pas_chiffre_kpi_platinum"), nivs[3], "");
    anim_compteur(Wa("pas_chiffre_kpi_moyenne"), n > 0 ? somme / n : 0, "");
    for (i = 0; i < 4; i++) {
        g_snprintf(nom, sizeof nom, "pas_val_age%d", i + 1);
        g_snprintf(val, sizeof val, "%d · %d %%", ages[i], total > 0 ? ages[i] * 100 / total : 0);
        gtk_label_set_text(GTK_LABEL(Wa(nom)), val);
        g_snprintf(nom, sizeof nom, "pas_jauge_age%d", i + 1);
        anim_barre(Wa(nom), total > 0 ? (double) ages[i] / total : 0, i * 90);   /* total = 0 : pas de division */
        g_snprintf(nom, sizeof nom, "pas_val_niv%d", i + 1);
        g_snprintf(val, sizeof val, "%d · %d %%", nivs[i], total > 0 ? nivs[i] * 100 / total : 0);
        gtk_label_set_text(GTK_LABEL(Wa(nom)), val);
        g_snprintf(nom, sizeof nom, "pas_jauge_niv%d", i + 1);
        anim_barre(Wa(nom), total > 0 ? (double) nivs[i] / total : 0, i * 90);
    }

    k = classement_passagers(FICHIER_PASSAGERS, FICHIER_RESERVATIONS, top, nb_resa, 5);   /* top 5 */
    cl = g_string_new(NULL);
    for (i = 0; i < k; i++)
        g_string_append_printf(cl, "%s%d.  %s %s · %d réservation%s", i ? "\n" : "", i + 1,
                               top[i].prenom, top[i].nom, nb_resa[i], nb_resa[i] > 1 ? "s" : "");
    gtk_label_set_text(GTK_LABEL(Wa("pas_t2_classement")), k > 0 ? cl->str : "Aucune réservation dans reservations.txt.");
    g_string_free(cl, TRUE);
}

/* =====================================================================
 * Comptes bloqués
 * ===================================================================== */

/* liste des comptes bloqués : une ligne par passager dont bloque vaut 1 */
static void bloques_rafraichir(void)
{
    GtkListStore *st = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    GtkTreeIter it;
    char nom[130], date[16];
    int n = charger_passagers(FICHIER_PASSAGERS, tab_adm, MAX_PASSAGERS), i;
    for (i = 0; i < n; i++) {
        if (tab_adm[i].bloque != 1) continue;
        g_snprintf(nom, sizeof nom, "%s %s", tab_adm[i].prenom, tab_adm[i].nom);
        date_texte(tab_adm[i].date_blocage, date, sizeof date);
        gtk_list_store_append(st, &it);
        gtk_list_store_set(st, &it, 0, tab_adm[i].cin, 1, nom, 2, tab_adm[i].motif, 3, date, -1);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(Wa("pas_table_bloques")), GTK_TREE_MODEL(st));
    g_object_unref(st);
    ui_bouton_actif(Wa("pas_btn_reactiver"), FALSE);
}

void admin_bloques_selection(void)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("pas_table_bloques")));
    ui_bouton_actif(Wa("pas_btn_reactiver"), gtk_tree_selection_get_selected(sel, NULL, NULL));
}

/* bouton « Réactiver » : CIN de la ligne choisie -> reactiver_passager */
void admin_reactiver(void)
{
    GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(Wa("pas_table_bloques")));
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *cin, *nom;
    char txt[200];
    if (!gtk_tree_selection_get_selected(sel, &m, &it)) { toast_adm(FALSE, "Sélectionnez d'abord un compte dans la liste"); return; }
    gtk_tree_model_get(m, &it, 0, &cin, 1, &nom, -1);
    if (reactiver_passager(FICHIER_PASSAGERS, cin) == 1) {
        g_snprintf(txt, sizeof txt, "Compte de %s réactivé", nom);
        toast_adm(TRUE, txt);
    } else toast_adm(FALSE, "Réactivation impossible");
    g_free(cin);
    g_free(nom);
    bloques_rafraichir();
    liste_rafraichir();
}

/* bouton « Bloquer » : bloquer_passager(fichier, cin, motif) ; 0 = introuvable ou déjà bloqué */
void admin_bloquer(void)
{
    char cin[16], motif[201], m[300];
    Passager p;
    int r;
    texte_de("pas_entry_cin_bloc", cin, sizeof cin);
    texte_de("pas_entry_motif", motif, sizeof motif);
    if (!rempli("pas_entry_cin_bloc", cin, "CIN") || !rempli("pas_entry_motif", motif, "Motif")
        || !sans_point_virgule("pas_entry_motif", motif))
        return;
    r = bloquer_passager(FICHIER_PASSAGERS, cin, motif);
    if (r == 1) {
        p = chercher_passager(FICHIER_PASSAGERS, cin);
        g_snprintf(m, sizeof m, "%s %s est bloqué(e)", p.prenom, p.nom);
        toast_adm(TRUE, m);
        gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_cin_bloc")), "");
        gtk_entry_set_text(GTK_ENTRY(Wa("pas_entry_motif")), "");
        bloques_rafraichir();
        liste_rafraichir();
    } else if (r == 0) {
        p = chercher_passager(FICHIER_PASSAGERS, cin);
        ui_marquer_erreur(Wa("pas_entry_cin_bloc"));
        toast_adm(FALSE, strcmp(p.cin, "-1") == 0 ? "Aucun passager avec ce CIN" : "Ce compte est déjà bloqué");
    } else toast_adm(FALSE, "Erreur d'accès à passagers.txt");
}

/* =====================================================================
 * Ouverture / fermeture de la fenêtre
 * ===================================================================== */

static void theme_change_adm(void)          /* les couleurs des niveaux sont écrites dans la liste */
{
    if (fen_adm != NULL) liste_rafraichir();
}

static void colonnes(void)
{
    GtkTreeView *tv = GTK_TREE_VIEW(Wa("pas_table_liste"));
    ui_colonne(tv, "CIN", L_CIN, -1, 0, FALSE);
    ui_colonne(tv, "NOM", L_NOM, -1, 0, TRUE);
    ui_colonne(tv, "PRÉNOM", L_PRENOM, -1, 0, FALSE);
    ui_colonne(tv, "NAISSANCE", L_NAISS, -1, 0, FALSE);
    ui_colonne(tv, "NATIONALITÉ", L_NAT, -1, 0, FALSE);
    ui_colonne(tv, "POINTS", L_POINTS, -1, 1, FALSE);
    ui_colonne(tv, "NIVEAU", L_NIVEAU, L_NIV_COUL, 0, TRUE);
    ui_colonne(tv, "STATUT", L_STATUT, L_STAT_COUL, 0, TRUE);
    tv = GTK_TREE_VIEW(Wa("pas_table_bloques"));
    ui_colonne(tv, "CIN", 0, -1, 0, FALSE);
    ui_colonne(tv, "PASSAGER", 1, -1, 0, TRUE);
    ui_colonne(tv, "MOTIF", 2, -1, 0, FALSE);
    ui_colonne(tv, "BLOQUÉ LE", 3, -1, 0, FALSE);
}

void admin_ouvrir(void)
{
    static const char *codes[] = {"pa", "vo", "re", "pn", "av", "ae"};
    static const char *sous[] = {
        "Comptes, fidélité, statistiques et blocage — module 1",
        "Programmation et recherche des vols — module 2",
        "Réservations, prix et services — module 3",
        "Équipages, plannings et affectations — module 4",
        "Flotte, disponibilité et maintenance — module 5",
        "Aéroports et charge journalière — module 6",
    };
    int i;

    fen_adm = create_window_admin();
    ui_habiller(fen_adm);
    shell_adm = shell_attacher(fen_adm, "adm", codes, sous, 6, "admin", "AD");
    vol_admin_ouvrir(fen_adm);
    pont_page(fen_adm, "adm", NULL);
    per_admin_ouvrir(fen_adm);
    av_admin_ouvrir(fen_adm);
    ae_admin_ouvrir(fen_adm);
    memset(&ong, 0, sizeof ong);
    for (i = 0; i < 4; i++) g_object_set_data(G_OBJECT(Wa(ONGLETS[i])), "index", GINT_TO_POINTER(i));
    gtk_widget_set_state(Wa(ONGLETS[0]), GTK_STATE_SELECTED);
    g_signal_connect(Wa("pas_piste_onglets"), "expose-event", G_CALLBACK(piste_expose), NULL);
    g_signal_connect(Wa("pas_piste_onglets"), "size-allocate", G_CALLBACK(piste_alloc), NULL);

    colonnes();
    ui_indice(Wa("pas_entry_recherche"), "Nom, prénom ou CIN");
    gtk_widget_set_tooltip_text(Wa("pas_entry_recherche"), "La liste se filtre à chaque lettre");
    ui_indice(Wa("pas_entry_motif"), "Ex. : impayé, comportement à bord...");

    admin_vider();
    filtre_nationalites_remplir();                            /* combo box DYNAMIQUE */
    liste_rafraichir();
    bloques_rafraichir();
    theme_ecouter(theme_change_adm);
    shell_montrer(shell_adm);
    gtk_widget_grab_focus(Wa("pas_entry_recherche"));
}

void admin_fermer(void)
{
    if (fen_adm == NULL) return;
    pont_fermer();
    if (ong.anim) g_source_remove(ong.anim);
    ong.anim = 0;
    theme_oublier(theme_change_adm);
    shell_liberer(shell_adm);
    shell_adm = NULL;
    fen_adm = NULL;
    connexion_revenir();
}

gboolean admin_touche(GdkEventKey *e)
{
    if (shell_touche(shell_adm, e)) return TRUE;
    if ((e->state & GDK_MOD1_MASK) && e->keyval >= GDK_1 && e->keyval <= GDK_4 && shell_adm->actif == 0) {
        onglets_activer((int) (e->keyval - GDK_1));
        return TRUE;
    }
    return FALSE;
}

/* #####################################################################
 * 4. ESPACE PASSAGER
 * ##################################################################### */

/*
 * espace_passager.c — espace PASSAGER du module 1 : carte de fidélité animée, progression, profil
 *
 * La carte (pas_cartefid_dessin, un GtkDrawingArea de Glade) superpose :
 *   1. le PNG du niveau : carte_standard / silver / gold / platinum.png
 *   2. un reflet lumineux qui la traverse à l'ouverture (animation cairo)
 *   3. les textes du passager (niveau, points, nom, numéro)
 *
 * Les données viennent de passagers.txt : chercher_passager(FICHIER_PASSAGERS, cin)
 * à l'ouverture, niveau_passager(points) pour le niveau, modifier_coordonnees() pour le profil.
 */

static GtkWidget *fen_esp = NULL;
static Shell *shell_esp = NULL;
static Passager moi;                   /* le passager connecté, lu dans passagers.txt */
static GdkPixbuf *cartes[4];
static double reflet_t = -1;
static guint reflet_id = 0;

static const char *NATIONALITES_PROFIL[] = {"Tunisienne", "Algérienne", "Libyenne", "Marocaine", "Française", "Autre"};
static const int SEUILS[] = {0, 500, 1500, 3000};

static GtkWidget *We(const char *nom) { return ui_w(fen_esp, nom); }

/* ---------------- carte de fidélité ---------------- */

static gboolean carte_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    static const double TEXTE[4][3] = {{0.16, 0.13, 0.14}, {0.12, 0.13, 0.16}, {0.17, 0.11, 0.04}, {0.96, 0.91, 0.82}};
    const double W_ = 390, H = 236;
    int nv = niveau_passager(moi.points);
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    cairo_pattern_t *pat;
    char buf[160], pts[24];
    gchar *maj, *esc;

    ui_source(cr, C_FOND, 1);
    cairo_paint(cr);
    if (cartes[nv] != NULL) {                              /* 1. fond PNG */
        gdk_cairo_set_source_pixbuf(cr, cartes[nv], 0, 0);
        cairo_paint(cr);
    }
    if (reflet_t >= 0) {                                   /* 2. reflet qui traverse la carte */
        double x = -W_ * 0.5 + reflet_t * W_ * 2.0;
        cairo_save(cr);
        ui_arrondi(cr, 5, 4, W_, H, 18);
        cairo_clip(cr);
        pat = cairo_pattern_create_linear(x, 0, x + W_ * 0.35, H * 0.6);
        cairo_pattern_add_color_stop_rgba(pat, 0.0, 1, 1, 1, 0.0);
        cairo_pattern_add_color_stop_rgba(pat, 0.5, 1, 1, 1, 0.35);
        cairo_pattern_add_color_stop_rgba(pat, 1.0, 1, 1, 1, 0.0);
        cairo_set_source(cr, pat);
        cairo_paint(cr);
        cairo_pattern_destroy(pat);
        cairo_restore(cr);
    }
    cairo_set_source_rgb(cr, TEXTE[nv][0], TEXTE[nv][1], TEXTE[nv][2]);   /* 3. textes */
    maj = g_utf8_strup(nom_niveau(nv), -1);
    g_snprintf(buf, sizeof buf, "<span letter_spacing='2500'>%s</span>", maj);
    ui_texte(cr, "DejaVu Sans Bold 10", buf, W_ - 18, 28, 1);
    g_free(maj);
    ui_milliers(moi.points, pts, sizeof pts);
    g_snprintf(buf, sizeof buf, "%s <span size='small'>points</span>", pts);
    ui_texte(cr, "DejaVu Serif 24", buf, 28, H * 0.50, 0);
    g_snprintf(buf, sizeof buf, "%s %s", moi.prenom, moi.nom);
    maj = g_utf8_strup(buf, -1);
    esc = g_markup_escape_text(maj, -1);                   /* le nom peut contenir une apostrophe */
    g_snprintf(buf, sizeof buf, "<span letter_spacing='1500'>%s</span>", esc);
    g_free(esc);
    g_free(maj);
    ui_texte(cr, "DejaVu Sans Bold 10", buf, 28, H - 44, 0);
    g_snprintf(buf, sizeof buf, "<span letter_spacing='1500'>N\xC2\xB0 \xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2\xE2\x80\xA2 %s</span>",
               strlen(moi.cin) > 4 ? moi.cin + strlen(moi.cin) - 4 : moi.cin);
    ui_texte(cr, "DejaVu Sans Mono 9", buf, W_ - 18, H - 43, 1);
    cairo_destroy(cr);
    return TRUE;
}

static gboolean reflet_tick(gpointer d)
{
    reflet_t += 0.024;
    if (reflet_t > 1.0) { reflet_t = -1; reflet_id = 0; }
    gtk_widget_queue_draw(We("pas_cartefid_dessin"));
    return reflet_id != 0;
}

static void fidelite_remplir(void)
{
    int nv = niveau_passager(moi.points);
    char nom[40];
    gchar *maj = g_utf8_strup(nom_niveau(nv), -1);
    int i;
    gtk_label_set_text(GTK_LABEL(We("pas_chiptxt_niv_fid")), maj);
    g_free(maj);
    gtk_label_set_text(GTK_LABEL(We("pas_t3_borne_bas")), nom_niveau(nv));
    gtk_label_set_text(GTK_LABEL(We("pas_t3_borne_haut")), nv < 3 ? nom_niveau(nv + 1) : "");
    for (i = 0; i < 4; i++) {                              /* palier actuel mis en avant */
        g_snprintf(nom, sizeof nom, "pas_palier_%d", i);
        ui_renommer(We(nom), i == (int) nv ? "ca-palier-actif" : "ca-palier");
        g_snprintf(nom, sizeof nom, "pas_t2_palremise_%d", i);
        ui_renommer(We(nom), i == (int) nv ? "ca-accent-txt" : "ca-t2");
    }
}

static void fidelite_animer(void)
{
    int nv = niveau_passager(moi.points);
    char txt[128], reste[16];
    anim_compteur(We("pas_chiffre_points"), moi.points, "");
    if (nv < 3) {
        double f = (double) (moi.points - SEUILS[nv]) / (SEUILS[nv + 1] - SEUILS[nv]);
        anim_barre(We("pas_jaugeor_progression"), f, 150);
        ui_milliers(SEUILS[nv + 1] - moi.points, reste, sizeof reste);
        g_snprintf(txt, sizeof txt, "Plus que %s points pour atteindre le niveau %s.", reste, nom_niveau(nv + 1));
        ui_surtitre(We("pas_sur_progression"), "PROGRESSION");
    } else {
        anim_barre(We("pas_jaugeor_progression"), 1.0, 150);
        g_snprintf(txt, sizeof txt, "Vous êtes au niveau le plus élevé du programme.");
        ui_surtitre(We("pas_sur_progression"), "NIVEAU MAXIMAL");
    }
    gtk_label_set_text(GTK_LABEL(We("pas_t2_reste")), txt);
    if (reflet_id == 0) { reflet_t = 0; reflet_id = g_timeout_add(16, reflet_tick, NULL); }
}

static void page_montree(Shell *s, int i) { if (i == 0) fidelite_animer(); }

/* ---------------- profil ---------------- */

static void profil_remplir(void)
{
    size_t i;
    char naiss[16];
    g_snprintf(naiss, sizeof naiss, "%02d/%02d/%04d", moi.naissance.jour, moi.naissance.mois, moi.naissance.annee);
    gtk_label_set_text(GTK_LABEL(We("pas_val_i_cin")), moi.cin);
    gtk_label_set_text(GTK_LABEL(We("pas_val_i_sexe")), moi.sexe == 'F' ? "Femme" : "Homme");
    gtk_label_set_text(GTK_LABEL(We("pas_val_i_nom")), moi.nom);
    gtk_label_set_text(GTK_LABEL(We("pas_val_i_prenom")), moi.prenom);
    gtk_label_set_text(GTK_LABEL(We("pas_val_i_naiss")), naiss);
    gtk_combo_box_set_active(GTK_COMBO_BOX(We("pas_combo_nat_pr")), 5);
    for (i = 0; i < G_N_ELEMENTS(NATIONALITES_PROFIL); i++)
        if (strcmp(NATIONALITES_PROFIL[i], moi.nationalite) == 0) gtk_combo_box_set_active(GTK_COMBO_BOX(We("pas_combo_nat_pr")), (int) i);
    gtk_entry_set_text(GTK_ENTRY(We("pas_entry_tel_pr")), moi.tel);
    gtk_entry_set_text(GTK_ENTRY(We("pas_entry_email_pr")), moi.email);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(We("pas_coche_news_pr")), moi.newsletter);
}

/* Bouton « Enregistrer » du profil : téléphone, e-mail, newsletter et nationalité.
 *   modifier_coordonnees(fichier, cin, tel, email, newsletter) -> 0 si téléphone ou e-mail refusé
 *   puis la nationalité (combo STATIQUE) : chercher_passager + modifier_passager */
void espace_enregistrer_profil(void)
{
    char tel[16], email[64];
    gchar *nat;
    int newsletter;
    Passager p;
    g_strlcpy(tel, gtk_entry_get_text(GTK_ENTRY(We("pas_entry_tel_pr"))), sizeof tel);
    g_strlcpy(email, gtk_entry_get_text(GTK_ENTRY(We("pas_entry_email_pr"))), sizeof email);
    g_strstrip(tel);
    g_strstrip(email);
    if (tel[0] == '\0') { ui_marquer_erreur(We("pas_entry_tel_pr")); anim_toast(&shell_esp->toast, FALSE, "Le téléphone est obligatoire"); return; }
    if (email[0] == '\0') { ui_marquer_erreur(We("pas_entry_email_pr")); anim_toast(&shell_esp->toast, FALSE, "L'e-mail est obligatoire"); return; }
    if (strlen(tel) != 8 || !cin_valide(tel)) {              /* même règle que le back : 8 chiffres */
        ui_marquer_erreur(We("pas_entry_tel_pr"));
        anim_toast(&shell_esp->toast, FALSE, "Téléphone : 8 chiffres");
        return;
    }
    if (strchr(email, '@') == NULL || strchr(email, '.') == NULL || strchr(email, ';') != NULL || strlen(email) > 50) {
        ui_marquer_erreur(We("pas_entry_email_pr"));
        anim_toast(&shell_esp->toast, FALSE, "Adresse e-mail invalide");
        return;
    }
    newsletter = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(We("pas_coche_news_pr")));
    if (modifier_coordonnees(FICHIER_PASSAGERS, moi.cin, tel, email, newsletter) != 1) {
        anim_toast(&shell_esp->toast, FALSE, "Enregistrement impossible (passagers.txt)");
        return;
    }
    nat = gtk_combo_box_get_active_text(GTK_COMBO_BOX(We("pas_combo_nat_pr")));     /* combo STATIQUE */
    p = chercher_passager(FICHIER_PASSAGERS, moi.cin);
    if (nat != NULL && strcmp(p.cin, "-1") != 0 && strcmp(p.nationalite, nat) != 0) {
        g_strlcpy(p.nationalite, nat, sizeof p.nationalite);
        modifier_passager(FICHIER_PASSAGERS, moi.cin, p);
    }
    g_free(nat);
    moi = chercher_passager(FICHIER_PASSAGERS, moi.cin);    /* l'écran reflète le fichier */
    anim_toast(&shell_esp->toast, TRUE, "Coordonnées enregistrées");
}

/* ---------------- ouverture / fermeture ---------------- */
static void reserver_vol(int id_vol)
{
    shell_selectionner(shell_esp, 3, TRUE);
    pont_ouvrir(fen_esp);
    pont_choisir_vol(id_vol);
}

void espace_recharger(void)
{
    if (fen_esp == NULL) return;
    moi = chercher_passager(FICHIER_PASSAGERS, moi.cin);
    fidelite_remplir();
}

void espace_ouvrir(const char *identifiant)
{
    static const char *codes[] = {"fi", "pr", "vo", "re", "ae"};
    static const char *sous[] = {
        "Votre solde, votre niveau et vos avantages",
        "Identité et coordonnées",
        "Recherche par ville et par date — module 2",
        "Consulter et modifier vos réservations — module 3",
	"Recherche par ville ou par code IATA",
    };
    static const char *fichiers[] = {"carte_standard.png", "carte_silver.png", "carte_gold.png", "carte_platinum.png"};
    char nom[128], ini[8];
    int i;

    moi = chercher_passager(FICHIER_PASSAGERS, (char *) identifiant);   /* la fiche du passager connecté */
    for (i = 0; i < 4; i++) if (cartes[i] == NULL) cartes[i] = create_pixbuf(fichiers[i]);
    fen_esp = create_window_passager();
    ui_habiller(fen_esp);
    g_snprintf(nom, sizeof nom, "%s %s", moi.prenom, moi.nom);
    g_snprintf(ini, sizeof ini, "%c%c", moi.prenom[0], moi.nom[0]);
    shell_esp = shell_attacher(fen_esp, "esp", codes, sous, 5, nom, ini);
    g_snprintf(shell_esp->titres[0], sizeof shell_esp->titres[0], "Bonjour, %s", moi.prenom);   /* « Bonjour, Rania » */
    shell_esp->montree = page_montree;
    vol_espace_ouvrir(fen_esp);
    vol_brancher_reservation(reserver_vol);
    pont_page(fen_esp, "esp", identifiant);
    ae_espace_ouvrir(fen_esp);
    g_signal_connect(We("pas_cartefid_dessin"), "expose-event", G_CALLBACK(carte_expose), NULL);
    fidelite_remplir();
    profil_remplir();
    shell_montrer(shell_esp);
}

void espace_fermer(void)
{
    if (fen_esp == NULL) return;
    pont_fermer();
    if (reflet_id) g_source_remove(reflet_id);
    reflet_id = 0;
    reflet_t = -1;
    shell_liberer(shell_esp);
    shell_esp = NULL;
    fen_esp = NULL;
    connexion_revenir();
}

gboolean espace_touche(GdkEventKey *e) { return shell_touche(shell_esp, e); }
