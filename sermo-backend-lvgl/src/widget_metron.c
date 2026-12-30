/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.c — le module de rendus et la lecture des attributs (lvgl).
 * Voir widget_metron.h. L'affichage est dans render_lvgl.c.
 */
#include "lvgl-compat.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "tag_attributes.h"
#include "widget_metron.h"
#include "sermo_rendus_module.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif

typedef struct {
    unsigned char *(*jauge)(int, int, double, double, double, double, double, const double[3]);
    unsigned char *(*anneau)(int, int, const double *, unsigned, const double[3]);
    void          *(*courbe_nouvelle)(const char *);
    void           (*courbe_ajouter)(void *, double);
    void           (*courbe_detruire)(void *);
    unsigned char *(*courbe)(int, int, const void *, double, double, double, double, const double[3]);
    void          *(*forme_nouvelle)(const char *);
    void           (*forme_detruire)(void *);
    unsigned char *(*forme)(int, int, void *, const double *, const double *, const double *, unsigned, const double[3]);
    void           (*liberer)(unsigned char *);
    void           (*place)(const char *, int *, int *);
    double         (*seuil)(const char *, const char *);
} Module;

/* Cherché une seule fois. NULL : pas de module utilisable. */
static const Module *module(void)
{
    static int    cherche = 0;
    static Module m;
    static const Module *trouve = NULL;

    if (cherche)
        return trouve;
    cherche = 1;
#ifndef _WIN32
    {
        const char *sans = getenv("SERMO_NO_METRON");
        void       *lib;
        unsigned  (*numero)(void);

        if (sans && *sans && strcmp(sans, "0") != 0)
            return NULL;
        if (!(lib = dlopen(SERMO_RENDUS_MODULE, RTLD_NOW | RTLD_LOCAL)))
            return NULL;
        numero = (unsigned (*)(void)) dlsym(lib, "sermo_rendus_interface");
        if (!numero || numero() != SERMO_RENDUS_INTERFACE) {
            g_warning("render: %s has another interface than %u, ignored.",
                      SERMO_RENDUS_MODULE, SERMO_RENDUS_INTERFACE);
            dlclose(lib);
            return NULL;
        }
        m.jauge  = (unsigned char *(*)(int, int, double, double, double, double, double, const double[3])) dlsym(lib, "sermo_rendus_jauge_pixels");
        m.anneau = (unsigned char *(*)(int, int, const double *, unsigned, const double[3])) dlsym(lib, "sermo_rendus_anneau_pixels");
        m.courbe_nouvelle = (void *(*)(const char *)) dlsym(lib, "sermo_rendus_courbe_nouvelle");
        m.courbe_ajouter  = (void (*)(void *, double)) dlsym(lib, "sermo_rendus_courbe_ajouter");
        m.courbe_detruire = (void (*)(void *)) dlsym(lib, "sermo_rendus_courbe_detruire");
        m.courbe = (unsigned char *(*)(int, int, const void *, double, double, double, double, const double[3])) dlsym(lib, "sermo_rendus_courbe_pixels");
        m.forme_nouvelle = (void *(*)(const char *)) dlsym(lib, "sermo_rendus_forme_nouvelle");
        m.forme_detruire = (void (*)(void *)) dlsym(lib, "sermo_rendus_forme_detruire");
        m.forme = (unsigned char *(*)(int, int, void *, const double *, const double *, const double *, unsigned, const double[3])) dlsym(lib, "sermo_rendus_forme_pixels");
        m.liberer = (void (*)(unsigned char *)) dlsym(lib, "sermo_rendus_pixels_liberer");
        m.place   = (void (*)(const char *, int *, int *)) dlsym(lib, "sermo_rendus_place");
        m.seuil   = (double (*)(const char *, const char *)) dlsym(lib, "sermo_rendus_seuil_lire");
        if (m.jauge && m.anneau && m.courbe_nouvelle && m.courbe_ajouter && m.courbe_detruire
            && m.courbe && m.forme_nouvelle && m.forme_detruire && m.forme && m.liberer
            && m.place && m.seuil)
            trouve = &m;
        else
            dlclose(lib);       /* un module plus ancien, sans les pixels bruts */
    }
#endif
    return trouve;
}

