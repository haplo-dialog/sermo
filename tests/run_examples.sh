#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# run_examples.sh — exécute RÉELLEMENT chaque exemple contre un binaire donné.
#
# Le banc XML (tests/xml) vérifie que les exemples PARSENT ; le banc comportement
# (tests/comportement) compare des valeurs exportées sur 52 cas. Aucun n'OUVRE
# les 56 exemples réels (210 fichiers) (button/, playmusic/, system-tools/, …). Un backend peut
# donc parser et rester vert alors qu'un widget meurt sur un vrai exemple — c'est
# arrivé à gtk4 (<password> injoignable) et à qt6 (<togglebutton> mort au clic).
# Ce banc-ci ouvre vraiment les fenêtres de TOUS les exemples.
#
# Repris du sermo public (gtk3sermo/tests/run_examples.sh), généralisé aux
# binaires des backends sermo.
#
# Usage :  ./run_examples.sh <binaire-sermo-GUI> [repertoire_examples]
#   ex.  ./run_examples.sh ../sermo-backend-qt6/_build/qt6sermo
#
# Verdicts :
#   OK      la fenêtre s'est affichée
#   CRASH   assertion, segfault, ou « Unknown widget type »
#   SYNTAX  erreur d'analyse XML
#   NOWIN   le programme a tourné sans jamais afficher de fenêtre
#
# Backend GUI attendu (xdotool détecte une fenêtre X) ; ncurses est un backend
# terminal, hors de portée de ce banc (utiliser tests/xml + comportement).
set -uo pipefail

BIN="${1:?usage: run_examples.sh <binaire-sermo> [examples/]}"
[[ -x "$BIN" ]] || { echo "binaire introuvable ou non exécutable : $BIN" >&2; exit 2; }
BIN="$(readlink -f "$BIN")"
EXAMPLES="${2:-$(cd "$(dirname "$0")/.." && pwd)/examples}"
[[ -d "$EXAMPLES" ]] || { echo "répertoire d'exemples introuvable : $EXAMPLES" >&2; exit 2; }
# ⚠️ Toujours ABSOLU : la sonde fait « cd » dans chaque exemple puis relance le
# script par son chemin — relatif, il devient introuvable et les exemples
# sortaient « aucune fenêtre » alors que tout marchait.
EXAMPLES="$(readlink -f "$EXAMPLES")"

for t in xvfb-run xdotool timeout; do
    command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }
done

# Les exemples codent en dur le nom du binaire (GTKDIALOG=gtkdialog, gtk3sermo…).
# On détourne tous ces noms — y compris ceux des backends sermo — vers le binaire
# à tester, via le PATH.
SHIM="$(mktemp -d)"; trap 'rm -rf "$SHIM"' EXIT
for n in gtkdialog gtkdialog4 gtksermo sermo \
         gtk3sermo gtk4sermo qt6sermo fltk1sermo efl1sermo sdl3sermo ncursessermo lvglsermo \
         gtk3dialog qt6dialog fltk1dialog efl1dialog sdl3dialog; do
    # Le relais note le code de retour du BINAIRE (le script d'exemple, lui,
    # continue après et finit souvent en 0) : lu par le relevé de probe.
    printf '#!/bin/sh\n"%s" "$@"\nrc=$?\necho "$rc" >> "%s/codes"\nexit $rc\n' "$BIN" "$SHIM" > "$SHIM/$n"; chmod +x "$SHIM/$n"
done
export SERMO_CODES="$SHIM/codes"
# Sans session (conteneur de CI, root), XDG_RUNTIME_DIR manque : les exemples
# qui y posent leur message (mavlink) s'arrêteraient avant toute fenêtre.
if [[ -z "${XDG_RUNTIME_DIR:-}" ]]; then
    mkdir -m 700 "$SHIM/run"; export XDG_RUNTIME_DIR="$SHIM/run"
