#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_icone_fenetre.sh — haplo-dialog — 2026
#
# Chaque port graphique pose SON LOGO sur sa fenêtre (_NET_WM_ICON), que son
# paquet soit installé ou non, et quelles que soient les icônes du poste.
#
# Le 2026-12-27, sur l'écran de SC, sdl3sermo et lvglsermo montraient un autre
# pictogramme que le logo, à côté de gtk3sermo et gtk4sermo. Deux causes :
#   - sdl3, fltk1, efl1 cherchaient leur icône dans le thème d'icônes, sous le
#     nom du port puis sous son ANCIEN nom (« sdl3dialog »…) : de vieilles icônes
#     de ce nom, restées sur le poste (~/.local/share/icons, anciens paquets),
#     passaient devant le logo ;
#   - lvgl n'avait aucun code pour poser une icône.
# Ces quatre ports portent désormais le logo dans leur binaire
# (libsermocore/include/sermo_icone.h), comme qt6 par son fichier de ressources.
#
# La garde lit la propriété de la fenêtre, en refait une image, et la compare
# au logo du dépôt à la même taille : « une icône » ne suffit pas, il faut
# CELLE-LÀ. Une vieille icône du poste rougit la garde, c'est voulu.
#
# gtk3 et gtk4 ne sont pas mesurés ici : ils donnent un NOM d'icône au
# gestionnaire de fenêtres, et ne posent la propriété que si le thème la connaît.
# Usage : garde_icone_fenetre.sh <qt6sermo|fltk1sermo|efl1sermo|sdl3sermo|lvglsermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil ou binaire manquant
set -u
BIN="${1:?usage: garde_icone_fenetre.sh /chemin/vers/binaire}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in xvfb-run xprop xwininfo convert identify python3; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
ICI=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ECART="$ICI/outils/ecart-pixels.sh"
[[ -x "$ECART" ]] || { echo "outil manquant : $ECART" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
NOM=$(basename -- "$BIN")
ENV_FENETRE=("HOME=$T" "XDG_DATA_HOME=$T/donnees" "XDG_CONFIG_HOME=$T/config")
case "$NOM" in efl1sermo) ENV_FENETRE+=(ELM_ENGINE=software_x11) ;; esac
GARDE_I='<window title="Garde icone"><vbox><text><label>icône de fenêtre</label></text><button ok></button></vbox></window>'
export GARDE_I GARDE_BIN="$BIN" GARDE_T="$T"
lu=$( cd "$T" && env "${ENV_FENETRE[@]}" xvfb-run -a timeout 40 sh -c '
    "$GARDE_BIN" --program=GARDE_I >/dev/null 2>&1 &
    p=$!
    id=""
    for essai in 1 2 3 4 5 6 7 8 9 10 11 12; do
        id=$(xwininfo -root -tree 2>/dev/null | grep "Garde icone" | head -1 | awk "{print \$1}")
        [ -n "$id" ] && break
        timeout 0.5 tail -f /dev/null
    done
    timeout 1 tail -f /dev/null      # la fenêtre est là ; laisser le port poser son icône
    if [ -n "$id" ]; then
        printf "fenetre "
        xprop -id "$id" -f _NET_WM_ICON 32c " \$0 \$1\n" _NET_WM_ICON 2>/dev/null | head -1
        xprop -id "$id" -notype -len 400000 32c _NET_WM_ICON > "$GARDE_T/icone.txt" 2>/dev/null
    else
        echo "aucune"
    fi
    kill "$p" 2>/dev/null; wait "$p" 2>/dev/null
    exit 0' 2>/dev/null )
case "$lu" in
    aucune|'') echo "ECHEC DU TEMOIN : $NOM n'a ouvert aucune fenêtre « Garde icone » en 6 s — l'icône n'est pas mesurée"; exit 1 ;;
esac
l=$(printf '%s\n' "$lu" | awk '$2 ~ /^_NET_WM_ICON/ { print $3 }'); h=$(printf '%s\n' "$lu" | awk '$2 ~ /^_NET_WM_ICON/ { print $4 }')
case "$l$h" in ''|*[!0-9]*)
    echo "ECHEC : $NOM ne pose aucune icône sur sa fenêtre (propriété _NET_WM_ICON absente ; lu : « $lu ») — le gestionnaire de fenêtres montre la sienne"; exit 1 ;;
esac
# Le logo du dépôt, à la taille de l'icône posée (les ports ont tous le même).
REF="$ICI/../sermo-backend-qt6/data/icons/hicolor/${l}x${h}/apps/qt6sermo.png"
[ -s "$REF" ] || { echo "ECHEC : $NOM pose une icône de $l × $h, taille que le logo du dépôt n'a pas — ce n'est pas le logo"; exit 1; }
# La propriété : largeur, hauteur, puis un pixel alpha-rouge-vert-bleu par nombre.
python3 -I - "$T/icone.txt" "$T/posee.png" <<'PY' || { echo "ECHEC DU TEMOIN : la propriété _NET_WM_ICON de $NOM ne se relit pas en image"; exit 1; }
import re, struct, sys, zlib
n = [int(x) for x in re.findall(r"-?\d+", open(sys.argv[1]).read().split("=", 1)[1])]
w, h = n[0], n[1]
px = n[2:2 + w * h]
if len(px) != w * h: sys.exit(1)
brut = b"".join(b"\x00" + b"".join(struct.pack("BBBB", (p >> 16) & 255, (p >> 8) & 255, p & 255, (p >> 24) & 255)
                                    for p in px[y * w:(y + 1) * w]) for y in range(h))
def bloc(nom, d): return struct.pack(">I", len(d)) + nom + d + struct.pack(">I", zlib.crc32(nom + d) & 0xffffffff)
open(sys.argv[2], "wb").write(b"\x89PNG\r\n\x1a\n" + bloc(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                              + bloc(b"IDAT", zlib.compress(brut)) + bloc(b"IEND", b""))
PY
# Sur fond blanc toutes les deux : les pixels transparents n'ont pas de teinte.
convert "$T/posee.png" -background white -alpha remove -alpha off "$T/posee-blanc.png"
convert "$REF"         -background white -alpha remove -alpha off "$T/logo-blanc.png"
e=$("$ECART" "$T/posee-blanc.png" "$T/logo-blanc.png")
tolere=$(( l * h / 50 ))      # 2 % des pixels : arrondis de mise à l'échelle ou de prémultiplication
[ -n "${GARDE_GARDER:-}" ] && cp "$T/posee.png" "$GARDE_GARDER/icone-$NOM.png" 2>/dev/null
{ [ "$e" != x ] && [ "$e" -le "$tolere" ]; } \
    || { echo "ECHEC : l'icône de $l × $h posée par $NOM n'est pas le logo ($e pixels diffèrent, $tolere tolérés) — une autre icône, du thème ou d'un ancien paquet, a pris sa place"; exit 1; }
echo "OK : $NOM pose le logo sur sa fenêtre ($l × $h, $e pixel(s) d'écart avec le logo du dépôt)"
