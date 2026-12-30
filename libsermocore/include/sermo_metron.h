/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron.h — la bibliothèque de rendu facultative, chargée à la demande.
 *
 * <levelbar render="gauge"> demande un dessin en arc. Les ports qui savent le
 * faire (gtk3, gtk4) passent par libmetron-rendu, qui dessine avec Cairo et ne
 * trace AUCUN texte : la valeur au centre est écrite par le port.
 * render="trend" (sermo_metron_courbe.h) et, sur une boîte, render="ring"
 * (sermo_metron_anneau.h) passent par le même chargement.
 *
 * La bibliothèque est construite par sermo (libsermocore/rendus/metron/) et
 * livrée à part, dans son dossier privé : aucun port n'y est lié. Elle est
 * cherchée au premier besoin, en deux lieux fixes (sermo_metron_ouvrir) : ce
 * dossier, puis le dossier du programme. Ni le XML, ni LD_LIBRARY_PATH, ni
 * une bibliothèque du même nom installée par un autre logiciel ne la
 * désignent. Son numéro d'interface est comparé à celui que ce fichier
 * connaît : un autre numéro, et elle est ignorée.
 * Absente, refusée, ou écartée par SERMO_NO_METRON=1 : sermo_metron_jauge()
 * rend NULL, et le port dessine sa barre ordinaire. Le même XML donne alors la
 * même valeur.
 *
 * Hors des systèmes à dlopen (Windows), le chargement n'est pas tenté.
 *
 * Fichier d'en-tête seul, fonctions « static » : chaque port qui l'inclut a sa
 * copie, le cœur n'en sait rien.
 */
#ifndef SERMO_METRON_H
#define SERMO_METRON_H

#include <math.h>
#include <string.h>
#include <cairo.h>
#include <glib-object.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif

#define SERMO_METRON_BIBLIOTHEQUE "libmetron-rendu.so.0"
#define SERMO_METRON_INTERFACE    1u

/* Teinte de la jauge : la première de la palette Néon (#00ffe1). */
#define SERMO_METRON_NEON_R 0.0
#define SERMO_METRON_NEON_V 1.0
#define SERMO_METRON_NEON_B 0.882
/* Teinte de l'arc quand la valeur a passé un seuil : la quatrième (#ff4c94). */
#define SERMO_METRON_ALERTE_R 1.0
#define SERMO_METRON_ALERTE_V 0.298
#define SERMO_METRON_ALERTE_B 0.580

/* La jauge de l'interface 1, champ pour champ. */
typedef struct {
	double   valeur, minimum, maximum;   /* valeur NAN : piste seule */
	double   seuil_bas, seuil_haut;      /* NAN : aucun */
	double   rgb[3];
	gboolean lumineux;
} SermoMetronJauge;

/* Arc sur 270 degrés, graduations. FALSE : bornes refusées, rien n'est tracé. */
typedef gboolean (*SermoMetronJaugeDessiner)(cairo_t *cr, double cx, double cy,
	double rayon, const SermoMetronJauge *jauge);

/* Anneau : `parts` positives ou NAN (absentes, non dessinées), douze au plus ;
 * `total` NAN : somme des parts présentes. FALSE, et rien de tracé : part
 * négative, total nul ou inférieur à la somme. */
typedef gboolean (*SermoMetronAnneauDessiner)(cairo_t *cr, double cx, double cy,
	double rayon, double epaisseur, const double *parts, guint n, double total,
	const double (*couleurs)[3], gboolean lumineux);
#define SERMO_METRON_PARTS_MAX 12

/* Ce que sermo demande à la bibliothèque. Un pointeur NULL : ce dessin-là
 * n'est pas disponible, le port garde son rendu ordinaire. */
typedef struct {
	SermoMetronJaugeDessiner  jauge;
	SermoMetronAnneauDessiner anneau;
	/* Trace le chemin courant de cr avec une lueur, puis le trait ; le chemin
	 * est consommé. `force` de 0 à 1. */
	void (*trait)(cairo_t *cr, const double rgb[3], double largeur, double force);
	const char *(*teinte)(int palette, guint indice);      /* « #rrggbb », 0 = Néon */
	gboolean    (*teinte_lire)(const char *hexa, double rgb[3]);
} SermoMetron;

/* Le premier lieu de recherche : le dossier privé de sermo, donné à la
 * construction (libsermocore/rendus/metron.cmake). Vide : pas de dossier privé. */
#ifndef SERMO_METRON_PRIVEE
#define SERMO_METRON_PRIVEE ""
#endif

