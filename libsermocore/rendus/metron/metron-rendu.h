/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 *
 * metron-rendu.h — bibliothèque de rendu des jauges (libmetron-rendu).
 * Écrite pour Metron, du même auteur, où elle est sous GPL-3.0-or-later ;
 * placée ici par son auteur sous GPL-2.0-or-later, la licence de sermo
 * (2026-12-28). Voir LICENCES.md.
 */
#pragma once
#include <cairo.h>
#include <glib.h>

G_BEGIN_DECLS

/* Interface de libmetron-rendu : Cairo et GLib seuls, AUCUN GTK. Un programme
 * qui charge la bibliothèque dynamiquement compare metron_rendu_interface() à
 * la valeur qu'il connaît et l'ignore si elles diffèrent.
 * Les dessins ne tracent AUCUN texte : l'appelant écrit lui-même valeurs,
 * unités et états, dans sa langue. */
#define METRON_RENDU_INTERFACE 1
guint metron_rendu_interface(void);

/* ─── Oscilloscope (0.1) ─────────────────────────────────────────────── */
typedef enum {
    METRON_DECLENCHEMENT_LIBRE, METRON_DECLENCHEMENT_GAUCHE, METRON_DECLENCHEMENT_DROITE
} MetronDeclenchement;

typedef struct {
    guint millisecondes;
    MetronDeclenchement canal;
    double seuil, echelle;
    gboolean descendant, transparent, mesures;
} MetronOscilloReglages;

/* Trame float mono ou stéréo entrelacée, normalisée entre −1 et +1.
 * Le dessin emprunte les échantillons pendant l’appel et restaure le contexte. */
void metron_oscilloscope_dessiner(cairo_t *cr, int largeur, int hauteur, const float *onde,
                                  guint trames, guint voies, guint frequence,
                                  const MetronOscilloReglages *reglages);

/* ─── Palettes de l'outil d'origine ────────────────────────────────────────────── */
typedef enum {
    METRON_PALETTE_NEON, METRON_PALETTE_BOREALE, METRON_PALETTE_SOLAIRE,
    METRON_PALETTE_CONTRASTE, METRON_PALETTE_CLASSIQUE
} MetronPalette;
#define METRON_PALETTES        5
#define METRON_PALETTE_TEINTES 12
/* « #rrggbb ». Les teintes se répètent après douze ; palette hors bornes : Néon. */
const char *metron_palette_teinte(MetronPalette palette, guint indice);
const char *metron_palette_nom(MetronPalette palette);
/* Couleur réservée aux valeurs ESTIMÉES (ambre de l'outil d'origine). */
#define METRON_TEINTE_ESTIMEE "#ffb128"
gboolean metron_teinte_lire(const char *hexa, double rgb[3]);

/* Trace le chemin courant avec une lueur (halos translucides superposés, comme
 * le globe) puis le trait lui-même. Le chemin est consommé. `force` de 0 à 1. */
void metron_trait_lumineux(cairo_t *cr, const double rgb[3], double largeur, double force);

/* ─── Forme libre : calcul de la membrane de l'outil d'origine ─────────────────── */
#define METRON_FORME_AXES_MAX 48
#define METRON_FORME_ANGLES   720          /* un rayon tous les 0,5 degré */
#define METRON_FORME_ECHOS    5

/* Une tranche = un relevé. Rayons graphiques normalisés (0 au centre, 1 au
 * bord) ; NAN = mesure ABSENTE. `estimee` : valeur estimée (dessinée en ambre,
 * jamais lissée ni prolongée). Tableaux [tranches × axes], tranche par tranche. */
typedef struct {
    guint axes, tranches;
    const gint64 *instants_us;             /* temps monotone, une valeur par tranche */
    const double *rayons;
    const gboolean *estimees;              /* NULL : aucune estimation */
    const double (*couleurs)[3];           /* une couleur par axe */
} MetronFormeEntree;

typedef struct {
    double espace;                         /* lissage entre axes (en axes) ; 0 : aucun */
    double temps;                          /* constante du filtre temporel, s ; 0 : aucun */
    guint traces;                          /* échos demandés, au plus METRON_FORME_ECHOS */
    gboolean brut;                         /* ni lissage, ni raccord, ni écho */
} MetronFormeReglages;

typedef struct {
    guint axes;
    gint tranche;                          /* tranche calculée, −1 si rien */
    double rayon[METRON_FORME_AXES_MAX];   /* rayon après filtre temporel ; NAN si absent */
    /* [écho][angle][rayon, r, g, b] ; écho 0 = la tranche elle-même. Rayon 0 :
     * secteur OUVERT, rien à tracer (lacune, ou au-delà d'une estimation). */
    float profil[METRON_FORME_ECHOS + 1][METRON_FORME_ANGLES][4];
} MetronForme;

/* Calcule la forme de la tranche `tranche`. Même calcul que la membrane de
 * l'outil d'origine : filtre exponentiel causal, puis moyenne
 * gaussienne circulaire, l'un et l'autre arrêtés aux lacunes et aux estimations.
 * FALSE (forme vide) : entrée invalide. Moins de trois axes : rayons seuls. */
gboolean metron_forme_calculer(MetronForme *forme, const MetronFormeEntree *entree,
                               guint tranche, const MetronFormeReglages *reglages);

/* Dessine la forme centrée en (cx, cy), le rayon 1 valant `rayon_px` : échos
 * estompés puis contour, ouvert là où il manque une mesure. */
void metron_forme_dessiner(cairo_t *cr, double cx, double cy, double rayon_px,
                           const MetronForme *forme, gboolean lumineux);

/* ─── Jauge et anneau ────────────────────────────────────────────────── */
typedef struct {
    double valeur, minimum, maximum;       /* valeur NAN : piste seule, aucun arc */
    double seuil_bas, seuil_haut;          /* NAN : aucun */
    double rgb[3];
    gboolean lumineux;
} MetronJauge;
/* Jauge circulaire sur 270 degrés, graduations, zones au-delà des seuils.
 * FALSE : bornes invalides, rien n'est dessiné. Une valeur hors bornes est
 * dessinée en butée, l'appelant le dit. */
gboolean metron_jauge_dessiner(cairo_t *cr, double cx, double cy, double rayon,
                               const MetronJauge *jauge);

/* Anneau : `parts` positives ou NAN (absentes, NON dessinées) ; `total` NAN :
 * somme des parts présentes. FALSE, et rien de dessiné : part négative ou non
 * finie autre que NAN, total nul ou inférieur à la somme, plus de 12 parts. */
gboolean metron_anneau_dessiner(cairo_t *cr, double cx, double cy, double rayon, double epaisseur,
                                const double *parts, guint n, double total,
                                const double (*couleurs)[3], gboolean lumineux);

G_END_DECLS
