/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "ring" et "shape" (html).
 *
 * Ce port n'est lié ni à Cairo, ni à Pango, ni à GLib, et le reste. Le dessin
 * est fait par un module à part, « libsermo-rendus.so.1 »
 * (libsermocore/rendus/sermo_rendus_module.h), demandé au chargeur du système
 * par son nom au premier besoin ; le XML ne le désigne jamais. Il rend une
 * image PNG à fond transparent, glissée dans la page en adresse « data: »,
 * dans une balise <img> à la place du <progress> ou de la boîte.
 *
 * Module absent, d'un autre numéro d'interface, SERMO_NO_METRON=1, bibliothèque
 * de rendu absente, contenu refusé : la page est écrite comme d'habitude, au
 * caractère près.
 *
 * render="trend" et shape-echoes ne sont PAS dessinés ici : une page ne vit
 * pas, aucun refresh n'y arrive ; la courbe n'aurait qu'un point et il n'y
 * aurait jamais d'écho. render="trend" donne donc la barre ordinaire.
 */
#ifndef SERMO_HTML_WIDGET_METRON_H
#define SERMO_HTML_WIDGET_METRON_H

enum { HTML_METRON_AUCUN = 0, HTML_METRON_ARC, HTML_METRON_ANNEAU, HTML_METRON_FORME };

/* Lit render= sur une <levelbar> (rend HTML_METRON_ARC ou AUCUN) et ses
 * seuils ; sur une boîte (ANNEAU, FORME ou AUCUN). AUCUN aussi quand le module
 * n'est pas là : c'est dit par un avertissement. `attr` : le tag_attr. */
int  html_metron_niveau_lire(void *attr, double *bas, double *haut);
int  html_metron_boite_lire(void *attr);

/* L'adresse « data: » de l'image, ou NULL. À libérer par html_metron_liberer().
 * `sombre` : page en thème sombre (textes clairs). */
char *html_metron_jauge(double valeur, double minimum, double maximum, double bas,
                        double haut, int sombre, int *largeur, int *hauteur);
char *html_metron_boite(int rendu, const double *valeurs, const double *minimums,
                        const double *maximums, unsigned n, int sombre,
                        int *largeur, int *hauteur);
void  html_metron_liberer(char *adresse);

#endif
