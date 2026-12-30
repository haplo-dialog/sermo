#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_forme_metron.sh — haplo-dialog — 2026
#
# <hbox render="shape"> ou <vbox render="shape"> autour de 3 à 12 <levelbar> :
# les jauges sont dessinées en UNE forme libre, un axe par jauge ramené à sa
# propre étendue, quand la bibliothèque libmetron-rendu est là ; sinon elles
# restent des barres.
#
# Ce que la garde exige :
# 1. Les VALEURS sont les mêmes dans les trois cas : avec la bibliothèque, sans
#    elle (SERMO_NO_METRON=1), et sans l'attribut.
# 2. Sans la bibliothèque, l'image est celle des barres, au pixel près.
# 3. Avec la bibliothèque, l'image n'est pas celle des barres, et elle change
#    quand une valeur change.
# 4. Près du minimum, la forme ne saute pas : de 0 à 1 sur 100, l'image bouge à
#    peine (elle bouge nettement de 0 à 20, c'est le témoin). Cette partie ne
#    prouve PAS le plancher de sermo_metron_forme.h : essayé le 2026-12-26, le
#    plancher mis à zéro la laisse verte — le lissage entre axes voisins suffit
#    à garder le contour fermé tant qu'un axe proche n'est pas au minimum.
# 5. Ce qui ne peut pas être une forme reste en barres : deux jauges seulement,
#    ou un contenu qui n'est pas une jauge.
# 6. shape-echoes= : les formes précédentes restent visibles derrière la forme
#    courante. À l'ouverture, où il n'y a qu'un relevé, l'attribut ne change
#    rien. EN DIRECT, un minuteur fait descendre les QUATRE axes ensemble, par
#    paliers (80, 60, 40, puis 20 pour de bon) : arrivée à 20, la fenêtre avec
#    échos montre en plus les trois formes d'avant, bien plus grandes que la
#    forme courante ; la fenêtre sans échos non. Un shape-echoes illisible est
#    dit, et ne donne aucun écho.
#    Quatre axes dans le même tour, et non un seul : un port qui prendrait un
#    relevé à CHAQUE jauge changée garderait en mémoire les états intermédiaires
#    du dernier tour (trois axes à 40 et un à 20…), collés à la forme courante,
#    au lieu des formes d'avant. C'était le cas de qt6 et efl1 jusqu'au
#    2026-12-27, vu à l'œil, et la garde à un seul axe ne le voyait pas.
#
# TÉMOINS : la bibliothèque est réellement chargeable (parties 3, 4 et 6) ; le
# minuteur a réellement rejoué refresh assez de fois (partie 6).
# Usage : garde_forme_metron.sh <gtk3sermo|gtk4sermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil, binaire ou bibliothèque manquant (mesuré à moitié)
set -u
BIN="${1:?usage: garde_forme_metron.sh /chemin/vers/binaire}"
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

jauges() {   # jauges <a> <b> <c> <d> : quatre axes, dont un d'étendue 20..90 et un de 0..1000
    printf '<levelbar range-max="100"><variable>A</variable><default>%s</default></levelbar><levelbar range-max="100"><variable>B</variable><default>%s</default></levelbar><levelbar range-min="20" range-max="90"><variable>C</variable><default>%s</default></levelbar><levelbar range-max="1000"><variable>D</variable><default>%s</default></levelbar>' \
        "$1" "$2" "$3" "$4"
}
xml() {      # xml <attribut de la boîte ou rien> <contenu> <fin>
    printf '<window default-width="340"><vbox><hbox%s>%s</hbox>%s</vbox></window>' "${1:+ $1}" "$2" "$3"
}
TIMER='<timer visible="false"><variable>T</variable><action>exit:fin</action></timer>'
valeurs() {  # valeurs <attribut ou rien> [VAR=val…] : A, B, C, D sur une ligne
    local attribut="$1"; shift
    GARDE_F=$(xml "$attribut" "$(jauges 30 80 55 400)" "$TIMER"); export GARDE_F
    ( cd "$T" && env "${ENV_FENETRE[@]}" "$@" xvfb-run -a timeout 25 "$BIN" --program=GARDE_F 2>/dev/null ) | grep -E '^[ABCD]=' | LC_ALL=C sort | tr '\n' ' '
}
image() {    # image <fichier.png> <attribut ou rien> <contenu> [VAR=val…]
    local f="$1" attribut="$2" contenu="$3"; shift 3
    GARDE_F=$(xml "$attribut" "$contenu" '<button ok></button>'); export GARDE_F
    ( cd "$T" && env "${ENV_IMAGE[@]}" "$@" xvfb-run -a timeout 30 "$BIN" --program=GARDE_F --render-png="$f" ) >/dev/null 2>&1
    [ -s "$f" ]
}
ecart() {    # ecart <a.png> <b.png> : pixels qui diffèrent (« x » si la comparaison échoue, tailles différentes comprises)
    "$ECART" "$1" "$2"
}
FORME='render="shape"'

