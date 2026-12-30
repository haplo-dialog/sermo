/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_courbe.h — la courbe des dernières valeurs d'une jauge, commune
 * aux ports gtk.
 *
 * <levelbar render="trend"> : la jauge garde ses dernières valeurs, UN point par
 * refresh (le premier à la création), et les dessine en courbe quand la
 * bibliothèque de rendu est là (sermo_metron.h). trend-points= dit combien de
 * points sont gardés (60 par défaut). Sans la bibliothèque : la barre ordinaire.
 * La valeur rendue par le widget est toujours la dernière, courbe ou non.
 *
 * L'axe horizontal compte des refresh, pas des secondes : ce fichier n'écrit
 * donc aucune durée, seulement « points gardés / points possibles ».
 *
 * La bibliothèque ne donne que la lueur du trait. Sont tracés ici : le cadre et
 * la grille, les seuils en tirets avec leur valeur, la courbe, la valeur
 * courante, le minimum et le maximum de la fenêtre. Un seuil franchi se voit à
 * la teinte du trait ET au repère en triangle à côté de la valeur.
 *
 * Ce fichier ne connaît ni GTK3 ni GTK4, seulement Cairo et Pango.
 * Fichier d'en-tête seul, fonctions « static » : le cœur n'en sait rien.
 */
#ifndef SERMO_METRON_COURBE_H
#define SERMO_METRON_COURBE_H

#include <math.h>
#include <pango/pangocairo.h>
#include "sermo_metron.h"
#include "sermo_metron_anneau.h"   /* sermo_metron_anneau_ecrire() */

#define SERMO_METRON_COURBE_POINTS     60u
#define SERMO_METRON_COURBE_POINTS_MIN 2u
#define SERMO_METRON_COURBE_POINTS_MAX 2000u
/* Place demandée par une jauge en courbe. */
#define SERMO_METRON_COURBE_LARGEUR 300
#define SERMO_METRON_COURBE_HAUTEUR 120
#define SERMO_METRON_CLE_COURBE "sermo-metron-courbe"

/* Les dernières valeurs, en anneau : `n` points gardés, le plus ancien en `debut`. */
typedef struct {
	guint   capacite, n, debut;
	double *valeurs;
} SermoMetronCourbe;

/* Lit trend-points=. Absent : 60. Pas un entier, ou hors de 2..2000 : 60, et
 * c'est dit par un avertissement. */
static inline guint sermo_metron_courbe_points_lire(const char *texte)
{
	char   *fin = NULL;
	guint64 v;

	if (!texte)
		return SERMO_METRON_COURBE_POINTS;
	v = g_ascii_strtoull(texte, &fin, 10);
	while (fin != texte && g_ascii_isspace(*fin))
		fin++;
	if (fin == texte || *fin != '\0' || !g_ascii_isdigit(*texte)
	    || v < SERMO_METRON_COURBE_POINTS_MIN || v > SERMO_METRON_COURBE_POINTS_MAX) {
		g_warning("trend-points=\"%s\": not an integer between %u and %u, %u kept.", texte,
			SERMO_METRON_COURBE_POINTS_MIN, SERMO_METRON_COURBE_POINTS_MAX,
			SERMO_METRON_COURBE_POINTS);
		return SERMO_METRON_COURBE_POINTS;
	}
	return (guint) v;
}

static inline void sermo_metron_courbe_liberer(gpointer donnee)
{
	SermoMetronCourbe *c = donnee;

	if (c) {
		g_free(c->valeurs);
		g_free(c);
	}
}

/* Pose une courbe vide de `capacite` points sur l'objet qui porte la valeur. */
static inline void sermo_metron_courbe_poser(GObject *objet, guint capacite)
{
	SermoMetronCourbe *c = g_new0(SermoMetronCourbe, 1);

	c->capacite = CLAMP(capacite, SERMO_METRON_COURBE_POINTS_MIN, SERMO_METRON_COURBE_POINTS_MAX);
	c->valeurs  = g_new0(double, c->capacite);
	g_object_set_data_full(objet, SERMO_METRON_CLE_COURBE, c, sermo_metron_courbe_liberer);
}

