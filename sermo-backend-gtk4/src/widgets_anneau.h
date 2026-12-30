/* SPDX-License-Identifier: GPL-2.0-or-later */
/* widgets_anneau.h — une boîte de jauges dessinée en anneau (render="ring"). */
#ifndef WIDGETS_ANNEAU_H
#define WIDGETS_ANNEAU_H

#include <gtk/gtk.h>

/* La boîte à créer quand le XML demande render="ring" : une GtkBox ordinaire si
 * la bibliothèque de rendu manque (avec un avertissement), sinon une boîte qui
 * sait se dessiner en anneau. Mêmes orientation et espacement dans les deux cas. */
GtkWidget *widgets_anneau_boite(GtkOrientation orientation, int espacement);

/* À appeler quand la boîte a reçu ses enfants : si elle ne contient que des
 * <levelbar> dont l'étendue part de zéro, elle prend la place d'un anneau et se
 * redessine quand une valeur change ; sinon un avertissement dit pourquoi elle
 * reste en barres. Sans effet sur une boîte ordinaire. */
void widgets_anneau_installer(GtkWidget *boite);

#endif
