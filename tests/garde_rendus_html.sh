#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_rendus_html.sh — haplo-dialog — 2026
#
# Port html : render="gauge", "ring" et "shape" glissent dans la page une image
# faite par le module « libsermo-rendus.so.1 », chargé à la demande. Le binaire
# n'est lié ni à Cairo, ni à Pango, ni à GLib.
#
# Ce que la garde exige :
# 1. Les VALEURS rendues sont les mêmes avec le module, sans lui, et sans
#    l'attribut.
# 2. Sans le module (introuvable, ou SERMO_NO_METRON=1), la page est celle
#    d'avant, AU CARACTÈRE PRÈS : la même que sans l'attribut.
# 3. Avec le module, la page porte une balise <img class="sermo-rendu"> dont
#    l'adresse « data: » contient un vrai PNG, à la taille annoncée, et ce PNG
#    change quand la valeur change. Pour la jauge, l'anneau et la forme.
# 4. render="trend" n'est pas dessiné par ce port (une page ne vit pas) : la
#    page est celle de la barre ordinaire, et c'est dit.
# 5. Ce qui ne peut pas être un anneau ou une forme reste en barres.
# 6. Le binaire n'a pas gagné de dépendance : ni Cairo, ni Pango, ni GLib.
#
# TÉMOIN des parties 3 à 5 : le module est là, à côté du binaire, et la
# bibliothèque de rendu se charge. Sinon la garde le DIT et ne rend pas 0.
# Usage : garde_rendus_html.sh <htmlsermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire, module ou bibliothèque manquant (mesuré à moitié)
set -u
BIN="${1:?usage: garde_rendus_html.sh /chemin/vers/htmlsermo}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in base64 identify convert cmp ldd; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
ECART="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)/outils/ecart-pixels.sh"
[[ -x "$ECART" ]] || { echo "outil manquant : $ECART" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0
MODULE_DIR=$(dirname -- "$BIN")          # le module est construit à côté du binaire

# Le module peut AUSSI être installé dans le système (paquet libsermo-rendus1) :
# le chargeur le trouve alors tout seul, et « module introuvable » ne mesure
# plus rien (vu le 2026-12-27 : contrôle rouge sitôt la 3.4.0 installée). On le
# cache donc vraiment, dans un bac qui remplace son fichier par du vide. Sans
# bubblewrap, ces cas sont dits NON JOUÉS — SERMO_NO_METRON=1 reste mesuré.
PRE=(); CACHE=(); SANS_MODULE=oui
installes=$( { ldconfig -p 2>/dev/null || /sbin/ldconfig -p 2>/dev/null; } | awk '/libsermo-rendus\.so\.1 /{print $NF}' | sort -u)
if [ -n "$installes" ]; then
    SANS_MODULE=non
    if command -v bwrap >/dev/null; then
        CACHE=(bwrap --dev-bind / /)
        for f in $installes; do CACHE+=(--ro-bind /dev/null "$(readlink -f -- "$f")"); done
        CACHE+=(--)
        # Témoin : dans le bac, le chargeur ne peut plus ouvrir le module.
        "${CACHE[@]}" python3 -I -c 'import ctypes, sys
try:
    ctypes.CDLL("libsermo-rendus.so.1")
except OSError:
    sys.exit(0)
sys.exit(1)' 2>/dev/null && SANS_MODULE=oui
    fi
fi

page() {     # page <fichier.html> <xml> [VAR=val…] : écrit la page, rend les valeurs sur stdout
    local f="$1" xml="$2"; shift 2
    GARDE_H="$xml"; export GARDE_H
    ( cd "$T" && env SERMO_HTML_OUT="$f" "$@" "${PRE[@]}" timeout 20 "$BIN" --program=GARDE_H 2>"$f.err" ) | grep -v '^EXIT='
}
avec() { echo "LD_LIBRARY_PATH=$MODULE_DIR${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"; }
jauge() {    # jauge <valeur> <attributs ou rien>
    printf '<window><vbox><levelbar range-min="0" range-max="100"%s><variable>J</variable><default>%s</default></levelbar><button ok></button></vbox></window>' "${2:+ $2}" "$1"
}
boite() {    # boite <attribut de la boîte ou rien> <a> <b> <c> <d> [attributs de la première jauge]
    printf '<window><vbox><hbox%s><levelbar range-max="100"%s><variable>A</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>B</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>C</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>D</variable><default>%s</default></levelbar></hbox><button ok></button></vbox></window>' \
        "${1:+ $1}" "${6:+ $6}" "$2" "$3" "$4" "$5"
}
png() {      # png <page.html> <fichier.png> : sort le PNG de la première image de rendu ; faux s'il n'y en a pas
    local a
    a=$(grep -o '<img class="sermo-rendu"[^>]*src="data:image/png;base64,[A-Za-z0-9+/=]*"' "$1" | head -1 | sed 's/.*base64,//; s/"$//')
    [ -n "$a" ] || return 1
    printf '%s' "$a" | base64 -d > "$2" 2>/dev/null && [ -s "$2" ]
}
taille_dite() { grep -o '<img class="sermo-rendu" width="[0-9]*" height="[0-9]*"' "$1" | head -1 | sed 's/.*width="\([0-9]*\)" height="\([0-9]*\)"/\1x\2/'; }

# --- 1 et 2. Sans le module : mêmes valeurs, même page ----------------------
v_sans_attr=$(page "$T/j-ordinaire.html" "$(jauge 25 '')")
[ "$v_sans_attr" = 'J="25"' ] || { echo "ECHEC DU TEMOIN : la jauge ordinaire rend [$v_sans_attr], J=\"25\" attendu"; exit 1; }
[ -s "$T/j-ordinaire.html" ] && grep -q '<progress' "$T/j-ordinaire.html" || { echo "ECHEC DU TEMOIN : la page de la jauge ordinaire n'a pas de <progress>"; exit 1; }
if [ "$SANS_MODULE" = oui ]; then
PRE=("${CACHE[@]}")
v=$(page "$T/j-introuvable.html" "$(jauge 25 'render="gauge" threshold-low="20" threshold-high="80"')")
PRE=()
[ "$v" = "$v_sans_attr" ] || { echo "ECHEC : module introuvable, la valeur devient [$v]"; E=1; }
cmp -s "$T/j-ordinaire.html" "$T/j-introuvable.html" || { echo "ECHEC : module introuvable, render=\"gauge\" change la page"; E=1; }
fi
v=$(page "$T/j-ecarte.html" "$(jauge 25 'render="gauge"')" "$(avec)" SERMO_NO_METRON=1)
[ "$v" = "$v_sans_attr" ] || { echo "ECHEC : avec SERMO_NO_METRON=1, la valeur devient [$v]"; E=1; }
cmp -s "$T/j-ordinaire.html" "$T/j-ecarte.html" || { echo "ECHEC : avec SERMO_NO_METRON=1, render=\"gauge\" change la page"; E=1; }
b_sans_attr=$(page "$T/b-ordinaire.html" "$(boite '' 30 80 55 40)" | LC_ALL=C sort | tr '\n' ' ')
for r in ring shape; do
    [ "$SANS_MODULE" = oui ] || continue
    PRE=("${CACHE[@]}")
    b=$(page "$T/b-$r-introuvable.html" "$(boite "render=\"$r\"" 30 80 55 40)" | LC_ALL=C sort | tr '\n' ' ')
    PRE=()
    [ "$b" = "$b_sans_attr" ] || { echo "ECHEC : module introuvable, render=\"$r\" change les valeurs [$b]"; E=1; }
    cmp -s "$T/b-ordinaire.html" "$T/b-$r-introuvable.html" || { echo "ECHEC : module introuvable, render=\"$r\" change la page"; E=1; }
done

# --- 6. Le binaire n'a pas gagné de dépendance ------------------------------
liens=$(ldd "$BIN" 2>/dev/null | grep -c -i 'cairo\|pango\|glib\|gobject')
[ "$liens" = 0 ] || { echo "ECHEC : htmlsermo est lié à Cairo, Pango ou GLib ($liens bibliothèques) — le dessin devait rester dans le module"; E=1; }

# --- Témoin : le module et la bibliothèque de rendu sont là ------------------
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
if [ ! -e "$MODULE_DIR/libsermo-rendus.so.1" ] || ! metron_la metron_jauge_dessiner; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : sans le module, valeurs et page inchangées, binaire sans dépendance nouvelle ; libsermo-rendus.so.1 (à côté du binaire) ou libmetron-rendu.so.0 absente — les images ne sont PAS mesurées"
    exit 2
fi

# --- 3. Avec le module : une image, vraie, qui suit la valeur ----------------
v=$(page "$T/j25.html" "$(jauge 25 'render="gauge" threshold-low="20" threshold-high="80"')" "$(avec)")
[ "$v" = "$v_sans_attr" ] || { echo "ECHEC : avec le module, la valeur devient [$v]"; E=1; }
page "$T/j100.html" "$(jauge 100 'render="gauge" threshold-low="20" threshold-high="80"')" "$(avec)" >/dev/null
png "$T/j25.html" "$T/j25.png"  || { echo "ECHEC : avec le module, la page de render=\"gauge\" n'a pas d'image de rendu"; exit 1; }
png "$T/j100.html" "$T/j100.png" || { echo "ECHEC : pas d'image de rendu pour la jauge à 100"; exit 1; }
grep -q '<progress' "$T/j25.html" && { echo "ECHEC : la page garde son <progress> à côté de l'image de la jauge"; E=1; }
[ "$(identify -format '%m %wx%h' "$T/j25.png" 2>/dev/null)" = "PNG $(taille_dite "$T/j25.html")" ] \
    || { echo "ECHEC : l'image de la jauge n'est pas un PNG de la taille annoncée ($(identify -format '%m %wx%h' "$T/j25.png" 2>&1 | head -1) contre $(taille_dite "$T/j25.html"))"; E=1; }
SEUIL=1000   # de 25 à 100 : l'arc et la valeur ; 3 400 pixels et plus sur les autres ports
j=$("$ECART" "$T/j25.png" "$T/j100.png")
{ [ "$j" != x ] && [ "$j" -ge "$SEUIL" ]; } || { echo "ECHEC : l'image de la jauge ne suit pas la valeur : de 25 à 100, $j pixels changent (seuil $SEUIL)"; E=1; }
grep -q 'alt="25 (0 – 100)"' "$T/j25.html" || { echo "ECHEC : l'image de la jauge ne dit pas sa valeur en texte (attribut alt)"; E=1; }
mesures=""
for r in ring shape; do
    b=$(page "$T/b-$r.html" "$(boite "render=\"$r\"" 30 80 55 40)" "$(avec)" | LC_ALL=C sort | tr '\n' ' ')
    [ "$b" = "$b_sans_attr" ] || { echo "ECHEC : avec le module, render=\"$r\" change les valeurs [$b]"; E=1; }
    page "$T/b-$r-2.html" "$(boite "render=\"$r\"" 90 20 55 40)" "$(avec)" >/dev/null
    png "$T/b-$r.html" "$T/b-$r.png" && png "$T/b-$r-2.html" "$T/b-$r-2.png" || { echo "ECHEC : avec le module, la page de render=\"$r\" n'a pas d'image de rendu"; exit 1; }
    grep -q '<progress' "$T/b-$r.html" && { echo "ECHEC : la page de render=\"$r\" garde des <progress> à côté de l'image"; E=1; }
    m=$("$ECART" "$T/b-$r.png" "$T/b-$r-2.png")
    { [ "$m" != x ] && [ "$m" -ge "$SEUIL" ]; } || { echo "ECHEC : l'image de render=\"$r\" ne suit pas ses valeurs : de 30/80 à 90/20, $m pixels changent (seuil $SEUIL)"; E=1; }
    mesures="$mesures $r $m"
