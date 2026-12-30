/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_rendus_client.h — le dessin commun, pris dans le module chargé à la
 * demande plutôt que lié au binaire.
 *
 * Pour les ports qui ne dessinent pas avec Cairo (fltk1, qt6, efl1, sdl3). Ce
 * fichier offre EXACTEMENT les fonctions de sermo_metron_image.h, sous les
 * mêmes noms ; mais au lieu d'être liées au port avec Cairo et Pango, elles
 * sont cherchées, au premier appel, dans « libsermo-rendus.so.1 »
 * (sermo_rendus_module.h), que le chargeur du système trouve par son nom. Le
 * port n'est donc lié ni à Cairo ni à Pango, et ne grossit presque pas.
 *
 * Module absent, d'un autre numéro d'interface, ou SERMO_NO_METRON=1 : chaque
 * « _possible » rend 0 et chaque dessin NULL — le port garde ses barres.
 *
 * Un port inclut CE fichier OU sermo_metron_image.h, jamais les deux.
 * Fichier d'en-tête seul, fonctions « static », C et C++, sans GLib.
 */
#ifndef SERMO_RENDUS_CLIENT_H
#define SERMO_RENDUS_CLIENT_H

#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include "sermo_rendus_module.h"   /* SERMO_RENDUS_MODULE, SERMO_RENDUS_INTERFACE */

/* Le module, cherché une seule fois par unité de compilation ; NULL s'il n'est
 * pas utilisable. dlopen compte ses appels : plusieurs unités, un seul module. */
static inline void *sermo_rendus_client_module(void)
{
    static int   cherche = 0;
    static void *lib = NULL;

    if (cherche)
        return lib;
    cherche = 1;
#ifndef _WIN32
    {
        const char *sans = getenv("SERMO_NO_METRON");
        unsigned  (*numero)(void) = NULL;
        void       *l;

        if (sans && *sans && strcmp(sans, "0") != 0)
            return NULL;
        if (!(l = dlopen(SERMO_RENDUS_MODULE, RTLD_NOW | RTLD_LOCAL)))
            return NULL;
        /* Écriture conseillée par POSIX pour ranger un symbole dans un pointeur
         * de fonction sans conversion entre pointeur d'objet et de fonction. */
        *(void **) (&numero) = dlsym(l, "sermo_rendus_interface");
        if (!numero || numero() != SERMO_RENDUS_INTERFACE) {
            dlclose(l);
            return NULL;
        }
        lib = l;
    }
#endif
    return lib;
}

/* Range dans `f` (un pointeur de fonction statique) le symbole `nom`, une fois. */
#ifndef _WIN32
#define SERMO_RENDUS_CLIENT_TROUVER(f, nom) \
    do { \
        static int vu_ = 0; \
        if (!vu_) { \
            void *m_ = sermo_rendus_client_module(); \
            vu_ = 1; \
            if (m_) *(void **) (&f) = dlsym(m_, nom); \
        } \
    } while (0)
#else
#define SERMO_RENDUS_CLIENT_TROUVER(f, nom) do { } while (0)
#endif

static inline int sermo_rendus_client_possible(const char *nom)
{
    int (*f)(void) = NULL;
    void *m = sermo_rendus_client_module();

    (void) nom;
#ifndef _WIN32
    if (m) *(void **) (&f) = dlsym(m, nom);
#else
    (void) m;
#endif
    return f ? f() : 0;
}

static inline int sermo_metron_image_jauge_possible(void)  { return sermo_rendus_client_possible("sermo_metron_image_jauge_possible"); }
static inline int sermo_metron_image_courbe_possible(void) { return sermo_rendus_client_possible("sermo_metron_image_courbe_possible"); }
static inline int sermo_metron_image_anneau_possible(void) { return sermo_rendus_client_possible("sermo_metron_image_anneau_possible"); }
static inline int sermo_metron_image_forme_possible(void)  { return sermo_rendus_client_possible("sermo_metron_image_forme_possible"); }

static inline void sermo_metron_image_liberer(void *p)
{
    static void (*f)(void *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_liberer");
    if (f && p) f(p);
}

static inline void sermo_metron_image_format_argb(int oui)
{
    static void (*f)(int) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_format_argb");
    if (f) f(oui);
}

static inline double sermo_metron_image_seuil_lire(const char *nom, const char *texte)
{
    static double (*f)(const char *, const char *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_seuil_lire");
    return f ? f(nom, texte) : NAN;
}

static inline unsigned char *sermo_metron_image_jauge(int largeur, int hauteur,
    double valeur, double minimum, double maximum, double seuil_bas, double seuil_haut,
    const double fond[3], const double encre[3])
{
    static unsigned char *(*f)(int, int, double, double, double, double, double,
                               const double *, const double *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_jauge");
    return f ? f(largeur, hauteur, valeur, minimum, maximum, seuil_bas, seuil_haut, fond, encre) : NULL;
}

static inline void *sermo_metron_image_courbe_nouvelle(const char *trend_points)
{
    static void *(*f)(const char *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_courbe_nouvelle");
    return f ? f(trend_points) : NULL;
}

static inline void sermo_metron_image_courbe_ajouter(void *courbe, double valeur)
{
    static void (*f)(void *, double) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_courbe_ajouter");
    if (f && courbe) f(courbe, valeur);
}

static inline void sermo_metron_image_courbe_detruire(void *courbe)
{
    static void (*f)(void *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_courbe_detruire");
    if (f && courbe) f(courbe);
}

static inline unsigned char *sermo_metron_image_courbe(int largeur, int hauteur,
    const void *courbe, double minimum, double maximum, double seuil_bas, double seuil_haut,
    const double fond[3], const double encre[3])
{
    static unsigned char *(*f)(int, int, const void *, double, double, double, double,
                               const double *, const double *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_courbe");
    return f ? f(largeur, hauteur, courbe, minimum, maximum, seuil_bas, seuil_haut, fond, encre) : NULL;
}

static inline unsigned char *sermo_metron_image_anneau(int largeur, int hauteur,
    const double *parts, unsigned n, const double fond[3], const double encre[3])
{
    static unsigned char *(*f)(int, int, const double *, unsigned, const double *, const double *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_anneau");
    return f ? f(largeur, hauteur, parts, n, fond, encre) : NULL;
}

static inline void *sermo_metron_image_forme_nouvelle(const char *shape_echoes)
{
    static void *(*f)(const char *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_forme_nouvelle");
    return f ? f(shape_echoes) : NULL;
}

static inline unsigned char *sermo_metron_image_forme(int largeur, int hauteur, void *memoire,
    const double *valeurs, const double *minimums, const double *maximums, unsigned n,
    const double fond[3], const double encre[3])
{
    static unsigned char *(*f)(int, int, void *, const double *, const double *, const double *,
                               unsigned, const double *, const double *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_forme");
    return f ? f(largeur, hauteur, memoire, valeurs, minimums, maximums, n, fond, encre) : NULL;
}

static inline void sermo_metron_image_place(const char *rendu, int *largeur, int *hauteur)
{
    static void (*f)(const char *, int *, int *) = NULL;

    SERMO_RENDUS_CLIENT_TROUVER(f, "sermo_metron_image_place");
    if (f) f(rendu, largeur, hauteur);
}

#endif /* SERMO_RENDUS_CLIENT_H */
