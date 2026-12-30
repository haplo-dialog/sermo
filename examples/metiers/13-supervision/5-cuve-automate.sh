#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Métier   : Supervision, tableaux de bord
# Besoin   : suivre la température d'une cuve lue sur un automate, voir si elle sort de sa plage et comment elle a évolué, sans rien écrire vers l'automate
# Enrobe   : la balise <input modbus> de sermo (paquet sermo-source-modbus), lecture seule
# Ports    : lvglsermo sur un écran d'atelier ; gtk3sermo ou qt6sermo au bureau ; ncursessermo par SSH
# Terminal : le cadran et la courbe deviennent deux barres de caractères : la valeur reste, l'évolution se perd
# Usage    : ./5-cuve-automate.sh [binaire sermo]
#            CUVE_HOTE (défaut 127.0.0.1) · CUVE_PORT (défaut 5020, le faux automate ; 502 pour un vrai)
#            CUVE_ESCLAVE (défaut 1) · CUVE_REGISTRE (défaut 1) · CUVE_DIVISEUR (défaut 10 : dixièmes de degré)
#            CUVE_MIN, CUVE_MAX : plage admise en °C (défauts 15 et 60) · CUVE_INTERVALLE en s (défaut 2)
#            Essai sans automate : ../../modbus/faux-automate.py & puis ./5-cuve-automate.sh
#
# Le cadran et la courbe demandent le paquet facultatif libsermo-rendus1. Sans
# lui, ou sur ncurses, le même dialogue montre deux barres ordinaires et rend
# les mêmes valeurs. Rien n'est jamais écrit vers l'automate.

export SERMO="${SERMO:-sermo}"
export CUVE_HOTE="${CUVE_HOTE:-127.0.0.1}"
export CUVE_PORT="${CUVE_PORT:-5020}"
export CUVE_ESCLAVE="${CUVE_ESCLAVE:-1}"
export CUVE_REGISTRE="${CUVE_REGISTRE:-1}"
export CUVE_DIVISEUR="${CUVE_DIVISEUR:-10}"
export CUVE_MIN="${CUVE_MIN:-15}"
export CUVE_MAX="${CUVE_MAX:-60}"
export CUVE_INTERVALLE="${CUVE_INTERVALLE:-2}"

# Échappe une valeur avant de l'insérer dans le XML.
xml() { local s=${1//&/"&amp;"}; s=${s//</"&lt;"}; s=${s//>/"&gt;"}; printf '%s' "${s//\"/"&quot;"}"; }

# Arguments : adresse Modbus tout-en-un ; plage admise (bas, haut) en °C ; secondes entre deux lectures.
# Le cadran et la courbe lisent la MÊME adresse : sermo ne fait qu'une connexion par tour.
dialogue_principal() {
	local adresse=${1:-tcp://127.0.0.1:5020?esclave=1&registre=1&diviseur=10} bas=${2:-15} haut=${3:-60} intervalle=${4:-2}
	cat <<XML
<window title="Température de la cuve" default-width="640">
  <vbox>
    <text><label>Plage admise : de $(xml "$bas") à $(xml "$haut") °C ; l'arc et la courbe changent de teinte en dehors</label></text>
    <hbox>
      <frame label="Maintenant (°C, de 0 à 100)">
        <levelbar render="gauge" range-min="0" range-max="100" threshold-low="$(xml "$bas")" threshold-high="$(xml "$haut")"><variable>CUVE</variable><input modbus>$(xml "$adresse")</input></levelbar>
      </frame>
      <frame label="Dernières lectures">
        <levelbar render="trend" trend-points="90" range-min="0" range-max="100" threshold-low="$(xml "$bas")" threshold-high="$(xml "$haut")"><variable>CUVE_COURBE</variable><input modbus>$(xml "$adresse")</input></levelbar>
      </frame>
    </hbox>
    <timer interval="$(xml "$intervalle")" visible="false">
      <variable>TOUR</variable>
      <action>refresh:CUVE</action>
      <action>refresh:CUVE_COURBE</action>
    </timer>
    <hbox>
      <button><label>Fermer</label><action>exit:fermer</action></button>
    </hbox>
  </vbox>
</window>
XML
}

entier() { [[ "$1" =~ ^[0-9]+$ ]] && [ "$1" -ge "$2" ] && [ "$1" -le "$3" ]; }

main() {
	[ -n "${1:-}" ] && SERMO=$1
	# Chaque morceau de l'adresse est contrôlé avant d'y entrer : un « & » ou un
	# « ? » dans le nom de l'hôte y ajouterait un paramètre.
	[[ "$CUVE_HOTE" =~ ^[A-Za-z0-9][A-Za-z0-9.-]{0,252}$ ]] || { echo "CUVE_HOTE refusé : $CUVE_HOTE" >&2; exit 1; }
	entier "$CUVE_PORT" 1 65535      || { echo "CUVE_PORT doit être un entier de 1 à 65535 : $CUVE_PORT" >&2; exit 1; }
	entier "$CUVE_ESCLAVE" 0 255     || { echo "CUVE_ESCLAVE doit être un entier de 0 à 255 : $CUVE_ESCLAVE" >&2; exit 1; }
	entier "$CUVE_REGISTRE" 1 65536  || { echo "CUVE_REGISTRE doit être un entier de 1 à 65536 : $CUVE_REGISTRE" >&2; exit 1; }
	entier "$CUVE_DIVISEUR" 1 100000 || { echo "CUVE_DIVISEUR doit être un entier de 1 à 100000 : $CUVE_DIVISEUR" >&2; exit 1; }
	entier "$CUVE_MIN" 0 100 && entier "$CUVE_MAX" 0 100 && [ "$CUVE_MIN" -lt "$CUVE_MAX" ] ||
		{ echo "CUVE_MIN et CUVE_MAX doivent être deux entiers de 0 à 100, le premier plus petit : $CUVE_MIN, $CUVE_MAX" >&2; exit 1; }
	entier "$CUVE_INTERVALLE" 1 99   || { echo "CUVE_INTERVALLE doit être un entier de 1 à 99 : $CUVE_INTERVALLE" >&2; exit 1; }
	export DIALOGUE
	DIALOGUE=$(dialogue_principal "tcp://$CUVE_HOTE:$CUVE_PORT?esclave=$CUVE_ESCLAVE&registre=$CUVE_REGISTRE&diviseur=$CUVE_DIVISEUR" \
		"$CUVE_MIN" "$CUVE_MAX" "$CUVE_INTERVALLE")
	"$SERMO" --program=DIALOGUE >/dev/null
}

[ "${BASH_SOURCE[0]}" = "$0" ] && main "$@"