fi
export PATH="$SHIM:$PATH"
# Le nom du port testé, pour les exemples qui en dépendent : les exemples glade
# choisissent leur fichier GtkBuilder (GTK 3 ou GTK 4) d'après GTKDIALOG.
export GTKDIALOG="$(basename "$BIN")"
PORT="${GTKDIALOG%sermo}"
export GSK_RENDERER="${GSK_RENDERER:-cairo}"
# Plateformes offscreen des backends neutres (qt6/efl1/sdl3) : sans display réel,
# le binaire s'ouvre quand même ; xvfb-run leur en donne un de toute façon.
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-xcb}"
# efl1 : moteur logiciel imposé (s'il n'est pas déjà choisi). Sous Xvfb chargé,
# Elementary choisit parfois le moteur opengl_x11, qui échoue faute de DRI3 : pas
# de fenêtre, abandon au démarrage — un widget ou un exemple différent à chaque
# passe de ci/bancs.sh. Mesuré le 2026-10-12, 300 lancements, tous les cœurs
# occupés : 7 morts sans, 0 avec. ELM_ACCEL=none ne suffit pas (10 sur 300).
[ "$PORT" = efl1 ] && export ELM_ENGINE="${ELM_ENGINE:-software_x11}"

# Quelques exemples ne sont pas des dialogues autonomes mais des visionneuses :
# sans argument ils affichent leur aide et sortent. Leur en fournir un est la
# seule façon de les exercer. Un argument par ligne.
argument_pour() {
    case "$1" in
        pfontview)   find /usr/share/fonts -name '*.ttf' 2>/dev/null | head -1 ;;
        approbation) printf '%s\n' --detail "essai du banc : aucune action derrière" ;;
        # Sans récepteur ni gpsd sur le poste d'essai : le mode démo rejoue un
        # enregistrement fourni avec l'exemple.
        gnss-moniteur) printf '%s\n' --demo echantillons/demo.jsonl ;;
        *)           : ;;
    esac
}

OK=0; CRASH=0; SYNTAX=0; NOWIN=0; RESERVE=0; REFAITS=0; SANS=0; DETAIL=()
# Attente MAXIMALE d'une fenêtre, en secondes (l'écran est interrogé toutes les
# 0,1 s : un exemple qui marche n'attend pas plus). 3 s donnaient des « aucune
# fenêtre » sans défaut dès que le poste était chargé : mesuré le 2026-09-17 sur
# trois passes, chaque fois un exemple différent, vert dans les autres passes.
DELAY="${EXAMPLE_DELAY:-10}"

