/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.cpp — les rendus render="gauge", "trend", "ring" et "shape" (fltk1).
 * Voir widget_metron.h.
 */
#include <cmath>
#include <FL/Fl.H>
#include <FL/fl_draw.H>
#include "widget_metron.h"
#include "sermo_rendus_client.h"   /* le dessin commun, pris dans le module à la demande */

/* Fond et encre du thème FLTK, de 0 à 1. */
static void couleurs(double fond[3], double encre[3])
{
    uchar r, g, b;
    Fl::get_color(FL_BACKGROUND_COLOR, r, g, b);
    fond[0] = r / 255.0; fond[1] = g / 255.0; fond[2] = b / 255.0;
    Fl::get_color(FL_FOREGROUND_COLOR, r, g, b);
    encre[0] = r / 255.0; encre[1] = g / 255.0; encre[2] = b / 255.0;
}

/* ─── La jauge : arc ou courbe ─────────────────────────────────────────────── */

SermoNiveau::~SermoNiveau()
{
    sermo_metron_image_courbe_detruire(courbe_);
}

void SermoNiveau::rendu_lire(tag_attr *attr, int *w, int *h)
{
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;

    bas_ = haut_ = NAN;
    if (!v)
        return;
    if (!g_ascii_strcasecmp(v, "gauge")) {
        if (!sermo_metron_image_jauge_possible()) {
            g_warning("render=\"gauge\": no rendering library, drawing the ordinary bar.");
            return;
        }
        rendu_ = ARC;
    } else if (!g_ascii_strcasecmp(v, "trend")) {
        if (!sermo_metron_image_courbe_possible()) {
            g_warning("render=\"trend\": no rendering library, drawing the ordinary bar.");
            return;
        }
        rendu_ = COURBE;
        courbe_ = sermo_metron_image_courbe_nouvelle(get_tag_attribute(attr, "trend-points"));
    } else {
        return;
    }
    bas_  = sermo_metron_image_seuil_lire("threshold-low", get_tag_attribute(attr, "threshold-low"));
    haut_ = sermo_metron_image_seuil_lire("threshold-high", get_tag_attribute(attr, "threshold-high"));
    sermo_metron_image_place(v, w, h);
}

void SermoNiveau::point()
{
    if (courbe_)
        sermo_metron_image_courbe_ajouter(courbe_, (double) value());
}

void SermoNiveau::draw()
{
    unsigned char *image = NULL;
    double fond[3], encre[3];

    if (rendu_ != BARRE && w() > 0 && h() > 0) {
        couleurs(fond, encre);
        if (rendu_ == ARC)
            image = sermo_metron_image_jauge(w(), h(), (double) value(),
                        (double) minimum(), (double) maximum(), bas_, haut_, fond, encre);
        else
            image = sermo_metron_image_courbe(w(), h(), courbe_,
                        (double) minimum(), (double) maximum(), bas_, haut_, fond, encre);
    }
    if (!image) {                    /* rendu impossible : la barre ordinaire */
        Fl_Progress::draw();
        return;
    }
    fl_draw_image(image, x(), y(), w(), h(), 3);
    sermo_metron_image_liberer(image);
}

/* ─── La boîte : anneau ou forme libre ─────────────────────────────────────── */

#define SERMO_FLEX_JAUGES_MAX 12

SermoFlexMetron::SermoFlexMetron(int X, int Y, int W, int H, int dir, Rendu r, const char *echos)
    : SermoFlex(X, Y, W, H, dir), rendu_(r)
{
    if (r == FORME)
        memoire_ = sermo_metron_image_forme_nouvelle(echos);
}

SermoFlexMetron::~SermoFlexMetron()
{
    sermo_metron_image_liberer(memoire_);
}

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas porter ce rendu : autre chose qu'une <levelbar>, trop de
 * jauges ; pour l'anneau, une étendue qui ne part pas de zéro ; pour la forme,
 * moins de trois jauges ou des bornes qui ne font pas une étendue. */
