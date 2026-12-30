#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/outils/ecart-pixels.sh — haplo-dialog — 2026
#
# Compte les pixels qui diffèrent entre deux images, pour les gardes d'image.
#
# POURQUOI
#
# Les gardes employaient « compare -metric AE -fuzz 10% ». Avec ImageMagick 6 et
# les premières 7, AE rend le NOMBRE de pixels différents. Avec ImageMagick
# 7.1.2 il rend une somme pondérée : mesuré le 2026-12-26 sur 7.1.2-36, 24,6
# pour 495 pixels réellement différents, 1 385 pour 6 208. Les verdicts tenaient
# (0 voulait toujours dire « identiques »), mais les messages disaient « pixels »
# à tort, et un seuil réglé sur une version ne valait plus sur l'autre.
#
# Ce script compte lui-même, pareil partout : image des différences, passée en
# gris, seuil, nombre de pixels allumés. Deux images de tailles différentes ne
# se comparent pas : c'est « x ».
#
# Usage  : ecart-pixels.sh <a.png> <b.png> [seuil]     (seuil par défaut : 10%)
# Sortie : un entier, ou « x » si la comparaison est impossible (fichier
#          absent, tailles différentes, outil en échec). Code toujours 0 : c'est
#          à la garde de décider ce que « x » veut dire pour elle.
set -u
a="${1:-}"; b="${2:-}"; seuil="${3:-10%}"
[ -s "$a" ] && [ -s "$b" ] || { echo x; exit 0; }
ta=$(identify -format '%wx%h' "$a" 2>/dev/null) || { echo x; exit 0; }
tb=$(identify -format '%wx%h' "$b" 2>/dev/null) || { echo x; exit 0; }
[ -n "$ta" ] && [ "$ta" = "$tb" ] || { echo x; exit 0; }
n=$(convert "$a" -alpha off \( "$b" -alpha off \) -compose difference -composite \
        -colorspace gray -threshold "$seuil" -format '%[fx:mean*w*h]' info: 2>/dev/null)
n=$(LC_ALL=C printf '%.0f' "$n" 2>/dev/null)
case "$n" in ''|*[!0-9]*) echo x ;; *) echo "$n" ;; esac
