#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_metron_bibliotheque.sh — haplo-dialog — 2026 — GPL-2.0-or-later
#
# Depuis la 3.4.0, sermo construit et livre lui-même la bibliothèque qui
# dessine les rendus des jauges, « libmetron-rendu.so.0 » (sources :
# libsermocore/rendus/metron/). Jusque-là elle venait d'un autre projet, que
# personne ne pouvait obtenir : la nouveauté de la version n'était pas
# installable.
#
# Ce que la garde tient :
#   1. la bibliothèque est construite à côté du binaire, sous ce nom, avec le
#      numéro d'interface que sermo attend, et ne dépend que de Cairo, GLib et
#      la bibliothèque C (ni GTK ni Pango) ;
#   2. son propre essai (essai.c : palettes, forme, jauge et anneau relus dans
#      les pixels, entrées hostiles) passe contre elle ;
#   3. LES DEUX LIEUX, ET EUX SEULS. sermo la cherche par chemin complet dans
#      son dossier privé (celui que le binaire porte, où le paquet la pose),
#      puis dans le dossier de son programme (où la construction la pose).
#      Joué dans un bac (bubblewrap) où le dossier privé est fabriqué, où
#      celle d'à côté du binaire et une bibliothèque du même nom installée
#      dans le système sont cachées :
#        - dans le seul dossier privé : la jauge est dessinée ;
#        - nulle part : la barre ordinaire (témoin du bac) ;
#        - nulle part, mais une copie offerte par LD_LIBRARY_PATH : la barre
#          ordinaire aussi. Jusqu'au 2026-12-28 sermo la demandait par son
#          nom, et prenait alors celle d'un autre logiciel.
#      Et hors du bac, sans LD_LIBRARY_PATH : celle d'à côté du binaire est
#      trouvée. Sans bubblewrap, ou si le dossier privé ne peut pas être
#      fabriqué, la partie en bac est dite NON JOUÉE.
#
# Usage : garde_metron_bibliotheque.sh <gtk3sermo|gtk4sermo>   (ils la chargent eux-mêmes)
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou bibliothèque manquant
set -u
export LC_ALL=C
BIN="${1:?usage: garde_metron_bibliotheque.sh /chemin/vers/gtk3sermo}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in cc pkg-config python3 xvfb-run readelf strings identify; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
ECART="$RACINE/tests/outils/ecart-pixels.sh"
SOURCES="$RACINE/libsermocore/rendus/metron"
LIB="$(dirname -- "$BIN")/libmetron-rendu.so.0"
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0
case "$(basename -- "$BIN")" in gtk4*) export GSK_RENDERER=cairo GTK_A11Y=none ;; esac

# --- 1. La bibliothèque construite à côté du binaire ------------------------
[ -f "$LIB" ] || { echo "ECHEC : pas de libmetron-rendu.so.0 à côté de $(basename -- "$BIN") — elle n'est pas construite"; exit 1; }
soname=$(readelf -d "$LIB" | sed -n 's/.*SONAME.*\[\(.*\)\].*/\1/p')
[ "$soname" = libmetron-rendu.so.0 ] || { echo "ECHEC : son nom interne est « $soname », libmetron-rendu.so.0 attendu"; E=1; }
attendu=$(sed -n 's/^#define SERMO_METRON_INTERFACE *\([0-9]*\)u.*/\1/p' "$RACINE/libsermocore/include/sermo_metron.h")
vu=$(python3 -I -c 'import ctypes, sys; print(ctypes.CDLL(sys.argv[1]).metron_rendu_interface())' "$LIB" 2>/dev/null)
[ -n "$attendu" ] && [ "$vu" = "$attendu" ] || { echo "ECHEC : numéro d'interface « $vu », sermo attend « $attendu »"; E=1; }
trop=$(readelf -d "$LIB" | sed -n 's/.*NEEDED.*\[\(.*\)\].*/\1/p' | grep -v -E '^lib(cairo|glib-2\.0|m|c)\.so' | tr '\n' ' ')
[ -z "$trop" ] || { echo "ECHEC : elle dépend d'autre chose que Cairo, GLib et la bibliothèque C : $trop"; E=1; }

# --- 2. Son propre essai ----------------------------------------------------
# shellcheck disable=SC2046
if cc -O1 -o "$T/essai" "$SOURCES/essai.c" -I"$SOURCES" "$LIB" $(pkg-config --cflags --libs cairo glib-2.0) -lm 2>"$T/essai-cc.log"; then
    LD_LIBRARY_PATH="$(dirname -- "$LIB")" "$T/essai" > "$T/essai.txt" 2>&1; rc=$?
    n=$(grep -c '  OK ' "$T/essai.txt")
    { [ "$rc" -eq 0 ] && [ "$n" -ge 10 ] && ! grep -q 'ECHEC' "$T/essai.txt"; } \
        || { echo "ECHEC : l'essai de la bibliothèque ne passe pas (code $rc, $n points verts) : $(grep -m1 ECHEC "$T/essai.txt")"; E=1; }
else
    echo "ECHEC : l'essai de la bibliothèque ne se construit pas : $(head -1 "$T/essai-cc.log")"; E=1; n=0
