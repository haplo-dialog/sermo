#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_anneau_metron.sh — haplo-dialog — 2026
#
# <hbox render="ring"> ou <vbox render="ring"> autour de plusieurs <levelbar> :
# les jauges sont dessinées en UN anneau, une part par jauge, quand la
# bibliothèque libmetron-rendu est là ; sinon elles restent des barres.
#
# Ce que la garde exige :
# 1. Les VALEURS sont les mêmes dans les trois cas : avec la bibliothèque, sans
#    elle (SERMO_NO_METRON=1), et sans l'attribut.
# 2. Sans la bibliothèque, l'image est celle des barres, au pixel près.
# 3. Avec la bibliothèque, l'image n'est pas celle des barres, et elle change
#    quand une part change.
# 4. Un anneau qui mentirait n'est pas dessiné : une étendue qui ne part pas de
#    zéro, ou un contenu qui n'est pas une jauge, et l'on retrouve les barres.
#
# TÉMOIN de la partie 3 : la bibliothèque est réellement chargeable. Absente,
# la garde le DIT et ne rend pas 0.
# Usage : garde_anneau_metron.sh <gtk3sermo|gtk4sermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou bibliothèque manquant (mesuré à moitié)
set -u
BIN="${1:?usage: garde_anneau_metron.sh /chemin/vers/binaire}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in xvfb-run convert identify; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
ECART="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/outils/ecart-pixels.sh"
[[ -x "$ECART" ]] || { echo "outil manquant : $ECART" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0
case "$(basename -- "$BIN")" in gtk4*) export GSK_RENDERER=cairo GTK_A11Y=none ;; esac
# Hors gtk3 et gtk4, le dessin vient du module « libsermo-rendus.so.1 »,
# construit à côté du binaire et demandé au chargeur du système par son nom :
# on lui montre ce dossier. (gtk3 et gtk4 dessinent eux-mêmes ; sans effet.)
MODULE="LD_LIBRARY_PATH=$(dirname -- "$BIN")${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
ENV_IMAGE=("$MODULE"); ENV_FENETRE=("$MODULE")
# efl1 : l'image de contrôle demande le moteur « buffer » ; une vraie fenêtre
# sous Xvfb demande le moteur logiciel (sans lui, Elementary essaie parfois
# OpenGL et n'ouvre rien — mesuré le 2026-10-12).
case "$(basename -- "$BIN")" in
    efl1sermo) ENV_IMAGE+=(ELM_ENGINE=buffer); ENV_FENETRE+=(ELM_ENGINE=software_x11) ;;
    sdl3sermo) ENV_IMAGE+=(SDL_VIDEODRIVER=offscreen) ;;   # image de contrôle sans fenêtre
esac

