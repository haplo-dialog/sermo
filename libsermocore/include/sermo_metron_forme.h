/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_forme.h — le tracé d'une forme libre, commun aux ports gtk.
 *
 * <hbox render="shape"> ou <vbox render="shape"> autour de 3 à 12 <levelbar> :
 * quand la bibliothèque de rendu est là (sermo_metron.h), la boîte dessine UNE
 * forme fermée autour d'un centre, un axe par jauge. Chaque jauge est ramenée
 * à SA propre étendue : 0 au centre pour range-min, 1 au bord pour range-max.
 * Des unités différentes et une étendue qui ne part pas de zéro sont permises.
 *
 * La bibliothèque calcule et trace le contour LISSÉ (le calcul de membrane de
 * l'outil d'origine) ; il ne passe pas forcément par les valeurs. Sont donc tracés ici,
 * en plus : les axes et deux cercles de repère (50 % et 100 %), un POINT à la
 * valeur exacte sur chaque axe, un numéro au bout de chaque axe, et la légende
 * « numéro, valeur ». Le numéro est là pour que la teinte ne soit jamais le
 * seul lien entre un axe et sa valeur.
 *
 * Pour la bibliothèque, un rayon nul veut dire « rien à tracer » et ouvre le
 * contour. Une jauge à son minimum n'est pas une mesure absente : son rayon est
 * donc relevé à SERMO_METRON_FORME_PLANCHER pour le contour seul ; son point
 * exact reste au centre. L'effet ne se voit que si plusieurs axes voisins sont
 * tous au minimum (le lissage ferme déjà le contour autrement), et il tient
 * alors en un point au centre : aucune garde ne le mesure.
 *
 * shape-echoes= (0 à 5, 0 par défaut) garde les formes précédentes et les
 * montre estompées derrière la forme courante. Un écho naît quand la forme
 * CHANGE, pas à chaque refresh : un relevé identique au précédent serait caché
 * sous lui. Plusieurs jauges qui changent avant le même dessin font un seul
 * relevé. Un écho est donc « la forme d'avant », pas une durée.
 *
 * Fichier d'en-tête seul, fonctions « static » : le cœur n'en sait rien.
 */
#ifndef SERMO_METRON_FORME_H
#define SERMO_METRON_FORME_H

#include <math.h>
#include <pango/pangocairo.h>
#include "sermo_metron.h"
#include "sermo_metron_anneau.h"   /* sermo_metron_anneau_ecrire() */

#define SERMO_METRON_FORME_AXES_MIN  3u
#define SERMO_METRON_FORME_AXES_MAX  12u     /* la bibliothèque en accepte 48 */
#define SERMO_METRON_FORME_ECHOS_MAX 5u
#define SERMO_METRON_FORME_PLANCHER  0.01
#define SERMO_METRON_FORME_LISSAGE   0.45    /* en axes : le réglage d'origine */
/* Place demandée par une boîte en forme libre : la forme à gauche, la légende à droite. */
#define SERMO_METRON_FORME_LARGEUR 320
#define SERMO_METRON_FORME_HAUTEUR 190

/* ─── L'interface 1 de la bibliothèque, champ pour champ ─────────────────── */
#define SERMO_METRON_IF_AXES_MAX 48
#define SERMO_METRON_IF_ANGLES   720
#define SERMO_METRON_IF_ECHOS    5

typedef struct {
	guint axes, tranches;
	const gint64   *instants_us;           /* une valeur par tranche */
	const double   *rayons;                /* [tranches × axes], 0 au centre, 1 au bord, NAN : absente */
	const gboolean *estimees;              /* NULL : aucune */
	const double  (*couleurs)[3];          /* une par axe */
} SermoMetronFormeEntree;

typedef struct {
	double   espace;                       /* lissage entre axes ; 0 : aucun */
	double   temps;                        /* filtre temporel, s ; 0 : aucun */
	guint    traces;                       /* échos demandés */
	gboolean brut;
} SermoMetronFormeReglages;

