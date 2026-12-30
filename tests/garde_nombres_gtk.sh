#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_nombres_gtk.sh — haplo-dialog — 2026
#
# Les nombres d'une échelle et d'un compteur, sur les ports GTK.
#
# 1. Un grand nombre sort EN ENTIER. Le tampon d'écriture faisait 32 octets :
#    2 puissance 200 (61 chiffres) sortait coupé à 31 caractères, sans
#    avertissement — une valeur fausse de trente ordres de grandeur.
# 2. save: garde ses seize décimales (digits="16"), sur les deux échelles et
#    le compteur, comme l'étalon gtk3.
# 3. save: écrit comme la sortie des variables. Jusqu'à la 3.3.0, save: suivait
#    la langue : sous fr_FR il écrivait « 2,50 », et le même programme, relisant
#    ce fichier par <input file>, s'arrêtait à la virgule et rendait « 2.00 ».
#    Un dialogue ne relisait donc pas ce qu'il venait d'enregistrer.
#
# Ports GTK seulement : une échelle porte ici n'importe quel nombre. Sur
# d'autres ports le curseur natif est un entier et ne tient pas une telle
# étendue ; le banc de comportement (cas 96 et 97) y joue les compteurs.
# La partie 3 demande une langue à virgule décimale ; sans elle, la garde le
# DIT et ne rend pas 0.
# Usage : garde_nombres_gtk.sh <gtk3sermo|gtk4sermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou langue manquant (rien de mesuré, ou mesuré à moitié)
set -u
BIN="${1:?usage: garde_nombres_gtk.sh /chemin/vers/binaire}"
[ -x "$BIN" ] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
command -v xvfb-run >/dev/null || { echo "outil manquant : xvfb-run" >&2; exit 2; }
BIN=$(CDPATH= cd -- "$(dirname -- "$BIN")" && pwd)/$(basename -- "$BIN")
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
cd "$T" || exit 2
G=1606938044258990275541962092341162602522202993782792835301376   # 2 puissance 200 : exact en double, 61 chiffres
E=0   # un échec n'en cache pas un autre : toutes les parties sont jouées

# Comparaisons EXACTES. « $(cat f) » efface les sauts de ligne finaux et
# « grep -x 'H="2.50"' » prend le point pour « n'importe quel caractère », donc
# accepte « 2,50 » : ni l'un ni l'autre ici.
fichier_vaut() {  # fichier_vaut <fichier> <contenu attendu, octet pour octet>
    [ -f "$1" ] && printf '%s' "$2" | cmp -s - "$1"
}
sortie_dit() {    # sortie_dit <ligne entière attendue>
    grep -qxF -- "$1" sortie
}
montre() { [ -f "$1" ] && od -An -c "$1" | tr -s ' \n' ' ' || printf '(absent)'; }
lance() {         # lance <langue> : joue $MAIN_DIALOG, rend le code du dialogue
    LC_ALL=$1 GSK_RENDERER=cairo GTK_A11Y=none xvfb-run -a timeout 25 "$BIN" --program=MAIN_DIALOG >sortie 2>err
}

# --- 1. Grand nombre, sous la langue C -----------------------------------
export MAIN_DIALOG="<window><vbox>
<hscale range-min=\"0\" range-max=\"1e70\" digits=\"2\"><variable>HG</variable><default>$G</default><output file>hg.txt</output></hscale>
<vscale range-min=\"0\" range-max=\"1e70\" digits=\"1\"><variable>VG</variable><default>$G</default><output file>vg.txt</output></vscale>
<spinbutton range-min=\"0\" range-max=\"1e70\" digits=\"2\"><variable>SG</variable><default>$G</default><output file>sg.txt</output></spinbutton>
<timer visible=\"false\"><variable>T</variable><action>save:HG</action><action>save:VG</action><action>save:SG</action><action>exit:fin</action></timer></vbox></window>"
lance C; rc=$?
[ "$rc" -eq 0 ] || { echo "ECHEC : le dialogue s'est arrêté avec le code $rc"; exit 1; }
for l in "HG=\"$G.00\"" "VG=\"$G.0\"" "SG=\"$G.00\""; do
    sortie_dit "$l" || { echo "ECHEC : grand nombre coupé — ${l%%=*} rend [$(grep "^${l%%=*}=" sortie)]"; E=1; }
done
fichier_vaut hg.txt "$G.00" && fichier_vaut vg.txt "$G.0" && fichier_vaut sg.txt "$G.00" \
    || { echo "ECHEC : save: du grand nombre a écrit [$(montre hg.txt)] [$(montre vg.txt)] [$(montre sg.txt)]"; E=1; }