/* NULL : l'objet n'est pas une jauge en courbe. */
static inline SermoMetronCourbe *sermo_metron_courbe(GObject *objet)
{
	return objet ? g_object_get_data(objet, SERMO_METRON_CLE_COURBE) : NULL;
}

/* Ajoute un point ; pleine, la courbe oublie le plus ancien. */
static inline void sermo_metron_courbe_ajouter(SermoMetronCourbe *c, double valeur)
{
	if (!c)
		return;
	if (c->n < c->capacite) {
		c->valeurs[(c->debut + c->n) % c->capacite] = valeur;
		c->n++;
	} else {
		c->valeurs[c->debut] = valeur;
		c->debut = (c->debut + 1) % c->capacite;
	}
}

/* Le point numéro `i`, du plus ancien (0) au plus récent (n - 1). */
static inline double sermo_metron_courbe_point(const SermoMetronCourbe *c, guint i)
{
	return c->valeurs[(c->debut + i) % c->capacite];
}

/* Trace la courbe dans une surface de `largeur` × `hauteur`, entre les bornes
 * `minimum` et `maximum` de la jauge, avec l'encre du thème (rouge, vert, bleu,
 * alpha) ; seuils NAN : aucun. FALSE, et RIEN n'est tracé : bibliothèque
 * absente, aucun point, bornes qui ne font pas une étendue, place trop petite.
 * L'appelant dessine alors sa barre. */
