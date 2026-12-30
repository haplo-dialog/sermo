#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# ci/bancs.sh — rejoue TOUS les bancs sur l'arbre construit par ci/construire.sh.
#
# Même script pour la CI et pour chacun : un banc qui ne tourne qu'en CI finit
# par mentir sans que personne le voie, un banc qui ne tourne que chez soi aussi.
#
# Usage : ci/bancs.sh [port …]      (défaut : les neuf)
# Variables :
#   SERMO_JOURNAUX           dossier des journaux (défaut : _journaux/)
#   SERMO_BANC_PUBLICATION=1 contrôle AVANT PUBLICATION, chez le mainteneur :
#                            motifs privés exigés, identité de chaque commit,
#                            tout l'historique de HEAD. Sans elle (la CI, les
#                            contributeurs) : l'arbre seul, identité non
#                            contrôlée — une contribution garde le nom de son
#                            auteur.
#   SERMO_BANC_SANITIZERS=1  construit les ports sous ASan + UBSan et rejoue le
#                            banc de comportement, erreurs fatales (~40 min),
#                            puis le banc de fuite à l'export (ncurses, html).
#   SERMO_BANC_DELAI         secondes avant d'arrêter un banc figé (défaut : 1800)
# Codes : 0 = tout est vert · 1 = au moins un banc rouge, figé ou qui n'a rien vérifié

