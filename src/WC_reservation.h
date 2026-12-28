/*
 * WC_reservation.h - module 3 Reservations (Carthage Airways), auteur : Wissam Chatti (WC_)
 * Fichier unique d'en-tete : reunit les anciens fichiers WC_vue_admin.h, WC_vue_client.h, WC_fenetres.h, WC_ui_theme.h, WC_ui_anim.h, WC_ui_shell.h, WC_vue_shell.h, WC_vue_ia.h, WC_vue_plus.h, WC_reservation.h, WC_integration_admin.h, WC_callbacks_admin.h, WC_outils.h, WC_filtres.h, WC_saisie.h, WC_intelligence.h, WC_integration_client.h, WC_callbacks_client.h, WC_carte.h, WC_metier_plus.h, WC_plus_commun.h, WC_graphiques.h, WC_cabine.h, WC_billet.h, WC_surveillance.h
 */
#ifndef WC_RESERVATION_UNIQUE_H
#define WC_RESERVATION_UNIQUE_H

/* ======================================================= ancien WC_vue_admin.h */
#ifndef VUE_ADMIN_H
#define VUE_ADMIN_H

/* Point d'entree pour l'equipe : a appeler apres l'authentification
   quand le role est "admin". Apres gtk_init(), avant gtk_main(). */
void WC_ouvrir_vue_admin(void);

#endif

/* ======================================================= ancien WC_vue_client.h */
#ifndef VUE_CLIENT_H
#define VUE_CLIENT_H

/* A appeler apres l'authentification (role passager).
   Retourne 1 si la fenetre est ouverte, 0 sinon. */
int WC_ouvrir_vue_client(int idPassager);

#endif

/* ======================================================= ancien WC_fenetres.h */
#ifndef FENETRES_H
#define FENETRES_H

#include <gtk/gtk.h>

/* A appeler une fois pour chaque fenetre ouverte. */
void WC_fenetre_ouverte(void);

/* Signal "destroy" : quitte gtk_main quand la derniere fenetre se ferme. */
void WC_fenetre_fermee(GtkWidget *w, gpointer donnees);

#endif

/* ======================================================= ancien WC_ui_theme.h */
/*
 * ui_theme.h — thème Jour / Nuit et « habillage » des widgets créés par Glade
 *
 * PRINCIPE
 *   Les fenêtres sont dessinées dans Glade avec des widgets ordinaires.
 *   Le RÔLE visuel d'un widget est le 2e mot de son nom Glade :
 *
 *       pas_btnp_enregistrer   →  rôle « btnp »  →  bouton principal (pilule bordeaux)
 *       pas_champ_nom          →  rôle « champ » →  boîte de saisie arrondie
 *       pas_carte_identite     →  rôle « carte » →  carte blanche avec ombre
 *
 *   ui_habiller(fenetre) parcourt la fenêtre une seule fois, juste après
 *   create_window_xxx(), et branche le bon dessin sur chaque widget.
 *   La liste complète des rôles est dans ui_theme.c (tableau ROLES).
 */
#ifndef UI_THEME_H
#define UI_THEME_H

#include <gtk/gtk.h>

enum {
    C_FOND, C_SURFACE, C_SURFACE2, C_CHAMP, C_LIGNE, C_TEXTE, C_TEXTE2, C_TEXTE3, C_TITRE, C_MARQUE,
    C_ACCENT, C_ACCENT_H, C_ACCENT_A, C_SUR_ACCENT, C_SELECTION, C_OR, C_SUCCES, C_SUCCES_F,
    C_ERREUR, C_ERREUR_F, C_SUR_ERREUR, C_ALT, C_N
};

/* ---- thème ---- */
void        WC_theme_init(gboolean nuit);
void        WC_theme_basculer(void);                    /* Jour <-> Nuit, sur toutes les fenêtres */
gboolean    WC_theme_est_nuit(void);
const char *WC_theme_couleur(int c);                    /* "#RRGGBB" de la palette en cours */
const char *WC_theme_couleur_niveau(int niveau);        /* couleur du texte Standard..Platinum */
void        WC_theme_ecouter(void (*WC_rappel)(void));     /* appelé après chaque bascule */
void        WC_theme_oublier(void (*WC_rappel)(void));

/* ---- dessin cairo (utilisé aussi par les modules) ---- */
void WC_ui_rgb(int c, double *r, double *g, double *b);
void WC_ui_source(cairo_t *cr, int c, double alpha);
void WC_ui_arrondi(cairo_t *cr, double x, double y, double w, double h, double r);
void WC_ui_ombre(cairo_t *cr, double x, double y, double w, double h, double r, int force);
void WC_ui_texte(cairo_t *cr, const char *police, const char *markup, double x, double y, int aligne); /* 0 g, 1 d, 2 centre */