typedef struct {
	guint  axes;
	gint   tranche;
	double rayon[SERMO_METRON_IF_AXES_MAX];
	float  profil[SERMO_METRON_IF_ECHOS + 1][SERMO_METRON_IF_ANGLES][4];
} SermoMetronFormeCalculee;

typedef gboolean (*SermoMetronFormeCalculer)(SermoMetronFormeCalculee *forme,
	const SermoMetronFormeEntree *entree, guint tranche, const SermoMetronFormeReglages *reglages);
typedef void (*SermoMetronFormeDessiner)(cairo_t *cr, double cx, double cy, double rayon_px,
	const SermoMetronFormeCalculee *forme, gboolean lumineux);

/* Les deux fonctions de la forme, cherchées une fois. FALSE : indisponibles. */
static inline gboolean sermo_metron_forme_fonctions(SermoMetronFormeCalculer *calculer,
	SermoMetronFormeDessiner *dessiner)
{
	static gboolean                 cherchees = FALSE;
	static SermoMetronFormeCalculer c = NULL;
	static SermoMetronFormeDessiner d = NULL;

	if (!cherchees) {
		cherchees = TRUE;
#ifndef _WIN32
		/* sermo_metron() a déjà chargé la bibliothèque et contrôlé son numéro
		 * d'interface : c'est la même, retenue par sermo_metron_ouvrir(). */
		if (sermo_metron()->trait) {
			void *lib = sermo_metron_ouvrir();

			if (lib) {
				c = (SermoMetronFormeCalculer) dlsym(lib, "metron_forme_calculer");
				d = (SermoMetronFormeDessiner) dlsym(lib, "metron_forme_dessiner");
			}
		}
#endif
	}
	if (calculer) *calculer = c;
	if (dessiner) *dessiner = d;
	return c && d;
}

/* Ramène une valeur à l'étendue de sa jauge : 0 à range-min, 1 à range-max,
 * écrêtée. NAN : bornes qui ne font pas une étendue, ou valeur illisible. */
static inline double sermo_metron_forme_rayon(double valeur, double minimum, double maximum)
{
	if (!isfinite(valeur) || !sermo_metron_etendue_valide(minimum, maximum))
		return NAN;
	return CLAMP((valeur - minimum) / (maximum - minimum), 0.0, 1.0);
}

/* ─── La mémoire des relevés : shape-echoes= ─────────────────────────────── */
#define SERMO_METRON_CLE_FORME_MEMOIRE "sermo-metron-forme-memoire"

/* Les derniers relevés, du plus ancien au plus récent : `echos` + 1 au plus. */
typedef struct {
	guint  echos, n, tranches;
	double rayons[(SERMO_METRON_FORME_ECHOS_MAX + 1) * SERMO_METRON_FORME_AXES_MAX];
} SermoMetronFormeMemoire;

/* Lit shape-echoes=. Absent : 0. Pas un entier de 0 à 5 : 0, et c'est dit. */
static inline guint sermo_metron_forme_echos_lire(const char *texte)
{
	char   *fin = NULL;
	guint64 v;

	if (!texte)
		return 0;
	v = g_ascii_strtoull(texte, &fin, 10);
	while (fin != texte && g_ascii_isspace(*fin))
		fin++;
	if (fin == texte || *fin != '\0' || !g_ascii_isdigit(*texte) || v > SERMO_METRON_FORME_ECHOS_MAX) {
		g_warning("shape-echoes=\"%s\": not an integer between 0 and %u, no echo.", texte,
			SERMO_METRON_FORME_ECHOS_MAX);
		return 0;
	}
	return (guint) v;
}

