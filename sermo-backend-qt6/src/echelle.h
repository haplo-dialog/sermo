/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 */
/*
 * echelle.h — l'axe entier d'un QSlider et la valeur réelle d'une échelle
 * sermo — haplo-dialog <devel@haplo-dialog.fr>
 * Licence : GPL-2.0-or-later
 *
 * QSlider ne connaît que des entiers de 32 bits. <hscale> et <vscale>
 * travaillaient donc sur un axe mis à l'échelle de 10^digits, et la valeur se
 * retrouvait en divisant. Dès que l'étendue dépassait ce que tient un entier
 * (range-max="1e12", "1e70"…), l'axe débordait et la valeur rendue était
 * fausse : -2147483648 pour 250 milliards (mesuré le 2026-12-28).
 *
 * Deux régimes, choisis à la création :
 *   - l'axe tient dans un entier : rien ne change, la valeur est la position
 *     divisée par 10^digits ;
 *   - sinon l'axe est RAMENÉ à 0..SERMO_ECHELLE_PAS, et la valeur réelle est
 *     gardée à part, en double : c'est elle qui est rendue. Quand
 *     l'utilisateur déplace le curseur, elle est recalculée depuis la
 *     position (au millionième de l'étendue près).
 */
#ifndef SERMO_QT6_ECHELLE_H
#define SERMO_QT6_ECHELLE_H

#include <cmath>
#include <QtCore/QByteArray>
#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/Qt>
#include <QtWidgets/QSlider>

#define SERMO_ECHELLE_PAS     1000000    /* positions de l'axe ramené */
#define SERMO_ECHELLE_AXE_MAX 1.0e9      /* au-delà, l'axe ne tient plus dans un entier */

static inline double echelle_facteur(const QSlider *sl)
{
    const int digits = sl->property("sermoDigits").toInt();
    double f = 1.0;
    for (int i = 0; i < digits; ++i) f *= 10.0;
    return f;
}

static inline bool echelle_ramenee(const QSlider *sl)
{
    return sl->property("sermoRamenee").toBool();
}

/* La valeur réelle de l'échelle. */
static inline double echelle_valeur(const QSlider *sl)
{
    if (echelle_ramenee(sl)) return sl->property("sermoValeur").toDouble();
    return sl->value() / echelle_facteur(sl);
}

/* Pose une valeur (bornée à l'étendue, comme l'étalon) et place le curseur. */
static inline void echelle_poser(QSlider *sl, double v)
{
    if (!echelle_ramenee(sl)) {
        /* nearbyint, pas « +0.5 » : printf arrondit au PAIR le plus proche,
         * donc « %.0f » de 2.5 rend 2 — c'est ce que fait l'étalon. */
        sl->setValue((int) nearbyint(v * echelle_facteur(sl)));
        return;
    }
    const double mn = sl->property("sermoMin").toDouble();
    const double mx = sl->property("sermoMax").toDouble();
    if (!(v >= mn)) v = mn;              /* aussi pour « pas un nombre » */
    if (v > mx) v = mx;
    const double etendue = mx - mn;
    double part = (etendue > 0 && std::isfinite(etendue)) ? (v - mn) / etendue : 0.0;
    if (!(part >= 0.0)) part = 0.0;
    if (part > 1.0) part = 1.0;
    sl->setProperty("sermoValeur", v);
    sl->setProperty("sermoPose", true);  /* ce déplacement-ci n'est pas un geste */
    sl->setValue((int) nearbyint(part * SERMO_ECHELLE_PAS));
    sl->setProperty("sermoPose", false);
}

/* La plus petite valeur de l'échelle (action « clear »). */
static inline void echelle_vider(QSlider *sl)
{
    if (echelle_ramenee(sl)) echelle_poser(sl, sl->property("sermoMin").toDouble());
    else                     sl->setValue(sl->minimum());
}

/* « %.Nf » avec N = digits, règle de l'étalon. QString::number ne suit pas la
 * locale : le séparateur reste le point, partout. */
static inline gchar *echelle_texte(const QSlider *sl)
{
    QByteArray t = QString::number(echelle_valeur(sl), 'f', sl->property("sermoDigits").toInt()).toUtf8();
    return g_strdup(t.constData());
}

static inline QSlider *echelle_creer(Qt::Orientation sens, double vmin, double vmax,
                                     double vstep, double vval, int digits)
{
    if (digits < 0) digits = 0;
    if (digits > 6) digits = 6;          /* au-delà, l'axe entier déborderait */
    double facteur = 1.0;
    for (int i = 0; i < digits; ++i) facteur *= 10.0;

    QSlider *sl = new QSlider(sens);
    sl->setProperty("sermoDigits", digits);
    const bool tient = std::fabs(vmin * facteur) <= SERMO_ECHELLE_AXE_MAX
                    && std::fabs(vmax * facteur) <= SERMO_ECHELLE_AXE_MAX;
    sl->setProperty("sermoRamenee", !tient);
    if (tient) {
        const int pas = (int)((vstep > 0 ? vstep : 1) * facteur);
        sl->setMinimum((int)(vmin * facteur));
        sl->setMaximum((int)(vmax * facteur));
        sl->setSingleStep(pas > 0 ? pas : 1);
    } else {
        sl->setProperty("sermoMin", vmin);
        sl->setProperty("sermoMax", vmax);
        sl->setMinimum(0);
        sl->setMaximum(SERMO_ECHELLE_PAS);
        const double etendue = vmax - vmin;
        const double pas = (etendue > 0 && std::isfinite(etendue) && vstep > 0)
                         ? vstep / etendue * SERMO_ECHELLE_PAS : 1.0;
        sl->setSingleStep(pas >= 1.0 && pas <= SERMO_ECHELLE_PAS ? (int) pas : 1);
        /* Un geste de l'utilisateur : la valeur réelle suit la position. */
        QObject::connect(sl, &QSlider::valueChanged, sl, [sl](int position) {
            if (sl->property("sermoPose").toBool()) return;
            const double mn = sl->property("sermoMin").toDouble();
            const double mx = sl->property("sermoMax").toDouble();
            sl->setProperty("sermoValeur", mn + (mx - mn) * (position / (double) SERMO_ECHELLE_PAS));
        });
    }
    echelle_poser(sl, vval);
    return sl;
}

#endif /* SERMO_QT6_ECHELLE_H */
