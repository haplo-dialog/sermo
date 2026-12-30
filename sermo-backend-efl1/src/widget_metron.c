/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.c — les rendus render="gauge", "trend", "ring" et "shape" (efl1).
 * Voir widget_metron.h.
 */
#include "efl-compat.h"
#include "efl-globals.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "tag_attributes.h"
#include "widget_metron.h"
#include "sermo_rendus_client.h"   /* le dessin commun, pris dans le module à la demande */
#include <math.h>
#include <string.h>

#define CLE_NIVEAU "niveau"
#define CLE_JAUGE  "sermo_metron_jauge"
#define CLE_BOITE  "sermo_metron_boite"
#define JAUGES_MAX 12

/* Texte clair : le thème d'EFL est sombre. Le fond n'est pas donné : l'image
 * est transparente (sermo_metron_image_format_argb). */
static const double ENCRE[3] = { 0.87, 0.87, 0.87 };
static const double FOND[3]  = { 0.0, 0.0, 0.0 };

static void format_regler(void)
{
    static int fait = 0;

    if (!fait) {
        sermo_metron_image_format_argb(1);
        fait = 1;
    }
}

/* Pose `argb` (largeur × hauteur entiers de 32 bits) dans l'objet image, puis
 * libère le tampon. */
static void image_poser(Evas_Object *image, unsigned char *argb, int largeur, int hauteur)
{
    evas_object_image_colorspace_set(image, EVAS_COLORSPACE_ARGB8888);
    evas_object_image_alpha_set(image, EINA_TRUE);
    evas_object_image_size_set(image, largeur, hauteur);
    evas_object_image_data_copy_set(image, argb);
    evas_object_image_data_update_add(image, 0, 0, largeur, hauteur);
    sermo_metron_image_liberer(argb);
}

/* La taille à dessiner : celle de l'objet, jamais moins que la place demandée. */
static void taille(Evas_Object *o, int min_l, int min_h, int *largeur, int *hauteur)
{
    int l = 0, h = 0;

    evas_object_geometry_get(o, NULL, NULL, &l, &h);
    *largeur = l > min_l ? l : min_l;
    *hauteur = h > min_h ? h : min_h;
}

/* ─── La jauge : arc ou courbe ─────────────────────────────────────────────── */

typedef struct {
    int    courbe;                   /* 0 : arc, 1 : courbe */
    double bas, haut;                /* seuils ; NAN : aucun */
    void  *points;                   /* mémoire de la courbe */
    int    place_l, place_h;
    int    l, h;                     /* taille du dernier dessin */
} Jauge;

static void jauge_dessiner(Evas_Object *image)
{
    Jauge  *j = evas_object_data_get(image, CLE_JAUGE);
    Niveau *nv = evas_object_data_get(image, CLE_NIVEAU);
    unsigned char *argb;
    int l, h;

    if (!j || !nv)
        return;
    taille(image, j->place_l, j->place_h, &l, &h);
    if (j->courbe)
        argb = sermo_metron_image_courbe(l, h, j->points, nv->min, nv->max, j->bas, j->haut, FOND, ENCRE);
    else
        argb = sermo_metron_image_jauge(l, h, nv->valeur, nv->min, nv->max, j->bas, j->haut, FOND, ENCRE);
    if (!argb)
        return;                      /* dessin refusé : la dernière image reste */
    image_poser(image, argb, l, h);
    j->l = l; j->h = h;
}

static void jauge_taille_changee(void *data, Evas *e, Evas_Object *image, void *info)
{
    Jauge *j = evas_object_data_get(image, CLE_JAUGE);
    int l, h;

    (void) data; (void) e; (void) info;
    if (!j)
        return;
    taille(image, j->place_l, j->place_h, &l, &h);
    if (l != j->l || h != j->h)
        jauge_dessiner(image);
}

static void jauge_liberer(void *data, Evas *e, Evas_Object *image, void *info)
{
    Jauge *j = data;

    (void) e; (void) image; (void) info;
    sermo_metron_image_courbe_detruire(j->points);
    g_free(j);
}

