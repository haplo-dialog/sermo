/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 *
 * rendu-oscilloscope.c — bibliothèque de rendu des jauges (libmetron-rendu).
 * Écrite pour Metron, du même auteur, où elle est sous GPL-3.0-or-later ;
 * placée ici par son auteur sous GPL-2.0-or-later, la licence de sermo
 * (2026-12-28). Voir LICENCES.md.
 */
#include "metron-rendu.h"
#include <math.h>
#include <string.h>

typedef struct {
    guint debut, longueur, bord;
    gboolean verrouille;
} FenetreOnde;

typedef struct { double red, green, blue; } Couleur;
static const Couleur teintes[] = {{.13, .96, .88}, {.90, .43, 1}};

static double valeur(const float *onde, guint trame, guint canal, guint voies)
{
    float amplitude;
    memcpy(&amplitude, (const guint8 *)onde + ((gsize)voies * trame + canal) * sizeof amplitude, sizeof amplitude);
    return isfinite(amplitude) ? CLAMP(amplitude, -1, 1) : 0;
}

static FenetreOnde selectionner_fenetre(const MetronOscilloReglages *o, const float *onde,
                                         guint trames, guint voies, guint frequence)
{
    guint largeur = CLAMP((guint64)o->millisecondes * frequence / 1000, 2, trames);
    FenetreOnde fenetre = {.debut = trames - largeur, .longueur = largeur, .bord = largeur / 5};
    if (o->canal == METRON_DECLENCHEMENT_LIBRE || fenetre.bord < 1)
        return fenetre;
    guint canal = o->canal == METRON_DECLENCHEMENT_DROITE && voies == 2 ? 1 : 0;
    for (guint i = fenetre.debut + fenetre.bord; i >= fenetre.bord; i--) {
        double a = valeur(onde, i - 1, canal, voies), b = valeur(onde, i, canal, voies);
        gboolean franchi = o->descendant ? a >= o->seuil && b < o->seuil
                                         : a <= o->seuil && b > o->seuil;
        if (franchi) {
            fenetre.debut = i - fenetre.bord;
            fenetre.verrouille = TRUE;
            break;
        }
    }
    return fenetre;
}

static void texte(cairo_t *cr, double x, double y, const char *s)
{
    cairo_move_to(cr, x, y);
    cairo_show_text(cr, s);
    cairo_new_path(cr);
}

static void trait(cairo_t *cr, double x, double y, double fin_x, double fin_y)
{
    cairo_move_to(cr, x, y);
    cairo_line_to(cr, fin_x, fin_y);
    cairo_stroke(cr);
}

static void grille(cairo_t *cr, double x, double milieu, double w, double amplitude)
{
    cairo_set_source_rgba(cr, .60, .70, .90, .17);
    cairo_set_line_width(cr, 1);
    for (int i = 0; i <= 10; i++)
        trait(cr, x + w * i / 10, milieu - amplitude, x + w * i / 10, milieu + amplitude);
    for (int i = -2; i <= 2; i++)
        trait(cr, x, milieu + amplitude * i / 2, x + w, milieu + amplitude * i / 2);
}

static double dessiner_voie(cairo_t *cr, const float *onde, FenetreOnde f, guint canal, guint voies,
                            double x, double milieu, double w, double amplitude, double echelle)
{
    guint colonnes = MAX(1, (guint)w);
    double pic = 0;
    if (f.longueur <= colonnes) {
        for (guint i = 0; i < f.longueur; i++) {
            double v = valeur(onde, f.debut + i, canal, voies);
            double px = x + w * i / (f.longueur - 1), py = milieu - amplitude * CLAMP(v / echelle, -1, 1);
            pic = MAX(pic, fabs(v));
            if (i == 0)
                cairo_move_to(cr, px, py);
            else
                cairo_line_to(cr, px, py);
        }
    } else {
        for (guint i = 0; i < colonnes; i++) {
            guint debut = f.longueur * i / colonnes, fin = f.longueur * (i + 1) / colonnes;
            double minimum = 1, maximum = -1;
            for (guint j = debut; j < fin; j++) {
                double v = valeur(onde, f.debut + j, canal, voies);
                minimum = MIN(minimum, v);
                maximum = MAX(maximum, v);
            }
            pic = MAX(pic, MAX(fabs(minimum), fabs(maximum)));
            double px = x + w * i / MAX(1, colonnes - 1);
            cairo_move_to(cr, px, milieu - amplitude * CLAMP(minimum / echelle, -1, 1));
            cairo_line_to(cr, px, milieu - amplitude * CLAMP(maximum / echelle, -1, 1) + .25);
        }
    }
    const Couleur c = teintes[canal];
    cairo_set_source_rgba(cr, c.red, c.green, c.blue, .19);
    cairo_set_line_width(cr, 4.5);
    cairo_stroke_preserve(cr);
    cairo_set_source_rgba(cr, c.red, c.green, c.blue, .95);
    cairo_set_line_width(cr, 1.15);
    cairo_stroke(cr);
    return pic;
}

