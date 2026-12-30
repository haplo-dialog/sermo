/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.c — les rendus render="gauge", "ring" et "shape" (html).
 * Voir widget_metron.h.
 */
#include "html-compat.h"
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
    char  *(*jauge)(int, int, double, double, double, double, double, const double[3]);
    char  *(*anneau)(int, int, const double *, unsigned, const double[3]);
    char  *(*forme)(int, int, const double *, const double *, const double *, unsigned, const double[3]);
    void   (*liberer)(char *);
    void   (*place)(const char *, int *, int *);
    double (*seuil)(const char *, const char *);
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
        m.jauge   = (char *(*)(int, int, double, double, double, double, double, const double[3])) dlsym(lib, "sermo_rendus_jauge");
        m.anneau  = (char *(*)(int, int, const double *, unsigned, const double[3])) dlsym(lib, "sermo_rendus_anneau");
        m.forme   = (char *(*)(int, int, const double *, const double *, const double *, unsigned, const double[3])) dlsym(lib, "sermo_rendus_forme");
        m.liberer = (void (*)(char *)) dlsym(lib, "sermo_rendus_liberer");
        m.place   = (void (*)(const char *, int *, int *)) dlsym(lib, "sermo_rendus_place");
        m.seuil   = (double (*)(const char *, const char *)) dlsym(lib, "sermo_rendus_seuil_lire");
        if (m.jauge && m.anneau && m.forme && m.liberer && m.place && m.seuil)
            trouve = &m;
        else
            dlclose(lib);
    }
#endif
    return trouve;
}

int html_metron_niveau_lire(void *attr_, double *bas, double *haut)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    const Module *m;

    *bas = *haut = NAN;
    if (!v)
        return HTML_METRON_AUCUN;
    if (!strcasecmp(v, "trend")) {
        g_warning("render=\"trend\": a page gets no refresh, this port draws the ordinary bar.");
        return HTML_METRON_AUCUN;
    }
    if (strcasecmp(v, "gauge") != 0)
        return HTML_METRON_AUCUN;
    if (!(m = module())) {
        g_warning("render=\"gauge\": no rendering module, drawing the ordinary bar.");
        return HTML_METRON_AUCUN;
    }
    *bas  = m->seuil("threshold-low", get_tag_attribute(attr, "threshold-low"));
    *haut = m->seuil("threshold-high", get_tag_attribute(attr, "threshold-high"));
    return HTML_METRON_ARC;
}

int html_metron_boite_lire(void *attr_)
{
    tag_attr   *attr = attr_;
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    int rendu;

    if (!v)
        return HTML_METRON_AUCUN;
    if (!strcasecmp(v, "ring"))
        rendu = HTML_METRON_ANNEAU;
    else if (!strcasecmp(v, "shape"))
        rendu = HTML_METRON_FORME;
    else
        return HTML_METRON_AUCUN;
    if (!module()) {
        g_warning("render=\"%s\": no rendering module, drawing the ordinary bars.", v);
        return HTML_METRON_AUCUN;
    }
    return rendu;
}

/* Textes clairs sur page sombre, sombres sur page claire : les deux teintes
 * de --sermo-fg (render_html.c). */
static void encre_de(int sombre, double encre[3])
{
    const double v = sombre ? 0xea / 255.0 : 0x1c / 255.0;

    encre[0] = encre[1] = v;
    encre[2] = sombre ? v : 0x1e / 255.0;
}

char *html_metron_jauge(double valeur, double minimum, double maximum, double bas,
                        double haut, int sombre, int *largeur, int *hauteur)
{
    const Module *m = module();
    double encre[3];

    if (!m)
        return NULL;
    m->place("gauge", largeur, hauteur);
    if (*largeur <= 0 || *hauteur <= 0)
        return NULL;
    encre_de(sombre, encre);
    return m->jauge(*largeur, *hauteur, valeur, minimum, maximum, bas, haut, encre);
}

char *html_metron_boite(int rendu, const double *valeurs, const double *minimums,
                        const double *maximums, unsigned n, int sombre,
                        int *largeur, int *hauteur)
{
    const Module *m = module();
    double encre[3];

    if (!m || (rendu != HTML_METRON_ANNEAU && rendu != HTML_METRON_FORME))
        return NULL;
    m->place(rendu == HTML_METRON_ANNEAU ? "ring" : "shape", largeur, hauteur);
    if (*largeur <= 0 || *hauteur <= 0)
        return NULL;
    encre_de(sombre, encre);
    if (rendu == HTML_METRON_ANNEAU)
        return m->anneau(*largeur, *hauteur, valeurs, n, encre);
    return m->forme(*largeur, *hauteur, valeurs, minimums, maximums, n, encre);
}

void html_metron_liberer(char *adresse)
{
    const Module *m = module();

    if (m && adresse)
        m->liberer(adresse);
}
