#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Métier   : Supervision, tableaux de bord
# Besoin   : comparer six ressources d'un serveur sur une seule figure, pour voir laquelle approche de sa limite, et garder le profil du jour
# Enrobe   : lecture de /proc/loadavg, /proc/meminfo et /proc/sys/fs/file-nr ; nproc ; df ; tee -a (profils CSV)
# Ports    : gtk3sermo ou qt6sermo conseillés ; ncursessermo par SSH
# Terminal : la figure devient six barres de caractères, une par ressource ; les valeurs sont les mêmes
# Usage    : ./4-profil-serveur.sh [binaire sermo]
#            SERMO_A_BLANC=0 pour agir pour de vrai (défaut : la commande est affichée)
#            SUPERVISION_DONNEES : dossier des profils (défaut ~/supervision)
#            SUPERVISION_DISQUE  : point de montage suivi (défaut /)
#
# La figure demande le paquet facultatif libsermo-rendus1. Sans lui, ou sur
# ncurses, le même dialogue montre six barres ordinaires et rend les mêmes valeurs.

export SERMO="${SERMO:-sermo}"
export SERMO_A_BLANC="${SERMO_A_BLANC:-1}"
# Le script lui-même, pour --do : le shell de sermo lit la variable, sans
# citation à refaire (printf %q écrit $'…' en locale C, que dash lit de travers).
export SERMO_SCRIPT="$0"
export SUPERVISION_DONNEES="${SUPERVISION_DONNEES:-$HOME/supervision}"
export SUPERVISION_DISQUE="${SUPERVISION_DISQUE:-/}"
PROFILS="$SUPERVISION_DONNEES/profils.csv"
ENTETE='horodatage;machine;processeur_pct;memoire_pct;echange_pct;disque_pct;inodes_pct;fichiers_pct'
# Les six axes, dans l'ordre de la figure : nom de la variable, libellé.
AXES=$'PROCESSEUR|Processeur (charge par cœur)\nMEMOIRE|Mémoire occupée\nECHANGE|Espace d\'échange occupé\nDISQUE|Disque occupé\nINODES|Inodes occupés\nFICHIERS|Fichiers ouverts (part du plafond)'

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