Evas_Object *efl_metron_niveau_creer(Evas_Object *parent, tag_attr *attr, double min, double max)
{
    const char  *v = attr ? get_tag_attribute(attr, "render") : NULL;
    Evas_Object *image;
    Jauge       *j;
    int          courbe;

    if (!v)
        return NULL;
    if (!g_ascii_strcasecmp(v, "gauge")) {
        if (!sermo_metron_image_jauge_possible()) {
            g_warning("render=\"gauge\": no rendering library, drawing the ordinary bar.");
            return NULL;
        }
        courbe = 0;
    } else if (!g_ascii_strcasecmp(v, "trend")) {
        if (!sermo_metron_image_courbe_possible()) {
            g_warning("render=\"trend\": no rendering library, drawing the ordinary bar.");
            return NULL;
        }
        courbe = 1;
    } else {
        return NULL;
    }
    if (!(max > min)) {
        g_warning("render=\"%s\": range-min and range-max do not make a range, drawing the ordinary bar.", v);
        return NULL;
    }
    format_regler();
    j = g_new0(Jauge, 1);
    j->courbe = courbe;
    j->bas  = sermo_metron_image_seuil_lire("threshold-low", get_tag_attribute(attr, "threshold-low"));
    j->haut = sermo_metron_image_seuil_lire("threshold-high", get_tag_attribute(attr, "threshold-high"));
    if (courbe)
        j->points = sermo_metron_image_courbe_nouvelle(get_tag_attribute(attr, "trend-points"));
    sermo_metron_image_place(v, &j->place_l, &j->place_h);

    image = evas_object_image_filled_add(evas_object_evas_get(parent));
    evas_object_data_set(image, CLE_JAUGE, j);
    evas_object_size_hint_min_set(image, j->place_l, j->place_h);
    evas_object_event_callback_add(image, EVAS_CALLBACK_DEL, jauge_liberer, j);
    evas_object_event_callback_add(image, EVAS_CALLBACK_RESIZE, jauge_taille_changee, NULL);
    return image;
}

int efl_metron_niveau_est_image(Evas_Object *jauge)
{
    return jauge && evas_object_data_get(jauge, CLE_JAUGE) != NULL;
}

/* ─── La boîte : anneau ou forme libre ─────────────────────────────────────── */

typedef struct {
    int          forme;              /* 0 : anneau, 1 : forme libre */
    void        *memoire;            /* relevés de la forme libre */
    int          n;
    Evas_Object *jauges[JAUGES_MAX];
    Evas_Object *ext, *barres, *image;
    int          montre_image;
    int          place_l, place_h;
    int          l, h;               /* taille du dernier dessin */
    int          en_cours;
    Ecore_Job   *tache;              /* actualisation demandée, pas encore faite */
} Boite;

/* Refait l'image d'après les valeurs du moment, et montre l'image ou les barres. */
static void boite_actualiser(Boite *b)
{
    double valeurs[JAUGES_MAX], mins[JAUGES_MAX], maxs[JAUGES_MAX];
    unsigned char *argb;
    int i, l, h;

    if (b->en_cours)
        return;
    b->en_cours = 1;
    for (i = 0; i < b->n; i++) {
        Niveau *nv = evas_object_data_get(b->jauges[i], CLE_NIVEAU);

        valeurs[i] = nv ? nv->valeur : 0.0;
        mins[i]    = nv ? nv->min : 0.0;
        maxs[i]    = nv ? nv->max : 1.0;
    }
    taille(b->ext, b->place_l, b->place_h, &l, &h);
    if (b->forme)
        argb = sermo_metron_image_forme(l, h, b->memoire, valeurs, mins, maxs, (unsigned) b->n, FOND, ENCRE);
    else
        argb = sermo_metron_image_anneau(l, h, valeurs, (unsigned) b->n, FOND, ENCRE);
    if (argb) {
        image_poser(b->image, argb, l, h);
        b->l = l; b->h = h;
    }
    if ((argb != NULL) != b->montre_image) {
        Evas_Object *entre = argb ? b->image : b->barres, *sort = argb ? b->barres : b->image;

        elm_box_unpack(b->ext, sort);
        evas_object_hide(sort);
        elm_box_pack_end(b->ext, entre);
        evas_object_show(entre);
        b->montre_image = argb != NULL;
    }
    b->en_cours = 0;
}

/* Une jauge vient de changer : l'image sera refaite UNE fois, au retour à la
 * boucle principale. Quatre jauges rejouées dans le même tour d'un minuteur
 * font donc un seul relevé — sans cela la mémoire des échos se remplissait
 * d'états intermédiaires collés à la forme courante, et l'on ne voyait aucun
 * écho (vu à l'œil le 2026-12-27). */
static void boite_tache(void *data)
{
    Boite *b = data;

    b->tache = NULL;
    boite_actualiser(b);
}

static void boite_demander(Boite *b)
{
    if (!b->tache)
        b->tache = ecore_job_add(boite_tache, b);
}

static void boite_taille_changee(void *data, Evas *e, Evas_Object *image, void *info)
{
    Boite *b = data;
    int l, h;

    (void) e; (void) image; (void) info;
    taille(b->ext, b->place_l, b->place_h, &l, &h);
    if (b->montre_image && (l != b->l || h != b->h))
        boite_actualiser(b);
}