/* ---- habillage des fenêtres Glade ---- */
typedef struct { const char *ancien, *nouveau; } WC_UiAlias;      /* terminer la table par {NULL, NULL} */
void       WC_ui_alias(GtkWidget *fenetre, const WC_UiAlias *table);
void       WC_ui_habiller(GtkWidget *fenetre);
GtkWidget *WC_ui_w(GtkWidget *fenetre, const char *nom_glade);   /* = lookup_widget */
void       WC_ui_renommer(GtkWidget *w, const char *nom_style);  /* change le style (ex. "ca-chip-ok") */
void       WC_ui_surtitre(GtkWidget *label, const char *WC_texte);  /* texte en petites capitales espacées */
void       WC_ui_bouton_actif(GtkWidget *b, gboolean WC_actif);     /* grise / dégrise un bouton */
gboolean   WC_ui_bouton_est_off(GtkWidget *b);
void       WC_ui_bouton_style(GtkWidget *b, const char *style);  /* bouton créé en C (ex. boîte de dialogue) */
void       WC_ui_indice(GtkWidget *entry, const char *WC_texte);    /* texte gris tant que le champ est vide */
void       WC_ui_marquer_erreur(GtkWidget *entry);               /* bord rouge + focus */
void       WC_ui_entetes(GtkTreeView *tv);                       /* habille les en-tetes d'un tableau deja rempli */
void       WC_ui_colonne(GtkTreeView *tv, const char *titre, int col, int col_couleur, gfloat xalign, gboolean gras);
void       WC_ui_milliers(int v, char *out, size_t taille);      /* 1720 -> "1 720" */
void       WC_ui_montant(double v, char *out, size_t taille);    /* 1812.5 -> "1 812,50 DT", 420 -> "420 DT" */

#endif

/* ======================================================= ancien WC_ui_anim.h */
/*
 * ui_anim.h — petites animations réutilisables (toutes à base de g_timeout_add, 60 images/s)
 */
#ifndef UI_ANIM_H
#define UI_ANIM_H

#include <gtk/gtk.h>

void WC_anim_titre(GtkWidget *label, const char *WC_texte);           /* fondu + lettres qui se resserrent */
void WC_anim_compteur(GtkWidget *label, int cible, const char *suffixe); /* 0 -> cible en 0,7 s */
void WC_anim_barre(GtkWidget *progress, double cible, int delai_ms);    /* jauge qui se remplit */
void WC_anim_montant(GtkWidget *label, double cible);              /* prix qui glisse de l'ancienne valeur à la nouvelle */
void WC_anim_secouer(GtkWidget *fenetre);                          /* « non » : la fenêtre tremble */

/* message en pastille qui s'efface seul (boîte = GtkEventBox « toast », label = son texte) */
typedef struct { GtkWidget *boite, *label; guint id; } WC_Toast;
void WC_anim_toast(WC_Toast *t, gboolean ok, const char *WC_texte);
void WC_anim_toast_arreter(WC_Toast *t);

#endif

/* ======================================================= ancien WC_ui_shell.h */
/*
 * ui_shell.h — « coquille » commune aux fenêtres Administration et Mon espace :
 * barre du haut + menu latéral ☰ repliable + titre animé + pages (GtkNotebook sans onglets).
 *
 * Les widgets viennent de Glade et suivent tous le même modèle de nom
 * (P = adm pour l'admin, esp pour le passager) :
 *   P_sidebar_menu, P_sur_navigation, P_nav_<code>, P_navtxt_<code>, P_titre_page,
 *   P_t2_soustitre, P_notebook_pages, P_toast_message, P_toasttxt_message,
 *   P_avatar_initiales, P_val_nom
 * Un autre module (Vols, Réservations...) n'a qu'à remplir la page qui lui est réservée.
 */
#ifndef UI_SHELL_H
#define UI_SHELL_H

#include <gtk/gtk.h>

#define SB_LARGE 248
#define SB_ETROIT 76
#define SHELL_MAX 8

typedef struct WC_Shell WC_Shell;
struct WC_Shell {
    GtkWidget *fenetre, *sidebar, *titre, *sous_titre, *pages, *pied;
    GtkWidget *items[SHELL_MAX], *noms[SHELL_MAX];
    char titres[SHELL_MAX][64];
    const char *soustitres[SHELL_MAX];
    WC_Toast toast;
    char initiales[4];
    int n, WC_actif, largeur, a0, a1, etape;
    gboolean replie;
    guint anim;
    void (*WC_montree)(WC_Shell *s, int index);       /* appelé quand une page devient visible */
};

WC_Shell *WC_shell_attacher(GtkWidget *fenetre, const char *prefixe, const char *codes[], const char *soustitres[],
                      int n, const char *nom_affiche, const char *initiales);