# --- 2. Seize décimales dans save:, sous la langue C ----------------------
export MAIN_DIALOG='<window><vbox>
<hscale range-min="0" range-max="10" digits="16"><variable>H</variable><default>2.5</default><output file>h16.txt</output></hscale>
<vscale range-min="0" range-max="10" digits="16"><variable>V</variable><default>3.5</default><output file>v16.txt</output></vscale>
<spinbutton range-min="0" range-max="10" digits="16"><variable>S</variable><default>4.25</default><output file>s16.txt</output></spinbutton>
<timer visible="false"><variable>T</variable><action>save:H</action><action>save:V</action><action>save:S</action><action>exit:fin</action></timer></vbox></window>'
lance C; rc=$?
[ "$rc" -eq 0 ] || { echo "ECHEC : le dialogue à seize décimales s'est arrêté avec le code $rc"; exit 1; }
fichier_vaut h16.txt "2.5000000000000000" && fichier_vaut v16.txt "3.5000000000000000" && fichier_vaut s16.txt "4.2500000000000000" \
    || { echo "ECHEC : save: à digits=16 a écrit [$(montre h16.txt)] [$(montre v16.txt)] [$(montre s16.txt)] ; seize décimales attendues, sans saut de ligne"; E=1; }

# --- 3. Enregistrer puis relire, sous une langue à virgule ----------------
LANGUE=""
for l in fr_FR.UTF-8 fr_FR.utf8 de_DE.UTF-8 de_DE.utf8; do
    locale -a 2>/dev/null | grep -qixF "$l" && { LANGUE="$l"; break; }
done
# Témoin : cette langue écrit bien une virgule. Sinon la garde passerait au
# vert sans rien prouver.
if [ -z "$LANGUE" ] || [ "$(LC_ALL=$LANGUE locale decimal_point 2>/dev/null)" != "," ]; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : grand nombre entier et seize décimales tiennent ; aucune langue à virgule décimale installée (fr_FR, de_DE) — save: sous une telle langue n'est PAS mesuré"
    exit 2
fi
# Chaque lecteur part d'une AUTRE valeur (1) : s'il ne relit rien, il le montre.
# La <levelbar> n'a de save: que sur gtk4 (l'étalon gtk3 dit « non disponible »).
NIVEAU=""; NIVEAU_ACTIONS=""
case "$(basename "$BIN")" in gtk4*)
    NIVEAU='<levelbar range-min="0" range-max="1"><variable>L</variable><default>0.5</default><output file>l.txt</output></levelbar>
<levelbar range-min="0" range-max="1"><variable>LR</variable><default>1</default><input file>l.txt</input></levelbar>'
    NIVEAU_ACTIONS='<action>save:L</action><action>refresh:LR</action>' ;;
esac
export MAIN_DIALOG="<window><vbox>
<hscale range-min=\"0\" range-max=\"10\" digits=\"2\"><variable>H</variable><default>2.5</default><output file>h.txt</output></hscale>
<vscale range-min=\"0\" range-max=\"10\" digits=\"1\"><variable>V</variable><default>3.5</default><output file>v.txt</output></vscale>
<spinbutton range-min=\"0\" range-max=\"10\" digits=\"2\"><variable>S</variable><default>4.25</default><output file>s.txt</output></spinbutton>
<hscale range-min=\"0\" range-max=\"10\" digits=\"2\"><variable>HR</variable><default>1</default><input file>h.txt</input></hscale>
<vscale range-min=\"0\" range-max=\"10\" digits=\"1\"><variable>VR</variable><default>1</default><input file>v.txt</input></vscale>
<spinbutton range-min=\"0\" range-max=\"10\" digits=\"2\"><variable>SR</variable><default>1</default><input file>s.txt</input></spinbutton>
$NIVEAU
<timer visible=\"false\"><variable>T</variable><action>save:H</action><action>save:V</action><action>save:S</action><action>refresh:HR</action><action>refresh:VR</action><action>refresh:SR</action>$NIVEAU_ACTIONS<action>exit:fin</action></timer></vbox></window>"
lance "$LANGUE"; rc=$?
[ "$rc" -eq 0 ] || { echo "ECHEC sous $LANGUE : le dialogue s'est arrêté avec le code $rc"; exit 1; }
fichier_vaut h.txt "2.50" && fichier_vaut v.txt "3.5" && fichier_vaut s.txt "4.25" \
    || { echo "ECHEC sous $LANGUE : save: a écrit [$(montre h.txt)] [$(montre v.txt)] [$(montre s.txt)] ; « 2.50 », « 3.5 » et « 4.25 » attendus, sans saut de ligne"; E=1; }
sortie_dit 'HR="2.50"' && sortie_dit 'VR="3.5"' && sortie_dit 'SR="4.25"' \
    || { echo "ECHEC sous $LANGUE : valeurs relues $(grep -E '^(HR|VR|SR)=' sortie | tr '\n' ' ') ; HR=\"2.50\", VR=\"3.5\" et SR=\"4.25\" attendus"; E=1; }
if [ -n "$NIVEAU" ]; then
    fichier_vaut l.txt "0.5
" && sortie_dit 'LR="0.5"' \
        || { echo "ECHEC sous $LANGUE : <levelbar> a écrit [$(montre l.txt)] et relu $(grep '^LR=' sortie) ; « 0.5 » puis un saut de ligne, et LR=\"0.5\" attendus"; E=1; }
fi
[ "$E" -eq 0 ] || exit 1
echo "OK : grand nombre entier (sortie et save:) ; seize décimales dans save: ; sous $LANGUE, save: écrit avec un point et le dialogue relit ses fichiers tels quels${NIVEAU:+ (jauge comprise)}"
