/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_jauge.h — le tracé d'une jauge en arc, pour les ports qui
 * dessinent dans une image (fltk1 d'abord).
 *
 * Même dessin que <levelbar render="gauge"> sur gtk3 et gtk4 : l'arc de la
 * bibliothèque de rendu (sermo_metron.h), la valeur écrite au centre, les
 * seuils threshold-low / threshold-high en zones sur la piste, et, quand la
 * valeur a passé un seuil, une autre teinte pour l'arc ET un triangle sous la
 * valeur. gtk3 et gtk4 ont chacun leur copie de ce tracé, écrite avant ce
 * fichier ; elle n'a pas été déplacée ici.
 *
 * Ce fichier ne connaît que Cairo et Pango.
 * Fichier d'en-tête seul, fonctions « static » : le cœur n'en sait rien.
 */
#ifndef SERMO_METRON_JAUGE_H
#define SERMO_METRON_JAUGE_H

#include <math.h>
#include <pango/pangocairo.h>
#include "sermo_metron.h"
#include "sermo_metron_anneau.h"   /* sermo_metron_anneau_ecrire() */

/* Place demandée par une jauge en arc. */
#define SERMO_METRON_JAUGE_COTE 140

/* Trace la jauge dans une surface de `largeur` × `hauteur`. Seuils NAN : aucun.
 * `encre` : rouge, vert, bleu, alpha du texte. FALSE, et RIEN n'est tracé :
 * bibliothèque absente, place trop petite, bornes refusées. L'appelant dessine
 * alors sa barre. */
static inline gboolean sermo_metron_jauge_tracer(cairo_t *cr, PangoContext *pango,
	int largeur, int hauteur, double valeur, double minimum, double maximum,
	double seuil_bas, double seuil_haut, const double encre[4])
{
	SermoMetronJaugeDessiner dessiner = sermo_metron_jauge();
	SermoMetronJauge jauge;
	char   tampon[G_ASCII_DTOSTR_BUF_SIZE];
	double cx = largeur / 2.0, cy = hauteur / 2.0;
	double rayon = MIN(largeur, hauteur) / 2.0 - 10.0, taille;
	int    etat = 0;

	if (!dessiner || rayon < 16.0)
		return FALSE;
	jauge.valeur = valeur; jauge.minimum = minimum; jauge.maximum = maximum;
	jauge.seuil_bas = seuil_bas; jauge.seuil_haut = seuil_haut;
	if (isfinite(seuil_bas) && valeur < seuil_bas)
		etat = -1;
	else if (isfinite(seuil_haut) && valeur > seuil_haut)
		etat = 1;
	if (etat) {
		jauge.rgb[0] = SERMO_METRON_ALERTE_R; jauge.rgb[1] = SERMO_METRON_ALERTE_V; jauge.rgb[2] = SERMO_METRON_ALERTE_B;
	} else {
		jauge.rgb[0] = SERMO_METRON_NEON_R; jauge.rgb[1] = SERMO_METRON_NEON_V; jauge.rgb[2] = SERMO_METRON_NEON_B;
	}
	jauge.lumineux = TRUE;
	if (!sermo_metron_etendue_valide(minimum, maximum))
		return FALSE;   /* étendue qu'on ne peut pas dessiner : la barre */
	cairo_save(cr);
	if (!dessiner(cr, cx, cy, rayon, &jauge)) {
		cairo_restore(cr);
		return FALSE;
	}
	cairo_restore(cr);

	/* La valeur, écrite comme elle sort dans la variable ; le repère dessous. */
	taille = rayon * 0.42;
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3]);
	sermo_metron_anneau_ecrire(cr, pango, g_ascii_formatd(tampon, sizeof tampon, "%g", valeur),
		cx, cy, taille, TRUE, TRUE);
	sermo_metron_repere(cr, cx, cy + taille * 0.62 + rayon * 0.06, rayon * 0.16, etat);
	return TRUE;
}

#endif /* SERMO_METRON_JAUGE_H */