set -uo pipefail
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
# Les bancs graphiques appellent xvfb-run : tests/outils/xvfb-run passe devant le
# vrai (écran choisi et attendu par Xvfb lui-même, éteint et attendu à la fin) —
# voir l'en-tête du lanceur, et le 2026-09-30 dans tests/run_examples.sh.
export PATH="$RACINE/tests/outils:$PATH"
cd "$RACINE" || exit 1
J="${SERMO_JOURNAUX:-$RACINE/_journaux}/bancs"
DELAI="${SERMO_BANC_DELAI:-1800}"   # secondes par banc : un banc figé ne doit pas manger le job
mkdir -p "$J"
# Un verdict par ligne (nom ⇥ verdict ⇥ rc ⇥ dernière ligne du journal) : c'est
# ce que ci/bilan-json.sh lit pour poser les chiffres dans _journaux/bilan.json.
VERDICTS="$J/verdicts.tsv"; : > "$VERDICTS"
# Mêmes conditions qu'en CI : aucun affichage. Les gardes graphiques lancent
# leur propre Xvfb ; sans ça, sur un poste de travail, des fenêtres s'ouvriraient
# sur l'écran de la session et la mesure ne serait plus celle de la CI.
unset DISPLAY WAYLAND_DISPLAY
TOUS=(gtk3 gtk4 qt6 fltk1 efl1 sdl3 lvgl ncurses html)
PORTS=("$@"); PARTIEL=1; [ ${#PORTS[@]} -gt 0 ] || { PORTS=("${TOUS[@]}"); PARTIEL=0; }
echecs=0; joues=0

ligne() {  # ligne <état> <nom> <texte> : colonnes alignées en caractères, pas en octets
    local larg; larg=$(printf '%s' "$2" | LC_ALL=C.UTF-8 wc -m)
    printf '%s %s%*s %s\n' "$1" "$2" $((larg < 40 ? 40 - larg : 0)) '' "$3"
}

banc() {  # banc <nom> <commande…> : journal complet, une ligne de verdict
    local nom="$1"; shift
    local journal="$J/$(printf '%s' "$nom" | LC_ALL=C.UTF-8 iconv -f UTF-8 -t ASCII//TRANSLIT | tr -c 'A-Za-z0-9.-' '_').log"
    # BANC_DELAI=<s> devant l'appel : un délai propre à ce banc (le banc des
    # scripts joue 194 dialogues sur neuf ports, plus de 30 minutes).
    local delai="${BANC_DELAI:-$DELAI}"
    timeout --kill-after=10 "$delai" "$@" > "$journal" 2>&1
    local rc=$?
    local fin; fin=$(grep -a -v '^[[:space:]]*$' "$journal" | tail -1 | sed 's/\x1b\[[0-9;]*m//g' | cut -c1-80)
    joues=$((joues + 1))
    local verdict
    if [ "$rc" -eq 0 ]; then
        verdict=OK; ligne 'OK    ' "$nom" "$fin"
        # Un banc vert mais « NON JOUÉ » (outil absent, exécuteur qui refuse) : la
        # raison est dans le journal, que la CI ne montre pas sans compte. La
        # première ligne qui la porte est recopiée en entier dans la trace.
        case "$fin" in *"NON JOUÉ"*)
            grep -a -m1 'NON JOUÉ' "$journal" | sed 's/\x1b\[[0-9;]*m//g' | cut -c1-600 | sed 's/^ */       ↳ /' ;;
        esac
    elif [ "$rc" -eq 77 ]; then
        # 77 = « rien n'a été vérifié ». Ici tout est censé être là : c'est un échec.
        verdict=IGNORÉ; ligne 'IGNORÉ' "$nom" "compté en échec — $fin"
        echecs=$((echecs + 1))
    elif [ "$rc" -eq 124 ] || [ "$rc" -eq 137 ]; then
        verdict=FIGÉ; ligne 'ÉCHEC ' "$nom" "figé, arrêté après ${delai}s"
        echecs=$((echecs + 1))
    else
        verdict=ÉCHEC; ligne 'ÉCHEC ' "$nom" "rc=$rc — $fin"
        echecs=$((echecs + 1))
    fi
    printf '%s\t%s\t%s\t%s\n' "$nom" "$verdict" "$rc" "$fin" >> "$VERDICTS"
}

echo "Ports : ${PORTS[*]} · langue : ${LC_ALL:-${LANG:-C}} · délai par banc : ${DELAI}s"
echo "── Sources et cœur"
banc "tests unitaires du cœur" bash tests/run_unit_tests.sh
banc "version unique" bash tests/garde_version.sh
banc "bloc d'installation (apt jamais après un contrôle manqué)" bash tests/garde_bloc_installer.sh
banc "sommes des recettes" sh tests/garde_recettes_sommes.sh "$RACINE"
banc "liens de langue" bash tests/garde_liens_langue.sh
for d in libsermocore contract tests examples sermo-backend-* sermo-source; do
    banc "spdx $d" bash tests/garde_spdx.sh "$d"
done
banc "licences des scripts (en-têtes ↔ debian/copyright)" bash tests/garde_spdx_scripts.sh
for d in libsermocore/src libsermocore/src-gtk4 libsermocore/include libsermocore/rendus libsermocore/rendus/metron contract sermo-backend-*/src sermo-source sermoia-mcp/src; do
    banc "fonctions interdites $d" bash tests/garde_fonctions_interdites.sh "$d"
done
for p in gtk3 gtk4; do
    banc "thread progressbar $p" bash tests/garde_progressbar_thread.sh "sermo-backend-$p/src/widget_progressbar.c"
    banc "ligne vide progressbar $p" bash tests/garde_progressbar_ligne_vide.sh "sermo-backend-$p/src/widget_progressbar.c"
done
banc "en-têtes de poste" bash tests/garde_pas_de_poste.sh "$RACINE"
banc "bilan json (chiffres des bancs)" bash tests/garde_bilan_json.sh
banc "schéma du langage (généré, couvrant)" bash tests/garde_schema.sh
banc "lectures d'<input> plafonnées" bash tests/garde_lecture_input.sh "$RACINE"
banc "programmes d'aide modbus/opcua" bash tests/garde_sermo_source.sh "$RACINE"
banc "programme d'aide mqtt" bash tests/garde_sermo_source_mqtt.sh "$RACINE"
banc "programme d'écriture mqtt" bash tests/garde_sermo_cible_mqtt.sh "$RACINE"
banc "programme d'aide mavlink" bash tests/garde_sermo_source_mavlink.sh "$RACINE"
banc "programme d'écriture mavlink (faux drone)" bash tests/garde_sermo_cible_mavlink.sh "$RACINE"
banc "lecteur son/vidéo (faux et vrai mpv)" bash tests/garde_sermo_media.sh
# Contre le simulateur ArduPilot (construit hors dépôt) : sur le poste, quand
# SERMO_SITL est posé ; la CI ne l'a pas.
[ -n "${SERMO_SITL:-}" ] && banc "programme d'écriture mavlink (SITL)" bash tests/garde_sermo_cible_mavlink_sitl.sh "$RACINE"
banc "porte d'approbation" bash tests/garde_approbation.sh
banc "testeur réseau" bash tests/garde_reseau_testeur.sh
banc "moniteur GNSS" bash tests/garde_gnss_moniteur.sh
banc "liaison série" bash tests/garde_liaison_serie.sh
banc "domotique MQTT (fenêtre réelle)" bash tests/garde_domotique_mqtt.sh "$RACINE/sermo-backend-gtk3/_build/gtk3sermo"
banc "bus CAN (vcan isolé)" bash tests/garde_bus_can.sh
banc "testeur DNS (serveurs locaux)" bash tests/garde_dns_testeur.sh
banc "certificat TLS (serveurs locaux)" bash tests/garde_certificat_tls.sh
banc "journal en direct (faux journalctl)" bash tests/garde_journal_direct.sh
banc "appareils USB (faux /sys)" bash tests/garde_usb_moniteur.sh
banc "heure et NTP (faux timedatectl)" bash tests/garde_heure_ntp.sh
banc "réseaux Wi-Fi (faux nmcli)" bash tests/garde_wifi_scan.sh
banc "appareils Bluetooth (faux bluetoothctl)" bash tests/garde_bluetooth_scan.sh
banc "aperçu caméra (sans ouvrir la caméra)" bash tests/garde_camera_apercu.sh
banc "photo et vidéo après confirmation (sans ouvrir la caméra)" bash tests/garde_camera_capture.sh
banc "zone d'images gtk3 (fichiers hostiles)" bash tests/garde_zone_images.sh
# Les programmes d'aide aussi : leur durcissement manquait jusqu'à la 3.0.0
# comprise, faute d'être contrôlé (le banc ne visait que les ports).
for h in source-modbus source-opcua source-mqtt cible-mqtt source-mavlink cible-mavlink source-media cible-media media-images; do
    banc "sermo-$h durcissement" bash tests/garde_durcissement.sh "$RACINE/sermo-source/_build/sermo-$h"
done
case " ${PORTS[*]} " in *" lvgl "*)
    banc "lvgl léger : comportement" env TIMEOUT=60 sh tests/comportement/run.sh "$RACINE/sermo-backend-lvgl/_build_leger/lvglsermo"
    banc "poids par port" bash tests/garde_poids.sh "$RACINE" "${PORTS[@]}" lvgl-leger ;;
