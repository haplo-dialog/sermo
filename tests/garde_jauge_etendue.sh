#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_jauge_etendue.sh — haplo-dialog — 2026
#
# L'arc d'une jauge render="gauge" suit l'étendue écrite dans le XML, même
# quand elle commence sous zéro.
#
# POURQUOI
#
# GtkLevelBar refuse une borne négative et garde alors la sienne. gtk3 et gtk4
# lisaient les bornes sur le widget : de -20 à 20, l'étendue devenait 0 à 20 et
# l'arc restait à zéro, alors que la valeur rendue était juste et que les autres
# ports dessinaient bien (vu à la relecture du 2026-12-28). Aucun contrôle ne
# sortait de 0 à 100. Les bornes du XML sont maintenant gardées à côté du
# widget (sermo_metron_bornes_poser).
#
# CE QUI EST MESURÉ
#
# Trois images de la même jauge, le texte du centre masqué :
#   A  de -20 à 20, valeur 0     → arc à mi-course
#   B  de   0 à 40, valeur 20    → arc à mi-course : A et B doivent être pareilles
#   C  de   0 à 40, valeur 10    → arc au quart   : témoin, C doit différer de B
# Sans la bibliothèque de rendu, rien n'est mesuré : code 2 (« à moitié »).
#
# Usage : garde_jauge_etendue.sh <binaire>
# Codes : 0 conforme · 1 écart · 2 outil ou bibliothèque absents, rien mesuré.
set -u
BIN="${1:?usage: garde_jauge_etendue.sh <binaire>}"
[[ -x "$BIN" ]] || { echo "binaire absent : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")   # le dialogue est lancé depuis un dossier temporaire
ECART="$(dirname -- "$0")/outils/ecart-pixels.sh"
for t in xvfb-run convert identify; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
[[ -x "$ECART" ]] || { echo "outil manquant : $ECART" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
case "$(basename -- "$BIN")" in gtk4*) export GSK_RENDERER=cairo GTK_A11Y=none ;; esac
ENVI=("LD_LIBRARY_PATH=$(dirname -- "$BIN")${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" SERMO_DARK=0)
case "$(basename -- "$BIN")" in
    efl1sermo) ENVI+=(ELM_ENGINE=buffer) ;;
    sdl3sermo) ENVI+=(SDL_VIDEODRIVER=offscreen) ;;
esac

image() {    # image <min> <max> <valeur> <attribut ou rien> <fichier.png>
    GARDE_E=$(printf '<window default-width="300"><vbox><levelbar range-min="%s" range-max="%s"%s><variable>J</variable><default>%s</default></levelbar><button ok></button></vbox></window>' \
        "$1" "$2" "${4:+ $4}" "$3")
    export GARDE_E
    ( cd "$T" && env "${ENVI[@]}" xvfb-run -a timeout 30 "$BIN" --program=GARDE_E --render-png="$5" ) >/dev/null 2>&1
    [ -s "$5" ]
}
masque() {   # masque <entrée> <sortie> : cache le tiers central, où est écrit le nombre
    local l h
    l=$(identify -format '%w' "$1") h=$(identify -format '%h' "$1")
    convert "$1" -fill '#808080' -draw "rectangle $((l*30/100)),$((h*22/100)) $((l*70/100)),$((h*62/100))" "$2"
}

image -20 20 0  'render="gauge"' "$T/a.png" || { echo "ECHEC : pas d'image (-20 à 20)"; exit 1; }
image 0   40 20 'render="gauge"' "$T/b.png" || { echo "ECHEC : pas d'image (0 à 40, valeur 20)"; exit 1; }
image 0   40 10 'render="gauge"' "$T/c.png" || { echo "ECHEC : pas d'image (0 à 40, valeur 10)"; exit 1; }
image 0   40 20 ''               "$T/barre.png" || { echo "ECHEC : pas d'image de la barre"; exit 1; }

# La bibliothèque dessine-t-elle ? Sinon la jauge est la barre ordinaire.
d=$("$ECART" "$T/b.png" "$T/barre.png")
if [ "$d" = 0 ]; then
    echo "À MOITIÉ : bibliothèque de rendu absente — l'étendue de l'arc n'est PAS mesurée"
    exit 2
fi

for f in a b c; do masque "$T/$f.png" "$T/$f-m.png"; done
ab=$("$ECART" "$T/a-m.png" "$T/b-m.png")
bc=$("$ECART" "$T/b-m.png" "$T/c-m.png")
E=0
case "$bc" in x|0) echo "ECHEC : témoin raté — un quart et une moitié de course donnent la même image (écart : $bc)"; E=1 ;; esac
case "$ab" in
    0) ;;
    *) echo "ECHEC : de -20 à 20, valeur 0, l'arc n'est pas à mi-course (écart avec 0 à 40, valeur 20 : $ab pixel(s))"; E=1 ;;
esac
[ "$E" -eq 0 ] || exit 1
echo "OK : de -20 à 20, l'arc est à mi-course comme de 0 à 40 (écart 0) ; témoin vu (quart contre moitié : $bc pixels)"
