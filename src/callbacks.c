/*
 * callbacks.c — les fonctions appelées par les signaux déclarés dans Glade.
 *
 * Règle du projet : un callback ne contient (presque) pas de logique, il appelle
 * la fonction du module concerné. Quand tu ajoutes un signal dans Glade puis
 * « Construire », Glade ajoute le squelette vide à la FIN de ce fichier sans
 * toucher au reste : il suffit alors de le remplir.
 */
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"

#include "ui_theme.h"
#include "ui_shell.h"
#include "passager.h"         /* module 1 : back + les 3 espaces */

/* ===================== communs aux 3 fenêtres ===================== */

gboolean
on_bascule_theme_button_press_event    (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  theme_basculer ();
  return TRUE;
}

gboolean
on_icone_burger_button_press_event     (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  Shell *s = shell_de (widget);
  if (s) shell_menu_basculer (s);
  return TRUE;
}

gboolean
on_nav_button_press_event              (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  Shell *s = shell_de (widget);
  int i = GPOINTER_TO_INT (g_object_get_data (G_OBJECT (widget), "index"));
  if (s && i != s->actif) shell_selectionner (s, i, TRUE);
  return TRUE;
}

void
on_btnf_deconnexion_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  /* détruire la fenêtre déclenche on_window_xxx_destroy, qui revient à la connexion */
  gtk_widget_destroy (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}

/* ===================== window_connexion ===================== */

gboolean
on_window_connexion_delete_event       (GtkWidget       *widget,
                                        GdkEvent        *event,
                                        gpointer         user_data)
{
  gtk_main_quit ();
  return FALSE;
}

void
on_cnx_entry_login_activate            (GtkEntry        *entry,
                                        gpointer         user_data)
{
  connexion_focus_mdp ();
}

void
on_cnx_entry_mdp_activate              (GtkEntry        *entry,
                                        gpointer         user_data)
{
  connexion_valider ();
}

void
on_cnx_btnp_connecter_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  connexion_valider ();
}

void
on_cnx_btnf_quitter_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  gtk_main_quit ();
}

/* ===================== window_compte_bloque ===================== */

void
on_blq_btnp_retour_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
  bloque_fermer ();
}

gboolean
on_window_compte_bloque_delete_event   (GtkWidget       *widget,
                                        GdkEvent        *event,
                                        gpointer         user_data)
{
  bloque_fermer ();
  return TRUE;                 /* déjà détruite par bloque_fermer() */
}

/* ===================== window_admin ===================== */

void
on_window_admin_destroy                (GtkObject       *object,
                                        gpointer         user_data)
{
  admin_fermer ();
}

gboolean
on_window_admin_key_press_event        (GtkWidget       *widget,
                                        GdkEventKey     *event,
                                        gpointer         user_data)
{
  return admin_touche (event);
}

gboolean
on_pas_onglet_button_press_event       (GtkWidget       *widget,
                                        GdkEventButton  *event,
                                        gpointer         user_data)
{
  admin_onglet (widget);
  return TRUE;
}

void
on_pas_combo_f_nat_changed             (GtkComboBox     *combobox,
                                        gpointer         user_data)
{
  admin_filtre_nationalite ();
}


void
on_pas_entry_recherche_changed         (GtkEditable     *editable,
                                        gpointer         user_data)
{
  admin_recherche ();
}

void
on_pas_btn_tri_asc_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_trier (TRUE);
}

void
on_pas_btn_tri_desc_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_trier (FALSE);
}

void
on_pas_btnp_nouveau_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_nouveau ();
}

void
on_pas_table_liste_row_activated       (GtkTreeView     *treeview,
                                        GtkTreePath     *path,
                                        GtkTreeViewColumn *column,
                                        gpointer         user_data)
{
  admin_ligne_activee (path);
}

void
on_pas_btnp_enregistrer_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_enregistrer ();
}

void
on_pas_btnf_vider_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_vider ();
}

void
on_pas_btnd_supprimer_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_supprimer ();
}

void
on_pas_table_bloques_cursor_changed    (GtkTreeView     *treeview,
                                        gpointer         user_data)
{
  admin_bloques_selection ();
}

void
on_pas_btn_reactiver_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_reactiver ();
}

void
on_pas_btnd_bloquer_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_bloquer ();
}

/* ===================== window_passager ===================== */

void
on_window_passager_destroy             (GtkObject       *object,
                                        gpointer         user_data)
{
  espace_fermer ();
}

gboolean
on_window_passager_key_press_event     (GtkWidget       *widget,
                                        GdkEventKey     *event,
                                        gpointer         user_data)
{
  return espace_touche (event);
}

void
on_pas_btnp_enregistrer_pr_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_enregistrer_profil ();
}
/* ===================== MODULE : à copier à la fusion ===================== */

#include "vol.h"

void
on_vol_entry_filtre_activate           (GtkEntry *entry,
                                        gpointer user_data)
{
  vol_filtrer ();
}

void
on_vol_btn_filtrer_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  vol_filtrer ();
}

