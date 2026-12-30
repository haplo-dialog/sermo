#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_lanceur_comportement.sh — haplo-dialog — 2026 — GPL-2.0-or-later
#
# Le lanceur des cas de comportement (tests/comportement/run.sh) compare les
# valeurs affichées à celles de l'étalon. Jusqu'à la 3.4.0 il ne regardait le
# code de sortie que pour le délai dépassé (124) : un programme qui affichait
# les bonnes valeurs puis s'arrêtait sur une assertion ou une erreur mémoire
# passait au vert. Un banc qui laisse passer cela ne prouve pas grand-chose.
#
# Ce que la garde tient, avec un faux programme aussi strict que le vrai (il
# APPELLE le vrai, rend ses valeurs telles quelles, et ne change que la fin) :
#   1. le vrai programme : parité (témoin — sans lui, le reste ne dit rien) ;
#   2. le même, qui sort par 134 après avoir tout affiché : refusé, cas par cas ;
#   3. le même, qui sort par 1 : refusé aussi.
#
# Usage : garde_lanceur_comportement.sh <htmlsermo|ncursessermo>   (ports sans écran)
# Codes : 0 = tient · 1 = défaut · 2 = binaire ou outil manquant
set -u
export LC_ALL=C
BIN="${1:?usage: garde_lanceur_comportement.sh /chemin/vers/htmlsermo}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
NOM=$(basename -- "$BIN")
case "$NOM" in htmlsermo|ncursessermo) ;; *) echo "port sans écran attendu (htmlsermo ou ncursessermo), reçu : $NOM" >&2; exit 2 ;; esac
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
LANCEUR="$RACINE/tests/comportement/run.sh"
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0

# Trois cas suffisent : le lanceur est le même pour tous.
CAS_SRC="$RACINE/sermo-backend-qt6/tests/comportement/cas"
mkdir -p "$T/cas"
for c in 01-checkbox 02-radiobutton 03-togglebutton; do
    cp "$CAS_SRC/$c.xml" "$CAS_SRC/$c.attendu" "$T/cas/" || { echo "cas introuvable : $c" >&2; exit 2; }
done

faux() {     # faux <code> : un programme du même nom qui appelle le vrai puis sort par <code>
    mkdir -p "$T/faux-$1"
    printf '#!/bin/sh\n"%s" "$@"\nexit %s\n' "$BIN" "$1" > "$T/faux-$1/$NOM"
    chmod +x "$T/faux-$1/$NOM"
}
jouer() {    # jouer <binaire> : code du lanceur ; sa sortie dans $T/sortie.txt
    CAS="$T/cas" TIMEOUT=30 sh "$LANCEUR" "$1" > "$T/sortie.txt" 2>&1
}

jouer "$BIN"; rc=$?
[ "$rc" -eq 0 ] && grep -q '^3 cas · 3 au vert' "$T/sortie.txt" \
    || { echo "ECHEC DU TEMOIN : le vrai $NOM n'est pas à parité sur les trois cas (code $rc) : $(tail -1 "$T/sortie.txt")"; exit 1; }

for code in 134 1; do
    faux "$code"
    jouer "$T/faux-$code/$NOM"; rc=$?
    [ "$rc" -ne 0 ] || { echo "ECHEC : un programme qui affiche les bonnes valeurs puis sort par $code est accepté (parité annoncée)"; E=1; }
    n=$(grep -c '^PLANTÉ' "$T/sortie.txt")
    [ "$n" -eq 3 ] || { echo "ECHEC : sortie par $code — $n cas refusés sur 3 : $(tail -2 "$T/sortie.txt" | tr '\n' ' ')"; E=1; }
    grep -q '· 0 au vert ·' "$T/sortie.txt" || { echo "ECHEC : sortie par $code — des cas restent comptés au vert : $(grep ' cas · ' "$T/sortie.txt")"; E=1; }
done

[ "$E" -eq 0 ] || exit 1
echo "OK : le vrai $NOM est à parité ; le même qui sort par 134 ou par 1 après avoir tout affiché est refusé, cas par cas"