# Arguments : six valeurs en % (de 0 à 100), dans l'ordre des axes ; nom de la machine.
dialogue_principal() {
	local valeurs=("${1:-42}" "${2:-71}" "${3:-5}" "${4:-88}" "${5:-12}" "${6:-3}") machine=${7:-serveur-demo}
	local i variable libelle
	cat <<XML
<window title="Profil du serveur" default-width="660">
  <vbox>
    <text><label>$(xml "$machine") — en % de chaque limite ; plus la figure approche du bord, plus la ressource est tendue</label></text>
    <hbox>
      <frame label="Profil (le numéro renvoie à la liste)">
        <vbox render="shape">
$(i=0; while IFS='|' read -r variable libelle; do
	printf '          <levelbar range-min="0" range-max="100"><variable>%s</variable><default>%s</default></levelbar>\n' "$variable" "$(xml "${valeurs[$i]}")"
	i=$((i + 1))
done <<< "$AXES")
        </vbox>
      </frame>
      <frame label="Ressources">
        <grid columns="3" row-spacing="4" column-spacing="12">
$(i=0; while IFS='|' read -r variable libelle; do
	printf '          <text><label>%d</label></text>\n' "$((i + 1))"
	printf '          <text><label>%s</label></text>\n' "$(xml "$libelle")"
	printf '          <text><label>%s %%</label></text>\n' "$(xml "${valeurs[$i]}")"
	i=$((i + 1))
done <<< "$AXES")
        </grid>
      </frame>
    </hbox>
    <hbox>
      <button><label>Fermer</label><action>exit:fermer</action></button>
      <button><label>Actualiser</label><action>exit:actualiser</action></button>
      <button><label>Enregistrer le profil</label><action>exit:enregistrer</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Un pourcentage entier de 0 à 100 : part / total, ou 0 si le total est nul.
part() { local a=$1 b=$2; [[ "$a" =~ ^[0-9]+$ ]] && [[ "$b" =~ ^[1-9][0-9]*$ ]] || { echo 0; return; }; a=$((a * 100 / b)); [ "$a" -gt 100 ] && a=100; echo "$a"; }

# Lecture seule : les six valeurs, dans l'ordre des axes.
mesures() {
	local coeurs processeur mt md st sl disque inodes ouverts plafond
	coeurs=$(nproc 2>/dev/null); [[ "$coeurs" =~ ^[1-9][0-9]*$ ]] || coeurs=1
	processeur=$(awk -v n="$coeurs" '{ v = int($1 * 100 / n + 0.5); if (v > 100) v = 100; print v }' /proc/loadavg)
	mt=$(awk '/^MemTotal:/ { print $2 }' /proc/meminfo); md=$(awk '/^MemAvailable:/ { print $2 }' /proc/meminfo)
	st=$(awk '/^SwapTotal:/ { print $2 }' /proc/meminfo); sl=$(awk '/^SwapFree:/ { print $2 }' /proc/meminfo)
	disque=$(df -P -- "$SUPERVISION_DISQUE" 2>/dev/null | awk 'NR == 2 { sub("%", "", $5); print $5 }')
	inodes=$(df -P -i -- "$SUPERVISION_DISQUE" 2>/dev/null | awk 'NR == 2 { sub("%", "", $5); print $5 }')
	read -r ouverts _ plafond < /proc/sys/fs/file-nr 2>/dev/null
	[[ "$disque" =~ ^[0-9]+$ ]] || disque=0
	[[ "$inodes" =~ ^[0-9]+$ ]] || inodes=0      # un système de fichiers sans inodes comptés : « - »
	[[ "$mt" =~ ^[0-9]+$ ]] && [[ "$md" =~ ^[0-9]+$ ]] || { mt=0; md=0; }
	[[ "$st" =~ ^[0-9]+$ ]] && [[ "$sl" =~ ^[0-9]+$ ]] || { st=0; sl=0; }
	printf '%s %s %s %s %s %s\n' "${processeur:-0}" "$(part $((mt - md)) "$mt")" "$(part $((st - sl)) "$st")" \
		"$disque" "$inodes" "$(part "${ouverts:-0}" "${plafond:-0}")"
}

afficher() {
	local v
	read -r -a v < <(mesures)
	export DIALOGUE; DIALOGUE=$(dialogue_principal "${v[@]}" "$(uname -n)")
	"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite principal' >/dev/null
}

suite() {
	# La sortie standard de sermo part vers /dev/null : écrire sur la sortie d'erreur.
	exec >&2
	case "$1" in
	principal)
		case "$EXIT" in
		actualiser)
			afficher
			;;
		enregistrer)
			# Les valeurs enregistrées sont celles affichées (rendues par les jauges).
			local v ligne
			for v in "$PROCESSEUR" "$MEMOIRE" "$ECHANGE" "$DISQUE" "$INODES" "$FICHIERS"; do
				[[ "$v" =~ ^[0-9]+([.][0-9]+)?$ ]] || { echo "Valeur illisible rendue par le dialogue : « $v »."; exit 1; }
			done
			ligne="$(date '+%F %T');$(uname -n);$PROCESSEUR;$MEMOIRE;$ECHANGE;$DISQUE;$INODES;$FICHIERS"
			[ -e "$PROFILS" ] || ligne=$ENTETE$'\n'$ligne
			printf '%s\n' "$ligne" | sed 's/^/Ligne : /'
			agir mkdir -p -- "$SUPERVISION_DONNEES"
			printf '%s\n' "$ligne" | agir tee -a -- "$PROFILS"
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
	afficher
}

[ "${BASH_SOURCE[0]}" = "$0" ] && main "$@"
