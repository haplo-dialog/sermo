/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 *
 * rendu-commun.c — bibliothèque de rendu des jauges (libmetron-rendu).
 * Écrite pour Metron, du même auteur, où elle est sous GPL-3.0-or-later ;
 * placée ici par son auteur sous GPL-2.0-or-later, la licence de sermo
 * (2026-12-28). Voir LICENCES.md.
 */
/* Palettes, lueur, jauge et anneau de libmetron-rendu. */
#include "metron-rendu.h"
#include <math.h>
#include <string.h>

guint metron_rendu_interface(void) { return METRON_RENDU_INTERFACE; }

/* Les cinq palettes de l'outil d'origine, à l'identique. */
static const char *const noms[METRON_PALETTES] = { "Néon", "Boréale", "Solaire", "Contraste", "Classique" };
static const char *const gammes[METRON_PALETTES][METRON_PALETTE_TEINTES] = {
    {"#00ffe1", "#e743ff", "#24afff", "#ff4c94", "#77a4ff", "#ffdb37",
     "#ff346f", "#acff39", "#26d8ff", "#a3ff29", "#ab72ff", "#00ffc4"},
    {"#65fff1", "#8caaff", "#17e7ff", "#8fe0ff", "#75ffc2", "#cbacff",
     "#9376ff", "#8cffdb", "#d7fdff", "#21ffac", "#8899ff", "#d7edff"},
    {"#fff15b", "#ff3e73", "#ff9359", "#fb8277", "#ea5ea3", "#ffe5ae",
     "#ec3ed1", "#f67e47", "#ee3659", "#ffbd50", "#ff81b6", "#ffd1a4"},
    {"#faffff", "#5ab7ff", "#ffff45", "#87ceff", "#ffffff", "#b583ff",
     "#ff70bb", "#ffe550", "#adfbff", "#43ffb5", "#b984ff", "#f6edce"},
    {"#23ffe0", "#ba92ff", "#ffce45", "#f187ab", "#92d176", "#66bcff",
     "#ff557e", "#e9ce7a", "#b9ccd8", "#9ce675", "#da8af8", "#f88744"}};

static MetronPalette borne(MetronPalette p) { return (guint) p < METRON_PALETTES ? p : METRON_PALETTE_NEON; }
const char *metron_palette_teinte(MetronPalette p, guint i) { return gammes[borne(p)][i % METRON_PALETTE_TEINTES]; }
const char *metron_palette_nom(MetronPalette p) { return noms[borne(p)]; }

gboolean metron_teinte_lire(const char *h, double rgb[3])
{
    if (!h || h[0] != '#' || strlen(h) != 7) return FALSE;
    for (int i = 1; i < 7; i++) if (!g_ascii_isxdigit(h[i])) return FALSE;
    guint v = (guint) g_ascii_strtoull(h + 1, NULL, 16);
    for (int j = 0; j < 3; j++) rgb[j] = ((v >> (16 - 8 * j)) & 255) / 255.;
    return TRUE;
}

void metron_trait_lumineux(cairo_t *cr, const double c[3], double largeur, double force)
{
    force = isfinite(force) ? CLAMP(force, 0, 1) : 1;
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    for (int halo = 5; halo > 0; halo--) {      /* mêmes proportions que le globe */
        cairo_set_source_rgba(cr, c[0], c[1], c[2], force * (.028 + (5 - halo) * .014));
        cairo_set_line_width(cr, largeur + halo * 3.3);
        cairo_stroke_preserve(cr);
    }
    cairo_set_source_rgba(cr, c[0], c[1], c[2], force);
    cairo_set_line_width(cr, largeur);
    cairo_stroke(cr);
    cairo_restore(cr);
}

static void trait(cairo_t *cr, const double c[3], double l, gboolean lumineux, double a)
{
    if (lumineux) { metron_trait_lumineux(cr, c, l, a); return; }
    cairo_set_source_rgba(cr, c[0], c[1], c[2], a);
    cairo_set_line_width(cr, l);
    cairo_stroke(cr);
}

