/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 *
 * essai.c — bibliothèque de rendu des jauges (libmetron-rendu).
 * Écrite pour Metron, du même auteur, où elle est sous GPL-3.0-or-later ;
 * placée ici par son auteur sous GPL-2.0-or-later, la licence de sermo
 * (2026-12-28). Voir LICENCES.md.
 */
/* Banc de libmetron-rendu : interface, palettes, forme (cas du banc de l'outil
 * d'origine, repris à l'identique), jauge et anneau relus dans les pixels, entrées
 * hostiles. Aucun affichage : surfaces Cairo en mémoire. */
#include "metron-rendu.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int ko = 0;
#define V(c, m) do { if (c) printf("  OK     %s\n", m); else { printf("  ECHEC  %s\n", m); ko++; } } while (0)

typedef struct { cairo_surface_t *s; cairo_t *cr; } Toile;
static Toile toile(int w, int h)
{
    Toile t = { cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h), NULL };
    t.cr = cairo_create(t.s);
    cairo_set_source_rgb(t.cr, 0, 0, 0); cairo_paint(t.cr);
    return t;
}
static void fin(Toile t) { cairo_destroy(t.cr); cairo_surface_destroy(t.s); }
static guint32 pixel(Toile t, int x, int y)
{
    cairo_surface_flush(t.s);
    return ((guint32 *) (cairo_image_surface_get_data(t.s) + y * cairo_image_surface_get_stride(t.s)))[x] & 0xffffff;
}
/* Le pixel est-il proche de la couleur (r, g, b) ? */
static gboolean proche(guint32 p, const double c[3])
{
    int r = p >> 16 & 255, g = p >> 8 & 255, b = p & 255;
    return abs(r - (int) (c[0] * 255)) < 40 && abs(g - (int) (c[1] * 255)) < 40 && abs(b - (int) (c[2] * 255)) < 40;
}
static guint colores(Toile t)
{
    guint n = 0; cairo_surface_flush(t.s);
    int w = cairo_image_surface_get_width(t.s), h = cairo_image_surface_get_height(t.s);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) n += pixel(t, x, y) != 0;
    return n;
}

