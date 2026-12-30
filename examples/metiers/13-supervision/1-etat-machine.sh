#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Métier   : Supervision, tableaux de bord
# Besoin   : voir d'un coup d'œil la charge, la mémoire et le disque d'une machine, savoir si un seuil est passé, garder le relevé
# Enrobe   : lecture de /proc/loadavg et /proc/meminfo ; nproc ; df ; tee -a (relevés CSV)
# Ports    : gtk3sermo conseillé ; lvglsermo sur un écran dédié ; ncursessermo par SSH
# Terminal : les trois cadrans deviennent trois barres de caractères ; les valeurs sont les mêmes
# Usage    : ./1-etat-machine.sh [binaire sermo]
#            SERMO_A_BLANC=0 pour agir pour de vrai (défaut : la commande est affichée)
#            SUPERVISION_DONNEES : dossier des relevés (défaut ~/supervision)
#            SUPERVISION_DISQUE  : point de montage suivi (défaut /)
#
# Les cadrans demandent le paquet facultatif libsermo-rendus1. Sans lui, ou sur
# ncurses, le même dialogue montre trois barres ordinaires et rend les mêmes valeurs.

export SERMO="${SERMO:-sermo}"
export SERMO_A_BLANC="${SERMO_A_BLANC:-1}"
# Le script lui-même, pour --do : le shell de sermo lit la variable, sans
# citation à refaire (printf %q écrit $'…' en locale C, que dash lit de travers).
export SERMO_SCRIPT="$0"
export SUPERVISION_DONNEES="${SUPERVISION_DONNEES:-$HOME/supervision}"
export SUPERVISION_DISQUE="${SUPERVISION_DISQUE:-/}"
RELEVES="$SUPERVISION_DONNEES/etat-machine.csv"
ENTETE='horodatage;machine;charge_pct;memoire_pct;disque_pct;seuil_pct;alerte'

