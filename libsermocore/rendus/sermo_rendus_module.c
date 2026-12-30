/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_rendus_module.c — voir sermo_rendus_module.h. Construit avec
 * sermo_metron_image.c en « libsermo-rendus.so.1 », avec Cairo, Pango et GLib.
 */
#include <stdlib.h>
#include <string.h>
#include <glib.h>
#include <cairo.h>
#include "sermo_rendus_module.h"
#include "sermo_metron_image.h"

static const double FOND[3] = { 0.0, 0.0, 0.0 };   /* ignoré : fond transparent */

unsigned sermo_rendus_interface(void) { return SERMO_RENDUS_INTERFACE; }

static cairo_status_t png_recevoir(void *octets, const unsigned char *data, unsigned int n)
{
	g_byte_array_append(octets, data, n);
	return CAIRO_STATUS_SUCCESS;
}

/* Le tampon alpha-rouge-vert-bleu devient un PNG, puis une adresse « data: ».
 * Le tampon est libéré. NULL si le tampon est NULL ou si l'écriture échoue. */
static char *adresse(unsigned char *argb, int largeur, int hauteur)
{
	static const char TETE[] = "data:image/png;base64,";
	cairo_surface_t *surface;
	GByteArray      *png;
	gchar           *b64;
	char            *sortie = NULL;

	if (!argb)
		return NULL;
	surface = cairo_image_surface_create_for_data(argb, CAIRO_FORMAT_ARGB32,
		largeur, hauteur, largeur * 4);
	png = g_byte_array_new();
	if (cairo_surface_status(surface) == CAIRO_STATUS_SUCCESS
	    && cairo_surface_write_to_png_stream(surface, png_recevoir, png) == CAIRO_STATUS_SUCCESS
	    && png->len > 0) {
		b64 = g_base64_encode(png->data, png->len);
		gsize longueur = strlen(b64);

		sortie = malloc(sizeof TETE + longueur);     /* sizeof TETE compte le zéro final */
		if (sortie) {
			memcpy(sortie, TETE, sizeof TETE - 1);
			memcpy(sortie + sizeof TETE - 1, b64, longueur + 1);
		}
		g_free(b64);
	}
	g_byte_array_free(png, TRUE);
	cairo_surface_destroy(surface);
	sermo_metron_image_liberer(argb);
	return sortie;
}

char *sermo_rendus_jauge(int largeur, int hauteur, double valeur, double minimum,
	double maximum, double seuil_bas, double seuil_haut, const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return adresse(sermo_metron_image_jauge(largeur, hauteur, valeur, minimum, maximum,
		seuil_bas, seuil_haut, FOND, encre), largeur, hauteur);
}

char *sermo_rendus_anneau(int largeur, int hauteur, const double *parts, unsigned n,
	const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return adresse(sermo_metron_image_anneau(largeur, hauteur, parts, n, FOND, encre),
		largeur, hauteur);
}

char *sermo_rendus_forme(int largeur, int hauteur, const double *valeurs,
	const double *minimums, const double *maximums, unsigned n, const double encre[3])
{
	void *memoire;
	char *a;

	sermo_metron_image_format_argb(1);
	/* Une page ne vit pas : un seul relevé, donc aucun écho. */
	memoire = sermo_metron_image_forme_nouvelle(NULL);
	a = adresse(sermo_metron_image_forme(largeur, hauteur, memoire, valeurs, minimums,
		maximums, n, FOND, encre), largeur, hauteur);
	sermo_metron_image_liberer(memoire);
	return a;
}

void sermo_rendus_liberer(char *a) { free(a); }

/* ─── En pixels bruts ───────────────────────────────────────────────────── */

unsigned char *sermo_rendus_jauge_pixels(int largeur, int hauteur, double valeur,
	double minimum, double maximum, double seuil_bas, double seuil_haut, const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return sermo_metron_image_jauge(largeur, hauteur, valeur, minimum, maximum,
		seuil_bas, seuil_haut, FOND, encre);
}

unsigned char *sermo_rendus_anneau_pixels(int largeur, int hauteur, const double *parts,
	unsigned n, const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return sermo_metron_image_anneau(largeur, hauteur, parts, n, FOND, encre);
}

void *sermo_rendus_courbe_nouvelle(const char *trend_points)
{
	return sermo_metron_image_courbe_nouvelle(trend_points);
}

void sermo_rendus_courbe_ajouter(void *courbe, double valeur)
{
	sermo_metron_image_courbe_ajouter(courbe, valeur);
}

void sermo_rendus_courbe_detruire(void *courbe)
{
	sermo_metron_image_courbe_detruire(courbe);
}

unsigned char *sermo_rendus_courbe_pixels(int largeur, int hauteur, const void *courbe,
	double minimum, double maximum, double seuil_bas, double seuil_haut, const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return sermo_metron_image_courbe(largeur, hauteur, courbe, minimum, maximum,
		seuil_bas, seuil_haut, FOND, encre);
}

void *sermo_rendus_forme_nouvelle(const char *shape_echoes)
{
	return sermo_metron_image_forme_nouvelle(shape_echoes);
}

void sermo_rendus_forme_detruire(void *memoire)
{
	sermo_metron_image_liberer(memoire);
}

unsigned char *sermo_rendus_forme_pixels(int largeur, int hauteur, void *memoire,
	const double *valeurs, const double *minimums, const double *maximums, unsigned n,
	const double encre[3])
{
	sermo_metron_image_format_argb(1);
	return sermo_metron_image_forme(largeur, hauteur, memoire, valeurs, minimums, maximums,
		n, FOND, encre);
}

void sermo_rendus_pixels_liberer(unsigned char *pixels)
{
	sermo_metron_image_liberer(pixels);
}

void sermo_rendus_place(const char *rendu, int *largeur, int *hauteur)
{
	sermo_metron_image_place(rendu, largeur, hauteur);
}

double sermo_rendus_seuil_lire(const char *nom, const char *texte)
{
	return sermo_metron_image_seuil_lire(nom, texte);
}
