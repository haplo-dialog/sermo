/* SPDX-License-Identifier: GPL-2.0-or-later */
/* widgets_forme.h — une boîte de jauges dessinée en forme libre (render="shape"). */
#ifndef WIDGETS_FORME_H
#define WIDGETS_FORME_H

#include <gtk/gtk.h>

/* À appeler quand la boîte a reçu ses enfants. Si la bibliothèque de rendu est
 * là et que la boîte ne contient que 3 à 12 <levelbar>, son dessin devient une
 * forme libre, un axe par jauge ; sinon elle reste telle quelle, et un
 * avertissement dit pourquoi. `echos` : le texte de shape-echoes=, ou NULL. */
void widgets_forme_installer(GtkWidget *boite, const char *echos);

#endif