# Échappe une valeur avant de l'insérer dans le XML.
xml() { local s=${1//&/"&amp;"}; s=${s//</"&lt;"}; s=${s//>/"&gt;"}; printf '%s' "${s//\"/"&quot;"}"; }

# Lance une commande, ou l'affiche seulement en mode à blanc.
agir() {
	if [ "$SERMO_A_BLANC" = 1 ]; then
		printf 'à blanc :'; printf ' %q' "$@"; printf '\n'
	else
		"$@"
	fi
}

# Arguments : charge, mémoire, disque (en % de 0 à 100) ; seuil d'alerte ; nom de la machine.
dialogue_principal() {
	local charge=${1:-35} memoire=${2:-62} disque=${3:-88} seuil=${4:-80} machine=${5:-serveur-demo}
	cat <<XML
<window title="État de la machine" default-width="620">
  <vbox>
    <text><label>$(xml "$machine") — en % ; l'arc change de teinte au-dessus du seuil</label></text>
    <hbox>
      <frame label="Charge (par cœur)">
        <levelbar render="gauge" range-min="0" range-max="100" threshold-high="$(xml "$seuil")"><variable>CHARGE</variable><default>$(xml "$charge")</default></levelbar>
      </frame>
      <frame label="Mémoire occupée">
        <levelbar render="gauge" range-min="0" range-max="100" threshold-high="$(xml "$seuil")"><variable>MEMOIRE</variable><default>$(xml "$memoire")</default></levelbar>
      </frame>
      <frame label="Disque occupé">
        <levelbar render="gauge" range-min="0" range-max="100" threshold-high="$(xml "$seuil")"><variable>DISQUE</variable><default>$(xml "$disque")</default></levelbar>
      </frame>
    </hbox>
    <frame label="Alerte">
      <vbox>
        <text><label>Seuil d'alerte (%) :</label></text>
        <hscale range-min="50" range-max="99" range-step="1" draw-value="true"><variable>SEUIL</variable><default>$(xml "$seuil")</default></hscale>
      </vbox>
    </frame>
    <hbox>
      <button><label>Fermer</label><action>exit:fermer</action></button>
      <button><label>Actualiser</label><action>exit:actualiser</action></button>
      <button><label>Enregistrer le relevé</label><action>exit:enregistrer</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Lecture seule : « charge mémoire disque », trois entiers de 0 à 100.
mesures() {
	local coeurs charge total dispo disque
	coeurs=$(nproc 2>/dev/null); [[ "$coeurs" =~ ^[1-9][0-9]*$ ]] || coeurs=1
	charge=$(awk -v n="$coeurs" '{ v = int($1 * 100 / n + 0.5); if (v > 100) v = 100; print v }' /proc/loadavg)
	total=$(awk '/^MemTotal:/ { print $2 }' /proc/meminfo)
	dispo=$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo)
	[[ "$total" =~ ^[1-9][0-9]*$ ]] && [[ "$dispo" =~ ^[0-9]+$ ]] || { total=1; dispo=1; }
	disque=$(df -P -- "$SUPERVISION_DISQUE" 2>/dev/null | awk 'NR == 2 { sub("%", "", $5); print $5 }')
	[[ "$disque" =~ ^[0-9]+$ ]] || disque=0
	printf '%s %s %s\n' "${charge:-0}" $(( (total - dispo) * 100 / total )) "$disque"
}

afficher() {
	local c m d
	read -r c m d < <(mesures)
	export DIALOGUE; DIALOGUE=$(dialogue_principal "$c" "$m" "$d" "${1:-80}" "$(uname -n)")
	"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite principal' >/dev/null
}

suite() {
	# La sortie standard de sermo part vers /dev/null : écrire sur la sortie d'erreur.
	exec >&2
	case "$1" in
	principal)
		[[ "$SEUIL" =~ ^[0-9]+$ ]] || SEUIL=80
		case "$EXIT" in
		actualiser)
			afficher "$SEUIL"
			;;
		enregistrer)
			# Les valeurs enregistrées sont celles affichées (rendues par les cadrans).
			local v alerte=non ligne
			for v in "$CHARGE" "$MEMOIRE" "$DISQUE"; do
				[[ "$v" =~ ^[0-9]+([.][0-9]+)?$ ]] || { echo "Valeur illisible rendue par le dialogue : « $v »."; exit 1; }
				awk -v a="$v" -v b="$SEUIL" 'BEGIN { exit !(a >= b) }' && alerte=OUI
			done
			[ "$alerte" = OUI ] && echo "ALERTE : une mesure a passé le seuil de $SEUIL %."
			ligne="$(date '+%F %T');$(uname -n);$CHARGE;$MEMOIRE;$DISQUE;$SEUIL;$alerte"
			[ -e "$RELEVES" ] || ligne=$ENTETE$'\n'$ligne
			printf '%s\n' "$ligne" | sed 's/^/Ligne : /'
			agir mkdir -p -- "$SUPERVISION_DONNEES"
			printf '%s\n' "$ligne" | agir tee -a -- "$RELEVES"
			;;
		esac
		;;
	esac
}

main() {
	if [ "${1:-}" = --suite ]; then suite "$2"; exit; fi
	[ -n "${1:-}" ] && SERMO=$1
	for c in awk df nproc tee; do
		command -v "$c" >/dev/null || { echo "$c est absent : installez coreutils et gawk ou mawk." >&2; exit 1; }
	done
	[ -r /proc/loadavg ] && [ -r /proc/meminfo ] || { echo "/proc/loadavg ou /proc/meminfo illisible : /proc n'est pas monté ?" >&2; exit 1; }
	[ -d "$SUPERVISION_DISQUE" ] || { echo "SUPERVISION_DISQUE n'est pas un dossier : $SUPERVISION_DISQUE" >&2; exit 1; }
	afficher 80
}

[ "${BASH_SOURCE[0]}" = "$0" ] && main "$@"
