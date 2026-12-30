/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.c — lecture des attributs de rendu (sdl3). Voir widget_metron.h.
 * Le dessin et la texture sont dans render.cpp.
 */
#include "sdl3-compat.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "tag_attributes.h"
#include "widget_metron.h"
#include "sermo_rendus_client.h"   /* le dessin commun, pris dans le module à la demande */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static SdlMetron *nouveau(int rendu, const char *nom)
{
    SdlMetron *m = calloc(1, sizeof *m);

    if (!m)
        return NULL;
    m->rendu = rendu;
    m->bas = m->haut = NAN;
    sermo_metron_image_place(nom, &m->place_l, &m->place_h);
    return m;
}

SdlMetron *sdl_metron_niveau_lire(void *attr_)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    SdlMetron  *m;

    if (!v)
        return NULL;
    if (!strcasecmp(v, "gauge")) {
        if (!sermo_metron_image_jauge_possible()) {
            g_warning("render=\"gauge\": no rendering library, drawing the ordinary bar.");
            return NULL;
        }
        m = nouveau(SDL_METRON_ARC, v);
    } else if (!strcasecmp(v, "trend")) {
        if (!sermo_metron_image_courbe_possible()) {
            g_warning("render=\"trend\": no rendering library, drawing the ordinary bar.");
            return NULL;
        }
        if ((m = nouveau(SDL_METRON_COURBE, v)))
            m->courbe = sermo_metron_image_courbe_nouvelle(get_tag_attribute(attr, "trend-points"));
    } else {
        return NULL;
    }
    if (m) {
        m->bas  = sermo_metron_image_seuil_lire("threshold-low", get_tag_attribute(attr, "threshold-low"));
        m->haut = sermo_metron_image_seuil_lire("threshold-high", get_tag_attribute(attr, "threshold-high"));
    }
    return m;
}

SdlMetron *sdl_metron_boite_lire(void *attr_)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    SdlMetron  *m;

    if (!v)
        return NULL;
    if (!strcasecmp(v, "ring")) {
        if (!sermo_metron_image_anneau_possible()) {
            g_warning("render=\"ring\": no rendering library, drawing the ordinary bars.");
            return NULL;
        }
        return nouveau(SDL_METRON_ANNEAU, v);
    }
    if (!strcasecmp(v, "shape")) {
        if (!sermo_metron_image_forme_possible()) {
            g_warning("render=\"shape\": no rendering library, drawing the ordinary bars.");
            return NULL;
        }
        if ((m = nouveau(SDL_METRON_FORME, v)))
            m->memoire = sermo_metron_image_forme_nouvelle(get_tag_attribute(attr, "shape-echoes"));
        return m;
    }
    return NULL;
}

void sdl_metron_point(SdlMetron *m, double valeur)
{
    if (!m || m->rendu != SDL_METRON_COURBE)
        return;
    sermo_metron_image_courbe_ajouter(m->courbe, valeur);
    m->serie++;
}

void sdl_metron_liberer(SdlMetron *m)
{
    if (!m)
        return;
    sermo_metron_image_courbe_detruire(m->courbe);
    sermo_metron_image_liberer(m->memoire);
    free(m);
}