WC_Shell *WC_shell_de(GtkWidget *w);                 /* retrouve la coquille depuis n'importe quel widget */
void   WC_shell_montrer(WC_Shell *s);
void   WC_shell_selectionner(WC_Shell *s, int i, gboolean anime);
void   WC_shell_menu_basculer(WC_Shell *s);
gboolean WC_shell_touche(WC_Shell *s, GdkEventKey *e); /* Ctrl+B, Ctrl+T, Ctrl+1..n */
void   WC_shell_liberer(WC_Shell *s);                /* à appeler depuis le signal destroy de la fenêtre */

#endif

/* ======================================================= ancien WC_vue_shell.h */
#ifndef VUE_SHELL_H
#define VUE_SHELL_H

#include <gtk/gtk.h>

/* A appeler APRES xxx_initialiser_interface() : habille la fenetre (design du kit),
   branche menu, theme Jour/Nuit, raccourcis, et affiche la fenetre. */
WC_Shell *WC_design_admin(GtkWidget *fenetre, const char *login);
WC_Shell *WC_design_client(GtkWidget *fenetre, const char *texte_bienvenue);

/* Message temporaire en pastille (haut a droite de la fenetre) */
void WC_design_toast(GtkWidget *fenetre, gboolean ok, const char *WC_texte);

#endif

/* ======================================================= ancien WC_vue_ia.h */
#ifndef VUE_IA_H
#define VUE_IA_H

#include <gtk/gtk.h>

/* A appeler APRES design_admin() / design_client() : branche les pages « Analyse IA » et « Assistant IA ».
   Les modeles tournent en Python (ia/service_ia.py), lance en arriere-plan : la fenetre ne se fige pas. */
void WC_ia_brancher_admin(GtkWidget *fenetre);
void WC_ia_brancher_client(GtkWidget *fenetre, int idPassager);

#endif

/* ======================================================= ancien WC_vue_plus.h */
/*
 * vue_plus.h — branche toutes les nouvelles fonctionnalites sur les deux fenetres.
 * A appeler APRES design_admin()/design_client() et ia_brancher_admin()/ia_brancher_client().
 */
#ifndef VUE_PLUS_H
#define VUE_PLUS_H

#include <gtk/gtk.h>

void WC_plus_brancher_admin(GtkWidget *fenetre);
void WC_plus_brancher_client(GtkWidget *fenetre, int idPassager);

/* --- interne aux fichiers vue_*.c --- */
void WC_plus_quand_page(GtkWidget *fen, int index, void (*WC_rappel)(GtkWidget *fen));   /* appele quand la page devient visible */
void WC_tableau_brancher(GtkWidget *fen);
void WC_tableau_exporter_csv(GtkWidget *fen);
void WC_revenus_brancher(GtkWidget *fen);
void WC_journal_brancher(GtkWidget *fen);
void WC_ia_plus_brancher(GtkWidget *fen);
void WC_passager_plus_brancher(GtkWidget *fen);
void WC_accessibilite_brancher(GtkWidget *fen, gboolean admin);

#endif

/* ======================================================= ancien WC_reservation.h */
#ifndef RESERVATION_H
#define RESERVATION_H

#include <stddef.h>

#define MAX_RESERVATIONS 20000
#define TAILLE_LIGNE 512
#define TAILLE_ID 32
#define TAILLE_CLASSE 20
#define TAILLE_SIEGE 8
#define TAILLE_STATUT 20
#define TAILLE_DATE 32
#define TAILLE_MESSAGE 256

typedef struct
{
    int id;
    int idPassager;
    int idVol;

    char classe[TAILLE_CLASSE];
    char siege[TAILLE_SIEGE];

    int repas;
    int pmr;
    int bagageSup;

    double prixTotal;

    char statut[TAILLE_STATUT];
    char dateReservation[TAILLE_DATE];
} WC_Reservation;

typedef struct WC_FiltreReservation
{
    int id;
    int idPassager;
    int idVol;
    char classe[TAILLE_CLASSE];
    char statut[TAILLE_STATUT];
} WC_FiltreReservation;

/* Recherche et filtrage */
int WC_trouverReservationParId(const WC_Reservation reservations[],
                            size_t WC_nombre,
                            int id);

size_t WC_filtrerReservations(const WC_Reservation reservations[],
                           size_t WC_nombre,
                           const WC_FiltreReservation *filtre,
                           WC_Reservation resultat[],
                           size_t WC_capacite);

typedef enum
{
    RESERVATION_OK = 0,
    RESERVATION_ERREUR_ARGUMENT,
    RESERVATION_ERREUR_LECTURE,
    RESERVATION_ERREUR_ECRITURE,
    RESERVATION_ID_EXISTANT,
    RESERVATION_DOUBLON_PASSAGER_VOL,
    RESERVATION_SIEGE_OCCUPE,
    RESERVATION_NON_TROUVEE,
    RESERVATION_DONNEES_INVALIDES
} WC_ResultatReservation;

