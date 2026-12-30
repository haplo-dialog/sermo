#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_courbe_metron.sh — haplo-dialog — 2026
#
# <levelbar render="trend"> : la même jauge, dessinée en courbe de ses dernières
# valeurs (un point par refresh) quand la bibliothèque libmetron-rendu est là,
# en barre ordinaire sinon.
#
# Ce que la garde exige :
# 1. La VALEUR exportée est la même dans les trois cas : avec la bibliothèque,
#    sans elle (SERMO_NO_METRON=1), et sans l'attribut — y compris avec des
#    seuils et trend-points=.
# 2. Sans la bibliothèque, l'image est celle de la barre ordinaire, au pixel près.
# 3. Avec la bibliothèque, l'image n'est PAS celle de la barre ; des seuils s'y
#    voient ; un trend-points= illisible est DIT, et la courbe reste dessinée.
# 4. EN DIRECT : dans une vraie fenêtre, un minuteur rejoue « refresh » ; la
#    courbe se redessine à chaque point. Deux essais qui partent de la même
#    valeur (50) : l'un reste à 50, l'autre alterne 90 et 10. Si le redessin
#    après refresh manquait, les deux captures seraient identiques. --render-png
#    ne peut pas mesurer cela : il s'arrête avant tout minuteur.
#
# TÉMOINS : la bibliothèque est réellement chargeable (parties 3 et 4) ; les
# refresh ont réellement eu lieu (compteur de la commande d'<input>, partie 4).
# Usage : garde_courbe_metron.sh <gtk3sermo|gtk4sermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou bibliothèque manquant (mesuré à moitié)
set -u
BIN="${1:?usage: garde_courbe_metron.sh /chemin/vers/binaire}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in xvfb-run convert identify import; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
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