*)  banc "poids par port" bash tests/garde_poids.sh "$RACINE" "${PORTS[@]}" ;;
esac
# ASan + UBSan fatals sur le banc de comportement (~40 min pour les neuf) : sur
# demande, avant une livraison (SERMO_BANC_SANITIZERS=1).
if [ "${SERMO_BANC_SANITIZERS:-0}" = 1 ]; then
    BANC_DELAI=5400 banc "ASan + UBSan (comportement)" bash tests/garde_sanitizers.sh "$RACINE" "${PORTS[@]}"
    # Fuite à l'export des variables, sur les builds ASan qu'il vient de faire
    # (ports sans toolkit : pas de bruit de toolkit).
    for p in ncurses html; do
        case " ${PORTS[*]} " in *" $p "*)
            banc "fuite export $p" bash tests/garde_fuite_refresh.sh "$RACINE/sermo-backend-$p/_build_asan/${p}sermo" ;;
        esac
    done
    # Fuites des widgets GTK (copies rendues par GTK et jamais libérées).
    for p in gtk3 gtk4; do
        case " ${PORTS[*]} " in *" $p "*)
            banc "fuite widgets $p" bash tests/garde_fuite_gtk.sh "$RACINE/sermo-backend-$p/_build_asan/${p}sermo" ;;
        esac
    done