/* Gestion du fichier des reservations */
int WC_chargerReservations(const char *WC_chemin,
                        WC_Reservation reservations[],
                        size_t WC_capacite,
                        size_t *WC_nombre);

/* Nombre de lignes invalides ignorees lors du dernier chargement. */
int WC_reservationsLignesIgnorees(void);

int WC_sauvegarderReservations(const char *WC_chemin,
                            const WC_Reservation reservations[],
                            size_t WC_nombre);

/* Verifications */
int WC_reservationIdExiste(const WC_Reservation reservations[],
                        size_t WC_nombre,
                        int id);

int WC_reservationSiegeOccupe(const WC_Reservation reservations[],
                           size_t WC_nombre,
                           int idVol,
                           const char *siege,
                           int ignorerId);

int WC_reservationPassagerExiste(const WC_Reservation reservations[],
                              size_t WC_nombre,
                              int idPassager,
                              int idVol,
                              int ignorerId);

int WC_validerReservation(const WC_Reservation *reservation);

/* Vols */
int WC_volExiste(int idVol);

/* Calcul des tarifs */
double WC_calculerPrixReservation(double prixBase,
                               const char *classe,
                               int repas,
                               int pmr,
                               int bagageSup);

/* Operations CRUD */
WC_ResultatReservation WC_ajouterReservation(
    const char *WC_chemin,
    const WC_Reservation *reservation,
    char *message,
    size_t tailleMessage);

WC_ResultatReservation WC_modifierReservation(
    const char *WC_chemin,
    int id,
    const WC_Reservation *nouvelleReservation,
    char *message,
    size_t tailleMessage);

WC_ResultatReservation WC_supprimerReservation(
    const char *WC_chemin,
    int id,
    char *message,
    size_t tailleMessage);

const char *WC_messageResultatReservation(WC_ResultatReservation resultat);

/* Remboursement : 1 si le calcul a reussi, 0 sinon */
int WC_calculerRemboursement(int idVol,
                          double prixPaye,
                          double *montantRembourse);


int WC_detecterConflitHoraire(
    const char *cheminVols,
    const WC_Reservation reservations[],
    size_t WC_nombre,
    const WC_Reservation *candidate,
    int idExclu,
    char *message,
    size_t tailleMessage
);

#endif

/* ======================================================= ancien WC_integration_admin.h */
#ifndef INTEGRATION_ADMIN_H
#define INTEGRATION_ADMIN_H

#include <gtk/gtk.h>
#include <glade/glade.h>

typedef enum
{
    ADMIN_COMBO_CLASSE = 0,
    ADMIN_COMBO_FILTRE_CLASSE,
    ADMIN_COMBO_FILTRE_STATUT
} WC_AdminCombo;

/* Cree les combos, les colonnes du tableau et remplit le tableau. */
void WC_admin_initialiser_interface(GladeXML *xml);

/* Remplit le tableau. filtre == NULL : toutes les reservations. */
void WC_admin_rafraichir_tableau(const WC_FiltreReservation *filtre);

/* Retourne le combo demande. */
GtkWidget *WC_admin_obtenir_combo(WC_AdminCombo quel);

/* Retourne l'id de la ligne selectionnee, ou 0 si aucune. */
int WC_admin_reservation_selectionnee(void);

#endif

/* ======================================================= ancien WC_callbacks_admin.h */
#ifndef CALLBACKS_ADMIN_H
#define CALLBACKS_ADMIN_H

#include <gtk/gtk.h>
#include <glade/glade.h>

/* Connecte tous les boutons de la vue administrateur. */
void WC_admin_connecter_signaux(GladeXML *xml);

void WC_on_admin_ajouter_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_modifier_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_supprimer_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_annuler_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_vider_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_actualiser_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_rechercher_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_effacer_filtre_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_admin_ligne_selectionnee(GtkTreeView *tree, gpointer donnees);

#endif

/* ======================================================= ancien WC_outils.h */
#ifndef OUTILS_H
#define OUTILS_H

#include <stddef.h>

#define CHEMIN_RESERVATIONS "data/reservations.txt"
#define CHEMIN_VOLS         "data/vols.txt"
#define CHEMIN_PASSAGERS    "data/passagers_reservations.txt"

#define MAX_VOLS 500

/* Passager connecte (rempli par l'authentification de l'equipe).
   0 = aucun passager connecte (mode administrateur). */
extern int g_idPassagerConnecte;

typedef struct
{
    int id;
    char villeDepart[80];
    char villeArrivee[80];
    char dateDepart[32];
    char dateArrivee[32];
    double prixBase;
    int escales;   /* 0 = vol direct */
} WC_Vol;