xml() {      # xml <valeur> <attributs ou rien> <fin : timer ou bouton>
    printf '<window default-width="340"><vbox><levelbar range-min="0" range-max="100"%s><variable>J</variable><default>%s</default></levelbar>%s</vbox></window>' \
        "${2:+ $2}" "$1" "$3"
}
valeur() {   # valeur <attributs ou rien> [VAR=val…] : la ligne J=… rendue par le dialogue
    local attribut="$1"; shift
    GARDE_J=$(xml 25 "$attribut" '<timer visible="false"><variable>T</variable><action>refresh:J</action><action>exit:fin</action></timer>')
    export GARDE_J
    ( cd "$T" && env "${ENV_FENETRE[@]}" "$@" xvfb-run -a timeout 25 "$BIN" --program=GARDE_J 2>/dev/null ) | grep '^J='
}
image() {    # image <valeur> <attributs ou rien> <fichier.png> [VAR=val…]
    local v="$1" attribut="$2" f="$3"; shift 3
    GARDE_J=$(xml "$v" "$attribut" '<button ok></button>')
    export GARDE_J
    ( cd "$T" && env "${ENV_IMAGE[@]}" "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_J --render-png="$f" ) >/dev/null 2>"$T/erreurs.txt"
    [ -s "$f" ]
}
ecart() {    # ecart <a.png> <b.png> : nombre de pixels qui diffèrent (« x » si la comparaison échoue)
    "$ECART" "$1" "$2"
}

COURBE='render="trend"'
TOUT='render="trend" trend-points="20" threshold-low="20" threshold-high="80"'

# --- 1. La valeur ne dépend pas du dessin ----------------------------------
avec=$(valeur "$COURBE" SERMO_TEMOIN=1)
tout=$(valeur "$TOUT" SERMO_TEMOIN=1)
sans_lib=$(valeur "$TOUT" SERMO_NO_METRON=1)
sans_attribut=$(valeur '' SERMO_TEMOIN=1)
[ "$sans_attribut" = 'J="25"' ] || { echo "ECHEC DU TEMOIN : la jauge ordinaire rend [$sans_attribut], J=\"25\" attendu"; exit 1; }
[ "$avec" = "$sans_attribut" ] && [ "$tout" = "$sans_attribut" ] && [ "$sans_lib" = "$sans_attribut" ] \
    || { echo "ECHEC : la valeur dépend du dessin — render=\"trend\" [$avec], avec seuils et trend-points [$tout], sans la bibliothèque [$sans_lib], sans l'attribut [$sans_attribut]"; E=1; }

# --- 2. Sans la bibliothèque : la barre ordinaire, au pixel près ------------
image 25 ''      "$T/barre.png" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : --render-png n'a pas écrit l'image de la barre"; exit 1; }
image 25 "$TOUT" "$T/repli.png" SERMO_NO_METRON=1 || { echo "ECHEC : pas d'image avec render=\"trend\" et SERMO_NO_METRON=1"; exit 1; }
n=$(ecart "$T/barre.png" "$T/repli.png")
[ "$n" = 0 ] || { echo "ECHEC : sans la bibliothèque, render=\"trend\" ne rend pas la barre ordinaire ($n pixels diffèrent)"; E=1; }

# --- 3. Avec la bibliothèque : un cadre de courbe, des seuils ---------------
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
if ! metron_la metron_trait_lumineux; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : valeur identique et repli sur la barre tiennent ; libmetron-rendu.so.0 (trait lumineux) absente de ce poste — la courbe n'est PAS mesurée"
    exit 2
fi
# Seuils en pixels réellement comptés (tests/outils/ecart-pixels.sh), recalés le
# 2026-12-26 à moins de la moitié du plus petit compte mesuré sur gtk3 et gtk4.
SEUIL=300        # cadre, grille, valeur et légende ; la barre est une bande
image 25 "$COURBE" "$T/courbe.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la courbe"; exit 1; }
# La courbe demande plus de place que la barre : deux images de tailles
# différentes (« x ») sont déjà deux images différentes.
n=$(ecart "$T/barre.png" "$T/courbe.png")
{ [ "$n" = x ] || [ "$n" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : avec la bibliothèque, render=\"trend\" rend la même image que la barre ($n pixels diffèrent, seuil $SEUIL) — la courbe n'est pas dessinée"; E=1; }
image 25 "$TOUT" "$T/seuils.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la courbe à seuils"; exit 1; }
SEUIL_TRAITS=250 # deux traits en tirets et leurs valeurs : 561 pixels (gtk3), 551 (gtk4)
z=$(ecart "$T/courbe.png" "$T/seuils.png")
{ [ "$z" != x ] && [ "$z" -ge "$SEUIL_TRAITS" ]; } \
    || { echo "ECHEC : les seuils ne se voient pas sur la courbe ($z pixels diffèrent, seuil $SEUIL_TRAITS)"; E=1; }
image 25 'render="trend" trend-points="beaucoup"' "$T/illisible.png" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image avec un trend-points illisible"; exit 1; }
grep -q 'trend-points' "$T/erreurs.txt" \
    || { echo "ECHEC : trend-points=\"beaucoup\" est accepté sans un mot"; E=1; }
i=$(ecart "$T/courbe.png" "$T/illisible.png")
[ "$i" = 0 ] || { echo "ECHEC : un trend-points illisible ne retombe pas sur la courbe par défaut ($i pixels diffèrent)"; E=1; }

