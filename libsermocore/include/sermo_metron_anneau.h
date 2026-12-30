/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_anneau.h — le tracé d'un anneau de parts, commun aux ports gtk.
 *
 * <hbox render="ring"> ou <vbox render="ring"> autour de plusieurs <levelbar> :
 * quand la bibliothèque de rendu est là (sermo_metron.h), la boîte dessine UN
 * anneau, une part par jauge, à la place de ses barres. Chaque port rassemble
 * les valeurs de ses jauges et appelle sermo_metron_anneau_tracer() ; ce
 * fichier ne connaît ni GTK3 ni GTK4, seulement Cairo et Pango.
 *
 * La bibliothèque ne trace aucun texte. Sont écrits ici : le total au centre,
 * un numéro sur chaque part, et la légende « numéro, valeur ». Le numéro est là
 * pour que la teinte ne soit jamais le seul lien entre une part et sa valeur.
 *
 * Fichier d'en-tête seul, fonctions « static » : le cœur n'en sait rien.
 */
#ifndef SERMO_METRON_ANNEAU_H
#define SERMO_METRON_ANNEAU_H

#include <math.h>
#include <pango/pangocairo.h>
#include "sermo_metron.h"

/* Place demandée par une boîte en anneau : l'anneau à gauche, la légende à droite. */
#define SERMO_METRON_ANNEAU_LARGEUR 300
#define SERMO_METRON_ANNEAU_HAUTEUR 170

/* Écrit `texte` à la taille donnée en pixels, centré sur (x, y) ou partant de x. */
static inline void sermo_metron_anneau_ecrire(cairo_t *cr, PangoContext *pango,
	const char *texte, double x, double y, double taille, gboolean gras, gboolean centre)
{
	PangoLayout          *trace = pango_layout_new(pango);
	PangoFontDescription *police = pango_font_description_new();
	int                   l, h;

	pango_layout_set_text(trace, texte, -1);
	pango_font_description_set_absolute_size(police, taille * PANGO_SCALE);
	if (gras)
		pango_font_description_set_weight(police, PANGO_WEIGHT_BOLD);
	pango_layout_set_font_description(trace, police);
	pango_font_description_free(police);
	pango_layout_get_pixel_size(trace, &l, &h);
	cairo_move_to(cr, centre ? x - l / 2.0 : x, y - h / 2.0);
	pango_cairo_show_layout(cr, trace);
	g_object_unref(trace);
}

/* Trace l'anneau des `n` parts, son total, ses numéros et sa légende dans une
 * surface de `largeur` × `hauteur`, avec l'encre du thème (rouge, vert, bleu,
 * alpha). FALSE, et RIEN n'est tracé : bibliothèque ou palette absente, aucune
 * part ou plus de douze, part négative ou non finie, total nul, place trop
 * petite. L'appelant dessine alors ses barres. */
static inline gboolean sermo_metron_anneau_tracer(cairo_t *cr, PangoContext *pango,
	int largeur, int hauteur, const double *parts, guint n, const double encre[4])
{
	const SermoMetron *metron = sermo_metron();
	double  couleurs[SERMO_METRON_PARTS_MAX][3];
	char    tampon[G_ASCII_DTOSTR_BUF_SIZE], ligne[G_ASCII_DTOSTR_BUF_SIZE + 16];
	double  total = 0.0, cx, cy, rayon, epaisseur, angle, pas, x, y;
	guint   i;

	if (!metron->anneau || n == 0 || n > SERMO_METRON_PARTS_MAX)
		return FALSE;
	for (i = 0; i < n; i++) {
		if (!isfinite(parts[i]) || parts[i] < 0.0 || !sermo_metron_teinte(i, couleurs[i]))
			return FALSE;
		total += parts[i];
	}
	rayon = MIN(largeur * 0.5, (double) hauteur) / 2.0 - 16.0;
	if (!(total > 0.0) || rayon < 24.0)
		return FALSE;
	epaisseur = MAX(6.0, rayon * 0.24);
	cx = 16.0 + rayon + epaisseur / 2.0;
	cy = hauteur / 2.0;

	cairo_save(cr);
	if (!metron->anneau(cr, cx, cy, rayon, epaisseur, parts, n, NAN,
	                    (const double (*)[3]) couleurs, TRUE)) {
		cairo_restore(cr);
		return FALSE;
	}
	cairo_restore(cr);

	/* Le total, au centre : un anneau dit son total. */
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3]);
	sermo_metron_anneau_ecrire(cr, pango, g_ascii_formatd(tampon, sizeof tampon, "%g", total),
		cx, cy, rayon * 0.36, TRUE, TRUE);

	/* Un numéro au milieu de chaque part, juste à l'intérieur de l'anneau. La
	 * bibliothèque part du haut et tourne dans le sens des aiguilles. */
	angle = -G_PI / 2.0;
	for (i = 0; i < n; i++) {
		double ouverture = 2.0 * G_PI * parts[i] / total;

		if (parts[i] > 0.0) {
			double milieu = angle + ouverture / 2.0;
			double r = rayon - epaisseur * 1.15;

			g_snprintf(ligne, sizeof ligne, "%u", i + 1);
			sermo_metron_anneau_ecrire(cr, pango, ligne,
				cx + r * cos(milieu), cy + r * sin(milieu),
				MAX(9.0, rayon * 0.17), TRUE, TRUE);
		}
		angle += ouverture;
	}

	/* La légende : pastille de la teinte, numéro, valeur. Une ligne par jauge,
	 * même à zéro — une part nulle n'a pas d'arc, elle garde sa ligne. */
	pas = MIN(18.0, (hauteur - 12.0) / n);
	x = cx + rayon + epaisseur / 2.0 + 22.0;
	y = cy - pas * (n - 1) / 2.0;
	for (i = 0; i < n; i++, y += pas) {
		cairo_set_source_rgb(cr, couleurs[i][0], couleurs[i][1], couleurs[i][2]);
		cairo_rectangle(cr, x, y - pas * 0.3, pas * 0.6, pas * 0.6);
		cairo_fill(cr);
		cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3]);
		cairo_set_line_width(cr, 1.0);
		cairo_rectangle(cr, x + 0.5, y - pas * 0.3 + 0.5, pas * 0.6 - 1.0, pas * 0.6 - 1.0);
		cairo_stroke(cr);
		g_snprintf(ligne, sizeof ligne, "%u    %s", i + 1,
			g_ascii_formatd(tampon, sizeof tampon, "%g", parts[i]));
		sermo_metron_anneau_ecrire(cr, pango, ligne, x + pas * 0.6 + 8.0, y,
			pas * 0.72, FALSE, FALSE);
	}
	return TRUE;
}

#endif /* SERMO_METRON_ANNEAU_H */