done

# --- 4. render="trend" : la barre, et c'est dit -----------------------------
page "$T/courbe.html" "$(jauge 25 'render="trend"')" "$(avec)" >/dev/null
cmp -s "$T/j-ordinaire.html" "$T/courbe.html" || { echo "ECHEC : render=\"trend\" change la page de ce port, qui ne le dessine pas"; E=1; }
grep -q 'trend' "$T/courbe.html.err" || { echo "ECHEC : render=\"trend\" est laissé en barre sans un mot"; E=1; }
# L'avertissement porte le nom du port (jusqu'à la 3.4.0 : « [sdl3dialog] », recopié d'un autre port).
grep 'trend' "$T/courbe.html.err" | grep -q '\[htmlsermo\]' || { echo "ECHEC : l'avertissement de htmlsermo porte un autre nom que le sien : $(grep -m1 trend "$T/courbe.html.err" | cut -c1-60)"; E=1; }

# --- 5. Ce qui ne peut pas être dessiné reste en barres ---------------------
page "$T/min-ordinaire.html" "$(boite '' 30 80 55 40 'range-min="10"')" >/dev/null
page "$T/min-ring.html" "$(boite 'render="ring"' 30 80 55 40 'range-min="10"')" "$(avec)" >/dev/null
cmp -s "$T/min-ordinaire.html" "$T/min-ring.html" || { echo "ECHEC : une jauge dont l'étendue part de 10 est quand même mise en anneau"; E=1; }
DEUX='<window><vbox><hbox%s><levelbar range-max="100"><variable>A</variable><default>30</default></levelbar><levelbar range-max="100"><variable>B</variable><default>80</default></levelbar></hbox><button ok></button></vbox></window>'
# shellcheck disable=SC2059
page "$T/deux-ordinaire.html" "$(printf "$DEUX" '')" >/dev/null
# shellcheck disable=SC2059
page "$T/deux-shape.html" "$(printf "$DEUX" ' render="shape"')" "$(avec)" >/dev/null
cmp -s "$T/deux-ordinaire.html" "$T/deux-shape.html" || { echo "ECHEC : deux jauges seulement sont quand même mises en forme"; E=1; }
[ -n "${GARDE_GARDER:-}" ] && cp "$T"/*.png "$T"/*.html "$GARDE_GARDER"/ 2>/dev/null
[ "$E" -eq 0 ] || exit 1
NOTE=""; [ "$SANS_MODULE" = oui ] || NOTE=" sauf « module introuvable », NON JOUÉ (module installé dans le système, bubblewrap absent ou sans effet)"
echo "OK$NOTE : valeurs identiques ; sans le module, la page au caractère près ; avec lui, un PNG à la taille dite qui suit la valeur (jauge : $j pixels de 25 à 100 ;$mesures) ; render=\"trend\" en barre et dit ; refus en barres ; binaire sans Cairo, Pango ni GLib"
