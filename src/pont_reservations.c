/*
 * pont_reservations.c - relie le module 1 (passagers) au module 3 (reservations)
 *
 * Le module 1 identifie un passager par son CIN, le module 3 par un numero.
 * Le fichier data/correspondance_cin.txt garde le lien, une ligne par passager : cin;numero
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <gtk/gtk.h>

#include "pont_reservations.h"
#include "passager.h"
#include "ui_theme.h"
#include "support.h"

/* Fonctions du module 3. On ne peut pas inclure WC_reservation.h ici : il utilise
   les memes noms de garde (UI_THEME_H...) que les en-tetes du module 1. */
void     WC_ouvrir_vue_admin(void);
int      WC_ouvrir_vue_client(int idPassager);
void     WC_fenetre_ouverte(void);
void     WC_theme_init(gboolean nuit);
void     WC_theme_basculer(void);
gboolean WC_theme_est_nuit(void);

#define F_PASSAGERS_M1   FICHIER_PASSAGERS
#define F_PASSAGERS_M3   "data/passagers_reservations.txt"
#define F_CORRESPONDANCE FICHIER_NUMEROS

static GtkWidget *fenetre_m3 = NULL;    /* fenetre du module 3 ouverte, ou NULL */
static char cin_connecte[32] = "";      /* "" = administrateur */

/* ---------------- demarrage ---------------- */

void pont_dossier(void)
{
    char chemin[1024];
    char *fin;
    ssize_t n;

    if (access(FICHIER_USERS, R_OK) == 0) return;   /* deja au bon endroit */
    n = readlink("/proc/self/exe", chemin, sizeof chemin - 20);

    if (n <= 0) return;
    chemin[n] = '\0';
    fin = strrchr(chemin, '/');                     /* .../src/carthage -> .../src */
    if (fin == NULL) return;
    *fin = '\0';
    fin = strrchr(chemin, '/');                     /* .../src -> racine du projet */
    if (fin == NULL) return;
    *fin = '\0';
    if (chdir(chemin) != 0)
        fprintf(stderr, "Erreur : dossier %s introuvable\n", chemin);
}

/* Le bouton Jour / Nuit du module 1 change aussi le theme du module 3. */
static void suivre_theme(void)
{
    if (WC_theme_est_nuit() != theme_est_nuit())
        WC_theme_basculer();
}

void pont_demarrer(void)
{
    WC_theme_init(theme_est_nuit());
    theme_ecouter(suivre_theme);
    /* le module 3 quitte le programme quand son compteur de fenetres tombe a 0 :
       on compte le module 1 comme une fenetre toujours ouverte */
    WC_fenetre_ouverte();
}

/* ---------------- correspondance CIN -> numero ---------------- */

static int lire_correspondance(const char *cin)
{
    char ligne[128], c[32];
    int id, trouve = 0;
    FILE *f = fopen(F_CORRESPONDANCE, "r");

    if (f == NULL) return 0;
    while (trouve == 0 && fgets(ligne, sizeof ligne, f) != NULL)
        if (sscanf(ligne, "%31[^;];%d", c, &id) == 2 && strcmp(c, cin) == 0)
            trouve = id;
    fclose(f);
    return trouve;
}

/* Un numero libre : le plus grand numero existant + 1. */
static int nouveau_numero(void)
{
    char ligne[512];
    int id, max = 1000;
    FILE *f = fopen(F_PASSAGERS_M3, "r");

    if (f == NULL) return 0;
    while (fgets(ligne, sizeof ligne, f) != NULL)
        if (sscanf(ligne, "%d;", &id) == 1 && id > max)
            max = id;
    fclose(f);
    return max + 1;
}

/* Vrai si le fichier est vide ou finit par un retour a la ligne. */
static int fin_de_ligne(const char *chemin)
{
    int c = '\n';
    FILE *f = fopen(chemin, "r");

    if (f == NULL) return 1;
    if (fseek(f, -1, SEEK_END) == 0) c = fgetc(f);
    fclose(f);
    return c == '\n';
}

int pont_id_passager(const char *cin)
{
    Passager p = chercher_passager(F_PASSAGERS_M1, (char *) cin);
    int id, saut;
    FILE *f;

    if (strcmp(p.cin, "-1") == 0) return 0;
    if (p.bloque) return -1;

    id = lire_correspondance(cin);
    if (id > 0) return id;

    id = nouveau_numero();
    if (id == 0) return -2;

    saut = !fin_de_ligne(F_PASSAGERS_M3);
    f = fopen(F_PASSAGERS_M3, "a");
    if (f == NULL) return -2;
    fprintf(f, "%s%d;%s;%s;%s\n", saut ? "\n" : "", id, p.nom, p.prenom, p.email);
    fclose(f);

    f = fopen(F_CORRESPONDANCE, "a");
    if (f == NULL) return -2;
    fprintf(f, "%s;%d\n", cin, id);
    fclose(f);
    return id;
}

/* ---------------- ouverture / fermeture ---------------- */