jauges() {   # jauges <a> <b> <c> [attributs de la première]
    printf '<levelbar range-max="100"%s><variable>A</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>B</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>C</variable><default>%s</default></levelbar>' \
        "${4:+ $4}" "$1" "$2" "$3"
}
xml() {      # xml <attribut de la boîte ou rien> <contenu> <fin>
    printf '<window default-width="320"><vbox><hbox%s>%s</hbox>%s</vbox></window>' "${1:+ $1}" "$2" "$3"
}
TIMER='<timer visible="false"><variable>T</variable><action>exit:fin</action></timer>'
valeurs() {  # valeurs <attribut ou rien> [VAR=val…] : A, B, C sur une ligne
    local attribut="$1"; shift
    GARDE_A=$(xml "$attribut" "$(jauges 30 50 20)" "$TIMER"); export GARDE_A
    ( cd "$T" && env "${ENV_FENETRE[@]}" "$@" xvfb-run -a timeout 25 "$BIN" --program=GARDE_A 2>/dev/null ) | grep -E '^[ABC]=' | LC_ALL=C sort | tr '\n' ' '
}
image() {    # image <fichier.png> <attribut ou rien> <contenu> [VAR=val…]
    local f="$1" attribut="$2" contenu="$3"; shift 3
    GARDE_A=$(xml "$attribut" "$contenu" '<button ok></button>'); export GARDE_A
    ( cd "$T" && env "${ENV_IMAGE[@]}" "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_A --render-png="$f" ) >/dev/null 2>&1
    [ -s "$f" ]
}
ecart() {    # ecart <a.png> <b.png> : pixels qui diffèrent (« x » si la comparaison échoue, tailles différentes comprises)
    "$ECART" "$1" "$2"
}
ANNEAU='render="ring"'

# --- 1. Les valeurs ne dépendent pas du dessin ------------------------------
sans_attribut=$(valeurs '' SERMO_TEMOIN=1)
[ "$sans_attribut" = 'A="30" B="50" C="20" ' ] || { echo "ECHEC DU TEMOIN : les jauges ordinaires rendent [$sans_attribut]"; exit 1; }
avec=$(valeurs "$ANNEAU" SERMO_TEMOIN=1); sans_lib=$(valeurs "$ANNEAU" SERMO_NO_METRON=1)
[ "$avec" = "$sans_attribut" ] && [ "$sans_lib" = "$sans_attribut" ] \
    || { echo "ECHEC : les valeurs dépendent du dessin — avec render=\"ring\" [$avec], sans la bibliothèque [$sans_lib], sans l'attribut [$sans_attribut]"; E=1; }

# --- 2. Sans la bibliothèque : les barres, au pixel près --------------------
image "$T/barres.png" '' "$(jauges 30 50 20)" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image des barres"; exit 1; }
image "$T/repli.png" "$ANNEAU" "$(jauges 30 50 20)" SERMO_NO_METRON=1 || { echo "ECHEC : pas d'image avec render=\"ring\" et SERMO_NO_METRON=1"; exit 1; }
n=$(ecart "$T/barres.png" "$T/repli.png")
[ "$n" = 0 ] || { echo "ECHEC : sans la bibliothèque, render=\"ring\" ne rend pas les barres ($n pixels diffèrent)"; E=1; }

# --- 3. Avec la bibliothèque : un anneau, et il suit ses parts ---------------
# Témoin : la bibliothèque de rendu est-elle là, avec ce symbole ? Celle que le
# port a construite à côté de lui est lue dans sa table de symboles, sans la
# charger : construite sous ASan, elle ne se charge pas dans un programme qui
# ne l'est pas, et le témoin la disait « absente » (vu le 2026-12-28). À
# défaut, celle du dossier privé que le binaire porte (paquet installé). Ce
# sont les deux seuls lieux où sermo la cherche.
metron_la() {
    local f; f="$(dirname -- "$BIN")/libmetron-rendu.so.0"
    [ -e "$f" ] || f=$(strings -a "$BIN" "$(dirname -- "$BIN")"/libsermo-rendus.so.1 2>/dev/null | grep -m1 '/sermo/libmetron-rendu\.so\.0$')
    [ -n "$f" ] && [ -e "$f" ] && nm -D --defined-only "$f" 2>/dev/null | grep -q " $1\$"
}
if ! metron_la metron_anneau_dessiner; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : valeurs identiques et repli sur les barres tiennent ; libmetron-rendu.so.0 absente de ce poste — l'anneau n'est PAS mesuré"
    exit 2
fi
# Seuils en pixels réellement comptés (tests/outils/ecart-pixels.sh), recalés le
# 2026-12-26 à moins de la moitié du plus petit compte mesuré sur gtk3 et gtk4.
SEUIL=1000   # un anneau et sa légende couvrent des milliers de pixels
image "$T/anneau.png"  "$ANNEAU" "$(jauges 30 50 20)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de l'anneau"; exit 1; }
image "$T/anneau2.png" "$ANNEAU" "$(jauges 60 20 20)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image du second anneau"; exit 1; }
# Les tailles peuvent différer (l'anneau demande plus de place que trois barres) : c'est déjà une différence.
a=$(ecart "$T/barres.png" "$T/anneau.png")
{ [ "$a" = x ] || [ "$a" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : avec la bibliothèque, render=\"ring\" rend la même image que les barres ($a pixels diffèrent, seuil $SEUIL)"; E=1; }
m=$(ecart "$T/anneau.png" "$T/anneau2.png")
{ [ "$m" != x ] && [ "$m" -ge 1200 ]; } \
    || { echo "ECHEC : l'anneau ne suit pas ses parts : de 30/50/20 à 60/20/20, $m pixels changent (seuil 1200 ; mesuré : 2774 sur gtk3, 2617 sur gtk4)"; E=1; }

# --- 4. Un anneau qui mentirait n'est pas dessiné ---------------------------
image "$T/barres-min.png" ''        "$(jauges 30 50 20 'range-min="10"')" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image des barres à étendue décalée"; exit 1; }
image "$T/refus-min.png" "$ANNEAU"  "$(jauges 30 50 20 'range-min="10"')" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image du refus (étendue)"; exit 1; }
r=$(ecart "$T/barres-min.png" "$T/refus-min.png")
[ "$r" = 0 ] || { echo "ECHEC : une jauge dont l'étendue part de 10 est quand même mise en anneau ($r pixels d'écart avec les barres)"; E=1; }
MELANGE="$(jauges 30 50 20)<checkbox><label>x</label><variable>K</variable></checkbox>"
image "$T/barres-mel.png" ''       "$MELANGE" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image du contenu mêlé"; exit 1; }
image "$T/refus-mel.png" "$ANNEAU" "$MELANGE" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image du refus (contenu mêlé)"; exit 1; }
r=$(ecart "$T/barres-mel.png" "$T/refus-mel.png")
[ "$r" = 0 ] || { echo "ECHEC : une boîte qui contient autre chose que des jauges est quand même mise en anneau ($r pixels d'écart)"; E=1; }
# --- 5. Dans un cadre, à côté d'un autre : l'anneau garde sa place ----------
# Vu le 2026-12-27 sur fltk1 : la boîte annonçait à son cadre la hauteur de ses
# barres, pas celle de l'anneau ; écrasé, l'anneau n'était plus dessiné et les
# barres revenaient. Les contrôles précédents posent la boîte seule dans la fenêtre.
cadre() {    # cadre <fichier.png> [VAR=val…] : l'anneau dans un cadre, lui-même dans une rangée
    local f="$1"; shift
    GARDE_A='<window><vbox><hbox><frame label="anneau"><hbox render="ring">'"$QUATRE"'</hbox></frame><frame label="voisin"><text><label>voisin</label></text></frame></hbox><button ok></button></vbox></window>'; export GARDE_A
    ( cd "$T" && env "${ENV_IMAGE[@]}" "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_A --render-png="$f" ) >/dev/null 2>&1
    [ -s "$f" ]
}
QUATRE='<levelbar range-max="100"><variable>A</variable><default>30</default></levelbar><levelbar range-max="100"><variable>B</variable><default>80</default></levelbar><levelbar range-max="100"><variable>C</variable><default>55</default></levelbar><levelbar range-max="100"><variable>D</variable><default>40</default></levelbar>'
cadre "$T/cadre-barres.png" SERMO_NO_METRON=1 || { echo "ECHEC DU TEMOIN : pas d'image du cadre sans la bibliothèque"; exit 1; }
cadre "$T/cadre-anneau.png" SERMO_TEMOIN=1    || { echo "ECHEC : pas d'image de l'anneau dans un cadre"; exit 1; }
k=$(ecart "$T/cadre-barres.png" "$T/cadre-anneau.png")
{ [ "$k" = x ] || [ "$k" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : dans un cadre, render=\"ring\" rend la même image que les barres ($k pixels diffèrent, seuil $SEUIL) — l'anneau n'est pas dessiné"; E=1; }
[ "$E" -eq 0 ] || exit 1
echo "OK : dans un cadre aussi (écart avec les barres : $k) ; valeurs identiques dans les trois cas ; sans la bibliothèque, les barres au pixel près ; avec elle, un anneau (écart avec les barres : $a) qui suit ses parts ($m pixels) ; étendue décalée et contenu mêlé : les barres"