void metron_oscilloscope_dessiner(cairo_t *cr, int w, int h, const float *onde,
                                  guint trames, guint voies, guint frequence,
                                  const MetronOscilloReglages *reglages)
{
    if (w < 80 || h < 115 || voies < 1 || voies > 2 || !reglages)
        return;

    MetronOscilloReglages normalises = *reglages;
    normalises.millisecondes = CLAMP(normalises.millisecondes, 1, 1000);
    normalises.seuil = isfinite(normalises.seuil) ? CLAMP(normalises.seuil, -1, 1) : 0;
    normalises.echelle = isfinite(normalises.echelle) ? CLAMP(normalises.echelle, .01, 1) : 1;
    const MetronOscilloReglages *o = &normalises;
    cairo_save(cr);
    if (!o->transparent) {
        cairo_set_source_rgb(cr, .025, .038, .081);
        cairo_paint(cr);
    }
    cairo_select_font_face(cr, "DejaVu Sans Mono", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 11);
    cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
    cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);
    cairo_set_source_rgba(cr, .86, .92, 1, .95);
    if (o->mesures)
        texte(cr, 12, 19, voies == 2 ? "Oscilloscope stéréo" : "Oscilloscope Metron · mono");

    if (!onde || trames < 2 || !frequence) {
        if (o->mesures)
            texte(cr, 12, 45, "En attente d’un signal audio");
        cairo_restore(cr);
        return;
    }
    FenetreOnde f = selectionner_fenetre(o, onde, trames, voies, frequence);
    double x = 14, largeur = w - 28, a = (h - 108.) / (2 * voies);
    for (guint c = 0; c < voies; c++) {
        double milieu = 54 + a * (1 + c * 2) + c * 13;
        if (o->mesures) {
            grille(cr, x, milieu, largeur, a);
            if (f.verrouille) {
                double position = x + largeur * f.bord / (f.longueur - 1);
                cairo_set_source_rgba(cr, 1, .78, .35, .50);
                trait(cr, position, milieu - a, position, milieu + a);
                if ((voies == 1 || o->canal == c + 1) && fabs(o->seuil) <= o->echelle) {
                    double y = milieu - a * o->seuil / o->echelle;
                    trait(cr, x, y, x + largeur, y);
                }
            }
        }
        double pic = dessiner_voie(cr, onde, f, c, voies, x, milieu, largeur, a, o->echelle);
        if (o->mesures) {
            char libelle[70];
            g_snprintf(libelle, sizeof libelle, "%s  ·  crête %.1f %%", voies == 1 ? "Mono" : c ? "Droite" : "Gauche", 100 * pic);
            cairo_set_source_rgba(cr, teintes[c].red, teintes[c].green, teintes[c].blue, 1);
            texte(cr, x, milieu - a - 7, libelle);
        }
    }
    if (o->mesures) {
        char libelle[100];
        double duree = 1000. * (f.longueur - 1) / frequence;
        const char *etat = o->canal == METRON_DECLENCHEMENT_LIBRE ? "Libre" :
                           f.verrouille ? "Déclenché" : "Seuil non franchi · balayage libre";
        g_snprintf(libelle, sizeof libelle, "%.2f ms  ·  ±%.0f %%  ·  %s", duree, 100 * o->echelle, etat);
        cairo_set_source_rgba(cr, .76, .85, 1, .93);
        texte(cr, x, h - 12, libelle);
    }
    cairo_restore(cr);
}