/* ─── Jauge ──────────────────────────────────────────────────────────── */
#define DEBUT (G_PI * .75)
#define COURSE (G_PI * 1.5)
gboolean metron_jauge_dessiner(cairo_t *cr, double cx, double cy, double r, const MetronJauge *j)
{
    if (!j || !isfinite(j->minimum) || !isfinite(j->maximum) || !(j->maximum > j->minimum)
        || !isfinite(r) || r <= 4 || !isfinite(cx) || !isfinite(cy))
        return FALSE;
    double e = MAX(3, r * .12);
#define angle(v) (DEBUT + COURSE * CLAMP(((v) - j->minimum) / (j->maximum - j->minimum), 0, 1))
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, DEBUT, DEBUT + COURSE);              /* piste */
    cairo_set_source_rgba(cr, .62, .67, .79, .22);
    cairo_set_line_width(cr, e * 1.6);
    cairo_stroke(cr);
    const double zone[3] = { .64, 0, .11 };                         /* au-delà des seuils */
    if (isfinite(j->seuil_haut) && j->seuil_haut < j->maximum) {
        cairo_arc(cr, cx, cy, r, angle(j->seuil_haut), DEBUT + COURSE);
        cairo_set_source_rgba(cr, zone[0], zone[1], zone[2], .7); cairo_set_line_width(cr, e * 1.6); cairo_stroke(cr);
    }
    if (isfinite(j->seuil_bas) && j->seuil_bas > j->minimum) {
        cairo_arc(cr, cx, cy, r, DEBUT, angle(j->seuil_bas));
        cairo_set_source_rgba(cr, zone[0], zone[1], zone[2], .7); cairo_set_line_width(cr, e * 1.6); cairo_stroke(cr);
    }
    for (int i = 0; i <= 10; i++) {                                 /* graduations */
        double a = DEBUT + COURSE * i / 10, r1 = r - e * (i % 5 ? 1.5 : 2.2);
        cairo_move_to(cr, cx + r1 * cos(a), cy + r1 * sin(a));
        cairo_line_to(cr, cx + (r - e) * cos(a), cy + (r - e) * sin(a));
        cairo_set_source_rgba(cr, .62, .67, .79, .8); cairo_set_line_width(cr, 1.5); cairo_stroke(cr);
    }
    if (isfinite(j->valeur)) {                                       /* NAN : absente, aucun arc */
        cairo_new_path(cr);
        cairo_arc(cr, cx, cy, r, DEBUT, MAX(angle(j->valeur), DEBUT + .001));
        trait(cr, j->rgb, e, j->lumineux, 1);
    }
    cairo_restore(cr);
    return TRUE;
#undef angle
}

/* ─── Anneau ─────────────────────────────────────────────────────────── */
gboolean metron_anneau_dessiner(cairo_t *cr, double cx, double cy, double r, double epaisseur,
                                const double *parts, guint n, double total,
                                const double (*couleurs)[3], gboolean lumineux)
{
    if (!parts || !couleurs || n == 0 || n > 12 || !isfinite(r) || r <= 2
        || !isfinite(epaisseur) || epaisseur <= 0 || !isfinite(cx) || !isfinite(cy))
        return FALSE;
    double somme = 0;
    for (guint i = 0; i < n; i++) {
        if (isnan(parts[i])) continue;                               /* absente */
        if (!isfinite(parts[i]) || parts[i] < 0) return FALSE;
        somme += parts[i];
    }
    if (isnan(total)) total = somme;
    if (!isfinite(total) || total <= 0 || somme > total * (1 + 1e-9)) return FALSE;
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_BUTT);
    cairo_new_path(cr);
    cairo_arc(cr, cx, cy, r, 0, 2 * G_PI);                           /* le reste : piste */
    cairo_set_source_rgba(cr, .62, .67, .79, .22);
    cairo_set_line_width(cr, epaisseur);
    cairo_stroke(cr);
    double a = -G_PI / 2, jeu = n > 1 ? .03 : 0;
    for (guint i = 0; i < n; i++) {
        if (isnan(parts[i]) || parts[i] <= 0) continue;
        double b = a + 2 * G_PI * parts[i] / total;
        if (b - a > 2 * jeu) {
            cairo_new_path(cr);
            cairo_arc(cr, cx, cy, r, a + jeu, b - jeu);
            trait(cr, couleurs[i], epaisseur, lumineux, 1);
        }
        a = b;
    }
    cairo_restore(cr);
    return TRUE;
}