fi
if [ "${SERMO_BANC_PUBLICATION:-0}" = 1 ]; then
    banc "façade avant publication (arbre)" bash tests/verifie-facade.sh --strict
    banc "façade avant publication (historique)" bash tests/verifie-facade.sh --strict --historique HEAD
else
    banc "façade (arbre)" bash tests/verifie-facade.sh --sans-identite
fi

declare -A VARIANTES=()
for p in "${PORTS[@]}"; do
    case "$p" in gtk3) VARIANTES[_build_gtk]=1 ;; gtk4) VARIANTES[_build_gtk4]=1 ;; *) VARIANTES[_build]=1 ;; esac
done
for v in "${!VARIANTES[@]}"; do
    banc "fortify cœur $v" bash tests/garde_fortify_coeur.sh "libsermocore/$v/libsermocore.a"
done

for p in "${PORTS[@]}"; do
    echo "── $p"
    b="$RACINE/sermo-backend-$p/_build/${p}sermo"
    if [ ! -x "$b" ]; then
        ligne 'ÉCHEC ' "$p" "binaire absent : $b"; echecs=$((echecs + 1))
        printf '%s\t%s\t%s\t%s\n' "$p" ÉCHEC - "binaire absent : $b" >> "$VERDICTS"; continue
    fi
    banc "$p xml" env TIMEOUT=10 bash tests/xml/run_tests.sh "$b"
    banc "$p identité" bash tests/garde_identite_port.sh "$b"
    # Taille de fenêtre : tous les ports graphiques. ncurses est un terminal,
    # il n'a pas de fenêtre à dimensionner. qt6 en était écarté le temps que
    # son --render-png cesse d'ignorer la taille demandée — c'est réglé.
    # html est un exportateur : il écrit une page, il n'ouvre aucune fenêtre.
    case "$p" in
        ncurses|html) ;;
        *) banc "$p fermeture de fenêtre" bash tests/garde_fermeture_fenetre.sh "$b"
           banc "$p taille de fenêtre" bash tests/garde_taille_fenetre.sh "$b"
           banc "$p barre dans l'image" bash tests/garde_render_barre.sh "$b"
           banc "$p jauge dans son intervalle" bash tests/garde_render_jauge.sh "$b"
           banc "$p zone à sa taille" bash tests/garde_render_zone.sh "$b"
           banc "$p rendu sans commande" bash tests/garde_render_sans_commande.sh "$b" ;;
    esac
    banc "$p calendrier" bash tests/garde_calendrier_date_du_jour.sh "$b"
    banc "$p durcissement" bash tests/garde_durcissement.sh "$b"
    banc "$p allowed_cmds" bash tests/garde_allowed_cmds.sh "$b"
    banc "$p source sans fin" bash tests/garde_input_sans_fin.sh "$b"
    banc "$p input modbus/opcua/mqtt/mavlink" bash tests/garde_input_source.sh "$b"
    banc "$p action mqtt/mavlink (clic seul)" bash tests/garde_action_cible.sh "$b"
    banc "$p option --do" bash tests/garde_option_do.sh "$b"
    banc "$p SERMO_SHELL" bash tests/garde_sermo_shell.sh "$b"
    banc "$p maxwidgets" bash tests/garde_maxwidgets.sh "$b"
    banc "$p include" bash tests/garde_include.sh "$b"
    banc "$p glade" bash tests/garde_glade.sh "$b"
    banc "$p terminal" bash tests/garde_terminal.sh "$b"
    [ "$p" = gtk3 ] && banc "$p layer-shell" bash tests/garde_layer_shell.sh "$b"
    [ "$p" = efl1 ] && banc "$p sans fenêtre" bash tests/garde_efl1_sans_fenetre.sh "$b"
    # launch: / closewindow: / launch: — à l'écran, dans un terminal (ncurses)
    # et sans écran (html, ncurses, lvgl), voir l'en-tête du banc.
    banc "$p fenêtres multiples" bash tests/garde_fenetres_multiples.sh "$b"
    # Fenêtres homonymes : la seconde rangée sous NOM__W<id>, avec son
    # <default> et son <input>, sur les neuf ports.
    banc "$p fenêtres homonymes" sh tests/garde_fenetres_homonymes.sh "$b"
    # <calendar day= month= year=> : la même date quel que soit le jour du lancement
    # (le cas 91 seul ne le mesure qu'à la date du banc).
    banc "$p calendrier, sept jours de lancement" bash tests/garde_calendrier_jour.sh "$b"
    case "$p" in gtk3|gtk4) banc "$p append vers edit" bash tests/garde_append_edit.sh "$b" ;; esac
    case "$p" in gtk3|gtk4) banc "$p pixmap à sa taille" bash tests/garde_pixmap_taille.sh "$b" ;; esac
    case "$p" in gtk3|gtk4) banc "$p table : refresh et save" bash tests/garde_table_refresh_save.sh "$b" ;; esac
    case "$p" in gtk3|gtk4) banc "$p nombres : entiers, et save relu" bash tests/garde_nombres_gtk.sh "$b" ;; esac
    # La bibliothèque de rendu, construite avec le port et cherchée dans le dossier privé.
    case "$p" in gtk3|gtk4) banc "$p bibliothèque de rendu (construite, deux lieux et eux seuls)" bash tests/garde_metron_bibliotheque.sh "$b" ;; esac
    case "$p" in gtk3|gtk4|fltk1|qt6|efl1|sdl3|lvgl) banc "$p jauge en arc (render=gauge)" bash tests/garde_jauge_metron.sh "$b" ;; esac
    case "$p" in gtk3|gtk4|fltk1|qt6|efl1|sdl3|lvgl) banc "$p jauge en arc, étendue sous zéro" bash tests/garde_jauge_etendue.sh "$b" ;; esac
    case "$p" in gtk3|gtk4|fltk1|qt6|efl1|sdl3|lvgl) banc "$p jauges en anneau (render=ring)" bash tests/garde_anneau_metron.sh "$b" ;; esac
    case "$p" in gtk3|gtk4|fltk1|qt6|efl1|sdl3|lvgl) banc "$p jauges en forme libre (render=shape)" bash tests/garde_forme_metron.sh "$b" ;; esac
    case "$p" in qt6|fltk1|efl1|sdl3|lvgl) banc "$p logo sur la fenêtre" bash tests/garde_icone_fenetre.sh "$b" ;; esac
    case "$p" in html) banc "$p rendus dans la page (module à la demande)" bash tests/garde_rendus_html.sh "$b" ;; esac
    case "$p" in gtk3|gtk4|fltk1|qt6|efl1|sdl3|lvgl) banc "$p courbe des dernières valeurs (render=trend)" bash tests/garde_courbe_metron.sh "$b" ;; esac
    banc "$p minuterie à intervalle nul" bash tests/garde_minuterie_intervalle.sh "$b"
    banc "$p sortie : variables seules" bash tests/garde_sortie_variables_seules.sh "$b"
    # Grand dialogue : efl1 et lvgl sont hors de la mesure « champs » (c'est
    # leur toolkit qui est lent à créer 2000 champs, pas le cœur) ; gtk3 et
    # gtk4 hors de la mesure « icônes » (ils ont leur propre recherche).
    case "$p" in efl1|lvgl) ;; *) banc "$p grand dialogue : champs" bash tests/garde_ouverture_grande.sh "$b" champs ;; esac
    case "$p" in gtk3|gtk4) ;; *) banc "$p grand dialogue : icônes" bash tests/garde_ouverture_grande.sh "$b" icones ;; esac
    if [ "$p" = ncurses ]; then
        banc "$p mot de passe" bash tests/garde_ncurses_mot_de_passe.sh "$b"
        banc "$p sortie capturée" bash tests/garde_ncurses_sortie_capturee.sh "$b"
        banc "$p sortie au terminal" bash tests/garde_ncurses_sortie_terminal.sh "$b"
        banc "$p erreurs hors de l'écran" bash tests/garde_ncurses_erreurs.sh "$b"
    elif [ "$p" = html ]; then
        # Ni clic ni fenêtre à détecter (xdotool) : seule la sortie compte.
        banc "$p échappement" bash tests/garde_echappement_sortie.sh "$b"
        banc "$p valeurs de la page" bash tests/garde_html_valeurs_page.sh "$b"
        banc "$p antislash dans un attribut" bash tests/garde_lexer_antislash.sh "$b"
        banc "$p mode serve (variables du dialogue seulement)" bash tests/garde_html_serve.sh "$b"
        # Le lanceur lui-même : un programme qui affiche tout puis sort en erreur est refusé.
        banc "lanceur de comportement (sorties en erreur)" bash tests/garde_lanceur_comportement.sh "$b"
    else
        banc "$p échappement" bash tests/garde_echappement_sortie.sh "$b"
        banc "$p clic widgets" bash tests/garde_clic_widgets.sh "$b"
        banc "$p exemples réels" bash tests/run_examples.sh "$b"
    fi