# --- 4. En direct : la courbe se redessine après chaque refresh -------------
cat > "$T/plat.sh" <<'FIN'
#!/bin/sh
n=$( [ -f "$1" ] && cat "$1" || echo 0 ); n=$((n + 1)); echo "$n" > "$1"
echo 50
FIN
cat > "$T/dents.sh" <<'FIN'
#!/bin/sh
n=$( [ -f "$1" ] && cat "$1" || echo 0 ); n=$((n + 1)); echo "$n" > "$1"
if [ "$n" -eq 1 ]; then echo 50; elif [ $((n % 2)) -eq 0 ]; then echo 90; else echo 10; fi
FIN
direct() {   # direct <script> <fichier.png> : fenêtre réelle, minuteur de 100 ms, capture après 3 s
    local script="$1" f="$2"
    rm -f "$T/n-$script"
    GARDE_J=$(printf '<window default-width="340"><vbox><levelbar range-min="0" range-max="100" render="trend" trend-points="20"><variable>J</variable><input>sh %s n-%s</input></levelbar><timer visible="false" milliseconds="true" interval="100"><variable>T</variable><action>refresh:J</action></timer></vbox></window>' "$script" "$script")
    export GARDE_J GARDE_BIN="$BIN" GARDE_F="$f"
    ( cd "$T" && env "${ENV_FENETRE[@]}" xvfb-run -a timeout 40 sh -c '
        "$GARDE_BIN" --program=GARDE_J >/dev/null 2>&1 &
        p=$!
        timeout 3 tail -f /dev/null
        import -window root "$GARDE_F"
        kill "$p" 2>/dev/null; wait "$p" 2>/dev/null
        exit 0' ) >/dev/null 2>&1
    [ -s "$f" ]
}
# TÉMOIN de la capture : une image d'une seule couleur n'a rien montré. Sur efl1
# c'est le cas — la capture d'une fenêtre EFL sous Xvfb est noire, même pour une
# barre ordinaire, avec « import » sur la racine comme sur la fenêtre (mesuré le
# 2026-12-26). La partie en direct y est alors dite NON JOUÉE, jamais verte.
capture_vide() {   # capture_vide <fichier.png> : vrai si l'image n'a qu'une couleur
    [ "$(identify -format '%k' "$1" 2>/dev/null)" = 1 ]
}
DIRECT_NON_JOUE=""
direct plat.sh  "$T/direct-plat.png"  || { echo "ECHEC : pas de capture de la courbe en direct (valeur fixe)"; exit 1; }
direct dents.sh "$T/direct-dents.png" || { echo "ECHEC : pas de capture de la courbe en direct (valeur qui alterne)"; exit 1; }
if capture_vide "$T/direct-plat.png" || capture_vide "$T/direct-dents.png"; then
    case "$(basename -- "$BIN")" in
        efl1sermo) DIRECT_NON_JOUE=1 ;;
        *) echo "ECHEC DU TEMOIN : la capture de la fenêtre est d'une seule couleur — la partie en direct n'a rien vu"; exit 1 ;;
    esac
fi
tours=$(cat "$T/n-dents.sh" 2>/dev/null || echo 0)
case "$tours" in ''|*[!0-9]*) tours=0 ;; esac
[ "$tours" -ge 8 ] || { echo "ECHEC DU TEMOIN : le minuteur n'a rejoué refresh que $tours fois en 3 s — la partie en direct n'a rien mesuré"; exit 1; }
SEUIL_DIRECT=1800 # des dents contre une ligne plate : 3609 pixels (gtk3), 3607 (gtk4)
d=$(ecart "$T/direct-plat.png" "$T/direct-dents.png")
{ [ -n "$DIRECT_NON_JOUE" ] || { [ "$d" != x ] && [ "$d" -ge "$SEUIL_DIRECT" ]; }; } \
    || { echo "ECHEC : après $tours refresh, la courbe qui alterne 90 et 10 est la même image que la courbe plate ($d pixels diffèrent, seuil $SEUIL_DIRECT) — la courbe ne se redessine pas après refresh"; E=1; }
[ -n "${GARDE_GARDER:-}" ] && cp "$T"/*.png "$GARDE_GARDER"/ 2>/dev/null
[ "$E" -eq 0 ] || exit 1
if [ -n "$DIRECT_NON_JOUE" ]; then
    echo "valeur identique dans les quatre cas ; sans la bibliothèque, la barre ordinaire au pixel près ; avec elle, une courbe (écart avec la barre : $n), ses seuils ($z pixels), un trend-points illisible dit et sans effet"
    echo "OK sauf en direct, NON JOUÉ sur efl1 : la capture d'une fenêtre EFL sous Xvfb est noire ($tours refresh ont bien eu lieu) — le redessin de la courbe après refresh n'est pas mesuré sur ce port"
    exit 0
fi
echo "OK : valeur identique dans les quatre cas ; sans la bibliothèque, la barre ordinaire au pixel près ; avec elle, une courbe (écart avec la barre : $n, « x » = tailles différentes), ses seuils ($z pixels), un trend-points illisible dit et sans effet ; en direct, $tours refresh et la courbe suit ($d pixels entre valeur fixe et valeur qui alterne)"
