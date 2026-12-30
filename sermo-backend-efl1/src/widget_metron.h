/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "trend", "ring" et "shape" (efl1).
 *
 * Mêmes attributs et mêmes dessins que sur gtk3, gtk4, fltk1 et qt6. EFL ne
 * « redessine » pas un widget : on pose des objets et l'on change leurs
 * propriétés. Le dessin est donc fait dans une image
 * (libsermocore/rendus/sermo_metron_image.c), sur fond transparent, et posé
 * dans un objet image d'Evas :
 *   - la jauge en arc et la courbe REMPLACENT la barre de progression à
 *     l'écran. Le choix se fait à la création (bibliothèque là, bornes qui
 *     font une étendue), pas à chaque affichage comme sur les autres ports ;
 *   - l'anneau et la forme libre : la boîte montre soit l'image, soit ses
 *     barres, et bascule selon que le dessin est possible ou non.
 * La valeur d'une jauge reste dans sa structure Niveau, image ou barre.
 *
 * Le thème d'EFL est sombre (voir widget_image.c) : les textes du dessin sont
 * écrits en clair, sans interroger le thème.
 */
#ifndef SERMO_EFL_WIDGET_METRON_H
#define SERMO_EFL_WIDGET_METRON_H

#include <Elementary.h>
#include "tag_attributes.h"

/* Ce que toute <levelbar> porte sous la clé « niveau » (widget_levelbar.c). */
typedef struct { double min, max, valeur; } Niveau;

/* L'objet image d'une jauge render="gauge" ou "trend", ou NULL : pas de rendu
 * demandé ou pas de rendu possible (dit par un avertissement) — l'appelant
 * crée alors sa barre de progression. L'objet rendu n'a pas encore son Niveau. */
Evas_Object *efl_metron_niveau_creer(Evas_Object *parent, tag_attr *attr, double min, double max);
/* 1 si `jauge` est une image de rendu, 0 si c'est une barre de progression. */
int  efl_metron_niveau_est_image(Evas_Object *jauge);
/* La valeur de la jauge vient de changer : son image, et celle de sa boîte si
 * elle en a une, sont refaites. Sans effet sur une barre hors de toute boîte
 * de rendu. */
void efl_metron_niveau_change(Evas_Object *jauge);
/* Un refresh vient de passer : un point de plus sur la courbe. */
void efl_metron_niveau_point(Evas_Object *jauge);

/* La boîte d'un <hbox render="ring|shape"> ou <vbox …>, une fois ses enfants
 * rangés dans `boite`. Rend l'objet à poser dans la fenêtre : `boite` elle-même
 * s'il n'y a pas de rendu, sinon une boîte qui montre l'image ou `boite`. */
Evas_Object *efl_metron_boite(Evas_Object *boite, Evas_Object **enfants, const int *types,
                              int n, tag_attr *attr);

#endif