done

echo "── Transverses"
if [ "$PARTIEL" -eq 1 ]; then
    banc "comportement (ports construits)" env SERMO_PORTS_OPTIONNELS=1 bash tests/comportement/run_all.sh
else
    banc "comportement (tous les ports)" bash tests/comportement/run_all.sh
fi
banc "sermoman-mcp : protocole" bash sermoman-mcp/tests/verifie-protocole.sh
banc "sermoman-mcp : chaque exemple par son nom" bash sermoman-mcp/tests/verifie-exemple-par-nom.sh
banc "sermoman-mcp : vérité" env SERMO_SRC="$RACINE" bash sermoman-mcp/tests/verifie-verite.sh
banc "sermoman-mcp : exemples" env SERMO_SRC="$RACINE" SERMO_PORTS_REQUIS="${PORTS[*]/%/sermo}" bash sermoman-mcp/tests/verifie-exemples.sh
# gtk3 est toujours joué : c'est l'étalon auquel les valeurs se comparent
# (« ci/bancs.sh lvgl » le faisait jouer seul : 187 écarts, tous faux).
PORTS_METIERS="gtk3"; for p in "${PORTS[@]}"; do [ "$p" = gtk3 ] || PORTS_METIERS+=" $p"; done
BANC_DELAI=5400 banc "scripts métier et boîtes à outils (test de réussite des ports)" bash examples/metiers/verifie.sh --ports "$PORTS_METIERS"
banc "sermoia-mcp : schéma, exemples, protocole, rendu, délais, catalogue métier" env SERMO_BIN="$RACINE/sermo-backend-${PORTS[0]}/_build/${PORTS[0]}sermo" bash sermoia-mcp/tests/verifie.sh

echo
echo "Bancs : $joues joué(s), $echecs en échec. Journaux : $J"
# Les chiffres de tout ce qui vient d'être joué, en un JSON (_journaux/bilan.json)
# et une ligne « BILAN-JSON: … » que la trace du job garde : le site et
# BILAN_SANTE.md les reprennent, personne ne les recopie à la main.
# Un bilan qui échoue est un banc en échec : sans le compter, le job restait
# vert avec des chiffres absents ou faux.
bash ci/bilan-json.sh "$J" || { ligne 'ÉCHEC ' "bilan json" "ci/bilan-json.sh rc=$?"; echecs=$((echecs + 1)); }
[ "$echecs" -eq 0 ]