/* Format de vols.txt :
   id;villeDepart;villeArrivee;AAAA-MM-JJ HH:MM;AAAA-MM-JJ HH:MM;prixBase[;escales] */
int WC_lireVol(int idVol, WC_Vol *vol);
size_t WC_listerVols(WC_Vol vols[], size_t WC_capacite);
int WC_dureeVolMinutes(const WC_Vol *vol);

/* Format de passagers.txt : le premier champ (avant ';') est l'id. */
int WC_passagerExiste(int idPassager);

/* Siege valide : 1 a 2 chiffres suivis d'une lettre A-F (ex : 12A). */
int WC_siegeValide(const char *siege);

/* Retourne max(id) + 1 (1 si le fichier est vide). */
int WC_prochainIdReservation(const char *WC_chemin);

/* Annule une reservation et calcule le remboursement.
   idPassagerAutorise : 0 = administrateur (tout autorise),
   sinon la reservation doit appartenir a ce passager. */
WC_ResultatReservation WC_annulerReservation(const char *WC_chemin,
                                       int id,
                                       int idPassagerAutorise,
                                       double *montantRembourse,
                                       char *message,
                                       size_t tailleMessage);

/* 1 si le vol existe et son depart est passe, 0 sinon. */
int WC_volDejaParti(int idVol);

/* Rangees autorisees pour une classe. Retourne 0 si classe inconnue. */
int WC_plageSieges(const char *classe, int *min, int *max);

/* 1 si le siege (ex : 12A) est dans les rangees de la classe. */
int WC_siegeCompatibleClasse(const char *siege, const char *classe);

#endif

/* ======================================================= ancien WC_filtres.h */
#ifndef FILTRES_H
#define FILTRES_H

#include <stddef.h>
#include <gtk/gtk.h>
#include <glade/glade.h>

typedef struct
{
    char nom[40];            /* nom ou prenom du passager (partiel) */
    double prixMin;          /* < 0 : pas de minimum */
    double prixMax;          /* < 0 : pas de maximum */
    char villeDepart[32];
    char villeArrivee[32];
    char date[11];           /* AAAA, AAAA-MM ou AAAA-MM-JJ */
    int escales;             /* 0 = tous, 1 = direct, 2 = avec escale(s) */
} WC_FiltreAvance;

void WC_filtres_initialiser_admin(GladeXML *xml);
int WC_filtres_lire_admin(WC_FiltreAvance *filtre, char *erreur, size_t taille);
void WC_filtres_definir_actif(const WC_FiltreAvance *filtre);
int WC_filtres_avance_actif(void);
int WC_filtres_correspond(const WC_Reservation *r);
void WC_filtres_effacer_admin(void);

#endif

/* ======================================================= ancien WC_saisie.h */
#ifndef SAISIE_H
#define SAISIE_H

#include <gtk/gtk.h>
#include <glade/glade.h>

/* Limite la longueur d'un champ texte (ignore l'id s'il n'existe pas). */
void WC_saisie_limiter_champ(GladeXML *xml, const char *id, int max);

/* Limites de saisie de la vue passager. */
void WC_saisie_limiter_client(GladeXML *xml);

/* Limites de saisie de la vue administrateur. */
void WC_saisie_limiter_admin(GladeXML *xml);

#endif

/* ======================================================= ancien WC_intelligence.h */
#ifndef INTELLIGENCE_H
#define INTELLIGENCE_H

#include <stddef.h>
#include <time.h>

/* Capacite supposee d'un avion (pour le taux de remplissage). */
#define IA_CAPACITE_VOL 150

/* Idee 2 : correction des villes.
   Retourne 1 si la ville existe (sortie = orthographe officielle),
   2 si une correction est proposee (sortie = suggestion), 0 sinon. */
int WC_ia_corriger_ville(const char *saisie, char *sortie, size_t taille);

/* Idee 4 : prix dynamique (remplissage + proximite de la date). */
int WC_ia_compter_reservations(const WC_Reservation *res, size_t n, int idVol);
double WC_ia_prix_dynamique(const WC_Vol *vol, int nbReservations,
                         time_t maintenant, char *explication, size_t taille);

/* Idee 1 : score d'un vol (plus petit = meilleur) et meilleur choix. */
double WC_ia_score_vol(const WC_Vol *vol, double prix);
int WC_ia_meilleur_vol(const WC_Vol *vols, const double *prix, size_t n);

/* Idee 3 : retourne 1 et remplit "texte" si la reservation i est suspecte. */
int WC_ia_anomalie(const WC_Reservation *res, size_t n, size_t i,
                char *WC_texte, size_t taille);

#endif

/* ======================================================= ancien WC_integration_client.h */
#ifndef INTEGRATION_CLIENT_H
#define INTEGRATION_CLIENT_H