# --- 1. Les valeurs ne dépendent pas du dessin ------------------------------
sans_attribut=$(valeurs '' SERMO_TEMOIN=1)
[ "$sans_attribut" = 'A="30" B="80" C="55" D="400" ' ] || { echo "ECHEC DU TEMOIN : les jauges ordinaires rendent [$sans_attribut]"; exit 1; }
avec=$(valeurs "$FORME" SERMO_TEMOIN=1); sans_lib=$(valeurs "$FORME" SERMO_NO_METRON=1)
[ "$avec" = "$sans_attribut" ] && [ "$sans_lib" = "$sans_attribut" ] \
    || { echo "ECHEC : les valeurs dépendent du dessin — avec render=\"shape\" [$avec], sans la bibliothèque [$sans_lib], sans l'attribut [$sans_attribut]"; E=1; }

# --- 2. Sans la bibliothèque : les barres, au pixel près --------------------
image "$T/barres.png" '' "$(jauges 30 80 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image des barres"; exit 1; }
image "$T/repli.png" "$FORME" "$(jauges 30 80 55 400)" SERMO_NO_METRON=1 || { echo "ECHEC : pas d'image avec render=\"shape\" et SERMO_NO_METRON=1"; exit 1; }
n=$(ecart "$T/barres.png" "$T/repli.png")
[ "$n" = 0 ] || { echo "ECHEC : sans la bibliothèque, render=\"shape\" ne rend pas les barres ($n pixels diffèrent)"; E=1; }

# --- 3. Avec la bibliothèque : une forme, et elle suit ses valeurs ----------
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
if ! metron_la metron_forme_dessiner; then
    [ "$E" -eq 0 ] || exit 1
    echo "À MOITIÉ : valeurs identiques et repli sur les barres tiennent ; libmetron-rendu.so.0 (forme libre) absente de ce poste — la forme n'est PAS mesurée"
    exit 2
fi
# Seuils en pixels réellement comptés (tests/outils/ecart-pixels.sh), recalés le
# 2026-12-26 à moins de la moitié du plus petit compte mesuré sur gtk3 et gtk4.
SEUIL=1000   # une forme, ses repères et sa légende couvrent des milliers de pixels
image "$T/forme.png"  "$FORME" "$(jauges 30 80 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la forme"; exit 1; }
image "$T/forme2.png" "$FORME" "$(jauges 90 20 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la seconde forme"; exit 1; }
a=$(ecart "$T/barres.png" "$T/forme.png")
{ [ "$a" = x ] || [ "$a" -ge "$SEUIL" ]; } \
    || { echo "ECHEC : avec la bibliothèque, render=\"shape\" rend la même image que les barres ($a pixels diffèrent, seuil $SEUIL)"; E=1; }
m=$(ecart "$T/forme.png" "$T/forme2.png")
{ [ "$m" != x ] && [ "$m" -ge 2000 ]; } \
    || { echo "ECHEC : la forme ne suit pas ses valeurs : de 30/80 à 90/20 sur les deux premiers axes, $m pixels changent (seuil 2000 ; mesuré : 4667 sur gtk3, 4381 sur gtk4)"; E=1; }

# --- 4. Près du minimum, la forme ne saute pas -------------------------------
image "$T/zero.png" "$FORME" "$(jauges 0 0 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la forme à deux axes au minimum"; exit 1; }
image "$T/un.png"   "$FORME" "$(jauges 1 1 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la forme à deux axes à 1"; exit 1; }
image "$T/vingt.png" "$FORME" "$(jauges 20 20 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la forme à deux axes à 20"; exit 1; }
z=$(ecart "$T/zero.png" "$T/un.png"); temoin=$(ecart "$T/zero.png" "$T/vingt.png")
# Seuils relatifs : gtk4 dessine la même forme avec moins de pixels que gtk3.
{ [ "$temoin" != x ] && [ "$temoin" -ge 500 ]; } \
    || { echo "ECHEC DU TEMOIN : de 0 à 20 sur deux axes, la forme ne bouge pas ($temoin pixels) — la partie 4 ne mesure rien"; exit 1; }
{ [ "$z" != x ] && [ $((z * 3)) -le "$temoin" ]; } \
    || { echo "ECHEC : de 0 à 1 sur deux axes, $z pixels changent, contre $temoin de 0 à 20 (le tiers au plus attendu) — la forme saute quand une jauge quitte son minimum"; E=1; }

