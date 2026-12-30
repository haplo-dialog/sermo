#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_jauge_metron.sh — haplo-dialog — 2026
#
# <levelbar render="gauge"> : la même jauge, dessinée en arc par la
# bibliothèque libmetron-rendu quand elle est là, en barre ordinaire sinon.
#
# Ce que la garde exige :
# 1. La VALEUR exportée est la même dans les trois cas : avec la bibliothèque,
#    sans elle (SERMO_NO_METRON=1), et sans l'attribut. Le dessin ne décide
#    jamais de la valeur.
# 2. Sans la bibliothèque, l'image est celle de la barre ordinaire, au pixel
#    près : l'attribut ne change rien quand on ne peut pas l'honorer.
# 3. Avec la bibliothèque, l'image n'est PAS celle de la barre, et elle bouge
#    entre deux valeurs (25 et 100 sur 0..100).
#
# 4. threshold-low= et threshold-high= ne changent, eux non plus, que le
#    dessin : même valeur, même repli sur la barre ; avec la bibliothèque, les
#    zones au-delà des seuils se voient, et une valeur passée au-delà d'un seuil
#    se voit autrement que par sa seule position (teinte de l'arc et repère).
#
# TÉMOIN des parties 3 et 4 : la bibliothèque est réellement chargeable. Absente,
# la garde le DIT et ne rend pas 0 — elle n'aurait mesuré que le repli.
# Usage : garde_jauge_metron.sh <gtk3sermo|gtk4sermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou bibliothèque manquant (mesuré à moitié)
set -u
BIN="${1:?usage: garde_jauge_metron.sh /chemin/vers/binaire}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in xvfb-run convert identify; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
ECART="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/outils/ecart-pixels.sh"
[[ -x "$ECART" ]] || { echo "outil manquant : $ECART" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0
# gtk4 : moteur de rendu Cairo et pas de bus d'accessibilité, comme les autres gardes d'image.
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

xml() {      # xml <valeur> <attribut ou rien> <fin : timer ou bouton>
    printf '<window default-width="300"><vbox><levelbar range-min="0" range-max="100"%s><variable>J</variable><default>%s</default></levelbar>%s</vbox></window>' \
        "${2:+ $2}" "$1" "$3"
}
valeur() {   # valeur <attribut ou rien> [VAR=val…] : la ligne J=… rendue par le dialogue
    local attribut="$1"; shift
    GARDE_J=$(xml 25 "$attribut" '<timer visible="false"><variable>T</variable><action>exit:fin</action></timer>')
    export GARDE_J
    ( cd "$T" && env "${ENV_FENETRE[@]}" "$@" xvfb-run -a timeout 25 "$BIN" --program=GARDE_J 2>/dev/null ) | grep '^J='
}
image() {    # image <valeur> <attribut ou rien> <fichier.png> [VAR=val…]
    local v="$1" attribut="$2" f="$3"; shift 3
    GARDE_J=$(xml "$v" "$attribut" '<button ok></button>')
    export GARDE_J
    ( cd "$T" && env "${ENV_IMAGE[@]}" "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_J --render-png="$f" ) >/dev/null 2>&1
    [ -s "$f" ]
}
ecart() {    # ecart <a.png> <b.png> : nombre de pixels qui diffèrent (« x » si la comparaison échoue)
    "$ECART" "$1" "$2"
}

# --- 1. La valeur ne dépend pas du dessin ----------------------------------
avec=$(valeur 'render="gauge"' SERMO_TEMOIN=1)
sans_lib=$(valeur 'render="gauge"' SERMO_NO_METRON=1)
sans_attribut=$(valeur '' SERMO_TEMOIN=1)
[ "$sans_attribut" = 'J="25"' ] || { echo "ECHEC DU TEMOIN : la jauge ordinaire rend [$sans_attribut], J=\"25\" attendu"; exit 1; }
[ "$avec" = "$sans_attribut" ] && [ "$sans_lib" = "$sans_attribut" ] \
    || { echo "ECHEC : la valeur dépend du dessin — avec render=\"gauge\" [$avec], sans la bibliothèque [$sans_lib], sans l'attribut [$sans_attribut]"; E=1; }

# --- 2. Sans la bibliothèque : la barre ordinaire, au pixel près ------------
image 25 ''               "$T/barre.png"  SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : --render-png n'a pas écrit l'image de la barre"; exit 1; }
image 25 'render="gauge"' "$T/repli.png"  SERMO_NO_METRON=1 || { echo "ECHEC : pas d'image avec render=\"gauge\" et SERMO_NO_METRON=1"; exit 1; }
n=$(ecart "$T/barre.png" "$T/repli.png")
[ "$n" = 0 ] || { echo "ECHEC : sans la bibliothèque, render=\"gauge\" ne rend pas la barre ordinaire ($n pixels diffèrent)"; E=1; }

# --- 3. Avec la bibliothèque : un arc, et il bouge --------------------------
# Témoin : la bibliothèque se charge ici (même nom que celui que sermo demande).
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
if ! metron_la metron_jauge_dessiner; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : valeur identique et repli sur la barre tiennent ; libmetron-rendu.so.0 absente de ce poste — le dessin en arc n'est PAS mesuré"
    exit 2
fi
# Seuils en pixels réellement comptés (tests/outils/ecart-pixels.sh), recalés le
# 2026-12-26 à moins de la moitié du plus petit compte mesuré sur gtk3 et gtk4.
SEUIL=1000  # de 25 à 100 : 2207 pixels (gtk3), 2234 (gtk4)
image 25  'render="gauge"' "$T/arc25.png"  SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la jauge à 25"; exit 1; }
image 100 'render="gauge"' "$T/arc100.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la jauge à 100"; exit 1; }
# La jauge demande plus de place que la barre : deux images de tailles
# différentes (« x ») sont déjà deux images différentes.
n=$(ecart "$T/barre.png" "$T/arc25.png")
{ [ "$n" = x ] || [ "$n" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : avec la bibliothèque, render=\"gauge\" rend la même image que la barre ($n pixels diffèrent, seuil $SEUIL) — l'arc n'est pas dessiné"; E=1; }
m=$(ecart "$T/arc25.png" "$T/arc100.png")
{ [ "$m" != x ] && [ "$m" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : l'arc ne bouge pas entre 25 et 100 ($m pixels diffèrent, seuil $SEUIL)"; E=1; }

# --- 4. Les seuils ----------------------------------------------------------
SEUILS='render="gauge" threshold-low="20" threshold-high="80"'
s=$(valeur "$SEUILS" SERMO_TEMOIN=1)
[ "$s" = "$sans_attribut" ] || { echo "ECHEC : avec des seuils, la valeur devient [$s] au lieu de [$sans_attribut]"; E=1; }
image 25 "$SEUILS" "$T/repli-seuils.png" SERMO_NO_METRON=1 || { echo "ECHEC : pas d'image avec des seuils et SERMO_NO_METRON=1"; exit 1; }
r=$(ecart "$T/barre.png" "$T/repli-seuils.png")
[ "$r" = 0 ] || { echo "ECHEC : sans la bibliothèque, des seuils changent la barre ordinaire ($r pixels diffèrent)"; E=1; }
image 25 "$SEUILS" "$T/seuils25.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la jauge à seuils, à 25"; exit 1; }
SEUIL_ZONES=450   # deux zones de piste : 996 pixels (gtk3), 998 (gtk4)
z=$(ecart "$T/arc25.png" "$T/seuils25.png")
{ [ "$z" != x ] && [ "$z" -ge "$SEUIL_ZONES" ]; } \
    || { echo "ECHEC : à 25 (entre les seuils 20 et 80), la jauge à seuils est la même image que sans seuils ($z pixels diffèrent, seuil $SEUIL_ZONES) — les zones ne sont pas dessinées"; E=1; }
# Le dépassement, à mouvement d'arc ÉGAL : de 19 à 21, l'arc avance pareil avec
# ou sans seuils ; avec le seuil bas à 20, la valeur le franchit, et l'image doit
# changer nettement plus (teinte de l'arc, repère sous la valeur).
for v in 19 21; do
    image $v "$SEUILS"        "$T/s$v.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la jauge à seuils, à $v"; exit 1; }
    image $v 'render="gauge"' "$T/a$v.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la jauge, à $v"; exit 1; }
done
sans=$(ecart "$T/a19.png" "$T/a21.png"); d=$(ecart "$T/s19.png" "$T/s21.png")
{ [ "$d" != x ] && [ "$sans" != x ] && [ "$d" -ge $((sans + 450)) ]; } \
    || { echo "ECHEC : de 19 à 21, franchir le seuil bas (20) ne se voit pas : $d pixels changent avec les seuils, $sans sans eux — il en faut au moins 450 de plus (mesuré : 1275 contre 313 sur gtk3)"; E=1; }

# --- 5. Le dessin prend le fond de la fenêtre, et il est centré -------------
# Vu le 2026-12-27 sur les images du site : en thème clair, qt6 dessinait la
# jauge sur le fond sombre de sa barre ordinaire, valeur en noir (illisible) ;
# sdl3 la collait à gauche. Les contrôles « avec » contre « sans » ne le
# voyaient pas.
image 25 'render="gauge"' "$T/clair.png" SERMO_TEMOIN=1 SERMO_DARK=0 || { echo "ECHEC : pas d'image de la jauge en thème clair"; exit 1; }
# Le fond de la fenêtre = la couleur la plus fréquente d'une fenêtre qui n'a
# qu'un mot, même thème. (Un point fixe tombait, selon le port, dans le widget
# ou sur un bord ; la barre ordinaire a son propre fond, sombre sur qt6.)
GARDE_J='<window default-width="300"><vbox><text><label>fond</label></text></vbox></window>'; export GARDE_J
( cd "$T" && env "${ENV_IMAGE[@]}" SERMO_DARK=0 xvfb-run -a timeout 30 "$BIN" --program=GARDE_J --render-png="$T/fond-clair.png" ) >/dev/null 2>&1
[ -s "$T/fond-clair.png" ] || { echo "ECHEC DU TEMOIN : pas d'image de la fenêtre vide en thème clair"; exit 1; }
c=$(convert "$T/fond-clair.png" -alpha off -format '%c' histogram:info: 2>/dev/null | sort -rn | head -1 | grep -o '#[0-9A-Fa-f]\{6\}' | head -1)
[ -n "$c" ] || { echo "ECHEC DU TEMOIN : couleur du fond non lue"; exit 1; }
part=$(convert "$T/clair.png" -alpha off -fuzz 6% -fill black +opaque "$c" -fill white -opaque "$c" -format '%[fx:int(100*mean)]' info: 2>/dev/null)
case "$part" in ''|*[!0-9]*) echo "ECHEC : part du fond non mesurée (« $part »)"; E=1 ;;
    *) [ "$part" -ge 60 ] || { echo "ECHEC : en thème clair, le fond de la fenêtre ($c) ne couvre que $part % de l'image (60 % attendus au moins) — la jauge est dessinée sur un autre fond"; E=1; } ;;
