/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "trend", "ring" et "shape" (sdl3).
 *
 * Mêmes attributs et mêmes dessins que sur gtk3, gtk4, fltk1, qt6 et efl1. Ce
 * port redessine toute sa fenêtre à chaque image, avec Dear ImGui et OpenGL.
 * Le dessin est fait dans une image (libsermocore/rendus/sermo_metron_image.c)
 * envoyée en TEXTURE, affichée à la place de la barre ou de la boîte. L'image
 * n'est refaite que quand une valeur, un point de courbe ou la taille change,
 * pas à chaque image de la fenêtre (render.cpp). Quand elle ne peut pas être
 * faite, le nœud est rendu comme d'habitude : la barre, ou les barres.
 */
#ifndef SERMO_SDL3_WIDGET_METRON_H
#define SERMO_SDL3_WIDGET_METRON_H

#ifdef __cplusplus
extern "C" {
#endif

#define SDL_METRON_JAUGES_MAX 12
enum { SDL_METRON_ARC = 1, SDL_METRON_COURBE, SDL_METRON_ANNEAU, SDL_METRON_FORME };

/* Ce qu'un nœud porte dans WidgetNode.metron quand render= est demandé et
 * possible. NULL : rendu ordinaire. */
typedef struct {
    int      rendu;
    double   bas, haut;          /* seuils ; NAN : aucun */
    void    *courbe;             /* mémoire de la courbe (render="trend") */
    void    *memoire;            /* relevés de la forme (render="shape") */
    unsigned serie;              /* un de plus à chaque point de courbe */
    int      place_l, place_h;   /* place demandée par le rendu */
    /* Le dernier dessin, pour ne le refaire que s'il le faut. */
    unsigned texture;
    int      l, h, fait, echec;
    unsigned serie_vue;
    int      n_vus;
    double   vus[SDL_METRON_JAUGES_MAX];
} SdlMetron;

struct tag_attr_s;
/* Lit render= (et threshold-low/-high, trend-points, shape-echoes) sur une
 * <levelbar> ou sur une boîte. NULL : pas de rendu demandé, ou pas possible
 * (dit par un avertissement). `attr` : le tag_attr de la balise. */
SdlMetron *sdl_metron_niveau_lire(void *attr);
SdlMetron *sdl_metron_boite_lire(void *attr);
/* Un refresh vient de passer sur une jauge de valeur `valeur`. */
void sdl_metron_point(SdlMetron *m, double valeur);
/* Libère tout sauf la texture (rendue au pilote à la fermeture). */
void sdl_metron_liberer(SdlMetron *m);

#ifdef __cplusplus
}
#endif
#endif