/* Pose une mémoire vide sur la boîte. */
static inline void sermo_metron_forme_memoire_poser(GObject *boite, guint echos)
{
	SermoMetronFormeMemoire *m = g_new0(SermoMetronFormeMemoire, 1);

	m->echos = MIN(echos, SERMO_METRON_FORME_ECHOS_MAX);
	g_object_set_data_full(boite, SERMO_METRON_CLE_FORME_MEMOIRE, m, g_free);
}

static inline SermoMetronFormeMemoire *sermo_metron_forme_memoire(GObject *boite)
{
	return boite ? g_object_get_data(boite, SERMO_METRON_CLE_FORME_MEMOIRE) : NULL;
}

/* Le relevé du moment, appelé à chaque dessin. Identique au dernier gardé : rien
 * ne change. Différent : il devient le dernier, et le plus ancien est oublié
 * quand la mémoire est pleine. */
static inline void sermo_metron_forme_memoire_relever(SermoMetronFormeMemoire *m,
	const double *rayons, guint n)
{
	guint i;

	if (!m || n == 0 || n > SERMO_METRON_FORME_AXES_MAX)
		return;
	if (m->n != n) {             /* première fois */
		m->n = n;
		m->tranches = 0;
	}
	if (m->tranches) {
		const double *dernier = m->rayons + (gsize) (m->tranches - 1) * n;

		for (i = 0; i < n && dernier[i] == rayons[i]; i++)
			;
		if (i == n)
			return;
	}
	if (m->tranches == m->echos + 1) {
		memmove(m->rayons, m->rayons + n, sizeof(double) * (gsize) (m->tranches - 1) * n);
		m->tranches--;
	}
	memcpy(m->rayons + (gsize) m->tranches * n, rayons, sizeof(double) * n);
	m->tranches++;
}

/* Trace la forme des `n` axes dans une surface de `largeur` × `hauteur`.
 * `rayons` : [tranches × n], la DERNIÈRE tranche est le relevé courant, les
 * précédentes servent aux `echos` (0 : aucun). `valeurs` : les n valeurs
 * courantes, pour la légende. `encre` : rouge, vert, bleu, alpha du thème.
 * FALSE, et RIEN n'est tracé : bibliothèque ou palette absente, moins de trois
 * axes ou plus de douze, rayon illisible, place trop petite. L'appelant
 * dessine alors ses barres. */