# Lance un script sous un serveur X jetable et dit si une fenêtre est apparue.
#
# On se place dans le répertoire de l'exemple : les applications multi-fichiers
# sourcent leurs fonctions et lisent leurs images en chemin relatif, et ne
# démarrent pas si on les lance d'ailleurs.
#
# 2026-09-16 — trois défauts du banc, mesurés :
#  - la fenêtre était cherchée par son nom, que xdotool ne lit pas quand il est
#    posé en UTF8_STRING : sdl3 sortait « sans fenêtre » sur 54 exemples sur 55.
#    On cherche aussi par classe ;
#  - seul le script de l'exemple était arrêté, pas le programme sermo qu'il
#    avait lancé : celui-ci mourait ensuite de la disparition du serveur X, et
#    qt6 écrivait alors un « syntax error » que le banc attribuait à 50
#    exemples. L'exemple tourne maintenant dans son propre groupe de processus
#    (setsid), arrêté en entier tant que l'affichage existe ;
#  - le verdict lisait aussi ce que le programme écrit en mourant (efl1 et qt6
#    y écrivent un faux « syntax error »). Il porte désormais sur la sortie
#    relevée à l'apparition de la fenêtre, ou juste avant l'arrêt s'il n'en est
#    venu aucune (<journal>.vu) : sur le démarrage, que ce banc mesure.
#
# 2026-09-30 — aucune fenêtre alors que le programme tourne encore : avant de
# l'arrêter, probe relève ce qu'il attend (<journal>.diag, imprimé sous la ligne
# NOWIN) : s'il s'est arrêté, son code et sa sortie ; sinon fenêtres présentes même invisibles, état et canal d'attente de chaque
# fil (/proc), pile de chaque fil si gdb est là, fin de la sortie du programme.
# Sur la CI de GitLab, un exemple efl1 sur 54, jamais le même, ne s'ouvrait pas
# même en 30 s ; jamais reproduit ailleurs.
#
# 2026-09-30 (suite) — le relevé a montré la vraie cause : qt6 arrêté en 200 ms,
# « could not connect to display :100 ». xvfb-run -a tient l'écran pour bon dès
# que le processus Xvfb vit, sans vérifier qu'il accepte les connexions ; quand
# les écrans s'enchaînent vite, le programme part parfois face à un écran
# injoignable, et s'arrête — ce n'était ni efl1 ni qt6. probe attend donc que
# l'écran réponde (xdpyinfo, 5 s au plus) avant de lancer l'exemple, et rend
# NODISPLAY sinon ; le programme qui dit ne pas joindre l'écran rend NODISPLAY
# aussi. Dans les deux cas l'essai est refait UNE fois avec un écran neuf, et le
# banc le dit : c'est l'outil qui a manqué, pas le programme.
#
# 2026-10-13 — GTK 4 dit « Failed to open display », SDL 3 « No available video
# device » : absents de la liste, leur écran manquant comptait comme un échec
# du port, sans essai refait (vu deux fois sur gtk4 au banc complet ; ce qui
# rend l'écran injoignable n'a pas été reproduit en 1 765 lancements).
#
# 2026-11-15 — le banc se figeait, rarement (une fois au banc complet, puis une
# passe sur onze, tous les cœurs occupés) : « vivant » se lit sur le groupe de
# processus de l'exemple, qui n'existe qu'une fois setsid(2) appelé par le
# fils. Poste chargé, la première lecture arrivait avant : l'exemple passait
# pour arrêté sans fenêtre, et son « wait » attendait sans fin un programme
# bien vivant, que plus rien n'arrêtait. probe attend donc le groupe avant de
# s'en servir.
#
# 2026-10-14 — trouvé : sans -noreset, Xvfb se réinitialise à chaque départ de
# son dernier client (xdpyinfo ci-dessous, chaque xdotool) et refuse les
# connexions pendant ce temps (détail : tests/outils/xvfb-run). -noreset est
# passé ici aussi pour le vrai xvfb-run, quand ce banc est lancé seul.
probe() {
    local script="$1" log="$2" arg="${3:-}"
    xvfb-run -a --server-args="-screen 0 800x600x24 -noreset" bash -c '
        cd "$(dirname "$0")" || exit 1
        for j in $(seq 1 50); do xdpyinfo >/dev/null 2>&1 && break; sleep 0.1; done
        xdpyinfo >/dev/null 2>&1 || { echo NODISPLAY; exit 0; }
        if [ -n "$2" ]; then mapfile -t A <<<"$2"; setsid "$0" "${A[@]}" >"$1" 2>&1 & else setsid "$0" >"$1" 2>&1 & fi
        pid=$!
        # Le groupe -$pid n existe qu une fois setsid(2) appelé par le fils :
        # on l attend (5 s au plus) avant de s en servir pour dire « vivant ».
        for j in $(seq 1 250); do
            kill -0 -- -$pid 2>/dev/null && break
            kill -0 $pid 2>/dev/null || break
            sleep 0.02
        done
        for i in $(seq 1 '"$DELAY"'0); do
            if [ -n "$(xdotool search --onlyvisible --name . 2>/dev/null)" ] ||
               [ -n "$(xdotool search --onlyvisible --class . 2>/dev/null)" ]; then
                cp "$1" "$1.vu"; : > "$1.fen"; echo WINDOW; break
            fi
            kill -0 -- -$pid 2>/dev/null || break
            sleep 0.1
        done
        [ -f "$1.vu" ] || cp "$1" "$1.vu"
        # Aucune fenêtre, programme arrêté faute de joindre l écran : NODISPLAY.
        if [ ! -f "$1.fen" ] && ! kill -0 -- -$pid 2>/dev/null &&
           grep -qiE "could not connect to display|cannot open display|can.t open display|unable to open display|failed to open display|no available video device" "$1"; then
            cp "$1" "$1.ecran"; echo NODISPLAY
        fi
        # Aucune fenêtre, programme arrêté : son code et la fin de sa sortie.
        if [ ! -f "$1.fen" ] && ! kill -0 -- -$pid 2>/dev/null; then
            wait $pid 2>/dev/null; rc=$?
            { echo "arrêté SANS fenêtre au bout de ${i}00 ms ; code du script $rc, du binaire : $(tr "\n" " " < "$SERMO_CODES" 2>/dev/null)(vide = jamais sorti) ; sortie (fin) :"
              tail -n 25 "$1" | sed "s/^/    /"; } > "$1.diag" 2>&1
        fi
        # Aucune fenêtre, programme vivant : diagnostic (voir au-dessus de probe).
        if [ ! -f "$1.fen" ] && kill -0 -- -$pid 2>/dev/null; then
            {
                echo "fenêtres de l'\''écran (xwininfo) :"
                xwininfo -root -children 2>&1 | sed -n "1,15p"
                for s in /proc/[0-9]*/stat; do
                    p=${s#/proc/}; p=${p%/stat}
                    [ "$(cut -d" " -f5 "$s" 2>/dev/null)" = "$pid" ] || continue
                    echo "processus $p : $(tr "\0" " " < /proc/$p/cmdline 2>/dev/null | cut -c1-120)"
                    grep -E "^(State|Threads)" /proc/$p/status 2>/dev/null | sed "s/^/    /"
                    for t in /proc/$p/task/*; do
                        echo "    fil $(basename $t) $(cat $t/comm 2>/dev/null) : attend $(cat $t/wchan 2>/dev/null), appel $(cut -d" " -f1 $t/syscall 2>/dev/null)"
                    done
                    if command -v gdb >/dev/null 2>&1; then
                        timeout 30 gdb -p "$p" -batch -ex "thread apply all bt 25" 2>&1 \
                            | grep -E "^(Thread|#)|ptrace|ttach|ermi" | sed "s/^/    /" | head -120
                    fi
                done
                echo "sortie du programme (fin) :"
                tail -n 25 "$1" | sed "s/^/    /"
            } > "$1.diag" 2>&1
        fi
        kill -TERM -- -$pid 2>/dev/null
        for i in $(seq 1 20); do kill -0 -- -$pid 2>/dev/null || break; sleep 0.1; done
        kill -KILL -- -$pid 2>/dev/null
        wait $pid 2>/dev/null
    ' "$script" "$log" "$arg" 2>/dev/null
}

echo
echo "  binaire  : $BIN"
echo "  exemples : $EXAMPLES"
echo

for dir in $(find "$EXAMPLES" -maxdepth 1 -mindepth 1 -type d | sort); do
    name="$(basename "$dir")"
    # Les scripts métier ne sont pas un exemple mais soixante-cinq : ils ont leur
    # propre banc (examples/metiers/verifie.sh, lancé par ci/bancs.sh).
    [[ "$name" = metiers ]] && { printf '  %-16s %s\n' "$name" "(banc à part : metiers/verifie.sh)"; continue; }
    # Point d'entrée : fichier homonyme du répertoire, puis « main », puis un
    # script décrivant une fenêtre (hors fonctions func*), sinon tout exécutable.
    script="$dir/$name"
    if [[ ! -f "$script" ]]; then
        script="$dir/main"
        if [[ ! -f "$script" ]]; then
            script="$(grep -l '<window' "$dir"/* 2>/dev/null | grep -v '/func' | head -1)"
            [[ -n "$script" ]] || script="$(find "$dir" -maxdepth 1 -type f -executable | head -1)"
        fi
    fi
    if [[ -z "$script" || ! -f "$script" ]]; then
        # Deux dossiers connus n'ont pas de dialogue à ouvrir. Tout AUTRE
        # dossier sans point d'entrée est un échec : jusqu'à la 3.3.0 il était
        # écarté en silence, et le banc sortait vert sans l'avoir essayé.
        case "$name" in
            boites-a-outils) printf '  %-16s %s\n' "$name" "(banc à part : metiers/verifie.sh)" ;;
            c_embedded)      printf '  %-16s %s\n' "$name" "(source C, pas un dialogue)" ;;
            *) printf '  %-16s %s\n' "$name" "ÉCHEC : aucun script à jouer"
               SANS=$((SANS + 1)); DETAIL+=("$name : aucun point d'entrée (ni « $name », ni « main », ni fichier à <window>)") ;;
        esac
        continue
    fi

    # Exemples d'automates (examples/modbus, examples/opcua) : ils s'arrêtent
    # avant toute fenêtre si leur outil manque (mbpoll, client opcua-lire à
    # compiler). On leur donne l'outil : sans équipement, la fenêtre s'ouvre
    # quand même et dit « pas de réponse ». Le client se compile dans le
    # dossier de construction du dépôt, jamais sous /tmp (exécutable surveillé).
    if [[ "$name" = opcua && -z "${OPCUA_LIRE:-}" ]]; then
        bac_opcua="$(dirname "$EXAMPLES")/_build/run-examples-opcua"
        mkdir -p "$bac_opcua"
        if cc -O1 -o "$bac_opcua/opcua-lire" "$dir/opcua-lire.c" $(pkg-config --cflags --libs open62541 2>/dev/null) 2>"$bac_opcua/cc.log"; then
            export OPCUA_LIRE="$bac_opcua/opcua-lire"
        else
            printf '  %-16s %s\n' "$name" "ÉCHEC : opcua-lire ne se compile pas (libopen62541-1.4-dev ?)"
            NOWIN=$((NOWIN+1)); DETAIL+=("$name : opcua-lire ne se compile pas (voir $bac_opcua/cc.log)"); continue
        fi
    fi

    # examples/domotique-mqtt : ses balises <input mqtt> passent par les programmes
    # d'aide de sermo-source ; sans paquet installé, on prend ceux du dépôt s'ils
    # sont construits (ci/construire.sh). Sinon l'exemple s'arrête, code 2, et le
    # banc le compte « aucune fenêtre » : c'est vrai, il ne peut rien montrer.
    if [[ ( "$name" = domotique-mqtt || "$name" = lecteur-media ) && -z "${SERMO_SOURCE_DIR:-}" \
          && ! -x /usr/libexec/sermo/sermo-source-mqtt && ! -x /usr/libexec/sermo/sermo-cible-media \
          && -x "$(dirname "$EXAMPLES")/sermo-source/_build/sermo-source-mqtt" ]]; then
        export SERMO_SOURCE_DIR="$(dirname "$EXAMPLES")/sermo-source/_build"
    fi

    # Un exemple qui ne vaut que pour certains ports le dit dans PORTS (ex. glade :
    # --glade-xml est GTK). Ailleurs il est annoncé « réservé », visiblement, et
    # n'est compté ni réussi ni en échec — la liste est versionnée et relue.
    if [[ -f "$dir/PORTS" ]]; then
        ports_ok="$(grep -v '^[[:space:]]*#' "$dir/PORTS" | tr '\n' ' ')"
        case " $ports_ok " in
            *" $PORT "*) ;;
            *) printf '  %-16s %s\n' "$name" "(réservé à : ${ports_ok% })"
               RESERVE=$((RESERVE+1)); continue ;;
        esac
    fi

    # Un exemple qui pilote un outil du système (wifi-scan : nmcli, usb-moniteur :
    # udevadm, reseau-testeur : ss, liaison-serie : socat, bus-can : candump,
    # dns-testeur : dig) s'arrête
    # avant toute fenêtre si l'outil manque. Sur un poste qui n'a pas l'outil
    # (conteneur de CI), il est annoncé « non joué », visiblement, et compté
    # avec les réservés — jamais en échec ni en réussite.
    case "$name" in
        wifi-scan)      outil=nmcli ;;
        usb-moniteur)   outil=udevadm ;;
        reseau-testeur) outil=ss ;;
        liaison-serie)  outil=socat ;;
        bus-can)        outil=candump ;;
        dns-testeur)    outil=dig ;;
        *)         outil= ;;
    esac
    if [[ -n "$outil" ]] && ! command -v "$outil" >/dev/null 2>&1; then
        printf '  %-16s %s\n' "$name" "(non joué : $outil absent)"
        RESERVE=$((RESERVE+1)); continue
    fi

    log="$(mktemp)"
    : > "$SERMO_CODES"
    saw="$(probe "$script" "$log" "$(argument_pour "$name")")"
    refait=""
    if [[ "$saw" == *NODISPLAY* ]]; then
        # Écran virtuel injoignable : essai refait une fois, écran neuf.
        refait=" (écran virtuel injoignable au 1er essai : refait)"
        rm -f "$log.vu" "$log.fen" "$log.diag" "$log.ecran"; : > "$log"; : > "$SERMO_CODES"
        saw="$(probe "$script" "$log" "$(argument_pour "$name")")"
        [[ "$saw" == *NODISPLAY* ]] && refait=" (écran virtuel injoignable DEUX fois)"
    fi
    saw="${saw//NODISPLAY/}"; saw="${saw//$'\n'/}"
    out="$(cat "$log.vu" 2>/dev/null)"
    diag="$(cat "$log.diag" 2>/dev/null)"; rm -f "$log" "$log.vu" "$log.fen" "$log.diag" "$log.ecran"

    if   grep -qiE 'assertion failed|Bail out|Segmentation|Unknown widget type' <<<"$out"; then
        v=CRASH;  CRASH=$((CRASH+1)); DETAIL+=("$name : $(grep -oiE 'Unknown widget type|assertion failed[^)]*|Segmentation[a-z ]*' <<<"$out" | head -1)")
    elif grep -qiE 'syntax error|parse error' <<<"$out"; then
        v=SYNTAX; SYNTAX=$((SYNTAX+1)); DETAIL+=("$name : $(grep -oiE '(syntax|parse) error.*' <<<"$out" | head -1)")
    elif [[ "$saw" == WINDOW ]]; then
        v=OK;     OK=$((OK+1))
    else
        v=NOWIN;  NOWIN=$((NOWIN+1)); DETAIL+=("$name : aucune fenêtre en ${DELAY}s")
    fi
    printf '  %-16s %s%s\n' "$name" "$v" "$refait"
    [[ -n "$refait" ]] && REFAITS=$((REFAITS+1))
    if [[ "$v" == NOWIN && -n "$diag" ]]; then
        sed 's/^/      │ /' <<<"$diag"
    fi
done

TOTAL=$((OK+CRASH+SYNTAX+NOWIN))
echo
echo "  ================================================"
printf '  %s exemples : %s OK · %s CRASH · %s SYNTAX · %s sans fenêtre\n' \
       "$TOTAL" "$OK" "$CRASH" "$SYNTAX" "$NOWIN"
[[ $REFAITS -gt 0 ]] && printf '  (%s essai(s) refait(s) : écran virtuel injoignable, pas le programme)\n' "$REFAITS"
[[ $SANS -gt 0 ]] && printf '  (%s dossier(s) sans script à jouer : compté(s) en échec)\n' "$SANS"
[[ $RESERVE -gt 0 ]] && printf '  (%s exemple(s) réservé(s) à d’autres ports, non joué(s))\n' "$RESERVE"
echo "  ================================================"
if [[ ${#DETAIL[@]} -gt 0 ]]; then
    echo
    echo "  Détail des échecs :"
    printf '    - %s\n' "${DETAIL[@]}"
fi
echo
# Aucun exemple joué n'est pas un succès : le banc n'aurait rien vérifié.
[[ $TOTAL -gt 0 ]] || { echo "  ÉCHEC : aucun exemple joué dans $EXAMPLES"; exit 1; }
[[ $((CRASH+SYNTAX+NOWIN+SANS)) -eq 0 ]]
