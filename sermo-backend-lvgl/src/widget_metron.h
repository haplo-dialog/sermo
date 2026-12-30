/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "trend", "ring" et "shape" (lvgl).
 *
 * Ce port n'est lié ni à Cairo, ni à Pango, ni à GLib, et le reste : il vise
 * aussi de petits appareils. Le dessin est fait par le module à part
 * « libsermo-rendus.so.1 » (libsermocore/rendus/sermo_rendus_module.h),
 * demandé au chargeur du système par son nom au premier besoin ; le XML ne le
 * désigne jamais. Il rend des pixels, à fond transparent, que render_lvgl.c
 * pose dans un objet image de LVGL à la place de la barre ou de la boîte.
 *
 * Le choix se fait à la CONSTRUCTION de la fenêtre : module là et premier
 * dessin réussi, c'est l'image ; sinon la barre, ou les barres, comme avant.
 * L'image n'est refaite que quand une valeur ou un point de courbe change.
 */
#ifndef SERMO_LVGL_WIDGET_METRON_H
#define SERMO_LVGL_WIDGET_METRON_H

#define LV_METRON_JAUGES_MAX 12
enum { LV_METRON_ARC = 1, LV_METRON_COURBE, LV_METRON_ANNEAU, LV_METRON_FORME };

/* Ce qu'un nœud porte dans WidgetNode.metron quand render= est demandé et que
 * le module est là. NULL : rendu ordinaire. */
typedef struct {
    int      rendu;
    int      actif;              /* l'image est à l'écran (posé par render_lvgl.c) */
    double   bas, haut;          /* seuils ; NAN : aucun */
    void    *courbe;             /* mémoire de la courbe (render="trend") */
    void    *memoire;            /* relevés de la forme (render="shape") */
    unsigned serie;              /* un de plus à chaque point de courbe */
    int      place_l, place_h;   /* place demandée par le rendu */
    /* Ce qui est à l'écran. */
    unsigned char *pixels;       /* tampon montré, tenu tant qu'il l'est */
    void    *image;              /* lv_image_dsc_t* (render_lvgl.c) */
    int      fait;
    unsigned serie_vue;
    int      n_vus;
    double   vus[LV_METRON_JAUGES_MAX];
} LvMetron;

/* Lit render= (et threshold-low/-high, trend-points, shape-echoes) sur une
 * <levelbar> ou sur une boîte. NULL : pas de rendu demandé, ou pas de module
 * (dit par un avertissement). `attr` : le tag_attr de la balise. */
LvMetron *lv_metron_niveau_lire(void *attr);
LvMetron *lv_metron_boite_lire(void *attr);
/* Un refresh vient de passer sur une jauge de valeur `valeur`. */
void lv_metron_point(LvMetron *m, double valeur);
void lv_metron_liberer(LvMetron *m);

/* Les pixels du rendu, place_l × place_h entiers de 32 bits alpha-rouge-vert-
 * bleu prémultiplié, ou NULL. À rendre par lv_metron_pixels_liberer(). */
unsigned char *lv_metron_pixels_niveau(LvMetron *m, double valeur, double minimum,
                                       double maximum, const double encre[3]);
unsigned char *lv_metron_pixels_boite(LvMetron *m, const double *valeurs,
                                      const double *minimums, const double *maximums,
                                      unsigned n, const double encre[3]);
void lv_metron_pixels_liberer(unsigned char *pixels);

#endif