static inline gboolean sermo_metron_forme_tracer(cairo_t *cr, PangoContext *pango,
	int largeur, int hauteur, const double *rayons, guint tranches, guint n, guint echos,
	const double *valeurs, const double encre[4])
{
	SermoMetronFormeCalculer  calculer;
	SermoMetronFormeDessiner  dessiner;
	SermoMetronFormeEntree    entree;
	SermoMetronFormeReglages  reglages;
	SermoMetronFormeCalculee *forme;
	double   couleurs[SERMO_METRON_FORME_AXES_MAX][3];
	double  *contour;
	gint64  *instants;
	char     tampon[G_ASCII_DTOSTR_BUF_SIZE], ligne[G_ASCII_DTOSTR_BUF_SIZE + 16];
	double   cx, cy, rayon, pas, x, y;
	const double *courant;
	guint    i, k;
	gboolean fait;

	if (!sermo_metron_forme_fonctions(&calculer, &dessiner)
	    || n < SERMO_METRON_FORME_AXES_MIN || n > SERMO_METRON_FORME_AXES_MAX
	    || tranches == 0 || !rayons || !valeurs)
		return FALSE;
	courant = rayons + (gsize) (tranches - 1) * n;
	for (i = 0; i < n; i++)
		if (!isfinite(courant[i]) || !isfinite(valeurs[i]) || !sermo_metron_teinte(i, couleurs[i]))
			return FALSE;
	rayon = MIN(largeur * 0.5, (double) hauteur) / 2.0 - 22.0;
	if (rayon < 30.0)
		return FALSE;
	cx = 24.0 + rayon;
	cy = hauteur / 2.0;

	/* Ce que la bibliothèque reçoit : les rayons, relevés au plancher. */
	contour  = g_new(double, (gsize) tranches * n);
	instants = g_new(gint64, tranches);
	for (k = 0; k < tranches; k++) {
		instants[k] = (gint64) k * G_USEC_PER_SEC;
		for (i = 0; i < n; i++) {
			double r = rayons[(gsize) k * n + i];

			contour[(gsize) k * n + i] = isfinite(r) ? MAX(r, SERMO_METRON_FORME_PLANCHER) : NAN;
		}
	}
	entree.axes = n; entree.tranches = tranches;
	entree.instants_us = instants; entree.rayons = contour;
	entree.estimees = NULL; entree.couleurs = (const double (*)[3]) couleurs;
	reglages.espace = SERMO_METRON_FORME_LISSAGE; reglages.temps = 0.0;
	reglages.traces = MIN(echos, SERMO_METRON_FORME_ECHOS_MAX); reglages.brut = FALSE;
	forme = g_new0(SermoMetronFormeCalculee, 1);
	fait = calculer(forme, &entree, tranches - 1, &reglages);
	g_free(contour);
	g_free(instants);
	if (!fait) {
		g_free(forme);
		return FALSE;
	}

	/* Les repères, sous la forme : cercles à 50 % et 100 %, un rayon par axe. */
	cairo_save(cr);
	cairo_set_line_width(cr, 1.0);
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3] * 0.16);
	cairo_new_path(cr);
	cairo_arc(cr, cx, cy, rayon * 0.5, 0.0, 2.0 * G_PI);
	cairo_stroke(cr);
	for (i = 0; i < n; i++) {
		double angle = -G_PI / 2.0 + 2.0 * G_PI * i / n;

		cairo_move_to(cr, cx, cy);
		cairo_line_to(cr, cx + rayon * cos(angle), cy + rayon * sin(angle));
	}
	cairo_stroke(cr);
	cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3] * 0.40);
	cairo_arc(cr, cx, cy, rayon, 0.0, 2.0 * G_PI);
	cairo_stroke(cr);
	cairo_restore(cr);

	/* La forme : échos estompés, puis le contour lissé. */
	cairo_save(cr);
	dessiner(cr, cx, cy, rayon, forme, TRUE);
	cairo_restore(cr);
	g_free(forme);

	/* Sur chaque axe : le point à la valeur EXACTE, et le numéro au bout. */
	for (i = 0; i < n; i++) {
		double angle = -G_PI / 2.0 + 2.0 * G_PI * i / n;
		double px = cx + rayon * courant[i] * cos(angle), py = cy + rayon * courant[i] * sin(angle);

		cairo_new_path(cr);
		cairo_arc(cr, px, py, 3.5, 0.0, 2.0 * G_PI);
		cairo_set_source_rgb(cr, couleurs[i][0], couleurs[i][1], couleurs[i][2]);
		cairo_fill_preserve(cr);
		cairo_set_source_rgba(cr, encre[0], encre[1], encre[2], encre[3]);
		cairo_set_line_width(cr, 1.0);
		cairo_stroke(cr);
		g_snprintf(ligne, sizeof ligne, "%u", i + 1);
		sermo_metron_anneau_ecrire(cr, pango, ligne,
			cx + (rayon + 11.0) * cos(angle), cy + (rayon + 11.0) * sin(angle),
			11.0, TRUE, TRUE);
	}

	/* La légende : pastille de la teinte, numéro, valeur. Une ligne par axe. */
	pas = MIN(18.0, (hauteur - 12.0) / n);
	x = cx + rayon + 34.0;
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
			g_ascii_formatd(tampon, sizeof tampon, "%g", valeurs[i]));
		sermo_metron_anneau_ecrire(cr, pango, ligne, x + pas * 0.6 + 8.0, y,
			pas * 0.72, FALSE, FALSE);
	}
	return TRUE;
}

#endif /* SERMO_METRON_FORME_H */