void
on_vol_btnp_nouveau_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  vol_nouveau ();
}

void
on_vol_btn_modifier_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  vol_modifier ();
}

void
on_vol_btnd_supprimer_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  vol_demander_annulation ();
}

void
on_vol_btn_affecter_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  vol_ouvrir_affectation ();
}

void
on_vol_entry_heure_changed             (GtkEditable *editable,
                                        gpointer user_data)
{
  vol_controler ();
}

void
on_vol_combo_ville_changed             (GtkComboBox *combobox,
                                        gpointer user_data)
{
  vol_controler ();
}

void
on_vol_btnp_enregistrer_clicked        (GtkButton *button,
                                        gpointer user_data)
{
  vol_enregistrer ();
}

void
on_vol_btnf_retour_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  vol_retour ();
}

void
on_vol_entry_passagers_changed         (GtkEditable *editable,
                                        gpointer user_data)
{
  vol_passagers ();
}

void
on_vol_table_avions_cursor_changed     (GtkTreeView *treeview,
                                        gpointer user_data)
{
  vol_avion_choisi ();
}

void
on_vol_btnp_affecter_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  vol_affecter ();
}

void
on_vol_btnp_confirmer_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  vol_confirmer_annulation ();
}

void
on_vol_btnp_chercher_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  vol_chercher ();
}

void
on_vol_table_res_cursor_changed        (GtkTreeView *treeview,
                                        gpointer user_data)
{
  vol_details ();
}

void
on_vol_btnp_reserver_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  vol_reserver ();
}
/* ===================== MODULE : à copier à la fusion ===================== */

#include "personnel.h"

void
on_per_entry_recherche_changed         (GtkEditable *editable,
                                        gpointer user_data)
{
  per_admin_rafraichir_liste ();
}

void
on_per_combo_f_base_changed            (GtkComboBox *combobox,
                                        gpointer user_data)
{
  /* -1 : la combo dynamique est en train d'être remplie */
  if (gtk_combo_box_get_active (combobox) >= 0) per_admin_rafraichir_liste ();
}

void
on_per_btnp_nouveau_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_nouveau ();
}

void
on_per_btn_tri_desc_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_trier (FALSE);
}

void
on_per_btn_tri_asc_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_trier (TRUE);
}

void
on_per_table_liste_row_activated       (GtkTreeView *treeview,
                                        GtkTreePath *path,
                                        GtkTreeViewColumn *column,
                                        gpointer user_data)
{
  per_admin_ligne_activee (path);
}

void
on_per_btnp_enregistrer_clicked        (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_enregistrer ();
}

void
on_per_btnf_vider_clicked              (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_vider ();
}

void
on_per_btnd_supprimer_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_supprimer ();
}

void
on_per_btn_alertes_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_alertes ();
}

void
on_per_table_licences_cursor_changed   (GtkTreeView *treeview,
                                        gpointer user_data)
{
  per_admin_licence_choisie ();
}

void
on_per_btnp_maj_lic_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  per_admin_maj_licence ();
}

void
on_per_btnd_retirer_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  per_espace_retirer ();
}

void
on_per_entry_ville_changed             (GtkEditable *editable,
                                        gpointer user_data)
{
  per_espace_rafraichir_vols ();
}

void
on_per_combo_f_dest_changed            (GtkComboBox *combobox,
                                        gpointer user_data)
{
  if (gtk_combo_box_get_active (combobox) >= 0) per_espace_rafraichir_vols ();
}

void
on_per_btnp_affecter_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  per_espace_affecter ();
}

void
on_per_btnp_enregistrer_pr_clicked     (GtkButton *button,
                                        gpointer user_data)
{
  per_espace_enregistrer_profil ();
}
void
on_window_personnel_destroy (GtkObject *object, gpointer user_data)
{
  personnel_fermer ();
}

gboolean
on_window_personnel_key_press_event (GtkWidget *widget, GdkEventKey *event, gpointer user_data)
{
  return shell_touche (shell_de (widget), event);
}
/* ===================== MODULE : à copier à la fusion ===================== */

#include "avion.h"

void
on_av_btnf_tous_clicked                (GtkButton *button,
                                        gpointer user_data)
{
  av_tous ();
}

void
on_av_btnp_rechercher_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  av_rechercher ();
}

void
on_av_coche_tri_id_toggled             (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  if (gtk_toggle_button_get_active (togglebutton)) av_rechercher ();
}

void
on_av_coche_tri_capacite_toggled       (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  if (gtk_toggle_button_get_active (togglebutton)) av_rechercher ();
}

void
on_av_coche_tri_heures_toggled         (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  if (gtk_toggle_button_get_active (togglebutton)) av_rechercher ();
}

void
on_av_coche_revision_depassee_toggled  (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  av_rechercher ();
}

void
on_av_table_avions_row_activated       (GtkTreeView *treeview,
                                        GtkTreePath *path,
                                        GtkTreeViewColumn *column,
                                        gpointer user_data)
{
  av_ligne_activee (path);
}

void
on_av_btnf_actualiser_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  av_rechercher ();
}