static void message(GtkWidget *parent, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(parent), GTK_DIALOG_MODAL,
                                          GTK_MESSAGE_WARNING, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

static GtkWidget *trouver_fenetre(const char *nom)
{
    GList *l, *liste = gtk_window_list_toplevels();
    GtkWidget *w = NULL;

    for (l = liste; l != NULL; l = l->next)
        if (strcmp(gtk_widget_get_name(GTK_WIDGET(l->data)), nom) == 0)
            w = GTK_WIDGET(l->data);
    g_list_free(liste);
    return w;
}

void pont_ouvrir(GtkWidget *parent)
{
    int id;

    if (fenetre_m3 != NULL) {                       /* deja ouverte : on la montre */
        gtk_window_present(GTK_WINDOW(fenetre_m3));
        return;
    }
    if (cin_connecte[0] == '\0') {
        WC_ouvrir_vue_admin();
        fenetre_m3 = trouver_fenetre("WC_fenetre_admin");
    } else {
        id = pont_id_passager(cin_connecte);
        if (id == 0)  { message(parent, "Ce CIN n'existe pas dans le fichier des passagers."); return; }
        if (id == -1) { message(parent, "Compte suspendu : les réservations ne sont pas accessibles."); return; }
        if (id == -2) { message(parent, "Impossible de lire ou d'écrire les fichiers du module Réservations."); return; }
        if (WC_ouvrir_vue_client(id))
            fenetre_m3 = trouver_fenetre("WC_fenetre_client");
    }
    if (fenetre_m3 == NULL) {
        message(parent, "La fenêtre des réservations n'a pas pu s'ouvrir.");
        return;
    }
    WC_fenetre_ouverte();
    g_signal_connect(fenetre_m3, "destroy", G_CALLBACK(gtk_widget_destroyed), &fenetre_m3);
}

static void sur_ouvrir(GtkWidget *bouton, gpointer donnees)
{
    pont_ouvrir(gtk_widget_get_toplevel(bouton));
}

void pont_page(GtkWidget *fenetre, const char *prefixe, const char *cin)
{
    char nom[64];
    GtkWidget *boite, *puces, *ligne, *bouton;

    g_strlcpy(cin_connecte, cin != NULL ? cin : "", sizeof cin_connecte);

    g_snprintf(nom, sizeof nom, "%s_vbox_res_re", prefixe);
    boite = lookup_widget(fenetre, nom);
    if (boite == NULL) return;
    g_snprintf(nom, sizeof nom, "%s_hbox_chips_re", prefixe);
    puces = lookup_widget(fenetre, nom);            /* etiquette "EN DEVELOPPEMENT" */
    if (puces != NULL) gtk_widget_hide(puces);

    ligne = gtk_hbox_new(FALSE, 0);
    bouton = gtk_button_new_with_label(cin == NULL ? "Gérer les réservations" : "Ouvrir mes réservations");
    gtk_widget_set_name(bouton, "pont_btnp_ouvrir");
    gtk_widget_set_size_request(bouton, 230, 42);
    gtk_box_pack_start(GTK_BOX(ligne), bouton, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(boite), ligne, FALSE, FALSE, 4);
    ui_bouton_style(bouton, "ca-btn-primaire");
    g_signal_connect(bouton, "clicked", G_CALLBACK(sur_ouvrir), NULL);
    gtk_widget_show_all(ligne);
}

void pont_fermer(void)
{
    if (fenetre_m3 != NULL) gtk_widget_destroy(fenetre_m3);
    fenetre_m3 = NULL;
    cin_connecte[0] = '\0';
}

/* ---------------- « Réserver ce vol » : choisit le vol dans la liste du module 3 ---------------- */

GtkWidget *WC_pw(GtkWidget *fen, const char *nom);
int        WC_p_id_ligne(GtkTreeModel *m, GtkTreeIter *it);

void pont_choisir_vol(int id_vol)
{
    GtkWidget *liste;
    GtkTreeModel *m;
    GtkTreeIter it;
    GtkTreePath *chemin;
    gboolean ok;

    if (fenetre_m3 == NULL) return;
    liste = WC_pw(fenetre_m3, "WC_esp_table_tree_vols");
    if (liste == NULL) return;
    m = gtk_tree_view_get_model(GTK_TREE_VIEW(liste));
    for (ok = gtk_tree_model_get_iter_first(m, &it); ok; ok = gtk_tree_model_iter_next(m, &it))
        if (WC_p_id_ligne(m, &it) == id_vol) {
            chemin = gtk_tree_model_get_path(m, &it);
            gtk_tree_view_set_cursor(GTK_TREE_VIEW(liste), chemin, NULL, FALSE);
            gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(liste), chemin, NULL, TRUE, 0.3, 0);
            gtk_tree_path_free(chemin);
            return;
        }
}
/* ---------------- fidelite : fonctions appelees par le module 3 ---------------- */

int pont_remise(void)
{
    if (cin_connecte[0] == '\0') return 0;
    return (int) (remise_passager(FICHIER_PASSAGERS, cin_connecte) * 100 + 0.5);
}

void pont_points(double prix, int gagne)
{
    if (cin_connecte[0] == '\0') return;
    if (gagne) crediter_points(FICHIER_PASSAGERS, cin_connecte, prix);
    else       debiter_points(FICHIER_PASSAGERS, cin_connecte, prix);
    espace_recharger();
}