static inline gboolean sermo_metron_courbe_tracer(cairo_t *cr, PangoContext *pango,
	int largeur, int hauteur, const SermoMetronCourbe *c, double minimum, double maximum,
	double seuil_bas, double seuil_haut, const double encre[4])
{
	const SermoMetron *metron = sermo_metron();
	const double tirets[2] = { 5.0, 4.0 };
	char    a[G_ASCII_DTOSTR_BUF_SIZE], b[G_ASCII_DTOSTR_BUF_SIZE], ligne[2 * G_ASCII_DTOSTR_BUF_SIZE + 48];
	double  rgb[3], x0, y0, l, h, bas, haut, derniere, etendue;
	guint   i;
	int     etat = 0;

	if (!metron->trait || !c || c->n == 0 || c->capacite < 2
	    || !sermo_metron_etendue_valide(minimum, maximum)
	    || largeur < 120 || hauteur < 60)
		return FALSE;
	etendue = maximum - minimum;
	x0 = 6.5; y0 = 24.5;
	l = largeur - 13.0; h = hauteur - 31.0;

	bas = haut = derniere = sermo_metron_courbe_point(c, c->n - 1);
	for (i = 0; i < c->n; i++) {
		double v = sermo_metron_courbe_point(c, i);

		if (!isfinite(v))
			continue;
		bas = MIN(bas, v); haut = MAX(haut, v);
	}
	if (isfinite(seuil_bas) && derniere < seuil_bas)
		etat = -1;
	else if (isfinite(seuil_haut) && derniere > seuil_haut)
		etat = 1;

	cairo_save(cr);
	cairo_set_line_width(cr, 1.0);
	cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
	cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

	/* Le cadre et la grille : quarts de l'étendue, sixièmes de la fenêtre. */
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3] * 0.16);
	for (i = 1; i < 4; i++) {
		cairo_move_to(cr, x0, y0 + h * i / 4.0);
		cairo_line_to(cr, x0 + l, y0 + h * i / 4.0);
	}
	for (i = 1; i < 6; i++) {
		cairo_move_to(cr, x0 + l * i / 6.0, y0);
		cairo_line_to(cr, x0 + l * i / 6.0, y0 + h);
	}
	cairo_stroke(cr);
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3] * 0.45);
	cairo_rectangle(cr, x0, y0, l, h);
	cairo_stroke(cr);

	/* Les seuils : un trait en tirets sur toute la largeur, sa valeur au bout. */
	for (i = 0; i < 2; i++) {
		double seuil = i ? seuil_haut : seuil_bas, y;

		if (!isfinite(seuil) || seuil < minimum || seuil > maximum)
			continue;
		y = floor(y0 + h * (1.0 - (seuil - minimum) / etendue)) + 0.5;
		cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3] * 0.75);
		cairo_set_dash(cr, tirets, 2, 0.0);
		cairo_move_to(cr, x0, y);
		cairo_line_to(cr, x0 + l, y);
		cairo_stroke(cr);
		cairo_set_dash(cr, NULL, 0, 0.0);
		g_ascii_formatd(a, sizeof a, "%g", seuil);
		sermo_metron_anneau_ecrire(cr, pango, a, x0 + 4.0,
			i ? y + 7.0 : y - 7.0, 9.0, FALSE, FALSE);
	}

	/* La courbe : elle entre par la droite, le dernier point au bord droit. */
	if (etat) {
		rgb[0] = SERMO_METRON_ALERTE_R; rgb[1] = SERMO_METRON_ALERTE_V; rgb[2] = SERMO_METRON_ALERTE_B;
	} else {
		rgb[0] = SERMO_METRON_NEON_R; rgb[1] = SERMO_METRON_NEON_V; rgb[2] = SERMO_METRON_NEON_B;
	}
	cairo_save(cr);
	cairo_rectangle(cr, x0 - 4.0, y0 - 4.0, l + 8.0, h + 8.0);
	cairo_clip(cr);
	cairo_new_path(cr);
	{
		gboolean leve = TRUE;

		for (i = 0; i < c->n; i++) {
			double v = sermo_metron_courbe_point(c, i);
			double x = x0 + l * (double) (c->capacite - c->n + i) / (c->capacite - 1);
			double y;

			if (!isfinite(v)) {      /* valeur illisible : un trou dans la courbe */
				leve = TRUE;
				continue;
			}
			y = y0 + h * (1.0 - (CLAMP(v, minimum, maximum) - minimum) / etendue);
			if (leve)
				cairo_move_to(cr, x, y);
			else
				cairo_line_to(cr, x, y);
			leve = FALSE;
		}
		if (c->n == 1 && !leve)      /* un seul point : un trait très court, donc un point rond */
			cairo_rel_line_to(cr, -0.01, 0.0);
	}
	metron->trait(cr, rgb, 2.0, 0.8);
	cairo_restore(cr);

	/* La valeur courante à gauche, avec son repère ; la fenêtre à droite. */
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3]);
	g_ascii_formatd(a, sizeof a, "%g", derniere);
	sermo_metron_anneau_ecrire(cr, pango, a, x0 + (etat ? 16.0 : 0.0), 12.0, 15.0, TRUE, FALSE);
	sermo_metron_repere(cr, x0 + 5.0, 7.0, 10.0, etat);
	g_ascii_formatd(a, sizeof a, "%g", bas);
	g_ascii_formatd(b, sizeof b, "%g", haut);
	g_snprintf(ligne, sizeof ligne, "min %s  max %s  %u/%u", a, b, c->n, c->capacite);
	{
		PangoLayout          *trace = pango_layout_new(pango);
		PangoFontDescription *police = pango_font_description_new();
		int                   tl, th;

		pango_layout_set_text(trace, ligne, -1);
		pango_font_description_set_absolute_size(police, 10.0 * PANGO_SCALE);
		pango_layout_set_font_description(trace, police);
		pango_font_description_free(police);
		pango_layout_get_pixel_size(trace, &tl, &th);
		cairo_move_to(cr, x0 + l - tl, 12.0 - th / 2.0);
		pango_cairo_show_layout(cr, trace);
		g_object_unref(trace);
	}
	cairo_restore(cr);
	return TRUE;
}

#endif /* SERMO_METRON_COURBE_H */
