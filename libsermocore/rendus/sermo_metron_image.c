/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_image.c — les rendus de la bibliothèque facultative, en images.
 * Voir sermo_metron_image.h. Compilé avec SERMO_AVEC_METRON quand Cairo et
 * Pango sont là à la construction ; sinon tout rend « impossible » et le port
 * garde ses barres.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "sermo_metron_image.h"

#ifdef SERMO_AVEC_METRON
#include <glib.h>
#include <cairo.h>
#include <pango/pangocairo.h>
#include "sermo_metron.h"
#include "sermo_metron_anneau.h"
#include "sermo_metron_jauge.h"
#include "sermo_metron_courbe.h"
#include "sermo_metron_forme.h"

/* Une surface au fond du thème, son contexte Cairo et son contexte Pango. */
typedef struct {
	cairo_surface_t *surface;
	cairo_t         *cr;
	PangoContext    *pango;
	int              largeur, hauteur;
} Toile;

static gboolean format_argb = FALSE;

void sermo_metron_image_format_argb(int oui) { format_argb = oui != 0; }

static gboolean toile_ouvrir(Toile *t, int largeur, int hauteur, const double fond[3])
{
	memset(t, 0, sizeof *t);
	if (largeur <= 0 || hauteur <= 0 || largeur > 8192 || hauteur > 8192)
		return FALSE;
	t->surface = cairo_image_surface_create(format_argb ? CAIRO_FORMAT_ARGB32 : CAIRO_FORMAT_RGB24,
		largeur, hauteur);
	if (cairo_surface_status(t->surface) != CAIRO_STATUS_SUCCESS) {
		cairo_surface_destroy(t->surface);
		return FALSE;
	}
	t->cr = cairo_create(t->surface);
	if (!format_argb) {          /* en ARGB la surface neuve est déjà transparente */
		cairo_set_source_rgb(t->cr, fond[0], fond[1], fond[2]);
		cairo_paint(t->cr);
	}
	t->pango = pango_cairo_create_context(t->cr);
	t->largeur = largeur; t->hauteur = hauteur;
	return TRUE;
}

/* Ferme la toile. `trace` vrai : rend ses pixels, dans le format réglé par
 * sermo_metron_image_format_argb(). */
static unsigned char *toile_fermer(Toile *t, gboolean trace)
{
	unsigned char *sortie = NULL;

	g_object_unref(t->pango);
	cairo_destroy(t->cr);
	if (trace) {
		const unsigned char *source;
		int pas, x, y;

		cairo_surface_flush(t->surface);
		source = cairo_image_surface_get_data(t->surface);
		pas = cairo_image_surface_get_stride(t->surface);
		if (format_argb) {       /* lignes recopiées telles quelles, sans le bourrage */
			sortie = g_malloc((gsize) t->largeur * t->hauteur * 4);
			for (y = 0; y < t->hauteur; y++)
				memcpy(sortie + (gsize) y * t->largeur * 4, source + (gsize) y * pas,
				       (gsize) t->largeur * 4);
		} else {
			sortie = g_malloc((gsize) t->largeur * t->hauteur * 3);
			for (y = 0; y < t->hauteur; y++) {
				const guint32 *ligne = (const guint32 *) (const void *) (source + (gsize) y * pas);
				unsigned char *d = sortie + (gsize) y * t->largeur * 3;

				for (x = 0; x < t->largeur; x++, d += 3) {   /* RGB24 : 0x00RRVVBB natif */
					d[0] = (ligne[x] >> 16) & 0xff;
					d[1] = (ligne[x] >> 8) & 0xff;
					d[2] = ligne[x] & 0xff;
				}
			}
		}
	}
	cairo_surface_destroy(t->surface);
	return sortie;
}

static void encre4(const double encre[3], double sortie[4])
{
	sortie[0] = encre[0]; sortie[1] = encre[1]; sortie[2] = encre[2]; sortie[3] = 1.0;
}

int sermo_metron_image_jauge_possible(void)  { return sermo_metron_jauge() != NULL; }
int sermo_metron_image_courbe_possible(void) { return sermo_metron()->trait != NULL; }
int sermo_metron_image_anneau_possible(void) { return sermo_metron()->anneau != NULL; }
int sermo_metron_image_forme_possible(void)  { return sermo_metron_forme_fonctions(NULL, NULL); }

void sermo_metron_image_liberer(void *p) { g_free(p); }

double sermo_metron_image_seuil_lire(const char *nom, const char *texte)
{
	return sermo_metron_seuil_lire(nom, texte);
}

unsigned char *sermo_metron_image_jauge(int largeur, int hauteur,
	double valeur, double minimum, double maximum, double seuil_bas, double seuil_haut,
	const double fond[3], const double encre[3])
{
	Toile  t;
	double e[4];

	if (!toile_ouvrir(&t, largeur, hauteur, fond))
		return NULL;
	encre4(encre, e);
	return toile_fermer(&t, sermo_metron_jauge_tracer(t.cr, t.pango, largeur, hauteur,
		valeur, minimum, maximum, seuil_bas, seuil_haut, e));
}

void *sermo_metron_image_courbe_nouvelle(const char *trend_points)
{
	SermoMetronCourbe *c = g_new0(SermoMetronCourbe, 1);

	c->capacite = sermo_metron_courbe_points_lire(trend_points);
	c->valeurs  = g_new0(double, c->capacite);
	return c;
}

void sermo_metron_image_courbe_ajouter(void *courbe, double valeur)
{
	sermo_metron_courbe_ajouter(courbe, valeur);
}

void sermo_metron_image_courbe_detruire(void *courbe)
{
	sermo_metron_courbe_liberer(courbe);
}

