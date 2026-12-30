/* SPDX-License-Identifier: GPL-2.0-or-later */
/* widgets_anneau.h — une boîte de jauges dessinée en anneau (render="ring"). */
#ifndef WIDGETS_ANNEAU_H
#define WIDGETS_ANNEAU_H

#include <gtk/gtk.h>

/* À appeler quand la boîte a reçu ses enfants. Si la bibliothèque de rendu est
 * là et que la boîte ne contient que des <levelbar> dont l'étendue part de
 * zéro, son dessin devient un anneau ; sinon elle reste telle quelle, et un
 * avertissement dit pourquoi. */
void widgets_anneau_installer(GtkWidget *boite);

#endif