#include <gtk/gtk.h>
#include <glade/glade.h>

void WC_client_initialiser_interface(GladeXML *xml);
void WC_client_rafraichir_reservations(void);
void WC_client_rafraichir_vols(const char *depart,
                            const char *arrivee,
                            const char *date);
GtkWidget *WC_client_obtenir_combo_classe(void);
int WC_client_reservation_selectionnee(void);
int WC_client_vol_selectionne(void);

/* Remet le filtre des escales sur "Tous". */
void WC_client_reinitialiser_filtre_escales(void);

#endif

/* ======================================================= ancien WC_callbacks_client.h */
#ifndef CALLBACKS_CLIENT_H
#define CALLBACKS_CLIENT_H

#include <gtk/gtk.h>
#include <glade/glade.h>

void WC_client_connecter_signaux(GladeXML *xml);

void WC_on_client_rechercher_vol_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_tous_vols_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_calculer_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_reserver_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_changer_siege_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_annuler_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_actualiser_clicked(GtkButton *bouton, gpointer donnees);
void WC_on_client_option_changee(GtkWidget *WC_widget, gpointer donnees);

#endif

/* ======================================================= ancien WC_carte.h */
#ifndef CARTE_H
#define CARTE_H

#include <stddef.h>

/* Toutes les informations imprimees sur la carte. */
typedef struct
{
    char passager[170];
    int idReservation;
    int idVol;
    char depart[80];
    char arrivee[80];
    char dateDepart[32];
    char dateArrivee[32];
    char classe[32];
    char siege[16];
    int repas;
    int pmr;
    int bagages;
    double prix;
} WC_CarteInfo;

/* Remplit la carte a partir d'une reservation (vol, nom du passager).
   Retourne 0 et un message si la carte est impossible : reservation
   annulee, vol inexistant ou deja parti. */
int WC_carte_remplir(const WC_Reservation *r, WC_CarteInfo *carte,
                  char *erreur, size_t taille);

/* Ecrit la carte : PDF, ou PNG si le chemin finit par ".png". */
int WC_carte_exporter(const WC_CarteInfo *carte, const char *WC_chemin,
                   char *erreur, size_t taille);

/* carte_remplir + carte_exporter. */
int WC_carte_creer(const WC_Reservation *r, const char *WC_chemin,
                char *erreur, size_t taille);

#endif

/* ======================================================= ancien WC_metier_plus.h */
/*
 * metier_plus.h — fonctions « metier » des nouvelles fonctionnalites du module 3 (Reservations).
 * Aucune dependance GTK : ce fichier est teste par « make test » (tests/test_module3.c).
 * Les fichiers lus sont ceux de l'application (dossier data/, ou CA_DONNEES si cette variable existe).
 */
#ifndef METIER_PLUS_H
#define METIER_PLUS_H

#include <stddef.h>
#include <time.h>

typedef struct { int id; char depart[48], arrivee[48], date_depart[20], date_arrivee[20]; double prix; int escales; } WC_MpVol;
typedef struct {
    int id, id_passager, id_vol;
    char classe[16], siege[8];
    int repas, pmr, bagages;
    double prix;
    char statut[16], date[20];
} WC_MpResa;
typedef struct { int id; char nom[48], prenom[48], email[96]; } WC_MpPassager;
typedef struct { int id_passager, id_vol; char date[20], statut[16]; } WC_MpAttente;   /* EN_ATTENTE, PROPOSE, SERVI, RETIRE */
typedef struct { int id_passager, id_vol; double prix_initial; char date[20]; } WC_MpAlerte;

/* ---- fichiers ---- */
const char *WC_mp_dossier(void);                                   /* "data" ou $CA_DONNEES */
void   WC_mp_chemin(char *out, size_t taille, const char *fichier); /* dossier/fichier */
int    WC_mp_lire_vols(WC_MpVol **t);                                 /* alloue *t (free) ; renvoie le nombre */
int    WC_mp_lire_resas(WC_MpResa **t);
int    WC_mp_lire_resas_fichier(const char *WC_chemin, WC_MpResa **t);
int    WC_mp_lire_passagers(WC_MpPassager **t);
const WC_MpVol      *WC_mp_vol(const WC_MpVol *t, int n, int id);
const WC_MpResa     *WC_mp_resa(const WC_MpResa *t, int n, int id);
const WC_MpPassager *WC_mp_passager(const WC_MpPassager *t, int n, int id);

/* ---- dates « AAAA-MM-JJ HH:MM » ---- */
time_t WC_mp_temps(const char *date);                              /* (time_t)-1 si illisible */
double WC_mp_jours_avant(const char *date_depart, time_t maintenant);
void   WC_mp_maintenant(char *out, size_t taille);                 /* « AAAA-MM-JJ HH:MM » */

