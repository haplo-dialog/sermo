#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_calendrier_jour.sh — haplo-dialog — 2026
#
# <calendar day= month= year=> rend la même date quel que soit le jour où le
# dialogue est lancé.
#
# POURQUOI
#
# Sans <default>, un calendrier part de la date du jour. Les trois attributs
# étaient appliqués un à un : un 29, 30 ou 31, day="3" month="1" year="2025"
# rendait le 3 DÉCEMBRE 2025, parce que « février » était refusé (le 29 février
# 2025 n'existe pas) avant que le jour soit lu. Le cas de comportement 91 le
# mesure, mais à la date où le banc tourne : vert du 1er au 28, rouge ensuite.
# Trouvé le 2026-12-29, sur les neuf ports, dans une version publiée (3.3.0).
# Une première correction, le 2026-11-15, avait le même défaut : elle avait
# été essayée un 15.
#
# CE QUI EST MESURÉ
#
# Le cas 91, tel qu'il est dans le corpus, joué par le lanceur de comportement
# avec l'horloge avancée ou reculée (faketime) : un 15, un 28, un 29, un 30, un
# 31 janvier, un 31 mars, un 29 février. Toutes les dates doivent donner la
# parité avec l'étalon.
#
# Usage : garde_calendrier_jour.sh <binaire>
# Codes : 0 conforme · 1 écart · 77 faketime absent, rien mesuré.
set -u
BIN="${1:?usage: garde_calendrier_jour.sh <binaire>}"
[[ -x "$BIN" ]] || { echo "binaire absent : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CORPUS="$RACINE/sermo-backend-qt6/tests/comportement/cas"
command -v faketime >/dev/null || { echo "IGNORÉ : faketime absent, le jour ne peut pas être changé" >&2; exit 77; }
[[ -f "$CORPUS/91-calendar-attributs.xml" && -f "$CORPUS/91-calendar-attributs.attendu" ]] \
    || { echo "cas 91 introuvable dans $CORPUS" >&2; exit 2; }
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
mkdir "$T/cas" && cp "$CORPUS"/91-calendar-attributs.* "$T/cas/"

# Témoin : faketime agit-il sur ce binaire ? Un calendrier sans attribut ni
# <default> rend la date du jour : elle doit être celle qu'on impose.
E=0; vus=""
for jour in 2026-01-15 2026-01-28 2026-01-29 2026-01-30 2026-01-31 2026-03-31 2028-02-29; do
    CAS="$T/cas" TIMEOUT=60 faketime "$jour 12:00:00" sh "$RACINE/tests/comportement/run.sh" "$BIN" > "$T/sortie-$jour.txt" 2>&1
    rc=$?
    if [ "$rc" -eq 0 ] && grep -q '^ok ' "$T/sortie-$jour.txt"; then
        vus="$vus ${jour#*-}"
    else
        echo "ECHEC : lancé un $jour, le cas 91 ne rend pas les dates de l'étalon :"
        grep -A3 '^ÉCART\|^BLOQU\|^PLANT' "$T/sortie-$jour.txt" | sed 's/^/    /' | head -6
        E=1
    fi
done
# Le témoin : l'horloge imposée est bien celle que voit le programme.
cat > "$T/jour.xml" <<'XML'
<window><vbox><calendar><variable>J</variable></calendar><timer visible="false"><variable>_T</variable><action>exit:fin</action></timer></vbox></window>
XML
mkdir "$T/temoin" && cp "$T/jour.xml" "$T/temoin/01-jour.xml" && printf 'J="2031-07-09"\n_T="true"\n' > "$T/temoin/01-jour.attendu"
CAS="$T/temoin" TIMEOUT=60 faketime "2031-07-09 12:00:00" sh "$RACINE/tests/comportement/run.sh" "$BIN" > "$T/temoin.txt" 2>&1 \
    || { echo "ECHEC DU TEMOIN : avec l'horloge au 2031-07-09, un calendrier nu ne rend pas cette date — faketime n'agit pas sur ce binaire, la mesure ne prouve rien"
         grep -A2 '^ÉCART' "$T/temoin.txt" | sed 's/^/    /' | head -4; E=1; }
[ "$E" -eq 0 ] || exit 1
echo "OK : le cas 91 rend les mêmes dates lancé à sept jours différents ($(echo $vus)) ; témoin vu (l'horloge imposée est celle du programme)"