# --- 5. Ce qui ne peut pas être une forme reste en barres --------------------
DEUX='<levelbar range-max="100"><variable>A</variable><default>30</default></levelbar><levelbar range-max="100"><variable>B</variable><default>80</default></levelbar>'
image "$T/barres-deux.png" ''       "$DEUX" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image de deux barres"; exit 1; }
image "$T/refus-deux.png" "$FORME"  "$DEUX" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image du refus (deux jauges)"; exit 1; }
r=$(ecart "$T/barres-deux.png" "$T/refus-deux.png")
[ "$r" = 0 ] || { echo "ECHEC : deux jauges seulement sont quand même mises en forme ($r pixels d'écart avec les barres)"; E=1; }
MELANGE="$(jauges 30 80 55 400)<checkbox><label>x</label><variable>K</variable></checkbox>"
image "$T/barres-mel.png" ''      "$MELANGE" SERMO_TEMOIN=1 || { echo "ECHEC DU TEMOIN : pas d'image du contenu mêlé"; exit 1; }
image "$T/refus-mel.png" "$FORME" "$MELANGE" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image du refus (contenu mêlé)"; exit 1; }
r=$(ecart "$T/barres-mel.png" "$T/refus-mel.png")
[ "$r" = 0 ] || { echo "ECHEC : une boîte qui contient autre chose que des jauges est quand même mise en forme ($r pixels d'écart)"; E=1; }

# --- 6. Les échos ------------------------------------------------------------
ECHOS='render="shape" shape-echoes="3"'
e=$(valeurs "$ECHOS" SERMO_TEMOIN=1)
[ "$e" = "$sans_attribut" ] || { echo "ECHEC : avec shape-echoes, les valeurs deviennent [$e] au lieu de [$sans_attribut]"; E=1; }
image "$T/echos-ouverture.png" "$ECHOS" "$(jauges 30 80 55 400)" SERMO_TEMOIN=1 || { echo "ECHEC : pas d'image de la forme avec shape-echoes"; exit 1; }
o=$(ecart "$T/forme.png" "$T/echos-ouverture.png")
[ "$o" = 0 ] || { echo "ECHEC : à l'ouverture, avec un seul relevé, shape-echoes change déjà l'image ($o pixels)"; E=1; }
GARDE_F=$(xml 'render="shape" shape-echoes="beaucoup"' "$(jauges 30 80 55 400)" '<button ok></button>'); export GARDE_F
( cd "$T" && env "${ENV_IMAGE[@]}" SERMO_TEMOIN=1 xvfb-run -a timeout 30 "$BIN" --program=GARDE_F --render-png="$T/echos-illisible.png" ) >/dev/null 2>"$T/erreurs.txt"
grep -q 'shape-echoes' "$T/erreurs.txt" || { echo "ECHEC : shape-echoes=\"beaucoup\" est accepté sans un mot"; E=1; }
cat > "$T/paliers.sh" <<'FIN'
#!/bin/sh
n=$( [ -f "$1" ] && cat "$1" || echo 0 ); n=$((n + 1)); echo "$n" > "$1"
case "$n" in 1) echo 80 ;; 2) echo 60 ;; 3) echo 40 ;; *) echo 20 ;; esac
FIN
direct() {   # direct <attributs de la boîte> <nom> : fenêtre réelle, minuteur de 200 ms, capture après 4 s
    local attribut="$1" nom="$2"
    rm -f "$T/n-$nom" "$T/n-$nom"-?
    # Les QUATRE jauges descendent ensemble, chacune par sa commande, toutes
    # rejouées dans le même tour du minuteur.
    GARDE_F=$(printf '<window default-width="340"><vbox><hbox %s><levelbar range-max="100"><variable>A</variable><input>sh paliers.sh n-%s</input></levelbar><levelbar range-max="100"><variable>B</variable><input>sh paliers.sh n-%s-b</input></levelbar><levelbar range-max="100"><variable>C</variable><input>sh paliers.sh n-%s-c</input></levelbar><levelbar range-max="100"><variable>D</variable><input>sh paliers.sh n-%s-d</input></levelbar></hbox><timer visible="false" milliseconds="true" interval="200"><variable>T</variable><action>refresh:A</action><action>refresh:B</action><action>refresh:C</action><action>refresh:D</action></timer></vbox></window>' "$attribut" "$nom" "$nom" "$nom" "$nom")
    export GARDE_F GARDE_BIN="$BIN" GARDE_PNG="$T/direct-$nom.png"
    ( cd "$T" && env "${ENV_FENETRE[@]}" xvfb-run -a timeout 40 sh -c '
        "$GARDE_BIN" --program=GARDE_F >/dev/null 2>&1 &
        p=$!
        timeout 4 tail -f /dev/null
        import -window root "$GARDE_PNG"
        kill "$p" 2>/dev/null; wait "$p" 2>/dev/null
        exit 0' ) >/dev/null 2>&1
    [ -s "$T/direct-$nom.png" ]
}
# TÉMOIN de la capture : une image d'une seule couleur n'a rien montré. Sur efl1
# c'est le cas — la capture d'une fenêtre EFL sous Xvfb est noire, même pour une
# barre ordinaire, avec « import » sur la racine comme sur la fenêtre (mesuré le
# 2026-12-26). La partie en direct y est alors dite NON JOUÉE, jamais verte.
capture_vide() {   # capture_vide <fichier.png> : vrai si l'image n'a qu'une couleur
    [ "$(identify -format '%k' "$1" 2>/dev/null)" = 1 ]
}
DIRECT_NON_JOUE=""
direct 'render="shape"'                  sans || { echo "ECHEC : pas de capture de la forme en direct, sans échos"; exit 1; }
direct 'render="shape" shape-echoes="3"' avec || { echo "ECHEC : pas de capture de la forme en direct, avec échos"; exit 1; }
direct 'render="shape" shape-echoes="3"' bis  || { echo "ECHEC : pas de seconde capture avec échos"; exit 1; }
if capture_vide "$T/direct-sans.png" || capture_vide "$T/direct-avec.png"; then
    case "$(basename -- "$BIN")" in
        efl1sermo) DIRECT_NON_JOUE=1 ;;
        *) echo "ECHEC DU TEMOIN : la capture de la fenêtre est d'une seule couleur — la partie en direct n'a rien vu"; exit 1 ;;
    esac
