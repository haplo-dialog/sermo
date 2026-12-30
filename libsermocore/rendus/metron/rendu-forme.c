/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 *
 * rendu-forme.c — bibliothèque de rendu des jauges (libmetron-rendu).
 * Écrite pour Metron, du même auteur, où elle est sous GPL-3.0-or-later ;
 * placée ici par son auteur sous GPL-2.0-or-later, la licence de sermo
 * (2026-12-28). Voir LICENCES.md.
 */
/* Forme libre : le calcul de la membrane de l'outil d'origine, repris sans son modèle de données. Toute différence de
 * résultat avec l'outil d'origine est un défaut : essai.c le vérifie sur ses cas. */
#include "metron-rendu.h"
#include <math.h>
#include <string.h>

gboolean metron_forme_calculer(MetronForme *b, const MetronFormeEntree *e, guint tranche,
                               const MetronFormeReglages *reg)
{
    if (!b) return FALSE;
    memset(b, 0, sizeof *b);
    b->tranche = -1;
    if (!e || !reg || !e->instants_us || !e->rayons || !e->couleurs || e->axes == 0
        || e->axes > METRON_FORME_AXES_MAX || tranche >= e->tranches)
        return FALSE;
    guint n = e->axes;
    b->axes = n;
    b->tranche = (gint) tranche;
#define R(k, i) e->rayons[(gsize) (k) * n + (i)]
#define EST(k, i) (e->estimees && e->estimees[(gsize) (k) * n + (i)])
    double (*valeurs)[METRON_FORME_AXES_MAX] = g_malloc_n((gsize) tranche + 1, sizeof *valeurs);
    for (guint k = 0; k <= tranche; k++)
        for (guint i = 0; i < n; i++) {
            double v = isfinite(R(k, i)) ? R(k, i) : NAN;
            /* Filtre exponentiel causal : jamais à travers une lacune ni une estimation. */
            if (k && !reg->brut && reg->temps > 0 && !EST(k, i) && !EST(k - 1, i)
                && isfinite(valeurs[k - 1][i]) && isfinite(v)) {
                double u = exp(-(e->instants_us[k] - e->instants_us[k - 1]) / (reg->temps * 1000000.));
                v = v * (1 - u) + valeurs[k - 1][i] * u;
            }
            valeurs[k][i] = v;
        }
    memcpy(b->rayon, valeurs[tranche], sizeof(double) * n);
    if (n < 3 || reg->brut) { g_free(valeurs); return TRUE; }
    guint last = MIN(tranche, MIN(reg->traces, METRON_FORME_ECHOS));
    double ambre[3];
    metron_teinte_lire(METRON_TEINTE_ESTIMEE, ambre);
    for (int j = 0; j < METRON_FORME_ANGLES; j++) {
        double pos = (double) j * n / METRON_FORME_ANGLES;
        guint a = (guint) pos, c = (a + 1) % n;
        double t = pos - a;
        for (guint z = 0; z <= last; z++) {
            guint k = tranche - z;
            if (!isfinite(valeurs[k][a]) || !isfinite(valeurs[k][c])) break;
            gboolean est = EST(k, a) || EST(k, c);
            if (z && est) break;
            double rayon = valeurs[k][a] * (1 - t) + valeurs[k][c] * t, rgb[3];
            for (int u = 0; u < 3; u++) rgb[u] = e->couleurs[a][u] * (1 - t) + e->couleurs[c][u] * t;
            if (reg->espace > 0 && !est) {
                /* Moyenne gaussienne circulaire, arrêtée aux frontières manquantes. */
                double somme = 0, poids = 0, mix[3] = {0};
                for (int dir = -1; dir <= 1; dir += 2)
                    for (int pas = 0; pas < 7; pas++) {
                        guint i = (guint) (((gint) (dir < 0 ? a : c) + dir * pas + 3 * (gint) n) % (gint) n);
                        double dist = (dir < 0 ? t : 1 - t) + pas;
                        if (dist > 4 * reg->espace + .5 || !isfinite(valeurs[k][i]) || EST(k, i)) break;
                        double w = exp(-.5 * dist * dist / (reg->espace * reg->espace));
                        poids += w;
                        somme += w * valeurs[k][i];
                        for (int u = 0; u < 3; u++) mix[u] += w * e->couleurs[i][u];
                    }
                if (poids > 0) {
                    double force = MIN(1., reg->espace / .45);
                    rayon += force * (somme / poids - rayon);
                    for (int u = 0; u < 3; u++) rgb[u] += force * (mix[u] / poids - rgb[u]);
                }
            }
            if (est) memcpy(rgb, ambre, sizeof rgb);
            float *p = b->profil[z][j];
            p[0] = (float) rayon;
            for (int u = 0; u < 3; u++) p[1 + u] = (float) rgb[u];
            if (est) break;
        }
    }
#undef R
#undef EST
    g_free(valeurs);
    return TRUE;
}

/* Un écho, puis la forme : chaque angle relie le suivant seulement si les deux
 * existent. Une lacune laisse donc le contour OUVERT. */
void metron_forme_dessiner(cairo_t *cr, double cx, double cy, double rp, const MetronForme *f,
                           gboolean lumineux)
{
    if (!f || f->tranche < 0 || f->axes < 3 || !isfinite(rp) || rp <= 0) return;
    cairo_save(cr);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    for (int z = METRON_FORME_ECHOS; z >= 0; z--) {
        double force = z ? .45 / (z + 1) : 1;
        for (int j = 0; j < METRON_FORME_ANGLES; j++) {
            const float *p = f->profil[z][j], *q = f->profil[z][(j + 1) % METRON_FORME_ANGLES];
            if (!(p[0] > 0) || !(q[0] > 0) || !isfinite(p[0]) || !isfinite(q[0])) continue;
            double a = -G_PI / 2 + 2 * G_PI * j / METRON_FORME_ANGLES;
            double b = -G_PI / 2 + 2 * G_PI * (j + 1) / METRON_FORME_ANGLES;
            double rgb[3] = { p[1], p[2], p[3] };
            cairo_new_path(cr);
            cairo_move_to(cr, cx + rp * p[0] * cos(a), cy + rp * p[0] * sin(a));
            cairo_line_to(cr, cx + rp * q[0] * cos(b), cy + rp * q[0] * sin(b));
            if (lumineux && z == 0) metron_trait_lumineux(cr, rgb, 2, force);
            else {
                cairo_set_source_rgba(cr, rgb[0], rgb[1], rgb[2], force);
                cairo_set_line_width(cr, z ? 1 : 2);
                cairo_stroke(cr);
            }
        }
    }
    cairo_restore(cr);
}