esac
image 25 'render="gauge"' "$T/sombre.png" SERMO_TEMOIN=1 SERMO_DARK=1 || { echo "ECHEC : pas d'image de la jauge en thème sombre"; exit 1; }
read -r bx bl bw < <(convert "$T/sombre.png" -alpha off -shave 6x6 +repage -crop x100+0+4 +repage -fuzz 8% -trim -format '%X %w %[fx:page.width]\n' info: 2>/dev/null)
case "${bx#+}${bl}${bw}" in ''|*[!0-9]*) echo "ECHEC : place de l'arc non mesurée (« $bx $bl $bw »)"; E=1; ecart_centre=x ;;
    *) ecart_centre=$(( ${bx#+} + bl / 2 - bw / 2 )); [ "$ecart_centre" -lt 0 ] && ecart_centre=$(( -ecart_centre ))
       [ "$ecart_centre" -le $(( bw * 8 / 100 )) ] || { echo "ECHEC : l'arc n'est pas centré — son milieu est à $ecart_centre px du milieu de la fenêtre (large de $bw px, 8 % tolérés)"; E=1; } ;;
esac
# --- 6. Dans un cadre : le fond du CADRE, pas celui de la fenêtre -----------
# Vu le 2026-12-27 sur sdl3 : un cadre a son propre fond, et la jauge y posait
# un carré de la couleur de la fenêtre. Mesure, au CŒUR de l'image (40 px ôtés
# à gauche et à droite, le quart en haut et en bas : ni marges ni bordures) :
# la part des pixels qui ont la couleur de la fenêtre ($c), à 2 % près (5
# niveaux sur 255 : en dessous, l'œil ne voit pas l'écart).
#   - cadre qui ne tient qu'un mot : si cette couleur y domine, les cadres de ce
#     port n'ont pas de fond à eux, il n'y a rien à mesurer ;
#   - sinon, le même cadre tenant la jauge ne doit presque pas en montrer.
coeur() {    # coeur <fichier.png> : pour cent du cœur de l'image à la couleur de la fenêtre
    local h; h=$(identify -format '%h' "$1" 2>/dev/null) || return
    convert "$1" -alpha off -shave "40x$((h / 4))" +repage -fuzz 2% -fill black +opaque "$c" -fill white -opaque "$c" -format '%[fx:int(100*mean)]' info: 2>/dev/null
}
dans_cadre() {  # dans_cadre <fichier.png> <contenu>
    GARDE_J='<window default-width="300"><vbox><frame label="cadre">'"$2"'</frame></vbox></window>'; export GARDE_J
    ( cd "$T" && env "${ENV_IMAGE[@]}" SERMO_DARK=0 SERMO_TEMOIN=1 xvfb-run -a timeout 30 "$BIN" --program=GARDE_J --render-png="$1" ) >/dev/null 2>&1
    [ -s "$1" ]
}
dans_cadre "$T/cadre-mot.png" '<text><label>fond</label></text>' || { echo "ECHEC DU TEMOIN : pas d'image du cadre qui tient un mot"; exit 1; }
dans_cadre "$T/cadre-jauge.png" '<levelbar range-min="0" range-max="100" render="gauge"><variable>J</variable><default>25</default></levelbar>' \
    || { echo "ECHEC : pas d'image de la jauge dans un cadre"; exit 1; }
pm=$(coeur "$T/cadre-mot.png"); pj=$(coeur "$T/cadre-jauge.png")
case "$pm$pj" in ''|*[!0-9]*) echo "ECHEC : fond du cadre non mesuré (« $pm », « $pj »)"; E=1; cadre="non mesuré" ;;
    *) if [ "$pm" -ge 50 ]; then cadre="cadres sans fond à eux sur ce port ($pm % du cadre seul à la couleur de la fenêtre)"
       else
           cadre="dans un cadre, le fond du cadre (couleur de la fenêtre : $pj % du cœur de l'image)"
           [ "$pj" -le 15 ] || { echo "ECHEC : dans un cadre, la jauge est dessinée sur le fond de la FENÊTRE : cette couleur ($c) couvre $pj % du cœur de l'image, contre $pm % pour le cadre seul"; E=1; }
       fi ;;
esac
[ "$E" -eq 0 ] || exit 1
echo "OK : $cadre ; fond de la fenêtre sur $part % de l'image en thème clair, arc à $ecart_centre px du milieu ; valeur identique dans les trois cas ; sans la bibliothèque, la barre ordinaire au pixel près ; avec elle, un arc (écart avec la barre : $n, « x » = tailles différentes) qui bouge ($m pixels entre 25 et 100) ; seuils : zones visibles ($z pixels), seuil franchi visible ($d pixels de 19 à 21, contre $sans sans seuils), valeur et repli inchangés"
