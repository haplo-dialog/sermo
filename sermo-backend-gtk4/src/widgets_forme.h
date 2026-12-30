/* SPDX-License-Identifier: GPL-2.0-or-later */
/* widgets_forme.h — une boîte de jauges dessinée en forme libre (render="shape"). */
#ifndef WIDGETS_FORME_H
#define WIDGETS_FORME_H

#include <gtk/gtk.h>

/* La boîte d'un <hbox render="shape"> ou <vbox render="shape">. Avec la
 * bibliothèque de rendu : une GtkBox qui sait se dessiner en forme libre. Sans
 * elle : une GtkBox ordinaire, et un avertissement. */
GtkWidget *widgets_forme_boite(GtkOrientation orientation, int espacement);

/* À appeler quand la boîte a reçu ses enfants. Si elle ne contient pas que 3 à
 * 12 <levelbar>, elle reste en barres, et un avertissement dit pourquoi.
 * `echos` : le texte de shape-echoes=, ou NULL. */
void widgets_forme_installer(GtkWidget *boite, const char *echos);

#endif
