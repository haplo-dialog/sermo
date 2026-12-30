#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Métier   : Supervision, tableaux de bord
# Besoin   : suivre le temps de réponse d'un hôte pendant qu'on travaille sur le réseau, et voir tout de suite un passage au-dessus du seuil
# Enrobe   : ping (un paquet par tour, lecture seule)
# Ports    : gtk3sermo ou qt6sermo conseillés ; lvglsermo sur un écran dédié
# Terminal : la courbe devient une barre de caractères : on voit la dernière valeur, plus l'évolution
# Usage    : ./2-latence-reseau.sh [binaire sermo]
#            SUPERVISION_HOTE       : hôte proposé (défaut 127.0.0.1)
#            SUPERVISION_INTERVALLE : secondes entre deux mesures (défaut 2)
#
# La courbe demande le paquet facultatif libsermo-rendus1. Sans lui, ou sur
# ncurses, le même dialogue montre une barre ordinaire et rend la même valeur.
# Rien n'est modifié : le script ne fait que lire.

export SERMO="${SERMO:-sermo}"
# Le script lui-même, pour --do et pour l'<input> : le shell de sermo lit la
# variable, sans citation à refaire (printf %q écrit $'…' en locale C, que dash
# lit de travers).
export SERMO_SCRIPT="$0"
export SUPERVISION_HOTE="${SUPERVISION_HOTE:-127.0.0.1}"
export SUPERVISION_INTERVALLE="${SUPERVISION_INTERVALLE:-2}"

# Échappe une valeur avant de l'insérer dans le XML.
xml() { local s=${1//&/"&amp;"}; s=${s//</"&lt;"}; s=${s//>/"&gt;"}; printf '%s' "${s//\"/"&quot;"}"; }

# Un nom d'hôte ou une adresse : lettres, chiffres, point, deux-points, tiret,
# jamais un tiret en tête (ping le prendrait pour une option).
hote_valide() { [[ "$1" =~ ^[A-Za-z0-9][A-Za-z0-9.:-]{0,252}$ ]]; }

# Arguments : hôte proposé ; seuil en millisecondes.
dialogue_principal() {
	local hote=${1:-192.0.2.10} seuil=${2:-100}
	cat <<XML
<window title="Latence réseau" default-width="460">
  <vbox>
    <frame label="Hôte à suivre">
      <vbox>
        <text><label>Nom ou adresse :</label></text>
        <entry><variable>HOTE</variable><default>$(xml "$hote")</default></entry>
      </vbox>
    </frame>
    <frame label="Alerte">
      <vbox>
        <text><label>Seuil (millisecondes) :</label></text>
        <hscale range-min="10" range-max="500" range-step="10" draw-value="true"><variable>SEUIL</variable><default>$(xml "$seuil")</default></hscale>
      </vbox>
    </frame>
    <hbox>
      <button><label>Fermer</label><action>exit:fermer</action></button>
      <button><label>Suivre</label><action>exit:suivre</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Arguments : hôte suivi ; seuil en millisecondes ; secondes entre deux mesures.
# L'hôte n'est PAS collé dans la commande : l'<input> rappelle le script, qui le
# lit dans l'environnement (SUPERVISION_HOTE).
dialogue_suivi() {
	local hote=${1:-192.0.2.10} seuil=${2:-100} intervalle=${3:-2}
	cat <<XML
<window title="Latence réseau" default-width="560">
  <vbox>
    <text><label>$(xml "$hote") — millisecondes, une mesure toutes les $(xml "$intervalle") s ; seuil à $(xml "$seuil") ms</label></text>
    <frame label="Dernières mesures (de 0 à 500 ms)">
      <levelbar render="trend" trend-points="60" range-min="0" range-max="500" threshold-high="$(xml "$seuil")"><variable>LATENCE</variable><input>exec "\$SERMO_SCRIPT" --latence</input></levelbar>
    </frame>
    <timer interval="$(xml "$intervalle")" visible="false">
      <variable>TOUR</variable>
      <action>refresh:LATENCE</action>
    </timer>
    <hbox>
      <button><label>Changer d'hôte</label><action>exit:changer</action></button>
      <button><label>Arrêter</label><action>exit:arreter</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Lecture seule : une mesure, en millisecondes. Rien si l'hôte ne répond pas
# dans la seconde : la courbe garde alors un trou à cet endroit.
latence() {
	hote_valide "$SUPERVISION_HOTE" || exit 1
	LC_ALL=C ping -n -c 1 -W 1 -- "$SUPERVISION_HOTE" 2>/dev/null | sed -n 's/.*time[=<]\([0-9.]*\).*/\1/p' | head -n 1
}

choisir() {
	export DIALOGUE; DIALOGUE=$(dialogue_principal "$SUPERVISION_HOTE" "${1:-100}")
	"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite principal' >/dev/null
}

suite() {
	# La sortie standard de sermo part vers /dev/null : écrire sur la sortie d'erreur.
	exec >&2
	case "$1" in
	principal)
		[ "$EXIT" = suivre ] || exit 0
		[[ "$SEUIL" =~ ^[0-9]+$ ]] || SEUIL=100
		hote_valide "$HOTE" || { echo "Hôte refusé : « $HOTE » (lettres, chiffres, point, deux-points, tiret)."; exit 1; }
		export SUPERVISION_HOTE=$HOTE SUPERVISION_SEUIL=$SEUIL
		export DIALOGUE; DIALOGUE=$(dialogue_suivi "$HOTE" "$SEUIL" "$SUPERVISION_INTERVALLE")
		"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite suivi' >/dev/null
		;;
	suivi)
		[[ "$LATENCE" =~ ^[0-9]+([.][0-9]+)?$ ]] && echo "Dernière mesure vers $SUPERVISION_HOTE : $LATENCE ms."
		[ "$EXIT" = changer ] && choisir "${SUPERVISION_SEUIL:-100}"
		;;
	esac
}

main() {
	case "${1:-}" in
	--suite)   suite "$2"; exit ;;
	--latence) latence; exit ;;
	esac
	[ -n "${1:-}" ] && SERMO=$1
	for c in ping sed head; do
		command -v "$c" >/dev/null || { echo "$c est absent : installez iputils-ping, sed et coreutils." >&2; exit 1; }
	done
	[[ "$SUPERVISION_INTERVALLE" =~ ^[1-9][0-9]?$ ]] || { echo "SUPERVISION_INTERVALLE doit être un entier de 1 à 99 : $SUPERVISION_INTERVALLE" >&2; exit 1; }
	hote_valide "$SUPERVISION_HOTE" || { echo "SUPERVISION_HOTE refusé : $SUPERVISION_HOTE" >&2; exit 1; }
	choisir 100
}

[ "${BASH_SOURCE[0]}" = "$0" ] && main "$@"