/* ---- places ---- */
int  WC_mp_capacite(int id_vol);                                   /* data/capacites.txt « id;places », sinon 120 */
int  WC_mp_confirmees(const WC_MpResa *r, int n, int id_vol);
int  WC_mp_siege_occupe(const WC_MpResa *r, int n, int id_vol, const char *siege, int ignorer_id);
const char *WC_mp_classe_rangee(int rangee);                       /* 1-3 Premiere, 4-8 Affaires, sinon Economique */

/* ---- prix conseille (tarification dynamique : AFFICHAGE seulement, la regle officielle ne change pas) ---- */
double WC_mp_prix_conseille(double prix_base, double remplissage, double jours_avant);

/* ---- surreservation : combien de billets vendre en plus des places, pour un risque de debordement <= risque_max
        p_annul : probabilite d'annulation de chaque reservation deja confirmee (modele IA) ---- */
int WC_mp_surreservation(const double *p_annul, int n, int WC_capacite, double risque_max, double *p_debordement);

/* ---- journal d'audit : compare deux versions du fichier reservations ---- */
typedef void (*WC_MpAuditRappel)(const char *action, int id, const char *details, void *d);
int WC_mp_audit_comparer(const WC_MpResa *avant, int na, const WC_MpResa *apres, int nb, WC_MpAuditRappel WC_rappel, void *d);

/* ---- liste d'attente (data/liste_attente.txt « passager;vol;date;statut ») ---- */
int WC_mp_attente_lire(WC_MpAttente **t);
int WC_mp_attente_ecrire(const WC_MpAttente *t, int n);
int WC_mp_attente_ajouter(int id_passager, int id_vol);            /* 1 ajoute, 0 deja inscrit, -1 erreur */
int WC_mp_attente_position(int id_passager, int id_vol);           /* 1 = premier, 0 = absent */
int WC_mp_attente_proposer(int id_vol);                            /* 1er EN_ATTENTE -> PROPOSE ; renvoie son id ou 0 */
int WC_mp_attente_changer(int id_passager, int id_vol, const char *statut);

/* ---- alertes de prix (data/alertes_prix.txt « passager;vol;prix_conseille_initial;date ») ---- */
int WC_mp_alertes_lire(WC_MpAlerte **t);
int WC_mp_alerte_ajouter(int id_passager, int id_vol, double prix_initial);  /* 1 ajoutee, 0 deja la, -1 erreur */
int WC_mp_alerte_retirer(int id_passager, int id_vol);

/* ---- calendrier : prix de base le plus bas d'un jour (depart / arrivee vides = toutes villes) ; -1 si aucun vol ---- */
double WC_mp_prix_min_jour(const WC_MpVol *v, int n, const char *depart, const char *arrivee, int annee, int mois, int jour);

#endif

/* ======================================================= ancien WC_plus_commun.h */
/*
 * plus_commun.h — outils partages par les nouvelles fonctionnalites (pages admin/passager, dialogues, Python).
 */
#ifndef PLUS_COMMUN_H
#define PLUS_COMMUN_H

#include <gtk/gtk.h>

/* --- service Python (ia/service_ia.py) lance en arriere-plan ; le rappel recoit les lignes de la reponse --- */
typedef void (*WC_PyRappel)(GtkWidget *fen, gchar **lignes, gpointer d);
gboolean    WC_py_lancer(GtkWidget *fen, const char *const *args, WC_PyRappel WC_rappel, gpointer d);
const char *WC_py_champ(gchar **lignes, const char *cle);           /* valeur de « cle<TAB>valeur » */
gboolean    WC_py_erreur(GtkWidget *fen, gchar **lignes, GtkWidget *label);  /* TRUE (et message) si « erreur » */

/* --- widgets --- */
GtkWidget *WC_pw(GtkWidget *fen, const char *nom);                   /* widget par son nom Glade (NULL si absent, sans alerte) */
void       WC_p_texte(GtkWidget *fen, const char *nom, const char *WC_texte);
void       WC_p_clic(GtkWidget *fen, const char *nom, GCallback WC_rappel, gpointer d);
void       WC_p_toast(GtkWidget *fen, gboolean ok, const char *WC_texte);
void       WC_p_page(GtkWidget *fen, int index);
int        WC_p_id_selection(GtkWidget *tv);                         /* numero (1re colonne) de la ligne choisie, -1 sinon */
int        WC_p_id_ligne(GtkTreeModel *m, GtkTreeIter *it);
gchar     *WC_p_texte_selection(GtkWidget *tv, int colonne);         /* texte d'une colonne de la ligne choisie (g_free) */

/* tableau simple : n colonnes de texte (+1 colonne cachee « couleur » si couleur = TRUE, la derniere) */
GtkListStore *WC_p_table(GtkWidget *tv, const char *const *titres, int n, gboolean couleur);
void          WC_p_ligne(GtkListStore *st, int n, ...);              /* n textes (+ couleur) */