int main(void)
{
    puts("== interface et palettes ==");
    V(metron_rendu_interface() == METRON_RENDU_INTERFACE, "version d'interface annoncée");
    V(!strcmp(metron_palette_nom(METRON_PALETTE_SOLAIRE), "Solaire") && !strcmp(metron_palette_teinte(METRON_PALETTE_NEON, 0), "#00ffe1"),
      "palettes de l'outil d'origine, à l'identique");
    V(!strcmp(metron_palette_teinte(METRON_PALETTE_NEON, 12), "#00ffe1") && !strcmp(metron_palette_nom(99), "Néon"),
      "teintes répétées après douze ; palette inconnue : Néon");
    double c[3];
    V(metron_teinte_lire("#ffb128", c) && fabs(c[0] - 1) < 1e-9 && !metron_teinte_lire("#12345", c) && !metron_teinte_lire("ffb128x", c) && !metron_teinte_lire(NULL, c),
      "lecture des teintes, refus des formes fausses");

    puts("== forme : le cas du banc de l'outil d'origine ==");
    /* Rayons produits par l'outil d'origine pour son banc. */
    const double ray[4][4] = { {.384, .461, .538, .615}, {1, .461, .538, .615}, {NAN, .461, .538, .615}, {.384, .461, .538, .615} };
    const gint64 inst[4] = { 1000000, 1500000, 2000000, 2500000 };
    const double coul[4][3] = { {0, 1, .88}, {.9, .26, 1}, {.14, .69, 1}, {1, .3, .58} };
    MetronFormeEntree e = { 4, 4, inst, &ray[0][0], NULL, coul };
    MetronFormeReglages reg = { .traces = 3, .temps = .5 };
    static MetronForme f;
    double attendu = 1 - (1 - .384) * exp(-1.);
    V(metron_forme_calculer(&f, &e, 1, &reg) && fabs(f.rayon[0] - attendu) < 1e-10 && fabs(f.profil[0][0][0] - attendu) < 1e-6
      && fabs(f.profil[1][0][0] - .384) < 1e-6, "filtre temporel : la valeur de l'outil d'origine, écho compris");
    reg.espace = .45; metron_forme_calculer(&f, &e, 1, &reg);
    V(f.profil[0][0][0] < attendu, "lissage entre axes : le pic s'abaisse, comme dans l'outil d'origine");
    metron_forme_calculer(&f, &e, 2, &reg);
    gboolean ouvert = isnan(f.rayon[0]);
    for (int z = 0; z <= 3; z++) ouvert = ouvert && f.profil[z][0][0] == 0;
    V(ouvert, "mesure absente : rayon NAN, secteur ouvert sur toutes les traces");
    metron_forme_calculer(&f, &e, 3, &reg);
    V(fabs(f.rayon[0] - .384) < 1e-10 && f.profil[2][0][0] == 0, "après une lacune : pas de filtre à travers, écho coupé");
    const gboolean est[16] = { [12] = TRUE };
    e.estimees = est; reg.espace = 0; metron_forme_calculer(&f, &e, 3, &reg);
    double ambre[3]; metron_teinte_lire(METRON_TEINTE_ESTIMEE, ambre);
    V(fabs(f.profil[0][0][1] - ambre[0]) < 1e-6 && fabs(f.profil[0][0][2] - ambre[1]) < 1e-6 && f.profil[1][0][0] == 0,
      "valeur estimée : dessinée en ambre, sans écho derrière");
    e.estimees = NULL; reg.brut = TRUE; metron_forme_calculer(&f, &e, 1, &reg);
    V(fabs(f.rayon[0] - 1) < 1e-12 && f.profil[0][0][0] == 0, "brut : rayon non filtré, aucun profil");
    reg.brut = FALSE;

    puts("== forme : dessin ==");
    Toile t = toile(200, 200);
    metron_forme_calculer(&f, &e, 2, &reg);
    metron_forme_dessiner(t.cr, 100, 100, 80, &f, TRUE);
    /* Axe 0 (nord) absent : rien au nord ; axe 2 (sud) présent, rayon .538. */
    gboolean nord_vide = TRUE; for (int y = 5; y < 100 - 20; y++) nord_vide = nord_vide && pixel(t, 100, y) == 0;
    gboolean sud = FALSE; for (int y = 100 + 30; y < 100 + 55; y++) sud = sud || pixel(t, 100, y) != 0;
    V(nord_vide && sud, "contour ouvert au nord, là où la mesure manque ; tracé au sud");
    fin(t);

    puts("== jauge ==");
    t = toile(200, 200);
    MetronJauge j = { .valeur = 50, .minimum = 0, .maximum = 100, .seuil_bas = NAN, .seuil_haut = 85, .rgb = {0, 1, .88} };
    V(metron_jauge_dessiner(t.cr, 100, 100, 80, &j), "jauge dessinée");
    /* 50 % sur 270° depuis 135° : l'arc atteint le haut (270°), pas la droite (0°). */
    /* 50 % sur 270° depuis 135° : l'arc finit en haut (270°). Avant (255°) il est tracé, après (285°) non. */
    int ax = 100 + (int) lround(80 * cos(G_PI * 255 / 180)), ay = 100 + (int) lround(80 * sin(G_PI * 255 / 180));
    int bx = 100 + (int) lround(80 * cos(G_PI * 285 / 180)), by = 100 + (int) lround(80 * sin(G_PI * 285 / 180));
    V(proche(pixel(t, ax, ay), j.rgb) && !proche(pixel(t, bx, by), j.rgb) && !proche(pixel(t, 180, 100), j.rgb),
      "l'arc s'arrête à la moitié de la course");
    fin(t);
    t = toile(200, 200); j.valeur = NAN; metron_jauge_dessiner(t.cr, 100, 100, 80, &j);
    V(!proche(pixel(t, ax, ay), j.rgb) && colores(t) > 0, "valeur absente : la piste seule, aucun arc");
    fin(t);
    t = toile(200, 200); j.valeur = 50; j.maximum = 0;
    V(!metron_jauge_dessiner(t.cr, 100, 100, 80, &j) && colores(t) == 0, "bornes inversées : refus, rien de dessiné");
    j.maximum = NAN; V(!metron_jauge_dessiner(t.cr, 100, 100, 80, &j), "borne non finie : refus");
    j.maximum = 100; V(!metron_jauge_dessiner(t.cr, 100, 100, 1, &j) && !metron_jauge_dessiner(t.cr, 100, 100, 80, NULL), "rayon minuscule ou jauge absente : refus");
    fin(t);

    puts("== anneau ==");
    const double cl[3][3] = { {1, 0, 1}, {0, .6, 1}, {1, 1, 0} };
    t = toile(200, 200);
    double p[3] = { 25, 25, NAN };
    V(metron_anneau_dessiner(t.cr, 100, 100, 70, 14, p, 3, 100, cl, FALSE), "anneau dessiné");
    /* Part 0 : de −90° à 0° (quart nord-est) ; part 1 : de 0° à 90° ; au-delà : piste. */
    V(proche(pixel(t, 150, 50), cl[0]) && proche(pixel(t, 150, 150), cl[1]) && !proche(pixel(t, 50, 150), cl[2]),
      "chaque part à sa place ; la part absente n'est pas dessinée");
    fin(t);
    t = toile(200, 200);
    double neg[2] = { 10, -1 }, trop[2] = { 80, 30 }, inf[2] = { 1, INFINITY }, rien[2] = { NAN, NAN };
    V(!metron_anneau_dessiner(t.cr, 100, 100, 70, 14, neg, 2, NAN, cl, FALSE), "part négative : refus");
    V(!metron_anneau_dessiner(t.cr, 100, 100, 70, 14, trop, 2, 100, cl, FALSE), "parts au-delà du total : refus");
    V(!metron_anneau_dessiner(t.cr, 100, 100, 70, 14, inf, 2, NAN, cl, FALSE), "part infinie : refus");
    V(!metron_anneau_dessiner(t.cr, 100, 100, 70, 14, rien, 2, NAN, cl, FALSE), "toutes absentes, total inconnu : refus");
    V(!metron_anneau_dessiner(t.cr, 100, 100, 70, 14, p, 13, NAN, cl, FALSE), "plus de douze parts : refus");
    V(colores(t) == 0, "aucun refus n'a dessiné quoi que ce soit");
    fin(t);

    puts("== entrées hostiles ==");
    V(!metron_forme_calculer(NULL, &e, 0, &reg) && !metron_forme_calculer(&f, NULL, 0, &reg) && !metron_forme_calculer(&f, &e, 4, &reg)
      && f.tranche == -1, "forme : entrée absente ou tranche hors bornes, forme vide");
    MetronFormeEntree g = e; g.axes = METRON_FORME_AXES_MAX + 1;
    V(!metron_forme_calculer(&f, &g, 0, &reg), "trop d'axes : refus");
    const double deux[2] = { .5, .5 }; g = e; g.axes = 2; g.tranches = 1; g.rayons = deux;
    V(metron_forme_calculer(&f, &g, 0, &reg) && f.profil[0][0][0] == 0, "deux axes : rayons seuls, pas de contour");
    t = toile(50, 50); metron_forme_dessiner(t.cr, 25, 25, 20, &f, TRUE); metron_forme_dessiner(t.cr, 25, 25, NAN, &f, TRUE);
    metron_forme_dessiner(t.cr, 25, 25, 20, NULL, TRUE);
    V(colores(t) == 0, "rien de dessiné pour une forme impossible");
    fin(t);
    GRand *r = g_rand_new_with_seed(20261218);
    double hasard[40 * 12]; gint64 ti[40]; double cc[12][3] = {{0}}; gboolean es[40 * 12];
    for (int essai = 0; essai < 3000; essai++) {
        guint n = g_rand_int_range(r, 1, 13), k = g_rand_int_range(r, 1, 41);
        for (guint i = 0; i < n * k; i++) {
            int q = g_rand_int_range(r, 0, 12);
            hasard[i] = q == 0 ? NAN : q == 1 ? INFINITY : q == 2 ? -3 : g_rand_double_range(r, 0, 1.2);
            es[i] = !g_rand_int_range(r, 0, 6);
        }
        for (guint i = 0; i < k; i++) ti[i] = g_rand_int_range(r, 0, 2) ? (gint64) i * 300000 : (gint64) g_rand_int(r) * 1000003;
        MetronFormeEntree h = { n, k, ti, hasard, g_rand_boolean(r) ? es : NULL, (const double (*)[3]) cc };
        MetronFormeReglages hr = { g_rand_double_range(r, -1, 3), g_rand_double_range(r, -1, 4), g_rand_int_range(r, 0, 9), !g_rand_int_range(r, 0, 9) };
        metron_forme_calculer(&f, &h, g_rand_int_range(r, 0, k), &hr);
        t = toile(64, 64); metron_forme_dessiner(t.cr, 32, 32, 28, &f, g_rand_boolean(r)); fin(t);
    }
    g_rand_free(r);
    V(TRUE, "3 000 formes au hasard (NAN, infinis, négatifs, temps fous) : ni plantage ni accès hors limites");
    printf("rendu : %s\n", ko ? "ECHECS" : "tout passe");
    return ko != 0;
}
