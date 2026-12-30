/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "trend", "ring" et "shape" (fltk1).
 *
 * Mêmes attributs et mêmes dessins que sur gtk3 et gtk4. FLTK ne dessine pas
 * avec Cairo : le dessin est fait dans une image (sermo_metron_image.c) que ces
 * deux classes affichent à la place de la barre ou de la boîte. Quand l'image
 * ne peut pas être faite — bibliothèque absente, SERMO_NO_METRON=1, port
 * construit sans Cairo ni Pango, contenu refusé — elles se dessinent comme
 * d'habitude. La valeur d'une jauge ne dépend jamais de son dessin.
 */
#ifndef SERMO_FLTK_WIDGET_METRON_H
#define SERMO_FLTK_WIDGET_METRON_H

#include <FL/Fl_Progress.H>
/* Même ordre que les autres widgets du port : chaque en-tête attend les précédents. */
#include "gtkdialog.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "tag_attributes.h"

/* Toute <levelbar> du port : une Fl_Progress qui sait, sur demande, se
 * dessiner en arc ou en courbe. */
class SermoNiveau : public Fl_Progress {
public:
    enum Rendu { BARRE, ARC, COURBE };
    SermoNiveau(int X, int Y, int W, int H) : Fl_Progress(X, Y, W, H, nullptr) {}
    ~SermoNiveau() FL_OVERRIDE;
    /* Lit render=, threshold-low=, threshold-high=, trend-points=. Rend la
     * place demandée par le rendu dans *w, *h (inchangés pour la barre). */
    void rendu_lire(tag_attr *attr, int *w, int *h);
    /* Un refresh vient de passer : un point de plus sur la courbe. */
    void point();
protected:
    void draw() FL_OVERRIDE;
private:
    Rendu  rendu_ = BARRE;
    double bas_ = 0, haut_ = 0;      /* seuils ; NAN : aucun (posés par rendu_lire) */
    void  *courbe_ = nullptr;
};

/* La boîte d'un <hbox render="ring|shape"> ou <vbox …> : une SermoFlex qui
 * sait dessiner ses jauges en un anneau ou en une forme libre. */
class SermoFlexMetron : public SermoFlex {
public:
    enum Rendu { ANNEAU, FORME };
    SermoFlexMetron(int X, int Y, int W, int H, int dir, Rendu r, const char *echos);
    ~SermoFlexMetron() FL_OVERRIDE;
    /* À appeler quand la boîte a reçu ses enfants : dit pourquoi le rendu ne
     * se fera pas, ou demande sa place. */
    void installer();
protected:
    void draw() FL_OVERRIDE;
private:
    Rendu rendu_;
    void *memoire_ = nullptr;        /* relevés de la forme libre */
    int   jauges(SermoNiveau **j, int max) const;
    unsigned char *image() const;
};

/* La boîte à créer pour <hbox> / <vbox> : une SermoFlexMetron si render= le
 * demande et que le rendu est possible, une SermoFlex ordinaire sinon. */
SermoFlex *sermo_flex_creer(int X, int Y, int W, int H, int dir, tag_attr *attr);
/* Après l'ajout des enfants ; sans effet sur une SermoFlex ordinaire. */
void sermo_flex_installer(SermoFlex *flex);
/* Une jauge vient de changer. Si sa boîte la dessine en anneau ou en forme,
 * c'est TOUTE la boîte qu'il faut redessiner : redraw() sur un enfant ne
 * demande à FLTK que le rectangle de cet enfant, et le dessin de la boîte
 * n'était alors rafraîchi que dans ce rectangle (vu le 2026-12-26 : une forme
 * coupée net, sa légende restée à l'ancienne valeur). */
void sermo_flex_jauge_changee(Fl_Widget *jauge);

#endif