static void boite_liberer(void *data, Evas *e, Evas_Object *ext, void *info)
{
    Boite *b = data;

    (void) e; (void) ext; (void) info;
    if (b->tache)
        ecore_job_del(b->tache);
    /* Celui des deux qui n'est pas dans la boîte n'est pas détruit avec elle. */
    evas_object_del(b->montre_image ? b->barres : b->image);
    sermo_metron_image_liberer(b->memoire);
    g_free(b);
}

Evas_Object *efl_metron_boite(Evas_Object *boite, Evas_Object **enfants, const int *types,
                              int n, tag_attr *attr)
{
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    Boite *b;
    int    forme, i, accepte;

    if (!v)
        return boite;
    if (!g_ascii_strcasecmp(v, "ring"))
        forme = 0;
    else if (!g_ascii_strcasecmp(v, "shape"))
        forme = 1;
    else
        return boite;
    if (forme ? !sermo_metron_image_forme_possible() : !sermo_metron_image_anneau_possible()) {
        g_warning("render=\"%s\": no rendering library, drawing the ordinary bars.", v);
        return boite;
    }
    /* Que des <levelbar>, douze au plus ; anneau : étendues à partir de zéro ;
     * forme : trois jauges au moins, bornes qui font une étendue. */
    accepte = n >= (forme ? 3 : 1) && n <= JAUGES_MAX;
    for (i = 0; accepte && i < n; i++) {
        Niveau *nv = enfants[i] ? evas_object_data_get(enfants[i], CLE_NIVEAU) : NULL;

        if (types[i] != WIDGET_LEVELBAR || !nv || (forme ? !(nv->max > nv->min) : nv->min != 0.0))
            accepte = 0;
    }
    if (!accepte) {
        if (forme)
            g_warning("render=\"shape\": the box must hold 3 to %d <levelbar> and nothing else; drawing it as usual.", JAUGES_MAX);
        else
            g_warning("render=\"ring\": the box must hold 1 to %d <levelbar> whose range starts at 0, and nothing else; drawing it as usual.", JAUGES_MAX);
        return boite;
    }
    format_regler();
    b = g_new0(Boite, 1);
    b->forme = forme;
    b->n = n;
    for (i = 0; i < n; i++) {
        b->jauges[i] = enfants[i];
        evas_object_data_set(enfants[i], CLE_BOITE, b);
    }
    if (forme)
        b->memoire = sermo_metron_image_forme_nouvelle(get_tag_attribute(attr, "shape-echoes"));
    sermo_metron_image_place(v, &b->place_l, &b->place_h);
    b->barres = boite;
    b->ext = elm_box_add(efl_main_win_get());
    b->image = evas_object_image_filled_add(evas_object_evas_get(b->ext));
    evas_object_size_hint_min_set(b->image, b->place_l, b->place_h);
    evas_object_size_hint_weight_set(b->image, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
    evas_object_size_hint_align_set(b->image, EVAS_HINT_FILL, EVAS_HINT_FILL);
    evas_object_size_hint_weight_set(boite, EVAS_HINT_EXPAND, EVAS_HINT_EXPAND);
    evas_object_size_hint_align_set(boite, EVAS_HINT_FILL, EVAS_HINT_FILL);
    /* Départ : les barres, comme si le dessin n'était pas possible. */
    elm_box_pack_end(b->ext, boite);
    evas_object_show(boite);
    b->montre_image = 0;
    evas_object_event_callback_add(b->ext, EVAS_CALLBACK_DEL, boite_liberer, b);
    evas_object_event_callback_add(b->image, EVAS_CALLBACK_RESIZE, boite_taille_changee, b);
    boite_actualiser(b);
    evas_object_show(b->ext);
    return b->ext;
}

/* ─── Ce que la jauge annonce ──────────────────────────────────────────────── */

void efl_metron_niveau_change(Evas_Object *jauge)
{
    Boite *b;

    if (!jauge)
        return;
    if (efl_metron_niveau_est_image(jauge)) {
        Jauge *j = evas_object_data_get(jauge, CLE_JAUGE);

        if (!j->courbe)              /* la courbe ne bouge qu'à un point nouveau */
            jauge_dessiner(jauge);
    }
    if ((b = evas_object_data_get(jauge, CLE_BOITE)))
        boite_demander(b);
}

void efl_metron_niveau_point(Evas_Object *jauge)
{
    Jauge  *j = jauge ? evas_object_data_get(jauge, CLE_JAUGE) : NULL;
    Niveau *nv = jauge ? evas_object_data_get(jauge, CLE_NIVEAU) : NULL;

    if (!j || !j->courbe || !nv)
        return;
    sermo_metron_image_courbe_ajouter(j->points, nv->valeur);
    jauge_dessiner(jauge);
}