unsigned char *sermo_metron_image_courbe(int largeur, int hauteur, const void *courbe,
	double minimum, double maximum, double seuil_bas, double seuil_haut,
	const double fond[3], const double encre[3])
{
	Toile  t;
	double e[4];

	if (!courbe || !toile_ouvrir(&t, largeur, hauteur, fond))
		return NULL;
	encre4(encre, e);
	return toile_fermer(&t, sermo_metron_courbe_tracer(t.cr, t.pango, largeur, hauteur,
		courbe, minimum, maximum, seuil_bas, seuil_haut, e));
}

unsigned char *sermo_metron_image_anneau(int largeur, int hauteur,
	const double *parts, unsigned n, const double fond[3], const double encre[3])
{
	Toile  t;
	double e[4];

	if (!parts || !toile_ouvrir(&t, largeur, hauteur, fond))
		return NULL;
	encre4(encre, e);
	return toile_fermer(&t, sermo_metron_anneau_tracer(t.cr, t.pango, largeur, hauteur,
		parts, n, e));
}

void *sermo_metron_image_forme_nouvelle(const char *shape_echoes)
{
	SermoMetronFormeMemoire *m = g_new0(SermoMetronFormeMemoire, 1);

	m->echos = sermo_metron_forme_echos_lire(shape_echoes);
	return m;
}

unsigned char *sermo_metron_image_forme(int largeur, int hauteur, void *memoire,
	const double *valeurs, const double *minimums, const double *maximums, unsigned n,
	const double fond[3], const double encre[3])
{
	SermoMetronFormeMemoire *m = memoire;
	double   rayons[SERMO_METRON_FORME_AXES_MAX], e[4];
	Toile    t;
	unsigned i;

	if (!m || !valeurs || !minimums || !maximums
	    || n < SERMO_METRON_FORME_AXES_MIN || n > SERMO_METRON_FORME_AXES_MAX)
		return NULL;
	for (i = 0; i < n; i++) {
		rayons[i] = sermo_metron_forme_rayon(valeurs[i], minimums[i], maximums[i]);
		if (!isfinite(rayons[i]))
			return NULL;
	}
	if (!toile_ouvrir(&t, largeur, hauteur, fond))
		return NULL;
	/* Le relevé du moment entre dans la mémoire s'il diffère du dernier. */
	sermo_metron_forme_memoire_relever(m, rayons, n);
	encre4(encre, e);
	return toile_fermer(&t, sermo_metron_forme_tracer(t.cr, t.pango, largeur, hauteur,
		m->rayons, m->tranches, n, m->echos, valeurs, e));
}

void sermo_metron_image_place(const char *rendu, int *largeur, int *hauteur)
{
	if (rendu && !g_ascii_strcasecmp(rendu, "gauge")) {
		*largeur = SERMO_METRON_JAUGE_COTE; *hauteur = SERMO_METRON_JAUGE_COTE;
	} else if (rendu && !g_ascii_strcasecmp(rendu, "trend")) {
		*largeur = SERMO_METRON_COURBE_LARGEUR; *hauteur = SERMO_METRON_COURBE_HAUTEUR;
	} else if (rendu && !g_ascii_strcasecmp(rendu, "ring")) {
		*largeur = SERMO_METRON_ANNEAU_LARGEUR; *hauteur = SERMO_METRON_ANNEAU_HAUTEUR;
	} else if (rendu && !g_ascii_strcasecmp(rendu, "shape")) {
		*largeur = SERMO_METRON_FORME_LARGEUR; *hauteur = SERMO_METRON_FORME_HAUTEUR;
	}
}

#else  /* port construit sans Cairo ni Pango : aucun rendu, les barres. */

int sermo_metron_image_jauge_possible(void)  { return 0; }
int sermo_metron_image_courbe_possible(void) { return 0; }
int sermo_metron_image_anneau_possible(void) { return 0; }
int sermo_metron_image_forme_possible(void)  { return 0; }
void sermo_metron_image_liberer(void *p) { free(p); }
void sermo_metron_image_format_argb(int oui) { (void) oui; }
double sermo_metron_image_seuil_lire(const char *nom, const char *texte) { (void) nom; (void) texte; return NAN; }
unsigned char *sermo_metron_image_jauge(int l, int h, double v, double mi, double ma, double b, double ha,
	const double fond[3], const double encre[3])
{ (void) l; (void) h; (void) v; (void) mi; (void) ma; (void) b; (void) ha; (void) fond; (void) encre; return NULL; }
void *sermo_metron_image_courbe_nouvelle(const char *p) { (void) p; return NULL; }
void  sermo_metron_image_courbe_ajouter(void *c, double v) { (void) c; (void) v; }
void  sermo_metron_image_courbe_detruire(void *c) { (void) c; }
unsigned char *sermo_metron_image_courbe(int l, int h, const void *c, double mi, double ma, double b, double ha,
	const double fond[3], const double encre[3])
{ (void) l; (void) h; (void) c; (void) mi; (void) ma; (void) b; (void) ha; (void) fond; (void) encre; return NULL; }
unsigned char *sermo_metron_image_anneau(int l, int h, const double *p, unsigned n,
	const double fond[3], const double encre[3])
{ (void) l; (void) h; (void) p; (void) n; (void) fond; (void) encre; return NULL; }
void *sermo_metron_image_forme_nouvelle(const char *e) { (void) e; return NULL; }
unsigned char *sermo_metron_image_forme(int l, int h, void *m, const double *v, const double *mi,
	const double *ma, unsigned n, const double fond[3], const double encre[3])
{ (void) l; (void) h; (void) m; (void) v; (void) mi; (void) ma; (void) n; (void) fond; (void) encre; return NULL; }
void sermo_metron_image_place(const char *r, int *l, int *h) { (void) r; (void) l; (void) h; }

#endif