void
on_av_btn_maintenance_clicked          (GtkButton *button,
                                        gpointer user_data)
{
  av_en_maintenance ();
}

void
on_av_btn_ouvrir_clicked               (GtkButton *button,
                                        gpointer user_data)
{
  av_ouvrir_selection ();
}

void
on_av_btn_nouveau_clicked              (GtkButton *button,
                                        gpointer user_data)
{
  av_nouveau ();
}

void
on_av_btnp_ajouter_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  av_ajouter ();
}

void
on_av_btn_modifier_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  av_modifier ();
}

void
on_av_btnf_vider_clicked               (GtkButton *button,
                                        gpointer user_data)
{
  av_vider ();
}

void
on_av_btnd_supprimer_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  av_supprimer ();
}

void
on_av_combo_vol_changed                (GtkComboBox *combobox,
                                        gpointer user_data)
{
  av_vol_choisi ();
}

void
on_av_btnp_avions_disponibles_clicked  (GtkButton *button,
                                        gpointer user_data)
{
  av_disponibles ();
}

void
on_av_coche_capacite_proche_toggled    (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  if (gtk_toggle_button_get_active (togglebutton)) av_disponibles ();
}

void
on_av_coche_moins_heures_toggled       (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  if (gtk_toggle_button_get_active (togglebutton)) av_disponibles ();
}

void
on_av_coche_exclure_revision_toggled   (GtkToggleButton *togglebutton,
                                        gpointer user_data)
{
  av_disponibles ();
}

void
on_av_table_dispo_cursor_changed       (GtkTreeView *treeview,
                                        gpointer user_data)
{
  av_avion_choisi ();
}

void
on_av_btn_selectionner_avion_clicked   (GtkButton *button,
                                        gpointer user_data)
{
  av_affecter ();
}

void
on_av_combo_int_avion_changed          (GtkComboBox *combobox,
                                        gpointer user_data)
{
  av_historique ();
}

void
on_av_combo_int_type_changed           (GtkComboBox *combobox,
                                        gpointer user_data)
{
  av_type_choisi ();
}

void
on_av_btnp_intervention_clicked        (GtkButton *button,
                                        gpointer user_data)
{
  av_intervention ();
}

void
on_av_entry_consultation_activate      (GtkEntry *entry,
                                        gpointer user_data)
{
  av_consulter ();
}

void
on_av_btnp_consultation_rechercher_clicked(GtkButton *button,
                                        gpointer user_data)
{
  av_consulter ();
}
/* ===================== MODULE : à copier à la fusion ===================== */

#include "aeroport.h"

void
on_ae_entry_recherche_changed          (GtkEditable *editable,
                                        gpointer user_data)
{
  ae_rechercher ();
}

void
on_ae_combo_filtre_changed             (GtkComboBox *combobox,
                                        gpointer user_data)
{
  ae_rechercher ();
}

void
on_ae_btnp_nouveau_clicked             (GtkButton *button,
                                        gpointer user_data)
{
  ae_nouveau ();
}

void
on_ae_btnf_modifier_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  ae_modifier ();
}

void
on_ae_table_liste_row_activated        (GtkTreeView *treeview,
                                        GtkTreePath *path,
                                        GtkTreeViewColumn *column,
                                        gpointer user_data)
{
  ae_ligne_activee (path);
}

void
on_ae_btnf_reset_clicked               (GtkButton *button,
                                        gpointer user_data)
{
  ae_reinitialiser ();
}

void
on_ae_btnp_enregistrer_clicked         (GtkButton *button,
                                        gpointer user_data)
{
  ae_enregistrer ();
}

void
on_ae_btnf_vider_clicked               (GtkButton *button,
                                        gpointer user_data)
{
  ae_vider ();
}

void
on_ae_btnd_supprimer_clicked           (GtkButton *button,
                                        gpointer user_data)
{
  ae_supprimer ();
}

void
on_ae_table_vols_cursor_changed        (GtkTreeView *treeview,
                                        gpointer user_data)
{
  ae_vol_choisi ();
}

void
on_ae_combo_affect_changed             (GtkComboBox *combobox,
                                        gpointer user_data)
{
  ae_controler_affectation ();
}

void
on_ae_btnp_affecter_clicked            (GtkButton *button,
                                        gpointer user_data)
{
  ae_affecter ();
}

void
on_ae_combo_periode_changed            (GtkComboBox *combobox,
                                        gpointer user_data)
{
  ae_statistiques ();
}

void
on_ae_entry_jour_activate              (GtkEntry *entry,
                                        gpointer user_data)
{
  ae_charge ();
}

void
on_ae_btn_voir_clicked                 (GtkButton *button,
                                        gpointer user_data)
{
  ae_charge ();
}

void
on_ae_entry_e_mot_changed              (GtkEditable *editable,
                                        gpointer user_data)
{
  ae_espace_rechercher ();
}

void
on_ae_table_e_liste_cursor_changed     (GtkTreeView *treeview,
                                        gpointer user_data)
{
  ae_espace_details ();
}