fi

# --- 3. Les deux lieux où sermo la cherche, et eux seuls ---------------------
PRIVEE=$(strings "$BIN" | grep -m1 '/sermo/libmetron-rendu\.so\.0$')
[ -n "$PRIVEE" ] || { echo "ECHEC : $(basename -- "$BIN") ne porte aucun chemin de dossier privé pour la bibliothèque"; exit 1; }
GARDE_M='<window default-width="300"><vbox><levelbar range-min="0" range-max="100" render="gauge"><variable>J</variable><default>25</default></levelbar><button ok></button></vbox></window>'
export GARDE_M
# À côté du binaire, sans aide du chargeur.
hors() {     # hors <fichier.png> [VAR=val…]
    local f="$1"; shift
    ( cd "$T" && env -u LD_LIBRARY_PATH "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_M --render-png="$f" ) >/dev/null 2>&1
    [ -s "$f" ]
}
if hors "$T/h-barre.png" SERMO_NO_METRON=1 && hors "$T/h-cote.png"; then
    c=$("$ECART" "$T/h-barre.png" "$T/h-cote.png")
    { [ "$c" = x ] || [ "$c" -ge 1000 ]; } \
        || { echo "ECHEC : bibliothèque à côté du binaire, sans LD_LIBRARY_PATH, et la jauge reste une barre ($c pixels d'écart) — sermo ne cherche pas dans le dossier de son programme"; E=1; }
else
    echo "ECHEC : pas d'image hors du bac (écran virtuel ou binaire)"; E=1; c=x
fi
chemin=NON
if command -v bwrap >/dev/null; then
    dossier=$(dirname -- "$PRIVEE"); parent=$(dirname -- "$dossier")
    mkdir "$T/prive" "$T/vide"; cp "$LIB" "$T/prive/libmetron-rendu.so.0"
    BAC=(bwrap --dev-bind / / --ro-bind /dev/null "$LIB")   # celle d'à côté du binaire : cachée
    # Une bibliothèque du même nom installée dans le système : cachée.
    for f in $({ ldconfig -p 2>/dev/null || /sbin/ldconfig -p 2>/dev/null; } | awk '/libmetron-rendu\.so\.0 /{print $NF}' | sort -u); do
        BAC+=(--ro-bind /dev/null "$(readlink -f -- "$f")")
    done
    # Le dossier privé : par-dessus s'il existe, sinon fabriqué (sous /usr/local seulement).
    if [ -d "$dossier" ]; then POSE=(); elif [ -d "$parent" ] && [[ "$parent" == /usr/local/* ]]; then POSE=(--tmpfs "$parent"); else POSE=(impossible); fi
    if [ "${POSE[0]:-}" != impossible ]; then
        image() {    # image <fichier.png> <dossier monté en dossier privé> [VAR=val…]
            local f="$1" d="$2"; shift 2
            ( cd "$T" && "${BAC[@]}" "${POSE[@]}" --bind "$d" "$dossier" -- \
                env -u LD_LIBRARY_PATH "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_M --render-png="$f" ) >/dev/null 2>&1
            [ -s "$f" ]
        }
        if image "$T/barre.png" "$T/prive" SERMO_NO_METRON=1 && image "$T/privee.png" "$T/prive" && image "$T/nulle-part.png" "$T/vide" \
           && image "$T/leurre.png" "$T/vide" LD_LIBRARY_PATH="$T/prive"; then
            chemin=oui
            a=$("$ECART" "$T/barre.png" "$T/privee.png")
            { [ "$a" = x ] || [ "$a" -ge 1000 ]; } \
                || { echo "ECHEC : bibliothèque présente dans le seul dossier privé ($PRIVEE), et la jauge reste une barre ($a pixels d'écart) — sermo n'y cherche pas"; E=1; }
            b=$("$ECART" "$T/barre.png" "$T/nulle-part.png")
            [ "$b" = 0 ] || { echo "ECHEC DU TEMOIN : bibliothèque nulle part, et l'image n'est pas la barre ordinaire ($b pixels) — le bac ne cache pas tout, la mesure ne prouve rien"; E=1; }
            l=$("$ECART" "$T/barre.png" "$T/leurre.png")
            [ "$l" = 0 ] || { echo "ECHEC : bibliothèque offerte par LD_LIBRARY_PATH seulement, et sermo la charge ($l pixels d'écart avec la barre) — il la demande encore par son nom"; E=1; }
        else
            echo "ECHEC : pas d'image dans le bac (bubblewrap, écran virtuel ou binaire)"; E=1
        fi
    fi
fi

[ "$E" -eq 0 ] || exit 1
if [ "$chemin" = oui ]; then suite="trouvée à côté du binaire (écart avec la barre : $c) et dans le dossier privé ($a) ; barre ordinaire quand elle manque, et quand seul LD_LIBRARY_PATH l'offre"
else suite="chemin d'installation NON JOUÉ (bubblewrap absent, ou dossier privé $PRIVEE impossible à fabriquer ici)"; fi
echo "OK : bibliothèque construite avec le port (interface $vu, Cairo et GLib seuls), son essai passe ($n points) ; $suite"