#ifndef _WIN32
/* Ouvre la bibliothèque de rendu, une seule fois. Deux lieux, tous deux des
 * chemins complets, et rien d'autre :
 *   1. le dossier privé de sermo, où le paquet libsermo-rendus1 la pose ;
 *   2. le dossier du programme lui-même : c'est là que la construction la
 *      pose, et c'est ce qui sert aux bancs et à qui lance sermo depuis son
 *      arbre de construction. Ce dossier vaut ce que vaut le programme.
 * Elle n'est JAMAIS demandée par son seul nom au chargeur du système : jusqu'au
 * 2026-12-28 elle l'était, et sermo prenait alors, à défaut de la sienne,
 * celle qu'un autre logiciel avait installée sous ce nom — une bibliothèque
 * qui n'est pas la sienne, et dont une structure peut changer de taille sans
 * que le numéro d'interface bouge. Une bibliothèque qui n'a pas le numéro
 * attendu est écartée, et la recherche continue. NULL : aucune n'est utilisable. */
static inline void *sermo_metron_ouvrir(void)
{
	static gboolean cherchee = FALSE;
	static void    *retenue = NULL;
	const char     *lieux[2] = { SERMO_METRON_PRIVEE, NULL };
	char           *moi, *cote = NULL;

	if (cherchee)
		return retenue;
	cherchee = TRUE;
	moi = g_file_read_link("/proc/self/exe", NULL);
	if (moi && moi[0] == '/') {
		char *dossier = g_path_get_dirname(moi);

		cote = g_build_filename(dossier, SERMO_METRON_BIBLIOTHEQUE, NULL);
		g_free(dossier);
	}
	g_free(moi);
	lieux[1] = cote;
	for (int i = 0; i < 2 && !retenue; i++) {
		void   *lib;
		guint (*numero)(void);

		/* Un chemin complet, ou rien : jamais un nom que le chargeur résoudrait. */
		if (!lieux[i] || lieux[i][0] != '/' || !(lib = dlopen(lieux[i], RTLD_NOW | RTLD_LOCAL)))
			continue;
		numero = (guint (*)(void)) dlsym(lib, "metron_rendu_interface");
		if (numero && numero() == SERMO_METRON_INTERFACE) {
			retenue = lib;
		} else {
			g_warning("render: %s has another interface than %u, ignored.",
				lieux[i], SERMO_METRON_INTERFACE);
			dlclose(lib);
		}
	}
	g_free(cote);
	return retenue;
}
#endif

/* Cherchée une seule fois ; chargée, elle le reste jusqu'à la fin du programme.
 * Rend toujours une structure ; ses pointeurs sont NULL si rien n'est utilisable. */
static inline const SermoMetron *sermo_metron(void)
{
	static gboolean    cherchee = FALSE;
	static SermoMetron m = { NULL, NULL, NULL, NULL, NULL };

	if (cherchee)
		return &m;
	cherchee = TRUE;
#ifndef _WIN32
	{
		const gchar *sans = g_getenv("SERMO_NO_METRON");
		void        *lib;

		if (sans && *sans && strcmp(sans, "0") != 0)
			return &m;
		if (!(lib = sermo_metron_ouvrir()))
			return &m;
		m.jauge  = (SermoMetronJaugeDessiner)  dlsym(lib, "metron_jauge_dessiner");
		m.anneau = (SermoMetronAnneauDessiner) dlsym(lib, "metron_anneau_dessiner");
		m.trait  = (void (*)(cairo_t *, const double[3], double, double)) dlsym(lib, "metron_trait_lumineux");
		m.teinte = (const char *(*)(int, guint)) dlsym(lib, "metron_palette_teinte");
		m.teinte_lire = (gboolean (*)(const char *, double[3])) dlsym(lib, "metron_teinte_lire");
	}
#endif
	return &m;
}

/* NULL si la jauge en arc n'est pas disponible. */
static inline SermoMetronJaugeDessiner sermo_metron_jauge(void)
{
	return sermo_metron()->jauge;
}

/* Teinte Néon numéro `indice`, lue dans la bibliothèque. FALSE si elle ne la
 * donne pas : l'appelant ne dessine alors pas. */
static inline gboolean sermo_metron_teinte(guint indice, double rgb[3])
{
	const SermoMetron *m = sermo_metron();
	const char        *hexa;

	if (!m->teinte || !m->teinte_lire || !(hexa = m->teinte(0, indice)))
		return FALSE;
	return m->teinte_lire(hexa, rgb);
}

/* ─── Seuils : threshold-low= et threshold-high= ─────────────────────────────
 * Ils ne touchent QUE le dessin en arc : zones marquées sur la piste, et, quand
 * la valeur a passé un seuil, une autre teinte pour l'arc ET un repère en
 * triangle sous la valeur — la teinte seule ne suffit pas à qui distingue mal
 * les couleurs. La valeur rendue par le widget n'en dépend jamais. */
#define SERMO_METRON_CLE_SEUIL_BAS  "sermo-metron-seuil-bas"
#define SERMO_METRON_CLE_SEUIL_HAUT "sermo-metron-seuil-haut"

/* Lit un seuil dans un attribut. NAN : attribut absent ou qui n'est pas un
 * nombre fini (dit par un avertissement) — donc aucun seuil. */