int SermoFlexMetron::jauges(SermoNiveau **j, int max) const
{
    int n = 0;

    for (int i = 0; i < children(); i++) {
        SermoNiveau *niveau = dynamic_cast<SermoNiveau *>(child(i));

        if (!niveau || n == max)
            return 0;
        if (rendu_ == ANNEAU ? niveau->minimum() != 0.0f
                             : !(niveau->maximum() > niveau->minimum()))
            return 0;
        j[n++] = niveau;
    }
    if (rendu_ == FORME && n < 3)
        return 0;
    return n;
}

unsigned char *SermoFlexMetron::image() const
{
    SermoNiveau *j[SERMO_FLEX_JAUGES_MAX];
    double valeurs[SERMO_FLEX_JAUGES_MAX], mins[SERMO_FLEX_JAUGES_MAX], maxs[SERMO_FLEX_JAUGES_MAX];
    double fond[3], encre[3];
    int    n = jauges(j, SERMO_FLEX_JAUGES_MAX);

    if (!n || w() <= 0 || h() <= 0)
        return NULL;
    for (int i = 0; i < n; i++) {
        valeurs[i] = (double) j[i]->value();
        mins[i]    = (double) j[i]->minimum();
        maxs[i]    = (double) j[i]->maximum();
    }
    couleurs(fond, encre);
    if (rendu_ == ANNEAU)
        return sermo_metron_image_anneau(w(), h(), valeurs, (unsigned) n, fond, encre);
    return sermo_metron_image_forme(w(), h(), memoire_, valeurs, mins, maxs,
                                         (unsigned) n, fond, encre);
}

void SermoFlexMetron::draw()
{
    unsigned char *img = image();

    if (!img) {                      /* rendu impossible : les barres */
        SermoFlex::draw();
        return;
    }
    fl_draw_image(img, x(), y(), w(), h(), 3);
    sermo_metron_image_liberer(img);
    /* Les jauges ne sont pas dessinées : leur demande de dessin est soldée. */
    for (int i = 0; i < children(); i++)
        child(i)->clear_damage();
}

void SermoFlexMetron::installer()
{
    SermoNiveau *j[SERMO_FLEX_JAUGES_MAX];
    int largeur = w(), hauteur = h();

    if (!jauges(j, SERMO_FLEX_JAUGES_MAX)) {
        if (rendu_ == ANNEAU)
            g_warning("render=\"ring\": the box must hold 1 to %d <levelbar> whose range starts at 0, and nothing else; drawing it as usual.",
                      SERMO_FLEX_JAUGES_MAX);
        else
            g_warning("render=\"shape\": the box must hold 3 to %d <levelbar> and nothing else; drawing it as usual.",
                      SERMO_FLEX_JAUGES_MAX);
        return;
    }
    sermo_metron_image_place(rendu_ == ANNEAU ? "ring" : "shape", &largeur, &hauteur);
    natural_w(largeur);
    /* Sans cela un cadre ou une rangée donnait à la boîte la hauteur de ses
     * barres : écrasé, l'anneau n'était plus dessiné (vu le 2026-12-27). */
    natural_h(hauteur);
    size(w() > largeur ? w() : largeur, hauteur);
}

SermoFlex *sermo_flex_creer(int X, int Y, int W, int H, int dir, tag_attr *attr)
{
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;

    if (v && !g_ascii_strcasecmp(v, "ring")) {
        if (sermo_metron_image_anneau_possible())
            return new SermoFlexMetron(X, Y, W, H, dir, SermoFlexMetron::ANNEAU, NULL);
        g_warning("render=\"ring\": no rendering library, drawing the ordinary bars.");
    } else if (v && !g_ascii_strcasecmp(v, "shape")) {
        if (sermo_metron_image_forme_possible())
            return new SermoFlexMetron(X, Y, W, H, dir, SermoFlexMetron::FORME,
                                       get_tag_attribute(attr, "shape-echoes"));
        g_warning("render=\"shape\": no rendering library, drawing the ordinary bars.");
    }
    return new SermoFlex(X, Y, W, H, dir);
}

void sermo_flex_jauge_changee(Fl_Widget *jauge)
{
    if (jauge && dynamic_cast<SermoFlexMetron *>(jauge->parent()))
        jauge->parent()->redraw();
}

void sermo_flex_installer(SermoFlex *flex)
{
    SermoFlexMetron *m = dynamic_cast<SermoFlexMetron *>(flex);

    if (m)
        m->installer();
}