/* dialogue au style Carthage Airways : renvoie la boite (vbox) ou mettre le contenu */
GtkWidget *WC_p_dialogue(GtkWidget *parent, const char *titre, int largeur, int hauteur, GtkWidget **dialogue);
GtkWidget *WC_p_bouton(const char *WC_texte, const char *style);        /* style : "btnp", "btn", "btnf", "btnd" */
gboolean   WC_p_confirmer(GtkWidget *parent, const char *question);
GtkWidget *WC_p_a_droite(GtkWidget *w);                              /* range un widget a droite (boutons de dialogue) */

/* identifiant du passager connecte (fenetre passager) */
void WC_p_set_passager(GtkWidget *fen, int id);
int  WC_p_passager(GtkWidget *fen);

/* dossier d'export (exports/ dans le projet, cree au besoin) ; renvoie un chemin a liberer */
gchar *WC_p_export(const char *nom_fichier);

#endif

/* ======================================================= ancien WC_graphiques.h */
/*
 * graphiques.h — petits graphiques cairo aux couleurs du theme (tableau de bord et rapport PDF)
 */
#ifndef GRAPHIQUES_H
#define GRAPHIQUES_H

#include <gtk/gtk.h>

typedef struct { const char *WC_etiquette; double valeur; } WC_GPoint;

void WC_gr_barres(cairo_t *cr, double w, double h, const WC_GPoint *p, int n, const char *unite);
void WC_gr_courbe(cairo_t *cr, double w, double h, const WC_GPoint *p, int n, const char *unite);
void WC_gr_anneau(cairo_t *cr, double w, double h, const WC_GPoint *p, int n);
void WC_gr_barres_h(cairo_t *cr, double w, double h, const WC_GPoint *p, int n);
void WC_gr_vide(cairo_t *cr, double w, double h, const char *message);

#endif

/* ======================================================= ancien WC_cabine.h */
/*
 * cabine.h — plan de cabine interactif : le passager (ou l'admin) clique sur un siege libre au lieu de taper « 14C ».
 * Rangees 1-3 : Premiere, 4-8 : Affaires, ensuite : Economique ; 6 sieges par rangee (A B C | D E F).
 */
#ifndef CABINE_H
#define CABINE_H

#include <gtk/gtk.h>

/* ouvre le plan du vol ; le siege choisi est ecrit dans « cible » (GtkEntry).
   classe : classe du billet (peut etre NULL) ; ignorer_resa : la reservation dont on change le siege (0 sinon) */
void WC_cabine_choisir(GtkWidget *parent, int id_vol, const char *classe, int ignorer_resa, GtkWidget *cible);

#endif

/* ======================================================= ancien WC_billet.h */
/*
 * billet.h — carte d'embarquement d'une reservation, avec QR code, enregistrable en PNG et en PDF (dossier exports/).
 */
#ifndef BILLET_H
#define BILLET_H

#include <gtk/gtk.h>

void WC_billet_ouvrir(GtkWidget *parent, int id_reservation);

#endif

/* ======================================================= ancien WC_surveillance.h */
/*
 * surveillance.h — surveille data/reservations.txt (toutes les 2 s) SANS toucher au code existant :
 *   - journal d'audit (data/journal_audit.txt) : qui, quand, quoi ;
 *   - sauvegarde automatique de l'ancienne version avant chaque modification (data/sauvegardes/, 30 dernieres) ;
 *   - liste d'attente : quand une place se libere, elle est proposee au premier inscrit.
 */
#ifndef SURVEILLANCE_H
#define SURVEILLANCE_H

#include <gtk/gtk.h>

typedef void (*WC_SurvRappel)(const char *action, int id, const char *details, gpointer d);
/* actions : AJOUT, MODIFICATION, ANNULATION, SUPPRESSION, RESTAURATION, PLACE_LIBEREE (id = vol, details = passager) */

void     WC_surveillance_demarrer(void);
void     WC_surveillance_ecouter(WC_SurvRappel WC_rappel, gpointer d);
void     WC_surveillance_oublier(gpointer d);
gboolean WC_surveillance_sauvegarder(void);
gchar  **WC_surveillance_sauvegardes(void);           /* noms de fichiers, du plus recent au plus ancien (g_strfreev) */
gboolean WC_surveillance_restaurer(const char *nom);
void     WC_surveillance_noter(const char *action, int id, const char *details);   /* ajoute une ligne au journal */
void     WC_surveillance_annoncer(const char *action, int id, const char *details); /* journal + previent les fenetres */
gchar   *WC_surveillance_chemin_journal(void);

#endif

#endif /* WC_RESERVATION_UNIQUE_H */
