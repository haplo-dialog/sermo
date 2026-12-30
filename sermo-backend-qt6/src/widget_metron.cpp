/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_metron.cpp — les rendus render="gauge", "trend", "ring" et "shape" (qt6).
 * Voir widget_metron.h.
 */
#include "qt6-compat.h"
#include "gtk3d.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "tag_attributes.h"
#include "widget_metron.h"
#include "sermo_rendus_client.h"   /* le dessin commun, pris dans le module à la demande */

#include <QtGui/QPainter>
#include <QtGui/QPalette>
#include <QtCore/QVariant>
#include <QtCore/QMetaObject>
#include <cmath>

/* Fond et encre de la palette du widget, de 0 à 1. */
static void couleurs(const QWidget *w, double fond[3], double encre[3])
{
    const QColor f = w->palette().color(QPalette::Window);
    const QColor e = w->palette().color(QPalette::WindowText);
    fond[0] = f.redF();  fond[1] = f.greenF();  fond[2] = f.blueF();
    encre[0] = e.redF(); encre[1] = e.greenF(); encre[2] = e.blueF();
}

/* Une copie Qt du tampon rouge-vert-bleu, qui est libéré ici. */
static QImage image_prendre(unsigned char *tampon, int largeur, int hauteur)
{
    if (!tampon)
        return QImage();
    QImage copie = QImage(tampon, largeur, hauteur, largeur * 3, QImage::Format_RGB888).copy();
    sermo_metron_image_liberer(tampon);
    return copie;
}

/* ─── La jauge : arc ou courbe ─────────────────────────────────────────────── */

SermoNiveau::~SermoNiveau()
{
    sermo_metron_image_courbe_detruire(courbe_);
}

void SermoNiveau::rendu_lire(tag_attr *attr)
{
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;
    int largeur = 0, hauteur = 0;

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
    sermo_metron_image_place(v, &largeur, &hauteur);
    if (largeur > 0 && hauteur > 0)
        setMinimumSize(largeur, hauteur);
}

void SermoNiveau::point()
{
    if (courbe_)
        sermo_metron_image_courbe_ajouter(courbe_, valeur());
    if (rendu_ != BARRE)
        update();
}

void SermoNiveau::paintEvent(QPaintEvent *e)
{
    QImage image;

    if (rendu_ != BARRE && width() > 0 && height() > 0) {
        double fond[3], encre[3];

        /* Les couleurs de la FENÊTRE, pas celles de la barre : la feuille de
         * style de la barre ordinaire lui donne un fond sombre quel que soit
         * le thème, et la jauge sortait en noir sur bleu nuit en thème clair
         * (vu le 2026-12-27 sur les images du site). */
        couleurs(parentWidget() ? parentWidget() : this, fond, encre);
        if (rendu_ == ARC)
            image = image_prendre(sermo_metron_image_jauge(width(), height(), valeur(),
                        minimum_(), maximum_(), bas_, haut_, fond, encre), width(), height());
        else
            image = image_prendre(sermo_metron_image_courbe(width(), height(), courbe_,
                        minimum_(), maximum_(), bas_, haut_, fond, encre), width(), height());
    }
    if (image.isNull()) {            /* rendu impossible : la barre ordinaire */
        QProgressBar::paintEvent(e);
        return;
    }
    QPainter(this).drawImage(0, 0, image);
}

/* ─── La boîte : anneau ou forme libre ─────────────────────────────────────── */

#define SERMO_BOITE_JAUGES_MAX 12

SermoBoiteMetron::SermoBoiteMetron(Rendu r, const char *echos) : QWidget(), rendu_(r)
{
    if (r == FORME)
        memoire_ = sermo_metron_image_forme_nouvelle(echos);
}

SermoBoiteMetron::~SermoBoiteMetron()
{
    sermo_metron_image_liberer(memoire_);
}

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas porter ce rendu : autre chose qu'une <levelbar>, trop de
 * jauges ; pour l'anneau, une étendue qui ne part pas de zéro ; pour la forme,
 * moins de trois jauges ou des bornes qui ne font pas une étendue. */
int SermoBoiteMetron::jauges(SermoNiveau **j, int max) const
{
    int n = 0;

    for (QObject *enfant : children()) {
        if (!enfant->isWidgetType())
            continue;                /* la disposition, pas un widget */
        SermoNiveau *niveau = dynamic_cast<SermoNiveau *>(enfant);

        if (!niveau || n == max)
            return 0;
        if (rendu_ == ANNEAU ? niveau->minimum_() != 0.0
                             : !(niveau->maximum_() > niveau->minimum_()))
            return 0;
        j[n++] = niveau;
    }
    if (rendu_ == FORME && n < 3)
        return 0;
    return n;
}