static inline double sermo_metron_seuil_lire(const char *nom, const char *texte)
{
	char  *fin = NULL;
	double v;

	if (!texte)
		return NAN;
	v = g_ascii_strtod(texte, &fin);
	while (fin != texte && g_ascii_isspace(*fin))
		fin++;
	if (fin == texte || *fin != '\0' || !isfinite(v)) {
		g_warning("%s=\"%s\": not a number, threshold ignored.", nom, texte);
		return NAN;
	}
	return v;
}

/* Range les deux seuils sur l'objet qui porte la valeur. */
static inline void sermo_metron_seuils_poser(GObject *objet, double bas, double haut)
{
	double *b = g_new(double, 1), *h = g_new(double, 1);

	*b = bas; *h = haut;
	g_object_set_data_full(objet, SERMO_METRON_CLE_SEUIL_BAS, b, g_free);
	g_object_set_data_full(objet, SERMO_METRON_CLE_SEUIL_HAUT, h, g_free);
}

/* Les bornes écrites dans le XML, gardées à côté du widget. GtkLevelBar refuse
 * une borne négative et garde alors la sienne : lue sur le widget, l'étendue
 * [-20, 20] devenait [0, 20] et l'arc restait à zéro, alors que les autres
 * ports dessinaient juste (vu le 2026-12-28). Le dessin lit donc ces bornes-ci. */
#define SERMO_METRON_CLE_BORNE_MIN "sermo-metron-borne-min"
#define SERMO_METRON_CLE_BORNE_MAX "sermo-metron-borne-max"

static inline void sermo_metron_bornes_poser(GObject *objet, double minimum, double maximum)
{
	double *a = g_new(double, 1), *b = g_new(double, 1);

	*a = minimum; *b = maximum;
	g_object_set_data_full(objet, SERMO_METRON_CLE_BORNE_MIN, a, g_free);
	g_object_set_data_full(objet, SERMO_METRON_CLE_BORNE_MAX, b, g_free);
}

/* La borne gardée ; à défaut (widget créé sans passer par là), celle donnée. */
static inline double sermo_metron_borne_min(GObject *objet, double repli)
{
	const double *v = g_object_get_data(objet, SERMO_METRON_CLE_BORNE_MIN);
	return v ? *v : repli;
}

static inline double sermo_metron_borne_max(GObject *objet, double repli)
{
	const double *v = g_object_get_data(objet, SERMO_METRON_CLE_BORNE_MAX);
	return v ? *v : repli;
}

/* Deux bornes font-elles une étendue qu'on peut dessiner ? Leur écart doit
 * être fini lui aussi : de -1e308 à 1e308, chaque borne est finie mais
 * l'écart déborde, et la position calculée n'a plus de sens. */
static inline gboolean sermo_metron_etendue_valide(double minimum, double maximum)
{
	return isfinite(minimum) && isfinite(maximum) && maximum > minimum
	       && isfinite(maximum - minimum);
}

/* Remplit seuils et teinte de la jauge d'après la valeur déjà posée.
 * Rend -1 sous le seuil bas, +1 au-dessus du seuil haut, 0 sinon. */
static inline int sermo_metron_seuils_appliquer(GObject *objet, SermoMetronJauge *jauge)
{
	const double *b = g_object_get_data(objet, SERMO_METRON_CLE_SEUIL_BAS);
	const double *h = g_object_get_data(objet, SERMO_METRON_CLE_SEUIL_HAUT);
	int etat = 0;

	jauge->seuil_bas  = b ? *b : NAN;
	jauge->seuil_haut = h ? *h : NAN;
	if (isfinite(jauge->seuil_bas) && jauge->valeur < jauge->seuil_bas)
		etat = -1;
	else if (isfinite(jauge->seuil_haut) && jauge->valeur > jauge->seuil_haut)
		etat = 1;
	if (etat) {
		jauge->rgb[0] = SERMO_METRON_ALERTE_R; jauge->rgb[1] = SERMO_METRON_ALERTE_V; jauge->rgb[2] = SERMO_METRON_ALERTE_B;
	} else {
		jauge->rgb[0] = SERMO_METRON_NEON_R; jauge->rgb[1] = SERMO_METRON_NEON_V; jauge->rgb[2] = SERMO_METRON_NEON_B;
	}
	return etat;
}

/* Repère de dépassement : un triangle plein, pointe en bas sous le seuil bas,
 * pointe en haut au-dessus du seuil haut. La couleur courante de cr est gardée. */
static inline void sermo_metron_repere(cairo_t *cr, double cx, double y, double taille, int etat)
{
	double demi = taille * 0.6;

	if (!etat)
		return;
	cairo_new_path(cr);
	if (etat < 0) {
		cairo_move_to(cr, cx - demi, y);
		cairo_line_to(cr, cx + demi, y);
		cairo_line_to(cr, cx, y + taille);
	} else {
		cairo_move_to(cr, cx - demi, y + taille);
		cairo_line_to(cr, cx + demi, y + taille);
		cairo_line_to(cr, cx, y);
	}
	cairo_close_path(cr);
	cairo_fill(cr);
}

#endif /* SERMO_METRON_H */
