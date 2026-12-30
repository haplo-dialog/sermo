/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.h — les rendus render="gauge", "trend", "ring" et "shape" (qt6).
 *
 * Mêmes attributs et mêmes dessins que sur gtk3, gtk4 et fltk1. Qt ne dessine
 * pas avec Cairo : le dessin est fait dans une image
 * (libsermocore/rendus/sermo_metron_image.c) que ces deux classes affichent à
 * la place de la barre ou de la boîte. Quand l'image ne peut pas être faite —
 * bibliothèque absente, SERMO_NO_METRON=1, port construit sans Cairo ni Pango,
 * contenu refusé — elles se dessinent comme d'habitude. La valeur d'une jauge
 * ne dépend jamais de son dessin.
 */
#ifndef SERMO_QT6_WIDGET_METRON_H
#define SERMO_QT6_WIDGET_METRON_H

#include <QtWidgets/QProgressBar>
#include <QtWidgets/QWidget>
#include <QtGui/QImage>

/* Toute <levelbar> du port : une QProgressBar qui sait, sur demande, se
 * dessiner en arc ou en courbe. Sa valeur et ses bornes restent dans les
 * propriétés sermoValue, sermoMin et sermoMax (widget_levelbar.cpp). */
class SermoNiveau : public QProgressBar {
public:
    enum Rendu { BARRE, ARC, COURBE };
    explicit SermoNiveau(QWidget *parent = nullptr) : QProgressBar(parent) {}
    ~SermoNiveau() override;
    /* Lit render=, threshold-low=, threshold-high=, trend-points=. */
    void rendu_lire(tag_attr *attr);
    /* Un refresh vient de passer : un point de plus sur la courbe. */
    void point();
    double valeur() const  { return property("sermoValue").toDouble(); }
    double minimum_() const { return property("sermoMin").toDouble(); }
    double maximum_() const { return property("sermoMax").toDouble(); }
protected:
    void paintEvent(QPaintEvent *e) override;
private:
    Rendu  rendu_ = BARRE;
    double bas_ = 0, haut_ = 0;      /* seuils ; NAN : aucun (posés par rendu_lire) */
    void  *courbe_ = nullptr;
};

/* La boîte d'un <hbox render="ring|shape"> ou <vbox …> : un QWidget qui sait
 * dessiner ses jauges en un anneau ou en une forme libre. Dans Qt les enfants
 * se dessinent PAR-DESSUS leur parent : quand le dessin est possible, les
 * jauges sont cachées (elles gardent leur valeur) ; quand il ne l'est plus,
 * elles sont remontrées, et l'on voit les barres. */
class SermoBoiteMetron : public QWidget {
public:
    enum Rendu { ANNEAU, FORME };
    SermoBoiteMetron(Rendu r, const char *echos);
    ~SermoBoiteMetron() override;
    /* À appeler quand la boîte a reçu ses enfants. */
    void installer();
    /* Refait l'image d'après les valeurs du moment ; cache ou montre les jauges. */
    void actualiser();
    /* Une jauge vient de changer : l'image sera refaite UNE fois, au retour à la
     * boucle d'événements. Quatre jauges rejouées dans le même tour d'un
     * minuteur font donc un seul relevé — sans cela la mémoire des échos se
     * remplissait d'états intermédiaires (trois jauges à jour, une pas encore)
     * collés à la forme courante, et l'on ne voyait aucun écho (vu à l'œil sur
     * efl1, puis sur qt6, le 2026-12-27). */
    void demander();
protected:
    void paintEvent(QPaintEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;
private:
    Rendu  rendu_;
    void  *memoire_ = nullptr;       /* relevés de la forme libre */
    bool   accepte_ = false;         /* la boîte ne contient que ce qu'il faut */
    bool   attente_ = false;         /* une actualisation est déjà demandée */
    QImage image_;
    int    jauges(SermoNiveau **j, int max) const;
};

/* La boîte à créer pour <hbox> / <vbox> : une SermoBoiteMetron si render= le
 * demande et que le rendu est possible, un QWidget ordinaire sinon. */
QWidget *sermo_boite_creer(tag_attr *attr);
/* Après le rangement des enfants ; sans effet sur un QWidget ordinaire. */
void sermo_boite_installer(QWidget *boite);
/* Une jauge vient de changer : sa boîte, si elle la dessine, refait son image. */
void sermo_boite_jauge_changee(QWidget *jauge);

#endif