static LvMetron *nouveau(const Module *mod, int rendu, const char *nom)
{
    LvMetron *m = calloc(1, sizeof *m);

    if (!m)
        return NULL;
    m->rendu = rendu;
    m->bas = m->haut = NAN;
    mod->place(nom, &m->place_l, &m->place_h);
    if (m->place_l <= 0 || m->place_h <= 0) {
        free(m);
        return NULL;
    }
    return m;
}

LvMetron *lv_metron_niveau_lire(void *attr_)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    const Module *mod;
    LvMetron   *m;
    int         rendu;

    if (!v)
        return NULL;
    if (!strcasecmp(v, "gauge"))
        rendu = LV_METRON_ARC;
    else if (!strcasecmp(v, "trend"))
        rendu = LV_METRON_COURBE;
    else
        return NULL;
    if (!(mod = module())) {
        g_warning("render=\"%s\": no rendering module, drawing the ordinary bar.", v);
        return NULL;
    }
    if (!(m = nouveau(mod, rendu, v)))
        return NULL;
    if (rendu == LV_METRON_COURBE)
        m->courbe = mod->courbe_nouvelle(get_tag_attribute(attr, "trend-points"));
    m->bas  = mod->seuil("threshold-low", get_tag_attribute(attr, "threshold-low"));
    m->haut = mod->seuil("threshold-high", get_tag_attribute(attr, "threshold-high"));
    return m;
}

LvMetron *lv_metron_boite_lire(void *attr_)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    const Module *mod;
    LvMetron   *m;
    int         rendu;

    if (!v)
        return NULL;
    if (!strcasecmp(v, "ring"))
        rendu = LV_METRON_ANNEAU;
    else if (!strcasecmp(v, "shape"))
        rendu = LV_METRON_FORME;
    else
        return NULL;
    if (!(mod = module())) {
        g_warning("render=\"%s\": no rendering module, drawing the ordinary bars.", v);
        return NULL;
    }
    if ((m = nouveau(mod, rendu, v)) && rendu == LV_METRON_FORME)
        m->memoire = mod->forme_nouvelle(get_tag_attribute(attr, "shape-echoes"));
    return m;
}

void lv_metron_point(LvMetron *m, double valeur)
{
    const Module *mod = module();

    if (!m || !mod || m->rendu != LV_METRON_COURBE)
        return;
    mod->courbe_ajouter(m->courbe, valeur);
    m->serie++;
}

void lv_metron_liberer(LvMetron *m)
{
    const Module *mod = module();

    if (!m)
        return;
    if (mod) {
        mod->courbe_detruire(m->courbe);
        mod->forme_detruire(m->memoire);
        if (m->pixels)
            mod->liberer(m->pixels);
    }
    free(m->image);
    free(m);
}

unsigned char *lv_metron_pixels_niveau(LvMetron *m, double valeur, double minimum,
                                       double maximum, const double encre[3])
{
    const Module *mod = module();

    if (!m || !mod)
        return NULL;
    if (m->rendu == LV_METRON_ARC)
        return mod->jauge(m->place_l, m->place_h, valeur, minimum, maximum, m->bas, m->haut, encre);
    if (m->rendu == LV_METRON_COURBE)
        return mod->courbe(m->place_l, m->place_h, m->courbe, minimum, maximum, m->bas, m->haut, encre);
    return NULL;
}

unsigned char *lv_metron_pixels_boite(LvMetron *m, const double *valeurs,
                                      const double *minimums, const double *maximums,
                                      unsigned n, const double encre[3])
{
    const Module *mod = module();

    if (!m || !mod)
        return NULL;
    if (m->rendu == LV_METRON_ANNEAU)
        return mod->anneau(m->place_l, m->place_h, valeurs, n, encre);
    if (m->rendu == LV_METRON_FORME)
        return mod->forme(m->place_l, m->place_h, m->memoire, valeurs, minimums, maximums, n, encre);
    return NULL;
}

void lv_metron_pixels_liberer(unsigned char *pixels)
{
    const Module *mod = module();

    if (mod && pixels)
        mod->liberer(pixels);
}
