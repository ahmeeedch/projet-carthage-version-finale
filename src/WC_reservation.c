/*
 * WC_reservation.c - module 3 Reservations (Carthage Airways), auteur : Wissam Chatti (WC_)
 * Fichier source unique : reunit les anciens fichiers WC_main.c, WC_fenetres.c, WC_vue_admin.c, WC_callbacks_admin.c, WC_integration_admin.c, WC_vue_client.c, WC_callbacks_client.c, WC_integration_client.c, WC_reservation.c, WC_outils.c, WC_carte.c, WC_saisie.c, WC_intelligence.c, WC_filtres.c, WC_ui_theme.c, WC_ui_anim.c, WC_ui_shell.c, WC_vue_shell.c, WC_vue_ia.c, WC_metier_plus.c, WC_plus_commun.c, WC_graphiques.c, WC_cabine.c, WC_billet.c, WC_surveillance.c, WC_vue_tableau.c, WC_vue_revenus.c, WC_vue_journal.c, WC_vue_ia_plus.c, WC_vue_passager_plus.c, WC_accessibilite.c, WC_vue_plus.c
 */
#define _DEFAULT_SOURCE 1
#include "WC_reservation.h"

/* ======================================================= ancien WC_main.c */
#include <stdio.h>
#include <stdlib.h>
#include <gtk/gtk.h>
#include <locale.h>


/* Usage : ./reservation_app [idPassager]   (defaut : 1001)
   Ouvre la vue administrateur ET la vue passager. */
#ifndef WC_TESTS
int main(int argc, char *argv[])
{
    int idPassager = 1001;

    gtk_init(&argc, &argv);
    setlocale(LC_NUMERIC, "C");
    WC_theme_init(FALSE);

    if (argc >= 2) {
        idPassager = atoi(argv[1]);
        if (idPassager <= 0) {
            fprintf(stderr, "Usage : %s [idPassager]\n", argv[0]);
            return 1;
        }
    }

    WC_ouvrir_vue_admin();
    WC_fenetre_ouverte();

    if (WC_ouvrir_vue_client(idPassager))
        WC_fenetre_ouverte();

    gtk_main();
    return 0;
}
#endif /* WC_TESTS */

/* ======================================================= ancien WC_fenetres.c */

static int s_ouvertes = 0;

void WC_fenetre_ouverte(void)
{
    s_ouvertes++;
}

void WC_fenetre_fermee(GtkWidget *w, gpointer donnees)
{
    (void)w;
    (void)donnees;

    s_ouvertes--;
    if (s_ouvertes <= 0)
        gtk_main_quit();
}

/* ======================================================= ancien WC_vue_admin.c */
#include <stdio.h>
#include <gtk/gtk.h>
#include <glade/glade.h>


#define INTERFACE_ADMIN "interface/WC_reservation_admin.glade"

void WC_ouvrir_vue_admin(void)
{
    GladeXML *xml;
    GtkWidget *fenetre;

    xml = glade_xml_new(INTERFACE_ADMIN, "WC_fenetre_admin", NULL);
    if (xml == NULL) {
        fprintf(stderr, "Erreur : impossible de charger %s\n",
                INTERFACE_ADMIN);
        return;
    }

    fenetre = glade_xml_get_widget(xml, "WC_fenetre_admin");
    if (fenetre == NULL) {
        fprintf(stderr, "Erreur : fenetre_admin introuvable.\n");
        return;
    }

    WC_admin_initialiser_interface(xml);
    WC_admin_connecter_signaux(xml);

    /* Version autonome : fermer la fenetre quitte le programme. */
    g_signal_connect(fenetre, "destroy", G_CALLBACK(WC_fenetre_fermee), NULL);

    WC_design_admin(fenetre, "admin");
    WC_ia_brancher_admin(fenetre);
    WC_plus_brancher_admin(fenetre);
}
#undef INTERFACE_ADMIN

/* ======================================================= ancien WC_callbacks_admin.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>


static GladeXML *s_xml_callbacks_admin = NULL;

static const char * const CLASSES_CALLBACKS_ADMIN[3] = {
    "Economique", "Affaires", "Premiere"
};
static const char * const STATUTS[2] = {
    "CONFIRMEE", "ANNULEE"
};

/* ---------- Outils generaux ---------- */

static GtkWidget *WC_callbacks_admin_widget(const char *id)
{
    return glade_xml_get_widget(s_xml_callbacks_admin, id);
}

static void WC_callbacks_admin_afficher(GtkMessageType type, const char *WC_texte)
{
    GtkWidget *dialogue = gtk_message_dialog_new(
        GTK_WINDOW(WC_callbacks_admin_widget("WC_fenetre_admin")),
        GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", WC_texte);

    gtk_dialog_run(GTK_DIALOG(dialogue));
    gtk_widget_destroy(dialogue);
}

static int WC_callbacks_admin_confirmer(const char *question)
{
    GtkWidget *dialogue = gtk_message_dialog_new(
        GTK_WINDOW(WC_callbacks_admin_widget("WC_fenetre_admin")),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "%s", question);
    gint reponse = gtk_dialog_run(GTK_DIALOG(dialogue));

    gtk_widget_destroy(dialogue);
    return reponse == GTK_RESPONSE_YES;
}

static void WC_definir_texte(const char *id, const char *WC_texte)
{
    GtkWidget *w = WC_callbacks_admin_widget(id);
    if (w != NULL)
        gtk_entry_set_text(GTK_ENTRY(w), WC_texte);
}

/* Retourne 1 si valeur lue, 0 si champ vide, -1 si invalide. */
static int WC_lire_entier(const char *id, int *valeur)
{
    GtkWidget *w = WC_callbacks_admin_widget(id);
    gchar *WC_texte;
    char *fin;
    long n;
    int resultat;

    if (w == NULL)
        return -1;

    WC_texte = g_strdup(gtk_entry_get_text(GTK_ENTRY(w)));
    g_strstrip(WC_texte);

    if (WC_texte[0] == '\0') {
        resultat = 0;
    } else {
        n = strtol(WC_texte, &fin, 10);
        if (*fin != '\0' || n <= 0 || n > 2147483647L) {
            resultat = -1;
        } else {
            *valeur = (int)n;
            resultat = 1;
        }
    }

    g_free(WC_texte);
    return resultat;
}

static void WC_afficher_prix(double prix)
{
    GtkWidget *w = WC_callbacks_admin_widget("WC_label_prix");
    char WC_texte[64];

    if (w == NULL)
        return;

    if (prix < 0) {
        gtk_label_set_text(GTK_LABEL(w), "");
        return;
    }

    snprintf(WC_texte, sizeof(WC_texte), "Prix total : %.2f DT", prix);
    gtk_label_set_text(GTK_LABEL(w), WC_texte);
}

static int WC_callbacks_admin_charger_une(int id, WC_Reservation *sortie)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    int WC_position;

    if (!WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                             MAX_RESERVATIONS, &WC_nombre))
        return 0;

    WC_position = WC_trouverReservationParId(liste, WC_nombre, id);
    if (WC_position < 0)
        return 0;

    *sortie = liste[WC_position];
    return 1;
}

/* ---------- Formulaire ---------- */

static void WC_vider_formulaire(void)
{
    WC_definir_texte("WC_entry_id", "");
    WC_definir_texte("WC_entry_passager", "");
    WC_definir_texte("WC_entry_vol", "");
    WC_definir_texte("WC_entry_siege", "");

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_CLASSE)), 0);
    gtk_toggle_button_set_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_repas")), FALSE);
    gtk_toggle_button_set_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_pmr")), FALSE);
    gtk_spin_button_set_value(
        GTK_SPIN_BUTTON(WC_callbacks_admin_widget("WC_spin_bagage")), 0);

    WC_afficher_prix(-1.0);
}

static void WC_remplir_formulaire(const WC_Reservation *r)
{
    char WC_texte[32];
    int i;
    int index = 0;

    snprintf(WC_texte, sizeof(WC_texte), "%d", r->id);
    WC_definir_texte("WC_entry_id", WC_texte);
    snprintf(WC_texte, sizeof(WC_texte), "%d", r->idPassager);
    WC_definir_texte("WC_entry_passager", WC_texte);
    snprintf(WC_texte, sizeof(WC_texte), "%d", r->idVol);
    WC_definir_texte("WC_entry_vol", WC_texte);
    WC_definir_texte("WC_entry_siege", r->siege);

    for (i = 0; i < 3; i++) {
        if (strcmp(r->classe, CLASSES_CALLBACKS_ADMIN[i]) == 0)
            index = i;
    }
    gtk_combo_box_set_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_CLASSE)), index);

    gtk_toggle_button_set_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_repas")), r->repas);
    gtk_toggle_button_set_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_pmr")), r->pmr);
    gtk_spin_button_set_value(
        GTK_SPIN_BUTTON(WC_callbacks_admin_widget("WC_spin_bagage")), r->bagageSup);

    WC_afficher_prix(r->prixTotal);
}

/* Lit et controle le formulaire.
   idObligatoire = 1 : l'ID doit etre saisi (modification).
   idObligatoire = 0 : si l'ID est vide, il est genere automatiquement.
   ancienne != NULL : on conserve son statut et sa date. */
static int WC_lire_formulaire(WC_Reservation *r, int idObligatoire,
                           const WC_Reservation *ancienne)
{
    WC_Vol vol;
    int etat;
    int index;
    gchar *brut;
    gchar *siege;
    time_t maintenant;
    struct tm *date;

    memset(r, 0, sizeof(*r));

    etat = WC_lire_entier("WC_entry_id", &r->id);
    if (etat < 0) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "L'ID doit etre un nombre positif.");
        return 0;
    }
    if (etat == 0) {
        if (idObligatoire) {
            WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Saisissez l'ID de la reservation.");
            return 0;
        }
        r->id = WC_prochainIdReservation(CHEMIN_RESERVATIONS);
    }

    if (WC_lire_entier("WC_entry_passager", &r->idPassager) != 1) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR,
                 "Saisissez un ID passager valide (nombre positif).");
        return 0;
    }
    if (!WC_passagerExiste(r->idPassager)) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Ce passager n'existe pas.");
        return 0;
    }

    if (WC_lire_entier("WC_entry_vol", &r->idVol) != 1) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR,
                 "Saisissez un ID vol valide (nombre positif).");
        return 0;
    }
    if (!WC_lireVol(r->idVol, &vol)) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Ce vol n'existe pas.");
        return 0;
    }

    index = gtk_combo_box_get_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_CLASSE)));
    if (index < 0 || index > 2) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Choisissez une classe.");
        return 0;
    }
    g_strlcpy(r->classe, CLASSES_CALLBACKS_ADMIN[index], sizeof(r->classe));

    brut = g_strdup(gtk_entry_get_text(GTK_ENTRY(WC_callbacks_admin_widget("WC_entry_siege"))));
    g_strstrip(brut);
    siege = g_ascii_strup(brut, -1);
    g_free(brut);

    if (!WC_siegeValide(siege)) {
        g_free(siege);
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR,
                 "Siege invalide. Format attendu : numero + lettre A-F "
                 "(ex : 12A).");
        return 0;
    }
    g_strlcpy(r->siege, siege, sizeof(r->siege));
    g_free(siege);

    r->repas = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_repas"))) ? 1 : 0;
    r->pmr = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_admin_widget("WC_check_pmr"))) ? 1 : 0;
    r->bagageSup = gtk_spin_button_get_value_as_int(
        GTK_SPIN_BUTTON(WC_callbacks_admin_widget("WC_spin_bagage")));

    r->prixTotal = WC_calculerPrixReservation(vol.prixBase, r->classe,
                                           r->repas, r->pmr, r->bagageSup);
    if (r->prixTotal < 0) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Impossible de calculer le prix.");
        return 0;
    }
    WC_afficher_prix(r->prixTotal);

    if (ancienne != NULL) {
        g_strlcpy(r->statut, ancienne->statut, sizeof(r->statut));
        g_strlcpy(r->dateReservation, ancienne->dateReservation,
                  sizeof(r->dateReservation));
    } else {
        g_strlcpy(r->statut, STATUTS[0], sizeof(r->statut));
        maintenant = time(NULL);
        date = localtime(&maintenant);
        if (date == NULL)
            return 0;
        strftime(r->dateReservation, sizeof(r->dateReservation),
                 "%Y-%m-%d %H:%M", date);
    }

    return 1;
}

static int WC_id_saisi(const char *action)
{
    int id = 0;

    if (WC_lire_entier("WC_entry_id", &id) != 1) {
        char WC_texte[160];
        snprintf(WC_texte, sizeof(WC_texte),
                 "Saisissez ou selectionnez l'ID de la reservation a %s.",
                 action);
        WC_callbacks_admin_afficher(GTK_MESSAGE_WARNING, WC_texte);
        return 0;
    }
    return id;
}

/* ---------- Handlers ---------- */

void WC_on_admin_ajouter_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Reservation r;
    char message[TAILLE_MESSAGE];
    char WC_texte[TAILLE_MESSAGE + 64];
    WC_ResultatReservation resultat;

    (void)bouton;
    (void)donnees;

    if (!WC_lire_formulaire(&r, 0, NULL))
        return;

    resultat = WC_ajouterReservation(CHEMIN_RESERVATIONS, &r,
                                  message, sizeof(message));

    if (resultat == RESERVATION_OK) {
        snprintf(WC_texte, sizeof(WC_texte), "%s (ID %d, prix %.2f DT)",
                 message, r.id, r.prixTotal);
        WC_callbacks_admin_afficher(GTK_MESSAGE_INFO, WC_texte);
        WC_vider_formulaire();
    } else {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, message);
    }

    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_modifier_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Reservation ancienne;
    WC_Reservation r;
    char message[TAILLE_MESSAGE];
    WC_ResultatReservation resultat;
    int id;

    (void)bouton;
    (void)donnees;

    id = WC_id_saisi("modifier");
    if (id == 0)
        return;

    if (!WC_callbacks_admin_charger_une(id, &ancienne)) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, "Reservation introuvable.");
        return;
    }
    if (strcmp(ancienne.statut, "ANNULEE") == 0) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_WARNING,
                 "Une reservation annulee ne peut pas etre modifiee.");
        return;
    }
    if (!WC_lire_formulaire(&r, 1, &ancienne))
        return;

    resultat = WC_modifierReservation(CHEMIN_RESERVATIONS, id, &r,
                                   message, sizeof(message));
    WC_callbacks_admin_afficher(resultat == RESERVATION_OK ? GTK_MESSAGE_INFO
                                        : GTK_MESSAGE_ERROR, message);
    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_supprimer_clicked(GtkButton *bouton, gpointer donnees)
{
    char message[TAILLE_MESSAGE];
    WC_ResultatReservation resultat;
    int id;

    (void)bouton;
    (void)donnees;

    id = WC_id_saisi("supprimer");
    if (id == 0)
        return;

    if (!WC_callbacks_admin_confirmer("Supprimer definitivement cette reservation ?"))
        return;

    resultat = WC_supprimerReservation(CHEMIN_RESERVATIONS, id,
                                    message, sizeof(message));
    WC_callbacks_admin_afficher(resultat == RESERVATION_OK ? GTK_MESSAGE_INFO
                                        : GTK_MESSAGE_ERROR, message);

    if (resultat == RESERVATION_OK)
        WC_vider_formulaire();
    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_annuler_clicked(GtkButton *bouton, gpointer donnees)
{
    char message[TAILLE_MESSAGE];
    WC_ResultatReservation resultat;
    double rembourse = 0.0;
    int id;

    (void)bouton;
    (void)donnees;

    id = WC_id_saisi("annuler");
    if (id == 0)
        return;

    if (!WC_callbacks_admin_confirmer("Annuler cette reservation ? "
                   "Le remboursement sera calcule automatiquement."))
        return;

    resultat = WC_annulerReservation(CHEMIN_RESERVATIONS, id, 0,
                                  &rembourse, message, sizeof(message));
    WC_callbacks_admin_afficher(resultat == RESERVATION_OK ? GTK_MESSAGE_INFO
                                        : GTK_MESSAGE_ERROR, message);
    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_vider_clicked(GtkButton *bouton, gpointer donnees)
{
    (void)bouton;
    (void)donnees;
    WC_vider_formulaire();
}

void WC_on_admin_actualiser_clicked(GtkButton *bouton, gpointer donnees)
{
    (void)bouton;
    (void)donnees;
    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_rechercher_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_FiltreReservation filtre;
    int index;

    (void)bouton;
    (void)donnees;

    memset(&filtre, 0, sizeof(filtre));

    if (WC_lire_entier("WC_filtre_id", &filtre.id) < 0 ||
        WC_lire_entier("WC_filtre_passager", &filtre.idPassager) < 0 ||
        WC_lire_entier("WC_filtre_vol", &filtre.idVol) < 0) {
        WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR,
                 "Les criteres ID, passager et vol doivent etre des "
                 "nombres positifs.");
        return;
    }

    index = gtk_combo_box_get_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_FILTRE_CLASSE)));
    if (index > 0 && index <= 3)
        g_strlcpy(filtre.classe, CLASSES_CALLBACKS_ADMIN[index - 1], sizeof(filtre.classe));

    index = gtk_combo_box_get_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_FILTRE_STATUT)));
    if (index > 0 && index <= 2)
        g_strlcpy(filtre.statut, STATUTS[index - 1], sizeof(filtre.statut));

    {
        WC_FiltreAvance avance;
        char erreur[160];

        if (!WC_filtres_lire_admin(&avance, erreur, sizeof(erreur))) {
            WC_callbacks_admin_afficher(GTK_MESSAGE_ERROR, erreur);
            return;
        }
        WC_filtres_definir_actif(&avance);
    }

    WC_admin_rafraichir_tableau(&filtre);
}

void WC_on_admin_effacer_filtre_clicked(GtkButton *bouton, gpointer donnees)
{
    (void)bouton;
    (void)donnees;

    WC_definir_texte("WC_filtre_id", "");
    WC_definir_texte("WC_filtre_passager", "");
    WC_definir_texte("WC_filtre_vol", "");
    WC_filtres_effacer_admin();

    gtk_combo_box_set_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_FILTRE_CLASSE)), 0);
    gtk_combo_box_set_active(
        GTK_COMBO_BOX(WC_admin_obtenir_combo(ADMIN_COMBO_FILTRE_STATUT)), 0);

    WC_admin_rafraichir_tableau(NULL);
}

void WC_on_admin_ligne_selectionnee(GtkTreeView *tree, gpointer donnees)
{
    WC_Reservation r;
    int id;

    (void)tree;
    (void)donnees;

    id = WC_admin_reservation_selectionnee();
    if (id > 0 && WC_callbacks_admin_charger_une(id, &r))
        WC_remplir_formulaire(&r);
}

/* ---------- Connexion des signaux ---------- */

static void WC_callbacks_admin_relier(const char *id, const char *signal, GCallback callback)
{
    GtkWidget *w = WC_callbacks_admin_widget(id);
    if (w != NULL)
        g_signal_connect(w, signal, callback, NULL);
    else
        fprintf(stderr, "Widget introuvable dans le .glade : %s\n", id);
}

void WC_admin_connecter_signaux(GladeXML *xml)
{
    s_xml_callbacks_admin = xml;

    WC_callbacks_admin_relier("WC_btn_ajouter", "clicked", G_CALLBACK(WC_on_admin_ajouter_clicked));
    WC_callbacks_admin_relier("WC_btn_modifier", "clicked", G_CALLBACK(WC_on_admin_modifier_clicked));
    WC_callbacks_admin_relier("WC_btn_supprimer", "clicked", G_CALLBACK(WC_on_admin_supprimer_clicked));
    WC_callbacks_admin_relier("WC_btn_annuler", "clicked", G_CALLBACK(WC_on_admin_annuler_clicked));
    WC_callbacks_admin_relier("WC_btn_vider", "clicked", G_CALLBACK(WC_on_admin_vider_clicked));
    WC_callbacks_admin_relier("WC_btn_actualiser", "clicked", G_CALLBACK(WC_on_admin_actualiser_clicked));
    WC_callbacks_admin_relier("WC_btn_rechercher", "clicked", G_CALLBACK(WC_on_admin_rechercher_clicked));
    WC_callbacks_admin_relier("WC_btn_effacer_filtre", "clicked",
           G_CALLBACK(WC_on_admin_effacer_filtre_clicked));
    WC_callbacks_admin_relier("WC_tree_reservations", "cursor-changed",
           G_CALLBACK(WC_on_admin_ligne_selectionnee));
}

/* ======================================================= ancien WC_integration_admin.c */

#define COL_COULEUR NB_COLONNES
#define COL_MOTIF (NB_COLONNES + 1)

static int s_nb_anomalies = 0;
#include <stdio.h>
#include <string.h>


enum
{
    COL_ID,
    COL_PASSAGER,
    COL_VOL,
    COL_CLASSE,
    COL_SIEGE,
    COL_REPAS,
    COL_PMR,
    COL_BAGAGES,
    COL_PRIX,
    COL_STATUT,
    NB_COLONNES
};

static GladeXML *s_xml_integration_admin = NULL;
static GtkWidget *s_combos[3] = { NULL, NULL, NULL };

/* Cree un combo texte et le place dans un conteneur (GtkHBox) du .glade. */
static GtkWidget *WC_creer_combo(const char *zone,
                              const char * const options[],
                              int WC_nombre)
{
    GtkWidget *conteneur = glade_xml_get_widget(s_xml_integration_admin, zone);
    GtkWidget *combo;
    int i;

    if (conteneur == NULL)
        return NULL;

    combo = gtk_combo_box_new_text();
    for (i = 0; i < WC_nombre; i++)
        gtk_combo_box_append_text(GTK_COMBO_BOX(combo), options[i]);

    gtk_combo_box_set_active(GTK_COMBO_BOX(combo), 0);
    gtk_box_pack_start(GTK_BOX(conteneur), combo, TRUE, TRUE, 0);
    gtk_widget_show(combo);
    return combo;
}

static void WC_creer_colonnes(void)
{
    static const char * const titres[NB_COLONNES] = {
        "ID", "Passager", "Vol", "Classe", "Siege",
        "Repas", "PMR", "Bagages", "Prix (DT)", "Statut"
    };
    GtkWidget *tree = glade_xml_get_widget(s_xml_integration_admin, "WC_tree_reservations");
    GtkListStore *modele;
    int c;

    if (tree == NULL)
        return;

    modele = gtk_list_store_new(NB_COLONNES + 2,
                                G_TYPE_INT, G_TYPE_INT, G_TYPE_INT,
                                G_TYPE_STRING, G_TYPE_STRING,
                                G_TYPE_STRING, G_TYPE_STRING,
                                G_TYPE_INT,
                                G_TYPE_STRING, G_TYPE_STRING,
                                G_TYPE_STRING, G_TYPE_STRING);

    gtk_tree_view_set_model(GTK_TREE_VIEW(tree), GTK_TREE_MODEL(modele));
    g_object_unref(modele);
    gtk_tree_view_set_tooltip_column(GTK_TREE_VIEW(tree), COL_MOTIF);

    for (c = 0; c < NB_COLONNES; c++) {
        GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *colonne = gtk_tree_view_column_new_with_attributes(
            titres[c], renderer, "text", c,
            "foreground", COL_COULEUR, NULL);

        gtk_tree_view_column_set_sort_column_id(colonne, c);
        gtk_tree_view_column_set_resizable(colonne, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree), colonne);
    }
}

void WC_admin_initialiser_interface(GladeXML *xml)
{
    static const char * const classes[] = {
        "Economique", "Affaires", "Premiere"
    };
    static const char * const filtre_classes[] = {
        "Tous", "Economique", "Affaires", "Premiere"
    };
    static const char * const filtre_statuts[] = {
        "Tous", "CONFIRMEE", "ANNULEE"
    };

    s_xml_integration_admin = xml;
    WC_saisie_limiter_admin(xml);
    WC_filtres_initialiser_admin(xml);

    WC_creer_colonnes();

    s_combos[ADMIN_COMBO_CLASSE] =
        WC_creer_combo("WC_zone_combo_classe", classes, 3);
    s_combos[ADMIN_COMBO_FILTRE_CLASSE] =
        WC_creer_combo("WC_zone_filtre_classe", filtre_classes, 4);
    s_combos[ADMIN_COMBO_FILTRE_STATUT] =
        WC_creer_combo("WC_zone_filtre_statut", filtre_statuts, 3);

    WC_admin_rafraichir_tableau(NULL);
}

GtkWidget *WC_admin_obtenir_combo(WC_AdminCombo quel)
{
    return s_combos[quel];
}

void WC_admin_rafraichir_tableau(const WC_FiltreReservation *filtre)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    static WC_Reservation resultat[MAX_RESERVATIONS];
    GtkWidget *tree;
    GtkWidget *info;
    GtkListStore *modele;
    const WC_Reservation *affichage = liste;
    size_t WC_nombre = 0;
    size_t total = 0;
    size_t i;
    char WC_texte[220];

    if (s_xml_integration_admin == NULL)
        return;

    tree = glade_xml_get_widget(s_xml_integration_admin, "WC_tree_reservations");
    if (tree == NULL)
        return;

    modele = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tree)));
    if (modele == NULL)
        return;

    gtk_list_store_clear(modele);

    if (WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                            MAX_RESERVATIONS, &WC_nombre)) {
        total = WC_nombre;
        if (filtre != NULL) {
            total = WC_filtrerReservations(liste, WC_nombre, filtre,
                                        resultat, MAX_RESERVATIONS);
            affichage = resultat;
        }
    }

    if (WC_filtres_avance_actif()) {
        size_t j = 0;

        for (i = 0; i < total; i++) {
            if (WC_filtres_correspond(&affichage[i]))
                resultat[j++] = affichage[i];
        }
        affichage = resultat;
        total = j;
    }

    s_nb_anomalies = 0;

    for (i = 0; i < total; i++) {
        GtkTreeIter iter;
        char prix[32];
        char motif[160];
        gchar *motif_xml = NULL;
        const char *couleur = NULL;

        snprintf(prix, sizeof(prix), "%.2f", affichage[i].prixTotal);

        if (g_ascii_strncasecmp(affichage[i].statut, "annul", 5) == 0) {
            couleur = "#888888";
        } else {
            size_t k;

            for (k = 0; k < WC_nombre; k++) {
                if (liste[k].id == affichage[i].id)
                    break;
            }
            if (k < WC_nombre &&
                WC_ia_anomalie(liste, WC_nombre, k, motif, sizeof(motif))) {
                couleur = "#C0392B";
                motif_xml = g_markup_escape_text(motif, -1);
                s_nb_anomalies++;
            }
        }

        gtk_list_store_append(modele, &iter);
        gtk_list_store_set(modele, &iter,
                           COL_ID, affichage[i].id,
                           COL_PASSAGER, affichage[i].idPassager,
                           COL_VOL, affichage[i].idVol,
                           COL_CLASSE, affichage[i].classe,
                           COL_SIEGE, affichage[i].siege,
                           COL_REPAS, affichage[i].repas ? "Oui" : "Non",
                           COL_PMR, affichage[i].pmr ? "Oui" : "Non",
                           COL_BAGAGES, affichage[i].bagageSup,
                           COL_PRIX, prix,
                           COL_STATUT, affichage[i].statut,
                           COL_COULEUR, couleur,
                           COL_MOTIF, motif_xml,
                           -1);
        g_free(motif_xml);
    }

    info = glade_xml_get_widget(s_xml_integration_admin, "WC_label_info");
    if (info != NULL) {
        snprintf(WC_texte, sizeof(WC_texte),
                 "%lu reservation(s) affichee(s).%s", (unsigned long)total,
                 WC_reservationsLignesIgnorees() > 0
                 ? "  ATTENTION : lignes invalides ignorees dans reservations.txt."
                 : "");
        if (s_nb_anomalies > 0) {
            char suite[64];

            snprintf(suite, sizeof(suite), "  %d anomalie(s) en rouge.",
                     s_nb_anomalies);
            g_strlcat(WC_texte, suite, sizeof(WC_texte));
        }
        gtk_label_set_text(GTK_LABEL(info), WC_texte);
    }
}

int WC_admin_reservation_selectionnee(void)
{
    GtkWidget *tree;
    GtkTreeSelection *selection;
    GtkTreeModel *modele;
    GtkTreeIter iter;
    int id = 0;

    if (s_xml_integration_admin == NULL)
        return 0;

    tree = glade_xml_get_widget(s_xml_integration_admin, "WC_tree_reservations");
    if (tree == NULL)
        return 0;

    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    if (gtk_tree_selection_get_selected(selection, &modele, &iter))
        gtk_tree_model_get(modele, &iter, COL_ID, &id, -1);

    return id;
}
#undef COL_COULEUR
#undef COL_MOTIF

/* ======================================================= ancien WC_vue_client.c */
#include <stdio.h>
#include <gtk/gtk.h>
#include <glade/glade.h>


#define INTERFACE_CLIENT "interface/WC_reservation_client.glade"

int WC_ouvrir_vue_client(int idPassager)
{
    GladeXML *xml;
    GtkWidget *fenetre;

    if (!WC_passagerExiste(idPassager)) {
        fprintf(stderr, "Erreur : le passager %d n'existe pas dans %s\n",
                idPassager, CHEMIN_PASSAGERS);
        return 0;
    }

    g_idPassagerConnecte = idPassager;

    xml = glade_xml_new(INTERFACE_CLIENT, "WC_fenetre_client", NULL);
    if (xml == NULL) {
        fprintf(stderr, "Erreur : impossible de charger %s\n",
                INTERFACE_CLIENT);
        return 0;
    }

    fenetre = glade_xml_get_widget(xml, "WC_fenetre_client");
    if (fenetre == NULL) {
        fprintf(stderr, "Erreur : fenetre_client introuvable.\n");
        return 0;
    }

    WC_client_initialiser_interface(xml);
    WC_client_connecter_signaux(xml);

    g_signal_connect(fenetre, "destroy", G_CALLBACK(WC_fenetre_fermee), NULL);

    WC_design_client(fenetre, gtk_label_get_text(GTK_LABEL(glade_xml_get_widget(xml, "WC_label_client_bienvenue"))));
    WC_ia_brancher_client(fenetre, idPassager);
    WC_plus_brancher_client(fenetre, idPassager);
    return 1;
}
#undef INTERFACE_CLIENT

/* ======================================================= ancien WC_callbacks_client.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <glib/gstdio.h>

typedef struct
{
    int index;
    int repas;
    int pmr;
    int bagages;
} WC_Options;

static GladeXML *s_xml_callbacks_client = NULL;

static const char * const CLASSES_CALLBACKS_CLIENT[3] = {
    "Economique", "Affaires", "Premiere"
};
static const double COEFF[3] = { 1.0, 1.8, 2.7 };

static GtkWidget *WC_callbacks_client_widget(const char *id)
{
    return glade_xml_get_widget(s_xml_callbacks_client, id);
}

static void WC_callbacks_client_afficher(GtkMessageType type, const char *WC_texte)
{
    GtkWidget *dialogue = gtk_message_dialog_new(
        GTK_WINDOW(WC_callbacks_client_widget("WC_fenetre_client")),
        GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", WC_texte);

    gtk_dialog_run(GTK_DIALOG(dialogue));
    gtk_widget_destroy(dialogue);
}

static int WC_callbacks_client_confirmer(const char *question)
{
    GtkWidget *dialogue = gtk_message_dialog_new(
        GTK_WINDOW(WC_callbacks_client_widget("WC_fenetre_client")),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "%s", question);
    gint reponse = gtk_dialog_run(GTK_DIALOG(dialogue));

    gtk_widget_destroy(dialogue);
    return reponse == GTK_RESPONSE_YES;
}

static void WC_mettre_label(const char *id, const char *WC_texte)
{
    GtkWidget *w = WC_callbacks_client_widget(id);
    if (w != NULL)
        gtk_label_set_text(GTK_LABEL(w), WC_texte);
}

static gchar *WC_texte_entree(const char *id)
{
    GtkWidget *w = WC_callbacks_client_widget(id);
    gchar *WC_texte;

    if (w == NULL)
        return g_strdup("");

    WC_texte = g_strdup(gtk_entry_get_text(GTK_ENTRY(w)));
    g_strstrip(WC_texte);
    return WC_texte;
}

static int WC_lire_siege(const char *id, char *sortie, size_t taille)
{
    gchar *brut = WC_texte_entree(id);
    gchar *siege = g_ascii_strup(brut, -1);
    int ok = WC_siegeValide(siege);

    if (ok)
        g_strlcpy(sortie, siege, taille);

    g_free(brut);
    g_free(siege);
    return ok;
}

static int WC_callbacks_client_charger_une(int id, WC_Reservation *sortie)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    int WC_position;

    if (!WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                             MAX_RESERVATIONS, &WC_nombre))
        return 0;

    WC_position = WC_trouverReservationParId(liste, WC_nombre, id);
    if (WC_position < 0)
        return 0;

    *sortie = liste[WC_position];
    return 1;
}

static int WC_vol_deja_parti(const WC_Vol *vol)
{
    struct tm t;
    time_t depart;

    memset(&t, 0, sizeof(t));
    if (sscanf(vol->dateDepart, "%d-%d-%d %d:%d",
               &t.tm_year, &t.tm_mon, &t.tm_mday,
               &t.tm_hour, &t.tm_min) != 5)
        return 1;

    t.tm_year -= 1900;
    t.tm_mon -= 1;
    t.tm_isdst = -1;
    depart = mktime(&t);

    return depart == (time_t)-1 || depart <= time(NULL);
}

static int WC_lire_options(WC_Options *o)
{
    GtkWidget *combo = WC_client_obtenir_combo_classe();

    if (combo == NULL)
        return 0;

    o->index = gtk_combo_box_get_active(GTK_COMBO_BOX(combo));
    if (o->index < 0 || o->index > 2)
        return 0;

    o->repas = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_client_widget("WC_check_client_repas"))) ? 1 : 0;
    o->pmr = gtk_toggle_button_get_active(
        GTK_TOGGLE_BUTTON(WC_callbacks_client_widget("WC_check_client_pmr"))) ? 1 : 0;
    o->bagages = gtk_spin_button_get_value_as_int(
        GTK_SPIN_BUTTON(WC_callbacks_client_widget("WC_spin_client_bagage")));
    return 1;
}

static void WC_ajouter_indication_dynamique(const WC_Vol *vol, double prix,
                                         char *detail, size_t taille)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    char explication[200];
    char ligne[420];
    double dyn;

    if (vol->prixBase <= 0)
        return;
    if (!WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                             MAX_RESERVATIONS, &WC_nombre))
        WC_nombre = 0;

    dyn = WC_ia_prix_dynamique(vol,
                            WC_ia_compter_reservations(liste, WC_nombre, vol->id),
                            time(NULL), explication, sizeof(explication));
    snprintf(ligne, sizeof(ligne),
             "\n\nIndication tarif dynamique : %.2f DT\n(%s)\n"
             "Affichage seulement : le prix facture reste le TOTAL ci-dessus.",
             prix * dyn / vol->prixBase, explication);
    g_strlcat(detail, ligne, taille);
}

int  pont_remise(void);
void pont_points(double prix, int gagne);

static double WC_prix_et_detail(const WC_Vol *vol, const WC_Options *o,
                             char *detail, size_t taille)
{
    double prix = WC_calculerPrixReservation(vol->prixBase, CLASSES_CALLBACKS_CLIENT[o->index],
                                          o->repas, o->pmr, o->bagages);
    char ligne[160];

    if (prix > 0) prix = prix * (100 - pont_remise()) / 100;

    if (prix < 0 || detail == NULL)
        return prix;

    snprintf(detail, taille,
             "Vol %d : %s -> %s\n\n"
             "Tarif de base : %.2f DT\n"
             "Classe %s (x%.1f) : %.2f DT\n",
             vol->id, vol->villeDepart, vol->villeArrivee,
             vol->prixBase, CLASSES_CALLBACKS_CLIENT[o->index], COEFF[o->index],
             vol->prixBase * COEFF[o->index]);

    if (o->repas)
        g_strlcat(detail, "Repas particulier : +25.00 DT\n", taille);

    if (o->bagages > 0) {
        snprintf(ligne, sizeof(ligne),
                 "Bagages supplementaires (%d x 30) : +%.2f DT\n",
                 o->bagages, o->bagages * 30.0);
        g_strlcat(detail, ligne, taille);
    }

    if (o->pmr)
        g_strlcat(detail, "Assistance PMR : gratuite\n", taille);

    snprintf(ligne, sizeof(ligne), "\nTOTAL : %.2f DT", prix);
    g_strlcat(detail, ligne, taille);
    WC_ajouter_indication_dynamique(vol, prix, detail, taille);
    return prix;
}

static void WC_apercu_prix(void)
{
    WC_Vol vol;
    WC_Options o;
    char WC_texte[64];
    double prix;
    int idVol = WC_client_vol_selectionne();

    if (idVol == 0 || !WC_lireVol(idVol, &vol) || !WC_lire_options(&o)) {
        WC_mettre_label("WC_label_client_prix", "");
        return;
    }

    prix = WC_prix_et_detail(&vol, &o, NULL, 0);
    if (prix < 0) {
        WC_mettre_label("WC_label_client_prix", "");
        return;
    }

    snprintf(WC_texte, sizeof(WC_texte), "Prix total : %.2f DT", prix);
    WC_mettre_label("WC_label_client_prix", WC_texte);
}

static void WC_corriger_villes(gchar **depart, gchar **arrivee,
                            char *message, size_t taille)
{
    const char *ids[2] = { "WC_rech_depart", "WC_rech_arrivee" };
    gchar **champs[2];
    char propose[80];
    int k;

    champs[0] = depart;
    champs[1] = arrivee;
    message[0] = '\0';

    for (k = 0; k < 2; k++) {
        g_strstrip(*champs[k]);
        if ((*champs[k])[0] != '\0' &&
            WC_ia_corriger_ville(*champs[k], propose, sizeof(propose)) == 2) {
            char ligne[240];
            GtkWidget *w = WC_callbacks_client_widget(ids[k]);

            snprintf(ligne, sizeof(ligne), "%s%s -> %s",
                     message[0] != '\0' ? " ; " : "", *champs[k], propose);
            g_strlcat(message, ligne, taille);
            if (w != NULL)
                gtk_entry_set_text(GTK_ENTRY(w), propose);
            g_free(*champs[k]);
            *champs[k] = g_strdup(propose);
        }
    }
}

static int WC_ia_contient(const char *WC_texte, const char *motif)
{
    gchar *a;
    gchar *b;
    int r;

    if (motif == NULL || motif[0] == '\0')
        return 1;
    a = g_ascii_strdown(WC_texte, -1);
    b = g_ascii_strdown(motif, -1);
    r = strstr(a, b) != NULL;
    g_free(a);
    g_free(b);
    return r;
}

static void WC_on_client_recommander_clicked(GtkButton *bouton, gpointer donnees)
{
    static WC_Vol vols[MAX_VOLS];
    static WC_Vol cand[MAX_VOLS];
    static double prix[MAX_VOLS];
    static WC_Reservation liste[MAX_RESERVATIONS];
    gchar *depart = WC_texte_entree("WC_rech_depart");
    gchar *arrivee = WC_texte_entree("WC_rech_arrivee");
    gchar *date = WC_texte_entree("WC_rech_date");
    char message[200];
    char maintenant_txt[32];
    char WC_texte[480];
    size_t nombre_res = 0;
    size_t nv;
    size_t nc = 0;
    size_t i;
    time_t maintenant = time(NULL);
    int best;

    (void)bouton;
    (void)donnees;

    g_strstrip(date);
    WC_corriger_villes(&depart, &arrivee, message, sizeof(message));
    WC_client_rafraichir_vols(depart, arrivee, date);

    strftime(maintenant_txt, sizeof(maintenant_txt), "%Y-%m-%d %H:%M",
             localtime(&maintenant));
    if (!WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                             MAX_RESERVATIONS, &nombre_res))
        nombre_res = 0;

    nv = WC_listerVols(vols, MAX_VOLS);
    for (i = 0; i < nv; i++) {
        if (!WC_ia_contient(vols[i].villeDepart, depart) ||
            !WC_ia_contient(vols[i].villeArrivee, arrivee))
            continue;
        if (date[0] != '\0' &&
            strncmp(vols[i].dateDepart, date, strlen(date)) != 0)
            continue;
        if (strcmp(vols[i].dateDepart, maintenant_txt) <= 0)
            continue;

        cand[nc] = vols[i];
        prix[nc] = WC_ia_prix_dynamique(
            &cand[nc], WC_ia_compter_reservations(liste, nombre_res, cand[nc].id),
            maintenant, NULL, 0);
        nc++;
    }

    best = WC_ia_meilleur_vol(cand, prix, nc);
    if (best < 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_INFO,
                 "Aucun vol a venir ne correspond a la recherche.");
    } else {
        GtkWidget *tree = WC_callbacks_client_widget("WC_tree_vols");

        if (tree != NULL) {
            GtkTreeModel *m = gtk_tree_view_get_model(GTK_TREE_VIEW(tree));
            GtkTreeIter it;
            gboolean ok = gtk_tree_model_get_iter_first(m, &it);

            while (ok) {
                int id = 0;

                gtk_tree_model_get(m, &it, 0, &id, -1);
                if (id == cand[best].id) {
                    GtkTreePath *WC_chemin = gtk_tree_model_get_path(m, &it);

                    gtk_tree_selection_select_iter(
                        gtk_tree_view_get_selection(GTK_TREE_VIEW(tree)), &it);
                    gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(tree), WC_chemin,
                                                 NULL, FALSE, 0, 0);
                    gtk_tree_path_free(WC_chemin);
                    break;
                }
                ok = gtk_tree_model_iter_next(m, &it);
            }
        }

        snprintf(WC_texte, sizeof(WC_texte),
                 "Vol recommande : %d (%s -> %s)\n"
                 "Depart : %s\n"
                 "Prix indicatif : %.2f DT, duree %d min, %s\n\n"
                 "Critere : meilleur compromis entre prix, duree et escales.",
                 cand[best].id, cand[best].villeDepart,
                 cand[best].villeArrivee, cand[best].dateDepart,
                 prix[best], WC_dureeVolMinutes(&cand[best]),
                 cand[best].escales == 0 ? "direct" : "avec escale(s)");
        WC_callbacks_client_afficher(GTK_MESSAGE_INFO, WC_texte);
    }

    g_free(depart);
    g_free(arrivee);
    g_free(date);
}

static void WC_creer_bouton_recommander(void)
{
    GtkWidget *boite = WC_callbacks_client_widget("hbox_recherche_vol");
    GtkWidget *bouton;

    if (boite == NULL)
        return;

    bouton = gtk_button_new_with_label("Recommander");
    gtk_box_pack_start(GTK_BOX(boite), bouton, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(boite), bouton, 8);
    g_signal_connect(bouton, "clicked",
                     G_CALLBACK(WC_on_client_recommander_clicked), NULL);
    gtk_widget_show(bouton);
}

void WC_on_client_rechercher_vol_clicked(GtkButton *bouton, gpointer donnees)
{
    gchar *depart = WC_texte_entree("WC_rech_depart");
    gchar *arrivee = WC_texte_entree("WC_rech_arrivee");
    gchar *date = WC_texte_entree("WC_rech_date");

    (void)bouton;
    (void)donnees;

    {
        char message[200];

        WC_corriger_villes(&depart, &arrivee, message, sizeof(message));
        WC_client_rafraichir_vols(depart, arrivee, date);
        if (message[0] != '\0') {
            char info[260];

            snprintf(info, sizeof(info), "Ville corrigee : %s", message);
            WC_mettre_label("WC_label_client_info_vols", info);
        }
    }

    g_free(depart);
    g_free(arrivee);
    g_free(date);
}

void WC_on_client_tous_vols_clicked(GtkButton *bouton, gpointer donnees)
{
    GtkWidget *w;
    const char *ids[3] = { "WC_rech_depart", "WC_rech_arrivee", "WC_rech_date" };
    int i;

    (void)bouton;
    (void)donnees;

    for (i = 0; i < 3; i++) {
        w = WC_callbacks_client_widget(ids[i]);
        if (w != NULL)
            gtk_entry_set_text(GTK_ENTRY(w), "");
    }

    WC_client_reinitialiser_filtre_escales();
    WC_client_rafraichir_vols(NULL, NULL, NULL);
}

void WC_on_client_option_changee(GtkWidget *w, gpointer donnees)
{
    (void)w;
    (void)donnees;
    WC_apercu_prix();
}

void WC_on_client_calculer_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Vol vol;
    WC_Options o;
    char detail[1024];
    int idVol = WC_client_vol_selectionne();

    (void)bouton;
    (void)donnees;

    if (idVol == 0 || !WC_lireVol(idVol, &vol)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Selectionnez d'abord un vol dans la liste.");
        return;
    }
    if (!WC_lire_options(&o) ||
        WC_prix_et_detail(&vol, &o, detail, sizeof(detail)) < 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Impossible de calculer le prix.");
        return;
    }

    WC_apercu_prix();
    WC_callbacks_client_afficher(GTK_MESSAGE_INFO, detail);
}

void WC_on_client_reserver_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Vol vol;
    WC_Options o;
    WC_Reservation r;
    char detail[512];
    char question[640];
    char message[TAILLE_MESSAGE];
    char WC_texte[TAILLE_MESSAGE + 64];
    WC_ResultatReservation resultat;
    time_t maintenant;
    struct tm *date;
    int idVol;

    (void)bouton;
    (void)donnees;

    if (g_idPassagerConnecte <= 0 || !WC_passagerExiste(g_idPassagerConnecte)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Passager connecte inconnu.");
        return;
    }

    idVol = WC_client_vol_selectionne();
    if (idVol == 0 || !WC_lireVol(idVol, &vol)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Selectionnez d'abord un vol dans la liste.");
        return;
    }

    if (WC_vol_deja_parti(&vol)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR,
                 "Ce vol est deja parti : reservation impossible.");
        return;
    }

    if (!WC_lire_options(&o)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Choisissez une classe.");
        return;
    }

    memset(&r, 0, sizeof(r));
    if (!WC_lire_siege("WC_entry_client_siege", r.siege, sizeof(r.siege))) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR,
                 "Siege invalide. Format attendu : numero + lettre A-F "
                 "(ex : 12A).");
        return;
    }

    r.prixTotal = WC_prix_et_detail(&vol, &o, detail, sizeof(detail));
    if (r.prixTotal < 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Impossible de calculer le prix.");
        return;
    }

    snprintf(question, sizeof(question),
             "%s\n\nSiege : %s\n\nConfirmer la reservation ?",
             detail, r.siege);
    if (!WC_callbacks_client_confirmer(question))
        return;

    r.id = WC_prochainIdReservation(CHEMIN_RESERVATIONS);
    r.idPassager = g_idPassagerConnecte;
    r.idVol = idVol;
    g_strlcpy(r.classe, CLASSES_CALLBACKS_CLIENT[o.index], sizeof(r.classe));
    r.repas = o.repas;
    r.pmr = o.pmr;
    r.bagageSup = o.bagages;
    g_strlcpy(r.statut, "CONFIRMEE", sizeof(r.statut));

    maintenant = time(NULL);
    date = localtime(&maintenant);
    if (date == NULL)
        return;
    strftime(r.dateReservation, sizeof(r.dateReservation),
             "%Y-%m-%d %H:%M", date);

    resultat = WC_ajouterReservation(CHEMIN_RESERVATIONS, &r,
                                  message, sizeof(message));

    if (resultat == RESERVATION_OK) {
        pont_points(r.prixTotal, 1);
        snprintf(WC_texte, sizeof(WC_texte),
                 "%s\nNumero : %d - Total : %.2f DT",
                 message, r.id, r.prixTotal);
        WC_callbacks_client_afficher(GTK_MESSAGE_INFO, WC_texte);
    } else {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, message);
    }

    WC_client_rafraichir_reservations();
}

void WC_on_client_changer_siege_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Reservation ancienne;
    WC_Reservation nouvelle;
    char siege[TAILLE_SIEGE];
    char message[TAILLE_MESSAGE];
    WC_ResultatReservation resultat;
    int id = WC_client_reservation_selectionnee();

    (void)bouton;
    (void)donnees;

    if (id == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Selectionnez d'abord une reservation dans la liste.");
        return;
    }
    if (!WC_callbacks_client_charger_une(id, &ancienne) ||
        ancienne.idPassager != g_idPassagerConnecte) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Reservation introuvable.");
        return;
    }
    if (strcmp(ancienne.statut, "ANNULEE") == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Une reservation annulee ne peut pas etre modifiee.");
        return;
    }
    if (!WC_lire_siege("WC_entry_client_nouveau_siege", siege, sizeof(siege))) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR,
                 "Siege invalide. Format attendu : numero + lettre A-F "
                 "(ex : 12A).");
        return;
    }
    if (strcmp(siege, ancienne.siege) == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_INFO, "C'est deja votre siege.");
        return;
    }

    nouvelle = ancienne;
    g_strlcpy(nouvelle.siege, siege, sizeof(nouvelle.siege));

    resultat = WC_modifierReservation(CHEMIN_RESERVATIONS, id, &nouvelle,
                                   message, sizeof(message));
    WC_callbacks_client_afficher(resultat == RESERVATION_OK ? GTK_MESSAGE_INFO
                                        : GTK_MESSAGE_ERROR, message);
    WC_client_rafraichir_reservations();
}

void WC_on_client_annuler_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Reservation r;
    char message[TAILLE_MESSAGE];
    char question[TAILLE_MESSAGE];
    WC_ResultatReservation resultat;
    double apercu = 0.0;
    double rembourse = 0.0;
    int id = WC_client_reservation_selectionnee();

    (void)bouton;
    (void)donnees;

    if (id == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Selectionnez d'abord une reservation dans la liste.");
        return;
    }
    if (!WC_callbacks_client_charger_une(id, &r) || r.idPassager != g_idPassagerConnecte) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Reservation introuvable.");
        return;
    }
    if (strcmp(r.statut, "ANNULEE") == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING, "Cette reservation est deja annulee.");
        return;
    }
    if (!WC_calculerRemboursement(r.idVol, r.prixTotal, &apercu)) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR,
                 "Impossible de calculer le remboursement.");
        return;
    }

    snprintf(question, sizeof(question),
             "Annuler la reservation %d ?\n\n"
             "Montant paye : %.2f DT\nRemboursement : %.2f DT\n\n"
             "(100 %% au-dela de 48 h, 50 %% entre 24 h et 48 h, "
             "0 %% en deca de 24 h)",
             id, r.prixTotal, apercu);
    if (!WC_callbacks_client_confirmer(question))
        return;

    resultat = WC_annulerReservation(CHEMIN_RESERVATIONS, id,
                                  g_idPassagerConnecte, &rembourse,
                                  message, sizeof(message));
    if (resultat == RESERVATION_OK) pont_points(r.prixTotal, 0);
    WC_callbacks_client_afficher(resultat == RESERVATION_OK ? GTK_MESSAGE_INFO
                                        : GTK_MESSAGE_ERROR, message);
    WC_client_rafraichir_reservations();
}

void WC_on_client_actualiser_clicked(GtkButton *bouton, gpointer donnees)
{
    (void)bouton;
    (void)donnees;
    WC_client_rafraichir_reservations();
    WC_on_client_rechercher_vol_clicked(NULL, NULL);
}

/* ---------- carte d'embarquement (PDF) ---------- */

static void WC_on_client_carte_clicked(GtkButton *bouton, gpointer donnees)
{
    WC_Reservation r;
    char WC_chemin[128];
    char erreur[200];
    char commande[256];
    char info[160];
    int id = WC_client_reservation_selectionnee();

    (void)bouton;
    (void)donnees;

    if (id == 0) {
        WC_callbacks_client_afficher(GTK_MESSAGE_WARNING,
                 "Selectionnez d'abord une reservation dans la liste.");
        return;
    }
    if (!WC_callbacks_client_charger_une(id, &r) || r.idPassager != g_idPassagerConnecte) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, "Reservation introuvable.");
        return;
    }

    g_mkdir_with_parents("cartes", 0755);
    snprintf(WC_chemin, sizeof(WC_chemin), "cartes/carte_%d.pdf", id);

    if (!WC_carte_creer(&r, WC_chemin, erreur, sizeof(erreur))) {
        WC_callbacks_client_afficher(GTK_MESSAGE_ERROR, erreur);
        return;
    }

    snprintf(info, sizeof(info), "Carte creee : %s", WC_chemin);
    WC_mettre_label("WC_label_client_info", info);

    snprintf(commande, sizeof(commande), "xdg-open \"%s\"", WC_chemin);
    if (!g_spawn_command_line_async(commande, NULL))
        WC_callbacks_client_afficher(GTK_MESSAGE_INFO, info);
}

static void WC_creer_bouton_carte(void)
{
    GtkWidget *boite = WC_callbacks_client_widget("hbox_actions_res");
    GtkWidget *bouton;

    if (boite == NULL || !GTK_IS_BOX(boite))
        return;

    bouton = gtk_button_new_with_label("Carte d'embarquement");
    g_signal_connect(bouton, "clicked",
                     G_CALLBACK(WC_on_client_carte_clicked), NULL);
    gtk_box_pack_start(GTK_BOX(boite), bouton, FALSE, FALSE, 0);
    gtk_box_reorder_child(GTK_BOX(boite), bouton, 5);
    gtk_widget_show(bouton);
}

static void WC_callbacks_client_relier(const char *id, const char *signal, GCallback callback)
{
    GtkWidget *w = WC_callbacks_client_widget(id);

    if (w != NULL)
        g_signal_connect(w, signal, callback, NULL);
    else
        fprintf(stderr, "Widget introuvable dans le .glade : %s\n", id);
}

void WC_client_connecter_signaux(GladeXML *xml)
{
    s_xml_callbacks_client = xml;

    WC_callbacks_client_relier("WC_btn_client_rechercher_vol", "clicked",
           G_CALLBACK(WC_on_client_rechercher_vol_clicked));
    WC_creer_bouton_recommander();
    WC_callbacks_client_relier("WC_btn_client_tous_vols", "clicked",
           G_CALLBACK(WC_on_client_tous_vols_clicked));
    WC_callbacks_client_relier("WC_btn_client_calculer", "clicked",
           G_CALLBACK(WC_on_client_calculer_clicked));
    WC_callbacks_client_relier("WC_btn_client_reserver", "clicked",
           G_CALLBACK(WC_on_client_reserver_clicked));
    WC_callbacks_client_relier("WC_btn_client_changer_siege", "clicked",
           G_CALLBACK(WC_on_client_changer_siege_clicked));
    WC_creer_bouton_carte();
    WC_callbacks_client_relier("WC_btn_client_annuler", "clicked",
           G_CALLBACK(WC_on_client_annuler_clicked));
    WC_callbacks_client_relier("WC_btn_client_actualiser", "clicked",
           G_CALLBACK(WC_on_client_actualiser_clicked));

    WC_callbacks_client_relier("WC_tree_vols", "cursor-changed",
           G_CALLBACK(WC_on_client_option_changee));
    WC_callbacks_client_relier("WC_check_client_repas", "toggled",
           G_CALLBACK(WC_on_client_option_changee));
    WC_callbacks_client_relier("WC_check_client_pmr", "toggled",
           G_CALLBACK(WC_on_client_option_changee));
    WC_callbacks_client_relier("WC_spin_client_bagage", "value-changed",
           G_CALLBACK(WC_on_client_option_changee));

    if (WC_client_obtenir_combo_classe() != NULL)
        g_signal_connect(WC_client_obtenir_combo_classe(), "changed",
                         G_CALLBACK(WC_on_client_option_changee), NULL);
}

/* ======================================================= ancien WC_integration_client.c */
#include <stdio.h>
#include <string.h>
#include <glib.h>


enum
{
    RES_ID, RES_VOL, RES_TRAJET, RES_DEPART,
    RES_CLASSE, RES_SIEGE, RES_PRIX, RES_STATUT, RES_NB
};

enum
{
    VOL_ID, VOL_DEPART, VOL_ARRIVEE, VOL_DATE_DEP,
    VOL_DATE_ARR, VOL_DUREE, VOL_ESCALES, VOL_PRIX, VOL_NB
};

static GladeXML *s_xml_integration_client = NULL;
static GtkWidget *s_combo_classe = NULL;

static void WC_preparer_tableau(const char *id_arbre, GType types[], int nb,
                             const char * const titres[])
{
    GtkWidget *tree = glade_xml_get_widget(s_xml_integration_client, id_arbre);
    GtkListStore *modele;
    int c;

    if (tree == NULL)
        return;

    modele = gtk_list_store_newv(nb, types);
    gtk_tree_view_set_model(GTK_TREE_VIEW(tree), GTK_TREE_MODEL(modele));
    g_object_unref(modele);

    for (c = 0; c < nb; c++) {
        GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *colonne = gtk_tree_view_column_new_with_attributes(
            titres[c], renderer, "text", c, NULL);

        gtk_tree_view_column_set_sort_column_id(colonne, c);
        gtk_tree_view_column_set_resizable(colonne, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree), colonne);
    }
}

static void WC_colorer_cellule(GtkTreeViewColumn *colonne,
                            GtkCellRenderer *renderer,
                            GtkTreeModel *modele, GtkTreeIter *iter,
                            gpointer donnees)
{
    gchar *statut = NULL;

    (void)colonne;
    (void)donnees;

    gtk_tree_model_get(modele, iter, RES_STATUT, &statut, -1);
    if (statut != NULL && g_ascii_strncasecmp(statut, "annul", 5) == 0)
        g_object_set(renderer, "foreground", "#888888", NULL);
    else
        g_object_set(renderer, "foreground-set", FALSE, NULL);
    g_free(statut);
}

static void WC_griser_annulees(GtkWidget *tree)
{
    GList *colonnes;
    GList *c;

    if (g_object_get_data(G_OBJECT(tree), "griser_ok") != NULL)
        return;

    colonnes = gtk_tree_view_get_columns(GTK_TREE_VIEW(tree));
    for (c = colonnes; c != NULL; c = c->next) {
        GtkTreeViewColumn *col = GTK_TREE_VIEW_COLUMN(c->data);
        GList *rends = gtk_cell_layout_get_cells(GTK_CELL_LAYOUT(col));
        GList *r;

        for (r = rends; r != NULL; r = r->next)
            gtk_tree_view_column_set_cell_data_func(
                col, GTK_CELL_RENDERER(r->data), WC_colorer_cellule,
                NULL, NULL);
        g_list_free(rends);
    }
    g_list_free(colonnes);
    g_object_set_data(G_OBJECT(tree), "griser_ok", GINT_TO_POINTER(1));
}

static int WC_lire_nom_passager(int id, char *sortie, size_t taille)
{
    FILE *fichier = fopen(CHEMIN_PASSAGERS, "r");
    char ligne[512];

    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        int idLu;
        char nom[80];
        char prenom[80];

        if (sscanf(ligne, "%d;%79[^;];%79[^;]", &idLu, nom, prenom) == 3 &&
            idLu == id) {
            snprintf(sortie, taille, "%s %s", prenom, nom);
            fclose(fichier);
            return 1;
        }
    }

    fclose(fichier);
    return 0;
}

static void WC_formater_duree(const WC_Vol *vol, char *sortie, size_t taille)
{
    int minutes = WC_dureeVolMinutes(vol);

    if (minutes < 0)
        snprintf(sortie, taille, "?");
    else
        snprintf(sortie, taille, "%dh%02d", minutes / 60, minutes % 60);
}

static int WC_integration_client_contient(const char *WC_texte, const char *motif)
{
    gchar *t;
    gchar *m;
    int resultat;

    if (motif == NULL || motif[0] == '\0')
        return 1;

    t = g_ascii_strdown(WC_texte, -1);
    m = g_ascii_strdown(motif, -1);
    resultat = strstr(t, m) != NULL;
    g_free(t);
    g_free(m);
    return resultat;
}

static GtkWidget *s_combo_escales_integration_client = NULL;

static void WC_sur_escales_changees(GtkWidget *w, gpointer donnees)
{
    GtkWidget *d = glade_xml_get_widget(s_xml_integration_client, "WC_rech_depart");
    GtkWidget *a = glade_xml_get_widget(s_xml_integration_client, "WC_rech_arrivee");
    GtkWidget *t = glade_xml_get_widget(s_xml_integration_client, "WC_rech_date");

    (void)w;
    (void)donnees;

    WC_client_rafraichir_vols(d ? gtk_entry_get_text(GTK_ENTRY(d)) : NULL,
                           a ? gtk_entry_get_text(GTK_ENTRY(a)) : NULL,
                           t ? gtk_entry_get_text(GTK_ENTRY(t)) : NULL);
}

void WC_client_reinitialiser_filtre_escales(void)
{
    if (s_combo_escales_integration_client != NULL)
        gtk_combo_box_set_active(GTK_COMBO_BOX(s_combo_escales_integration_client), 0);
}

void WC_client_initialiser_interface(GladeXML *xml)
{
    static const char * const titres_res[RES_NB] = {
        "ID", "Vol", "Trajet", "Depart", "Classe",
        "Siege", "Prix (DT)", "Statut"
    };
    static const char * const titres_vol[VOL_NB] = {
        "Vol", "Depart", "Arrivee", "Date depart",
        "Date arrivee", "Duree", "Escales", "Prix de base (DT)"
    };
    GType types_res[RES_NB] = {
        G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING
    };
    GType types_vol[VOL_NB] = {
        G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING
    };
    GtkWidget *zone;
    GtkWidget *bienvenue;
    char nom[170];
    char WC_texte[256];

    s_xml_integration_client = xml;
    WC_saisie_limiter_client(xml);

    WC_preparer_tableau("WC_tree_mes_reservations", types_res, RES_NB, titres_res);
    WC_preparer_tableau("WC_tree_vols", types_vol, VOL_NB, titres_vol);

    zone = glade_xml_get_widget(s_xml_integration_client, "WC_zone_client_classe");
    if (zone != NULL) {
        s_combo_classe = gtk_combo_box_new_text();
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_classe), "Economique");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_classe), "Affaires");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_classe), "Premiere");
        gtk_combo_box_set_active(GTK_COMBO_BOX(s_combo_classe), 0);
        gtk_box_pack_start(GTK_BOX(zone), s_combo_classe, TRUE, TRUE, 0);
        gtk_widget_show(s_combo_classe);
    }

    zone = glade_xml_get_widget(s_xml_integration_client, "WC_zone_rech_escales");
    if (zone != NULL) {
        s_combo_escales_integration_client = gtk_combo_box_new_text();
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_integration_client), "Tous");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_integration_client), "Direct");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_integration_client), "Avec escale(s)");
        gtk_combo_box_set_active(GTK_COMBO_BOX(s_combo_escales_integration_client), 0);
        gtk_box_pack_start(GTK_BOX(zone), s_combo_escales_integration_client, TRUE, TRUE, 0);
        g_signal_connect(s_combo_escales_integration_client, "changed",
                         G_CALLBACK(WC_sur_escales_changees), NULL);
        gtk_widget_show(s_combo_escales_integration_client);
    }

    bienvenue = glade_xml_get_widget(s_xml_integration_client, "WC_label_client_bienvenue");
    if (bienvenue != NULL) {
        if (WC_lire_nom_passager(g_idPassagerConnecte, nom, sizeof(nom)))
            snprintf(WC_texte, sizeof(WC_texte),
                     "<big><b>Bienvenue, %s</b></big>  (passager no %d)",
                     nom, g_idPassagerConnecte);
        else
            snprintf(WC_texte, sizeof(WC_texte),
                     "<big><b>Passager no %d</b></big>",
                     g_idPassagerConnecte);
        gtk_label_set_markup(GTK_LABEL(bienvenue), WC_texte);
    }

    WC_client_rafraichir_reservations();
    WC_client_rafraichir_vols(NULL, NULL, NULL);
}

GtkWidget *WC_client_obtenir_combo_classe(void)
{
    return s_combo_classe;
}

void WC_client_rafraichir_reservations(void)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    GtkWidget *tree;
    GtkWidget *info;
    GtkListStore *modele;
    size_t WC_nombre = 0;
    size_t i;
    unsigned long affichees = 0;
    char WC_texte[96];

    if (s_xml_integration_client == NULL)
        return;

    tree = glade_xml_get_widget(s_xml_integration_client, "WC_tree_mes_reservations");
    if (tree == NULL)
        return;

    modele = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tree)));
    gtk_list_store_clear(modele);
    WC_griser_annulees(tree);

    if (WC_chargerReservations(CHEMIN_RESERVATIONS, liste,
                            MAX_RESERVATIONS, &WC_nombre)) {
        for (i = 0; i < WC_nombre; i++) {
            WC_Vol vol;
            GtkTreeIter iter;
            char trajet[200] = "?";
            char depart[40] = "?";
            char prix[32];

            if (liste[i].idPassager != g_idPassagerConnecte)
                continue;

            if (WC_lireVol(liste[i].idVol, &vol)) {
                snprintf(trajet, sizeof(trajet), "%s -> %s",
                         vol.villeDepart, vol.villeArrivee);
                g_strlcpy(depart, vol.dateDepart, sizeof(depart));
            }

            snprintf(prix, sizeof(prix), "%.2f", liste[i].prixTotal);

            gtk_list_store_append(modele, &iter);
            gtk_list_store_set(modele, &iter,
                               RES_ID, liste[i].id,
                               RES_VOL, liste[i].idVol,
                               RES_TRAJET, trajet,
                               RES_DEPART, depart,
                               RES_CLASSE, liste[i].classe,
                               RES_SIEGE, liste[i].siege,
                               RES_PRIX, prix,
                               RES_STATUT, liste[i].statut,
                               -1);
            affichees++;
        }
    }

    info = glade_xml_get_widget(s_xml_integration_client, "WC_label_client_info");
    if (info != NULL) {
        snprintf(WC_texte, sizeof(WC_texte), "%lu reservation(s).", affichees);
        gtk_label_set_text(GTK_LABEL(info), WC_texte);
    }
}

void WC_client_rafraichir_vols(const char *depart,
                            const char *arrivee,
                            const char *date)
{
    static WC_Vol vols[MAX_VOLS];
    GtkWidget *tree;
    GtkWidget *info;
    GtkListStore *modele;
    size_t WC_nombre;
    size_t i;
    unsigned long affiches = 0;
    char WC_texte[96];

    if (s_xml_integration_client == NULL)
        return;

    tree = glade_xml_get_widget(s_xml_integration_client, "WC_tree_vols");
    if (tree == NULL)
        return;

    modele = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tree)));
    gtk_list_store_clear(modele);

    WC_nombre = WC_listerVols(vols, MAX_VOLS);

    for (i = 0; i < WC_nombre; i++) {
        GtkTreeIter iter;
        char duree[16];
        char esc[24];
        char prix[32];

        if (!WC_integration_client_contient(vols[i].villeDepart, depart) ||
            !WC_integration_client_contient(vols[i].villeArrivee, arrivee))
            continue;

        if (date != NULL && date[0] != '\0' &&
            strncmp(vols[i].dateDepart, date, strlen(date)) != 0)
            continue;

        if (s_combo_escales_integration_client != NULL) {
            int mode = gtk_combo_box_get_active(GTK_COMBO_BOX(s_combo_escales_integration_client));

            if (mode == 1 && vols[i].escales != 0)
                continue;
            if (mode == 2 && vols[i].escales == 0)
                continue;
        }

        WC_formater_duree(&vols[i], duree, sizeof(duree));
        if (vols[i].escales == 0)
            snprintf(esc, sizeof(esc), "Direct");
        else
            snprintf(esc, sizeof(esc), "%d escale(s)", vols[i].escales);
        snprintf(prix, sizeof(prix), "%.2f", vols[i].prixBase);

        gtk_list_store_append(modele, &iter);
        gtk_list_store_set(modele, &iter,
                           VOL_ID, vols[i].id,
                           VOL_DEPART, vols[i].villeDepart,
                           VOL_ARRIVEE, vols[i].villeArrivee,
                           VOL_DATE_DEP, vols[i].dateDepart,
                           VOL_DATE_ARR, vols[i].dateArrivee,
                           VOL_DUREE, duree,
                           VOL_ESCALES, esc,
                           VOL_PRIX, prix,
                           -1);
        affiches++;
    }

    info = glade_xml_get_widget(s_xml_integration_client, "WC_label_client_info_vols");
    if (info != NULL) {
        snprintf(WC_texte, sizeof(WC_texte), "%lu vol(s) trouve(s).", affiches);
        gtk_label_set_text(GTK_LABEL(info), WC_texte);
    }
}

static int WC_id_selectionne(const char *id_arbre)
{
    GtkWidget *tree;
    GtkTreeSelection *selection;
    GtkTreeModel *modele;
    GtkTreeIter iter;
    int id = 0;

    if (s_xml_integration_client == NULL)
        return 0;

    tree = glade_xml_get_widget(s_xml_integration_client, id_arbre);
    if (tree == NULL)
        return 0;

    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    if (gtk_tree_selection_get_selected(selection, &modele, &iter))
        gtk_tree_model_get(modele, &iter, 0, &id, -1);

    return id;
}

int WC_client_reservation_selectionnee(void)
{
    return WC_id_selectionne("WC_tree_mes_reservations");
}

int WC_client_vol_selectionne(void)
{
    return WC_id_selectionne("WC_tree_vols");
}

/* ======================================================= ancien WC_reservation.c */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <ctype.h>

#define FICHIER_RESERVATIONS "data/reservations.txt"
#define FICHIER_VOLS "data/vols.txt"
#define FICHIER_PASSAGERS "data/passagers_reservations.txt"

static void WC_retirerFinLigne(char *WC_texte)
{
    size_t n;
    if (WC_texte == NULL) return;
    n = strlen(WC_texte);
    while (n > 0 && (WC_texte[n - 1] == '\n' || WC_texte[n - 1] == '\r')) {
        WC_texte[--n] = '\0';
    }
}

static void WC_nettoyerEspaces(char *WC_texte)
{
    char *debut;
    size_t n;

    if (WC_texte == NULL) return;

    debut = WC_texte;
    while (*debut && isspace((unsigned char)*debut)) debut++;

    if (debut != WC_texte) memmove(WC_texte, debut, strlen(debut) + 1);

    n = strlen(WC_texte);
    while (n > 0 && isspace((unsigned char)WC_texte[n - 1])) {
        WC_texte[--n] = '\0';
    }
}

static int WC_texteValide(const char *WC_texte)
{
    return WC_texte != NULL && WC_texte[0] != '\0' &&
           strchr(WC_texte, ';') == NULL &&
           strchr(WC_texte, '\n') == NULL &&
           strchr(WC_texte, '\r') == NULL;
}

static int WC_convertirEntier(const char *WC_texte, int *valeur)
{
    char *fin;
    long n;

    if (WC_texte == NULL || valeur == NULL || WC_texte[0] == '\0') return 0;

    n = strtol(WC_texte, &fin, 10);
    if (*fin != '\0' || n < -2147483647L - 1L || n > 2147483647L) return 0;

    *valeur = (int)n;
    return 1;
}

static int WC_convertirDouble(const char *WC_texte, double *valeur)
{
    char *fin;
    double n;

    if (WC_texte == NULL || valeur == NULL || WC_texte[0] == '\0') return 0;

    n = strtod(WC_texte, &fin);
    if (*fin != '\0') return 0;

    *valeur = n;
    return 1;
}

static int WC_decouperLigne(char *ligne, char *champs[], int WC_maximum)
{
    int n = 0;
    char *debut = ligne;
    char *p = ligne;

    while (1) {
        if (*p == ';' || *p == '\0') {
            if (n >= WC_maximum) return -1;

            if (*p == ';') {
                *p = '\0';
                champs[n++] = debut;
                debut = p + 1;
            } else {
                champs[n++] = debut;
                break;
            }
        }
        p++;
    }

    return n;
}

static int g_lignesIgnorees = 0;

int WC_reservationsLignesIgnorees(void)
{
    return g_lignesIgnorees;
}

/* Analyse une ligne du fichier. Retourne 1 si elle est valide, 0 sinon. */
static int WC_analyserReservation(char *ligne, WC_Reservation *r)
{
    char *champs[11];

    if (WC_decouperLigne(ligne, champs, 11) != 11)
        return 0;

    memset(r, 0, sizeof(*r));

    if (!WC_convertirEntier(champs[0], &r->id) ||
        !WC_convertirEntier(champs[1], &r->idPassager) ||
        !WC_convertirEntier(champs[2], &r->idVol) ||
        !WC_convertirEntier(champs[5], &r->repas) ||
        !WC_convertirEntier(champs[6], &r->pmr) ||
        !WC_convertirEntier(champs[7], &r->bagageSup) ||
        !WC_convertirDouble(champs[8], &r->prixTotal))
        return 0;

    if (strlen(champs[3]) >= sizeof(r->classe) ||
        strlen(champs[4]) >= sizeof(r->siege) ||
        strlen(champs[9]) >= sizeof(r->statut) ||
        strlen(champs[10]) >= sizeof(r->dateReservation))
        return 0;

    if (r->id <= 0 || r->idPassager <= 0 || r->idVol <= 0 ||
        (r->repas != 0 && r->repas != 1) ||
        (r->pmr != 0 && r->pmr != 1) ||
        r->bagageSup < 0 || r->prixTotal < 0)
        return 0;

    strcpy(r->classe, champs[3]);
    strcpy(r->siege, champs[4]);
    strcpy(r->statut, champs[9]);
    strcpy(r->dateReservation, champs[10]);
    return 1;
}

int WC_chargerReservations(const char *WC_chemin,
                        WC_Reservation reservations[],
                        size_t WC_capacite,
                        size_t *WC_nombre)
{
    FILE *fichier;
    char ligne[TAILLE_LIGNE];
    size_t compteur = 0;

    if (WC_chemin == NULL || reservations == NULL || WC_nombre == NULL)
        return 0;

    *WC_nombre = 0;
    g_lignesIgnorees = 0;

    fichier = fopen(WC_chemin, "r");
    if (fichier == NULL)
        return 0;

    while (compteur < WC_capacite && fgets(ligne, sizeof(ligne), fichier) != NULL) {
        WC_Reservation r;

        WC_retirerFinLigne(ligne);
        WC_nettoyerEspaces(ligne);
        if (ligne[0] == '\0')
            continue;

        if (WC_analyserReservation(ligne, &r) &&
            !WC_reservationIdExiste(reservations, compteur, r.id))
            reservations[compteur++] = r;
        else
            g_lignesIgnorees++;
    }

    fclose(fichier);
    *WC_nombre = compteur;
    return 1;
}

int WC_sauvegarderReservations(const char *WC_chemin,
                            const WC_Reservation reservations[],
                            size_t WC_nombre)
{
    FILE *fichier;
    size_t i;

    if (WC_chemin == NULL || (reservations == NULL && WC_nombre > 0)) return 0;

    fichier = fopen(WC_chemin, "w");
    if (fichier == NULL) return 0;

    for (i = 0; i < WC_nombre; i++) {
        const WC_Reservation *r = &reservations[i];

        if (fprintf(fichier, "%d;%d;%d;%s;%s;%d;%d;%d;%.2f;%s;%s\n",
                    r->id, r->idPassager, r->idVol,
                    r->classe, r->siege, r->repas, r->pmr,
                    r->bagageSup, r->prixTotal, r->statut,
                    r->dateReservation) < 0) {
            fclose(fichier);
            return 0;
        }
    }

    if (fclose(fichier) != 0) return 0;
    return 1;
}

int WC_reservationIdExiste(const WC_Reservation reservations[],
                        size_t WC_nombre, int id)
{
    size_t i;

    if (reservations == NULL) return 0;

    for (i = 0; i < WC_nombre; i++) {
        if (reservations[i].id == id) return 1;
    }

    return 0;
}

int WC_reservationSiegeOccupe(const WC_Reservation reservations[],
                           size_t WC_nombre, int idVol,
                           const char *siege, int ignorerId)
{
    size_t i;

    if (reservations == NULL || siege == NULL) return 0;
    for (i = 0; i < WC_nombre; i++) {
        const WC_Reservation *r = &reservations[i];

        if (r->id != ignorerId &&
            r->idVol == idVol &&
            strcmp(r->siege, siege) == 0 &&
            strcmp(r->statut, "ANNULEE") != 0) {
            return 1;
        }
    }

    return 0;
}

int WC_reservationPassagerExiste(const WC_Reservation reservations[],
                              size_t WC_nombre, int idPassager,
                              int idVol, int ignorerId)
{
    size_t i;

    if (reservations == NULL) return 0;

    for (i = 0; i < WC_nombre; i++) {
        const WC_Reservation *r = &reservations[i];

        if (r->id != ignorerId &&
            r->idPassager == idPassager &&
            r->idVol == idVol &&
            strcmp(r->statut, "ANNULEE") != 0) {
            return 1;
        }
    }

    return 0;
}

int WC_validerReservation(const WC_Reservation *r)
{
    if (r == NULL) return 0;
    if (r->id <= 0 || r->idPassager <= 0 || r->idVol <= 0) return 0;
    if (!WC_texteValide(r->classe) || !WC_texteValide(r->siege)) return 0;
    if (!WC_texteValide(r->statut) || !WC_texteValide(r->dateReservation)) return 0;

    if (strcmp(r->classe, "Economique") != 0 &&
        strcmp(r->classe, "Affaires") != 0 &&
        strcmp(r->classe, "Premiere") != 0) return 0;

    if ((r->repas != 0 && r->repas != 1) ||
        (r->pmr != 0 && r->pmr != 1) ||
        r->bagageSup < 0 || r->prixTotal < 0) return 0;

    if (strcmp(r->statut, "CONFIRMEE") != 0 &&
        strcmp(r->statut, "ANNULEE") != 0) return 0;

    return 1;
}


double WC_calculerPrixReservation(double prixBase,
                               const char *classe,
                               int repas,
                               int pmr,
                               int bagageSup)
{
    double prix;

    if (prixBase < 0 || classe == NULL ||
        (repas != 0 && repas != 1) ||
        (pmr != 0 && pmr != 1) || bagageSup < 0) {
        return -1.0;
    }

    if (strcmp(classe, "Economique") == 0) {
        prix = prixBase;
    } else if (strcmp(classe, "Affaires") == 0) {
        prix = prixBase * 1.8;
    } else if (strcmp(classe, "Premiere") == 0) {
        prix = prixBase * 2.7;
    } else {
        return -1.0;
    }

    if (repas) prix += 25.0;
    prix += bagageSup * 30.0;

    return prix;
}


static int WC_lireHoraireVol(int idVol, struct tm *depart)
{
    FILE *fichier;
    char ligne[512];

    if (depart == NULL) return 0;

    fichier = fopen(FICHIER_VOLS, "r");
    if (fichier == NULL) return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        int id;
        char villeDepart[80];
        char villeArrivee[80];
        char dateDepart[32];
        char dateArrivee[32];
        double prixBase;

        int n = sscanf(ligne, "%d;%79[^;];%79[^;];%31[^;];%31[^;];%lf",
                       &id, villeDepart, villeArrivee,
                       dateDepart, dateArrivee, &prixBase);

        if (n == 6 && id == idVol) {
            memset(depart, 0, sizeof(*depart));

            if (sscanf(dateDepart, "%d-%d-%d %d:%d",
                       &depart->tm_year, &depart->tm_mon,
                       &depart->tm_mday, &depart->tm_hour,
                       &depart->tm_min) != 5) {
                fclose(fichier);
                return 0;
            }

            depart->tm_year -= 1900;
            depart->tm_mon -= 1;
            depart->tm_sec = 0;
            depart->tm_isdst = -1;

            fclose(fichier);
            return 1;
        }
    }

    fclose(fichier);
    return 0;
}

int WC_volExiste(int idVol)
{
    struct tm depart;
    return WC_lireHoraireVol(idVol, &depart);
}


int WC_calculerRemboursement(int idVol, double prixPaye,
                          double *montantRembourse)
{
    struct tm depart;
    time_t maintenant;
    time_t dateDepart;
    double heuresRestantes;

    if (montantRembourse == NULL || prixPaye < 0) return 0;
    if (!WC_lireHoraireVol(idVol, &depart)) return 0;

    maintenant = time(NULL);
    dateDepart = mktime(&depart);

    if (dateDepart == (time_t)-1) return 0;

    heuresRestantes = difftime(dateDepart, maintenant) / 3600.0;

    if (heuresRestantes > 48.0) {
        *montantRembourse = prixPaye;
    } else if (heuresRestantes >= 24.0) {
        *montantRembourse = prixPaye * 0.50;
    } else {
        *montantRembourse = 0.0;
    }

    return 1;
}


int WC_trouverReservationParId(const WC_Reservation reservations[],
                            size_t WC_nombre,
                            int id)
{
    size_t i;

    if (reservations == NULL || id <= 0)
        return -1;

    for (i = 0; i < WC_nombre; i++) {
        if (reservations[i].id == id)
            return (int)i;
    }

    return -1;
}

size_t WC_filtrerReservations(const WC_Reservation reservations[],
                           size_t WC_nombre,
                           const WC_FiltreReservation *filtre,
                           WC_Reservation resultat[],
                           size_t WC_capacite)
{
    size_t i;
    size_t compteur = 0;

    if (reservations == NULL || filtre == NULL ||
        resultat == NULL)
        return 0;

    for (i = 0; i < WC_nombre && compteur < WC_capacite; i++) {
        const WC_Reservation *r = &reservations[i];

        if (filtre->id > 0 && r->id != filtre->id)
            continue;

        if (filtre->idPassager > 0 &&
            r->idPassager != filtre->idPassager)
            continue;

        if (filtre->idVol > 0 && r->idVol != filtre->idVol)
            continue;

        if (filtre->classe[0] != '\0' &&
            strcmp(r->classe, filtre->classe) != 0)
            continue;

        if (filtre->statut[0] != '\0' &&
            strcmp(r->statut, filtre->statut) != 0)
            continue;

        resultat[compteur++] = *r;
    }

    return compteur;
}

static void WC_definirMessage(char *message, size_t taille,
                           const char *WC_texte)
{
    if (message != NULL && taille > 0)
        snprintf(message, taille, "%s", WC_texte);
}

WC_ResultatReservation WC_ajouterReservation(
    const char *WC_chemin,
    const WC_Reservation *reservation,
    char *message,
    size_t tailleMessage)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;

    if (WC_chemin == NULL || reservation == NULL) {
        WC_definirMessage(message, tailleMessage, "Argument invalide.");
        return RESERVATION_ERREUR_ARGUMENT;
    }

    if (!WC_validerReservation(reservation)) {
        WC_definirMessage(message, tailleMessage, "Donnees invalides.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_chargerReservations(WC_chemin, liste, MAX_RESERVATIONS, &WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Lecture impossible.");
        return RESERVATION_ERREUR_LECTURE;
    }

    if (WC_nombre >= MAX_RESERVATIONS) {
        WC_definirMessage(message, tailleMessage, "Capacite maximale atteinte.");
        return RESERVATION_ERREUR_ECRITURE;
    }

    if (WC_reservationIdExiste(liste, WC_nombre, reservation->id)) {
        WC_definirMessage(message, tailleMessage, "Identifiant deja utilise.");
        return RESERVATION_ID_EXISTANT;
    }

    if (WC_volDejaParti(reservation->idVol)) {
        WC_definirMessage(message, tailleMessage,
                       "Ce vol est deja parti : reservation impossible.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_volExiste(reservation->idVol)) {
        WC_definirMessage(message, tailleMessage, "Vol inexistant.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_siegeCompatibleClasse(reservation->siege, reservation->classe)) {
        int pmin = 0, pmax = 0;
        char WC_texte[TAILLE_MESSAGE];
        WC_plageSieges(reservation->classe, &pmin, &pmax);
        snprintf(WC_texte, sizeof(WC_texte),
                 "Siege incompatible avec la classe %s : rangees %d a %d.",
                 reservation->classe, pmin, pmax);
        WC_definirMessage(message, tailleMessage, WC_texte);
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (WC_reservationSiegeOccupe(liste, WC_nombre, reservation->idVol,
                               reservation->siege, -1)) {
        WC_definirMessage(message, tailleMessage, "Siege deja occupe.");
        return RESERVATION_SIEGE_OCCUPE;
    }

    if (WC_reservationPassagerExiste(liste, WC_nombre,
                                  reservation->idPassager,
                                  reservation->idVol, -1)) {
        WC_definirMessage(message, tailleMessage,
                       "Ce passager a deja une reservation pour ce vol.");
        return RESERVATION_DOUBLON_PASSAGER_VOL;
    }

    {
        char messageConflit[TAILLE_MESSAGE];

        int conflit = WC_detecterConflitHoraire(
            FICHIER_VOLS,
            liste,
            WC_nombre,
            reservation,
            -1,
            messageConflit,
            sizeof(messageConflit)
        );

        if (conflit == 1) {
            WC_definirMessage(message, tailleMessage, messageConflit);
            return RESERVATION_DONNEES_INVALIDES;
        }

        if (conflit == -1) {
            WC_definirMessage(message, tailleMessage,
                           "Impossible de verifier les horaires des vols.");
            return RESERVATION_ERREUR_LECTURE;
        }
    }

    liste[WC_nombre++] = *reservation;

    if (!WC_sauvegarderReservations(WC_chemin, liste, WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Ecriture impossible.");
        return RESERVATION_ERREUR_ECRITURE;
    }

    WC_definirMessage(message, tailleMessage, "Reservation ajoutee.");
    return RESERVATION_OK;
}

WC_ResultatReservation WC_modifierReservation(
    const char *WC_chemin,
    int id,
    const WC_Reservation *nouvelleReservation,
    char *message,
    size_t tailleMessage)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    WC_Reservation candidate;
    size_t WC_nombre = 0;
    int WC_position;

    if (WC_chemin == NULL || nouvelleReservation == NULL || id <= 0) {
        WC_definirMessage(message, tailleMessage, "Argument invalide.");
        return RESERVATION_ERREUR_ARGUMENT;
    }

    if (!WC_chargerReservations(WC_chemin, liste, MAX_RESERVATIONS, &WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Lecture impossible.");
        return RESERVATION_ERREUR_LECTURE;
    }

    WC_position = WC_trouverReservationParId(liste, WC_nombre, id);
    if (WC_position < 0) {
        WC_definirMessage(message, tailleMessage, "Reservation introuvable.");
        return RESERVATION_NON_TROUVEE;
    }

    candidate = *nouvelleReservation;
    candidate.id = id;

    if (!WC_validerReservation(&candidate)) {
        WC_definirMessage(message, tailleMessage, "Donnees invalides.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_volExiste(candidate.idVol)) {
        WC_definirMessage(message, tailleMessage, "Vol inexistant.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_siegeCompatibleClasse(candidate.siege, candidate.classe)) {
        int pmin = 0, pmax = 0;
        char WC_texte[TAILLE_MESSAGE];
        WC_plageSieges(candidate.classe, &pmin, &pmax);
        snprintf(WC_texte, sizeof(WC_texte),
                 "Siege incompatible avec la classe %s : rangees %d a %d.",
                 candidate.classe, pmin, pmax);
        WC_definirMessage(message, tailleMessage, WC_texte);
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (WC_reservationSiegeOccupe(liste, WC_nombre, candidate.idVol,
                               candidate.siege, id)) {
        WC_definirMessage(message, tailleMessage, "Siege deja occupe.");
        return RESERVATION_SIEGE_OCCUPE;
    }

    if (WC_reservationPassagerExiste(liste, WC_nombre,
                                  candidate.idPassager,
                                  candidate.idVol, id)) {
        WC_definirMessage(message, tailleMessage,
                       "Reservation deja existante pour ce vol.");
        return RESERVATION_DOUBLON_PASSAGER_VOL;
    }

    {
        char messageConflit[TAILLE_MESSAGE];
        int conflit = WC_detecterConflitHoraire(
            FICHIER_VOLS, liste, WC_nombre, &candidate, id,
            messageConflit, sizeof(messageConflit));

        if (conflit == 1) {
            WC_definirMessage(message, tailleMessage, messageConflit);
            return RESERVATION_DONNEES_INVALIDES;
        }

        if (conflit == -1) {
            WC_definirMessage(message, tailleMessage,
                           "Impossible de verifier les horaires des vols.");
            return RESERVATION_ERREUR_LECTURE;
        }
    }

    liste[WC_position] = candidate;

    if (!WC_sauvegarderReservations(WC_chemin, liste, WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Ecriture impossible.");
        return RESERVATION_ERREUR_ECRITURE;
    }

    WC_definirMessage(message, tailleMessage, "Reservation modifiee.");
    return RESERVATION_OK;
}

WC_ResultatReservation WC_supprimerReservation(
    const char *WC_chemin,
    int id,
    char *message,
    size_t tailleMessage)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    int WC_position;

    if (WC_chemin == NULL || id <= 0) {
        WC_definirMessage(message, tailleMessage, "Argument invalide.");
        return RESERVATION_ERREUR_ARGUMENT;
    }

    if (!WC_chargerReservations(WC_chemin, liste, MAX_RESERVATIONS, &WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Lecture impossible.");
        return RESERVATION_ERREUR_LECTURE;
    }

    WC_position = WC_trouverReservationParId(liste, WC_nombre, id);
    if (WC_position < 0) {
        WC_definirMessage(message, tailleMessage, "Reservation introuvable.");
        return RESERVATION_NON_TROUVEE;
    }

    memmove(&liste[WC_position], &liste[WC_position + 1],
            (WC_nombre - (size_t)WC_position - 1) * sizeof(WC_Reservation));
    WC_nombre--;

    if (!WC_sauvegarderReservations(WC_chemin, liste, WC_nombre)) {
        WC_definirMessage(message, tailleMessage, "Ecriture impossible.");
        return RESERVATION_ERREUR_ECRITURE;
    }

    WC_definirMessage(message, tailleMessage, "Reservation supprimee.");
    return RESERVATION_OK;
}

const char *WC_messageResultatReservation(WC_ResultatReservation resultat)
{
    switch (resultat) {
        case RESERVATION_OK:
            return "Operation reussie.";
        case RESERVATION_ERREUR_ARGUMENT:
            return "Argument invalide.";
        case RESERVATION_ERREUR_LECTURE:
            return "Erreur de lecture du fichier.";
        case RESERVATION_ERREUR_ECRITURE:
            return "Erreur d'ecriture du fichier.";
        case RESERVATION_ID_EXISTANT:
            return "Identifiant deja utilise.";
        case RESERVATION_DOUBLON_PASSAGER_VOL:
            return "Reservation deja existante pour ce vol.";
        case RESERVATION_SIEGE_OCCUPE:
            return "Siege deja occupe.";
        case RESERVATION_NON_TROUVEE:
            return "Reservation introuvable.";
        case RESERVATION_DONNEES_INVALIDES:
            return "Donnees invalides.";
        default:
            return "Erreur inconnue.";
    }
}

static int WC_lireIntervalleVol(const char *cheminVols,
                             int idVol,
                             time_t *debut,
                             time_t *fin)
{
    FILE *fichier;
    char ligne[512];

    if (cheminVols == NULL || debut == NULL || fin == NULL)
        return 0;

    fichier = fopen(cheminVols, "r");
    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        int id;
        char villeDepart[80];
        char villeArrivee[80];
        char dateDepart[32];
        char dateArrivee[32];
        double prixBase;
        struct tm td = {0};
        struct tm ta = {0};

        if (sscanf(ligne, "%d;%79[^;];%79[^;];%31[^;];%31[^;];%lf",
                   &id, villeDepart, villeArrivee,
                   dateDepart, dateArrivee, &prixBase) != 6) {
            continue;
        }

        if (id != idVol)
            continue;

        if (sscanf(dateDepart, "%d-%d-%d %d:%d",
                   &td.tm_year, &td.tm_mon, &td.tm_mday,
                   &td.tm_hour, &td.tm_min) != 5 ||
            sscanf(dateArrivee, "%d-%d-%d %d:%d",
                   &ta.tm_year, &ta.tm_mon, &ta.tm_mday,
                   &ta.tm_hour, &ta.tm_min) != 5) {
            fclose(fichier);
            return 0;
        }

        td.tm_year -= 1900;
        td.tm_mon -= 1;
        td.tm_isdst = -1;

        ta.tm_year -= 1900;
        ta.tm_mon -= 1;
        ta.tm_isdst = -1;

        *debut = mktime(&td);
        *fin = mktime(&ta);

        fclose(fichier);

        return *debut != (time_t)-1 &&
               *fin != (time_t)-1 &&
               *fin > *debut;
    }

    fclose(fichier);
    return 0;
}

int WC_detecterConflitHoraire(
    const char *cheminVols,
    const WC_Reservation reservations[],
    size_t WC_nombre,
    const WC_Reservation *candidate,
    int idExclu,
    char *message,
    size_t tailleMessage)
{
    time_t debutCandidat;
    time_t finCandidat;
    size_t i;

    if (cheminVols == NULL || reservations == NULL ||
        candidate == NULL) {
        WC_definirMessage(message, tailleMessage, "Argument invalide.");
        return -1;
    }

    if (strcmp(candidate->statut, "ANNULEE") == 0)
        return 0;

    if (!WC_lireIntervalleVol(cheminVols, candidate->idVol,
                           &debutCandidat, &finCandidat)) {
        WC_definirMessage(message, tailleMessage,
                       "Vol candidat introuvable ou horaires invalides.");
        return -1;
    }

    for (i = 0; i < WC_nombre; i++) {
        const WC_Reservation *r = &reservations[i];
        time_t debutExistant;
        time_t finExistant;

        if (r->id == idExclu)
            continue;

        if (r->idPassager != candidate->idPassager)
            continue;

        if (strcmp(r->statut, "ANNULEE") == 0)
            continue;

        if (!WC_lireIntervalleVol(cheminVols, r->idVol,
                               &debutExistant, &finExistant))
            continue;

        if (debutCandidat < finExistant &&
            debutExistant < finCandidat) {
            WC_definirMessage(message, tailleMessage,
                           "Conflit horaire avec une autre reservation.");
            return 1;
        }
    }

    WC_definirMessage(message, tailleMessage, "Aucun conflit horaire.");
    return 0;
}
#undef FICHIER_RESERVATIONS
#undef FICHIER_VOLS
#undef FICHIER_PASSAGERS

/* ======================================================= ancien WC_outils.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>


int g_idPassagerConnecte = 0;

static void WC_ecrireMessage(char *message, size_t taille, const char *WC_texte)
{
    if (message != NULL && taille > 0)
        snprintf(message, taille, "%s", WC_texte);
}

static int WC_analyserLigneVol(const char *ligne, WC_Vol *vol)
{
    int n;

    vol->escales = 0;
    n = sscanf(ligne, "%d;%79[^;];%79[^;];%31[^;];%31[^;];%lf;%d",
               &vol->id, vol->villeDepart, vol->villeArrivee,
               vol->dateDepart, vol->dateArrivee,
               &vol->prixBase, &vol->escales);

    if (n == 6)
        return 1;
    return n == 7 && vol->escales >= 0 && vol->escales <= 5;
}

int WC_lireVol(int idVol, WC_Vol *vol)
{
    FILE *fichier;
    char ligne[512];
    WC_Vol courant;

    if (vol == NULL || idVol <= 0)
        return 0;

    fichier = fopen(CHEMIN_VOLS, "r");
    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        if (WC_analyserLigneVol(ligne, &courant) && courant.id == idVol) {
            *vol = courant;
            fclose(fichier);
            return 1;
        }
    }

    fclose(fichier);
    return 0;
}

size_t WC_listerVols(WC_Vol vols[], size_t WC_capacite)
{
    FILE *fichier;
    char ligne[512];
    size_t n = 0;

    if (vols == NULL)
        return 0;

    fichier = fopen(CHEMIN_VOLS, "r");
    if (fichier == NULL)
        return 0;

    while (n < WC_capacite && fgets(ligne, sizeof(ligne), fichier) != NULL) {
        if (WC_analyserLigneVol(ligne, &vols[n]))
            n++;
    }

    fclose(fichier);
    return n;
}

static int WC_convertirDate(const char *WC_texte, time_t *resultat)
{
    struct tm t;

    memset(&t, 0, sizeof(t));
    if (sscanf(WC_texte, "%d-%d-%d %d:%d",
               &t.tm_year, &t.tm_mon, &t.tm_mday,
               &t.tm_hour, &t.tm_min) != 5)
        return 0;

    t.tm_year -= 1900;
    t.tm_mon -= 1;
    t.tm_isdst = -1;

    *resultat = mktime(&t);
    return *resultat != (time_t)-1;
}

int WC_dureeVolMinutes(const WC_Vol *vol)
{
    time_t debut, fin;

    if (vol == NULL)
        return -1;
    if (!WC_convertirDate(vol->dateDepart, &debut) ||
        !WC_convertirDate(vol->dateArrivee, &fin))
        return -1;
    if (fin <= debut)
        return -1;

    return (int)(difftime(fin, debut) / 60.0);
}

int WC_passagerExiste(int idPassager)
{
    FILE *fichier;
    char ligne[512];

    if (idPassager <= 0)
        return 0;

    fichier = fopen(CHEMIN_PASSAGERS, "r");
    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        char *fin;
        long id = strtol(ligne, &fin, 10);

        if (fin != ligne && *fin == ';' && id == idPassager) {
            fclose(fichier);
            return 1;
        }
    }

    fclose(fichier);
    return 0;
}

int WC_siegeValide(const char *siege)
{
    size_t n, i;

    if (siege == NULL)
        return 0;

    n = strlen(siege);
    if (n < 2 || n > 3)
        return 0;

    for (i = 0; i + 1 < n; i++) {
        if (!isdigit((unsigned char)siege[i]))
            return 0;
    }

    if (atoi(siege) <= 0)
        return 0;

    return siege[n - 1] >= 'A' && siege[n - 1] <= 'F';
}

int WC_prochainIdReservation(const char *WC_chemin)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    size_t i;
    int max = 0;

    if (!WC_chargerReservations(WC_chemin, liste, MAX_RESERVATIONS, &WC_nombre))
        return 1;

    for (i = 0; i < WC_nombre; i++) {
        if (liste[i].id > max)
            max = liste[i].id;
    }

    return max + 1;
}

WC_ResultatReservation WC_annulerReservation(const char *WC_chemin,
                                       int id,
                                       int idPassagerAutorise,
                                       double *montantRembourse,
                                       char *message,
                                       size_t tailleMessage)
{
    static WC_Reservation liste[MAX_RESERVATIONS];
    size_t WC_nombre = 0;
    int WC_position;
    double rembourse = 0.0;

    if (montantRembourse != NULL)
        *montantRembourse = 0.0;

    if (WC_chemin == NULL || id <= 0) {
        WC_ecrireMessage(message, tailleMessage, "Argument invalide.");
        return RESERVATION_ERREUR_ARGUMENT;
    }

    if (!WC_chargerReservations(WC_chemin, liste, MAX_RESERVATIONS, &WC_nombre)) {
        WC_ecrireMessage(message, tailleMessage, "Lecture impossible.");
        return RESERVATION_ERREUR_LECTURE;
    }

    WC_position = WC_trouverReservationParId(liste, WC_nombre, id);
    if (WC_position < 0) {
        WC_ecrireMessage(message, tailleMessage, "Reservation introuvable.");
        return RESERVATION_NON_TROUVEE;
    }

    if (idPassagerAutorise > 0 &&
        liste[WC_position].idPassager != idPassagerAutorise) {
        WC_ecrireMessage(message, tailleMessage,
                      "Cette reservation ne vous appartient pas.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (strcmp(liste[WC_position].statut, "ANNULEE") == 0) {
        WC_ecrireMessage(message, tailleMessage,
                      "Cette reservation est deja annulee.");
        return RESERVATION_DONNEES_INVALIDES;
    }

    if (!WC_calculerRemboursement(liste[WC_position].idVol,
                               liste[WC_position].prixTotal, &rembourse)) {
        WC_ecrireMessage(message, tailleMessage,
                      "Impossible de calculer le remboursement (vol introuvable).");
        return RESERVATION_ERREUR_LECTURE;
    }

    snprintf(liste[WC_position].statut, sizeof(liste[WC_position].statut),
             "%s", "ANNULEE");

    if (!WC_sauvegarderReservations(WC_chemin, liste, WC_nombre)) {
        WC_ecrireMessage(message, tailleMessage, "Ecriture impossible.");
        return RESERVATION_ERREUR_ECRITURE;
    }

    if (montantRembourse != NULL)
        *montantRembourse = rembourse;

    if (message != NULL && tailleMessage > 0)
        snprintf(message, tailleMessage,
                 "Reservation annulee. Remboursement : %.2f DT.", rembourse);

    return RESERVATION_OK;
}

int WC_volDejaParti(int idVol)
{
    WC_Vol vol;
    time_t depart;

    if (!WC_lireVol(idVol, &vol))
        return 0;
    if (!WC_convertirDate(vol.dateDepart, &depart))
        return 0;

    return depart <= time(NULL);
}

int WC_plageSieges(const char *classe, int *min, int *max)
{
    if (classe == NULL || min == NULL || max == NULL)
        return 0;

    if (strcmp(classe, "Premiere") == 0) {
        *min = 1;  *max = 2;
    } else if (strcmp(classe, "Affaires") == 0) {
        *min = 3;  *max = 10;
    } else if (strcmp(classe, "Economique") == 0) {
        *min = 11; *max = 40;
    } else {
        return 0;
    }
    return 1;
}

int WC_siegeCompatibleClasse(const char *siege, const char *classe)
{
    int min, max, rangee;

    if (!WC_siegeValide(siege) || !WC_plageSieges(classe, &min, &max))
        return 0;

    rangee = atoi(siege);
    return rangee >= min && rangee <= max;
}

/* ======================================================= ancien WC_carte.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <cairo.h>
#include <cairo-pdf.h>


#define LARGEUR_CARTE 600.0
#define HAUTEUR_CARTE 260.0
#define PI 3.14159265358979323846

/* ---------- petits outils ---------- */

static void WC_carte_copier(char *dst, size_t n, const char *src)
{
    size_t l = strlen(src);

    if (n == 0)
        return;
    if (l >= n)
        l = n - 1;
    memcpy(dst, src, l);
    dst[l] = '\0';
}

static int WC_commence_par_annul(const char *statut)
{
    const char *motif = "annul";
    size_t i;

    for (i = 0; motif[i] != '\0'; i++) {
        if (tolower((unsigned char)statut[i]) != motif[i])
            return 0;
    }
    return 1;
}

static void WC_en_majuscules(const char *src, char *dst, size_t n)
{
    size_t i;

    for (i = 0; src[i] != '\0' && i + 1 < n; i++)
        dst[i] = (char)toupper((unsigned char)src[i]);
    dst[i] = '\0';
}

static void WC_code_ville(const char *ville, char *code)
{
    size_t i;
    size_t n = 0;

    for (i = 0; ville[i] != '\0' && n < 3; i++) {
        if (isalpha((unsigned char)ville[i]))
            code[n++] = (char)toupper((unsigned char)ville[i]);
    }
    code[n] = '\0';
}

/* "2026-11-15 08:00" -> "15/11/2026" et "08:00". */
static void WC_formater_date(const char *src, char *date, size_t td,
                          char *heure, size_t th)
{
    int a, m, j, h, mi;

    if (sscanf(src, "%d-%d-%d %d:%d", &a, &m, &j, &h, &mi) == 5) {
        snprintf(date, td, "%02d/%02d/%04d", j, m, a);
        snprintf(heure, th, "%02d:%02d", h, mi);
    } else {
        WC_carte_copier(date, td, src);
        heure[0] = '\0';
    }
}

/* ---------- remplissage ---------- */

static int WC_nom_passager(int idPassager, char *sortie, size_t taille)
{
    FILE *fichier = fopen(CHEMIN_PASSAGERS, "r");
    char ligne[512];

    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        int id;
        char nom[80];
        char prenom[80];

        if (sscanf(ligne, "%d;%79[^;];%79[^;]", &id, nom, prenom) == 3 &&
            id == idPassager) {
            fclose(fichier);
            snprintf(sortie, taille, "%s %s", prenom, nom);
            return 1;
        }
    }

    fclose(fichier);
    return 0;
}

int WC_carte_remplir(const WC_Reservation *r, WC_CarteInfo *c,
                  char *erreur, size_t taille)
{
    WC_Vol vol;

    memset(c, 0, sizeof(*c));

    if (WC_commence_par_annul(r->statut)) {
        snprintf(erreur, taille,
                 "Cette reservation est annulee : pas de carte d'embarquement.");
        return 0;
    }
    if (!WC_lireVol(r->idVol, &vol)) {
        snprintf(erreur, taille, "Le vol %d est introuvable.", r->idVol);
        return 0;
    }
    if (WC_volDejaParti(r->idVol)) {
        snprintf(erreur, taille, "Le vol %d est deja parti.", r->idVol);
        return 0;
    }

    if (!WC_nom_passager(r->idPassager, c->passager, sizeof(c->passager)))
        snprintf(c->passager, sizeof(c->passager), "Passager %d",
                 r->idPassager);

    c->idReservation = r->id;
    c->idVol = r->idVol;
    WC_carte_copier(c->depart, sizeof(c->depart), vol.villeDepart);
    WC_carte_copier(c->arrivee, sizeof(c->arrivee), vol.villeArrivee);
    WC_carte_copier(c->dateDepart, sizeof(c->dateDepart), vol.dateDepart);
    WC_carte_copier(c->dateArrivee, sizeof(c->dateArrivee), vol.dateArrivee);
    WC_carte_copier(c->classe, sizeof(c->classe), r->classe);
    WC_carte_copier(c->siege, sizeof(c->siege), r->siege);
    c->repas = r->repas ? 1 : 0;
    c->pmr = r->pmr ? 1 : 0;
    c->bagages = (int)r->bagageSup;
    c->prix = r->prixTotal;
    return 1;
}

/* ---------- dessin ---------- */

static void WC_tracer_avion(cairo_t *cr)
{
    static const double haut[][2] = {
        { 0.80, -0.09}, { 0.32, -0.11}, {-0.05, -0.95}, {-0.28, -0.95},
        {-0.18, -0.12}, {-0.62, -0.10}, {-0.88, -0.36}, {-1.00, -0.36}
    };
    const int n = (int)(sizeof(haut) / sizeof(haut[0]));
    int i;

    cairo_new_path(cr);
    cairo_move_to(cr, 1.0, 0.0);
    for (i = 0; i < n; i++)
        cairo_line_to(cr, haut[i][0], haut[i][1]);
    cairo_line_to(cr, -0.96, 0.0);
    for (i = n - 1; i >= 0; i--)
        cairo_line_to(cr, haut[i][0], -haut[i][1]);
    cairo_close_path(cr);
}

static void WC_dessiner_avion(cairo_t *cr, double x, double y, double taille,
                           double degres, double r, double g, double b)
{
    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_rotate(cr, degres * PI / 180.0);
    cairo_scale(cr, taille, taille);
    WC_tracer_avion(cr);
    cairo_set_source_rgb(cr, r, g, b);
    cairo_fill(cr);
    cairo_restore(cr);
}

static void WC_rect_arrondi(cairo_t *cr, double x, double y, double w,
                         double h, double r)
{
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, PI / 2, PI);
    cairo_arc(cr, x + r, y + r, r, PI, 3 * PI / 2);
    cairo_close_path(cr);
}

/* Ecrit un texte ; rapetisse la police pour tenir dans "largeur". */
static void WC_carte_texte(cairo_t *cr, const char *t, double x, double y,
                  double largeur, double taille, int gras, int a_droite)
{
    cairo_text_extents_t e;

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           gras ? CAIRO_FONT_WEIGHT_BOLD
                                : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, taille);
    cairo_text_extents(cr, t, &e);
    if (e.x_advance > largeur && e.x_advance > 0) {
        cairo_set_font_size(cr, taille * largeur / e.x_advance);
        cairo_text_extents(cr, t, &e);
    }
    cairo_move_to(cr, a_droite ? x - e.x_advance : x, y);
    cairo_show_text(cr, t);
}

static void WC_etiquette(cairo_t *cr, const char *t, double x, double y)
{
    cairo_set_source_rgb(cr, 0.48, 0.56, 0.66);
    WC_carte_texte(cr, t, x, y, 200, 7.5, 1, 0);
}

static void WC_code_barres(cairo_t *cr, double x, double y, double l,
                        double h, unsigned long graine)
{
    double pos = 0.0;

    cairo_set_source_rgb(cr, 0.05, 0.15, 0.30);
    while (pos < l) {
        double barre;
        double vide;

        graine = graine * 1103515245UL + 12345UL;
        barre = 1.0 + (double)((graine >> 16) % 3);
        graine = graine * 1103515245UL + 12345UL;
        vide = 1.0 + (double)((graine >> 16) % 2);
        if (pos + barre > l)
            break;
        cairo_rectangle(cr, x + pos, y, barre, h);
        pos += barre + vide;
    }
    cairo_fill(cr);
}

static void WC_carte_dessiner_carte(cairo_t *cr, const WC_CarteInfo *c)
{
    cairo_pattern_t *p;
    char dep_date[32], dep_heure[16], arr_date[32], arr_heure[16];
    char ville_dep[100], ville_arr[100], code_dep[8], code_arr[8];
    char ligne[96];
    char options[96] = "";
    char prix[32];
    unsigned long graine;
    size_t i;
    double pointilles[2] = {3.0, 3.0};

    WC_formater_date(c->dateDepart, dep_date, sizeof(dep_date),
                  dep_heure, sizeof(dep_heure));
    WC_formater_date(c->dateArrivee, arr_date, sizeof(arr_date),
                  arr_heure, sizeof(arr_heure));
    WC_en_majuscules(c->depart, ville_dep, sizeof(ville_dep));
    WC_en_majuscules(c->arrivee, ville_arr, sizeof(ville_arr));
    WC_code_ville(c->depart, code_dep);
    WC_code_ville(c->arrivee, code_arr);

    if (c->repas)
        snprintf(options, sizeof(options), "Repas");
    if (c->pmr)
        snprintf(options + strlen(options), sizeof(options) - strlen(options),
                 "%sPMR", options[0] != '\0' ? ", " : "");
    if (c->bagages > 0)
        snprintf(options + strlen(options), sizeof(options) - strlen(options),
                 "%s%d bag.", options[0] != '\0' ? ", " : "", c->bagages);
    if (options[0] == '\0')
        snprintf(options, sizeof(options), "Aucune");

    snprintf(prix, sizeof(prix), "%.2f DT", c->prix);

    graine = (unsigned long)c->idReservation * 7919UL +
             (unsigned long)c->idVol * 104729UL;
    for (i = 0; c->siege[i] != '\0'; i++)
        graine = graine * 31UL + (unsigned char)c->siege[i];

    /* fond de la page */
    cairo_set_source_rgb(cr, 0.88, 0.94, 0.99);
    cairo_paint(cr);

    /* la carte (coins arrondis) */
    cairo_save(cr);
    WC_rect_arrondi(cr, 10, 10, 580, 240, 14);
    cairo_clip(cr);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_paint(cr);

    /* bandeau bleu */
    p = cairo_pattern_create_linear(10, 0, 590, 0);
    cairo_pattern_add_color_stop_rgb(p, 0.0, 0.05, 0.25, 0.55);
    cairo_pattern_add_color_stop_rgb(p, 0.6, 0.13, 0.45, 0.80);
    cairo_pattern_add_color_stop_rgb(p, 1.0, 0.35, 0.68, 0.95);
    cairo_set_source(cr, p);
    cairo_rectangle(cr, 10, 10, 580, 46);
    cairo_fill(cr);
    cairo_pattern_destroy(p);

    cairo_arc(cr, 38, 33, 15, 0, 2 * PI);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_fill(cr);
    WC_dessiner_avion(cr, 38, 33, 10, -35, 0.08, 0.35, 0.72);

    cairo_set_source_rgb(cr, 1, 1, 1);
    WC_carte_texte(cr, "CARTHAGE AIRWAYS", 62, 38, 200, 16, 1, 0);
    cairo_set_source_rgb(cr, 0.90, 0.96, 1.0);
    WC_carte_texte(cr, "CARTE D'EMBARQUEMENT", 418, 37, 200, 10.5, 1, 1);
    snprintf(ligne, sizeof(ligne), "RESA %d", c->idReservation);
    WC_carte_texte(cr, ligne, 578, 37, 120, 10.5, 1, 1);

    /* partie principale */
    WC_etiquette(cr, "PASSAGER", 30, 76);
    cairo_set_source_rgb(cr, 0.04, 0.23, 0.42);
    WC_carte_texte(cr, c->passager, 30, 98, 385, 17, 1, 0);

    WC_etiquette(cr, "DEPART", 30, 126);
    cairo_set_source_rgb(cr, 0.04, 0.23, 0.42);
    WC_carte_texte(cr, ville_dep, 30, 156, 165, 26, 1, 0);
    cairo_set_source_rgb(cr, 0.30, 0.38, 0.48);
    snprintf(ligne, sizeof(ligne), "%s  %s", dep_date, dep_heure);
    WC_carte_texte(cr, ligne, 30, 176, 165, 11, 0, 0);

    WC_dessiner_avion(cr, 222, 146, 14, -10, 0.18, 0.53, 0.87);

    WC_etiquette(cr, "ARRIVEE", 245, 126);
    cairo_set_source_rgb(cr, 0.04, 0.23, 0.42);
    WC_carte_texte(cr, ville_arr, 245, 156, 170, 26, 1, 0);
    cairo_set_source_rgb(cr, 0.30, 0.38, 0.48);
    snprintf(ligne, sizeof(ligne), "%s  %s", arr_date, arr_heure);
    WC_carte_texte(cr, ligne, 245, 176, 170, 11, 0, 0);

    cairo_set_source_rgb(cr, 0.85, 0.89, 0.93);
    cairo_set_line_width(cr, 1.0);
    cairo_move_to(cr, 30, 190.5);
    cairo_line_to(cr, 415, 190.5);
    cairo_stroke(cr);

    WC_etiquette(cr, "VOL", 30, 206);
    WC_etiquette(cr, "CLASSE", 88, 206);
    WC_etiquette(cr, "SIEGE", 176, 206);
    WC_etiquette(cr, "OPTIONS", 232, 206);
    WC_etiquette(cr, "PRIX", 352, 206);
    cairo_set_source_rgb(cr, 0.04, 0.23, 0.42);
    snprintf(ligne, sizeof(ligne), "%d", c->idVol);
    WC_carte_texte(cr, ligne, 30, 227, 52, 14, 1, 0);
    WC_carte_texte(cr, c->classe, 88, 227, 80, 14, 1, 0);
    WC_carte_texte(cr, c->siege, 176, 227, 48, 14, 1, 0);
    WC_carte_texte(cr, options, 232, 227, 112, 12, 1, 0);
    WC_carte_texte(cr, prix, 352, 227, 68, 14, 1, 0);

    /* talon */
    WC_etiquette(cr, "SIEGE", 445, 76);
    cairo_set_source_rgb(cr, 0.18, 0.53, 0.87);
    WC_carte_texte(cr, c->siege, 445, 122, 130, 44, 1, 0);
    cairo_set_source_rgb(cr, 0.04, 0.23, 0.42);
    snprintf(ligne, sizeof(ligne), "%s  >  %s", code_dep, code_arr);
    WC_carte_texte(cr, ligne, 445, 148, 130, 15, 1, 0);
    cairo_set_source_rgb(cr, 0.30, 0.38, 0.48);
    snprintf(ligne, sizeof(ligne), "%s  %s", dep_date, dep_heure);
    WC_carte_texte(cr, ligne, 445, 166, 130, 10, 0, 0);
    WC_code_barres(cr, 445, 178, 135, 36, graine);
    cairo_set_source_rgb(cr, 0.48, 0.56, 0.66);
    snprintf(ligne, sizeof(ligne), "RESA %d - VOL %d", c->idReservation,
             c->idVol);
    WC_carte_texte(cr, ligne, 445, 232, 135, 8, 1, 0);

    /* ligne de decoupe + encoches */
    cairo_set_source_rgb(cr, 0.70, 0.76, 0.84);
    cairo_set_line_width(cr, 1.2);
    cairo_set_dash(cr, pointilles, 2, 0);
    cairo_move_to(cr, 430, 62);
    cairo_line_to(cr, 430, 244);
    cairo_stroke(cr);
    cairo_set_dash(cr, NULL, 0, 0);
    cairo_set_source_rgb(cr, 0.88, 0.94, 0.99);
    cairo_arc(cr, 430, 10, 9, 0, 2 * PI);
    cairo_fill(cr);
    cairo_arc(cr, 430, 250, 9, 0, 2 * PI);
    cairo_fill(cr);

    cairo_restore(cr);

    /* contour fin */
    WC_rect_arrondi(cr, 10, 10, 580, 240, 14);
    cairo_set_source_rgb(cr, 0.72, 0.80, 0.90);
    cairo_set_line_width(cr, 1.0);
    cairo_stroke(cr);
}

/* ---------- export ---------- */

int WC_carte_exporter(const WC_CarteInfo *c, const char *WC_chemin,
                   char *erreur, size_t taille)
{
    size_t n = strlen(WC_chemin);
    int png = n > 4 && strcmp(WC_chemin + n - 4, ".png") == 0;
    cairo_surface_t *s;
    cairo_t *cr;
    cairo_status_t st;

    if (png)
        s = cairo_image_surface_create(CAIRO_FORMAT_ARGB32,
                                       (int)(2 * LARGEUR_CARTE),
                                       (int)(2 * HAUTEUR_CARTE));
    else
        s = cairo_pdf_surface_create(WC_chemin, LARGEUR_CARTE, HAUTEUR_CARTE);

    if (cairo_surface_status(s) != CAIRO_STATUS_SUCCESS) {
        snprintf(erreur, taille, "Impossible de creer le fichier %s.",
                 WC_chemin);
        cairo_surface_destroy(s);
        return 0;
    }

    cr = cairo_create(s);
    if (png)
        cairo_scale(cr, 2.0, 2.0);
    WC_carte_dessiner_carte(cr, c);
    cairo_show_page(cr);
    st = cairo_status(cr);
    cairo_destroy(cr);

    if (png && st == CAIRO_STATUS_SUCCESS)
        st = cairo_surface_write_to_png(s, WC_chemin);
    cairo_surface_destroy(s);

    if (st != CAIRO_STATUS_SUCCESS) {
        snprintf(erreur, taille, "Ecriture impossible : %s",
                 cairo_status_to_string(st));
        return 0;
    }
    return 1;
}

int WC_carte_creer(const WC_Reservation *r, const char *WC_chemin,
                char *erreur, size_t taille)
{
    WC_CarteInfo c;

    if (!WC_carte_remplir(r, &c, erreur, taille))
        return 0;
    return WC_carte_exporter(&c, WC_chemin, erreur, taille);
}
#undef LARGEUR_CARTE
#undef HAUTEUR_CARTE
#undef PI

/* ======================================================= ancien WC_saisie.c */

void WC_saisie_limiter_champ(GladeXML *xml, const char *id, int max)
{
    GtkWidget *w;

    if (xml == NULL)
        return;

    w = glade_xml_get_widget(xml, id);
    if (w != NULL && GTK_IS_ENTRY(w))
        gtk_entry_set_max_length(GTK_ENTRY(w), max);
}

void WC_saisie_limiter_client(GladeXML *xml)
{
    WC_saisie_limiter_champ(xml, "WC_entry_client_siege", 4);
    WC_saisie_limiter_champ(xml, "WC_entry_client_nouveau_siege", 4);
    WC_saisie_limiter_champ(xml, "WC_rech_depart", 30);
    WC_saisie_limiter_champ(xml, "WC_rech_arrivee", 30);
    WC_saisie_limiter_champ(xml, "WC_rech_date", 10);
}

void WC_saisie_limiter_admin(GladeXML *xml)
{
    WC_saisie_limiter_champ(xml, "WC_entry_id", 8);
    WC_saisie_limiter_champ(xml, "WC_entry_passager", 8);
    WC_saisie_limiter_champ(xml, "WC_entry_vol", 8);
    WC_saisie_limiter_champ(xml, "WC_entry_siege", 4);
    WC_saisie_limiter_champ(xml, "WC_filtre_id", 8);
    WC_saisie_limiter_champ(xml, "WC_filtre_passager", 8);
    WC_saisie_limiter_champ(xml, "WC_filtre_vol", 8);
}

/* ======================================================= ancien WC_intelligence.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


/* ---------- outils ---------- */

static int WC_egal_ci(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static time_t WC_date_vol(const char *s)
{
    struct tm t;
    int a, m, j, h, mi;

    if (sscanf(s, "%d-%d-%d %d:%d", &a, &m, &j, &h, &mi) != 5)
        return (time_t)-1;

    memset(&t, 0, sizeof(t));
    t.tm_year = a - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = j;
    t.tm_hour = h;
    t.tm_min = mi;
    t.tm_isdst = -1;
    return mktime(&t);
}

/* Statut commencant par "annul" (annulee, Annulee, ANNULE...). */
static int WC_est_annulee(const WC_Reservation *r)
{
    const char *motif = "annul";
    size_t i;

    for (i = 0; motif[i] != '\0'; i++) {
        if (tolower((unsigned char)r->statut[i]) != motif[i])
            return 0;
    }
    return 1;
}

/* ---------- idee 2 : correction des villes ---------- */

static int WC_distance(const char *a, const char *b)
{
    int la = (int)strlen(a);
    int lb = (int)strlen(b);
    int prev[64];
    int cur[64];
    int i, j;

    if (la > 62 || lb > 62)
        return 99;

    for (j = 0; j <= lb; j++)
        prev[j] = j;

    for (i = 1; i <= la; i++) {
        cur[0] = i;
        for (j = 1; j <= lb; j++) {
            int cout_ = tolower((unsigned char)a[i - 1]) ==
                        tolower((unsigned char)b[j - 1]) ? 0 : 1;
            int m = prev[j] + 1;

            if (cur[j - 1] + 1 < m)
                m = cur[j - 1] + 1;
            if (prev[j - 1] + cout_ < m)
                m = prev[j - 1] + cout_;
            cur[j] = m;
        }
        for (j = 0; j <= lb; j++)
            prev[j] = cur[j];
    }
    return prev[lb];
}

int WC_ia_corriger_ville(const char *saisie, char *sortie, size_t taille)
{
    static WC_Vol vols[MAX_VOLS];
    size_t n, i;
    int meilleure = 99;
    int limite;
    char suggestion[80] = "";

    if (saisie == NULL || saisie[0] == '\0' || taille == 0)
        return 0;

    n = WC_listerVols(vols, MAX_VOLS);

    for (i = 0; i < n; i++) {
        const char *villes[2];
        int k;

        villes[0] = vols[i].villeDepart;
        villes[1] = vols[i].villeArrivee;

        for (k = 0; k < 2; k++) {
            int d;

            if (WC_egal_ci(saisie, villes[k])) {
                snprintf(sortie, taille, "%s", villes[k]);
                return 1;
            }
            d = WC_distance(saisie, villes[k]);
            if (d < meilleure) {
                meilleure = d;
                snprintf(suggestion, sizeof(suggestion), "%s", villes[k]);
            }
        }
    }

    limite = strlen(saisie) <= 4 ? 1 : 2;
    if (suggestion[0] != '\0' && meilleure <= limite) {
        snprintf(sortie, taille, "%s", suggestion);
        return 2;
    }
    return 0;
}

/* ---------- idee 4 : prix dynamique ---------- */

int WC_ia_compter_reservations(const WC_Reservation *res, size_t n, int idVol)
{
    size_t i;
    int total = 0;

    for (i = 0; i < n; i++) {
        if (res[i].idVol == idVol && !WC_est_annulee(&res[i]))
            total++;
    }
    return total;
}

double WC_ia_prix_dynamique(const WC_Vol *vol, int nbReservations,
                         time_t maintenant, char *explication, size_t taille)
{
    double remplissage = (double)nbReservations / IA_CAPACITE_VOL;
    double coef = 1.0;
    double plus_remplissage;
    double plus_date = 0.0;
    time_t depart = WC_date_vol(vol->dateDepart);
    char jours[80] = "date inconnue";

    if (remplissage > 1.0)
        remplissage = 1.0;
    plus_remplissage = 0.30 * remplissage;
    coef += plus_remplissage;

    if (depart != (time_t)-1) {
        double j = difftime(depart, maintenant) / 86400.0;

        if (j < 0) {
            snprintf(jours, sizeof(jours), "vol deja parti");
        } else {
            if (j <= 3)
                plus_date = 0.25;
            else if (j <= 7)
                plus_date = 0.15;
            else if (j <= 14)
                plus_date = 0.08;
            else if (j > 60)
                plus_date = -0.05;
            snprintf(jours, sizeof(jours), "depart dans %.0f jour(s)", j);
        }
    }
    coef += plus_date;

    if (explication != NULL && taille > 0) {
        snprintf(explication, taille,
                 "remplissage %.0f%% (%+.0f%%), %s (%+.0f%%)",
                 remplissage * 100.0, plus_remplissage * 100.0,
                 jours, plus_date * 100.0);
    }

    return (double)(long)(vol->prixBase * coef * 100.0 + 0.5) / 100.0;
}

/* ---------- idee 1 : meilleur vol ---------- */

double WC_ia_score_vol(const WC_Vol *vol, double prix)
{
    int duree = WC_dureeVolMinutes(vol);

    if (duree < 0)
        duree = 0;
    /* 1 heure de vol "coute" 18 DT, une escale 100 DT. */
    return prix + 0.3 * duree + 100.0 * vol->escales;
}

int WC_ia_meilleur_vol(const WC_Vol *vols, const double *prix, size_t n)
{
    size_t i;
    int meilleur = -1;
    double score_min = 0.0;

    for (i = 0; i < n; i++) {
        double s = WC_ia_score_vol(&vols[i], prix[i]);

        if (meilleur < 0 || s < score_min) {
            meilleur = (int)i;
            score_min = s;
        }
    }
    return meilleur;
}

/* ---------- idee 3 : anomalies ---------- */

int WC_ia_anomalie(const WC_Reservation *res, size_t n, size_t i,
                char *WC_texte, size_t taille)
{
    const WC_Reservation *r = &res[i];
    WC_Vol vol;
    size_t j;

    if (WC_est_annulee(r))
        return 0;

    if (!WC_lireVol(r->idVol, &vol)) {
        snprintf(WC_texte, taille, "Vol %d inexistant", r->idVol);
        return 1;
    }

    if (vol.prixBase > 0 && r->prixTotal < 0.5 * vol.prixBase) {
        snprintf(WC_texte, taille,
                 "Prix %.2f anormalement bas (base du vol : %.2f)",
                 r->prixTotal, vol.prixBase);
        return 1;
    }

    for (j = 0; j < n; j++) {
        WC_Vol autre;

        if (j == i || WC_est_annulee(&res[j]))
            continue;

        if (res[j].idVol == r->idVol && WC_egal_ci(res[j].siege, r->siege)) {
            snprintf(WC_texte, taille,
                     "Siege %s deja pris sur le vol %d (reservation %d)",
                     r->siege, r->idVol, res[j].id);
            return 1;
        }

        if (res[j].idPassager == r->idPassager &&
            res[j].idVol != r->idVol && WC_lireVol(res[j].idVol, &autre)) {
            time_t d1 = WC_date_vol(vol.dateDepart);
            time_t a1 = WC_date_vol(vol.dateArrivee);
            time_t d2 = WC_date_vol(autre.dateDepart);
            time_t a2 = WC_date_vol(autre.dateArrivee);

            if (d1 != (time_t)-1 && a1 != (time_t)-1 &&
                d2 != (time_t)-1 && a2 != (time_t)-1 &&
                d1 < a2 && d2 < a1) {
                snprintf(WC_texte, taille,
                         "Chevauche le vol %d du meme passager "
                         "(reservation %d)", autre.id, res[j].id);
                return 1;
            }
        }
    }
    return 0;
}

/* ======================================================= ancien WC_filtres.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


static GladeXML *s_xml_filtres = NULL;
static GtkWidget *s_combo_escales_filtres = NULL;
static WC_FiltreAvance s_filtre;
static int s_actif = 0;

static GtkWidget *WC_filtres_widget(const char *id)
{
    return s_xml_filtres != NULL ? glade_xml_get_widget(s_xml_filtres, id) : NULL;
}

static void WC_limiter(const char *id, int max)
{
    GtkWidget *w = WC_filtres_widget(id);

    if (w != NULL)
        gtk_entry_set_max_length(GTK_ENTRY(w), max);
}

static gchar *WC_filtres_texte(const char *id)
{
    GtkWidget *w = WC_filtres_widget(id);
    gchar *t;

    if (w == NULL)
        return g_strdup("");

    t = g_strdup(gtk_entry_get_text(GTK_ENTRY(w)));
    g_strstrip(t);
    return t;
}

void WC_filtres_initialiser_admin(GladeXML *xml)
{
    GtkWidget *zone;

    s_xml_filtres = xml;
    memset(&s_filtre, 0, sizeof(s_filtre));
    s_filtre.prixMin = -1.0;
    s_filtre.prixMax = -1.0;
    s_actif = 0;

    WC_limiter("WC_filtre_nom", 30);
    WC_limiter("WC_filtre_prix_min", 10);
    WC_limiter("WC_filtre_prix_max", 10);
    WC_limiter("WC_filtre_ville_dep", 30);
    WC_limiter("WC_filtre_ville_arr", 30);
    WC_limiter("WC_filtre_date", 10);

    zone = WC_filtres_widget("WC_zone_filtre_escales");
    if (zone != NULL) {
        s_combo_escales_filtres = gtk_combo_box_new_text();
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_filtres), "Tous");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_filtres), "Direct");
        gtk_combo_box_append_text(GTK_COMBO_BOX(s_combo_escales_filtres),
                                  "Avec escale(s)");
        gtk_combo_box_set_active(GTK_COMBO_BOX(s_combo_escales_filtres), 0);
        gtk_box_pack_start(GTK_BOX(zone), s_combo_escales_filtres, TRUE, TRUE, 0);
        gtk_widget_show(s_combo_escales_filtres);
    }
}

static int WC_date_valide(const char *d)
{
    size_t n = strlen(d);
    size_t i;

    if (n != 4 && n != 7 && n != 10)
        return 0;

    for (i = 0; i < n; i++) {
        if (i == 4 || i == 7) {
            if (d[i] != '-')
                return 0;
        } else if (!isdigit((unsigned char)d[i])) {
            return 0;
        }
    }

    if (n >= 7 && (atoi(d + 5) < 1 || atoi(d + 5) > 12))
        return 0;
    if (n == 10 && (atoi(d + 8) < 1 || atoi(d + 8) > 31))
        return 0;
    return 1;
}

static int WC_lire_prix(const char *id, const char *nom, double *valeur,
                     char *erreur, size_t taille)
{
    gchar *t = WC_filtres_texte(id);
    char *fin;
    double x;

    *valeur = -1.0;
    if (t[0] == '\0') {
        g_free(t);
        return 1;
    }

    g_strdelimit(t, ",", '.');
    x = strtod(t, &fin);
    if (*fin != '\0' || x < 0 || x > 1000000.0) {
        snprintf(erreur, taille,
                 "%s doit etre un nombre positif (ex : 450 ou 450.50).", nom);
        g_free(t);
        return 0;
    }

    *valeur = x;
    g_free(t);
    return 1;
}

int WC_filtres_lire_admin(WC_FiltreAvance *f, char *erreur, size_t taille)
{
    gchar *t;

    memset(f, 0, sizeof(*f));
    f->prixMin = -1.0;
    f->prixMax = -1.0;

    if (!WC_lire_prix("WC_filtre_prix_min", "Le prix minimum", &f->prixMin,
                   erreur, taille) ||
        !WC_lire_prix("WC_filtre_prix_max", "Le prix maximum", &f->prixMax,
                   erreur, taille))
        return 0;

    if (f->prixMin >= 0 && f->prixMax >= 0 && f->prixMin > f->prixMax) {
        snprintf(erreur, taille,
                 "Le prix minimum est superieur au prix maximum.");
        return 0;
    }

    t = WC_filtres_texte("WC_filtre_date");
    if (t[0] != '\0' && !WC_date_valide(t)) {
        snprintf(erreur, taille,
                 "Date invalide. Formats : 2026, 2026-11 ou 2026-11-15.");
        g_free(t);
        return 0;
    }
    g_strlcpy(f->date, t, sizeof(f->date));
    g_free(t);

    t = WC_filtres_texte("WC_filtre_nom");
    g_strlcpy(f->nom, t, sizeof(f->nom));
    g_free(t);

    t = WC_filtres_texte("WC_filtre_ville_dep");
    g_strlcpy(f->villeDepart, t, sizeof(f->villeDepart));
    g_free(t);

    t = WC_filtres_texte("WC_filtre_ville_arr");
    g_strlcpy(f->villeArrivee, t, sizeof(f->villeArrivee));
    g_free(t);

    f->escales = s_combo_escales_filtres != NULL
        ? gtk_combo_box_get_active(GTK_COMBO_BOX(s_combo_escales_filtres)) : 0;
    if (f->escales < 0)
        f->escales = 0;

    return 1;
}

void WC_filtres_definir_actif(const WC_FiltreAvance *f)
{
    s_filtre = *f;
    s_actif = f->nom[0] != '\0' || f->prixMin >= 0 || f->prixMax >= 0 ||
              f->villeDepart[0] != '\0' || f->villeArrivee[0] != '\0' ||
              f->date[0] != '\0' || f->escales != 0;
}

int WC_filtres_avance_actif(void)
{
    return s_actif;
}

static int WC_filtres_contient(const char *texte_, const char *motif)
{
    gchar *a = g_ascii_strdown(texte_, -1);
    gchar *b = g_ascii_strdown(motif, -1);
    int r = strstr(a, b) != NULL;

    g_free(a);
    g_free(b);
    return r;
}

static int WC_nom_correspond(int idPassager, const char *motif)
{
    FILE *fichier = fopen(CHEMIN_PASSAGERS, "r");
    char ligne[512];

    if (fichier == NULL)
        return 0;

    while (fgets(ligne, sizeof(ligne), fichier) != NULL) {
        int id;
        char nom[80];
        char prenom[80];

        if (sscanf(ligne, "%d;%79[^;];%79[^;]", &id, nom, prenom) == 3 &&
            id == idPassager) {
            char complet[200];

            fclose(fichier);
            snprintf(complet, sizeof(complet), "%s %s|%s %s",
                     prenom, nom, nom, prenom);
            return WC_filtres_contient(complet, motif);
        }
    }

    fclose(fichier);
    return 0;
}

int WC_filtres_correspond(const WC_Reservation *r)
{
    const WC_FiltreAvance *f = &s_filtre;
    WC_Vol vol;

    if (!s_actif)
        return 1;

    if (f->prixMin >= 0 && r->prixTotal < f->prixMin)
        return 0;
    if (f->prixMax >= 0 && r->prixTotal > f->prixMax)
        return 0;

    if (f->nom[0] != '\0' && !WC_nom_correspond(r->idPassager, f->nom))
        return 0;

    if (f->villeDepart[0] != '\0' || f->villeArrivee[0] != '\0' ||
        f->date[0] != '\0' || f->escales != 0) {
        if (!WC_lireVol(r->idVol, &vol))
            return 0;

        if (f->villeDepart[0] != '\0' &&
            !WC_filtres_contient(vol.villeDepart, f->villeDepart))
            return 0;
        if (f->villeArrivee[0] != '\0' &&
            !WC_filtres_contient(vol.villeArrivee, f->villeArrivee))
            return 0;
        if (f->date[0] != '\0' &&
            strncmp(vol.dateDepart, f->date, strlen(f->date)) != 0)
            return 0;
        if (f->escales == 1 && vol.escales != 0)
            return 0;
        if (f->escales == 2 && vol.escales == 0)
            return 0;
    }

    return 1;
}

void WC_filtres_effacer_admin(void)
{
    const char *ids[] = {
        "WC_filtre_nom", "WC_filtre_prix_min", "WC_filtre_prix_max",
        "WC_filtre_ville_dep", "WC_filtre_ville_arr", "WC_filtre_date"
    };
    size_t i;

    for (i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        GtkWidget *w = WC_filtres_widget(ids[i]);

        if (w != NULL)
            gtk_entry_set_text(GTK_ENTRY(w), "");
    }

    if (s_combo_escales_filtres != NULL)
        gtk_combo_box_set_active(GTK_COMBO_BOX(s_combo_escales_filtres), 0);

    memset(&s_filtre, 0, sizeof(s_filtre));
    s_filtre.prixMin = -1.0;
    s_filtre.prixMax = -1.0;
    s_actif = 0;
}

/* ======================================================= ancien WC_ui_theme.c */
/*
 * ui_theme.c — thème Jour / Nuit + habillage cairo des widgets Glade
 *
 * GTK 2 ne sait dessiner ni coins arrondis, ni ombres, ni boutons « pilule ».
 * On garde donc les widgets ordinaires créés par Glade (GtkButton, GtkEntry,
 * GtkProgressBar...) et on remplace seulement leur DESSIN par du cairo,
 * en se basant sur le rôle écrit dans leur nom Glade.
 *
 * Plan : 1. palettes + gtkrc   2. outils cairo   3. formes et transitions
 *        4. widgets spéciaux   5. table des rôles + ui_habiller()
 */
#include <string.h>
#include <stdlib.h>
#include <math.h>

/* =====================================================================
 * 1. PALETTES ET GTKRC — toutes les couleurs sont dans ces deux tableaux
 * ===================================================================== */

static const char *JETONS[C_N] = {
    "@fond@", "@surface@", "@surface2@", "@champ@", "@ligne@", "@texte@", "@texte2@", "@texte3@", "@titre@", "@marque@",
    "@accent@", "@accent_h@", "@accent_a@", "@sur_accent@", "@selection@", "@or@", "@succes@", "@succes_f@",
    "@erreur@", "@erreur_f@", "@sur_erreur@", "@alt@"
};

/* Jour : blanc cassé, bordeaux Carthage, filets dorés */
static const char *JOUR[C_N] = {
    "#F6F4F1", "#FFFFFF", "#F3F0EC", "#FAF8F6", "#E7E1DA", "#1F1A1C", "#625A5E", "#77707A", "#1F1A1C", "#8C1D2C",
    "#8C1D2C", "#A3263A", "#6F1622", "#FFFFFF", "#F7E9EB", "#B8924A", "#1E7B45", "#E4F2E8",
    "#B3261E", "#FBEAE8", "#FFFFFF", "#FCFBFA"
};

/* Nuit : anthracite chaud, or, bordeaux en teinte de sélection */
static const char *NUIT[C_N] = {
    "#121113", "#1B1A1D", "#252328", "#201E23", "#34313A", "#F3EFEA", "#ABA4A2", "#918A88", "#F3EFEA", "#D9B872",
    "#D4B26A", "#E3C688", "#B9954F", "#1B1408", "#3A2329", "#D4B26A", "#5CC994", "#16291F",
    "#FF8277", "#3B1C1A", "#1B0B09", "#1E1D20"
};

static const char *NIV_JOUR[4] = {"#625A5E", "#56606C", "#8A6420", "#8C1D2C"};
static const char *NIV_NUIT[4] = {"#ABA4A2", "#C9D1DB", "#E3C688", "#E6A0AA"};

static const char **T = JOUR;

static const char RC_MODELE[] =
"style \"ca-base\" {\n"
"  bg[NORMAL] = \"@fond@\" bg[PRELIGHT] = \"@surface2@\" bg[SELECTED] = \"@accent@\" bg[ACTIVE] = \"@surface2@\" bg[INSENSITIVE] = \"@fond@\"\n"
"  fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@texte@\" fg[SELECTED] = \"@sur_accent@\" fg[ACTIVE] = \"@texte@\" fg[INSENSITIVE] = \"@texte3@\"\n"
"  base[NORMAL] = \"@champ@\" base[SELECTED] = \"@accent@\" base[ACTIVE] = \"@selection@\" base[INSENSITIVE] = \"@champ@\"\n"
"  text[NORMAL] = \"@texte@\" text[SELECTED] = \"@sur_accent@\" text[ACTIVE] = \"@texte@\" text[INSENSITIVE] = \"@texte2@\"\n"
"  font_name = \"DejaVu Sans 10\"\n"
"  GtkWidget::cursor-color = \"@accent@\"\n"
"  GtkWidget::focus-line-width = 0\n"
"  GtkCheckButton::indicator-size = 18\n"
"  GtkCheckButton::indicator-spacing = 4\n"
"}\n"
"class \"GtkWidget\" style \"ca-base\"\n"
"style \"ca-surface\" { bg[NORMAL] = \"@surface@\" bg[PRELIGHT] = \"@surface@\" bg[SELECTED] = \"@surface@\" bg[ACTIVE] = \"@surface@\" }\n"
"widget \"*ca-topbar\" style \"ca-surface\"\n"
"widget \"*ca-sidebar\" style \"ca-surface\"\n"
"widget \"*ca-avatar\" style \"ca-surface\"\n"
"widget \"*ca-sur-carte\" style \"ca-surface\"\n"
"style \"ca-ligne\" { bg[NORMAL] = \"@ligne@\" }\n"
"widget \"*ca-ligne\" style \"ca-ligne\"\n"
/* textes */
"style \"ca-titre\" { fg[NORMAL] = \"@titre@\" font_name = \"DejaVu Serif 23\" }\n"
"widget \"*ca-titre\" style \"ca-titre\"\n"
"style \"ca-titre-moyen\" { fg[NORMAL] = \"@titre@\" font_name = \"DejaVu Serif 16\" }\n"
"widget \"*ca-titre-moyen\" style \"ca-titre-moyen\"\n"
"style \"ca-titre-err\" { fg[NORMAL] = \"@erreur@\" font_name = \"DejaVu Serif 18\" }\n"
"widget \"*ca-titre-err\" style \"ca-titre-err\"\n"
"style \"ca-chiffre\" { fg[NORMAL] = \"@titre@\" font_name = \"DejaVu Serif 25\" }\n"
"widget \"*ca-chiffre\" style \"ca-chiffre\"\n"
"style \"ca-marque\" { fg[NORMAL] = \"@marque@\" font_name = \"DejaVu Serif Bold 13\" }\n"
"widget \"*ca-marque\" style \"ca-marque\"\n"
"style \"ca-t2\" { fg[NORMAL] = \"@texte2@\" }\n"
"widget \"*ca-t2\" style \"ca-t2\"\n"
"style \"ca-t3\" { fg[NORMAL] = \"@texte3@\" font_name = \"DejaVu Sans 9\" }\n"
"widget \"*ca-t3\" style \"ca-t3\"\n"
"style \"ca-surtitre\" { fg[NORMAL] = \"@texte2@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-surtitre\" style \"ca-surtitre\"\n"
"style \"ca-valeur\" { fg[NORMAL] = \"@texte@\" font_name = \"DejaVu Sans Bold 10\" }\n"
"widget \"*ca-valeur\" style \"ca-valeur\"\n"
"style \"ca-accent-txt\" { fg[NORMAL] = \"@accent@\" font_name = \"DejaVu Sans Bold 10\" }\n"
"widget \"*ca-accent-txt\" style \"ca-accent-txt\"\n"
"style \"ca-erreur\" { fg[NORMAL] = \"@erreur@\" font_name = \"DejaVu Sans Bold 9\" }\n"
"widget \"*ca-erreur\" style \"ca-erreur\"\n"
"style \"ca-mono\" { fg[NORMAL] = \"@texte3@\" font_name = \"DejaVu Sans Mono 8\" }\n"
"widget \"*ca-mono\" style \"ca-mono\"\n"
/* textes posés sur le panneau bordeaux de la connexion (même rendu de jour comme de nuit) */
"style \"ca-or\" { fg[NORMAL] = \"#EBCC8C\" font_name = \"DejaVu Serif Bold 11\" }\n"
"widget \"*ca-or\" style \"ca-or\"\n"
"style \"ca-blanc\" { fg[NORMAL] = \"#FFFFFF\" font_name = \"DejaVu Serif 24\" }\n"
"widget \"*ca-blanc\" style \"ca-blanc\"\n"
"style \"ca-blancp\" { fg[NORMAL] = \"#E8D2D6\" font_name = \"DejaVu Sans 9\" }\n"
"widget \"*ca-blancp\" style \"ca-blancp\"\n"
/* pastilles et messages : couleur du texte (le fond est dessiné en cairo) */
"style \"ca-chip\" { fg[NORMAL] = \"@texte2@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-chip*\" style \"ca-chip\"\n"
"style \"ca-chip-accent\" { fg[NORMAL] = \"@accent@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-chip-accent*\" style \"ca-chip-accent\"\n"
"style \"ca-chip-ok\" { fg[NORMAL] = \"@succes@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-chip-ok*\" style \"ca-chip-ok\"\n"
"style \"ca-chip-err\" { fg[NORMAL] = \"@erreur@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-chip-err*\" style \"ca-chip-err\"\n"
"style \"ca-toast-ok\" { fg[NORMAL] = \"@succes@\" font_name = \"DejaVu Sans Bold 9\" }\n"
"widget \"*ca-toast-ok*\" style \"ca-toast-ok\"\n"
"style \"ca-toast-err\" { fg[NORMAL] = \"@erreur@\" font_name = \"DejaVu Sans Bold 9\" }\n"
"widget \"*ca-toast-err*\" style \"ca-toast-err\"\n"
/* menu, onglets, paliers */
"style \"ca-nav\" { fg[NORMAL] = \"@texte2@\" fg[PRELIGHT] = \"@texte@\" fg[SELECTED] = \"@accent@\" font_name = \"DejaVu Sans 10\" }\n"
"widget \"*ca-nav*\" style \"ca-nav\"\n"
"style \"ca-nav-badge\" { fg[NORMAL] = \"@texte2@\" fg[PRELIGHT] = \"@accent@\" fg[SELECTED] = \"@sur_accent@\" font_name = \"DejaVu Sans Bold 8\" }\n"
"widget \"*ca-nav-badge\" style \"ca-nav-badge\"\n"
"style \"ca-icone\" { fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@accent@\" fg[ACTIVE] = \"@accent@\" font_name = \"DejaVu Sans 16\" }\n"
"widget \"*ca-icone*\" style \"ca-icone\"\n"
"style \"ca-onglet\" { fg[NORMAL] = \"@texte2@\" fg[PRELIGHT] = \"@texte@\" fg[SELECTED] = \"@texte@\" font_name = \"DejaVu Sans Bold 9\" }\n"
"widget \"*ca-onglet*\" style \"ca-onglet\"\n"
"style \"ca-palier\" { fg[NORMAL] = \"@texte2@\" }\n"
"widget \"*ca-palier*\" style \"ca-palier\"\n"
"style \"ca-palier-actif\" { fg[NORMAL] = \"@accent@\" }\n"
"widget \"*ca-palier-actif*\" style \"ca-palier-actif\"\n"
/* boutons : seul le texte est géré ici, la pilule est dessinée en cairo */
"style \"ca-btn\" {\n"
"  fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@texte@\" fg[ACTIVE] = \"@texte@\" fg[INSENSITIVE] = \"@texte3@\"\n"
"  GtkButton::inner-border = { 20, 20, 9, 9 }\n"
"  GtkButton::default-border = { 0, 0, 0, 0 }\n"
"  GtkButton::default-outside-border = { 0, 0, 0, 0 }\n"
"  GtkButton::child-displacement-x = 0\n"
"  GtkButton::child-displacement-y = 0\n"
"  font_name = \"DejaVu Sans Bold 9\"\n"
"}\n"
"widget_class \"*GtkButton*\" style \"ca-btn\"\n"
"style \"ca-btn-primaire\" = \"ca-btn\" { fg[NORMAL] = \"@sur_accent@\" fg[PRELIGHT] = \"@sur_accent@\" fg[ACTIVE] = \"@sur_accent@\" }\n"
"widget \"*ca-btn-primaire*\" style \"ca-btn-primaire\"\n"
"style \"ca-btn-fantome\" = \"ca-btn\" { fg[NORMAL] = \"@texte2@\" fg[PRELIGHT] = \"@texte@\" fg[ACTIVE] = \"@texte@\" }\n"
"widget \"*ca-btn-fantome*\" style \"ca-btn-fantome\"\n"
"style \"ca-btn-danger\" = \"ca-btn\" { fg[NORMAL] = \"@erreur@\" fg[PRELIGHT] = \"@sur_erreur@\" fg[ACTIVE] = \"@sur_erreur@\" }\n"
"widget \"*ca-btn-danger*\" style \"ca-btn-danger\"\n"
"style \"ca-btn-actif\" = \"ca-btn\" { fg[NORMAL] = \"@accent@\" fg[PRELIGHT] = \"@accent@\" fg[ACTIVE] = \"@accent@\" }\n"
"widget \"*ca-btn-actif*\" style \"ca-btn-actif\"\n"
"style \"ca-btn-off\" = \"ca-btn\" { fg[NORMAL] = \"@texte3@\" fg[PRELIGHT] = \"@texte3@\" fg[ACTIVE] = \"@texte3@\" }\n"
"widget \"*ca-btn-off*\" style \"ca-btn-off\"\n"
/* champs : sans cadre GTK, la boîte arrondie est dessinée autour */
"style \"ca-entry\" {\n"
"  base[NORMAL] = \"@champ@\" base[INSENSITIVE] = \"@champ@\" text[NORMAL] = \"@texte@\" text[INSENSITIVE] = \"@texte3@\"\n"
"  base[SELECTED] = \"@accent@\" text[SELECTED] = \"@sur_accent@\" base[ACTIVE] = \"@accent@\" text[ACTIVE] = \"@sur_accent@\"\n"
"  bg[NORMAL] = \"@champ@\" bg[PRELIGHT] = \"@surface2@\" bg[ACTIVE] = \"@ligne@\" bg[INSENSITIVE] = \"@champ@\"\n"
"  fg[NORMAL] = \"@texte2@\" fg[PRELIGHT] = \"@accent@\" fg[ACTIVE] = \"@accent@\"\n"
"  xthickness = 0 ythickness = 0\n"
"  GtkEntry::inner-border = { 4, 4, 7, 7 }\n"
"  font_name = \"DejaVu Sans 10\"\n"
"}\n"
"class \"GtkEntry\" style \"ca-entry\"\n"
"style \"ca-combo\" { fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@texte@\" fg[ACTIVE] = \"@texte@\" text[NORMAL] = \"@texte@\" }\n"
"widget_class \"*GtkComboBox*\" style \"ca-combo\"\n"
"style \"ca-menu\" { bg[NORMAL] = \"@surface@\" bg[PRELIGHT] = \"@selection@\" fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@accent@\" xthickness = 1 ythickness = 3 }\n"
"class \"GtkMenu\" style \"ca-menu\"\n"
"widget_class \"*GtkMenuItem*\" style \"ca-menu\"\n"
"style \"ca-check\" { fg[NORMAL] = \"@texte@\" fg[PRELIGHT] = \"@texte@\" fg[ACTIVE] = \"@texte@\" }\n"
"class \"GtkCheckButton\" style \"ca-check\"\n"
/* tableau */
"style \"ca-table\" {\n"
"  base[NORMAL] = \"@surface@\" text[NORMAL] = \"@texte@\"\n"
"  base[SELECTED] = \"@selection@\" text[SELECTED] = \"@texte@\" base[ACTIVE] = \"@selection@\" text[ACTIVE] = \"@texte@\"\n"
"  bg[NORMAL] = \"@surface@\"\n"
"  GtkTreeView::even-row-color = \"@surface@\"\n"
"  GtkTreeView::odd-row-color = \"@alt@\"\n"
"  GtkTreeView::vertical-separator = 16\n"
"  GtkTreeView::horizontal-separator = 16\n"
"}\n"
"widget \"*ca-table\" style \"ca-table\"\n"
"style \"ca-table-entete\" { fg[NORMAL] = \"@texte3@\" fg[PRELIGHT] = \"@texte@\" fg[ACTIVE] = \"@texte@\" font_name = \"DejaVu Sans Bold 8\" GtkButton::inner-border = { 8, 8, 10, 10 } }\n"
"widget \"*ca-table.*\" style \"ca-table-entete\"\n"
"style \"ca-scroll\" { bg[NORMAL] = \"@ligne@\" bg[PRELIGHT] = \"@texte3@\" bg[ACTIVE] = \"@surface@\" bg[SELECTED] = \"@ligne@\"\n"
"  GtkScrollbar::has-backward-stepper = 0 GtkScrollbar::has-forward-stepper = 0\n"
"  GtkRange::slider-width = 8 GtkRange::trough-border = 2 GtkRange::stepper-size = 0 xthickness = 0 ythickness = 0 }\n"
"class \"GtkScrollbar\" style \"ca-scroll\"\n"
"style \"ca-barre\" { bg[NORMAL] = \"@surface@\" }\n"
"class \"GtkProgressBar\" style \"ca-barre\"\n"
/* boîtes de dialogue (confirmation de suppression) */
"style \"ca-dialogue\" { bg[NORMAL] = \"@surface@\" }\n"
"class \"GtkDialog\" style \"ca-dialogue\"\n";

static GSList *bascules = NULL;      /* labels « ☀ Jour / ☾ Nuit » à mettre à jour */
static GSList *rappels = NULL;       /* fonctions à appeler après une bascule de thème */

static void WC_remplacer_tous(GString *s, const char *jeton, const char *val)
{
    gsize lj = strlen(jeton), lv = strlen(val), pos = 0;
    gchar *p;
    while ((p = strstr(s->str + pos, jeton)) != NULL) {
        pos = (gsize) (p - s->str);
        g_string_erase(s, pos, lj);
        g_string_insert(s, pos, val);
        pos += lv;
    }
}

static void WC_theme_appliquer(void)
{
    GString *s = g_string_new(RC_MODELE);
    int i;
    for (i = 0; i < C_N; i++) WC_remplacer_tous(s, JETONS[i], T[i]);
    gtk_rc_parse_string(s->str);
    gtk_rc_reset_styles(gtk_settings_get_default());
    g_string_free(s, TRUE);
}

void WC_theme_init(gboolean nuit)
{
    /* thème GTK neutre intégré à GTK : même rendu sur toutes les machines */
    g_object_set(gtk_settings_get_default(), "gtk-theme-name", "Raleigh", "gtk-button-images", FALSE, NULL);
    T = nuit ? NUIT : JOUR;
    WC_theme_appliquer();
}

gboolean WC_theme_est_nuit(void) { return T == NUIT; }
const char *WC_theme_couleur(int c) { return T[c]; }
const char *WC_theme_couleur_niveau(int n) { return (T == NUIT ? NIV_NUIT : NIV_JOUR)[CLAMP(n, 0, 3)]; }
void WC_theme_ecouter(void (*WC_rappel)(void)) { rappels = g_slist_append(rappels, (gpointer) WC_rappel); }
void WC_theme_oublier(void (*WC_rappel)(void)) { rappels = g_slist_remove(rappels, (gpointer) WC_rappel); }

static const char *WC_texte_bascule(void)
{
    return T == JOUR ? "\xE2\x98\x80  Jour" : "\xE2\x98\xBE  Nuit";
}

void WC_theme_basculer(void)
{
    GSList *l;
    GList *fen, *f;
    T = (T == JOUR) ? NUIT : JOUR;
    WC_theme_appliquer();
    for (l = bascules; l != NULL; l = l->next) gtk_label_set_text(GTK_LABEL(l->data), WC_texte_bascule());
    for (l = rappels; l != NULL; l = l->next) ((void (*)(void)) l->data)();
    fen = gtk_window_list_toplevels();
    for (f = fen; f != NULL; f = f->next) gtk_widget_queue_draw(GTK_WIDGET(f->data));
    g_list_free(fen);
}

/* =====================================================================
 * 2. OUTILS CAIRO
 * ===================================================================== */

void WC_ui_rgb(int c, double *r, double *g, double *b)
{
    unsigned int v = (unsigned int) strtoul(T[c] + 1, NULL, 16);
    *r = ((v >> 16) & 0xFF) / 255.0;
    *g = ((v >> 8) & 0xFF) / 255.0;
    *b = (v & 0xFF) / 255.0;
}

void WC_ui_source(cairo_t *cr, int c, double alpha)
{
    double r, g, b;
    WC_ui_rgb(c, &r, &g, &b);
    cairo_set_source_rgba(cr, r, g, b, alpha);
}

/* couleur intermédiaire entre deux couleurs du thème (transitions de survol) */
static void WC_source_mix(cairo_t *cr, int c1, int c2, double t)
{
    double r1, g1, b1, r2, g2, b2;
    if (c1 < 0 && c2 < 0) return;
    if (c1 < 0) { WC_ui_source(cr, c2, t); return; }
    if (c2 < 0) { WC_ui_source(cr, c1, 1 - t); return; }
    WC_ui_rgb(c1, &r1, &g1, &b1);
    WC_ui_rgb(c2, &r2, &g2, &b2);
    cairo_set_source_rgb(cr, r1 + (r2 - r1) * t, g1 + (g2 - g1) * t, b1 + (b2 - b1) * t);
}

void WC_ui_arrondi(cairo_t *cr, double x, double y, double w, double h, double r)
{
    if (r > h / 2) r = h / 2;
    if (r > w / 2) r = w / 2;
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -M_PI / 2, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, M_PI / 2);
    cairo_arc(cr, x + r, y + h - r, r, M_PI / 2, M_PI);
    cairo_arc(cr, x + r, y + r, r, M_PI, 3 * M_PI / 2);
    cairo_close_path(cr);
}

/* ombre douce : plusieurs contours transparents empilés */
void WC_ui_ombre(cairo_t *cr, double x, double y, double w, double h, double r, int force)
{
    int i, n = force == 2 ? 5 : 3;
    double a = (T == NUIT ? 0.09 : 0.014) * (force == 2 ? 1.0 : 1.4);
    for (i = n; i >= 1; i--) {
        cairo_set_source_rgba(cr, 0.20, 0.08, 0.10, a);
        WC_ui_arrondi(cr, x - i * 0.5, y + i * 0.9, w + i, h + i * 0.4, r + i * 0.5);
        cairo_fill(cr);
    }
}

void WC_ui_texte(cairo_t *cr, const char *police, const char *markup, double x, double y, int aligne)
{
    PangoLayout *ly = pango_cairo_create_layout(cr);
    PangoFontDescription *fd = pango_font_description_from_string(police);
    int w, h;
    pango_layout_set_font_description(ly, fd);
    pango_layout_set_markup(ly, markup, -1);
    pango_layout_get_pixel_size(ly, &w, &h);
    cairo_move_to(cr, aligne == 1 ? x - w : aligne == 2 ? x - w / 2.0 : x, aligne == 2 ? y - h / 2.0 : y);
    pango_cairo_show_layout(cr, ly);
    pango_font_description_free(fd);
    g_object_unref(ly);
}

void WC_ui_milliers(int v, char *out, size_t taille)
{
    if (v >= 1000) g_snprintf(out, taille, "%d %03d", v / 1000, v % 1000);
    else g_snprintf(out, taille, "%d", v);
}

void WC_ui_montant(double v, char *out, size_t taille)
{
    long c = lround(fabs(v) * 100), e = c / 100;
    char ent[32];
    if (e >= 1000000) g_snprintf(ent, sizeof ent, "%ld %03ld %03ld", e / 1000000, e / 1000 % 1000, e % 1000);
    else if (e >= 1000) g_snprintf(ent, sizeof ent, "%ld %03ld", e / 1000, e % 1000);
    else g_snprintf(ent, sizeof ent, "%ld", e);
    if (c % 100) g_snprintf(out, taille, "%s%s,%02ld DT", v < 0 ? "−" : "", ent, c % 100);
    else g_snprintf(out, taille, "%s%s DT", v < 0 ? "−" : "", ent);
}

/* =====================================================================
 * 3. FORMES : comment dessiner un widget selon son état GTK
 *    Indices : NORMAL, ACTIVE (appuyé), PRELIGHT (survol), SELECTED, INSENSITIVE. -1 = rien.
 * ===================================================================== */

typedef struct {
    const char *nom;
    int fond[5], bord[5];
    double rayon;          /* < 0 : pilule (rayon = demi-hauteur) */
    int ombre, marge;
} WC_Forme;

static const WC_Forme FORMES[] = {
    {"ca-carte",        {C_SURFACE, C_SURFACE, C_SURFACE, C_SURFACE, C_SURFACE}, {C_LIGNE, C_LIGNE, C_LIGNE, C_LIGNE, C_LIGNE}, 16, 2, 5},
    {"ca-champ-boite",  {C_CHAMP, C_CHAMP, C_CHAMP, C_CHAMP, C_SURFACE2}, {C_LIGNE, C_LIGNE, C_TEXTE3, C_LIGNE, C_LIGNE}, 10, 0, 0},
    {"ca-btn-primaire", {C_ACCENT, C_ACCENT_A, C_ACCENT_H, C_ACCENT, C_SURFACE2}, {-1, -1, -1, -1, -1}, -1, 1, 2},
    {"ca-btn-fantome",  {-1, C_SURFACE2, C_SURFACE2, -1, -1}, {-1, -1, -1, -1, -1}, -1, 0, 2},
    {"ca-btn-danger",   {C_ERREUR_F, C_ERREUR, C_ERREUR, C_ERREUR_F, C_SURFACE2}, {-1, -1, -1, -1, -1}, -1, 0, 2},
    {"ca-btn-actif",    {C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION}, {C_ACCENT, C_ACCENT, C_ACCENT, C_ACCENT, C_ACCENT}, -1, 0, 2},
    {"ca-btn-off",      {C_SURFACE2, C_SURFACE2, C_SURFACE2, C_SURFACE2, C_SURFACE2}, {-1, -1, -1, -1, -1}, -1, 0, 2},
    {"ca-btn",          {C_SURFACE, C_SURFACE2, C_SURFACE2, C_SURFACE, C_SURFACE2}, {C_LIGNE, C_LIGNE, C_TEXTE3, C_LIGNE, C_LIGNE}, -1, 0, 2},
    {"ca-nav",          {-1, C_SURFACE2, C_SURFACE2, C_SELECTION, -1}, {-1, -1, -1, -1, -1}, 12, 0, 0},
    {"ca-icone",        {-1, C_SURFACE2, C_SURFACE2, -1, -1}, {-1, -1, -1, -1, -1}, 12, 0, 6},
    {"ca-bascule",      {C_SURFACE2, C_LIGNE, C_LIGNE, C_SURFACE2, C_SURFACE2}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-chip-accent",  {C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-chip-ok",      {C_SUCCES_F, C_SUCCES_F, C_SUCCES_F, C_SUCCES_F, C_SUCCES_F}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-chip-err",     {C_ERREUR_F, C_ERREUR_F, C_ERREUR_F, C_ERREUR_F, C_ERREUR_F}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-chip",         {C_SURFACE2, C_SURFACE2, C_SURFACE2, C_SURFACE2, C_SURFACE2}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-toast-ok",     {C_SUCCES_F, C_SUCCES_F, C_SUCCES_F, C_SUCCES_F, C_SUCCES_F}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-toast-err",    {C_ERREUR_F, C_ERREUR_F, C_ERREUR_F, C_ERREUR_F, C_ERREUR_F}, {-1, -1, -1, -1, -1}, -1, 0, 0},
    {"ca-palier-actif", {C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION, C_SELECTION}, {-1, -1, -1, -1, -1}, 10, 0, 0},
};

static const WC_Forme *WC_forme_pour(GtkWidget *w)
{
    const char *nom = gtk_widget_get_name(w);
    size_t i;
    for (i = 0; i < G_N_ELEMENTS(FORMES); i++)
        if (strcmp(nom, FORMES[i].nom) == 0) return &FORMES[i];
    return NULL;
}

/* --- transition douce entre deux états (≈ 120 ms) --- */

typedef struct { GtkWidget *w; double t; int memo; guint id; } WC_Transition;

static WC_Transition *WC_transition(GtkWidget *w)
{
    WC_Transition *tr = g_object_get_data(G_OBJECT(w), "transition");
    if (tr == NULL) {
        tr = g_new0(WC_Transition, 1);
        tr->w = w;
        tr->memo = GTK_STATE_PRELIGHT;
        g_object_set_data_full(G_OBJECT(w), "transition", tr, g_free);
    }
    return tr;
}

static gboolean WC_transition_tick(gpointer data)
{
    WC_Transition *tr = data;
    int etat = gtk_widget_get_state(tr->w);
    double cible = (etat == GTK_STATE_NORMAL) ? 0.0 : 1.0;
    tr->t += cible > tr->t ? 0.16 : -0.16;
    if (fabs(tr->t - cible) < 0.16) tr->t = cible;
    gtk_widget_queue_draw(tr->w);
    if (tr->t == cible) { tr->id = 0; g_object_unref(tr->w); return FALSE; }
    return TRUE;
}

static void WC_etat_change(GtkWidget *w, GtkStateType ancien, gpointer d)
{
    WC_Transition *tr = WC_transition(w);
    int etat = gtk_widget_get_state(w);
    if (etat == GTK_STATE_INSENSITIVE) return;
    if (etat != GTK_STATE_NORMAL) tr->memo = etat;
    if (etat == GTK_STATE_ACTIVE) { tr->t = 1; gtk_widget_queue_draw(w); return; }   /* clic : immédiat */
    if (tr->id == 0) { g_object_ref(w); tr->id = g_timeout_add(16, WC_transition_tick, tr); }
}

static void WC_champ_dessiner(cairo_t *cr, GtkWidget *w, const WC_Forme *f, double x, double y, double WC_W, double H, double r)
{
    gboolean WC_focus = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "focus"));
    gboolean erreur = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "erreur"));
    WC_ui_arrondi(cr, x + 0.5, y + 0.5, WC_W - 1, H - 1, r);
    WC_ui_source(cr, erreur ? C_ERREUR_F : f->fond[0], 1);
    cairo_fill_preserve(cr);
    WC_ui_source(cr, erreur ? C_ERREUR : WC_focus ? C_ACCENT : C_LIGNE, 1);
    cairo_set_line_width(cr, WC_focus || erreur ? 1.6 : 1.0);
    cairo_stroke(cr);
}

static gboolean WC_forme_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    const WC_Forme *f = WC_forme_pour(w);
    GtkAllocation a;
    cairo_t *cr;
    double x, y, WC_W, H, r, t;
    int etat = gtk_widget_get_state(w), memo;
    WC_Transition *tr;

    if (f == NULL) return FALSE;
    gtk_widget_get_allocation(w, &a);
    cr = gdk_cairo_create(e->window);
    gdk_cairo_region(cr, e->region);
    cairo_clip(cr);
    x = a.x + f->marge;
    y = a.y + f->marge;
    WC_W = a.width - 2 * f->marge;
    H = a.height - 2 * f->marge;
    r = f->rayon < 0 ? H / 2 : f->rayon;

    if (f->ombre) WC_ui_ombre(cr, x, y, WC_W, H, r, f->ombre);

    if (strcmp(f->nom, "ca-champ-boite") == 0) {
        WC_champ_dessiner(cr, w, f, x, y, WC_W, H, r);
    } else {
        tr = WC_transition(w);
        t = (etat == GTK_STATE_NORMAL) ? tr->t : (tr->id ? tr->t : 1.0);
        memo = (etat == GTK_STATE_NORMAL) ? tr->memo : etat;
        if (etat == GTK_STATE_INSENSITIVE) { memo = etat; t = 1; }
        WC_ui_arrondi(cr, x, y, WC_W, H, r);
        if (f->fond[0] >= 0 || f->fond[memo] >= 0) {
            WC_source_mix(cr, f->fond[0], f->fond[memo], t);
            cairo_fill_preserve(cr);
        }
        if (f->bord[0] >= 0) {
            WC_source_mix(cr, f->bord[0], f->bord[memo], t);
            cairo_set_line_width(cr, 1.0);
            WC_ui_arrondi(cr, x + 0.5, y + 0.5, WC_W - 1, H - 1, r);
            cairo_stroke(cr);
        }
        cairo_new_path(cr);
        /* repère de focus clavier sur les boutons (remplace le pointillé GTK) */
        if (GTK_IS_BUTTON(w) && gtk_widget_has_focus(w)) {
            WC_ui_source(cr, C_OR, 0.9);
            cairo_set_line_width(cr, 1.5);
            WC_ui_arrondi(cr, x - 1.5, y - 1.5, WC_W + 3, H + 3, r + 1.5);
            cairo_stroke(cr);
        }
    }
    cairo_destroy(cr);

    if (GTK_IS_BUTTON(w)) {             /* bouton : on dessine son texte et on bloque le dessin GTK */
        GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(w));
        if (enfant) gtk_container_propagate_expose(GTK_CONTAINER(w), enfant, e);
        return TRUE;
    }
    return FALSE;                        /* conteneur : GTK dessine ensuite les enfants par-dessus */
}

static void WC_habiller(GtkWidget *w)
{
    if (g_object_get_data(G_OBJECT(w), "habille")) return;
    g_object_set_data(G_OBJECT(w), "habille", GINT_TO_POINTER(1));
    g_signal_connect(w, "expose-event", G_CALLBACK(WC_forme_expose), NULL);
    g_signal_connect(w, "state-changed", G_CALLBACK(WC_etat_change), NULL);
}

void WC_ui_renommer(GtkWidget *w, const char *nom)
{
    gtk_widget_set_name(w, nom);
    gtk_widget_reset_rc_styles(w);
    gtk_widget_queue_draw(w);
}

void WC_ui_bouton_actif(GtkWidget *b, gboolean WC_actif)
{
    const char *nom_normal = g_object_get_data(G_OBJECT(b), "nom-normal");
    if (nom_normal == NULL) {
        nom_normal = g_strdup(gtk_widget_get_name(b));
        g_object_set_data_full(G_OBJECT(b), "nom-normal", (gpointer) nom_normal, g_free);
    }
    g_object_set_data(G_OBJECT(b), "off", GINT_TO_POINTER(!WC_actif));
    WC_ui_renommer(b, WC_actif ? nom_normal : "ca-btn-off");
}

gboolean WC_ui_bouton_est_off(GtkWidget *b) { return GPOINTER_TO_INT(g_object_get_data(G_OBJECT(b), "off")); }

void WC_ui_bouton_style(GtkWidget *b, const char *style)
{
    gtk_widget_set_name(b, style);
    WC_habiller(b);
}

/* =====================================================================
 * 4. WIDGETS SPÉCIAUX
 * ===================================================================== */

/* --- cases à cocher et boutons radio : indicateur dessiné --- */
static gboolean WC_coche_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(e->window);
    gboolean WC_actif = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w));
    gboolean survol = gtk_widget_get_state(w) == GTK_STATE_PRELIGHT;
    gboolean radio = GTK_IS_RADIO_BUTTON(w);
    double x, y, s = 18;
    GtkWidget *enfant;

    gtk_widget_get_allocation(w, &a);
    x = a.x + 2;
    y = a.y + (a.height - s) / 2;
    if (radio) cairo_arc(cr, x + s / 2, y + s / 2, s / 2 - 0.5, 0, 2 * M_PI);
    else WC_ui_arrondi(cr, x + 0.5, y + 0.5, s - 1, s - 1, 5);
    WC_ui_source(cr, WC_actif && !radio ? C_ACCENT : C_CHAMP, 1);
    cairo_fill_preserve(cr);
    WC_ui_source(cr, WC_actif || survol ? C_ACCENT : C_TEXTE3, 1);
    cairo_set_line_width(cr, 1.4);
    cairo_stroke(cr);
    if (WC_actif && radio) {
        WC_ui_source(cr, C_ACCENT, 1);
        cairo_arc(cr, x + s / 2, y + s / 2, 4.5, 0, 2 * M_PI);
        cairo_fill(cr);
    } else if (WC_actif) {
        WC_ui_source(cr, C_SUR_ACCENT, 1);
        cairo_set_line_width(cr, 2.2);
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_move_to(cr, x + 4.5, y + 9.5);
        cairo_line_to(cr, x + 7.8, y + 12.8);
        cairo_line_to(cr, x + 13.5, y + 5.8);
        cairo_stroke(cr);
    }
    cairo_destroy(cr);
    enfant = gtk_bin_get_child(GTK_BIN(w));
    if (enfant) gtk_container_propagate_expose(GTK_CONTAINER(w), enfant, e);
    return TRUE;
}

/* --- barre de progression arrondie (on garde le vrai GtkProgressBar de Glade) --- */
static gboolean WC_jauge_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    double f = gtk_progress_bar_get_fraction(GTK_PROGRESS_BAR(w)), h, larg;
    gboolean or = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "or"));
    cairo_pattern_t *pat;
    double r1, g1, b1, r2, g2, b2;

    gtk_widget_get_allocation(w, &a);
    WC_ui_source(cr, C_SURFACE, 1);
    cairo_paint(cr);
    h = a.height;
    WC_ui_arrondi(cr, 0, 0, a.width, h, h / 2);
    WC_ui_source(cr, C_SURFACE2, 1);
    cairo_fill(cr);
    if (f > 0.001) {
        larg = MAX(h, a.width * f);
        if (or) {
            WC_ui_rgb(C_OR, &r1, &g1, &b1);
            r2 = MIN(1, r1 + 0.18); g2 = MIN(1, g1 + 0.16); b2 = MIN(1, b1 + 0.12);
        } else {
            WC_ui_rgb(C_ACCENT_A, &r1, &g1, &b1);
            WC_ui_rgb(C_ACCENT_H, &r2, &g2, &b2);
        }
        pat = cairo_pattern_create_linear(0, 0, larg, 0);
        cairo_pattern_add_color_stop_rgb(pat, 0, r1, g1, b1);
        cairo_pattern_add_color_stop_rgb(pat, 1, r2, g2, b2);
        WC_ui_arrondi(cr, 0, 0, larg, h, h / 2);
        cairo_set_source(cr, pat);
        cairo_fill(cr);
        cairo_pattern_destroy(pat);
    }
    cairo_destroy(cr);
    return TRUE;
}

/* --- en-têtes du tableau : à plat avec un filet --- */
static gboolean WC_entete_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(e->window);
    GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(w));
    gtk_widget_get_allocation(w, &a);
    WC_ui_source(cr, C_SURFACE, 1);
    cairo_rectangle(cr, a.x, a.y, a.width, a.height);
    cairo_fill(cr);
    WC_ui_source(cr, C_LIGNE, 1);
    cairo_rectangle(cr, a.x, a.y + a.height - 1, a.width, 1);
    cairo_fill(cr);
    cairo_destroy(cr);
    if (enfant) gtk_container_propagate_expose(GTK_CONTAINER(w), enfant, e);
    return TRUE;
}

void WC_ui_colonne(GtkTreeView *tv, const char *titre, int col, int couleur, gfloat x, gboolean gras)
{
    GtkCellRenderer *r = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *c;
    g_object_set(r, "xalign", x, NULL);
    if (gras) g_object_set(r, "weight", PANGO_WEIGHT_BOLD, NULL);
    c = gtk_tree_view_column_new_with_attributes(titre, r, "text", col, NULL);
    if (couleur >= 0) gtk_tree_view_column_add_attribute(c, r, "foreground", couleur);
    gtk_tree_view_column_set_resizable(c, TRUE);
    gtk_tree_view_append_column(tv, c);
    if (c->button) g_signal_connect(c->button, "expose-event", G_CALLBACK(WC_entete_expose), NULL);
}

/* habille les en-têtes d'un tableau dont les colonnes ont déjà été créées par le code C */
void WC_ui_entetes(GtkTreeView *tv)
{
    GList *cols = gtk_tree_view_get_columns(tv), *l;
    for (l = cols; l != NULL; l = l->next) {
        GtkTreeViewColumn *c = l->data;
        if (c->button && !g_object_get_data(G_OBJECT(c->button), "entete"))
            g_object_set_data(G_OBJECT(c->button), "entete", GINT_TO_POINTER(1)),
            g_signal_connect(c->button, "expose-event", G_CALLBACK(WC_entete_expose), NULL);
    }
    g_list_free(cols);
}

/* --- liste déroulante dans une boîte arrondie : on efface son bouton interne --- */
static gboolean WC_transparent_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(w));
    if (enfant) gtk_container_propagate_expose(GTK_CONTAINER(w), enfant, e);
    return TRUE;
}

static void WC_combo_interne(GtkWidget *w, gpointer d)
{
    if (GTK_IS_SEPARATOR(w)) { gtk_widget_set_no_show_all(w, TRUE); gtk_widget_hide(w); return; }
    if (GTK_IS_TOGGLE_BUTTON(w)) g_signal_connect(w, "expose-event", G_CALLBACK(WC_transparent_expose), NULL);
    if (GTK_IS_CONTAINER(w)) gtk_container_forall(GTK_CONTAINER(w), WC_combo_interne, NULL);
}

/* --- champs de saisie dans une boîte arrondie, avec focus et erreur --- */
static gboolean WC_saisie_focus(GtkWidget *w, GdkEventFocus *e, gpointer boite)
{
    g_object_set_data(G_OBJECT(boite), "focus", GINT_TO_POINTER(e->in));
    gtk_widget_queue_draw(GTK_WIDGET(boite));
    return FALSE;
}

static void WC_saisie_change(GtkEditable *e, gpointer boite)
{
    if (g_object_get_data(G_OBJECT(boite), "erreur")) {
        g_object_set_data(G_OBJECT(boite), "erreur", NULL);
        gtk_widget_queue_draw(GTK_WIDGET(boite));
    }
}

static void WC_champ_preparer(GtkWidget *boite)
{
    GtkWidget *enfant = gtk_bin_get_child(GTK_BIN(boite));
    if (enfant == NULL) return;
    if (GTK_IS_ENTRY(enfant)) {                       /* GtkEntry et GtkSpinButton */
        gtk_entry_set_has_frame(GTK_ENTRY(enfant), FALSE);
        g_signal_connect(enfant, "focus-in-event", G_CALLBACK(WC_saisie_focus), boite);
        g_signal_connect(enfant, "focus-out-event", G_CALLBACK(WC_saisie_focus), boite);
        g_signal_connect(enfant, "changed", G_CALLBACK(WC_saisie_change), boite);
    }
    if (GTK_IS_COMBO_BOX(enfant)) gtk_container_forall(GTK_CONTAINER(enfant), WC_combo_interne, NULL);
    if (GTK_IS_BOX(enfant)) {              /* zone_xxx : boite dans laquelle le code C a ajoute un combo */
        GList *fils = gtk_container_get_children(GTK_CONTAINER(enfant)), *l;
        for (l = fils; l != NULL; l = l->next)
            if (GTK_IS_COMBO_BOX(l->data)) {
                gtk_container_forall(GTK_CONTAINER(l->data), WC_combo_interne, NULL);
                g_object_set_data(G_OBJECT(l->data), "boite", boite);
            }
        g_list_free(fils);
    }
    g_object_set_data(G_OBJECT(enfant), "boite", boite);
}

/* texte d'indication affiché tant que le champ est vide (GTK 2 n'a pas de « placeholder ») */
static gboolean WC_indice_expose(GtkWidget *w, GdkEventExpose *e, gpointer txt)
{
    cairo_t *cr;
    if (gtk_entry_get_text(GTK_ENTRY(w))[0] != '\0') return FALSE;
    if (e->window == gtk_widget_get_window(w)) return FALSE;     /* seulement la zone de texte */
    cr = gdk_cairo_create(e->window);
    WC_ui_source(cr, C_TEXTE3, 1);
    WC_ui_texte(cr, "DejaVu Sans 10", txt, 9, 7, 0);
    cairo_destroy(cr);
    return FALSE;
}

void WC_ui_indice(GtkWidget *entry, const char *txt)
{
    g_signal_connect_after(entry, "expose-event", G_CALLBACK(WC_indice_expose), (gpointer) txt);
}

void WC_ui_marquer_erreur(GtkWidget *entry)
{
    GtkWidget *b = g_object_get_data(G_OBJECT(entry), "boite");
    if (b) { g_object_set_data(G_OBJECT(b), "erreur", GINT_TO_POINTER(1)); gtk_widget_queue_draw(b); }
    gtk_widget_grab_focus(entry);
}

/* --- survol des boîtes invisibles (menu, onglets, ☰, bascule) : on change leur ÉTAT --- */
static gboolean WC_survol_entree(GtkWidget *w, GdkEventCrossing *e, gpointer d)
{
    GtkWidget *decaler = g_object_get_data(G_OBJECT(w), "decaler");
    GdkCursor *main_curseur;
    if (e->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    main_curseur = gdk_cursor_new(GDK_HAND2);            /* e->window = fenêtre d'entrée de la boîte */
    gdk_window_set_cursor(e->window, main_curseur);
    gdk_cursor_unref(main_curseur);
    if (gtk_widget_get_state(w) != GTK_STATE_SELECTED) gtk_widget_set_state(w, GTK_STATE_PRELIGHT);
    if (decaler) gtk_misc_set_padding(GTK_MISC(decaler), 5, 0);      /* le nom glisse de 5 px */
    return FALSE;
}

static gboolean WC_survol_sortie(GtkWidget *w, GdkEventCrossing *e, gpointer d)
{
    GtkWidget *decaler = g_object_get_data(G_OBJECT(w), "decaler");
    if (e->detail == GDK_NOTIFY_INFERIOR) return FALSE;
    if (gtk_widget_get_state(w) != GTK_STATE_SELECTED) gtk_widget_set_state(w, GTK_STATE_NORMAL);
    if (decaler) gtk_misc_set_padding(GTK_MISC(decaler), 0, 0);
    return FALSE;
}

static void WC_survolable(GtkWidget *eb)
{
    gtk_widget_add_events(eb, GDK_ENTER_NOTIFY_MASK | GDK_LEAVE_NOTIFY_MASK | GDK_BUTTON_PRESS_MASK);
    g_signal_connect(eb, "enter-notify-event", G_CALLBACK(WC_survol_entree), NULL);
    g_signal_connect(eb, "leave-notify-event", G_CALLBACK(WC_survol_sortie), NULL);
}

/* --- élément du menu : pastille arrondie + badge carré dessinés en cairo --- */
static gboolean WC_nav_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkWidget *badge = g_object_get_data(G_OBJECT(w), "badge");
    int etat = gtk_widget_get_state(w);
    GtkAllocation a;
    cairo_t *cr;
    double s = 32;

    WC_forme_expose(w, e, NULL);                 /* pastille de fond (avec transition) */
    if (badge == NULL) return FALSE;
    gtk_widget_get_allocation(badge, &a);
    cr = gdk_cairo_create(e->window);
    WC_ui_arrondi(cr, a.x + (a.width - s) / 2, a.y + (a.height - s) / 2, s, s, 9);
    WC_ui_source(cr, etat == GTK_STATE_SELECTED ? C_ACCENT : C_SURFACE2, 1);
    cairo_fill(cr);
    cairo_destroy(cr);
    return FALSE;                             /* GTK dessine ensuite le code (PA, VO...) par-dessus */
}

/* --- avatar rond avec les initiales (stockées dans la donnée "initiales") --- */
static gboolean WC_avatar_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    const char *ini = g_object_get_data(G_OBJECT(w), "initiales");
    gtk_widget_get_allocation(w, &a);
    WC_ui_source(cr, C_SURFACE, 1);
    cairo_paint(cr);
    cairo_arc(cr, a.width / 2.0, a.height / 2.0, a.height / 2.0 - 1, 0, 2 * M_PI);
    WC_ui_source(cr, C_ACCENT, 1);
    cairo_fill_preserve(cr);
    WC_ui_source(cr, C_OR, 1);
    cairo_set_line_width(cr, 1.5);
    cairo_stroke(cr);
    if (ini) {
        gchar *m = g_markup_escape_text(ini, -1);
        WC_ui_source(cr, C_SUR_ACCENT, 1);
        WC_ui_texte(cr, "DejaVu Sans Bold 9", m, a.width / 2.0, a.height / 2.0, 2);
        g_free(m);
    }
    cairo_destroy(cr);
    return TRUE;
}

/* --- pastille « ! » de la fenêtre Compte suspendu --- */
static gboolean WC_alerte_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    GtkAllocation a;
    cairo_t *cr = gdk_cairo_create(gtk_widget_get_window(w));
    gtk_widget_get_allocation(w, &a);
    WC_ui_source(cr, C_SURFACE, 1);
    cairo_paint(cr);
    cairo_arc(cr, a.width / 2.0, a.height / 2.0, a.height / 2.0 - 1, 0, 2 * M_PI);
    WC_ui_source(cr, C_ERREUR_F, 1);
    cairo_fill(cr);
    WC_ui_source(cr, C_ERREUR, 1);
    WC_ui_texte(cr, "DejaVu Serif Bold 20", "!", a.width / 2.0, a.height / 2.0, 2);
    cairo_destroy(cr);
    return TRUE;
}

/* --- petites capitales espacées (surtitres, marque) --- */
static void WC_espacer(GtkWidget *l, const char *WC_texte, int espacement)
{
    gchar *m = g_markup_printf_escaped("<span letter_spacing='%d'>%s</span>", espacement, WC_texte);
    gtk_label_set_markup(GTK_LABEL(l), m);
    g_free(m);
}

void WC_ui_surtitre(GtkWidget *l, const char *WC_texte) { WC_espacer(l, WC_texte, 1300); }

static void WC_bascule_label_detruit(GtkWidget *l, gpointer d) { bascules = g_slist_remove(bascules, l); }

/* =====================================================================
 * 5. TABLE DES RÔLES + ui_habiller()
 * ===================================================================== */

enum { R_NOM, R_FORME, R_CHAMP, R_COCHE, R_JAUGE, R_JAUGE_OR, R_NAV, R_SURVOL, R_ONGLET, R_BASCULE,
       R_AVATAR, R_ALERTE_UI_THEME, R_SUR, R_MARQUE, R_OR };

typedef struct { const char *role, *style; int action; } WC_Role;

/*  rôle (2e mot du nom Glade)   style GTK              ce qui est branché */
static const WC_Role ROLES[] = {
    /* textes (GtkLabel) */
    {"titre",    "ca-titre",        R_NOM},      /* grand titre serif            */
    {"stitre",   "ca-titre-moyen",  R_NOM},      /* titre de section serif       */
    {"titreerr", "ca-titre-err",    R_NOM},      /* titre rouge                  */
    {"chiffre",  "ca-chiffre",      R_NOM},      /* grand nombre (compteurs)     */
    {"marque",   "ca-marque",       R_MARQUE},   /* CARTHAGE AIRWAYS espacé      */
    {"t2",       "ca-t2",           R_NOM},      /* texte secondaire             */
    {"t3",       "ca-t3",           R_NOM},      /* petite légende               */
    {"sur",      "ca-surtitre",     R_SUR},      /* SURTITRE EN CAPITALES        */
    {"val",      "ca-valeur",       R_NOM},      /* valeur en gras               */
    {"acc",      "ca-accent-txt",   R_NOM},      /* texte couleur d'accent       */
    {"err",      "ca-erreur",       R_NOM},      /* message d'erreur             */
    {"mono",     "ca-mono",         R_NOM},      /* texte à chasse fixe          */
    {"or",       "ca-or",           R_OR},       /* texte doré (panneau connexion) */
    {"blanc",    "ca-blanc",        R_NOM},
    {"blancp",   "ca-blancp",       R_NOM},
    {"badge",    "ca-nav-badge",    R_NOM},      /* code PA, VO... du menu       */
    {"navtxt",   "ca-nav-nom",      R_NOM},
    {"ongtxt",   "ca-onglet-txt",   R_NOM},
    {"icotxt",   "ca-icone-txt",    R_NOM},
    /* conteneurs dessinés */
    {"carte",    "ca-carte",        R_FORME},    /* GtkAlignment : carte blanche + ombre */
    {"champ",    "ca-champ-boite",  R_CHAMP},    /* GtkAlignment autour d'un GtkEntry/Spin/Combo */
    {"btnp",     "ca-btn-primaire", R_FORME},    /* GtkButton : pilule bordeaux  */
    {"btnf",     "ca-btn-fantome",  R_FORME},    /* GtkButton : sans fond        */
    {"btnd",     "ca-btn-danger",   R_FORME},    /* GtkButton : rouge            */
    {"btn",      "ca-btn",          R_FORME},    /* GtkButton : secondaire       */
    {"chipa",    "ca-chip-accent",  R_FORME},    /* GtkEventBox : pastille       */
    {"chipok",   "ca-chip-ok",      R_FORME},
    {"chiperr",  "ca-chip-err",     R_FORME},
    {"chip",     "ca-chip",         R_FORME},
    {"toast",    "ca-toast-ok",     R_FORME},    /* message temporaire           */
    {"palier",   "ca-palier",       R_FORME},
    {"nav",      "ca-nav",          R_NAV},      /* GtkEventBox : élément du menu ☰ */
    {"icone",    "ca-icone",        R_SURVOL},   /* GtkEventBox : bouton ☰       */
    {"bascule",  "ca-bascule",      R_BASCULE},  /* GtkEventBox : ☀ Jour / ☾ Nuit */
    {"onglet",   "ca-onglet",       R_ONGLET},   /* GtkEventBox : onglet segmenté */
    {"topbar",   "ca-topbar",       R_NOM},      /* GtkEventBox : fond « surface » */
    {"sidebar",  "ca-sidebar",      R_NOM},
    {"surface",  "ca-sidebar",      R_NOM},
    {"ligne",    "ca-ligne",        R_NOM},      /* GtkEventBox de 1 px : filet  */
    {"table",    "ca-table",        R_NOM},      /* GtkTreeView                  */
    {"coche",    "ca-coche",        R_COCHE},    /* GtkCheckButton / GtkRadioButton */
    {"jauge",    "ca-jauge",        R_JAUGE},    /* GtkProgressBar bordeaux      */
    {"jaugeor",  "ca-jauge",        R_JAUGE_OR}, /* GtkProgressBar dorée         */
    {"avatar",   "ca-avatar",       R_AVATAR},   /* GtkDrawingArea : initiales   */
    {"alerte",   "ca-sur-carte",    R_ALERTE_UI_THEME},   /* GtkDrawingArea : « ! »       */
    {"cartefid", "ca-sur-fond",     R_NOM},      /* GtkDrawingArea : carte de fidélité (module 1) */
    {"billet",   "ca-sur-fond",     R_NOM},      /* GtkDrawingArea : carte d'embarquement (module 3) */
};

/* Cherche, sous `w`, le widget dont le nom Glade est `nom`.
   (Remplace lookup_widget : marche avec libglade comme avec le code généré.) */
static GtkWidget *WC_chercher_nom(GtkWidget *w, const char *nom)
{
    const char *n = g_object_get_data(G_OBJECT(w), "nom-glade");
    GtkWidget *trouve = NULL;
    GList *enfants, *l;
    if (n == NULL) n = gtk_widget_get_name(w);
    if (n != NULL && strcmp(n, nom) == 0) return w;
    if (!GTK_IS_CONTAINER(w)) return NULL;
    enfants = gtk_container_get_children(GTK_CONTAINER(w));
    for (l = enfants; l != NULL && trouve == NULL; l = l->next) trouve = WC_chercher_nom(l->data, nom);
    g_list_free(enfants);
    return trouve;
}

GtkWidget *WC_ui_w(GtkWidget *fenetre, const char *nom)
{
    GtkWidget *w = WC_chercher_nom(fenetre, nom);
    if (w == NULL) g_warning("ui_w : widget « %s » introuvable", nom);
    return w;
}

/* Donne un nom de rôle à des widgets qui ont gardé leur ancien nom Glade
   (ex. "btn_ajouter" -> "adm_btnp_ajouter"). À appeler AVANT ui_habiller(). */
void WC_ui_alias(GtkWidget *fenetre, const WC_UiAlias *table)
{
    for (; table->ancien != NULL; table++) {
        GtkWidget *w = WC_chercher_nom(fenetre, table->ancien);
        if (w != NULL) gtk_widget_set_name(w, table->nouveau);
        else g_warning("ui_alias : « %s » introuvable", table->ancien);
    }
}

/* rôle = texte entre le 1er et le 2e '_' du nom Glade */
static const WC_Role *WC_role_de(const char *nom_glade)
{
    const char *d, *f;
    if (strncmp(nom_glade, "WC_", 3) == 0) nom_glade += 3;     /* initiales WC_ : on les saute */
    d = strchr(nom_glade, '_');
    size_t i, n;
    if (d == NULL) return NULL;
    d++;
    f = strchr(d, '_');
    n = f ? (size_t) (f - d) : strlen(d);
    for (i = 0; i < G_N_ELEMENTS(ROLES); i++)
        if (strlen(ROLES[i].role) == n && strncmp(ROLES[i].role, d, n) == 0) return &ROLES[i];
    return NULL;
}

/* -- Si l'option « Définir les noms des widgets » était décochée dans Glade, les widgets
 *    n'ont pas de nom : on le retrouve grâce à GLADE_HOOKUP_OBJECT (nom -> widget). -- */
static void WC_lister(GtkWidget *w, gpointer ens)
{
    g_hash_table_insert(ens, w, w);
    if (GTK_IS_CONTAINER(w)) gtk_container_forall(GTK_CONTAINER(w), WC_lister, ens);
}

typedef struct { GHashTable *ens; GSList *a_nommer; } WC_Collecte;

static void WC_collecter(GQuark cle, gpointer valeur, gpointer data)
{
    WC_Collecte *c = data;
    if (valeur != NULL && g_hash_table_lookup(c->ens, valeur) != NULL) {
        c->a_nommer = g_slist_prepend(c->a_nommer, valeur);
        c->a_nommer = g_slist_prepend(c->a_nommer, (gpointer) g_quark_to_string(cle));
    }
}

static void WC_nommer_depuis_glade(GtkWidget *fenetre)
{
    WC_Collecte c;
    GSList *l;
    c.ens = g_hash_table_new(g_direct_hash, g_direct_equal);
    c.a_nommer = NULL;
    WC_lister(fenetre, c.ens);
    g_datalist_foreach(&G_OBJECT(fenetre)->qdata, WC_collecter, &c);
    for (l = c.a_nommer; l != NULL && l->next != NULL; l = l->next->next) {
        const char *nom = l->data;
        GtkWidget *w = l->next->data;
        if (strcmp(gtk_widget_get_name(w), G_OBJECT_TYPE_NAME(w)) == 0) gtk_widget_set_name(w, nom);
    }
    g_slist_free(c.a_nommer);
    g_hash_table_destroy(c.ens);
}

/* 1er passage : mémorise le nom Glade de chaque widget (avant qu'on le remplace par le style) */
static void WC_memoriser(GtkWidget *w, gpointer d)
{
    if (g_object_get_data(G_OBJECT(w), "nom-glade") == NULL)
        g_object_set_data_full(G_OBJECT(w), "nom-glade", g_strdup(gtk_widget_get_name(w)), g_free);
    if (GTK_IS_CONTAINER(w)) gtk_container_forall(GTK_CONTAINER(w), WC_memoriser, NULL);
}

/* cherche sous w le 1er widget dont le rôle Glade est `role` */
static GtkWidget *WC_sous_role(GtkWidget *w, const char *role)
{
    GList *enfants, *l;
    GtkWidget *trouve = NULL;
    const WC_Role *r;
    if (!GTK_IS_CONTAINER(w)) return NULL;
    enfants = gtk_container_get_children(GTK_CONTAINER(w));
    for (l = enfants; l != NULL && trouve == NULL; l = l->next) {
        r = WC_role_de(g_object_get_data(G_OBJECT(l->data), "nom-glade") ? g_object_get_data(G_OBJECT(l->data), "nom-glade") : "");
        if (r != NULL && strcmp(r->role, role) == 0) trouve = l->data;
        else trouve = WC_sous_role(l->data, role);
    }
    g_list_free(enfants);
    return trouve;
}

/* 2e passage : applique le rôle */
static void WC_appliquer(GtkWidget *w, gpointer d)
{
    const char *nom = g_object_get_data(G_OBJECT(w), "nom-glade");
    const WC_Role *r = nom ? WC_role_de(nom) : NULL;
    GtkWidget *x;

    if (r != NULL && !GTK_IS_WINDOW(w)) {
        if (GTK_IS_LABEL(w)) {
            gchar *txt = g_strdup(gtk_label_get_text(GTK_LABEL(w)));
            gtk_widget_set_name(w, r->style);
            if (r->action == R_SUR) WC_espacer(w, txt, 1300);
            if (r->action == R_MARQUE) WC_espacer(w, txt, 2200);
            if (r->action == R_OR) WC_espacer(w, txt, 3000);
            g_free(txt);
        } else {
            gtk_widget_set_name(w, r->style);
            switch (r->action) {
            case R_FORME:
                WC_habiller(w);
                break;
            case R_CHAMP:
                WC_habiller(w);
                WC_champ_preparer(w);
                break;
            case R_COCHE:
                g_signal_connect(w, "expose-event", G_CALLBACK(WC_coche_expose), NULL);
                break;
            case R_JAUGE_OR:
                g_object_set_data(G_OBJECT(w), "or", GINT_TO_POINTER(1));
                /* fall through : même dessin, en doré */
            case R_JAUGE:
                g_signal_connect(w, "expose-event", G_CALLBACK(WC_jauge_expose), NULL);
                break;
            case R_NAV:
                g_object_set_data(G_OBJECT(w), "habille", GINT_TO_POINTER(1));
                g_object_set_data(G_OBJECT(w), "badge", WC_sous_role(w, "badge"));
                g_object_set_data(G_OBJECT(w), "decaler", WC_sous_role(w, "navtxt"));
                g_signal_connect(w, "expose-event", G_CALLBACK(WC_nav_expose), NULL);
                g_signal_connect(w, "state-changed", G_CALLBACK(WC_etat_change), NULL);
                WC_survolable(w);
                break;
            case R_SURVOL:
                WC_habiller(w);
                WC_survolable(w);
                break;
            case R_ONGLET:
                WC_survolable(w);
                break;
            case R_BASCULE:
                WC_habiller(w);
                WC_survolable(w);
                gtk_widget_set_tooltip_text(w, "Thème Jour / Nuit (Ctrl+T)");
                x = WC_sous_role(w, "val");
                if (x != NULL) {
                    gtk_label_set_text(GTK_LABEL(x), WC_texte_bascule());
                    bascules = g_slist_prepend(bascules, x);
                    g_signal_connect(x, "destroy", G_CALLBACK(WC_bascule_label_detruit), NULL);
                }
                break;
            case R_AVATAR:
                g_signal_connect(w, "expose-event", G_CALLBACK(WC_avatar_expose), NULL);
                break;
            case R_ALERTE_UI_THEME:
                g_signal_connect(w, "expose-event", G_CALLBACK(WC_alerte_expose), NULL);
                break;
            default:
                break;
            }
        }
    }
    if (GTK_IS_CONTAINER(w)) gtk_container_forall(GTK_CONTAINER(w), WC_appliquer, NULL);
}

void WC_ui_habiller(GtkWidget *fenetre)
{
    WC_nommer_depuis_glade(fenetre);
    WC_memoriser(fenetre, NULL);
    WC_appliquer(fenetre, NULL);
}

/* ======================================================= ancien WC_ui_anim.c */
/*
 * ui_anim.c — animations : titre, compteur, jauge, secousse, toast
 * Règle commune : on garde une référence (g_object_ref) sur le widget animé
 * pendant l'animation, pour qu'une fenêtre fermée en cours de route ne plante pas.
 */
#include <math.h>
#include <string.h>

static double WC_adoucir(double t) { return 1 - pow(1 - t, 3); }    /* démarre vite, finit en douceur */

/* --- titre qui apparaît --- */

typedef struct { GtkWidget *l; gchar *txt; int etape; guint id; } WC_Titre;

static void WC_titre_liberer(WC_Titre *t)
{
    g_object_set_data(G_OBJECT(t->l), "titre-anim", NULL);
    g_object_unref(t->l);
    g_free(t->txt);
    g_free(t);
}

static gboolean WC_titre_tick(gpointer data)
{
    WC_Titre *t = data;
    double k = WC_adoucir(++t->etape / 22.0), r1, g1, b1, r2, g2, b2;
    gchar *esc, *m;
    if (t->etape >= 22) {
        gtk_label_set_text(GTK_LABEL(t->l), t->txt);   /* texte final : couleur du gtkrc */
        WC_titre_liberer(t);
        return FALSE;
    }
    WC_ui_rgb(C_FOND, &r1, &g1, &b1);
    WC_ui_rgb(C_TITRE, &r2, &g2, &b2);
    esc = g_markup_escape_text(t->txt, -1);
    m = g_strdup_printf("<span foreground='#%02X%02X%02X' letter_spacing='%d'>%s</span>",
                        (int) ((r1 + (r2 - r1) * k) * 255), (int) ((g1 + (g2 - g1) * k) * 255),
                        (int) ((b1 + (b2 - b1) * k) * 255), (int) ((1 - k) * 5000), esc);
    gtk_label_set_markup(GTK_LABEL(t->l), m);
    g_free(m);
    g_free(esc);
    return TRUE;
}

void WC_anim_titre(GtkWidget *l, const char *txt)
{
    WC_Titre *ancien = g_object_get_data(G_OBJECT(l), "titre-anim"), *t;
    if (ancien) { g_source_remove(ancien->id); WC_titre_liberer(ancien); }
    t = g_new0(WC_Titre, 1);
    t->l = g_object_ref(l);
    t->txt = g_strdup(txt);
    t->id = g_timeout_add(16, WC_titre_tick, t);
    g_object_set_data(G_OBJECT(l), "titre-anim", t);
}

/* --- montant qui glisse (prix d'un devis) : repart de la valeur affichée --- */

typedef struct { GtkWidget *label; double affiche, de, a; int etape; guint id; } WC_Montant;

static gboolean WC_montant_tick(gpointer data)
{
    WC_Montant *m = data;
    char txt[48];
    m->affiche = m->de + (m->a - m->de) * WC_adoucir(++m->etape / 20.0);
    WC_ui_montant(m->affiche, txt, sizeof txt);
    gtk_label_set_text(GTK_LABEL(m->label), txt);
    if (m->etape >= 20) { m->id = 0; g_object_unref(m->label); return FALSE; }
    return TRUE;
}

void WC_anim_montant(GtkWidget *label, double cible)
{
    WC_Montant *m = g_object_get_data(G_OBJECT(label), "montant-anim");
    if (m == NULL) {                       /* 1re fois : l'état reste attaché au label */
        m = g_new0(WC_Montant, 1);
        m->label = label;
        g_object_set_data_full(G_OBJECT(label), "montant-anim", m, g_free);
    }
    if (m->id) { g_source_remove(m->id); g_object_unref(label); }
    m->de = m->affiche;
    m->a = cible;
    m->etape = 0;
    g_object_ref(label);
    m->id = g_timeout_add(16, WC_montant_tick, m);
}

/* --- compteur --- */

typedef struct { GtkWidget *label; int cible, etape; char suffixe[16]; } WC_Compteur;

static gboolean WC_compteur_tick(gpointer data)
{
    WC_Compteur *c = data;
    char nb[32], txt[64];
    WC_ui_milliers((int) lround(c->cible * WC_adoucir(++c->etape / 45.0)), nb, sizeof nb);
    g_snprintf(txt, sizeof txt, "%s%s", nb, c->suffixe);
    gtk_label_set_text(GTK_LABEL(c->label), txt);
    if (c->etape >= 45) { g_object_unref(c->label); g_free(c); return FALSE; }
    return TRUE;
}

void WC_anim_compteur(GtkWidget *label, int cible, const char *suffixe)
{
    WC_Compteur *c = g_new0(WC_Compteur, 1);
    c->label = g_object_ref(label);
    c->cible = cible;
    g_strlcpy(c->suffixe, suffixe, sizeof c->suffixe);
    g_timeout_add(16, WC_compteur_tick, c);
}

/* --- jauge qui se remplit (départs décalés : effet « cascade ») --- */

typedef struct { GtkWidget *pb; double cible; int etape, attente; } WC_Barre;

static gboolean WC_barre_tick(gpointer data)
{
    WC_Barre *b = data;
    if (b->attente > 0) { b->attente--; return TRUE; }
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(b->pb), b->cible * WC_adoucir(++b->etape / 45.0));
    gtk_widget_queue_draw(b->pb);
    if (b->etape >= 45) { g_object_unref(b->pb); g_free(b); return FALSE; }
    return TRUE;
}

void WC_anim_barre(GtkWidget *pb, double cible, int delai_ms)
{
    WC_Barre *b = g_new0(WC_Barre, 1);
    b->pb = g_object_ref(pb);
    b->cible = CLAMP(cible, 0.0, 1.0);
    b->attente = delai_ms / 16;
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(pb), 0.0);
    g_timeout_add(16, WC_barre_tick, b);
}

/* --- secousse de fenêtre --- */

typedef struct { GtkWidget *w; int x, y, etape; } WC_Secousse;

static gboolean WC_secousse_tick(gpointer data)
{
    static const int dx[] = {12, -12, 9, -9, 5, -5, 2, -2, 0};
    WC_Secousse *s = data;
    gtk_window_move(GTK_WINDOW(s->w), s->x + dx[s->etape], s->y);
    if (++s->etape >= (int) G_N_ELEMENTS(dx)) {
        g_object_set_data(G_OBJECT(s->w), "secousse", NULL);
        g_object_unref(s->w);
        g_free(s);
        return FALSE;
    }
    return TRUE;
}

void WC_anim_secouer(GtkWidget *fenetre)
{
    WC_Secousse *s;
    if (g_object_get_data(G_OBJECT(fenetre), "secousse")) return;
    s = g_new0(WC_Secousse, 1);
    s->w = g_object_ref(fenetre);
    gtk_window_get_position(GTK_WINDOW(fenetre), &s->x, &s->y);
    g_object_set_data(G_OBJECT(fenetre), "secousse", s);
    g_timeout_add(28, WC_secousse_tick, s);
}

/* --- toast --- */

static gboolean WC_toast_cacher(gpointer data)
{
    WC_Toast *t = data;
    t->id = 0;
    gtk_widget_hide(t->boite);
    return FALSE;
}

void WC_anim_toast(WC_Toast *t, gboolean ok, const char *txt)
{
    gchar *s = g_strdup_printf("%s   %s", ok ? "\xE2\x9C\x93" : "!", txt);
    if (t->id) g_source_remove(t->id);
    WC_ui_renommer(t->boite, ok ? "ca-toast-ok" : "ca-toast-err");
    gtk_label_set_text(GTK_LABEL(t->label), s);
    g_free(s);
    gtk_widget_show(t->boite);
    t->id = g_timeout_add(3600, WC_toast_cacher, t);
}

void WC_anim_toast_arreter(WC_Toast *t)
{
    if (t->id) g_source_remove(t->id);
    t->id = 0;
}

/* ======================================================= ancien WC_ui_shell.c */
/*
 * ui_shell.c — coquille commune : menu ☰ animé, sélection de page, raccourcis clavier
 */
#include <math.h>
#include <string.h>
#include <gdk/gdkkeysyms.h>

static GtkWidget *WC_w_(WC_Shell *s, const char *prefixe, const char *suffixe)
{
    gchar *nom = g_strdup_printf("%s_%s", prefixe, suffixe);
    GtkWidget *w = WC_ui_w(s->fenetre, nom);
    g_free(nom);
    return w;
}

WC_Shell *WC_shell_attacher(GtkWidget *fenetre, const char *P, const char *codes[], const char *soustitres[],
                      int n, const char *nom_affiche, const char *initiales)
{
    WC_Shell *s = g_new0(WC_Shell, 1);
    GtkWidget *avatar;
    int i;

    s->fenetre = fenetre;
    s->n = MIN(n, SHELL_MAX);
    s->largeur = SB_LARGE;
    s->sidebar = WC_w_(s, P, "sidebar_menu");
    s->pied = WC_w_(s, P, "sur_navigation");
    s->titre = WC_w_(s, P, "titre_page");
    s->sous_titre = WC_w_(s, P, "t2_soustitre");
    s->pages = WC_w_(s, P, "notebook_pages");
    s->toast.boite = WC_w_(s, P, "toast_message");
    s->toast.label = WC_w_(s, P, "toasttxt_message");
    for (i = 0; i < s->n; i++) {
        gchar *nav = g_strdup_printf("nav_%s", codes[i]), *txt = g_strdup_printf("navtxt_%s", codes[i]), *tip;
        s->items[i] = WC_w_(s, P, nav);
        s->noms[i] = WC_w_(s, P, txt);
        g_strlcpy(s->titres[i], gtk_label_get_text(GTK_LABEL(s->noms[i])), sizeof s->titres[i]);
        s->soustitres[i] = soustitres[i];
        g_object_set_data(G_OBJECT(s->items[i]), "index", GINT_TO_POINTER(i));
        tip = g_strdup_printf("%s (Ctrl+%d)", s->titres[i], i + 1);
        gtk_widget_set_tooltip_text(s->items[i], tip);
        g_free(tip);
        g_free(nav);
        g_free(txt);
    }
    gtk_widget_set_tooltip_text(WC_w_(s, P, "icone_burger"), "Replier / déplier le menu (Ctrl+B)");

    gtk_label_set_text(GTK_LABEL(WC_w_(s, P, "val_nom")), nom_affiche);
    g_strlcpy(s->initiales, initiales, sizeof s->initiales);
    avatar = WC_w_(s, P, "avatar_initiales");
    g_object_set_data(G_OBJECT(avatar), "initiales", s->initiales);
    g_object_set_data(G_OBJECT(fenetre), "shell", s);
    return s;
}

WC_Shell *WC_shell_de(GtkWidget *w)
{
    return g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(w)), "shell");
}

void WC_shell_selectionner(WC_Shell *s, int i, gboolean anime)
{
    if (i < 0 || i >= s->n) return;
    gtk_widget_set_state(s->items[s->WC_actif], GTK_STATE_NORMAL);
    s->WC_actif = i;
    gtk_widget_set_state(s->items[i], GTK_STATE_SELECTED);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(s->pages), i);
    if (anime) WC_anim_titre(s->titre, s->titres[i]);
    else gtk_label_set_text(GTK_LABEL(s->titre), s->titres[i]);
    gtk_label_set_text(GTK_LABEL(s->sous_titre), s->soustitres[i]);
    if (s->WC_montree) s->WC_montree(s, i);
}

void WC_shell_montrer(WC_Shell *s)
{
    gtk_widget_show(s->fenetre);
    s->WC_actif = 0;
    WC_shell_selectionner(s, 0, TRUE);
    gtk_window_set_focus(GTK_WINDOW(s->fenetre), NULL);     /* pas d'anneau de focus au démarrage */
}

/* --- menu ☰ : la largeur glisse de 248 à 76 px en 14 images --- */

static gboolean WC_menu_tick(gpointer data)
{
    WC_Shell *s = data;
    double t = 1 - pow(1 - ++s->etape / 14.0, 3);
    int i;
    s->largeur = s->a0 + (int) ((s->a1 - s->a0) * t);
    gtk_widget_set_size_request(s->sidebar, s->largeur, -1);
    if (s->etape >= 14) {
        s->anim = 0;
        if (!s->replie) {
            for (i = 0; i < s->n; i++) gtk_widget_show(s->noms[i]);
            gtk_widget_show(s->pied);
        }
        return FALSE;
    }
    return TRUE;
}

void WC_shell_menu_basculer(WC_Shell *s)
{
    int i;
    if (s->anim) g_source_remove(s->anim);
    s->replie = !s->replie;
    if (s->replie) {                      /* on cache les noms AVANT de rétrécir */
        for (i = 0; i < s->n; i++) gtk_widget_hide(s->noms[i]);
        gtk_widget_hide(s->pied);
    }
    s->a0 = s->largeur;
    s->a1 = s->replie ? SB_ETROIT : SB_LARGE;
    s->etape = 0;
    s->anim = g_timeout_add(16, WC_menu_tick, s);
}

gboolean WC_shell_touche(WC_Shell *s, GdkEventKey *e)
{
    if (s == NULL || !(e->state & GDK_CONTROL_MASK)) return FALSE;
    if (e->keyval == GDK_b || e->keyval == GDK_B) { WC_shell_menu_basculer(s); return TRUE; }
    if (e->keyval == GDK_t || e->keyval == GDK_T) { WC_theme_basculer(); return TRUE; }
    if (e->keyval >= GDK_1 && e->keyval < GDK_1 + (guint) s->n) {
        WC_shell_selectionner(s, (int) (e->keyval - GDK_1), TRUE);
        return TRUE;
    }
    return FALSE;
}

void WC_shell_liberer(WC_Shell *s)
{
    if (s == NULL) return;
    if (s->anim) g_source_remove(s->anim);
    WC_anim_toast_arreter(&s->toast);
    g_object_set_data(G_OBJECT(s->fenetre), "shell", NULL);
    g_free(s);
}

/* ======================================================= ancien WC_vue_shell.c */
/*
 * vue_shell.c — branche le design du kit (ui_theme / ui_anim / ui_shell) sur les fenetres libglade.
 * Les widgets gardent leur identifiant Glade : seul leur NOM de style change (alias),
 * donc glade_xml_get_widget() continue de fonctionner partout dans le code.
 */
#include <string.h>
#include <ctype.h>
#include <gdk/gdkkeysyms.h>

/* ---- quel style pour chaque bouton (role : btnp = principal, btn = normal, btnd = danger, btnf = discret) ---- */
static const struct { const char *id, *role; } BOUTONS[] = {
    {"WC_btn_rechercher", "btnp"}, {"WC_btn_ajouter", "btnp"}, {"WC_btn_modifier", "btn"}, {"WC_btn_supprimer", "btnd"},
    {"WC_btn_annuler", "btnd"}, {"WC_btn_effacer_filtre", "btnf"}, {"WC_btn_vider", "btnf"}, {"WC_btn_actualiser", "btnf"},
    {"WC_btn_client_rechercher_vol", "btnp"}, {"WC_btn_client_reserver", "btnp"}, {"WC_btn_client_calculer", "btn"},
    {"WC_btn_client_changer_siege", "btn"}, {"WC_btn_client_annuler", "btnd"}, {"WC_btn_client_actualiser", "btnf"},
    {"WC_btn_client_tous_vols", "btnf"},
};

/* ---- labels qui ne sont pas de simples legendes ---- */
static const struct { const char *id, *role; } TEXTES[] = {
    {"WC_label_filtres", "stitre"}, {"WC_label_formulaire", "stitre"}, {"WC_label_info", "t2"}, {"WC_label_prix", "acc"},
    {"WC_label_titre", "t3"}, {"WC_label_section_vols", "stitre"}, {"WC_label_section_res", "stitre"},
    {"WC_label_client_info_vols", "t2"}, {"WC_label_client_info", "t2"}, {"WC_label_client_prix", "acc"},
    {"WC_label_client_bienvenue", "t2"},
};

static const char *WC_role_bouton(const char *id)
{
    size_t i;
    for (i = 0; i < G_N_ELEMENTS(BOUTONS); i++)
        if (strcmp(BOUTONS[i].id, id) == 0) return BOUTONS[i].role;
    return "btn";
}

static const char *WC_role_texte(const char *id)
{
    size_t i;
    for (i = 0; i < G_N_ELEMENTS(TEXTES); i++)
        if (strcmp(TEXTES[i].id, id) == 0) return TEXTES[i].role;
    return NULL;
}

static void WC_alias_auto(GtkWidget *w, gpointer prefixe)
{
    const char *nom_complet = gtk_widget_get_name(w);
    const char *id = g_str_has_prefix(nom_complet, "WC_") ? nom_complet + 3 : nom_complet;   /* sans les initiales */
    const char *role = NULL;
    gchar *nouveau;

    if (g_str_has_prefix(id, "lbl_")) role = "sur";
    else if (g_str_has_prefix(id, "check_")) role = "coche";
    else if (g_str_has_prefix(id, "tree_")) role = "table";
    else if (g_str_has_prefix(id, "btn_")) role = WC_role_bouton(nom_complet);
    else if (g_str_has_prefix(id, "label_")) role = WC_role_texte(nom_complet);

    if (role != NULL) {
        nouveau = g_strdup_printf("%s_%s_%s", (const char *) prefixe, role, id);
        gtk_widget_set_name(w, nouveau);
        g_free(nouveau);
    }
    if (GTK_IS_TREE_VIEW(w)) WC_ui_entetes(GTK_TREE_VIEW(w));
    if (GTK_IS_CONTAINER(w)) gtk_container_foreach(GTK_CONTAINER(w), WC_alias_auto, prefixe);
}

/* ---- evenements ---- */
static gboolean WC_sur_nav(GtkWidget *w, GdkEventButton *e, gpointer d)
{
    WC_Shell *s = WC_shell_de(w);
    if (s != NULL) WC_shell_selectionner(s, GPOINTER_TO_INT(g_object_get_data(G_OBJECT(w), "index")), TRUE);
    return TRUE;
}

static gboolean WC_sur_burger(GtkWidget *w, GdkEventButton *e, gpointer d)
{
    WC_Shell *s = WC_shell_de(w);
    if (s != NULL) WC_shell_menu_basculer(s);
    return TRUE;
}

static gboolean WC_sur_bascule(GtkWidget *w, GdkEventButton *e, gpointer d)
{
    WC_theme_basculer();
    return TRUE;
}

static gboolean WC_sur_touche(GtkWidget *w, GdkEventKey *e, gpointer d)
{
    return WC_shell_touche(WC_shell_de(w), e);
}

static void WC_vue_shell_sur_fermer(GtkButton *b, gpointer fenetre)
{
    gtk_widget_destroy(GTK_WIDGET(fenetre));
}

static void WC_sur_destruction(GtkWidget *w, gpointer d)
{
    WC_shell_liberer(WC_shell_de(w));
}

static WC_Shell *WC_installer(GtkWidget *fen, const char *P, const char *codes[], const char *sous[], int n,
                        const char *nom, const char *initiales)
{
    WC_Shell *s;
    gchar *x;
    int i;

    gtk_container_foreach(GTK_CONTAINER(fen), WC_alias_auto, (gpointer) P);
    WC_ui_habiller(fen);
    s = WC_shell_attacher(fen, P, codes, sous, n, nom, initiales);

    for (i = 0; i < n; i++) g_signal_connect(s->items[i], "button-press-event", G_CALLBACK(WC_sur_nav), NULL);
    x = g_strdup_printf("%s_icone_burger", P);
    g_signal_connect(WC_ui_w(fen, x), "button-press-event", G_CALLBACK(WC_sur_burger), NULL);
    g_free(x);
    x = g_strdup_printf("%s_bascule_theme", P);
    g_signal_connect(WC_ui_w(fen, x), "button-press-event", G_CALLBACK(WC_sur_bascule), NULL);
    g_free(x);
    x = g_strdup_printf("%s_btnf_deconnexion", P);
    g_signal_connect(WC_ui_w(fen, x), "clicked", G_CALLBACK(WC_vue_shell_sur_fermer), fen);
    g_free(x);
    g_signal_connect(fen, "key-press-event", G_CALLBACK(WC_sur_touche), NULL);
    g_signal_connect(fen, "destroy", G_CALLBACK(WC_sur_destruction), NULL);

    gtk_widget_show_all(fen);                 /* montre aussi les combos ajoutes par le code C */
    gtk_widget_hide(s->toast.boite);
    if (strcmp(P, "WC_adm") == 0) {              /* ancien titre : remplace par celui de l'en-tete */
        x = g_strdup_printf("%s_t3_label_titre", P);
        gtk_widget_hide(WC_ui_w(fen, x));
        g_free(x);
    }
    WC_shell_montrer(s);
    return s;
}

WC_Shell *WC_design_admin(GtkWidget *fen, const char *login)
{
    static const char *codes[] = {"re", "ia", "tb", "rp", "jo"};
    static const char *sous[] = {"Réservations, prix, services et remboursements",
                                 "Risque d'annulation, alertes, prévisions et assistant",
                                 "Indicateurs et graphiques de l'activité",
                                 "Surréservation, prix conseillé, liste d'attente et capacités",
                                 "Qui a changé quoi, et retour en arrière"};
    return WC_installer(fen, "WC_adm", codes, sous, 5, login, "AD");
}

WC_Shell *WC_design_client(GtkWidget *fen, const char *bienvenue)
{
    static const char *codes[] = {"rv", "mr", "as", "pa"};
    static const char *sous[] = {"Choisissez un vol, une classe et vos services",
                                 "Votre siège, l'annulation et le remboursement",
                                 "Demandez avec vos mots, l'assistant remplit pour vous",
                                 "Calendrier des prix, alertes et listes d'attente"};
    char nom[40], ini[4] = "P";
    const char *p = bienvenue ? bienvenue : "";
    size_t n = 0, k = 0;
    gboolean debut = TRUE;

    if (g_str_has_prefix(p, "Bienvenue")) p += strlen("Bienvenue");
    while (*p == ' ' || *p == ',' || *p == ':' || *p == '!') p++;
    while (*p && *p != '(' && *p != '\n' && *p != '!' && n < sizeof nom - 1) nom[n++] = *p++;
    while (n > 0 && (nom[n - 1] == ' ' || nom[n - 1] == ',' || nom[n - 1] == '-')) n--;
    nom[n] = '\0';
    if (n == 0) g_strlcpy(nom, "Passager", sizeof nom);
    for (n = 0; nom[n] && k < 2; n++) {
        if (isalpha((unsigned char) nom[n]) && debut) { ini[k++] = (char) toupper((unsigned char) nom[n]); debut = FALSE; }
        else if (nom[n] == ' ') debut = TRUE;
    }
    if (k > 0) ini[k] = '\0';
    return WC_installer(fen, "WC_esp", codes, sous, 4, nom, ini);
}

void WC_design_toast(GtkWidget *fen, gboolean ok, const char *WC_texte)
{
    WC_Shell *s = WC_shell_de(fen);
    if (s != NULL) WC_anim_toast(&s->toast, ok, WC_texte);
}

/* ======================================================= ancien WC_vue_ia.c */
/*
 * vue_ia.c — relie les fenetres GTK aux modeles d'IA ecrits en Python.
 *   L'application lance   <python> ia/service_ia.py <commande> ... --sortie <fichier temporaire>
 *   en arriere-plan, puis lit le fichier quand le programme Python se termine.
 *   Python utilise : variable CA_PYTHON, sinon ~/venv_ia/bin/python, sinon python3.
 */
#include <stdlib.h>
#include <string.h>
#include <glib/gstdio.h>
#include <gdk/gdkkeysyms.h>

/* ------------------------------------------------------------------ lancer le service Python */

typedef void (*WC_IaRappel)(GtkWidget *fen, gchar **lignes, gpointer d);
typedef struct { GtkWidget *fen; gchar *fichier; WC_IaRappel WC_rappel; gpointer d; } WC_IaTache;

static const char *WC_python_ia(void)
{
    static gchar *p = NULL;
    if (p == NULL) {
        const char *e = g_getenv("CA_PYTHON");
        if (e != NULL && *e) p = g_strdup(e);
        else {
            p = g_build_filename(g_get_home_dir(), "venv_ia", "bin", "python", NULL);
            if (!g_file_test(p, G_FILE_TEST_IS_EXECUTABLE)) { g_free(p); p = g_strdup("python3"); }
        }
    }
    return p;
}

static void WC_tache_finie(GPid pid, gint statut, gpointer data)
{
    WC_IaTache *t = data;
    gchar *WC_texte = NULL, **lignes;
    g_spawn_close_pid(pid);
    if (!g_file_get_contents(t->fichier, &WC_texte, NULL, NULL) || WC_texte[0] == '\0') {
        g_free(WC_texte);
        WC_texte = g_strdup("erreur\tle service IA n'a rien renvoyé (voir le terminal)");
    }
    lignes = g_strsplit(WC_texte, "\n", -1);
    if (!g_object_get_data(G_OBJECT(t->fen), "ia-fermee")) t->WC_rappel(t->fen, lignes, t->d);
    g_strfreev(lignes);
    g_free(WC_texte);
    g_unlink(t->fichier);
    g_free(t->fichier);
    g_object_unref(t->fen);
    g_free(t);
}

static gboolean WC_ia_lancer(GtkWidget *fen, const char *const *args, WC_IaRappel WC_rappel, gpointer d)
{
    gchar *argv[16], *fichier = NULL;
    GError *err = NULL;
    GPid pid;
    WC_IaTache *t;
    gint fd, n = 0, i;

    fd = g_file_open_tmp("carthage_ia_XXXXXX.txt", &fichier, &err);
    if (fd < 0) { WC_design_toast(fen, FALSE, err->message); g_error_free(err); return FALSE; }
    g_close(fd, NULL);
    argv[n++] = (gchar *) WC_python_ia();
    argv[n++] = (gchar *) "ia/service_ia.py";
    for (i = 0; args[i] != NULL && n < 12; i++) argv[n++] = (gchar *) args[i];
    argv[n++] = (gchar *) "--sortie";
    argv[n++] = fichier;
    argv[n] = NULL;
    if (!g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL, &pid, &err)) {
        gchar *m = g_strdup_printf("Python introuvable : %s", err->message);
        WC_design_toast(fen, FALSE, m);
        g_free(m); g_error_free(err); g_unlink(fichier); g_free(fichier);
        return FALSE;
    }
    t = g_new0(WC_IaTache, 1);
    t->fen = g_object_ref(fen); t->fichier = fichier; t->WC_rappel = WC_rappel; t->d = d;
    g_child_watch_add(pid, WC_tache_finie, t);
    return TRUE;
}

/* valeur de « cle<TAB>valeur » dans la reponse, ou NULL */
static const char *WC_champ(gchar **lignes, const char *cle)
{
    size_t n = strlen(cle);
    int i;
    for (i = 0; lignes[i] != NULL; i++)
        if (strncmp(lignes[i], cle, n) == 0 && lignes[i][n] == '\t') return lignes[i] + n + 1;
    return NULL;
}

static gboolean WC_erreur_service(GtkWidget *fen, gchar **lignes, GtkWidget *label)
{
    const char *e = WC_champ(lignes, "erreur");
    if (e == NULL) return FALSE;
    gchar *m = g_strdup_printf("Erreur IA : %s", e);
    if (label) gtk_label_set_text(GTK_LABEL(label), m);
    WC_design_toast(fen, FALSE, m);
    g_free(m);
    return TRUE;
}

/* ------------------------------------------------------------------ petits outils GTK */

static GtkWidget *WC_W(GtkWidget *fen, const char *nom) { return WC_ui_w(fen, nom); }

/* minuscules sans accents : « Économique » -> « economique » */
static gchar *WC_plier(const char *s)
{
    gchar *n = g_utf8_normalize(s ? s : "", -1, G_NORMALIZE_NFD), *b = g_utf8_casefold(n, -1), *o = g_malloc(strlen(b) + 1);
    int i, j = 0;
    for (i = 0; b[i]; i++) if ((unsigned char) b[i] < 128) o[j++] = b[i];
    o[j] = '\0';
    g_free(n); g_free(b);
    return o;
}

static GtkWidget *WC_combo_dans(GtkWidget *w)
{
    GList *fils, *l;
    GtkWidget *r = NULL;
    if (w == NULL) return NULL;
    if (GTK_IS_COMBO_BOX(w)) return w;
    if (!GTK_IS_CONTAINER(w)) return NULL;
    fils = gtk_container_get_children(GTK_CONTAINER(w));
    for (l = fils; l != NULL && r == NULL; l = l->next) r = WC_combo_dans(l->data);
    g_list_free(fils);
    return r;
}

/* choisit dans la liste deroulante la premiere ligne qui commence par un des motifs (separes par |) ; motifs NULL = 1re ligne */
static gboolean WC_combo_choisir(GtkWidget *zone, const char *motifs)
{
    GtkWidget *cb = WC_combo_dans(zone);
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar **liste;
    int i, k;
    if (cb == NULL) return FALSE;
    if (motifs == NULL) { gtk_combo_box_set_active(GTK_COMBO_BOX(cb), 0); return TRUE; }
    m = gtk_combo_box_get_model(GTK_COMBO_BOX(cb));
    if (m == NULL || gtk_tree_model_get_column_type(m, 0) != G_TYPE_STRING) return FALSE;
    liste = g_strsplit(motifs, "|", -1);
    for (k = 0; liste[k] != NULL; k++) {
        gboolean ok = gtk_tree_model_get_iter_first(m, &it);
        for (i = 0; ok; i++, ok = gtk_tree_model_iter_next(m, &it)) {
            gchar *txt = NULL, *p;
            gtk_tree_model_get(m, &it, 0, &txt, -1);
            p = WC_plier(txt);
            if (g_str_has_prefix(p, liste[k])) {
                gtk_combo_box_set_active(GTK_COMBO_BOX(cb), i);
                g_free(p); g_free(txt); g_strfreev(liste);
                return TRUE;
            }
            g_free(p); g_free(txt);
        }
    }
    g_strfreev(liste);
    return FALSE;
}

static gchar *WC_combo_texte(GtkWidget *zone)
{
    GtkWidget *cb = WC_combo_dans(zone);
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *txt = NULL;
    if (cb == NULL || !gtk_combo_box_get_active_iter(GTK_COMBO_BOX(cb), &it)) return g_strdup("");
    m = gtk_combo_box_get_model(GTK_COMBO_BOX(cb));
    if (gtk_tree_model_get_column_type(m, 0) == G_TYPE_STRING) gtk_tree_model_get(m, &it, 0, &txt, -1);
    return txt ? txt : g_strdup("");
}

static void WC_vue_ia_ecrire(GtkWidget *fen, const char *nom, const char *WC_texte)
{
    GtkWidget *e = WC_W(fen, nom);
    if (e != NULL && GTK_IS_ENTRY(e)) gtk_entry_set_text(GTK_ENTRY(e), WC_texte ? WC_texte : "");
}

static void WC_cocher(GtkWidget *fen, const char *nom, const char *oui_non)
{
    GtkWidget *c = WC_W(fen, nom);
    if (c != NULL && oui_non != NULL) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(c), strcmp(oui_non, "oui") == 0);
}

static void WC_vue_ia_cliquer(GtkWidget *fen, const char *nom)
{
    GtkWidget *b = WC_W(fen, nom);
    if (b != NULL) gtk_button_clicked(GTK_BUTTON(b));
}

static void WC_page(GtkWidget *fen, int i)
{
    WC_Shell *s = WC_shell_de(fen);
    if (s != NULL) WC_shell_selectionner(s, i, TRUE);
}

/* numero de la 1re colonne d'une ligne (entier, ou texte qui contient un nombre) */
static int WC_id_ligne(GtkTreeModel *m, GtkTreeIter *it)
{
    GValue v = {0};
    int r = -1;
    gtk_tree_model_get_value(m, it, 0, &v);
    if (G_VALUE_HOLDS_INT(&v)) r = g_value_get_int(&v);
    else if (G_VALUE_HOLDS_UINT(&v)) r = (int) g_value_get_uint(&v);
    else if (G_VALUE_HOLDS_LONG(&v)) r = (int) g_value_get_long(&v);
    else if (G_VALUE_HOLDS_DOUBLE(&v)) r = (int) g_value_get_double(&v);
    else if (G_VALUE_HOLDS_STRING(&v) && g_value_get_string(&v) != NULL) {
        const char *p = g_value_get_string(&v);
        while (*p && !g_ascii_isdigit(*p)) p++;
        if (*p) r = atoi(p);
    }
    g_value_unset(&v);
    return r;
}

/* selectionne (comme un clic) la ligne dont la 1re colonne vaut id ; renvoie FALSE si absente */
static gboolean WC_selectionner_id(GtkWidget *tv, int id)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gboolean ok;
    if (tv == NULL || (m = gtk_tree_view_get_model(GTK_TREE_VIEW(tv))) == NULL) return FALSE;
    for (ok = gtk_tree_model_get_iter_first(m, &it); ok; ok = gtk_tree_model_iter_next(m, &it))
        if (WC_id_ligne(m, &it) == id) {
            GtkTreePath *p = gtk_tree_model_get_path(m, &it);
            gtk_tree_view_set_cursor(GTK_TREE_VIEW(tv), p, NULL, FALSE);
            gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(tv), p, NULL, TRUE, 0.4, 0);
            gtk_tree_path_free(p);
            return TRUE;
        }
    return FALSE;
}

static const char *WC_classe_motifs(const char *c)
{
    if (c == NULL) return NULL;
    if (strcmp(c, "Affaires") == 0) return "aff|bus";
    if (strcmp(c, "Premiere") == 0) return "prem|1";
    return "eco";
}

/* ------------------------------------------------------------------ zone de question + autocompletion (mini-LLM) */

typedef struct { GtkWidget *fen; char P[4]; guint minuterie; int numero; gchar *completion; int idPassager; } WC_Assistant;

static void WC_suggestion_recue(GtkWidget *fen, gchar **lignes, gpointer d)
{
    WC_Assistant *a = g_object_get_data(G_OBJECT(fen), "ia-assistant");
    GString *txt = g_string_new("");
    const char *c;
    gchar *nom;
    int i;
    if (a == NULL || GPOINTER_TO_INT(d) != a->numero) { g_string_free(txt, TRUE); return; }   /* reponse perimee */
    for (i = 0; lignes[i] != NULL; i++)
        if (g_str_has_prefix(lignes[i], "mot\t")) {
            gchar **m = g_strsplit(lignes[i], "\t", 3);
            if (m[1] && m[2]) g_string_append_printf(txt, "%s%s (%s %%)", txt->len ? "  ·  " : "Mot suivant probable : ", m[1], m[2]);
            g_strfreev(m);
        }
    g_free(a->completion);
    a->completion = NULL;
    if ((c = WC_champ(lignes, "completion")) != NULL) {
        const char *crochet = strchr(c, '[');
        a->completion = crochet ? g_strndup(c, crochet - c) : g_strdup(c);
        g_strchomp(a->completion);
        g_string_append_printf(txt, "\nTab ↹  « %s… »", a->completion);
    }
    nom = g_strdup_printf("%s_t3_ia_suggestion", a->P);
    gtk_label_set_text(GTK_LABEL(WC_W(fen, nom)), txt->str);
    g_free(nom);
    g_string_free(txt, TRUE);
}

static gboolean WC_demander_suggestion(gpointer data)
{
    WC_Assistant *a = data;
    gchar *nom = g_strdup_printf("%s_entree_ia", a->P);
    const char *WC_texte = gtk_entry_get_text(GTK_ENTRY(WC_W(a->fen, nom)));
    g_free(nom);
    a->minuterie = 0;
    if (strlen(WC_texte) >= 2) {
        const char *args[] = {"suggerer", WC_texte, NULL};
        WC_ia_lancer(a->fen, args, WC_suggestion_recue, GINT_TO_POINTER(++a->numero));
    }
    return FALSE;
}

static void WC_question_modifiee(GtkEditable *e, gpointer data)
{
    WC_Assistant *a = data;
    if (a->minuterie) g_source_remove(a->minuterie);
    a->minuterie = g_timeout_add(450, WC_demander_suggestion, a);          /* on attend que l'utilisateur fasse une pause */
}

static gboolean WC_touche_question(GtkWidget *w, GdkEventKey *ev, gpointer data)
{
    WC_Assistant *a = data;
    if (ev->keyval == GDK_Tab && a->completion != NULL && strcmp(a->completion, gtk_entry_get_text(GTK_ENTRY(w))) != 0) {
        gchar *t = g_strconcat(a->completion, " ", NULL);
        gtk_entry_set_text(GTK_ENTRY(w), t);
        gtk_editable_set_position(GTK_EDITABLE(w), -1);
        g_free(t);
        return TRUE;
    }
    return FALSE;
}

static void WC_repondre(GtkWidget *fen, const char *P, const char *WC_texte)
{
    gchar *nom = g_strdup_printf("%s_val_ia_reponse", P);
    gtk_label_set_text(GTK_LABEL(WC_W(fen, nom)), WC_texte);
    g_free(nom);
}

/* ------------------------------------------------------------------ ADMIN : analyse */

enum { R_ID, R_PASSAGER, R_VOL, R_CLASSE, R_PRIX, R_STATUT, R_RISQUE, R_ALERTE_VUE_IA, R_COUL_RISQUE, R_COUL_ALERTE, R_TRI, R_N };
enum { V_ID, V_TRAJET, V_DATE, V_CONF, V_PREV_TXT, V_PREV, V_N };

static void WC_colonnes_admin(GtkWidget *fen)
{
    GtkTreeView *tr = GTK_TREE_VIEW(WC_W(fen, "WC_adm_table_ia_res")), *tv = GTK_TREE_VIEW(WC_W(fen, "WC_adm_table_ia_vols"));
    GtkCellRenderer *barre;
    GtkTreeViewColumn *c;
    if (g_object_get_data(G_OBJECT(tr), "colonnes")) return;
    g_object_set_data(G_OBJECT(tr), "colonnes", GINT_TO_POINTER(1));
    WC_ui_colonne(tr, "ID", R_ID, -1, 0, FALSE);
    WC_ui_colonne(tr, "Passager", R_PASSAGER, -1, 0, FALSE);
    WC_ui_colonne(tr, "Vol", R_VOL, -1, 0, FALSE);
    WC_ui_colonne(tr, "Classe", R_CLASSE, -1, 0, FALSE);
    WC_ui_colonne(tr, "Prix", R_PRIX, -1, 1, FALSE);
    WC_ui_colonne(tr, "Statut", R_STATUT, -1, 0, FALSE);
    WC_ui_colonne(tr, "Risque d'annulation", R_RISQUE, R_COUL_RISQUE, 0.5, TRUE);
    WC_ui_colonne(tr, "Alerte", R_ALERTE_VUE_IA, R_COUL_ALERTE, 0, TRUE);
    WC_ui_colonne(tv, "Vol", V_ID, -1, 0, FALSE);
    WC_ui_colonne(tv, "Trajet", V_TRAJET, -1, 0, FALSE);
    WC_ui_colonne(tv, "Départ", V_DATE, -1, 0, FALSE);
    WC_ui_colonne(tv, "Confirmées", V_CONF, -1, 0.5, FALSE);
    barre = gtk_cell_renderer_progress_new();
    c = gtk_tree_view_column_new_with_attributes("Remplissage prévu", barre, "value", V_PREV, "text", V_PREV_TXT, NULL);
    gtk_tree_view_column_set_min_width(c, 220);
    gtk_tree_view_append_column(tv, c);
    WC_ui_entetes(tv);
}

static void WC_analyse_recue(GtkWidget *fen, gchar **lignes, gpointer d)
{
    GtkListStore *sr = gtk_list_store_new(R_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    GtkListStore *sv = gtk_list_store_new(V_N, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    GtkWidget *etat = WC_W(fen, "WC_adm_t2_ia_etat");
    const char *s;
    int i;

    WC_ui_bouton_actif(WC_W(fen, "WC_adm_btnp_ia_analyser"), TRUE);
    if (WC_erreur_service(fen, lignes, etat)) { g_object_unref(sr); g_object_unref(sv); return; }
    WC_colonnes_admin(fen);
    for (i = 0; lignes[i] != NULL; i++) {
        gchar **c = g_strsplit(lignes[i], "\t", 0);
        GtkTreeIter it;
        if (c[0] && strcmp(c[0], "R") == 0 && g_strv_length(c) >= 9) {
            int r = strcmp(c[7], "-") == 0 ? -1 : atoi(c[7]);
            char prix[40], risque[16];
            WC_ui_montant(g_ascii_strtod(c[5], NULL), prix, sizeof prix);
            if (r < 0) g_strlcpy(risque, "—", sizeof risque); else g_snprintf(risque, sizeof risque, "%d %%", r);
            gtk_list_store_append(sr, &it);
            gtk_list_store_set(sr, &it, R_ID, c[1], R_PASSAGER, c[2], R_VOL, c[3], R_CLASSE, c[4], R_PRIX, prix, R_STATUT, c[6],
                               R_RISQUE, risque,
                               R_COUL_RISQUE, WC_theme_couleur(r >= 50 ? C_ERREUR : (r >= 30 ? C_OR : (r >= 0 ? C_SUCCES : C_TEXTE3))),
                               R_ALERTE_VUE_IA, c[8][0] ? c[8] : "", R_COUL_ALERTE, WC_theme_couleur(C_ERREUR),
                               R_TRI, c[8][0] ? 1000 + r : r, -1);
        } else if (c[0] && strcmp(c[0], "V") == 0 && g_strv_length(c) >= 6) {
            char conf[24], prev[16];
            int p = atoi(c[5]);
            g_snprintf(conf, sizeof conf, "%s / 120", c[4]);
            g_snprintf(prev, sizeof prev, "%d %%%s", p, p >= 85 ? "  complet ?" : "");
            gtk_list_store_append(sv, &it);
            gtk_list_store_set(sv, &it, V_ID, c[1], V_TRAJET, c[2], V_DATE, c[3], V_CONF, conf, V_PREV_TXT, prev, V_PREV, p, -1);
        }
        g_strfreev(c);
    }
    gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(sr), R_TRI, GTK_SORT_DESCENDING);
    gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(sv), V_PREV, GTK_SORT_DESCENDING);
    gtk_tree_view_set_model(GTK_TREE_VIEW(WC_W(fen, "WC_adm_table_ia_res")), GTK_TREE_MODEL(sr));
    gtk_tree_view_set_model(GTK_TREE_VIEW(WC_W(fen, "WC_adm_table_ia_vols")), GTK_TREE_MODEL(sv));
    g_object_unref(sr);
    g_object_unref(sv);
    WC_anim_compteur(WC_W(fen, "WC_adm_chiffre_ia_res"), (s = WC_champ(lignes, "S\treservations")) ? atoi(s) : 0, "");
    WC_anim_compteur(WC_W(fen, "WC_adm_chiffre_ia_risque"), (s = WC_champ(lignes, "S\trisque_moyen")) ? atoi(s) : 0, " %");
    WC_anim_compteur(WC_W(fen, "WC_adm_chiffre_ia_alertes"), (s = WC_champ(lignes, "S\talertes")) ? atoi(s) : 0, "");
    WC_anim_compteur(WC_W(fen, "WC_adm_chiffre_ia_pleins"), (s = WC_champ(lignes, "S\tvols_pleins")) ? atoi(s) : 0, "");
    gtk_label_set_text(GTK_LABEL(etat), "Analyse terminée : modèles gradient boosting (annulation, remplissage) et "
                                        "Isolation Forest + règles métier (alertes).");
    WC_design_toast(fen, TRUE, "Analyse IA terminée");
}

static void WC_sur_analyser(GtkButton *b, gpointer fen)
{
    const char *args[] = {"admin", NULL};
    gtk_label_set_text(GTK_LABEL(WC_W(fen, "WC_adm_t2_ia_etat")), "Analyse en cours… (quelques secondes)");
    if (WC_ia_lancer(fen, args, WC_analyse_recue, NULL)) WC_ui_bouton_actif(GTK_WIDGET(b), FALSE);
}

/* ------------------------------------------------------------------ ADMIN : assistant -> filtres */

static void WC_reponse_admin(GtkWidget *fen, gchar **lignes, gpointer d)
{
    const char *in = WC_champ(lignes, "intention"), *v;
    static const char *filtres[] = {"WC_filtre_id", "WC_filtre_passager", "WC_filtre_vol", "WC_filtre_nom", "WC_filtre_prix_min", "WC_filtre_prix_max",
                                    "WC_filtre_ville_dep", "WC_filtre_ville_arr", "WC_filtre_date", NULL};
    GString *resume = g_string_new("");
    int i;
    if (WC_erreur_service(fen, lignes, NULL) || in == NULL) { g_string_free(resume, TRUE); return; }
    if (strcmp(in, "filtrer_admin") == 0 || strcmp(in, "rechercher_vol") == 0 || strcmp(in, "mes_reservations") == 0) {
        for (i = 0; filtres[i] != NULL; i++) WC_vue_ia_ecrire(fen, filtres[i], "");
        WC_combo_choisir(WC_W(fen, "WC_zone_filtre_statut"), NULL);
        WC_combo_choisir(WC_W(fen, "WC_zone_filtre_classe"), NULL);
        WC_combo_choisir(WC_W(fen, "WC_zone_filtre_escales"), NULL);
        if ((v = WC_champ(lignes, "passager"))) { WC_vue_ia_ecrire(fen, "WC_filtre_passager", v); g_string_append_printf(resume, " passager %s,", v); }
        if ((v = WC_champ(lignes, "vol"))) { WC_vue_ia_ecrire(fen, "WC_filtre_vol", v); g_string_append_printf(resume, " vol %s,", v); }
        if ((v = WC_champ(lignes, "prix_min"))) { WC_vue_ia_ecrire(fen, "WC_filtre_prix_min", v); g_string_append_printf(resume, " prix ≥ %s DT,", v); }
        if ((v = WC_champ(lignes, "prix_max"))) { WC_vue_ia_ecrire(fen, "WC_filtre_prix_max", v); g_string_append_printf(resume, " prix ≤ %s DT,", v); }
        if ((v = WC_champ(lignes, "depart"))) { WC_vue_ia_ecrire(fen, "WC_filtre_ville_dep", v); g_string_append_printf(resume, " départ %s,", v); }
        if ((v = WC_champ(lignes, "arrivee"))) { WC_vue_ia_ecrire(fen, "WC_filtre_ville_arr", v); g_string_append_printf(resume, " arrivée %s,", v); }
        if ((v = WC_champ(lignes, "date"))) { WC_vue_ia_ecrire(fen, "WC_filtre_date", v); g_string_append_printf(resume, " date %s,", v); }
        if ((v = WC_champ(lignes, "statut"))) {
            WC_combo_choisir(WC_W(fen, "WC_zone_filtre_statut"), strcmp(v, "ANNULEE") == 0 ? "annul" : "confirm");
            g_string_append_printf(resume, " statut %s,", v);
        }
        if ((v = WC_champ(lignes, "classe"))) {
            WC_combo_choisir(WC_W(fen, "WC_zone_filtre_classe"), WC_classe_motifs(v));
            g_string_append_printf(resume, " classe %s,", v);
        }
        if (resume->len) g_string_truncate(resume, resume->len - 1);
        g_string_prepend(resume, "Filtre appliqué :");
        if (resume->len == strlen("Filtre appliqué :")) g_string_append(resume, " aucun critère reconnu, toutes les réservations");
        WC_vue_ia_cliquer(fen, "WC_adm_btnp_btn_rechercher");
        WC_page(fen, 0);
        WC_design_toast(fen, TRUE, resume->str);
    } else if (strcmp(in, "aide") == 0) {
        g_string_assign(resume, "Je transforme une phrase en filtre. Essayez : « réservations confirmées du vol 2001 en affaires », "
                                "« annulées de plus de 800 dt », « réservations du passager 1002 ».");
    } else {
        g_string_assign(resume, "Je n'ai pas compris une demande de filtrage. Exemple : « réservations annulées du passager 1001 ».");
    }
    WC_repondre(fen, "WC_adm", resume->str);
    g_string_free(resume, TRUE);
}

/* ------------------------------------------------------------------ PASSAGER : assistant -> formulaires */

static void WC_reponse_client(GtkWidget *fen, gchar **lignes, gpointer d)
{
    const char *in = WC_champ(lignes, "intention"), *v;
    GString *r = g_string_new("");
    if (WC_erreur_service(fen, lignes, NULL) || in == NULL) { g_string_free(r, TRUE); return; }

    if (strcmp(in, "rechercher_vol") == 0) {
        WC_vue_ia_ecrire(fen, "WC_rech_depart", WC_champ(lignes, "depart"));
        WC_vue_ia_ecrire(fen, "WC_rech_arrivee", WC_champ(lignes, "arrivee"));
        WC_vue_ia_ecrire(fen, "WC_rech_date", WC_champ(lignes, "date"));
        v = WC_champ(lignes, "escales");
        if (v == NULL) WC_combo_choisir(WC_W(fen, "WC_zone_rech_escales"), NULL);
        else if (strcmp(v, "0") == 0) WC_combo_choisir(WC_W(fen, "WC_zone_rech_escales"), "direct|sans|0");
        else WC_combo_choisir(WC_W(fen, "WC_zone_rech_escales"), strcmp(v, "1") == 0 ? "1|avec|une" : "2|avec");
        if ((v = WC_champ(lignes, "classe"))) WC_combo_choisir(WC_W(fen, "WC_zone_client_classe"), WC_classe_motifs(v));
        WC_cocher(fen, "WC_esp_coche_check_client_repas", WC_champ(lignes, "repas"));
        WC_cocher(fen, "WC_esp_coche_check_client_pmr", WC_champ(lignes, "pmr"));
        if ((v = WC_champ(lignes, "bagages")) && WC_W(fen, "WC_spin_client_bagage"))
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(WC_W(fen, "WC_spin_client_bagage")), atoi(v));
        WC_vue_ia_cliquer(fen, "WC_esp_btnp_btn_client_rechercher_vol");
        WC_page(fen, 0);
        g_string_printf(r, "Recherche lancée : %s → %s%s%s. Vos options sont pré-remplies, choisissez un vol puis « Réserver ce vol ».",
                        WC_champ(lignes, "depart") ? WC_champ(lignes, "depart") : "toutes villes",
                        WC_champ(lignes, "arrivee") ? WC_champ(lignes, "arrivee") : "toutes destinations",
                        WC_champ(lignes, "date") ? ", le " : "", WC_champ(lignes, "date") ? WC_champ(lignes, "date") : "");
        WC_design_toast(fen, TRUE, "Recherche remplie par l'assistant");
    } else if (strcmp(in, "annuler") == 0) {
        WC_page(fen, 1);
        if ((v = WC_champ(lignes, "reservation")) && WC_selectionner_id(WC_W(fen, "WC_esp_table_tree_mes_reservations"), atoi(v)))
            g_string_printf(r, "Réservation %s sélectionnée. Pour confirmer, cliquez sur « Annuler la réservation » "
                               "(le remboursement dépend du délai avant le vol).", v);
        else
            g_string_printf(r, "Je n'ai pas trouvé la réservation %s dans vos réservations. Sélectionnez-la dans le tableau.", v ? v : "");
    } else if (strcmp(in, "changer_siege") == 0) {
        WC_page(fen, 1);
        WC_vue_ia_ecrire(fen, "WC_entry_client_nouveau_siege", WC_champ(lignes, "siege"));
        g_string_printf(r, "Nouveau siège %s saisi. Sélectionnez la réservation concernée puis « Changer de siège ».",
                        WC_champ(lignes, "siege") ? WC_champ(lignes, "siege") : "?");
    } else if (strcmp(in, "mes_reservations") == 0) {
        WC_page(fen, 1);
        WC_vue_ia_cliquer(fen, "WC_esp_btnf_btn_client_actualiser");
        g_string_assign(r, "Voici vos réservations.");
    } else if (strcmp(in, "calculer_prix") == 0) {
        WC_vue_ia_cliquer(fen, "WC_esp_btnf_btn_client_tous_vols");
        WC_page(fen, 0);
        if ((v = WC_champ(lignes, "classe"))) WC_combo_choisir(WC_W(fen, "WC_zone_client_classe"), WC_classe_motifs(v));
        WC_cocher(fen, "WC_esp_coche_check_client_repas", WC_champ(lignes, "repas"));
        if ((v = WC_champ(lignes, "bagages")) && WC_W(fen, "WC_spin_client_bagage"))
            gtk_spin_button_set_value(GTK_SPIN_BUTTON(WC_W(fen, "WC_spin_client_bagage")), atoi(v));
        if ((v = WC_champ(lignes, "vol")) && WC_selectionner_id(WC_W(fen, "WC_esp_table_tree_vols"), atoi(v))) {
            WC_vue_ia_cliquer(fen, "WC_esp_btn_btn_client_calculer");
            g_string_printf(r, "Vol %s sélectionné, le prix est calculé dans « Vos options ».", v);
        } else
            g_string_printf(r, "Je n'ai pas trouvé le vol %s dans la liste. Sélectionnez-le puis « Détail du prix ».", v ? v : "");
    } else if (strcmp(in, "aide") == 0) {
        g_string_assign(r, "Je peux : chercher un vol (« vol de tunis vers rome vendredi en affaires »), afficher vos réservations, "
                           "préparer une annulation (« annule la réservation 12 »), un changement de siège (« siège 14C ») "
                           "ou un calcul de prix (« prix du vol 2001 avec 2 bagages »).");
    } else {
        g_string_assign(r, "Je suis l'assistant de réservation : je ne réponds qu'aux demandes sur les vols et vos réservations. "
                           "Tapez « aide » pour voir des exemples.");
    }
    if (WC_champ(lignes, "confiance")) g_string_append_printf(r, "   [intention : %s, confiance %s %%]", in, WC_champ(lignes, "confiance"));
    WC_repondre(fen, "WC_esp", r->str);
    g_string_free(r, TRUE);
}

static void WC_sur_demander(GtkWidget *w, gpointer data)
{
    WC_Assistant *a = data;
    gchar *nom = g_strdup_printf("%s_entree_ia", a->P);
    const char *WC_texte = gtk_entry_get_text(GTK_ENTRY(WC_W(a->fen, nom)));
    g_free(nom);
    if (WC_texte[0] == '\0') return;
    {
        const char *args[] = {"comprendre", WC_texte, NULL};
        WC_repondre(a->fen, a->P, "Je réfléchis…");
        WC_ia_lancer(a->fen, args, strcmp(a->P, "WC_adm") == 0 ? WC_reponse_admin : WC_reponse_client, NULL);
    }
}

/* ------------------------------------------------------------------ PASSAGER : conseil d'options (idee 3) */

static void WC_conseil_recu(GtkWidget *fen, gchar **lignes, gpointer d)
{
    GtkWidget *l = WC_W(fen, "WC_esp_t2_ia_conseil");
    const char *rp = WC_champ(lignes, "repas"), *bg = WC_champ(lignes, "bagage");
    gchar *t;
    if (WC_erreur_service(fen, lignes, l) || rp == NULL || bg == NULL) return;
    t = g_strdup_printf("Conseil IA :  repas %s (%s %% des voyageurs comme vous le prennent)   ·   bagage supplémentaire %s (%s %%)",
                        atoi(rp) >= 55 ? "conseillé" : "facultatif", rp, atoi(bg) >= 55 ? "probable" : "peu probable", bg);
    gtk_label_set_text(GTK_LABEL(l), t);
    g_free(t);
}

static void WC_sur_conseil(GtkButton *b, gpointer data)
{
    WC_Assistant *a = data;
    GtkWidget *tv = WC_W(a->fen, "WC_esp_table_tree_vols");
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *classe, *pl, vol[16], pass[16];
    const char *c;
    if (tv == NULL || !gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tv)), &m, &it)) {
        WC_design_toast(a->fen, FALSE, "Choisissez d'abord un vol dans la liste");
        return;
    }
    classe = WC_combo_texte(WC_W(a->fen, "WC_zone_client_classe"));
    pl = WC_plier(classe);
    c = g_str_has_prefix(pl, "aff") ? "Affaires" : (g_str_has_prefix(pl, "prem") ? "Premiere" : "Economique");
    g_snprintf(vol, sizeof vol, "%d", WC_id_ligne(m, &it));
    g_snprintf(pass, sizeof pass, "%d", a->idPassager);
    {
        const char *args[] = {"options", pass, vol, c, NULL};
        gtk_label_set_text(GTK_LABEL(WC_W(a->fen, "WC_esp_t2_ia_conseil")), "Conseil IA : calcul en cours…");
        WC_ia_lancer(a->fen, args, WC_conseil_recu, NULL);
    }
    g_free(classe);
    g_free(pl);
}

/* ------------------------------------------------------------------ branchement */

static void WC_sur_fermeture(GtkWidget *fen, gpointer data)
{
    WC_Assistant *a = data;
    g_object_set_data(G_OBJECT(fen), "ia-fermee", GINT_TO_POINTER(1));
    if (a->minuterie) g_source_remove(a->minuterie);
    g_free(a->completion);
    g_free(a);
}

static WC_Assistant *WC_brancher_assistant(GtkWidget *fen, const char *P, int idPassager)
{
    WC_Assistant *a = g_new0(WC_Assistant, 1);
    gchar *nom;
    GtkWidget *e;
    a->fen = fen;
    a->idPassager = idPassager;
    g_strlcpy(a->P, P, sizeof a->P);
    g_object_set_data(G_OBJECT(fen), "ia-assistant", a);
    nom = g_strdup_printf("%s_entree_ia", P);
    e = WC_W(fen, nom);
    g_free(nom);
    if (e != NULL) {
        g_signal_connect(e, "changed", G_CALLBACK(WC_question_modifiee), a);
        g_signal_connect(e, "key-press-event", G_CALLBACK(WC_touche_question), a);
        g_signal_connect(e, "activate", G_CALLBACK(WC_sur_demander), a);              /* touche Entree */
        WC_ui_indice(e, strcmp(P, "WC_adm") == 0 ? "ex. : réservations annulées du passager 1001" : "ex. : vol de tunis vers paris demain");
    }
    nom = g_strdup_printf("%s_btnp_ia_demander", P);
    if (WC_W(fen, nom)) g_signal_connect(WC_W(fen, nom), "clicked", G_CALLBACK(WC_sur_demander), a);
    g_free(nom);
    g_signal_connect(fen, "destroy", G_CALLBACK(WC_sur_fermeture), a);
    return a;
}

void WC_ia_brancher_admin(GtkWidget *fen)
{
    WC_brancher_assistant(fen, "WC_adm", 0);
    if (WC_W(fen, "WC_adm_btnp_ia_analyser")) g_signal_connect(WC_W(fen, "WC_adm_btnp_ia_analyser"), "clicked", G_CALLBACK(WC_sur_analyser), fen);
}

void WC_ia_brancher_client(GtkWidget *fen, int idPassager)
{
    WC_Assistant *a = WC_brancher_assistant(fen, "WC_esp", idPassager);
    if (WC_W(fen, "WC_esp_btn_ia_conseil")) g_signal_connect(WC_W(fen, "WC_esp_btn_ia_conseil"), "clicked", G_CALLBACK(WC_sur_conseil), a);
}

/* ======================================================= ancien WC_metier_plus.c */
/*
 * metier_plus.c — voir metier_plus.h. C99 + POSIX, sans GTK.
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIGNE 512

/* ------------------------------------------------------------------ fichiers */

const char *WC_mp_dossier(void)
{
    const char *d = getenv("CA_DONNEES");
    return (d != NULL && d[0] != '\0') ? d : "data";
}

void WC_mp_chemin(char *out, size_t taille, const char *fichier)
{
    snprintf(out, taille, "%s/%s", WC_mp_dossier(), fichier);
}

static void WC_metier_plus_copier(char *dst, size_t taille, const char *src)
{
    snprintf(dst, taille, "%s", src ? src : "");
}

/* decoupe « a;b;c » en champs (modifie la ligne) ; renvoie le nombre de champs */
static int WC_decouper(char *ligne, char **champs, int max)
{
    int n = 0;
    char *p = ligne, *q;
    ligne[strcspn(ligne, "\r\n")] = '\0';
    while (n < max) {
        champs[n++] = p;
        q = strchr(p, ';');
        if (q == NULL) break;
        *q = '\0';
        p = q + 1;
    }
    return n;
}

/* lit un fichier ligne par ligne et appelle « lire_ligne » pour chaque ligne ; tableau agrandi au besoin */
static int WC_lire_tableau(const char *WC_chemin, void **t, size_t taille_elem, int (*lire_ligne)(char **, int, void *))
{
    FILE *f = fopen(WC_chemin, "r");
    char ligne[LIGNE], *champs[16];
    int n = 0, cap = 64;
    char *tab;
    *t = NULL;
    if (f == NULL) return 0;
    tab = malloc((size_t) cap * taille_elem);
    if (tab == NULL) { fclose(f); return 0; }
    while (fgets(ligne, sizeof ligne, f) != NULL) {
        int nc = WC_decouper(ligne, champs, 16);
        if (n == cap) {
            char *t2 = realloc(tab, (size_t) cap * 2 * taille_elem);
            if (t2 == NULL) break;
            tab = t2; cap *= 2;
        }
        memset(tab + (size_t) n * taille_elem, 0, taille_elem);
        if (lire_ligne(champs, nc, tab + (size_t) n * taille_elem)) n++;
    }
    fclose(f);
    *t = tab;
    return n;
}

static int WC_ligne_vol(char **c, int n, void *e)
{
    WC_MpVol *v = e;
    if (n < 7 || atoi(c[0]) <= 0) return 0;
    v->id = atoi(c[0]);
    WC_metier_plus_copier(v->depart, sizeof v->depart, c[1]);
    WC_metier_plus_copier(v->arrivee, sizeof v->arrivee, c[2]);
    WC_metier_plus_copier(v->date_depart, sizeof v->date_depart, c[3]);
    WC_metier_plus_copier(v->date_arrivee, sizeof v->date_arrivee, c[4]);
    v->prix = strtod(c[5], NULL);
    v->escales = atoi(c[6]);
    return 1;
}

static int WC_ligne_resa(char **c, int n, void *e)
{
    WC_MpResa *r = e;
    if (n < 11 || atoi(c[0]) <= 0) return 0;
    r->id = atoi(c[0]); r->id_passager = atoi(c[1]); r->id_vol = atoi(c[2]);
    WC_metier_plus_copier(r->classe, sizeof r->classe, c[3]);
    WC_metier_plus_copier(r->siege, sizeof r->siege, c[4]);
    r->repas = atoi(c[5]); r->pmr = atoi(c[6]); r->bagages = atoi(c[7]);
    r->prix = strtod(c[8], NULL);
    WC_metier_plus_copier(r->statut, sizeof r->statut, c[9]);
    WC_metier_plus_copier(r->date, sizeof r->date, c[10]);
    return 1;
}

static int WC_ligne_passager(char **c, int n, void *e)
{
    WC_MpPassager *p = e;
    if (n < 3 || atoi(c[0]) <= 0) return 0;
    p->id = atoi(c[0]);
    WC_metier_plus_copier(p->nom, sizeof p->nom, c[1]);
    WC_metier_plus_copier(p->prenom, sizeof p->prenom, c[2]);
    WC_metier_plus_copier(p->email, sizeof p->email, n > 3 ? c[3] : "");
    return 1;
}

static int WC_ligne_attente(char **c, int n, void *e)
{
    WC_MpAttente *a = e;
    if (n < 4 || atoi(c[0]) <= 0) return 0;
    a->id_passager = atoi(c[0]); a->id_vol = atoi(c[1]);
    WC_metier_plus_copier(a->date, sizeof a->date, c[2]);
    WC_metier_plus_copier(a->statut, sizeof a->statut, c[3]);
    return 1;
}

static int WC_ligne_alerte(char **c, int n, void *e)
{
    WC_MpAlerte *a = e;
    if (n < 4 || atoi(c[0]) <= 0) return 0;
    a->id_passager = atoi(c[0]); a->id_vol = atoi(c[1]);
    a->prix_initial = strtod(c[2], NULL);
    WC_metier_plus_copier(a->date, sizeof a->date, c[3]);
    return 1;
}

int WC_mp_lire_vols(WC_MpVol **t)
{
    char ch[256];
    WC_mp_chemin(ch, sizeof ch, "vols.txt");
    return WC_lire_tableau(ch, (void **) t, sizeof(WC_MpVol), WC_ligne_vol);
}

int WC_mp_lire_resas_fichier(const char *WC_chemin, WC_MpResa **t)
{
    return WC_lire_tableau(WC_chemin, (void **) t, sizeof(WC_MpResa), WC_ligne_resa);
}

int WC_mp_lire_resas(WC_MpResa **t)
{
    char ch[256];
    WC_mp_chemin(ch, sizeof ch, "reservations.txt");
    return WC_mp_lire_resas_fichier(ch, t);
}

int WC_mp_lire_passagers(WC_MpPassager **t)
{
    char ch[256];
    WC_mp_chemin(ch, sizeof ch, "passagers_reservations.txt");
    return WC_lire_tableau(ch, (void **) t, sizeof(WC_MpPassager), WC_ligne_passager);
}

const WC_MpVol *WC_mp_vol(const WC_MpVol *t, int n, int id)
{
    int i;
    for (i = 0; i < n; i++) if (t[i].id == id) return &t[i];
    return NULL;
}

const WC_MpResa *WC_mp_resa(const WC_MpResa *t, int n, int id)
{
    int i;
    for (i = 0; i < n; i++) if (t[i].id == id) return &t[i];
    return NULL;
}

const WC_MpPassager *WC_mp_passager(const WC_MpPassager *t, int n, int id)
{
    int i;
    for (i = 0; i < n; i++) if (t[i].id == id) return &t[i];
    return NULL;
}

/* ------------------------------------------------------------------ dates */

time_t WC_mp_temps(const char *date)
{
    struct tm t;
    int a, mo, j, h = 0, mi = 0;
    if (date == NULL || sscanf(date, "%d-%d-%d %d:%d", &a, &mo, &j, &h, &mi) < 3) return (time_t) -1;
    memset(&t, 0, sizeof t);
    t.tm_year = a - 1900; t.tm_mon = mo - 1; t.tm_mday = j; t.tm_hour = h; t.tm_min = mi; t.tm_isdst = -1;
    return mktime(&t);
}

double WC_mp_jours_avant(const char *date_depart, time_t maintenant)
{
    time_t d = WC_mp_temps(date_depart);
    if (d == (time_t) -1) return 0.0;
    return difftime(d, maintenant) / 86400.0;
}

void WC_mp_maintenant(char *out, size_t taille)
{
    time_t t = time(NULL);
    strftime(out, taille, "%Y-%m-%d %H:%M", localtime(&t));
}

/* ------------------------------------------------------------------ places */

int WC_mp_capacite(int id_vol)
{
    char ch[256], ligne[LIGNE], *c[4];
    FILE *f;
    int cap = 120;
    WC_mp_chemin(ch, sizeof ch, "capacites.txt");
    if ((f = fopen(ch, "r")) == NULL) return cap;
    while (fgets(ligne, sizeof ligne, f) != NULL)
        if (WC_decouper(ligne, c, 4) >= 2 && atoi(c[0]) == id_vol && atoi(c[1]) > 0) cap = atoi(c[1]);
    fclose(f);
    return cap;
}

int WC_mp_confirmees(const WC_MpResa *r, int n, int id_vol)
{
    int i, k = 0;
    for (i = 0; i < n; i++) if (r[i].id_vol == id_vol && strcmp(r[i].statut, "ANNULEE") != 0) k++;
    return k;
}

static int WC_meme_siege(const char *a, const char *b)
{
    while (*a && *b) { if (toupper((unsigned char) *a) != toupper((unsigned char) *b)) return 0; a++; b++; }
    return *a == *b;
}

int WC_mp_siege_occupe(const WC_MpResa *r, int n, int id_vol, const char *siege, int ignorer_id)
{
    int i;
    for (i = 0; i < n; i++)
        if (r[i].id_vol == id_vol && r[i].id != ignorer_id && strcmp(r[i].statut, "ANNULEE") != 0 && WC_meme_siege(r[i].siege, siege))
            return r[i].id;
    return 0;
}

const char *WC_mp_classe_rangee(int rangee)
{
    if (rangee <= 3) return "Premiere";
    if (rangee <= 8) return "Affaires";
    return "Economique";
}

/* ------------------------------------------------------------------ prix conseille */

double WC_mp_prix_conseille(double prix_base, double remplissage, double jours_avant)
{
    double f = 1.0;
    if (prix_base <= 0) return 0.0;
    if (jours_avant < 0) return prix_base;                         /* vol parti : on ne conseille rien */
    if (remplissage > 0.6) f += 0.6 * (remplissage - 0.6);         /* forte demande : jusqu'a +24 % */
    else if (remplissage < 0.3) f -= 0.3 * (0.3 - remplissage);    /* vol peu rempli : jusqu'a -9 % */
    if (jours_avant < 3) f += 0.15;
    else if (jours_avant < 7) f += 0.10;
    else if (jours_avant < 21) f += 0.04;
    else if (jours_avant > 60) f -= 0.05;                          /* reservation tres anticipee */
    if (f < 0.85) f = 0.85;
    if (f > 1.40) f = 1.40;
    return floor(prix_base * f / 5.0 + 0.5) * 5.0;                 /* arrondi a 5 DT */
}

/* ------------------------------------------------------------------ surreservation */

/* probabilite que plus de « capacite » passagers se presentent ; p_vient[i] = 1 - p_annul */
static double WC_debordement(const double *p_vient, int n, int WC_capacite)
{
    double *dp = calloc((size_t) n + 2, sizeof(double)), reste = 0.0;
    int i, k;
    if (dp == NULL) return 1.0;
    dp[0] = 1.0;                                                   /* loi de Poisson-binomiale par programmation dynamique */
    for (i = 0; i < n; i++)
        for (k = i + 1; k >= 0; k--)
            dp[k] = dp[k] * (1.0 - p_vient[i]) + (k > 0 ? dp[k - 1] * p_vient[i] : 0.0);
    for (k = WC_capacite + 1; k <= n; k++) reste += dp[k];
    free(dp);
    return reste;
}

int WC_mp_surreservation(const double *p_annul, int n, int WC_capacite, double risque_max, double *p_debordement)
{
    double moyenne = 0.2, *pv, risque = 0.0, risque_ok = 0.0;
    int i, total, meilleur = 0, max_total;
    if (WC_capacite <= 0) return 0;
    if (n > 0) {
        moyenne = 0.0;
        for (i = 0; i < n; i++) moyenne += p_annul[i];
        moyenne /= n;
    }
    max_total = WC_capacite + WC_capacite / 3 + 1;
    if (n > max_total) max_total = n;
    pv = malloc(sizeof(double) * (size_t) max_total);
    if (pv == NULL) return 0;
    /* les billets deja vendus gardent leur propre risque ; les billets encore a vendre ont le risque moyen */
    for (i = 0; i < max_total; i++) pv[i] = 1.0 - (i < n ? p_annul[i] : moyenne);
    for (total = WC_capacite; total <= max_total; total++) {
        risque = WC_debordement(pv, total, WC_capacite);
        if (risque > risque_max) break;
        meilleur = total - WC_capacite;
        risque_ok = risque;
    }
    free(pv);
    if (p_debordement) *p_debordement = risque_ok;
    return meilleur;
}

/* ------------------------------------------------------------------ journal d'audit */

static int WC_cmp_id(const void *a, const void *b)
{
    const WC_MpResa *x = *(const WC_MpResa *const *) a, *y = *(const WC_MpResa *const *) b;
    return (x->id > y->id) - (x->id < y->id);
}

static void WC_ajouter_diff(char *d, size_t t, const char *nom, const char *a, const char *b)
{
    size_t l = strlen(d);
    if (strcmp(a, b) != 0) snprintf(d + l, t - l, "%s%s %s -> %s", l ? ", " : "", nom, a, b);
}

int WC_mp_audit_comparer(const WC_MpResa *avant, int na, const WC_MpResa *apres, int nb, WC_MpAuditRappel WC_rappel, void *d)
{
    const WC_MpResa **A = malloc(sizeof(*A) * (size_t) (na + 1)), **B = malloc(sizeof(*B) * (size_t) (nb + 1));
    int i = 0, j = 0, k, changements = 0;
    char det[400], x[40], y[40];
    if (A == NULL || B == NULL) { free(A); free(B); return 0; }
    for (k = 0; k < na; k++) A[k] = &avant[k];
    for (k = 0; k < nb; k++) B[k] = &apres[k];
    qsort(A, (size_t) na, sizeof(*A), WC_cmp_id);
    qsort(B, (size_t) nb, sizeof(*B), WC_cmp_id);
    while (i < na || j < nb) {
        if (j >= nb || (i < na && A[i]->id < B[j]->id)) {
            snprintf(det, sizeof det, "passager %d, vol %d, siege %s, %.2f DT", A[i]->id_passager, A[i]->id_vol, A[i]->siege, A[i]->prix);
            WC_rappel("SUPPRESSION", A[i]->id, det, d); changements++; i++;
        } else if (i >= na || B[j]->id < A[i]->id) {
            snprintf(det, sizeof det, "passager %d, vol %d, %s, siege %s, %.2f DT, %s", B[j]->id_passager, B[j]->id_vol,
                     B[j]->classe, B[j]->siege, B[j]->prix, B[j]->statut);
            WC_rappel("AJOUT", B[j]->id, det, d); changements++; j++;
        } else {
            const WC_MpResa *a = A[i], *b = B[j];
            det[0] = '\0';
            snprintf(x, sizeof x, "%d", a->id_passager); snprintf(y, sizeof y, "%d", b->id_passager); WC_ajouter_diff(det, sizeof det, "passager", x, y);
            snprintf(x, sizeof x, "%d", a->id_vol); snprintf(y, sizeof y, "%d", b->id_vol); WC_ajouter_diff(det, sizeof det, "vol", x, y);
            WC_ajouter_diff(det, sizeof det, "classe", a->classe, b->classe);
            WC_ajouter_diff(det, sizeof det, "siege", a->siege, b->siege);
            snprintf(x, sizeof x, "%d", a->repas); snprintf(y, sizeof y, "%d", b->repas); WC_ajouter_diff(det, sizeof det, "repas", x, y);
            snprintf(x, sizeof x, "%d", a->pmr); snprintf(y, sizeof y, "%d", b->pmr); WC_ajouter_diff(det, sizeof det, "pmr", x, y);
            snprintf(x, sizeof x, "%d", a->bagages); snprintf(y, sizeof y, "%d", b->bagages); WC_ajouter_diff(det, sizeof det, "bagages", x, y);
            snprintf(x, sizeof x, "%.2f", a->prix); snprintf(y, sizeof y, "%.2f", b->prix); WC_ajouter_diff(det, sizeof det, "prix", x, y);
            WC_ajouter_diff(det, sizeof det, "statut", a->statut, b->statut);
            if (det[0] != '\0') {
                int annul = strcmp(b->statut, "ANNULEE") == 0 && strcmp(a->statut, "ANNULEE") != 0;
                WC_rappel(annul ? "ANNULATION" : "MODIFICATION", b->id, det, d);
                changements++;
            }
            i++; j++;
        }
    }
    free(A); free(B);
    return changements;
}

/* ------------------------------------------------------------------ liste d'attente */

int WC_mp_attente_lire(WC_MpAttente **t)
{
    char ch[256];
    WC_mp_chemin(ch, sizeof ch, "liste_attente.txt");
    return WC_lire_tableau(ch, (void **) t, sizeof(WC_MpAttente), WC_ligne_attente);
}

int WC_mp_attente_ecrire(const WC_MpAttente *t, int n)
{
    char ch[256];
    FILE *f;
    int i;
    WC_mp_chemin(ch, sizeof ch, "liste_attente.txt");
    if ((f = fopen(ch, "w")) == NULL) return -1;
    for (i = 0; i < n; i++) fprintf(f, "%d;%d;%s;%s\n", t[i].id_passager, t[i].id_vol, t[i].date, t[i].statut);
    fclose(f);
    return 0;
}

static int WC_actif(const WC_MpAttente *a) { return strcmp(a->statut, "EN_ATTENTE") == 0 || strcmp(a->statut, "PROPOSE") == 0; }

int WC_mp_attente_ajouter(int id_passager, int id_vol)
{
    WC_MpAttente *t = NULL;
    int n = WC_mp_attente_lire(&t), i;
    char ch[256];
    FILE *f;
    for (i = 0; i < n; i++)
        if (t[i].id_passager == id_passager && t[i].id_vol == id_vol && WC_actif(&t[i])) { free(t); return 0; }
    free(t);
    WC_mp_chemin(ch, sizeof ch, "liste_attente.txt");
    if ((f = fopen(ch, "a")) == NULL) return -1;
    WC_mp_maintenant(ch, sizeof ch);
    fprintf(f, "%d;%d;%s;EN_ATTENTE\n", id_passager, id_vol, ch);
    fclose(f);
    return 1;
}

int WC_mp_attente_position(int id_passager, int id_vol)
{
    WC_MpAttente *t = NULL;
    int n = WC_mp_attente_lire(&t), i, pos = 0;
    for (i = 0; i < n; i++) {
        if (t[i].id_vol != id_vol || !WC_actif(&t[i])) continue;
        pos++;
        if (t[i].id_passager == id_passager) { free(t); return pos; }
    }
    free(t);
    return 0;
}

int WC_mp_attente_proposer(int id_vol)
{
    WC_MpAttente *t = NULL;
    int n = WC_mp_attente_lire(&t), i, qui = 0;
    for (i = 0; i < n; i++)
        if (t[i].id_vol == id_vol && strcmp(t[i].statut, "EN_ATTENTE") == 0) {
            WC_metier_plus_copier(t[i].statut, sizeof t[i].statut, "PROPOSE");
            qui = t[i].id_passager;
            break;
        }
    if (qui) WC_mp_attente_ecrire(t, n);
    free(t);
    return qui;
}

int WC_mp_attente_changer(int id_passager, int id_vol, const char *statut)
{
    WC_MpAttente *t = NULL;
    int n = WC_mp_attente_lire(&t), i, ok = 0;
    for (i = 0; i < n; i++)
        if (t[i].id_passager == id_passager && t[i].id_vol == id_vol && WC_actif(&t[i])) {
            WC_metier_plus_copier(t[i].statut, sizeof t[i].statut, statut);
            ok = 1;
        }
    if (ok) WC_mp_attente_ecrire(t, n);
    free(t);
    return ok;
}

/* ------------------------------------------------------------------ alertes de prix */

int WC_mp_alertes_lire(WC_MpAlerte **t)
{
    char ch[256];
    WC_mp_chemin(ch, sizeof ch, "alertes_prix.txt");
    return WC_lire_tableau(ch, (void **) t, sizeof(WC_MpAlerte), WC_ligne_alerte);
}

int WC_mp_alerte_ajouter(int id_passager, int id_vol, double prix_initial)
{
    WC_MpAlerte *t = NULL;
    int n = WC_mp_alertes_lire(&t), i;
    char ch[256], date[20];
    FILE *f;
    for (i = 0; i < n; i++)
        if (t[i].id_passager == id_passager && t[i].id_vol == id_vol) { free(t); return 0; }
    free(t);
    WC_mp_chemin(ch, sizeof ch, "alertes_prix.txt");
    if ((f = fopen(ch, "a")) == NULL) return -1;
    WC_mp_maintenant(date, sizeof date);
    fprintf(f, "%d;%d;%.2f;%s\n", id_passager, id_vol, prix_initial, date);
    fclose(f);
    return 1;
}

int WC_mp_alerte_retirer(int id_passager, int id_vol)
{
    WC_MpAlerte *t = NULL;
    int n = WC_mp_alertes_lire(&t), i, ok = 0;
    char ch[256];
    FILE *f;
    WC_mp_chemin(ch, sizeof ch, "alertes_prix.txt");
    if ((f = fopen(ch, "w")) == NULL) { free(t); return -1; }
    for (i = 0; i < n; i++) {
        if (t[i].id_passager == id_passager && t[i].id_vol == id_vol) { ok = 1; continue; }
        fprintf(f, "%d;%d;%.2f;%s\n", t[i].id_passager, t[i].id_vol, t[i].prix_initial, t[i].date);
    }
    fclose(f);
    free(t);
    return ok;
}

/* ------------------------------------------------------------------ calendrier */

static int WC_meme_ville(const char *filtre, const char *ville)
{
    const char *a = filtre, *b = ville;
    if (filtre == NULL || filtre[0] == '\0') return 1;
    while (*a && *b) { if (tolower((unsigned char) *a) != tolower((unsigned char) *b)) return 0; a++; b++; }
    return *a == '\0' && *b == '\0';
}

double WC_mp_prix_min_jour(const WC_MpVol *v, int n, const char *depart, const char *arrivee, int annee, int mois, int jour)
{
    char jourtxt[16];
    double m = -1.0;
    int i;
    snprintf(jourtxt, sizeof jourtxt, "%04d-%02d-%02d", annee, mois, jour);
    for (i = 0; i < n; i++)
        if (strncmp(v[i].date_depart, jourtxt, 10) == 0 && WC_meme_ville(depart, v[i].depart) && WC_meme_ville(arrivee, v[i].arrivee))
            if (m < 0 || v[i].prix < m) m = v[i].prix;
    return m;
}
#undef LIGNE

/* ======================================================= ancien WC_plus_commun.c */
/*
 * plus_commun.c — voir plus_commun.h
 */
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <glib/gstdio.h>

/* ------------------------------------------------------------------ Python */

typedef struct { GtkWidget *fen; gchar *fichier; WC_PyRappel WC_rappel; gpointer d; } WC_PyTache;

static const char *WC_python(void)
{
    static gchar *p = NULL;
    if (p == NULL) {
        const char *e = g_getenv("CA_PYTHON");
        if (e != NULL && *e) p = g_strdup(e);
        else {
            p = g_build_filename(g_get_home_dir(), "venv_ia", "bin", "python", NULL);
            if (!g_file_test(p, G_FILE_TEST_IS_EXECUTABLE)) { g_free(p); p = g_strdup("python3"); }
        }
    }
    return p;
}

static void WC_py_fini(GPid pid, gint statut, gpointer data)
{
    WC_PyTache *t = data;
    gchar *WC_texte = NULL, **lignes;
    g_spawn_close_pid(pid);
    if (!g_file_get_contents(t->fichier, &WC_texte, NULL, NULL) || WC_texte[0] == '\0') {
        g_free(WC_texte);
        WC_texte = g_strdup("erreur\tle service IA n'a rien renvoyé (voir le terminal)");
    }
    lignes = g_strsplit(WC_texte, "\n", -1);
    if (!g_object_get_data(G_OBJECT(t->fen), "p-fermee")) t->WC_rappel(t->fen, lignes, t->d);
    g_strfreev(lignes);
    g_free(WC_texte);
    g_unlink(t->fichier);
    g_free(t->fichier);
    g_object_unref(t->fen);
    g_free(t);
}

static void WC_marquer_fermee(GtkWidget *fen, gpointer d) { g_object_set_data(G_OBJECT(fen), "p-fermee", GINT_TO_POINTER(1)); }

gboolean WC_py_lancer(GtkWidget *fen, const char *const *args, WC_PyRappel WC_rappel, gpointer d)
{
    gchar *argv[16], *fichier = NULL;
    GError *err = NULL;
    GPid pid;
    WC_PyTache *t;
    gint fd, n = 0, i;
    if (!g_object_get_data(G_OBJECT(fen), "p-surveillee")) {
        g_object_set_data(G_OBJECT(fen), "p-surveillee", GINT_TO_POINTER(1));
        g_signal_connect(fen, "destroy", G_CALLBACK(WC_marquer_fermee), NULL);
    }
    fd = g_file_open_tmp("carthage_plus_XXXXXX.txt", &fichier, &err);
    if (fd < 0) { WC_p_toast(fen, FALSE, err->message); g_error_free(err); return FALSE; }
    g_close(fd, NULL);
    argv[n++] = (gchar *) WC_python();
    argv[n++] = (gchar *) "ia/service_ia.py";
    for (i = 0; args[i] != NULL && n < 12; i++) argv[n++] = (gchar *) args[i];
    argv[n++] = (gchar *) "--sortie";
    argv[n++] = fichier;
    argv[n] = NULL;
    if (!g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH | G_SPAWN_DO_NOT_REAP_CHILD, NULL, NULL, &pid, &err)) {
        gchar *m = g_strdup_printf("Python introuvable : %s", err->message);
        WC_p_toast(fen, FALSE, m);
        g_free(m); g_error_free(err); g_unlink(fichier); g_free(fichier);
        return FALSE;
    }
    t = g_new0(WC_PyTache, 1);
    t->fen = g_object_ref(fen); t->fichier = fichier; t->WC_rappel = WC_rappel; t->d = d;
    g_child_watch_add(pid, WC_py_fini, t);
    return TRUE;
}

const char *WC_py_champ(gchar **lignes, const char *cle)
{
    size_t n = strlen(cle);
    int i;
    for (i = 0; lignes[i] != NULL; i++)
        if (strncmp(lignes[i], cle, n) == 0 && lignes[i][n] == '\t') return lignes[i] + n + 1;
    return NULL;
}

gboolean WC_py_erreur(GtkWidget *fen, gchar **lignes, GtkWidget *label)
{
    const char *e = WC_py_champ(lignes, "erreur");
    gchar *m;
    if (e == NULL) return FALSE;
    m = g_strdup_printf("Erreur IA : %s", e);
    if (label) gtk_label_set_text(GTK_LABEL(label), m);
    WC_p_toast(fen, FALSE, m);
    g_free(m);
    return TRUE;
}

/* ------------------------------------------------------------------ widgets */

static GtkWidget *WC_chercher(GtkWidget *w, const char *nom)
{
    const char *n = g_object_get_data(G_OBJECT(w), "nom-glade");
    GtkWidget *r = NULL;
    GList *fils, *l;
    if ((n != NULL && strcmp(n, nom) == 0) || strcmp(gtk_widget_get_name(w), nom) == 0) return w;
    if (!GTK_IS_CONTAINER(w)) return NULL;
    fils = gtk_container_get_children(GTK_CONTAINER(w));
    for (l = fils; l != NULL && r == NULL; l = l->next) r = WC_chercher(l->data, nom);
    g_list_free(fils);
    return r;
}

GtkWidget *WC_pw(GtkWidget *fen, const char *nom) { return fen ? WC_chercher(fen, nom) : NULL; }

void WC_p_texte(GtkWidget *fen, const char *nom, const char *WC_texte)
{
    GtkWidget *w = WC_pw(fen, nom);
    if (w == NULL) return;
    if (GTK_IS_LABEL(w)) gtk_label_set_text(GTK_LABEL(w), WC_texte ? WC_texte : "");
    else if (GTK_IS_ENTRY(w)) gtk_entry_set_text(GTK_ENTRY(w), WC_texte ? WC_texte : "");
}

void WC_p_clic(GtkWidget *fen, const char *nom, GCallback WC_rappel, gpointer d)
{
    GtkWidget *b = WC_pw(fen, nom);
    if (b != NULL) g_signal_connect(b, "clicked", WC_rappel, d);
    else g_warning("bouton « %s » absent : relancer python3 gen_glade.py ?", nom);
}

void WC_p_toast(GtkWidget *fen, gboolean ok, const char *WC_texte) { WC_design_toast(gtk_widget_get_toplevel(fen), ok, WC_texte); }

void WC_p_page(GtkWidget *fen, int index)
{
    WC_Shell *s = WC_shell_de(fen);
    if (s != NULL) WC_shell_selectionner(s, index, TRUE);
}

int WC_p_id_ligne(GtkTreeModel *m, GtkTreeIter *it)
{
    GValue v = {0};
    int r = -1;
    gtk_tree_model_get_value(m, it, 0, &v);
    if (G_VALUE_HOLDS_INT(&v)) r = g_value_get_int(&v);
    else if (G_VALUE_HOLDS_UINT(&v)) r = (int) g_value_get_uint(&v);
    else if (G_VALUE_HOLDS_LONG(&v)) r = (int) g_value_get_long(&v);
    else if (G_VALUE_HOLDS_DOUBLE(&v)) r = (int) g_value_get_double(&v);
    else if (G_VALUE_HOLDS_STRING(&v) && g_value_get_string(&v) != NULL) {
        const char *p = g_value_get_string(&v);
        while (*p && !g_ascii_isdigit(*p)) p++;
        if (*p) r = atoi(p);
    }
    g_value_unset(&v);
    return r;
}

int WC_p_id_selection(GtkWidget *tv)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    if (tv == NULL || !gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tv)), &m, &it)) return -1;
    return WC_p_id_ligne(m, &it);
}

gchar *WC_p_texte_selection(GtkWidget *tv, int colonne)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *t = NULL;
    if (tv == NULL || !gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tv)), &m, &it)) return NULL;
    if (gtk_tree_model_get_column_type(m, colonne) == G_TYPE_STRING) gtk_tree_model_get(m, &it, colonne, &t, -1);
    return t;
}

GtkListStore *WC_p_table(GtkWidget *tv, const char *const *titres, int n, gboolean couleur)
{
    GType types[24];
    GtkListStore *st;
    int i;
    for (i = 0; i < n + 1 && i < 24; i++) types[i] = G_TYPE_STRING;
    st = gtk_list_store_newv(n + (couleur ? 1 : 0), types);
    if (tv == NULL) return st;
    if (!g_object_get_data(G_OBJECT(tv), "p-colonnes")) {
        g_object_set_data(G_OBJECT(tv), "p-colonnes", GINT_TO_POINTER(1));
        for (i = 0; i < n; i++) WC_ui_colonne(GTK_TREE_VIEW(tv), titres[i], i, couleur ? n : -1, 0, i == 0);
    }
    gtk_tree_view_set_model(GTK_TREE_VIEW(tv), GTK_TREE_MODEL(st));
    g_object_unref(st);
    return st;
}

void WC_p_ligne(GtkListStore *st, int n, ...)
{
    GtkTreeIter it;
    va_list ap;
    int i, total = gtk_tree_model_get_n_columns(GTK_TREE_MODEL(st));
    gtk_list_store_append(st, &it);
    va_start(ap, n);
    for (i = 0; i < total; i++) {
        const char *t = va_arg(ap, const char *);
        gtk_list_store_set(st, &it, i, t ? t : "", -1);
    }
    va_end(ap);
}

GtkWidget *WC_p_bouton(const char *WC_texte, const char *style)
{
    GtkWidget *b = gtk_button_new_with_label(WC_texte);
    gchar *nom = g_strdup_printf("dlg_%s_bouton", style);
    gtk_widget_set_name(b, nom);
    g_free(nom);
    return b;
}

GtkWidget *WC_p_dialogue(GtkWidget *parent, const char *titre, int largeur, int hauteur, GtkWidget **dialogue)
{
    GtkWidget *d = gtk_window_new(GTK_WINDOW_TOPLEVEL), *ev = gtk_event_box_new(), *boite = gtk_vbox_new(FALSE, 14), *t;
    gtk_window_set_title(GTK_WINDOW(d), titre);
    gtk_window_set_default_size(GTK_WINDOW(d), largeur, hauteur);
    gtk_window_set_position(GTK_WINDOW(d), GTK_WIN_POS_CENTER_ON_PARENT);
    if (parent) {
        gtk_window_set_transient_for(GTK_WINDOW(d), GTK_WINDOW(gtk_widget_get_toplevel(parent)));
        gtk_window_set_modal(GTK_WINDOW(d), TRUE);
    }
    gtk_widget_set_name(ev, "dlg_surface_fond");
    gtk_container_set_border_width(GTK_CONTAINER(boite), 22);
    t = gtk_label_new(titre);
    gtk_misc_set_alignment(GTK_MISC(t), 0, 0.5);
    gtk_widget_set_name(t, "dlg_stitre_titre");
    gtk_box_pack_start(GTK_BOX(boite), t, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(ev), boite);
    gtk_container_add(GTK_CONTAINER(d), ev);
    if (dialogue) *dialogue = d;
    return boite;
}

GtkWidget *WC_p_a_droite(GtkWidget *w)
{
    GtkWidget *h = gtk_hbox_new(FALSE, 0);
    gtk_box_pack_end(GTK_BOX(h), w, FALSE, FALSE, 0);
    return h;
}

typedef struct { GMainLoop *boucle; gboolean oui; } WC_Reponse;
static void WC_rep_oui(GtkButton *b, WC_Reponse *r) { r->oui = TRUE; g_main_loop_quit(r->boucle); }
static void WC_rep_non(GtkButton *b, WC_Reponse *r) { g_main_loop_quit(r->boucle); }
static gboolean WC_rep_ferme(GtkWidget *w, GdkEvent *e, WC_Reponse *r) { g_main_loop_quit(r->boucle); return TRUE; }

gboolean WC_p_confirmer(GtkWidget *parent, const char *question)
{
    GtkWidget *d, *boite = WC_p_dialogue(parent, "Confirmation", 460, 160, &d), *l = gtk_label_new(question), *bb = gtk_hbox_new(FALSE, 10);
    GtkWidget *non = WC_p_bouton("Annuler", "btnf"), *oui = WC_p_bouton("Confirmer", "btnp");
    WC_Reponse r = {g_main_loop_new(NULL, FALSE), FALSE};
    gtk_label_set_line_wrap(GTK_LABEL(l), TRUE);
    gtk_widget_set_size_request(l, 410, -1);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0.5);
    gtk_widget_set_name(l, "dlg_t2_question");
    gtk_box_pack_start(GTK_BOX(boite), l, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bb), oui, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(bb), non, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(boite), bb, FALSE, FALSE, 0);
    g_signal_connect(oui, "clicked", G_CALLBACK(WC_rep_oui), &r);
    g_signal_connect(non, "clicked", G_CALLBACK(WC_rep_non), &r);
    g_signal_connect(d, "delete-event", G_CALLBACK(WC_rep_ferme), &r);
    WC_ui_habiller(d);
    gtk_widget_show_all(d);
    g_main_loop_run(r.boucle);
    g_main_loop_unref(r.boucle);
    gtk_widget_destroy(d);
    return r.oui;
}

void WC_p_set_passager(GtkWidget *fen, int id) { g_object_set_data(G_OBJECT(fen), "p-passager", GINT_TO_POINTER(id)); }
int  WC_p_passager(GtkWidget *fen) { return GPOINTER_TO_INT(g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(fen)), "p-passager")); }

gchar *WC_p_export(const char *nom_fichier)
{
    g_mkdir_with_parents("exports", 0755);
    return g_build_filename("exports", nom_fichier, NULL);
}

/* ======================================================= ancien WC_graphiques.c */
/*
 * graphiques.c — barres, courbe, anneau, barres horizontales. Tout est dessine en cairo avec ui_source()
 * (couleurs du theme Jour/Nuit). Les memes fonctions servent a l'ecran et dans le rapport PDF.
 */
#include <math.h>
#include <stdio.h>

#define POLICE "DejaVu Sans 8"
static const int SERIE[] = {C_ACCENT, C_TEXTE3, C_SUCCES, C_ERREUR, C_OR, C_ACCENT_H};

static double WC_maximum(const WC_GPoint *p, int n)
{
    double m = 0;
    int i;
    for (i = 0; i < n; i++) if (p[i].valeur > m) m = p[i].valeur;
    return m > 0 ? m : 1;
}

/* haut de l'axe : 4 graduations « rondes » (1, 2, 5 x 10^k) au-dessus du maximum */
static double WC_axe(double max)
{
    double brut = max * 1.1 / 4, p = pow(10, floor(log10(brut))), r = brut / p;
    double pas = (r <= 1 ? 1 : r <= 2 ? 2 : r <= 5 ? 5 : 10) * p;
    if (pas < 1 && max >= 1) pas = 1;
    return pas * 4;
}

static void WC_nombre(double v, char *out, size_t t)
{
    if (v >= 10000) snprintf(out, t, "%.0fk", v / 1000);
    else if (v >= 1000) snprintf(out, t, "%.1fk", v / 1000);
    else snprintf(out, t, "%.0f", v);
}

static void WC_graphiques_texte(cairo_t *cr, int couleur, const char *s, double x, double y, int aligne)
{
    gchar *m = g_markup_escape_text(s, -1), *mk;
    double r, g, b;
    WC_ui_rgb(couleur, &r, &g, &b);
    mk = g_strdup_printf("<span foreground=\"#%02X%02X%02X\">%s</span>", (int) (r * 255), (int) (g * 255), (int) (b * 255), m);
    WC_ui_texte(cr, POLICE, mk, x, y, aligne);
    g_free(m); g_free(mk);
}

static void WC_grille(cairo_t *cr, double x0, double y0, double w, double h, double max, const char *unite)
{
    int i;
    char t[32];
    cairo_set_line_width(cr, 1);
    for (i = 0; i <= 4; i++) {
        double y = y0 + h - h * i / 4.0;
        WC_ui_source(cr, C_LIGNE, 1);
        cairo_move_to(cr, x0, floor(y) + 0.5); cairo_line_to(cr, x0 + w, floor(y) + 0.5); cairo_stroke(cr);
        WC_nombre(max * i / 4.0, t, sizeof t);
        WC_graphiques_texte(cr, C_TEXTE3, t, x0 - 6, y - 7, 1);
    }
    if (unite) WC_graphiques_texte(cr, C_TEXTE3, unite, 2, y0 - 20, 0);
}

void WC_gr_vide(cairo_t *cr, double w, double h, const char *message)
{
    WC_graphiques_texte(cr, C_TEXTE3, message, w / 2, h / 2, 2);
}

void WC_gr_barres(cairo_t *cr, double w, double h, const WC_GPoint *p, int n, const char *unite)
{
    double x0 = 44, y0 = 24, gw = w - x0 - 10, gh = h - y0 - 30, max = WC_axe(WC_maximum(p, n)), pas;
    int i;
    char t[32];
    if (n == 0) { WC_gr_vide(cr, w, h, "Aucune donnée"); return; }
    WC_grille(cr, x0, y0, gw, gh, max, unite);
    pas = gw / n;
    for (i = 0; i < n; i++) {
        double bh = gh * p[i].valeur / max, bx = x0 + i * pas + pas * 0.18, bw = pas * 0.64;
        WC_ui_source(cr, i == n - 1 ? C_ACCENT : C_ACCENT_A, 1);
        if (bh > 0.5) { WC_ui_arrondi(cr, bx, y0 + gh - bh, bw, bh + 3, 4); cairo_fill(cr); }
        if (p[i].valeur > 0 && pas >= 22) { WC_nombre(p[i].valeur, t, sizeof t); WC_graphiques_texte(cr, C_TEXTE2, t, bx + bw / 2, y0 + gh - bh - 9, 2); }
        if (pas >= 38 || i % 2 == (n - 1) % 2) WC_graphiques_texte(cr, C_TEXTE3, p[i].WC_etiquette, bx + bw / 2, y0 + gh + 12, 2);
    }
}

void WC_gr_courbe(cairo_t *cr, double w, double h, const WC_GPoint *p, int n, const char *unite)
{
    double x0 = 50, y0 = 24, gw = w - x0 - 16, gh = h - y0 - 30, max = WC_axe(WC_maximum(p, n)), pas;
    int i;
    char t[32];
    if (n == 0) { WC_gr_vide(cr, w, h, "Aucune donnée"); return; }
    WC_grille(cr, x0, y0, gw, gh, max, unite);
    pas = n > 1 ? gw / (n - 1) : 0;
    cairo_new_path(cr);                                              /* surface sous la courbe */
    cairo_move_to(cr, x0, y0 + gh - gh * p[0].valeur / max);
    for (i = 0; i < n; i++) cairo_line_to(cr, x0 + i * pas, y0 + gh - gh * p[i].valeur / max);
    cairo_line_to(cr, x0 + (n - 1) * pas, y0 + gh); cairo_line_to(cr, x0, y0 + gh); cairo_close_path(cr);
    WC_ui_source(cr, C_ACCENT, 0.12); cairo_fill(cr);
    cairo_new_path(cr);
    for (i = 0; i < n; i++) cairo_line_to(cr, x0 + i * pas, y0 + gh - gh * p[i].valeur / max);
    WC_ui_source(cr, C_ACCENT, 1); cairo_set_line_width(cr, 2.5); cairo_stroke(cr);
    for (i = 0; i < n; i++) {
        double x = x0 + i * pas, y = y0 + gh - gh * p[i].valeur / max;
        cairo_new_path(cr);                                         /* sinon un trait part du dernier texte */
        WC_ui_source(cr, C_SURFACE, 1); cairo_arc(cr, x, y, 4.5, 0, 2 * G_PI); cairo_fill_preserve(cr);
        WC_ui_source(cr, C_ACCENT, 1); cairo_set_line_width(cr, 2); cairo_stroke(cr);
        if (n <= 12 && p[i].valeur > 0 && pas >= 34) { WC_nombre(p[i].valeur, t, sizeof t); WC_graphiques_texte(cr, C_TEXTE2, t, x, y - 13, 2); }
        if (pas >= 38 || i % 2 == (n - 1) % 2) WC_graphiques_texte(cr, C_TEXTE3, p[i].WC_etiquette, x, y0 + gh + 12, 2);
    }
}

void WC_gr_anneau(cairo_t *cr, double w, double h, const WC_GPoint *p, int n)
{
    double total = 0, a = -G_PI / 2, r = MIN(h / 2 - 12, w * 0.24), cx = r + 12, cy = h / 2;
    int i;
    char t[96];
    for (i = 0; i < n; i++) total += p[i].valeur;
    if (total <= 0) { WC_gr_vide(cr, w, h, "Aucune donnée"); return; }
    for (i = 0; i < n; i++) {
        double b = a + 2 * G_PI * p[i].valeur / total;
        cairo_new_path(cr);
        cairo_arc(cr, cx, cy, r, a, b); cairo_arc_negative(cr, cx, cy, r * 0.58, b, a); cairo_close_path(cr);
        WC_ui_source(cr, SERIE[i % 6], 1); cairo_fill(cr);
        a = b;
        WC_ui_source(cr, SERIE[i % 6], 1); WC_ui_arrondi(cr, cx + r + 26, 30 + i * 26, 12, 12, 3); cairo_fill(cr);
        if (w < 330) snprintf(t, sizeof t, "%s  %.0f %%", p[i].WC_etiquette, 100 * p[i].valeur / total);
        else snprintf(t, sizeof t, "%s  %.0f %%  (%.0f)", p[i].WC_etiquette, 100 * p[i].valeur / total, p[i].valeur);
        WC_graphiques_texte(cr, C_TEXTE, t, cx + r + 46, 28 + i * 26, 0);
    }
    snprintf(t, sizeof t, "%.0f", total);
    WC_ui_source(cr, C_TITRE, 1);
    WC_ui_texte(cr, "DejaVu Serif 18", t, cx, cy, 2);
}

void WC_gr_barres_h(cairo_t *cr, double w, double h, const WC_GPoint *p, int n)
{
    double max = WC_maximum(p, n), x0 = 96, ligne = n ? MIN(30.0, (h - 10) / n) : 0;
    int i;
    char t[32];
    if (n == 0) { WC_gr_vide(cr, w, h, "Aucune donnée"); return; }
    for (i = 0; i < n; i++) {
        double y = 6 + i * ligne, bw = (w - x0 - 50) * p[i].valeur / max;
        WC_graphiques_texte(cr, C_TEXTE2, p[i].WC_etiquette, x0 - 8, y + 2, 1);
        WC_ui_source(cr, C_SURFACE2, 1); WC_ui_arrondi(cr, x0, y, w - x0 - 50, ligne * 0.62, 5); cairo_fill(cr);
        WC_ui_source(cr, C_ACCENT, i == 0 ? 1.0 : 0.55); WC_ui_arrondi(cr, x0, y, MAX(bw, 6), ligne * 0.62, 5); cairo_fill(cr);
        snprintf(t, sizeof t, "%.0f", p[i].valeur);
        WC_graphiques_texte(cr, C_TEXTE, t, x0 + bw + 8, y + 1, 0);
    }
}
#undef POLICE

/* ======================================================= ancien WC_cabine.c */
/*
 * cabine.c — voir cabine.h. Dessin cairo, clic = choix du siege.
 */
#include <stdlib.h>
#include <string.h>

#define CASE 30
#define MARGE_X 70
#define MARGE_Y 44

typedef struct {
    GtkWidget *fenetre, *zone, *info, *cible, *parent;
    WC_MpResa *resas; int nb;
    int vol, rangees, ignorer, survol_r, survol_c;
    char classe[16];
} WC_Plan;

static const char LETTRES[] = "ABCDEF";

static void WC_position(int r, int c, double *x, double *y)
{
    *x = MARGE_X + r * (CASE + 6);
    *y = MARGE_Y + c * (CASE + 4) + (c >= 3 ? 22 : 0);            /* couloir entre C et D */
}

static gboolean WC_dessiner(GtkWidget *w, GdkEventExpose *e, WC_Plan *p)
{
    cairo_t *cr = gdk_cairo_create(w->window);
    GtkAllocation a = w->allocation;
    double x, y, fin;
    int r, c;
    char siege[8], t[8];
    WC_ui_source(cr, C_SURFACE, 1); cairo_paint(cr);
    WC_position(p->rangees - 1, 5, &fin, &y);
    /* fuselage */
    WC_ui_source(cr, C_SURFACE2, 1);
    WC_ui_arrondi(cr, 14, MARGE_Y - 22, fin + CASE + 30, 6 * (CASE + 4) + 22 + 40, 60); cairo_fill(cr);
    for (r = 0; r < p->rangees; r++) {
        const char *cl = WC_mp_classe_rangee(r + 1);
        int couleur = strcmp(cl, "Premiere") == 0 ? C_OR : (strcmp(cl, "Affaires") == 0 ? C_ACCENT_H : C_TEXTE3);
        WC_position(r, 0, &x, &y);
        g_snprintf(t, sizeof t, "%d", r + 1);
        WC_ui_source(cr, C_TEXTE2, 1);
        WC_ui_texte(cr, "DejaVu Sans Bold 8", t, x + CASE / 2.0, MARGE_Y + 3 * (CASE + 4) + 10, 2);
        for (c = 0; c < 6; c++) {
            int occupe, survol = (r == p->survol_r && c == p->survol_c);
            gboolean autre_classe = p->classe[0] && strcmp(p->classe, cl) != 0;
            g_snprintf(siege, sizeof siege, "%d%c", r + 1, LETTRES[c]);
            occupe = WC_mp_siege_occupe(p->resas, p->nb, p->vol, siege, p->ignorer);
            WC_position(r, c, &x, &y);
            WC_ui_arrondi(cr, x, y, CASE, CASE, 7);
            if (occupe) WC_ui_source(cr, C_LIGNE, 1);
            else if (survol) WC_ui_source(cr, C_ACCENT, 1);
            else WC_ui_source(cr, C_SURFACE, autre_classe ? 0.55 : 1);
            cairo_fill_preserve(cr);
            WC_ui_source(cr, occupe ? C_LIGNE : couleur, autre_classe ? 0.45 : 1);
            cairo_set_line_width(cr, 2); cairo_stroke(cr);
            if (occupe) {
                WC_ui_source(cr, C_TEXTE3, 1);
                cairo_move_to(cr, x + 9, y + 9); cairo_line_to(cr, x + CASE - 9, y + CASE - 9);
                cairo_move_to(cr, x + CASE - 9, y + 9); cairo_line_to(cr, x + 9, y + CASE - 9); cairo_stroke(cr);
            }
        }
    }
    for (c = 0; c < 6; c++) {
        g_snprintf(t, sizeof t, "%c", LETTRES[c]);
        WC_position(0, c, &x, &y);
        WC_ui_source(cr, C_TEXTE2, 1);
        WC_ui_texte(cr, "DejaVu Sans Bold 9", t, 40, y + CASE / 2.0, 2);
    }
    /* legende */
    y = MARGE_Y + 6 * (CASE + 4) + 50;
    {
        const struct { int coul; const char *txt; } L[] = {{C_OR, "Première"}, {C_ACCENT_H, "Affaires"}, {C_TEXTE3, "Économique"}, {C_LIGNE, "Occupé"}};
        for (c = 0; c < 4; c++) {
            WC_ui_source(cr, c == 3 ? C_LIGNE : C_SURFACE, 1); WC_ui_arrondi(cr, 20 + c * 130, y, 16, 16, 4); cairo_fill_preserve(cr);
            WC_ui_source(cr, L[c].coul, 1); cairo_set_line_width(cr, 2); cairo_stroke(cr);
            WC_ui_source(cr, C_TEXTE2, 1);
            WC_ui_texte(cr, "DejaVu Sans 9", L[c].txt, 44 + c * 130, y, 0);
        }
    }
    (void) a;
    cairo_destroy(cr);
    return TRUE;
}

static gboolean WC_trouver(WC_Plan *p, double ex, double ey, int *rr, int *cc)
{
    int r, c;
    double x, y;
    for (r = 0; r < p->rangees; r++)
        for (c = 0; c < 6; c++) {
            WC_position(r, c, &x, &y);
            if (ex >= x && ex <= x + CASE && ey >= y && ey <= y + CASE) { *rr = r; *cc = c; return TRUE; }
        }
    return FALSE;
}

static gboolean WC_survoler(GtkWidget *w, GdkEventMotion *e, WC_Plan *p)
{
    int r = -1, c = -1;
    WC_trouver(p, e->x, e->y, &r, &c);
    if (r != p->survol_r || c != p->survol_c) {
        char s[8], t[160];
        p->survol_r = r; p->survol_c = c;
        if (r >= 0) {
            g_snprintf(s, sizeof s, "%d%c", r + 1, LETTRES[c]);
            g_snprintf(t, sizeof t, "Siège %s — %s — %s", s, WC_mp_classe_rangee(r + 1),
                       WC_mp_siege_occupe(p->resas, p->nb, p->vol, s, p->ignorer) ? "occupé" : "libre, cliquez pour le choisir");
            gtk_label_set_text(GTK_LABEL(p->info), t);
        }
        gtk_widget_queue_draw(w);
    }
    return TRUE;
}

static gboolean WC_cabine_cliquer(GtkWidget *w, GdkEventButton *e, WC_Plan *p)
{
    int r, c;
    char s[8], t[160];
    if (!WC_trouver(p, e->x, e->y, &r, &c)) return TRUE;
    g_snprintf(s, sizeof s, "%d%c", r + 1, LETTRES[c]);
    if (WC_mp_siege_occupe(p->resas, p->nb, p->vol, s, p->ignorer)) {
        g_snprintf(t, sizeof t, "Le siège %s est déjà occupé, choisissez un siège libre.", s);
        gtk_label_set_text(GTK_LABEL(p->info), t);
        return TRUE;
    }
    if (p->cible) gtk_entry_set_text(GTK_ENTRY(p->cible), s);
    g_snprintf(t, sizeof t, "Siège %s choisi (%s)", s, WC_mp_classe_rangee(r + 1));
    WC_p_toast(p->parent, TRUE, t);
    gtk_widget_destroy(p->fenetre);
    return TRUE;
}

static void WC_cabine_liberer(GtkWidget *w, WC_Plan *p) { free(p->resas); g_free(p); }
static void WC_fermer(GtkButton *b, WC_Plan *p) { gtk_widget_destroy(p->fenetre); }

void WC_cabine_choisir(GtkWidget *parent, int id_vol, const char *classe, int ignorer_resa, GtkWidget *cible)
{
    WC_Plan *p = g_new0(WC_Plan, 1);
    GtkWidget *boite, *sw, *bas, *b;
    WC_MpVol *v = NULL;
    const WC_MpVol *vol;
    int nv = WC_mp_lire_vols(&v), largeur;
    gchar *titre;
    p->parent = parent; p->vol = id_vol; p->ignorer = ignorer_resa; p->cible = cible; p->survol_r = p->survol_c = -1;
    g_strlcpy(p->classe, classe ? classe : "", sizeof p->classe);
    p->nb = WC_mp_lire_resas(&p->resas);
    p->rangees = CLAMP((WC_mp_capacite(id_vol) + 5) / 6, 1, 60);
    vol = WC_mp_vol(v, nv, id_vol);
    titre = vol ? g_strdup_printf("Plan de cabine — vol %d  %s → %s  (%d places, %d occupées)", id_vol, vol->depart, vol->arrivee,
                                  WC_mp_capacite(id_vol), WC_mp_confirmees(p->resas, p->nb, id_vol))
                : g_strdup_printf("Plan de cabine — vol %d", id_vol);
    free(v);
    largeur = MARGE_X + p->rangees * (CASE + 6) + 40;
    boite = WC_p_dialogue(parent, titre, MIN(largeur + 50, 1150), 470, &p->fenetre);
    g_free(titre);
    p->zone = gtk_drawing_area_new();
    gtk_widget_set_size_request(p->zone, MAX(largeur, 560), MARGE_Y + 6 * (CASE + 4) + 80);
    gtk_widget_add_events(p->zone, GDK_POINTER_MOTION_MASK | GDK_BUTTON_PRESS_MASK);
    g_signal_connect(p->zone, "expose-event", G_CALLBACK(WC_dessiner), p);
    g_signal_connect(p->zone, "motion-notify-event", G_CALLBACK(WC_survoler), p);
    g_signal_connect(p->zone, "button-press-event", G_CALLBACK(WC_cabine_cliquer), p);
    sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sw), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
    gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(sw), p->zone);
    gtk_box_pack_start(GTK_BOX(boite), sw, TRUE, TRUE, 0);
    bas = gtk_hbox_new(FALSE, 10);
    p->info = gtk_label_new(p->classe[0] ? "Survolez un siège. Les sièges de votre classe sont mis en avant." : "Survolez un siège.");
    gtk_widget_set_name(p->info, "dlg_t2_info");
    gtk_misc_set_alignment(GTK_MISC(p->info), 0, 0.5);
    gtk_box_pack_start(GTK_BOX(bas), p->info, TRUE, TRUE, 0);
    b = WC_p_bouton("Fermer", "btnf");
    g_signal_connect(b, "clicked", G_CALLBACK(WC_fermer), p);
    gtk_box_pack_end(GTK_BOX(bas), b, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(boite), bas, FALSE, FALSE, 0);
    g_signal_connect(p->fenetre, "destroy", G_CALLBACK(WC_cabine_liberer), p);
    WC_ui_habiller(p->fenetre);
    gtk_widget_show_all(p->fenetre);
}
#undef CASE
#undef MARGE_X
#undef MARGE_Y

/* ======================================================= ancien WC_billet.c */
/*
 * billet.c — voir billet.h. Le QR code est calcule par Python (bibliotheque qrcode) puis dessine en cairo ;
 * le meme dessin sert pour l'ecran, le PNG et le PDF.
 */
#include <stdlib.h>
#include <string.h>
#include <cairo-pdf.h>

#define LARGEUR_BILLET 820
#define HAUTEUR_BILLET 320

typedef struct {
    GtkWidget *fenetre, *zone, *parent;
    WC_MpResa r; WC_MpVol v; WC_MpPassager p;
    gboolean a_vol, a_passager;
    gchar **qr;                      /* lignes de 0/1 */
    int nqr;
    char porte[8], embarquement[8], code[64];
} WC_Billet;

static void WC_billet_ecrire(cairo_t *cr, const char *police, int couleur, const char *WC_texte, double x, double y)
{
    gchar *m = g_markup_escape_text(WC_texte, -1), *mk;
    double r, g, b;
    WC_ui_rgb(couleur, &r, &g, &b);
    mk = g_strdup_printf("<span foreground=\"#%02X%02X%02X\">%s</span>", (int) (r * 255), (int) (g * 255), (int) (b * 255), m);
    WC_ui_texte(cr, police, mk, x, y, 0);
    g_free(m); g_free(mk);
}

static void WC_rubrique_t(cairo_t *cr, const char *titre, const char *valeur, double x, double y, const char *police)
{
    WC_billet_ecrire(cr, "DejaVu Sans Bold 7", C_TEXTE3, titre, x, y);
    WC_billet_ecrire(cr, police, C_TEXTE, valeur, x, y + 14);
}
static void WC_rubrique(cairo_t *cr, const char *titre, const char *valeur, double x, double y)
{
    WC_rubrique_t(cr, titre, valeur, x, y, "DejaVu Sans Bold 13");
}

static void WC_dessiner_billet(cairo_t *cr, WC_Billet *b)
{
    char t[160];
    const char *heure_dep = strlen(b->v.date_depart) >= 16 ? b->v.date_depart + 11 : "--:--";
    const char *heure_arr = strlen(b->v.date_arrivee) >= 16 ? b->v.date_arrivee + 11 : "--:--";
    double sx = 590;
    int i, j;
    WC_ui_source(cr, C_FOND, 1); cairo_paint(cr);
    WC_ui_ombre(cr, 12, 12, LARGEUR_BILLET - 24, HAUTEUR_BILLET - 24, 18, 2);
    WC_ui_source(cr, C_SURFACE, 1); WC_ui_arrondi(cr, 12, 12, LARGEUR_BILLET - 24, HAUTEUR_BILLET - 24, 18); cairo_fill(cr);
    /* bandeau */
    cairo_save(cr);
    WC_ui_arrondi(cr, 12, 12, LARGEUR_BILLET - 24, HAUTEUR_BILLET - 24, 18); cairo_clip(cr);
    WC_ui_source(cr, C_MARQUE, 1); cairo_rectangle(cr, 12, 12, LARGEUR_BILLET - 24, 58); cairo_fill(cr);
    cairo_restore(cr);
    WC_ui_texte(cr, "DejaVu Serif Bold 15", "<span foreground=\"#FFFFFF\">CARTHAGE AIRWAYS</span>", 36, 28, 0);
    WC_ui_texte(cr, "DejaVu Sans Bold 9", "<span foreground=\"#EBCC8C\">CARTE D'EMBARQUEMENT · BOARDING PASS</span>", sx - 300, 33, 0);
    if (strcmp(b->r.statut, "ANNULEE") == 0) {                     /* filigrane, sous le texte */
        cairo_save(cr);
        cairo_translate(cr, LARGEUR_BILLET / 2.0 - 80, HAUTEUR_BILLET / 2.0 + 40);
        cairo_rotate(cr, -0.25);
        WC_ui_texte(cr, "DejaVu Sans Bold 46", "<span foreground=\"#E3A79F\">ANNULÉE</span>", 0, 0, 2);
        cairo_restore(cr);
    }
    /* trajet */
    g_snprintf(t, sizeof t, "%s %s %s", heure_dep, "→", heure_arr);
    WC_billet_ecrire(cr, "DejaVu Sans Bold 7", C_TEXTE3, "PASSAGER", 36, 86);
    g_snprintf(t, sizeof t, "%s %s", b->a_passager ? b->p.prenom : "Passager", b->a_passager ? b->p.nom : "");
    WC_billet_ecrire(cr, "DejaVu Serif 17", C_TITRE, t, 36, 100);
    WC_billet_ecrire(cr, "DejaVu Serif 30", C_TITRE, b->a_vol ? b->v.depart : "?", 36, 140);
    WC_billet_ecrire(cr, "DejaVu Serif 30", C_ACCENT, "✈", 250, 140);
    WC_billet_ecrire(cr, "DejaVu Serif 30", C_TITRE, b->a_vol ? b->v.arrivee : "?", 310, 140);
    g_snprintf(t, sizeof t, "%.10s", b->v.date_depart);
    WC_rubrique(cr, "DATE", t, 36, 205);
    g_snprintf(t, sizeof t, "%d", b->r.id_vol);
    WC_rubrique(cr, "VOL", t, 176, 205);
    WC_rubrique(cr, "DÉPART", heure_dep, 256, 205);
    WC_rubrique(cr, "EMBARQUEMENT", b->embarquement, 350, 205);
    WC_rubrique(cr, "PORTE", b->porte, 480, 205);
    WC_rubrique(cr, "SIÈGE", b->r.siege, 36, 250);
    WC_rubrique(cr, "CLASSE", b->r.classe, 126, 250);
    g_snprintf(t, sizeof t, "%s%s%s", b->r.repas ? "Repas · " : "", b->r.pmr ? "PMR · " : "", "");
    if (b->r.bagages) g_snprintf(t + strlen(t), sizeof t - strlen(t), "%d bagage(s)", b->r.bagages);
    else if (t[0]) t[strlen(t) - 4] = '\0';
    WC_rubrique_t(cr, "SERVICES", t[0] ? t : "—", 266, 250, "DejaVu Sans Bold 10");
    g_snprintf(t, sizeof t, "%d", b->r.id);
    WC_rubrique(cr, "RÉSERVATION", t, 480, 250);
    /* pointilles de la souche */
    WC_ui_source(cr, C_LIGNE, 1);
    cairo_set_line_width(cr, 2);
    {
        double d[] = {6, 6};
        cairo_set_dash(cr, d, 2, 0);
        cairo_move_to(cr, sx - 20, 80); cairo_line_to(cr, sx - 20, HAUTEUR_BILLET - 24); cairo_stroke(cr);
        cairo_set_dash(cr, NULL, 0, 0);
    }
    /* QR code */
    if (b->nqr > 0) {
        double taille = 170.0, px = taille / b->nqr, qx = sx + 25, qy = 90;
        WC_ui_source(cr, C_SURFACE, 1); cairo_rectangle(cr, qx - 6, qy - 6, taille + 12, taille + 12); cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.08, 0.06, 0.07);
        for (i = 0; i < b->nqr; i++)
            for (j = 0; b->qr[i][j]; j++)
                if (b->qr[i][j] == '1') cairo_rectangle(cr, qx + j * px, qy + i * px, px + 0.3, px + 0.3);
        cairo_fill(cr);
    } else {
        WC_billet_ecrire(cr, "DejaVu Sans 9", C_TEXTE3, "QR code en cours…", sx + 50, 160);
    }
    WC_billet_ecrire(cr, "DejaVu Sans Mono 8", C_TEXTE3, b->code, sx + 25, 272);
}

static gboolean WC_billet_exposer(GtkWidget *w, GdkEventExpose *e, WC_Billet *b)
{
    cairo_t *cr = gdk_cairo_create(w->window);
    WC_dessiner_billet(cr, b);
    cairo_destroy(cr);
    return TRUE;
}

static void WC_qr_recu(GtkWidget *fen, gchar **lignes, gpointer d)
{
    WC_Billet *b = g_object_get_data(G_OBJECT(fen), "billet");
    GPtrArray *t = g_ptr_array_new();
    int i;
    if (b == NULL || WC_py_erreur(fen, lignes, NULL)) { g_ptr_array_free(t, TRUE); return; }
    for (i = 0; lignes[i] != NULL; i++)
        if (g_str_has_prefix(lignes[i], "Q\t")) g_ptr_array_add(t, g_strdup(lignes[i] + 2));
    b->nqr = (int) t->len;
    g_ptr_array_add(t, NULL);
    g_strfreev(b->qr);
    b->qr = (gchar **) g_ptr_array_free(t, FALSE);
    gtk_widget_queue_draw(b->zone);
}

static void WC_enregistrer(WC_Billet *b, gboolean pdf)
{
    gchar *nom = g_strdup_printf("carte_embarquement_%d.%s", b->r.id, pdf ? "pdf" : "png"), *ch = WC_p_export(nom), *m;
    cairo_surface_t *s = pdf ? cairo_pdf_surface_create(ch, LARGEUR_BILLET, HAUTEUR_BILLET) : cairo_image_surface_create(CAIRO_FORMAT_ARGB32, LARGEUR_BILLET, HAUTEUR_BILLET);
    cairo_t *cr = cairo_create(s);
    WC_dessiner_billet(cr, b);
    cairo_destroy(cr);
    if (!pdf) cairo_surface_write_to_png(s, ch);
    cairo_surface_finish(s);
    m = cairo_surface_status(s) == CAIRO_STATUS_SUCCESS ? g_strdup_printf("Enregistrée : %s", ch) : g_strdup("Échec de l'enregistrement");
    WC_p_toast(b->parent, cairo_surface_status(s) == CAIRO_STATUS_SUCCESS, m);
    cairo_surface_destroy(s);
    g_free(m); g_free(ch); g_free(nom);
}

static void WC_sur_png(GtkButton *x, WC_Billet *b) { WC_enregistrer(b, FALSE); }
static void WC_sur_pdf(GtkButton *x, WC_Billet *b) { WC_enregistrer(b, TRUE); }
static void WC_billet_sur_fermer(GtkButton *x, WC_Billet *b) { gtk_widget_destroy(b->fenetre); }
static void WC_billet_liberer(GtkWidget *w, WC_Billet *b) { g_strfreev(b->qr); g_free(b); }

void WC_billet_ouvrir(GtkWidget *parent, int id_reservation)
{
    WC_Billet *b;
    WC_MpResa *r = NULL; WC_MpVol *v = NULL; WC_MpPassager *p = NULL;
    int nr = WC_mp_lire_resas(&r), nv, np;
    const WC_MpResa *res = WC_mp_resa(r, nr, id_reservation);
    const WC_MpVol *vol;
    const WC_MpPassager *pas;
    GtkWidget *boite, *bas, *bt;
    time_t dep;
    const char *args[3];
    if (res == NULL) { free(r); WC_p_toast(parent, FALSE, "Réservation introuvable dans le fichier"); return; }
    b = g_new0(WC_Billet, 1);
    b->parent = parent;
    b->r = *res;
    free(r);
    nv = WC_mp_lire_vols(&v);
    if ((vol = WC_mp_vol(v, nv, b->r.id_vol)) != NULL) { b->v = *vol; b->a_vol = TRUE; }
    free(v);
    np = WC_mp_lire_passagers(&p);
    if ((pas = WC_mp_passager(p, np, b->r.id_passager)) != NULL) { b->p = *pas; b->a_passager = TRUE; }
    free(p);
    /* porte et heure d'embarquement deduites du vol (embarquement = depart - 40 min) */
    g_snprintf(b->porte, sizeof b->porte, "%c%d", 'A' + b->r.id_vol % 6, b->r.id_vol % 20 + 1);
    dep = WC_mp_temps(b->v.date_depart);
    if (dep != (time_t) -1) { dep -= 40 * 60; strftime(b->embarquement, sizeof b->embarquement, "%H:%M", localtime(&dep)); }
    else g_strlcpy(b->embarquement, "--:--", sizeof b->embarquement);
    g_snprintf(b->code, sizeof b->code, "CA%d-%d-%s-%d", b->r.id_vol, b->r.id, b->r.siege, b->r.id_passager);

    boite = WC_p_dialogue(parent, "Carte d'embarquement", LARGEUR_BILLET + 50, HAUTEUR_BILLET + 150, &b->fenetre);
    b->zone = gtk_drawing_area_new();
    gtk_widget_set_size_request(b->zone, LARGEUR_BILLET, HAUTEUR_BILLET);
    g_signal_connect(b->zone, "expose-event", G_CALLBACK(WC_billet_exposer), b);
    gtk_box_pack_start(GTK_BOX(boite), b->zone, TRUE, TRUE, 0);
    bas = gtk_hbox_new(FALSE, 10);
    bt = WC_p_bouton("Fermer", "btnf"); g_signal_connect(bt, "clicked", G_CALLBACK(WC_billet_sur_fermer), b); gtk_box_pack_end(GTK_BOX(bas), bt, FALSE, FALSE, 0);
    bt = WC_p_bouton("Enregistrer en PDF", "btnp"); g_signal_connect(bt, "clicked", G_CALLBACK(WC_sur_pdf), b); gtk_box_pack_end(GTK_BOX(bas), bt, FALSE, FALSE, 0);
    bt = WC_p_bouton("Enregistrer en PNG", "btn"); g_signal_connect(bt, "clicked", G_CALLBACK(WC_sur_png), b); gtk_box_pack_end(GTK_BOX(bas), bt, FALSE, FALSE, 0);
    gtk_box_pack_end(GTK_BOX(boite), bas, FALSE, FALSE, 0);
    g_object_set_data(G_OBJECT(b->fenetre), "billet", b);
    g_signal_connect(b->fenetre, "destroy", G_CALLBACK(WC_billet_liberer), b);
    WC_ui_habiller(b->fenetre);
    gtk_widget_show_all(b->fenetre);
    args[0] = "qr"; args[1] = b->code; args[2] = NULL;
    WC_py_lancer(b->fenetre, args, WC_qr_recu, NULL);
}
#undef LARGEUR_BILLET
#undef HAUTEUR_BILLET

/* ======================================================= ancien WC_surveillance.c */
/*
 * surveillance.c — voir surveillance.h
 */
#include <stdlib.h>
#include <string.h>
#include <glib/gstdio.h>

#define GARDER 30

typedef struct { WC_SurvRappel WC_rappel; gpointer d; } WC_Ecouteur;

static GSList *ecouteurs = NULL;
static gchar *contenu = NULL;           /* derniere version connue du fichier (texte brut) */
static WC_MpResa *resas = NULL;
static int nb_resas = 0;
static guint minuterie = 0;
static WC_MpResa *nouvelles = NULL;        /* version qui vient d'etre lue (pendant la comparaison) */
static int nb_nouvelles = 0;

static gchar *WC_chemin(const char *nom)
{
    char c[512];
    WC_mp_chemin(c, sizeof c, nom);
    return g_strdup(c);
}

gchar *WC_surveillance_chemin_journal(void) { return WC_chemin("journal_audit.txt"); }

static void WC_prevenir(const char *action, int id, const char *details)
{
    GSList *l;
    for (l = ecouteurs; l != NULL; l = l->next) {
        WC_Ecouteur *e = l->data;
        e->WC_rappel(action, id, details, e->d);
    }
}

void WC_surveillance_noter(const char *action, int id, const char *details)
{
    gchar *j = WC_surveillance_chemin_journal(), *d;
    GDateTime *t = g_date_time_new_now_local();
    gchar *date = g_date_time_format(t, "%Y-%m-%d %H:%M:%S");
    FILE *f = fopen(j, "a");
    if (f != NULL) {
        d = g_strdup(details ? details : "");
        g_strdelimit(d, ";\n", ',');                             /* le ; separe les champs du journal */
        fprintf(f, "%s;%s;%s;%d;%s\n", date, g_get_user_name(), action, id, d);
        fclose(f);
        g_free(d);
    }
    g_free(date); g_date_time_unref(t); g_free(j);
}

void WC_surveillance_annoncer(const char *action, int id, const char *details)
{
    WC_surveillance_noter(action, id, details);
    WC_prevenir(action, id, details);
}

static void WC_ecrire_sauvegarde(const gchar *WC_texte)
{
    gchar *dossier = WC_chemin("sauvegardes"), *nom, *fichier, **liste;
    GDateTime *t = g_date_time_new_now_local();
    int n;
    g_mkdir_with_parents(dossier, 0755);
    nom = g_date_time_format(t, "reservations_%Y%m%d_%H%M%S.txt");
    fichier = g_build_filename(dossier, nom, NULL);
    g_file_set_contents(fichier, WC_texte, -1, NULL);
    liste = WC_surveillance_sauvegardes();                          /* on ne garde que les 30 dernieres */
    for (n = 0; liste[n] != NULL; n++)
        if (n >= GARDER) { gchar *vieux = g_build_filename(dossier, liste[n], NULL); g_unlink(vieux); g_free(vieux); }
    g_strfreev(liste);
    g_free(nom); g_free(fichier); g_free(dossier); g_date_time_unref(t);
}

static void WC_changement(const char *action, int id, const char *details, void *d)
{
    WC_surveillance_noter(action, id, details);
    WC_prevenir(action, id, details);
    if (strcmp(action, "AJOUT") == 0) {                          /* un passager a qui on avait propose une place a reserve */
        const WC_MpResa *x = WC_mp_resa(nouvelles, nb_nouvelles, id);
        if (x != NULL && WC_mp_attente_changer(x->id_passager, x->id_vol, "SERVI"))
            WC_surveillance_noter("LISTE_ATTENTE", x->id_vol, "passager servi : il a reserve");
    }
    if (strcmp(action, "ANNULATION") == 0 || strcmp(action, "SUPPRESSION") == 0) {
        const WC_MpResa *ancienne = WC_mp_resa(resas, nb_resas, id);
        if (ancienne != NULL && strcmp(ancienne->statut, "ANNULEE") != 0) {
            int passager = WC_mp_attente_proposer(ancienne->id_vol);     /* une place vient de se liberer */
            if (passager > 0) {
                gchar *t = g_strdup_printf("place du vol %d proposee au passager %d (liste d'attente)", ancienne->id_vol, passager);
                gchar *p = g_strdup_printf("%d", passager);
                WC_surveillance_noter("LISTE_ATTENTE", ancienne->id_vol, t);
                WC_prevenir("PLACE_LIBEREE", ancienne->id_vol, p);
                g_free(t); g_free(p);
            }
        }
    }
}

static gboolean WC_verifier(gpointer d)
{
    gchar *fichier = WC_chemin("reservations.txt"), *nouveau = NULL;
    WC_MpResa *nr = NULL;
    int n;
    if (!g_file_get_contents(fichier, &nouveau, NULL, NULL)) { g_free(fichier); return TRUE; }
    g_free(fichier);
    if (contenu != NULL && strcmp(contenu, nouveau) == 0) { g_free(nouveau); return TRUE; }
    n = WC_mp_lire_resas(&nr);
    if (contenu != NULL) {
        WC_ecrire_sauvegarde(contenu);                              /* l'ANCIENNE version est mise de cote */
        nouvelles = nr; nb_nouvelles = n;
        WC_mp_audit_comparer(resas, nb_resas, nr, n, WC_changement, NULL);
    }
    g_free(contenu); free(resas);
    contenu = nouveau; resas = nr; nb_resas = n;
    return TRUE;
}

void WC_surveillance_demarrer(void)
{
    if (minuterie != 0) return;
    WC_verifier(NULL);                                              /* premiere lecture : rien a signaler */
    minuterie = g_timeout_add_seconds(2, WC_verifier, NULL);
}

void WC_surveillance_ecouter(WC_SurvRappel WC_rappel, gpointer d)
{
    WC_Ecouteur *e = g_new0(WC_Ecouteur, 1);
    e->WC_rappel = WC_rappel; e->d = d;
    ecouteurs = g_slist_append(ecouteurs, e);
}

void WC_surveillance_oublier(gpointer d)
{
    GSList *l = ecouteurs;
    while (l != NULL) {
        GSList *suiv = l->next;
        if (((WC_Ecouteur *) l->data)->d == d) { g_free(l->data); ecouteurs = g_slist_delete_link(ecouteurs, l); }
        l = suiv;
    }
}

gboolean WC_surveillance_sauvegarder(void)
{
    gchar *fichier = WC_chemin("reservations.txt"), *WC_texte = NULL;
    gboolean ok = g_file_get_contents(fichier, &WC_texte, NULL, NULL);
    if (ok) { WC_ecrire_sauvegarde(WC_texte); WC_surveillance_noter("SAUVEGARDE", 0, "sauvegarde manuelle"); }
    g_free(WC_texte); g_free(fichier);
    return ok;
}

static gint WC_plus_recent(gconstpointer a, gconstpointer b) { return strcmp(*(char *const *) b, *(char *const *) a); }

gchar **WC_surveillance_sauvegardes(void)
{
    gchar *dossier = WC_chemin("sauvegardes");
    GDir *d = g_dir_open(dossier, 0, NULL);
    GPtrArray *t = g_ptr_array_new();
    const char *nom;
    if (d != NULL) {
        while ((nom = g_dir_read_name(d)) != NULL)
            if (g_str_has_prefix(nom, "reservations_") && g_str_has_suffix(nom, ".txt")) g_ptr_array_add(t, g_strdup(nom));
        g_dir_close(d);
    }
    g_ptr_array_sort(t, WC_plus_recent);
    g_ptr_array_add(t, NULL);
    g_free(dossier);
    return (gchar **) g_ptr_array_free(t, FALSE);
}

gboolean WC_surveillance_restaurer(const char *nom)
{
    gchar *dossier = WC_chemin("sauvegardes"), *src = g_build_filename(dossier, nom, NULL), *dst = WC_chemin("reservations.txt"), *WC_texte = NULL;
    gboolean ok = FALSE;
    if (strchr(nom, '/') == NULL && g_file_get_contents(src, &WC_texte, NULL, NULL)) {
        WC_surveillance_sauvegarder();                               /* on garde aussi la version actuelle */
        ok = g_file_set_contents(dst, WC_texte, -1, NULL);
        if (ok) { WC_surveillance_noter("RESTAURATION", 0, nom); WC_prevenir("RESTAURATION", 0, nom); }
    }
    g_free(WC_texte); g_free(src); g_free(dst); g_free(dossier);
    return ok;
}
#undef GARDER

/* ======================================================= ancien WC_vue_tableau.c */
/*
 * vue_tableau.c — page admin « Tableau de bord » : indicateurs animes, 4 graphiques, export CSV et rapport PDF.
 * Les chiffres sont calcules a partir des fichiers data/ (ou CA_DONNEES).
 */
#include <stdlib.h>
#include <string.h>
#include <cairo-pdf.h>

#define NSEM 12
#define NMOIS 8
#define NDEST 6

typedef struct {
    int total, confirmees, annulees;
    double ca;
    WC_GPoint semaines[NSEM], mois[NMOIS], classes[3], dest[NDEST];
    char et_sem[NSEM][8], et_mois[NMOIS][8], et_dest[NDEST][48];
    int ndest;
} WC_Stats;

static time_t WC_date_max(const WC_MpResa *r, int n)
{
    time_t m = 0, t;
    int i;
    for (i = 0; i < n; i++) if ((t = WC_mp_temps(r[i].date)) != (time_t) -1 && t > m) m = t;
    return m ? m : time(NULL);
}

static void WC_vue_tableau_calculer(WC_Stats *s)
{
    WC_MpResa *r = NULL; WC_MpVol *v = NULL;
    int nr = WC_mp_lire_resas(&r), nv = WC_mp_lire_vols(&v), i, k;
    time_t fin = WC_date_max(r, nr), debut_sem;
    struct tm tf = *localtime(&fin);
    static const char *CL[3] = {"Economique", "Affaires", "Premiere"};
    struct { char ville[48]; int n; } villes[64];
    int nvilles = 0;
    memset(s, 0, sizeof *s);
    /* lundi de la derniere semaine */
    tf.tm_hour = 0; tf.tm_min = 0; tf.tm_sec = 0; tf.tm_mday -= (tf.tm_wday + 6) % 7; tf.tm_isdst = -1;
    debut_sem = mktime(&tf);
    for (k = 0; k < NSEM; k++) {
        time_t d = debut_sem - (time_t) (NSEM - 1 - k) * 7 * 86400;
        strftime(s->et_sem[k], sizeof s->et_sem[k], "%d/%m", localtime(&d));
        s->semaines[k].WC_etiquette = s->et_sem[k];
    }
    tf = *localtime(&fin);
    for (k = 0; k < NMOIS; k++) {
        struct tm m = tf;
        m.tm_mday = 1; m.tm_mon -= NMOIS - 1 - k; m.tm_isdst = -1;
        mktime(&m);
        strftime(s->et_mois[k], sizeof s->et_mois[k], "%m/%y", &m);
        s->mois[k].WC_etiquette = s->et_mois[k];
    }
    for (k = 0; k < 3; k++) s->classes[k].WC_etiquette = CL[k];
    for (i = 0; i < nr; i++) {
        time_t t = WC_mp_temps(r[i].date);
        int annulee = strcmp(r[i].statut, "ANNULEE") == 0;
        s->total++;
        if (annulee) { s->annulees++; continue; }
        s->confirmees++;
        s->ca += r[i].prix;
        for (k = 0; k < 3; k++) if (strcmp(r[i].classe, CL[k]) == 0) s->classes[k].valeur++;
        if (t != (time_t) -1) {
            double semaines = difftime(debut_sem + 7 * 86400, t) / (7 * 86400.0);
            struct tm tr = *localtime(&t);
            int ecart = (tf.tm_year - tr.tm_year) * 12 + tf.tm_mon - tr.tm_mon;
            if (semaines > 0 && semaines <= NSEM) s->semaines[NSEM - 1 - (int) (semaines - 1e-9)].valeur++;
            if (ecart >= 0 && ecart < NMOIS) s->mois[NMOIS - 1 - ecart].valeur += r[i].prix;
        }
        {
            const WC_MpVol *vol = WC_mp_vol(v, nv, r[i].id_vol);
            if (vol != NULL) {
                for (k = 0; k < nvilles && strcmp(villes[k].ville, vol->arrivee) != 0; k++) ;
                if (k == nvilles && nvilles < 64) { g_strlcpy(villes[nvilles].ville, vol->arrivee, 48); villes[nvilles++].n = 0; }
                if (k < 64) villes[k].n++;
            }
        }
    }
    for (s->ndest = 0; s->ndest < NDEST; s->ndest++) {               /* les destinations les plus reservees */
        int best = -1;
        for (k = 0; k < nvilles; k++) if (villes[k].n > 0 && (best < 0 || villes[k].n > villes[best].n)) best = k;
        if (best < 0) break;
        g_strlcpy(s->et_dest[s->ndest], villes[best].ville, sizeof s->et_dest[0]);
        s->dest[s->ndest].WC_etiquette = s->et_dest[s->ndest];
        s->dest[s->ndest].valeur = villes[best].n;
        villes[best].n = 0;
    }
    free(r); free(v);
}

static WC_Stats *WC_stats(GtkWidget *w) { return g_object_get_data(G_OBJECT(gtk_widget_get_toplevel(w)), "tb-stats"); }

static gboolean WC_vue_tableau_exposer(GtkWidget *w, GdkEventExpose *e, gpointer type)
{
    WC_Stats *s = WC_stats(w);
    cairo_t *cr = gdk_cairo_create(w->window);
    double lw = w->allocation.width, lh = w->allocation.height;
    WC_ui_source(cr, C_SURFACE, 1); cairo_paint(cr);
    if (s != NULL) {
        switch (GPOINTER_TO_INT(type)) {
            case 0: WC_gr_barres(cr, lw, lh, s->semaines, NSEM, "réservations"); break;
            case 1: WC_gr_anneau(cr, lw, lh, s->classes, 3); break;
            case 2: WC_gr_courbe(cr, lw, lh, s->mois, NMOIS, "DT"); break;
            default: WC_gr_barres_h(cr, lw, lh, s->dest, s->ndest); break;
        }
    }
    cairo_destroy(cr);
    return TRUE;
}

static void WC_actualiser(GtkWidget *x, GtkWidget *fen)
{
    WC_Stats *s = WC_stats(fen);
    char t[160];
    WC_vue_tableau_calculer(s);
    WC_anim_compteur(WC_pw(fen, "WC_adm_chiffre_ia_tb_res"), s->total, "");
    WC_anim_compteur(WC_pw(fen, "WC_adm_chiffre_ia_tb_conf"), s->confirmees, "");
    if (s->ca >= 1e6) WC_anim_compteur(WC_pw(fen, "WC_adm_chiffre_ia_tb_ca"), (int) (s->ca / 1000 + 0.5), " k");   /* en milliers au-dela d'un million */
    else WC_anim_compteur(WC_pw(fen, "WC_adm_chiffre_ia_tb_ca"), (int) (s->ca + 0.5), "");
    WC_anim_compteur(WC_pw(fen, "WC_adm_chiffre_ia_tb_annul"), s->total ? (int) (100.0 * s->annulees / s->total + 0.5) : 0, " %");
    g_snprintf(t, sizeof t, "Données : %s/  ·  %d réservations, dont %d annulées.", WC_mp_dossier(), s->total, s->annulees);
    WC_p_texte(fen, "WC_adm_t2_tb_etat", t);
    gtk_widget_queue_draw(WC_pw(fen, "WC_adm_dessin_semaines"));
    gtk_widget_queue_draw(WC_pw(fen, "WC_adm_dessin_classes"));
    gtk_widget_queue_draw(WC_pw(fen, "WC_adm_dessin_mois"));
    gtk_widget_queue_draw(WC_pw(fen, "WC_adm_dessin_destinations"));
}

/* ---- export CSV (separateur « ; », lisible par Excel / LibreOffice) ---- */
static void WC_exporter_csv(GtkWidget *x, GtkWidget *fen)
{
    WC_MpResa *r = NULL; WC_MpVol *v = NULL; WC_MpPassager *p = NULL;
    int nr = WC_mp_lire_resas(&r), nv = WC_mp_lire_vols(&v), np = WC_mp_lire_passagers(&p), i;
    char date[20], nom[64];
    gchar *ch, *m;
    FILE *f;
    time_t t = time(NULL);
    strftime(date, sizeof date, "%Y%m%d_%H%M", localtime(&t));
    g_snprintf(nom, sizeof nom, "reservations_%s.csv", date);
    ch = WC_p_export(nom);
    if ((f = fopen(ch, "w")) != NULL) {
        fprintf(f, "id;passager;nom;vol;trajet;depart;classe;siege;repas;pmr;bagages;prix;statut;date_reservation\n");
        for (i = 0; i < nr; i++) {
            const WC_MpVol *vol = WC_mp_vol(v, nv, r[i].id_vol);
            const WC_MpPassager *pa = WC_mp_passager(p, np, r[i].id_passager);
            fprintf(f, "%d;%d;%s %s;%d;%s - %s;%s;%s;%s;%d;%d;%d;%.2f;%s;%s\n", r[i].id, r[i].id_passager, pa ? pa->prenom : "",
                    pa ? pa->nom : "", r[i].id_vol, vol ? vol->depart : "", vol ? vol->arrivee : "", vol ? vol->date_depart : "",
                    r[i].classe, r[i].siege, r[i].repas, r[i].pmr, r[i].bagages, r[i].prix, r[i].statut, r[i].date);
        }
        fclose(f);
        m = g_strdup_printf("Export CSV : %s (%d lignes)", ch, nr);
        WC_p_toast(fen, TRUE, m);
        g_free(m);
    } else WC_p_toast(fen, FALSE, "Impossible d'écrire dans exports/");
    g_free(ch); free(r); free(v); free(p);
}

/* ---- rapport PDF (A4) ---- */
static void WC_cadre(cairo_t *cr, const char *titre, double x, double y, double w, double h)
{
    WC_ui_source(cr, C_SURFACE2, 1); WC_ui_arrondi(cr, x, y, w, h, 10); cairo_fill(cr);
    WC_ui_source(cr, C_TITRE, 1);
    WC_ui_texte(cr, "DejaVu Sans Bold 9", titre, x + 12, y + 8, 0);
}

static void WC_exporter_pdf(GtkWidget *x, GtkWidget *fen)
{
    WC_Stats *s = WC_stats(fen);
    WC_MpResa *r = NULL;
    int nr, i;
    char date[32], nom[64], ligne[200], ca[40];
    gchar *ch, *m;
    cairo_surface_t *sf;
    cairo_t *cr;
    time_t t = time(NULL);
    WC_vue_tableau_calculer(s);
    strftime(date, sizeof date, "%Y%m%d_%H%M", localtime(&t));
    g_snprintf(nom, sizeof nom, "rapport_reservations_%s.pdf", date);
    ch = WC_p_export(nom);
    sf = cairo_pdf_surface_create(ch, 595, 842);
    cr = cairo_create(sf);
    WC_ui_source(cr, C_SURFACE, 1); cairo_paint(cr);
    WC_ui_source(cr, C_MARQUE, 1); cairo_rectangle(cr, 0, 0, 595, 70); cairo_fill(cr);
    WC_ui_texte(cr, "DejaVu Serif Bold 14", "<span foreground=\"#FFFFFF\">CARTHAGE AIRWAYS · Rapport des réservations</span>", 30, 18, 0);
    strftime(date, sizeof date, "%d/%m/%Y %H:%M", localtime(&t));
    g_snprintf(ligne, sizeof ligne, "<span foreground=\"#EBCC8C\">Généré le %s · données %s/</span>", date, WC_mp_dossier());
    WC_ui_texte(cr, "DejaVu Sans 8", ligne, 30, 46, 0);
    WC_ui_montant(s->ca, ca, sizeof ca);
    g_snprintf(ligne, sizeof ligne, "<b>%d</b> réservations · <b>%d</b> confirmées · CA <b>%s</b> · annulation <b>%d %%</b>",
               s->total, s->confirmees, ca, s->total ? (int) (100.0 * s->annulees / s->total + 0.5) : 0);
    WC_ui_source(cr, C_TEXTE, 1);
    WC_ui_texte(cr, "DejaVu Sans 10", ligne, 30, 86, 0);
    WC_cadre(cr, "Réservations par semaine", 30, 112, 262, 200);
    cairo_save(cr); cairo_translate(cr, 34, 130); WC_gr_barres(cr, 254, 176, s->semaines, NSEM, NULL); cairo_restore(cr);
    WC_cadre(cr, "Répartition par classe", 303, 112, 262, 200);
    cairo_save(cr); cairo_translate(cr, 307, 136); WC_gr_anneau(cr, 254, 160, s->classes, 3); cairo_restore(cr);
    WC_cadre(cr, "Chiffre d'affaires par mois (DT)", 30, 322, 262, 200);
    cairo_save(cr); cairo_translate(cr, 34, 340); WC_gr_courbe(cr, 254, 176, s->mois, NMOIS, NULL); cairo_restore(cr);
    WC_cadre(cr, "Destinations les plus réservées", 303, 322, 262, 200);
    cairo_save(cr); cairo_translate(cr, 307, 346); WC_gr_barres_h(cr, 254, 170, s->dest, s->ndest); cairo_restore(cr);
    WC_ui_source(cr, C_TEXTE, 1);
    WC_ui_texte(cr, "DejaVu Sans Bold 9", "Dernières réservations", 30, 536, 0);
    nr = WC_mp_lire_resas(&r);
    WC_ui_texte(cr, "DejaVu Sans Mono 7", "<b>ID      PASSAGER  VOL    CLASSE       SIÈGE  PRIX (DT)   STATUT      DATE</b>", 30, 556, 0);
    for (i = 0; i < 26 && i < nr; i++) {
        const WC_MpResa *x2 = &r[nr - 1 - i];
        gchar *esc;
        g_snprintf(ligne, sizeof ligne, "%-7d %-9d %-6d %-12s %-6s %9.2f   %-11s %s", x2->id, x2->id_passager, x2->id_vol, x2->classe,
                   x2->siege, x2->prix, x2->statut, x2->date);
        esc = g_markup_escape_text(ligne, -1);
        WC_ui_source(cr, C_TEXTE, 1);
        WC_ui_texte(cr, "DejaVu Sans Mono 7", esc, 30, 572 + i * 10, 0);
        g_free(esc);
    }
    free(r);
    cairo_destroy(cr);
    cairo_surface_finish(sf);
    m = cairo_surface_status(sf) == CAIRO_STATUS_SUCCESS
        ? g_strdup_printf("Rapport PDF : %s%s", ch, WC_theme_est_nuit() ? " (astuce : thème Jour pour un PDF à imprimer)" : "")
        : g_strdup("Échec du rapport PDF");
    WC_p_toast(fen, cairo_surface_status(sf) == CAIRO_STATUS_SUCCESS, m);
    cairo_surface_destroy(sf);
    g_free(m); g_free(ch);
}

static void WC_page_montree(GtkWidget *fen) { WC_actualiser(NULL, fen); }

void WC_tableau_brancher(GtkWidget *fen)
{
    static const char *dessins[] = {"WC_adm_dessin_semaines", "WC_adm_dessin_classes", "WC_adm_dessin_mois", "WC_adm_dessin_destinations"};
    int i;
    g_object_set_data_full(G_OBJECT(fen), "tb-stats", g_new0(WC_Stats, 1), g_free);
    for (i = 0; i < 4; i++)
        if (WC_pw(fen, dessins[i])) g_signal_connect(WC_pw(fen, dessins[i]), "expose-event", G_CALLBACK(WC_vue_tableau_exposer), GINT_TO_POINTER(i));
    WC_p_clic(fen, "WC_adm_btnp_tb_actualiser", G_CALLBACK(WC_actualiser), fen);
    WC_p_clic(fen, "WC_adm_btn_tb_csv", G_CALLBACK(WC_exporter_csv), fen);
    WC_p_clic(fen, "WC_adm_btn_tb_pdf", G_CALLBACK(WC_exporter_pdf), fen);
    WC_plus_quand_page(fen, 2, WC_page_montree);
}

void WC_tableau_exporter_csv(GtkWidget *fen) { WC_exporter_csv(NULL, fen); }
#undef NSEM
#undef NMOIS
#undef NDEST

/* ======================================================= ancien WC_vue_revenus.c */
/*
 * vue_revenus.c — page admin « Revenus et places » :
 *   surreservation conseillee par vol (risques d'annulation donnes par l'IA + loi de Poisson-binomiale),
 *   prix conseille (tarification dynamique : simple suggestion), liste d'attente et capacite des vols.
 */
#include <stdlib.h>
#include <string.h>

static void WC_revenus_recus(GtkWidget *fen, gchar **lignes, gpointer d)
{
    static const char *titres[] = {"Vol", "Trajet", "Départ", "Places", "Confirmées", "Annulations attendues", "Remplissage prévu",
                                   "Billets en plus", "Risque de débordement", "Prix officiel", "Prix conseillé"};
    GtkWidget *tv = WC_pw(fen, "WC_adm_table_rp_vols"), *sp = WC_pw(fen, "WC_adm_spin_rp_risque");
    GtkListStore *st;
    double seuil = (sp ? gtk_spin_button_get_value(GTK_SPIN_BUTTON(sp)) : 5.0) / 100.0;
    int i, nb = 0, total_plus = 0, passe;
    char etat[200];
    WC_ui_bouton_actif(WC_pw(fen, "WC_adm_btnp_rp_calculer"), TRUE);
    if (WC_py_erreur(fen, lignes, WC_pw(fen, "WC_adm_t2_rp_etat"))) return;
    st = WC_p_table(tv, titres, 11, TRUE);
    for (passe = 0; passe < 2; passe++)                                   /* vols a venir d'abord, vols partis ensuite */
    for (i = 0; lignes[i] != NULL; i++) {
        gchar **c = g_strsplit(lignes[i], "\t", 0);
        if (c[0] && strcmp(c[0], "F") == 0 && g_strv_length(c) >= 10 && (g_ascii_strtod(c[7], NULL) < 0) == passe) {
            int cap = atoi(c[4]), conf = atoi(c[5]), k = 0, n = 0, j;
            double prev = g_ascii_strtod(c[6], NULL), jours = g_ascii_strtod(c[7], NULL), prix = g_ascii_strtod(c[8], NULL);
            double attendues = 0, risque = 0, *p = NULL, remp;
            char sa[16], sr[16], sk[16], sd[16], spo[24], spc[24], scap[16], sconf[16];
            gchar **rs = c[9][0] ? g_strsplit(c[9], ",", 0) : g_new0(gchar *, 1);
            n = (int) g_strv_length(rs);
            p = g_new0(double, n + 1);
            for (j = 0; j < n; j++) { p[j] = g_ascii_strtod(rs[j], NULL); attendues += p[j]; }
            remp = MAX(prev, cap > 0 ? (double) conf / cap : 0);
            g_snprintf(scap, sizeof scap, "%d", cap);
            g_snprintf(sconf, sizeof sconf, "%d", conf);
            g_snprintf(sa, sizeof sa, "%.1f", attendues);
            g_snprintf(sr, sizeof sr, "%.0f %%", 100 * prev);
            WC_ui_montant(prix, spo, sizeof spo);
            if (jours < 0) {
                g_strlcpy(sk, "vol parti", sizeof sk); sd[0] = '\0'; g_strlcpy(spc, "—", sizeof spc);
            } else {
                k = WC_mp_surreservation(p, n, cap, seuil, &risque);
                total_plus += k; nb++;
                g_snprintf(sk, sizeof sk, "+%d", k);
                g_snprintf(sd, sizeof sd, "%.1f %%", 100 * risque);
                WC_ui_montant(WC_mp_prix_conseille(prix, remp, jours), spc, sizeof spc);
            }
            WC_p_ligne(st, 11, c[1], c[2], c[3], scap, sconf, sa, sr, sk, sd, spo, spc,
                    WC_theme_couleur(jours < 0 ? C_TEXTE3 : (remp >= 0.85 ? C_ERREUR : (remp >= 0.6 ? C_OR : C_SUCCES))));
            g_strfreev(rs); g_free(p);
        }
        g_strfreev(c);
    }
    g_snprintf(etat, sizeof etat, "%d vol(s) à venir analysé(s) : %d billet(s) vendables en plus au total, risque de débordement ≤ %.0f %% par vol.",
               nb, total_plus, 100 * seuil);
    WC_p_texte(fen, "WC_adm_t2_rp_etat", etat);
}

static void WC_vue_revenus_calculer(GtkWidget *b, GtkWidget *fen)
{
    const char *args[] = {"revenus", NULL};
    WC_p_texte(fen, "WC_adm_t2_rp_etat", "Calcul en cours (risques d'annulation et remplissage prévus par l'IA)…");
    if (WC_py_lancer(fen, args, WC_revenus_recus, NULL)) WC_ui_bouton_actif(WC_pw(fen, "WC_adm_btnp_rp_calculer"), FALSE);
}

/* ---- liste d'attente ---- */
static void WC_vue_revenus_attente_remplir(GtkWidget *fen)
{
    static const char *titres[] = {"Passager", "Vol", "Nom", "Inscrit le", "Statut", "Position"};
    WC_MpAttente *a = NULL; WC_MpPassager *p = NULL;
    int n = WC_mp_attente_lire(&a), np = WC_mp_lire_passagers(&p), i;
    GtkListStore *st = WC_p_table(WC_pw(fen, "WC_adm_table_rp_attente"), titres, 6, TRUE);
    for (i = 0; i < n; i++) {
        char sp[16], sv[16], nom[100], pos[16];
        const WC_MpPassager *pa = WC_mp_passager(p, np, a[i].id_passager);
        int WC_position = WC_mp_attente_position(a[i].id_passager, a[i].id_vol);
        g_snprintf(sp, sizeof sp, "%d", a[i].id_passager);
        g_snprintf(sv, sizeof sv, "%d", a[i].id_vol);
        g_snprintf(nom, sizeof nom, "%s %s", pa ? pa->prenom : "", pa ? pa->nom : "");
        g_snprintf(pos, sizeof pos, WC_position ? "%d" : "—", WC_position);
        WC_p_ligne(st, 6, sp, sv, nom, a[i].date, a[i].statut, pos,
                WC_theme_couleur(strcmp(a[i].statut, "PROPOSE") == 0 ? C_OR : (strcmp(a[i].statut, "EN_ATTENTE") == 0 ? C_TEXTE : C_TEXTE3)));
    }
    free(a); free(p);
}

static gboolean WC_selection_attente(GtkWidget *fen, int *passager, int *vol)
{
    GtkWidget *tv = WC_pw(fen, "WC_adm_table_rp_attente");
    gchar *v = WC_p_texte_selection(tv, 1);
    *passager = WC_p_id_selection(tv);
    *vol = v ? atoi(v) : 0;
    g_free(v);
    if (*passager <= 0 || *vol <= 0) { WC_p_toast(fen, FALSE, "Choisissez une ligne de la liste d'attente"); return FALSE; }
    return TRUE;
}

static void WC_proposer(GtkWidget *b, GtkWidget *fen)
{
    int p, v, qui;
    char t[160];
    if (!WC_selection_attente(fen, &p, &v)) return;
    qui = WC_mp_attente_proposer(v);
    if (qui > 0) {
        g_snprintf(t, sizeof t, "%d", qui);
        WC_surveillance_annoncer("PLACE_LIBEREE", v, t);
        g_snprintf(t, sizeof t, "Place du vol %d proposée au passager %d", v, qui);
        WC_p_toast(fen, TRUE, t);
    } else WC_p_toast(fen, FALSE, "Personne n'est en attente sur ce vol");
    WC_vue_revenus_attente_remplir(fen);
}

static void WC_changer(GtkWidget *fen, const char *statut, const char *message)
{
    int p, v;
    if (!WC_selection_attente(fen, &p, &v)) return;
    if (WC_mp_attente_changer(p, v, statut)) { WC_surveillance_noter("LISTE_ATTENTE", v, message); WC_p_toast(fen, TRUE, message); }
    WC_vue_revenus_attente_remplir(fen);
}

static void WC_servi(GtkWidget *b, GtkWidget *fen) { WC_changer(fen, "SERVI", "Passager marqué servi"); }
static void WC_retirer(GtkWidget *b, GtkWidget *fen) { WC_changer(fen, "RETIRE", "Passager retiré de la liste d'attente"); }

/* ---- capacite d'un vol (data/capacites.txt) ---- */
static void WC_capacite(GtkWidget *b, GtkWidget *fen)
{
    GtkWidget *e = WC_pw(fen, "WC_adm_entree_rp_vol"), *sp = WC_pw(fen, "WC_adm_spin_rp_places");
    int vol = e ? atoi(gtk_entry_get_text(GTK_ENTRY(e))) : 0, places = sp ? gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(sp)) : 120;
    char ch[512], ligne[128], t[160];
    GString *nouveau = g_string_new("");
    FILE *f;
    if (vol <= 0) { WC_p_toast(fen, FALSE, "Indiquez le numéro du vol"); g_string_free(nouveau, TRUE); return; }
    WC_mp_chemin(ch, sizeof ch, "capacites.txt");
    if ((f = fopen(ch, "r")) != NULL) {
        while (fgets(ligne, sizeof ligne, f) != NULL) if (atoi(ligne) != vol) g_string_append(nouveau, ligne);
        fclose(f);
    }
    g_string_append_printf(nouveau, "%d;%d\n", vol, places);
    if (g_file_set_contents(ch, nouveau->str, -1, NULL)) {
        g_snprintf(t, sizeof t, "Vol %d : %d places", vol, places);
        WC_surveillance_noter("CAPACITE", vol, t);
        WC_p_toast(fen, TRUE, t);
    } else WC_p_toast(fen, FALSE, "Impossible d'écrire capacites.txt");
    g_string_free(nouveau, TRUE);
}

static void WC_vue_revenus_evenement(const char *action, int id, const char *details, gpointer fen)
{
    WC_vue_revenus_attente_remplir(fen);
    if (strcmp(action, "PLACE_LIBEREE") == 0) {
        gchar *t = g_strdup_printf("Place libérée sur le vol %d : proposée au passager %s (liste d'attente)", id, details);
        WC_p_toast(fen, TRUE, t);
        g_free(t);
    }
}

static void WC_vue_revenus_oublier(GtkWidget *fen, gpointer d) { WC_surveillance_oublier(fen); }
static void WC_vue_revenus_montree(GtkWidget *fen) { WC_vue_revenus_attente_remplir(fen); }

void WC_revenus_brancher(GtkWidget *fen)
{
    WC_p_clic(fen, "WC_adm_btnp_rp_calculer", G_CALLBACK(WC_vue_revenus_calculer), fen);
    WC_p_clic(fen, "WC_adm_btnp_rp_proposer", G_CALLBACK(WC_proposer), fen);
    WC_p_clic(fen, "WC_adm_btn_rp_servi", G_CALLBACK(WC_servi), fen);
    WC_p_clic(fen, "WC_adm_btnd_rp_retirer", G_CALLBACK(WC_retirer), fen);
    WC_p_clic(fen, "WC_adm_btn_rp_capacite", G_CALLBACK(WC_capacite), fen);
    WC_surveillance_ecouter(WC_vue_revenus_evenement, fen);
    g_signal_connect(fen, "destroy", G_CALLBACK(WC_vue_revenus_oublier), NULL);
    WC_plus_quand_page(fen, 3, WC_vue_revenus_montree);
    WC_vue_revenus_attente_remplir(fen);
}

/* ======================================================= ancien WC_vue_journal.c */
/*
 * vue_journal.c — page admin « Journal et sauvegardes » : journal d'audit, sauvegardes automatiques, restauration.
 */
#include <stdlib.h>
#include <string.h>

static int WC_couleur_action(const char *a)
{
    if (strcmp(a, "ANNULATION") == 0 || strcmp(a, "SUPPRESSION") == 0) return C_ERREUR;
    if (strcmp(a, "AJOUT") == 0) return C_SUCCES;
    if (strcmp(a, "MODIFICATION") == 0) return C_OR;
    if (strcmp(a, "RESTAURATION") == 0 || strcmp(a, "LISTE_ATTENTE") == 0) return C_ACCENT;
    return C_TEXTE2;
}

static void WC_remplir(GtkWidget *x, GtkWidget *fen)
{
    static const char *t_audit[] = {"Date", "Utilisateur", "Action", "N°", "Détails"};
    static const char *t_sauv[] = {"Fichier", "Date", "Réservations"};
    gchar *j = WC_surveillance_chemin_journal(), *WC_texte = NULL, **lignes, **sv, *dossier;
    GtkListStore *st = WC_p_table(WC_pw(fen, "WC_adm_table_jo_audit"), t_audit, 5, TRUE);
    int i, n, montrees = 0;
    char ch[512];
    if (g_file_get_contents(j, &WC_texte, NULL, NULL)) {
        lignes = g_strsplit(WC_texte, "\n", -1);
        n = (int) g_strv_length(lignes);
        for (i = n - 1; i >= 0 && montrees < 500; i--) {                 /* les plus recents en haut */
            gchar **c = g_strsplit(lignes[i], ";", 5);
            if (g_strv_length(c) == 5) { WC_p_ligne(st, 5, c[0], c[1], c[2], c[3], c[4], WC_theme_couleur(WC_couleur_action(c[2]))); montrees++; }
            g_strfreev(c);
        }
        g_strfreev(lignes);
    }
    g_free(WC_texte); g_free(j);
    st = WC_p_table(WC_pw(fen, "WC_adm_table_jo_sauv"), t_sauv, 3, FALSE);
    sv = WC_surveillance_sauvegardes();
    WC_mp_chemin(ch, sizeof ch, "sauvegardes");
    dossier = g_strdup(ch);
    for (i = 0; sv[i] != NULL; i++) {
        gchar *f = g_build_filename(dossier, sv[i], NULL), *contenu = NULL, date[24] = "", nb[16] = "?";
        int a, mo, jo, h, mi, s;
        if (sscanf(sv[i], "reservations_%4d%2d%2d_%2d%2d%2d", &a, &mo, &jo, &h, &mi, &s) == 6)
            g_snprintf(date, sizeof date, "%02d/%02d/%04d %02d:%02d:%02d", jo, mo, a, h, mi, s);
        if (g_file_get_contents(f, &contenu, NULL, NULL)) {
            int k, l = 0;
            for (k = 0; contenu[k]; k++) if (contenu[k] == '\n') l++;
            g_snprintf(nb, sizeof nb, "%d", l);
        }
        WC_p_ligne(st, 3, sv[i], date, nb);
        g_free(contenu); g_free(f);
    }
    g_strfreev(sv); g_free(dossier);
}

static void WC_sauvegarder(GtkWidget *b, GtkWidget *fen)
{
    WC_p_toast(fen, WC_surveillance_sauvegarder(), "Sauvegarde enregistrée dans data/sauvegardes");
    WC_remplir(NULL, fen);
}

static void WC_restaurer(GtkWidget *b, GtkWidget *fen)
{
    gchar *nom = WC_p_texte_selection(WC_pw(fen, "WC_adm_table_jo_sauv"), 0), *q;
    if (nom == NULL) { WC_p_toast(fen, FALSE, "Choisissez une sauvegarde dans la liste"); return; }
    q = g_strdup_printf("Remplacer le fichier des réservations par la sauvegarde « %s » ?\n"
                        "La version actuelle est d'abord sauvegardée : vous pourrez revenir en arrière.", nom);
    if (WC_p_confirmer(fen, q)) {
        if (WC_surveillance_restaurer(nom)) {
            GtkWidget *actu = WC_pw(fen, "WC_adm_btnf_btn_actualiser");          /* recharge le tableau de la page Reservations */
            if (actu) gtk_button_clicked(GTK_BUTTON(actu));
            WC_p_toast(fen, TRUE, "Sauvegarde restaurée");
        } else WC_p_toast(fen, FALSE, "Échec de la restauration");
        WC_remplir(NULL, fen);
    }
    g_free(q); g_free(nom);
}

static void WC_vue_journal_evenement(const char *action, int id, const char *details, gpointer fen) { WC_remplir(NULL, fen); }
static void WC_vue_journal_montree(GtkWidget *fen) { WC_remplir(NULL, fen); }

void WC_journal_brancher(GtkWidget *fen)
{
    WC_p_clic(fen, "WC_adm_btnf_jo_actualiser", G_CALLBACK(WC_remplir), fen);
    WC_p_clic(fen, "WC_adm_btn_jo_sauvegarder", G_CALLBACK(WC_sauvegarder), fen);
    WC_p_clic(fen, "WC_adm_btnd_jo_restaurer", G_CALLBACK(WC_restaurer), fen);
    WC_surveillance_ecouter(WC_vue_journal_evenement, fen);          /* retire a la fermeture par vue_revenus.c (meme fenetre) */
    WC_plus_quand_page(fen, 4, WC_vue_journal_montree);
}

/* ======================================================= ancien WC_vue_ia_plus.c */
/*
 * vue_ia_plus.c — complements de la page admin « Analyse IA » :
 *   - IA explicable : double-clic sur une reservation du tableau des risques -> les facteurs qui expliquent le risque ;
 *   - carte de fraude : ACP en 2D, alertes en rouge ;
 *   - apprentissage continu : re-entrainement avec les vraies reservations, historique des AUC.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int id; double x, y; gboolean alerte; char raison[64]; } WC_PointCarte;
typedef struct { WC_PointCarte *p; int n; int variance; int survol; } WC_Carte;

/* ------------------------------------------------------------------ IA explicable */

static gboolean WC_barres_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    gchar **lignes = g_object_get_data(G_OBJECT(w), "lignes");
    cairo_t *cr = gdk_cairo_create(w->window);
    double lw = w->allocation.width, milieu = lw * 0.62, echelle = 0, y = 8;
    int i;
    WC_ui_source(cr, C_SURFACE, 1); cairo_paint(cr);
    for (i = 0; lignes && lignes[i]; i++)
        if (g_str_has_prefix(lignes[i], "facteur\t")) {
            gchar **c = g_strsplit(lignes[i], "\t", 4);
            if (c[3]) echelle = MAX(echelle, fabs(g_ascii_strtod(c[3], NULL)));
            g_strfreev(c);
        }
    echelle = echelle > 0 ? (lw - milieu - 95) / echelle : 1;
    for (i = 0; lignes && lignes[i]; i++) {
        gchar **c;
        double v, bw;
        gchar *t;
        if (!g_str_has_prefix(lignes[i], "facteur\t")) continue;
        c = g_strsplit(lignes[i], "\t", 4);
        if (g_strv_length(c) < 4) { g_strfreev(c); continue; }
        v = g_ascii_strtod(c[3], NULL);
        bw = fabs(v) * echelle;
        t = g_markup_printf_escaped("%s <span size=\"small\">(valeur : %s)</span>", c[1], c[2]);
        WC_ui_source(cr, C_TEXTE, 1);
        WC_ui_texte(cr, "DejaVu Sans 9", t, milieu - 12, y + 3, 1);
        g_free(t);
        WC_ui_source(cr, v >= 0 ? C_ERREUR : C_SUCCES, 0.9);
        WC_ui_arrondi(cr, milieu, y, MAX(bw, 3), 20, 5); cairo_fill(cr);
        t = g_strdup_printf("%+.1f pts", v);
        WC_ui_texte(cr, "DejaVu Sans Bold 9", t, milieu + bw + 8, y + 3, 0);
        g_free(t);
        y += 32;
        g_strfreev(c);
    }
    cairo_destroy(cr);
    return TRUE;
}

static void WC_liberer_lignes(gpointer l) { g_strfreev(l); }

static void WC_explication_recue(GtkWidget *fen, gchar **lignes, gpointer d)
{
    GtkWidget *dlg, *boite, *zone, *intro, *note, *b;
    const char *r = WC_py_champ(lignes, "risque"), *rl = WC_py_champ(lignes, "risque_lineaire"), *moy = WC_py_champ(lignes, "moyenne");
    gchar *t;
    if (WC_py_erreur(fen, lignes, NULL)) return;
    t = g_strdup_printf("Pourquoi la réservation %d a un risque d'annulation de %s %% ?", GPOINTER_TO_INT(d), r ? r : "?");
    boite = WC_p_dialogue(fen, t, 720, 380, &dlg);
    g_free(t);
    t = g_strdup_printf("Modèle principal (gradient boosting) : %s %%.  Modèle explicable (régression logistique) : %s %%.  "
                        "Réservation moyenne : %s %%.", r ? r : "?", rl ? rl : "?", moy ? moy : "?");
    intro = gtk_label_new(t); g_free(t);
    gtk_widget_set_size_request(intro, 660, -1);
    gtk_widget_set_name(intro, "dlg_t2_intro");
    gtk_misc_set_alignment(GTK_MISC(intro), 0, 0.5);
    gtk_label_set_line_wrap(GTK_LABEL(intro), TRUE);
    gtk_box_pack_start(GTK_BOX(boite), intro, FALSE, FALSE, 0);
    zone = gtk_drawing_area_new();
    gtk_widget_set_size_request(zone, 660, 200);
    g_object_set_data_full(G_OBJECT(zone), "lignes", g_strdupv(lignes), WC_liberer_lignes);
    g_signal_connect(zone, "expose-event", G_CALLBACK(WC_barres_expose), NULL);
    gtk_box_pack_start(GTK_BOX(boite), zone, TRUE, TRUE, 0);
    note = gtk_label_new("En rouge : ce qui AUGMENTE le risque ; en vert : ce qui le DIMINUE. Chaque barre = combien de points de % "
                         "le risque perdrait si ce facteur prenait sa valeur moyenne.");
    gtk_widget_set_name(note, "dlg_t3_note");
    gtk_label_set_line_wrap(GTK_LABEL(note), TRUE);
    gtk_widget_set_size_request(note, 660, -1);
    gtk_misc_set_alignment(GTK_MISC(note), 0, 0.5);
    gtk_box_pack_start(GTK_BOX(boite), note, FALSE, FALSE, 0);
    b = WC_p_bouton("Fermer", "btnp");
    g_signal_connect_swapped(b, "clicked", G_CALLBACK(gtk_widget_destroy), dlg);
    gtk_box_pack_end(GTK_BOX(boite), WC_p_a_droite(b), FALSE, FALSE, 0);
    WC_ui_habiller(dlg);
    gtk_widget_show_all(dlg);
}

static void WC_ligne_activee(GtkTreeView *tv, GtkTreePath *WC_chemin, GtkTreeViewColumn *col, GtkWidget *fen)
{
    GtkTreeModel *m = gtk_tree_view_get_model(tv);
    GtkTreeIter it;
    char id[16];
    const char *args[] = {"expliquer", id, NULL};
    if (m == NULL || !gtk_tree_model_get_iter(m, &it, WC_chemin)) return;
    g_snprintf(id, sizeof id, "%d", WC_p_id_ligne(m, &it));
    WC_p_toast(fen, TRUE, "Calcul de l'explication…");
    WC_py_lancer(fen, args, WC_explication_recue, GINT_TO_POINTER(atoi(id)));
}

/* ------------------------------------------------------------------ carte de fraude (ACP) */

static int WC_cmp_double(const void *a, const void *b) { double x = *(const double *) a, y = *(const double *) b; return (x > y) - (x < y); }

/* bornes « robustes » (2e et 98e centiles, + 30 %) : quelques points extremes n'ecrasent pas la carte */
static void WC_limites(WC_Carte *c, double *x0, double *x1, double *y0, double *y1)
{
    double *xs = g_new(double, c->n), *ys = g_new(double, c->n), mx, my;
    int i, b, h;
    for (i = 0; i < c->n; i++) { xs[i] = c->p[i].x; ys[i] = c->p[i].y; }
    qsort(xs, c->n, sizeof(double), WC_cmp_double);
    qsort(ys, c->n, sizeof(double), WC_cmp_double);
    b = c->n * 2 / 100; h = c->n - 1 - b;
    mx = (xs[h] - xs[b]) * 0.3 + 1e-6; my = (ys[h] - ys[b]) * 0.3 + 1e-6;
    *x0 = xs[b] - mx; *x1 = xs[h] + mx; *y0 = ys[b] - my; *y1 = ys[h] + my;
    g_free(xs); g_free(ys);
}

static void WC_vers_ecran(WC_Carte *c, double w, double h, double x, double y, double *sx, double *sy)
{
    double x0, x1, y0, y1;
    WC_limites(c, &x0, &x1, &y0, &y1);
    *sx = 30 + CLAMP((x - x0) / (x1 - x0), 0, 1) * (w - 60);            /* les points tres eloignes restent au bord */
    *sy = h - 30 - CLAMP((y - y0) / (y1 - y0), 0, 1) * (h - 60);
}

static gboolean WC_carte_expose(GtkWidget *w, GdkEventExpose *e, gpointer d)
{
    WC_Carte *c = g_object_get_data(G_OBJECT(w), "carte");
    cairo_t *cr = gdk_cairo_create(w->window);
    double lw = w->allocation.width, lh = w->allocation.height, sx, sy;
    int i, pass;
    WC_ui_source(cr, C_SURFACE2, 1); WC_ui_arrondi(cr, 0, 0, lw, lh, 12); cairo_fill(cr);
    if (c == NULL || c->n == 0) {
        WC_ui_source(cr, C_TEXTE3, 1);
        WC_ui_texte(cr, "DejaVu Sans 9", "Cliquez sur « Dessiner la carte »", lw / 2, lh / 2, 2);
        cairo_destroy(cr); return TRUE;
    }
    for (pass = 0; pass < 2; pass++)                                      /* les alertes par-dessus */
        for (i = 0; i < c->n; i++) {
            if (c->p[i].alerte != pass) continue;
            WC_vers_ecran(c, lw, lh, c->p[i].x, c->p[i].y, &sx, &sy);
            WC_ui_source(cr, pass ? C_ERREUR : C_TEXTE3, pass ? 0.95 : 0.45);
            cairo_arc(cr, sx, sy, pass ? 5 : (c->n > 1000 ? 2 : 4), 0, 2 * G_PI); cairo_fill(cr);
        }
    if (c->survol >= 0) {
        gchar *t = g_markup_printf_escaped("<b>Réservation %d</b>  %s", c->p[c->survol].id,
                                           c->p[c->survol].alerte ? c->p[c->survol].raison : "normale");
        WC_vers_ecran(c, lw, lh, c->p[c->survol].x, c->p[c->survol].y, &sx, &sy);
        WC_ui_source(cr, C_ACCENT, 1); cairo_set_line_width(cr, 2); cairo_arc(cr, sx, sy, 8, 0, 2 * G_PI); cairo_stroke(cr);
        WC_ui_source(cr, C_TEXTE, 1);
        WC_ui_texte(cr, "DejaVu Sans 9", t, MIN(sx + 12, lw - 260), MAX(sy - 22, 4), 0);
        g_free(t);
    }
    {
        gchar *t = g_strdup_printf("%d réservations · %d %% de l'information gardée par l'ACP · points éloignés ramenés au bord", c->n, c->variance);
        WC_ui_source(cr, C_TEXTE2, 1);
        WC_ui_texte(cr, "DejaVu Sans 8", t, 12, 8, 0);
        g_free(t);
    }
    cairo_destroy(cr);
    return TRUE;
}

static gboolean WC_carte_survol(GtkWidget *w, GdkEventMotion *e, gpointer d)
{
    WC_Carte *c = g_object_get_data(G_OBJECT(w), "carte");
    double best = 144, sx, sy;
    int i, choix = -1;
    if (c == NULL) return FALSE;
    for (i = 0; i < c->n; i++) {
        double dd;
        WC_vers_ecran(c, w->allocation.width, w->allocation.height, c->p[i].x, c->p[i].y, &sx, &sy);
        dd = (sx - e->x) * (sx - e->x) + (sy - e->y) * (sy - e->y);
        if (dd < best) { best = dd; choix = i; }
    }
    if (choix != c->survol) { c->survol = choix; gtk_widget_queue_draw(w); }
    return TRUE;
}

static void WC_liberer_carte(gpointer d) { WC_Carte *c = d; g_free(c->p); g_free(c); }

static void WC_fraude_recue(GtkWidget *fen, gchar **lignes, gpointer d)
{
    GtkWidget *z = WC_pw(fen, "WC_adm_dessin_fraude");
    WC_Carte *c = g_new0(WC_Carte, 1);
    int i, cap = 64, alertes = 0;
    gchar *t;
    WC_ui_bouton_actif(WC_pw(fen, "WC_adm_btn_ia_fraude"), TRUE);
    if (WC_py_erreur(fen, lignes, NULL)) { g_free(c); return; }
    c->p = g_new0(WC_PointCarte, cap); c->survol = -1;
    for (i = 0; lignes[i] != NULL; i++) {
        gchar **x = g_strsplit(lignes[i], "\t", 5);
        if (x[0] && strcmp(x[0], "P") == 0 && g_strv_length(x) >= 4) {
            if (c->n == cap) { cap *= 2; c->p = g_renew(WC_PointCarte, c->p, cap); }
            c->p[c->n].id = atoi(x[1]);
            c->p[c->n].x = g_ascii_strtod(x[2], NULL);
            c->p[c->n].y = g_ascii_strtod(x[3], NULL);
            c->p[c->n].alerte = x[4] && x[4][0];
            g_strlcpy(c->p[c->n].raison, x[4] ? x[4] : "", sizeof c->p[0].raison);
            alertes += c->p[c->n].alerte;
            c->n++;
        } else if (x[0] && strcmp(x[0], "variance") == 0 && x[1]) c->variance = atoi(x[1]);
        g_strfreev(x);
    }
    g_object_set_data_full(G_OBJECT(z), "carte", c, WC_liberer_carte);
    gtk_widget_queue_draw(z);
    t = g_strdup_printf("Carte dessinée : %d réservations, %d alerte(s) en rouge", c->n, alertes);
    WC_p_toast(fen, TRUE, t);
    g_free(t);
}

static void WC_vue_ia_plus_dessiner_carte(GtkWidget *b, GtkWidget *fen)
{
    const char *args[] = {"fraude", NULL};
    if (WC_py_lancer(fen, args, WC_fraude_recue, NULL)) WC_ui_bouton_actif(b, FALSE);
}

/* ------------------------------------------------------------------ apprentissage continu */

static void WC_histo_recu(GtkWidget *fen, gchar **lignes, gpointer d)
{
    static const char *titres[] = {"Date", "Vraies réservations utilisées", "AUC (test synthétique)", "AUC de l'ancien modèle sur les vraies"};
    GtkListStore *st;
    int i;
    gchar *t;
    WC_ui_bouton_actif(WC_pw(fen, "WC_adm_btn_ia_reentrainer"), TRUE);
    if (WC_py_erreur(fen, lignes, NULL)) return;
    st = WC_p_table(WC_pw(fen, "WC_adm_table_ia_histo"), titres, 4, FALSE);
    for (i = 0; lignes[i] != NULL; i++) {
        gchar **c = g_strsplit(lignes[i], "\t", 5);
        if (c[0] && strcmp(c[0], "H") == 0 && g_strv_length(c) >= 5) WC_p_ligne(st, 4, c[1], c[2], c[3], c[4]);
        g_strfreev(c);
    }
    t = g_strdup_printf("Modèle ré-entraîné : AUC %s (avec %s vraies réservations au résultat connu)",
                        WC_py_champ(lignes, "auc") ? WC_py_champ(lignes, "auc") : "?", WC_py_champ(lignes, "reelles") ? WC_py_champ(lignes, "reelles") : "0");
    WC_p_toast(fen, TRUE, t);
    g_free(t);
}

static void WC_reentrainer(GtkWidget *b, GtkWidget *fen)
{
    const char *args[] = {"reentrainer", NULL};
    if (!WC_p_confirmer(fen, "Ré-entraîner le modèle d'annulation avec les données actuelles ? (environ 1 minute ; l'ancien modèle est archivé)"))
        return;
    WC_p_toast(fen, TRUE, "Ré-entraînement en cours…");
    if (WC_py_lancer(fen, args, WC_histo_recu, NULL)) WC_ui_bouton_actif(b, FALSE);
}

void WC_ia_plus_brancher(GtkWidget *fen)
{
    GtkWidget *tv = WC_pw(fen, "WC_adm_table_ia_res"), *z = WC_pw(fen, "WC_adm_dessin_fraude");
    if (tv) g_signal_connect(tv, "row-activated", G_CALLBACK(WC_ligne_activee), fen);
    if (z) {
        gtk_widget_add_events(z, GDK_POINTER_MOTION_MASK);
        g_signal_connect(z, "expose-event", G_CALLBACK(WC_carte_expose), NULL);
        g_signal_connect(z, "motion-notify-event", G_CALLBACK(WC_carte_survol), NULL);
    }
    WC_p_clic(fen, "WC_adm_btn_ia_fraude", G_CALLBACK(WC_vue_ia_plus_dessiner_carte), fen);
    WC_p_clic(fen, "WC_adm_btn_ia_reentrainer", G_CALLBACK(WC_reentrainer), fen);
}

/* ======================================================= ancien WC_vue_passager_plus.c */
/*
 * vue_passager_plus.c — nouveautes de la fenetre passager :
 *   plan de cabine, carte d'embarquement, liste d'attente, alertes de prix, calendrier des prix,
 *   assistant vocal (Vosk) et question libre au vrai petit LLM (llama.cpp).
 */
#include <stdlib.h>
#include <string.h>

typedef struct { int annee, mois; double prix[32]; double bas, haut; } WC_Calendrier;

static const char *MOIS[] = {"janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre",
                             "novembre", "décembre"};

static int WC_vol_choisi(GtkWidget *fen)
{
    int v = WC_p_id_selection(WC_pw(fen, "WC_esp_table_tree_vols"));
    if (v <= 0) WC_p_toast(fen, FALSE, "Choisissez d'abord un vol dans la liste");
    return v;
}

static int WC_resa_choisie(GtkWidget *fen)
{
    int r = WC_p_id_selection(WC_pw(fen, "WC_esp_table_tree_mes_reservations"));
    if (r <= 0) WC_p_toast(fen, FALSE, "Choisissez d'abord une réservation dans le tableau");
    return r;
}

static const char *WC_classe_combo(GtkWidget *zone)
{
    GList *f, *l;
    const char *r = NULL;
    if (zone == NULL) return NULL;
    f = gtk_container_get_children(GTK_CONTAINER(zone));
    for (l = f; l; l = l->next)
        if (GTK_IS_COMBO_BOX(l->data)) {
            gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(l->data));
            if (t) {
                gchar *m = g_utf8_strdown(t, -1);
                r = strstr(m, "aff") ? "Affaires" : (strstr(m, "prem") ? "Premiere" : "Economique");
                g_free(m); g_free(t);
            }
        }
    g_list_free(f);
    return r;
}

/* ------------------------------------------------------------------ plan de cabine + carte d'embarquement */

static void WC_plan_reserver(GtkWidget *b, GtkWidget *fen)
{
    int v = WC_vol_choisi(fen);
    if (v > 0) WC_cabine_choisir(fen, v, WC_classe_combo(WC_pw(fen, "WC_zone_client_classe")), 0, WC_pw(fen, "WC_entry_client_siege"));
}

static void WC_plan_changer(GtkWidget *b, GtkWidget *fen)
{
    int r = WC_resa_choisie(fen), n;
    WC_MpResa *t = NULL;
    const WC_MpResa *x;
    if (r <= 0) return;
    n = WC_mp_lire_resas(&t);
    if ((x = WC_mp_resa(t, n, r)) != NULL) WC_cabine_choisir(fen, x->id_vol, x->classe, x->id, WC_pw(fen, "WC_entry_client_nouveau_siege"));
    else WC_p_toast(fen, FALSE, "Réservation introuvable");
    free(t);
}

static void WC_ouvrir_billet(GtkWidget *b, GtkWidget *fen)
{
    int r = WC_resa_choisie(fen);
    if (r > 0) WC_billet_ouvrir(fen, r);
}

/* ------------------------------------------------------------------ liste d'attente */

static void WC_vue_passager_plus_attente_remplir(GtkWidget *fen)
{
    static const char *titres[] = {"Vol", "Trajet", "Départ", "Inscrit le", "Statut", "Position"};
    WC_MpAttente *a = NULL; WC_MpVol *v = NULL;
    int n = WC_mp_attente_lire(&a), nv = WC_mp_lire_vols(&v), i, moi = WC_p_passager(fen);
    GtkListStore *st = WC_p_table(WC_pw(fen, "WC_esp_table_attente"), titres, 6, TRUE);
    for (i = 0; i < n; i++) {
        const WC_MpVol *vol;
        char sv[16], tr[100], pos[16];
        int p;
        if (a[i].id_passager != moi || (strcmp(a[i].statut, "EN_ATTENTE") != 0 && strcmp(a[i].statut, "PROPOSE") != 0)) continue;
        vol = WC_mp_vol(v, nv, a[i].id_vol);
        p = WC_mp_attente_position(moi, a[i].id_vol);
        g_snprintf(sv, sizeof sv, "%d", a[i].id_vol);
        g_snprintf(tr, sizeof tr, "%s → %s", vol ? vol->depart : "?", vol ? vol->arrivee : "?");
        g_snprintf(pos, sizeof pos, "%d", p);
        WC_p_ligne(st, 6, sv, tr, vol ? vol->date_depart : "", a[i].date,
                strcmp(a[i].statut, "PROPOSE") == 0 ? "PLACE PROPOSÉE : réservez vite !" : "en attente", pos,
                WC_theme_couleur(strcmp(a[i].statut, "PROPOSE") == 0 ? C_SUCCES : C_TEXTE));
    }
    free(a); free(v);
}

static void WC_attente_inscrire(GtkWidget *b, GtkWidget *fen)
{
    int v = WC_vol_choisi(fen), moi = WC_p_passager(fen), nr, conf, cap, r;
    WC_MpResa *t = NULL;
    gchar *m;
    if (v <= 0) return;
    nr = WC_mp_lire_resas(&t);
    conf = WC_mp_confirmees(t, nr, v);
    cap = WC_mp_capacite(v);
    free(t);
    if (conf < cap) {
        m = g_strdup_printf("Il reste %d place(s) sur le vol %d : vous pouvez réserver directement.", cap - conf, v);
        WC_p_toast(fen, TRUE, m); g_free(m);
        return;
    }
    r = WC_mp_attente_ajouter(moi, v);
    if (r == 1) {
        m = g_strdup_printf("Vol complet : vous êtes n° %d sur la liste d'attente du vol %d", WC_mp_attente_position(moi, v), v);
        WC_surveillance_noter("LISTE_ATTENTE", v, m);
    } else m = g_strdup(r == 0 ? "Vous êtes déjà sur la liste d'attente de ce vol" : "Impossible d'écrire la liste d'attente");
    WC_p_toast(fen, r >= 0, m);
    g_free(m);
    WC_vue_passager_plus_attente_remplir(fen);
}

static void WC_attente_quitter(GtkWidget *b, GtkWidget *fen)
{
    int v = WC_p_id_selection(WC_pw(fen, "WC_esp_table_attente"));
    if (v <= 0) { WC_p_toast(fen, FALSE, "Choisissez une ligne"); return; }
    if (WC_mp_attente_changer(WC_p_passager(fen), v, "RETIRE")) WC_p_toast(fen, TRUE, "Vous avez quitté la liste d'attente");
    WC_vue_passager_plus_attente_remplir(fen);
}

/* ------------------------------------------------------------------ alertes de prix */

static double WC_prix_conseille_vol(const WC_MpVol *v, const WC_MpResa *r, int nr, double prevu)
{
    double remp = (double) WC_mp_confirmees(r, nr, v->id) / WC_mp_capacite(v->id);
    return WC_mp_prix_conseille(v->prix, MAX(remp, prevu), WC_mp_jours_avant(v->date_depart, time(NULL)));
}

static void WC_alertes_remplir(GtkWidget *fen, GHashTable *prevus)
{
    static const char *titres[] = {"Vol", "Trajet", "Départ", "Prix officiel", "Conseillé au début", "Conseillé maintenant", "Tendance", "Conseil"};
    WC_MpAlerte *a = NULL; WC_MpVol *v = NULL; WC_MpResa *r = NULL;
    int n = WC_mp_alertes_lire(&a), nv = WC_mp_lire_vols(&v), nr = WC_mp_lire_resas(&r), i, moi = WC_p_passager(fen);
    GtkListStore *st = WC_p_table(WC_pw(fen, "WC_esp_table_alertes"), titres, 8, TRUE);
    for (i = 0; i < n; i++) {
        const WC_MpVol *vol = WC_mp_vol(v, nv, a[i].id_vol);
        char sv[16], tr[100], po[24], pi[24], pm[24];
        double maintenant, jours, *prev;
        const char *tendance, *conseil;
        int couleur;
        if (a[i].id_passager != moi || vol == NULL) continue;
        prev = prevus ? g_hash_table_lookup(prevus, GINT_TO_POINTER(vol->id)) : NULL;
        maintenant = WC_prix_conseille_vol(vol, r, nr, prev ? *prev : 0);
        jours = WC_mp_jours_avant(vol->date_depart, time(NULL));
        if (maintenant < a[i].prix_initial - 0.5) { tendance = "↓ baisse"; couleur = C_SUCCES; }
        else if (maintenant > a[i].prix_initial + 0.5) { tendance = "↑ hausse"; couleur = C_ERREUR; }
        else { tendance = "= stable"; couleur = C_TEXTE2; }
        if (jours < 0) conseil = "vol parti";
        else if (maintenant > a[i].prix_initial + 0.5 || jours < 7 || (prev && *prev > 0.8)) conseil = "Réservez maintenant";
        else if (maintenant < a[i].prix_initial - 0.5 && jours > 21) conseil = "Vous pouvez attendre";
        else conseil = "Prix stable";
        g_snprintf(sv, sizeof sv, "%d", vol->id);
        g_snprintf(tr, sizeof tr, "%s → %s", vol->depart, vol->arrivee);
        WC_ui_montant(vol->prix, po, sizeof po);
        WC_ui_montant(a[i].prix_initial, pi, sizeof pi);
        WC_ui_montant(maintenant, pm, sizeof pm);
        WC_p_ligne(st, 8, sv, tr, vol->date_depart, po, pi, pm, tendance, conseil, WC_theme_couleur(couleur));
    }
    free(a); free(v); free(r);
}

static void WC_prevus_recus(GtkWidget *fen, gchar **lignes, gpointer d)
{
    GHashTable *h = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, g_free);
    int i;
    if (WC_py_champ(lignes, "erreur") == NULL)
        for (i = 0; lignes[i] != NULL; i++) {
            gchar **c = g_strsplit(lignes[i], "\t", 0);
            if (c[0] && strcmp(c[0], "F") == 0 && g_strv_length(c) >= 7) {
                double *p = g_new(double, 1);
                *p = g_ascii_strtod(c[6], NULL);
                g_hash_table_insert(h, GINT_TO_POINTER(atoi(c[1])), p);
            }
            g_strfreev(c);
        }
    WC_alertes_remplir(fen, h);
    g_hash_table_destroy(h);
}

static void WC_alerte_ajouter(GtkWidget *b, GtkWidget *fen)
{
    int v = WC_vol_choisi(fen), nv, nr, r;
    WC_MpVol *vols = NULL; WC_MpResa *res = NULL;
    const WC_MpVol *vol;
    char pc[24];
    gchar *m;
    if (v <= 0) return;
    nv = WC_mp_lire_vols(&vols); nr = WC_mp_lire_resas(&res);
    if ((vol = WC_mp_vol(vols, nv, v)) == NULL) { WC_p_toast(fen, FALSE, "Vol introuvable"); free(vols); free(res); return; }
    r = WC_mp_alerte_ajouter(WC_p_passager(fen), v, WC_prix_conseille_vol(vol, res, nr, 0));
    WC_ui_montant(WC_prix_conseille_vol(vol, res, nr, 0), pc, sizeof pc);
    m = r == 1 ? g_strdup_printf("Prix du vol %d surveillé (prix conseillé actuel : %s). Voir « Prix et alertes ».", v, pc)
               : g_strdup(r == 0 ? "Ce vol est déjà surveillé" : "Impossible d'enregistrer l'alerte");
    WC_p_toast(fen, r >= 0, m);
    g_free(m); free(vols); free(res);
    WC_alertes_remplir(fen, NULL);
}

static void WC_alerte_retirer(GtkWidget *b, GtkWidget *fen)
{
    int v = WC_p_id_selection(WC_pw(fen, "WC_esp_table_alertes"));
    if (v <= 0) { WC_p_toast(fen, FALSE, "Choisissez une alerte"); return; }
    WC_mp_alerte_retirer(WC_p_passager(fen), v);
    WC_p_toast(fen, TRUE, "Alerte retirée");
    WC_alertes_remplir(fen, NULL);
}

static void WC_verifier_baisses(GtkWidget *fen)
{
    WC_MpAlerte *a = NULL; WC_MpVol *v = NULL; WC_MpResa *r = NULL;
    int n = WC_mp_alertes_lire(&a), nv = WC_mp_lire_vols(&v), nr = WC_mp_lire_resas(&r), i;
    for (i = 0; i < n; i++) {
        const WC_MpVol *vol = WC_mp_vol(v, nv, a[i].id_vol);
        if (a[i].id_passager == WC_p_passager(fen) && vol && WC_prix_conseille_vol(vol, r, nr, 0) < a[i].prix_initial * 0.95) {
            gchar *m = g_strdup_printf("Bonne nouvelle : le prix conseillé du vol %d (%s → %s) a baissé !", vol->id, vol->depart, vol->arrivee);
            WC_p_toast(fen, TRUE, m);
            g_free(m);
            break;
        }
    }
    free(a); free(v); free(r);
}

/* ------------------------------------------------------------------ calendrier des prix */

static int WC_jours_dans_mois(int a, int m) { static const int J[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31}; return m == 2 && ((a % 4 == 0 && a % 100) || a % 400 == 0) ? 29 : J[m - 1]; }

static int WC_premier_jour(int a, int m)                                   /* 0 = lundi */
{
    struct tm t;
    memset(&t, 0, sizeof t);
    t.tm_year = a - 1900; t.tm_mon = m - 1; t.tm_mday = 1; t.tm_hour = 12; t.tm_isdst = -1;
    mktime(&t);
    return (t.tm_wday + 6) % 7;
}

static void WC_cal_calculer(GtkWidget *fen)
{
    WC_Calendrier *c = g_object_get_data(G_OBJECT(fen), "calendrier");
    WC_MpVol *v = NULL;
    int n = WC_mp_lire_vols(&v), j;
    GtkWidget *ed = WC_pw(fen, "WC_esp_entree_cal_depart"), *ea = WC_pw(fen, "WC_esp_entree_cal_arrivee");
    const char *dep = ed ? gtk_entry_get_text(GTK_ENTRY(ed)) : "", *arr = ea ? gtk_entry_get_text(GTK_ENTRY(ea)) : "";
    char t[64];
    c->bas = 1e9; c->haut = 0;
    for (j = 1; j <= WC_jours_dans_mois(c->annee, c->mois); j++) {
        c->prix[j] = WC_mp_prix_min_jour(v, n, dep, arr, c->annee, c->mois, j);
        if (c->prix[j] > 0) { c->bas = MIN(c->bas, c->prix[j]); c->haut = MAX(c->haut, c->prix[j]); }
    }
    free(v);
    g_snprintf(t, sizeof t, "%s %d", MOIS[c->mois - 1], c->annee);
    WC_p_texte(fen, "WC_esp_val_cal_mois", t);
    gtk_widget_queue_draw(WC_pw(fen, "WC_esp_dessin_calendrier"));
}

static void WC_cellule(WC_Calendrier *c, int j, double w, double *x, double *y, double *cw, double *ch)
{
    int pos = WC_premier_jour(c->annee, c->mois) + j - 1;
    *cw = (w - 20) / 7.0; *ch = 46;
    *x = 10 + (pos % 7) * *cw; *y = 34 + (pos / 7) * (*ch + 4);
}

static gboolean WC_cal_expose(GtkWidget *w, GdkEventExpose *e, GtkWidget *fen)
{
    static const char *J[] = {"LUN", "MAR", "MER", "JEU", "VEN", "SAM", "DIM"};
    WC_Calendrier *c = g_object_get_data(G_OBJECT(fen), "calendrier");
    cairo_t *cr = gdk_cairo_create(w->window);
    double lw = w->allocation.width, x, y, cw, ch;
    int j, i;
    WC_ui_source(cr, C_SURFACE, 1); cairo_paint(cr);
    WC_ui_source(cr, C_TEXTE2, 1);
    for (i = 0; i < 7; i++) WC_ui_texte(cr, "DejaVu Sans Bold 8", J[i], 10 + (lw - 20) / 7.0 * (i + 0.5), 14, 2);
    for (j = 1; j <= WC_jours_dans_mois(c->annee, c->mois); j++) {
        char t[32], p[128];
        int coul = C_SURFACE2;
        WC_cellule(c, j, lw, &x, &y, &cw, &ch);
        if (c->prix[j] > 0) {
            double r = c->haut > c->bas ? (c->prix[j] - c->bas) / (c->haut - c->bas) : 0;
            coul = r < 0.34 ? C_SUCCES_F : (r < 0.67 ? C_SELECTION : C_ERREUR_F);
        }
        WC_ui_source(cr, coul, 1); WC_ui_arrondi(cr, x + 3, y, cw - 6, ch, 9); cairo_fill(cr);
        g_snprintf(t, sizeof t, "%d", j);
        WC_ui_source(cr, C_TEXTE2, 1);
        WC_ui_texte(cr, "DejaVu Sans 8", t, x + 11, y + 5, 0);
        if (c->prix[j] > 0) {
            double r = c->haut > c->bas ? (c->prix[j] - c->bas) / (c->haut - c->bas) : 0;
            const char *col = WC_theme_couleur(r < 0.34 ? C_SUCCES : (r < 0.67 ? C_ACCENT : C_ERREUR));
            g_snprintf(p, sizeof p, "<span foreground=\"%s\"><b>%.0f DT</b></span>", col, c->prix[j]);
            WC_ui_texte(cr, "DejaVu Sans 9", p, x + cw / 2, y + 30, 2);
        }
    }
    cairo_destroy(cr);
    return TRUE;
}

static gboolean WC_cal_clic(GtkWidget *w, GdkEventButton *e, GtkWidget *fen)
{
    WC_Calendrier *c = g_object_get_data(G_OBJECT(fen), "calendrier");
    double x, y, cw, ch;
    int j;
    for (j = 1; j <= WC_jours_dans_mois(c->annee, c->mois); j++) {
        WC_cellule(c, j, w->allocation.width, &x, &y, &cw, &ch);
        if (e->x >= x && e->x <= x + cw && e->y >= y && e->y <= y + ch) {
            char d[16];
            if (c->prix[j] <= 0) { WC_p_toast(fen, FALSE, "Aucun vol ce jour-là"); return TRUE; }
            g_snprintf(d, sizeof d, "%04d-%02d-%02d", c->annee, c->mois, j);
            WC_p_texte(fen, "WC_rech_depart", gtk_entry_get_text(GTK_ENTRY(WC_pw(fen, "WC_esp_entree_cal_depart"))));
            WC_p_texte(fen, "WC_rech_arrivee", gtk_entry_get_text(GTK_ENTRY(WC_pw(fen, "WC_esp_entree_cal_arrivee"))));
            WC_p_texte(fen, "WC_rech_date", d);
            if (WC_pw(fen, "WC_esp_btnp_btn_client_rechercher_vol")) gtk_button_clicked(GTK_BUTTON(WC_pw(fen, "WC_esp_btnp_btn_client_rechercher_vol")));
            WC_p_page(fen, 0);
            return TRUE;
        }
    }
    return TRUE;
}

static void WC_cal_decaler(GtkWidget *fen, int d)
{
    WC_Calendrier *c = g_object_get_data(G_OBJECT(fen), "calendrier");
    c->mois += d;
    if (c->mois < 1) { c->mois = 12; c->annee--; }
    if (c->mois > 12) { c->mois = 1; c->annee++; }
    WC_cal_calculer(fen);
}
static void WC_cal_prec(GtkWidget *b, GtkWidget *fen) { WC_cal_decaler(fen, -1); }
static void WC_cal_suiv(GtkWidget *b, GtkWidget *fen) { WC_cal_decaler(fen, 1); }
static void WC_cal_villes(GtkEditable *e, GtkWidget *fen) { WC_cal_calculer(fen); }

static void WC_cal_initialiser(GtkWidget *fen)
{
    WC_Calendrier *c = g_new0(WC_Calendrier, 1);
    WC_MpVol *v = NULL;
    int n = WC_mp_lire_vols(&v), i;
    time_t maintenant = time(NULL), prochain = 0;
    struct tm t;
    for (i = 0; i < n; i++) {                                      /* on ouvre sur le mois du prochain vol */
        time_t d = WC_mp_temps(v[i].date_depart);
        if (d != (time_t) -1 && d >= maintenant && (prochain == 0 || d < prochain)) prochain = d;
    }
    free(v);
    t = *localtime(prochain ? &prochain : &maintenant);
    c->annee = t.tm_year + 1900; c->mois = t.tm_mon + 1;
    g_object_set_data_full(G_OBJECT(fen), "calendrier", c, g_free);
}

/* ------------------------------------------------------------------ voix et LLM */

static void WC_vocal_recu(GtkWidget *fen, gchar **lignes, gpointer d)
{
    const char *t = WC_py_champ(lignes, "texte");
    GtkWidget *e = WC_pw(fen, "WC_esp_entree_ia");
    WC_ui_bouton_actif(WC_pw(fen, "WC_esp_btn_ia_vocal"), TRUE);
    if (WC_py_erreur(fen, lignes, WC_pw(fen, "WC_esp_val_ia_reponse"))) return;
    if (t == NULL || t[0] == '\0') { WC_p_toast(fen, FALSE, "Je n'ai rien entendu, réessayez"); return; }
    gtk_entry_set_text(GTK_ENTRY(e), t);
    g_signal_emit_by_name(e, "activate");                           /* comme si on appuyait sur Entree */
}

static void WC_parler(GtkWidget *b, GtkWidget *fen)
{
    const char *args[] = {"vocal", NULL};
    WC_p_toast(fen, TRUE, "Parlez maintenant (5 secondes)…");
    WC_p_texte(fen, "WC_esp_val_ia_reponse", "J'écoute… parlez maintenant (5 secondes)");
    if (WC_py_lancer(fen, args, WC_vocal_recu, NULL)) WC_ui_bouton_actif(b, FALSE);
}

static void WC_llm_recu(GtkWidget *fen, gchar **lignes, gpointer d)
{
    const char *r = WC_py_champ(lignes, "reponse");
    gchar *t;
    WC_ui_bouton_actif(WC_pw(fen, "WC_esp_btn_ia_llm"), TRUE);
    if (WC_py_erreur(fen, lignes, WC_pw(fen, "WC_esp_val_ia_reponse"))) return;
    t = (r && g_str_has_prefix(r, "Assistant")) ? g_strdup(r) : g_strconcat("LLM : ", r ? r : "", NULL);
    {
        gchar *propre = g_strcompress(t);                          /* « \n » -> retour a la ligne */
        WC_p_texte(fen, "WC_esp_val_ia_reponse", propre);
        g_free(propre);
    }
    g_free(t);
}

static void WC_question_llm(GtkWidget *b, GtkWidget *fen)
{
    GtkWidget *e = WC_pw(fen, "WC_esp_entree_ia");
    const char *q = e ? gtk_entry_get_text(GTK_ENTRY(e)) : "";
    const char *args[] = {"llm", q, NULL};
    if (q[0] == '\0') { WC_p_toast(fen, FALSE, "Écrivez votre question, par ex. : que se passe-t-il si je rate mon vol ?"); return; }
    WC_p_texte(fen, "WC_esp_val_ia_reponse", "Le petit LLM réfléchit… (jusqu'à une minute sur la machine virtuelle)");
    if (WC_py_lancer(fen, args, WC_llm_recu, NULL)) WC_ui_bouton_actif(b, FALSE);
}

/* ------------------------------------------------------------------ evenements et branchement */

static void WC_vue_passager_plus_evenement(const char *action, int id, const char *details, gpointer fen)
{
    if (strcmp(action, "PLACE_LIBEREE") == 0 && atoi(details) == WC_p_passager(fen)) {
        gchar *m = g_strdup_printf("Une place s'est libérée sur le vol %d ! Réservez vite.", id);
        WC_p_toast(fen, TRUE, m);
        g_free(m);
    }
    WC_vue_passager_plus_attente_remplir(fen);
}

static void WC_vue_passager_plus_oublier(GtkWidget *fen, gpointer d) { WC_surveillance_oublier(fen); }

static void WC_page_prix_montree(GtkWidget *fen)
{
    const char *args[] = {"revenus", NULL};
    WC_cal_calculer(fen);
    WC_vue_passager_plus_attente_remplir(fen);
    WC_alertes_remplir(fen, NULL);
    WC_py_lancer(fen, args, WC_prevus_recus, NULL);                         /* puis on affine avec la prevision IA */
}

void WC_passager_plus_brancher(GtkWidget *fen)
{
    GtkWidget *z = WC_pw(fen, "WC_esp_dessin_calendrier");
    WC_p_clic(fen, "WC_esp_btn_plan_cabine", G_CALLBACK(WC_plan_reserver), fen);
    WC_p_clic(fen, "WC_esp_btn_plan_cabine2", G_CALLBACK(WC_plan_changer), fen);
    WC_p_clic(fen, "WC_esp_btnp_billet", G_CALLBACK(WC_ouvrir_billet), fen);
    WC_p_clic(fen, "WC_esp_btn_liste_attente", G_CALLBACK(WC_attente_inscrire), fen);
    WC_p_clic(fen, "WC_esp_btnd_attente_retirer", G_CALLBACK(WC_attente_quitter), fen);
    WC_p_clic(fen, "WC_esp_btn_alerte_prix", G_CALLBACK(WC_alerte_ajouter), fen);
    WC_p_clic(fen, "WC_esp_btnd_alerte_retirer", G_CALLBACK(WC_alerte_retirer), fen);
    WC_p_clic(fen, "WC_esp_btn_cal_prec", G_CALLBACK(WC_cal_prec), fen);
    WC_p_clic(fen, "WC_esp_btn_cal_suiv", G_CALLBACK(WC_cal_suiv), fen);
    WC_p_clic(fen, "WC_esp_btn_ia_vocal", G_CALLBACK(WC_parler), fen);
    WC_p_clic(fen, "WC_esp_btn_ia_llm", G_CALLBACK(WC_question_llm), fen);
    WC_cal_initialiser(fen);
    if (z) {
        gtk_widget_add_events(z, GDK_BUTTON_PRESS_MASK);
        g_signal_connect(z, "expose-event", G_CALLBACK(WC_cal_expose), fen);
        g_signal_connect(z, "button-press-event", G_CALLBACK(WC_cal_clic), fen);
    }
    if (WC_pw(fen, "WC_esp_entree_cal_depart")) g_signal_connect(WC_pw(fen, "WC_esp_entree_cal_depart"), "changed", G_CALLBACK(WC_cal_villes), fen);
    if (WC_pw(fen, "WC_esp_entree_cal_arrivee")) g_signal_connect(WC_pw(fen, "WC_esp_entree_cal_arrivee"), "changed", G_CALLBACK(WC_cal_villes), fen);
    WC_surveillance_ecouter(WC_vue_passager_plus_evenement, fen);
    g_signal_connect(fen, "destroy", G_CALLBACK(WC_vue_passager_plus_oublier), NULL);
    WC_plus_quand_page(fen, 3, WC_page_prix_montree);
    WC_verifier_baisses(fen);
    WC_vue_passager_plus_attente_remplir(fen);
}

/* ======================================================= ancien WC_accessibilite.c */
/*
 * accessibilite.c — raccourcis clavier, taille du texte et aide (F1), sur les deux fenetres.
 *   (Ctrl+B menu, Ctrl+T theme et Ctrl+1..n pages sont deja geres par ui_shell.c)
 */
#include <string.h>
#include <gdk/gdkkeysyms.h>

static double echelle = 1.0;
static int dpi_base = 0;

static void WC_taille_texte(double facteur)
{
    GtkSettings *s = gtk_settings_get_default();
    if (dpi_base == 0) {
        g_object_get(s, "gtk-xft-dpi", &dpi_base, NULL);
        if (dpi_base <= 0) dpi_base = 96 * 1024;
    }
    echelle = facteur <= 0 ? 1.0 : CLAMP(echelle * facteur, 0.8, 1.6);
    g_object_set(s, "gtk-xft-dpi", (int) (dpi_base * echelle), NULL);    /* agrandit toutes les polices de l'application */
}

static void WC_aide(GtkWidget *fen, gboolean admin)
{
    GtkWidget *dlg, *boite = WC_p_dialogue(fen, "Raccourcis clavier et accessibilité", 560, 420, &dlg), *l, *b;
    const char *txt = admin
        ? "<b>F1</b>  cette aide\n<b>Ctrl+B</b>  replier / déplier le menu\n<b>Ctrl+T</b>  thème Jour / Nuit\n<b>Ctrl+1 … Ctrl+5</b>  aller à une page\n"
          "<b>Ctrl+F</b>  rechercher (filtres)\n<b>Ctrl+N</b>  vider le formulaire\n<b>Ctrl+R</b>  actualiser\n<b>Ctrl+E</b>  exporter les réservations (CSV)\n"
          "<b>Ctrl++  /  Ctrl+-  /  Ctrl+0</b>  agrandir / réduire / taille normale du texte\n\n"
          "Astuce : le thème Nuit offre un fort contraste ; double-clic sur une ligne du tableau des risques pour l'explication."
        : "<b>F1</b>  cette aide\n<b>Ctrl+B</b>  replier / déplier le menu\n<b>Ctrl+T</b>  thème Jour / Nuit\n<b>Ctrl+1 … Ctrl+4</b>  aller à une page\n"
          "<b>Ctrl+F</b>  rechercher un vol\n<b>Ctrl+N</b>  écrire à l'assistant\n<b>Ctrl+R</b>  actualiser mes réservations\n"
          "<b>Ctrl+P</b>  carte d'embarquement de la réservation choisie\n"
          "<b>Ctrl++  /  Ctrl+-  /  Ctrl+0</b>  agrandir / réduire / taille normale du texte\n\n"
          "Le bouton « Parler (micro) » de l'assistant permet de faire sa demande à la voix.";
    l = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(l), txt);
    gtk_misc_set_alignment(GTK_MISC(l), 0, 0);
    gtk_widget_set_name(l, "dlg_t2_aide");
    gtk_box_pack_start(GTK_BOX(boite), l, TRUE, TRUE, 0);
    b = WC_p_bouton("Fermer", "btnp");
    g_signal_connect_swapped(b, "clicked", G_CALLBACK(gtk_widget_destroy), dlg);
    gtk_box_pack_end(GTK_BOX(boite), WC_p_a_droite(b), FALSE, FALSE, 0);
    WC_ui_habiller(dlg);
    gtk_widget_show_all(dlg);
}

static void WC_focus(GtkWidget *fen, const char *nom, int WC_page)
{
    GtkWidget *w = WC_pw(fen, nom);
    if (WC_page >= 0) WC_p_page(fen, WC_page);
    if (w) gtk_widget_grab_focus(w);
}

static void WC_clic(GtkWidget *fen, const char *nom)
{
    GtkWidget *b = WC_pw(fen, nom);
    if (b) gtk_button_clicked(GTK_BUTTON(b));
}

static gboolean WC_touche(GtkWidget *fen, GdkEventKey *e, gpointer admin)
{
    gboolean ctrl = (e->state & GDK_CONTROL_MASK) != 0, a = GPOINTER_TO_INT(admin);
    if (e->keyval == GDK_F1) { WC_aide(fen, a); return TRUE; }
    if (!ctrl) return FALSE;
    switch (e->keyval) {
        case GDK_plus: case GDK_KP_Add: case GDK_equal: WC_taille_texte(1.1); return TRUE;
        case GDK_minus: case GDK_KP_Subtract: WC_taille_texte(1 / 1.1); return TRUE;
        case GDK_0: case GDK_KP_0: WC_taille_texte(0); return TRUE;
        case GDK_f: case GDK_F: WC_focus(fen, a ? "WC_filtre_id" : "WC_rech_depart", 0); return TRUE;
        case GDK_r: case GDK_R: WC_clic(fen, a ? "WC_adm_btnf_btn_actualiser" : "WC_esp_btnf_btn_client_actualiser"); return TRUE;
        case GDK_n: case GDK_N:
            if (a) { WC_clic(fen, "WC_adm_btnf_btn_vider"); WC_focus(fen, "WC_entry_passager", 0); }
            else WC_focus(fen, "WC_esp_entree_ia", 2);
            return TRUE;
        case GDK_e: case GDK_E: if (a) { WC_tableau_exporter_csv(fen); return TRUE; } return FALSE;
        case GDK_p: case GDK_P: if (!a) { WC_clic(fen, "WC_esp_btnp_billet"); return TRUE; } return FALSE;
        default: return FALSE;
    }
}

void WC_accessibilite_brancher(GtkWidget *fen, gboolean admin)
{
    g_signal_connect(fen, "key-press-event", G_CALLBACK(WC_touche), GINT_TO_POINTER(admin));
}

/* ======================================================= ancien WC_vue_plus.c */
/*
 * vue_plus.c — point d'entree des nouvelles fonctionnalites (appele par vue_admin.c et vue_client.c).
 */
#include <stdlib.h>
#include <string.h>

#define MAX_PAGES 8
typedef struct { void (*WC_rappel[MAX_PAGES])(GtkWidget *fen); } WC_Pages;

static void WC_page_changee(WC_Shell *s, int index)
{
    WC_Pages *p = g_object_get_data(G_OBJECT(s->fenetre), "plus-pages");
    if (p != NULL && index >= 0 && index < MAX_PAGES && p->WC_rappel[index] != NULL) p->WC_rappel[index](s->fenetre);
}

void WC_plus_quand_page(GtkWidget *fen, int index, void (*WC_rappel)(GtkWidget *fen))
{
    WC_Shell *s = WC_shell_de(fen);
    WC_Pages *p = g_object_get_data(G_OBJECT(fen), "plus-pages");
    if (p == NULL) { p = g_new0(WC_Pages, 1); g_object_set_data_full(G_OBJECT(fen), "plus-pages", p, g_free); }
    if (index >= 0 && index < MAX_PAGES) p->WC_rappel[index] = WC_rappel;
    if (s != NULL) s->WC_montree = WC_page_changee;
}

/* plan de cabine depuis le formulaire admin : vol saisi dans « ID vol » */
static void WC_plan_admin(GtkWidget *b, GtkWidget *fen)
{
    GtkWidget *ev = WC_pw(fen, "WC_entry_vol"), *ei = WC_pw(fen, "WC_entry_id");
    int vol = ev ? atoi(gtk_entry_get_text(GTK_ENTRY(ev))) : 0, id = ei ? atoi(gtk_entry_get_text(GTK_ENTRY(ei))) : 0;
    if (vol <= 0) { WC_p_toast(fen, FALSE, "Saisissez d'abord l'ID du vol"); return; }
    WC_cabine_choisir(fen, vol, NULL, id, WC_pw(fen, "WC_entry_siege"));
}

void WC_plus_brancher_admin(GtkWidget *fen)
{
    WC_surveillance_demarrer();
    WC_p_clic(fen, "WC_adm_btn_plan_cabine", G_CALLBACK(WC_plan_admin), fen);
    WC_tableau_brancher(fen);
    WC_revenus_brancher(fen);
    WC_journal_brancher(fen);
    WC_ia_plus_brancher(fen);
    WC_accessibilite_brancher(fen, TRUE);
}

void WC_plus_brancher_client(GtkWidget *fen, int idPassager)
{
    WC_surveillance_demarrer();
    WC_p_set_passager(fen, idPassager);
    WC_passager_plus_brancher(fen);
    WC_accessibilite_brancher(fen, FALSE);
}
#undef MAX_PAGES
