#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-or-later
# icon/engendrer-entete.sh — le logo des ports, en tableau C, pour les binaires.
#
# Les ports fltk1, efl1, sdl3 et lvgl posent leur icône de fenêtre depuis une
# copie du logo portée par le binaire (libsermocore/include/sermo_icone.h), et
# non depuis le thème d'icônes du système : voir l'en-tête engendré.
#
# Entrée : l'icône de 48 pixels d'un port (toutes sont le même fichier).
# Sortie : sur la sortie standard, l'en-tête C. Ne dépend que d'ImageMagick, od
#          et awk ; la sortie est la même à chaque passe.
# Usage  : icon/engendrer-entete.sh > libsermocore/include/sermo_icone.h
set -eu
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
SOURCE="$RACINE/sermo-backend-qt6/data/icons/hicolor/48x48/apps/qt6sermo.png"
[ -s "$SOURCE" ] || { echo "icône source absente : $SOURCE" >&2; exit 2; }
T=$(mktemp); trap 'rm -f "$T"' EXIT
convert "$SOURCE" -depth 8 rgba:"$T"
[ "$(wc -c < "$T")" -eq 9216 ] || { echo "l'icône source ne fait pas 48 × 48 pixels" >&2; exit 2; }
cat <<'TETE'
/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_icone.h — le logo des ports, 48 × 48, porté par le binaire.
 *
 * ENGENDRÉ par icon/engendrer-entete.sh depuis l'icône de 48 pixels des ports
 * (icon/engendrer-icones.py). Ne pas retoucher à la main : le régénérer.
 *
 * POURQUOI. Les ports fltk1, efl1 et sdl3 cherchaient leur icône de fenêtre
 * dans le thème d'icônes du système, sous le nom du port puis sous son ancien
 * nom (« sdl3dialog »…). Lancé sans être installé, ou sur un poste gardant de
 * vieilles icônes de ce nom, le port montrait un autre pictogramme que le logo
 * — vu le 2026-12-27 sur l'écran du mainteneur, à côté de gtk3 et gtk4. Et
 * lvgl ne posait aucune icône. Le logo est maintenant dans le binaire, comme
 * qt6 le fait par son fichier de ressources : il est le même partout, installé
 * ou non. tests/garde_icone_fenetre.sh le vérifie.
 *
 * Quatre octets par pixel, rouge, vert, bleu, alpha (non prémultiplié), ligne
 * par ligne depuis le haut. À inclure dans UNE seule unité par port.
 */
#ifndef SERMO_ICONE_H
#define SERMO_ICONE_H

#define SERMO_ICONE_COTE 48

static const unsigned char SERMO_ICONE_RVBA[SERMO_ICONE_COTE * SERMO_ICONE_COTE * 4] = {
TETE
od -An -v -tu1 "$T" | awk '{ for (i = 1; i <= NF; i++) { printf "%s%s,", (n % 24 ? "" : "\t"), $i; n++; if (n % 24 == 0) printf "\n" } } END { if (n % 24) printf "\n" }'
cat <<'PIED'
};

#endif /* SERMO_ICONE_H */
PIED