fi
for nom in sans avec bis; do
    tours=$(cat "$T/n-$nom" 2>/dev/null || echo 0); case "$tours" in ''|*[!0-9]*) tours=0 ;; esac
    [ "$tours" -ge 8 ] || { echo "ECHEC DU TEMOIN : essai « $nom », le minuteur n'a rejoué refresh que $tours fois en 4 s — les échos ne sont pas mesurés"; exit 1; }
done
# Un écho est un trait fin et pâle : seuil de différence à 3 % au lieu de 10 %.
ecart_fin() {
    "$ECART" "$1" "$2" 3%
}
# Témoin : deux essais identiques donnent la même image — la capture est stable.
stable=$(ecart_fin "$T/direct-avec.png" "$T/direct-bis.png")
{ [ -n "$DIRECT_NON_JOUE" ] || { [ "$stable" != x ] && [ "$stable" -le 20 ]; }; } \
    || { echo "ECHEC DU TEMOIN : deux essais identiques avec échos diffèrent de $stable pixels — la capture en direct n'est pas stable, les échos ne sont pas mesurés"; exit 1; }
# Mesuré le 2026-12-27 : 992 à 1 215 pixels sur les ports justes (gtk3, gtk4,
# fltk1, sdl3, lvgl) ; 209 sur le qt6 d'alors, qui gardait les états
# intermédiaires du dernier tour. Seuil entre les deux.
SEUIL_ECHOS=600
q=$(ecart_fin "$T/direct-sans.png" "$T/direct-avec.png")
{ [ -n "$DIRECT_NON_JOUE" ] || { [ "$q" != x ] && [ "$q" -ge "$SEUIL_ECHOS" ]; }; } \
    || { echo "ECHEC : arrivée à 20 par paliers, la forme avec shape-echoes=\"3\" est la même image que sans ($q pixels diffèrent, seuil $SEUIL_ECHOS) — les échos ne sont pas dessinés"; E=1; }
[ -n "${GARDE_GARDER:-}" ] && cp "$T"/*.png "$GARDE_GARDER"/ 2>/dev/null
[ "$E" -eq 0 ] || exit 1
if [ -n "$DIRECT_NON_JOUE" ]; then
    echo "valeurs identiques dans les trois cas ; sans la bibliothèque, les barres au pixel près ; avec elle, une forme (écart avec les barres : $a) qui suit ses valeurs ($m pixels) ; près du minimum, pas de saut ($z pixels de 0 à 1, $temoin de 0 à 20) ; deux jauges ou contenu mêlé : les barres ; échos : rien à l'ouverture"
    echo "OK sauf en direct, NON JOUÉ sur efl1 : la capture d'une fenêtre EFL sous Xvfb est noire ($tours refresh ont bien eu lieu) — les échos et le redessin de la boîte après refresh ne sont pas mesurés sur ce port"
    exit 0
fi
echo "OK : valeurs identiques dans les trois cas ; sans la bibliothèque, les barres au pixel près ; avec elle, une forme (écart avec les barres : $a) qui suit ses valeurs ($m pixels) ; près du minimum, pas de saut ($z pixels de 0 à 1, $temoin de 0 à 20) ; deux jauges ou contenu mêlé : les barres ; échos : rien à l'ouverture, $q pixels de plus après $tours refresh (deux essais identiques : $stable)"
