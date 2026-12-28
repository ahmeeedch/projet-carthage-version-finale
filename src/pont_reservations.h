/*
 * pont_reservations.h - relie le module 1 (passagers) au module 3 (reservations)
 *
 * Le module 1 garde le main(), la connexion et les menus. Quand l'utilisateur
 * ouvre la page "Reservations", un bouton ouvre la fenetre du module 3.
 */
#ifndef PONT_RESERVATIONS_H
#define PONT_RESERVATIONS_H

#include <gtk/gtk.h>

/* A appeler au tout debut de main() : se place a la racine du projet (chemins relatifs). */
void pont_dossier(void);

/* A appeler apres gtk_init() et theme_init(). */
void pont_demarrer(void);

/* Ajoute le bouton dans la page Reservations. prefixe : "adm" ou "esp".
   cin : NULL pour l'administrateur, sinon l'identifiant tape a la connexion. */
void pont_page(GtkWidget *fenetre, const char *prefixe, const char *cin);

/* Ouvre la fenetre du module 3 (meme effet que le bouton). */
void pont_ouvrir(GtkWidget *parent);

/* Choisit un vol dans la fenetre du module 3 (bouton « Réserver ce vol » du module 2). */
void pont_choisir_vol(int id_vol);

/* Fidelite du passager connecte, appelees par le module 3 (WC_reservation.c). */
int  pont_remise(void);                       /* remise de son niveau : 0, 5, 10 ou 15 % */
void pont_points(double prix, int gagne);     /* 1 point pour 10 DT : gagne = 1 credite, 0 retire */

/* A la deconnexion : ferme la fenetre du module 3 si elle est ouverte. */
void pont_fermer(void);

/* CIN (module 1) -> numero de passager (module 3). Cree le numero la 1re fois.
   Retour : numero > 0, 0 = CIN inconnu, -1 = compte bloque, -2 = erreur de fichier. */
int pont_id_passager(const char *cin);

#endif