void SermoBoiteMetron::installer()
{
    SermoNiveau *j[SERMO_BOITE_JAUGES_MAX];
    int largeur = 0, hauteur = 0;

    accepte_ = jauges(j, SERMO_BOITE_JAUGES_MAX) > 0;
    if (!accepte_) {
        if (rendu_ == ANNEAU)
            g_warning("render=\"ring\": the box must hold 1 to %d <levelbar> whose range starts at 0, and nothing else; drawing it as usual.",
                      SERMO_BOITE_JAUGES_MAX);
        else
            g_warning("render=\"shape\": the box must hold 3 to %d <levelbar> and nothing else; drawing it as usual.",
                      SERMO_BOITE_JAUGES_MAX);
        return;
    }
    sermo_metron_image_place(rendu_ == ANNEAU ? "ring" : "shape", &largeur, &hauteur);
    if (largeur > 0 && hauteur > 0)
        setMinimumSize(largeur, hauteur);
    actualiser();
}

void SermoBoiteMetron::actualiser()
{
    SermoNiveau *j[SERMO_BOITE_JAUGES_MAX];
    double valeurs[SERMO_BOITE_JAUGES_MAX], mins[SERMO_BOITE_JAUGES_MAX], maxs[SERMO_BOITE_JAUGES_MAX];
    double fond[3], encre[3];
    int    n, largeur = width(), hauteur = height();

    if (!accepte_)
        return;
    /* Avant la première mise en place, la boîte n'a que sa place demandée. */
    if (largeur < minimumWidth())  largeur = minimumWidth();
    if (hauteur < minimumHeight()) hauteur = minimumHeight();
    n = jauges(j, SERMO_BOITE_JAUGES_MAX);
    for (int i = 0; i < n; i++) {
        valeurs[i] = j[i]->valeur();
        mins[i]    = j[i]->minimum_();
        maxs[i]    = j[i]->maximum_();
    }
    couleurs(this, fond, encre);
    if (!n)
        image_ = QImage();
    else if (rendu_ == ANNEAU)
        image_ = image_prendre(sermo_metron_image_anneau(largeur, hauteur, valeurs,
                     (unsigned) n, fond, encre), largeur, hauteur);
    else
        image_ = image_prendre(sermo_metron_image_forme(largeur, hauteur, memoire_, valeurs,
                     mins, maxs, (unsigned) n, fond, encre), largeur, hauteur);
    /* Image faite : les jauges se cachent. Pas d'image : elles reviennent. */
    for (int i = 0; i < n; i++)
        j[i]->setVisible(image_.isNull());
    update();
}

void SermoBoiteMetron::demander()
{
    if (attente_)
        return;
    attente_ = true;
    QMetaObject::invokeMethod(this, [this]() {
        attente_ = false;
        actualiser();
    }, Qt::QueuedConnection);
}

void SermoBoiteMetron::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
    if (accepte_ && (image_.isNull() || image_.size() != size()))
        actualiser();
}

void SermoBoiteMetron::paintEvent(QPaintEvent *e)
{
    if (image_.isNull()) {
        QWidget::paintEvent(e);
        return;
    }
    QPainter(this).drawImage(0, 0, image_);
}

QWidget *sermo_boite_creer(tag_attr *attr)
{
    const char *v = attr ? get_tag_attribute(attr, "render") : NULL;

    if (v && !g_ascii_strcasecmp(v, "ring")) {
        if (sermo_metron_image_anneau_possible())
            return new SermoBoiteMetron(SermoBoiteMetron::ANNEAU, NULL);
        g_warning("render=\"ring\": no rendering library, drawing the ordinary bars.");
    } else if (v && !g_ascii_strcasecmp(v, "shape")) {
        if (sermo_metron_image_forme_possible())
            return new SermoBoiteMetron(SermoBoiteMetron::FORME,
                                        get_tag_attribute(attr, "shape-echoes"));
        g_warning("render=\"shape\": no rendering library, drawing the ordinary bars.");
    }
    return new QWidget();
}

void sermo_boite_installer(QWidget *boite)
{
    SermoBoiteMetron *m = dynamic_cast<SermoBoiteMetron *>(boite);

    if (m)
        m->installer();
}

void sermo_boite_jauge_changee(QWidget *jauge)
{
    SermoBoiteMetron *m = jauge ? dynamic_cast<SermoBoiteMetron *>(jauge->parentWidget()) : nullptr;

    if (m)
        m->demander();
}
