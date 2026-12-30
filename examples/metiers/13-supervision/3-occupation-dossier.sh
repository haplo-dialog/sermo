#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Métier   : Supervision, tableaux de bord
# Besoin   : savoir ce qui remplit un dossier : la part de chacun de ses plus gros sous-dossiers, d'un coup d'œil
# Enrobe   : du (lecture seule, sans changer de système de fichiers)
# Ports    : gtk3sermo ou qt6sermo conseillés ; htmlsermo pour une page à envoyer
# Terminal : l'anneau devient une barre par sous-dossier ; la liste et les tailles restent
# Usage    : ./3-occupation-dossier.sh [binaire sermo] [dossier]
#            SUPERVISION_DOSSIER : dossier examiné (défaut : le dossier personnel)
#
# L'anneau demande le paquet facultatif libsermo-rendus1. Sans lui, ou sur
# ncurses, le même dialogue montre une barre par sous-dossier et rend les mêmes
# valeurs. Rien n'est modifié : le script ne fait que lire.

export SERMO="${SERMO:-sermo}"
# Le script lui-même, pour --do : le shell de sermo lit la variable, sans
# citation à refaire (printf %q écrit $'…' en locale C, que dash lit de travers).
export SERMO_SCRIPT="$0"
export SUPERVISION_DOSSIER="${SUPERVISION_DOSSIER:-$HOME}"
PARTS_MAX=8     # sept sous-dossiers au plus, et « le reste » ; un anneau en porte douze

# Échappe une valeur avant de l'insérer dans le XML.
xml() { local s=${1//&/"&amp;"}; s=${s//</"&lt;"}; s=${s//>/"&gt;"}; printf '%s' "${s//\"/"&quot;"}"; }

# Arguments : une ligne « nom|taille en Mo » par part, la plus grosse d'abord ; dossier examiné.
dialogue_principal() {
	local parts=${1:-$'Vidéos|5120\nPhotos|2890\nDocuments|1250\nTéléchargements|740\nle reste|410'} dossier=${2:-/home/demo}
	local i nom mo total=0
	while IFS='|' read -r nom mo; do [ -n "$nom" ] && total=$((total + mo)); done <<< "$parts"
	[ "$total" -gt 0 ] || total=1
	cat <<XML
<window title="Occupation d'un dossier" default-width="640">
  <vbox>
    <text><label>$(xml "$dossier") — $(xml "$total") Mo en tout</label></text>
    <hbox>
      <frame label="Parts (le numéro renvoie à la liste)">
        <hbox render="ring">
$(i=0; while IFS='|' read -r nom mo; do
	[ -n "$nom" ] || continue
	i=$((i + 1))
	printf '          <levelbar range-min="0" range-max="%s"><variable>PART_%d</variable><default>%s</default></levelbar>\n' "$(xml "$total")" "$i" "$(xml "$mo")"
done <<< "$parts")
        </hbox>
      </frame>
      <frame label="Sous-dossiers">
        <grid columns="3" row-spacing="4" column-spacing="12">
$(i=0; while IFS='|' read -r nom mo; do
	[ -n "$nom" ] || continue
	i=$((i + 1))
	printf '          <text><label>%d</label></text>\n' "$i"
	printf '          <text><label>%s</label></text>\n' "$(xml "$nom")"
	printf '          <text><label>%s Mo</label></text>\n' "$(xml "$mo")"
done <<< "$parts")
        </grid>
      </frame>
    </hbox>
    <hbox>
      <button><label>Fermer</label><action>exit:fermer</action></button>
      <button><label>Autre dossier…</label><action>exit:choisir</action></button>
      <button><label>Actualiser</label><action>exit:actualiser</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Argument : dossier proposé.
dialogue_choix() {
	local dossier=${1:-/home/demo}
	cat <<XML
<window title="Dossier à examiner" default-width="520">
  <vbox>
    <frame label="Dossier">
      <vbox>
        <text><label>Chemin complet :</label></text>
        <entry><variable>DOSSIER</variable><default>$(xml "$dossier")</default></entry>
      </vbox>
    </frame>
    <hbox>
      <button><label>Annuler</label><action>exit:annuler</action></button>
      <button><label>Examiner</label><action>exit:examiner</action></button>
    </hbox>
  </vbox>
</window>
XML
}

# Lecture seule : « nom|Mo » par sous-dossier, les plus gros d'abord, PARTS_MAX
# lignes au plus ; ce qui dépasse, et les fichiers posés à la racine du dossier,
# sont rangés dans « le reste ». Les parts de moins d'un Mo sont laissées de côté.
parts() {
	local dossier=$1 total
	total=$(du -s -x -B M -- "$dossier" 2>/dev/null | awk '{ sub("M", "", $1); print $1 }')
	[[ "$total" =~ ^[0-9]+$ ]] || total=0
	find "$dossier" -mindepth 1 -maxdepth 1 -type d -print0 2>/dev/null |
		du -s -x -B M --files0-from=- 2>/dev/null |
		sort -t "$(printf '\t')" -k1,1nr |
		awk -F '\t' -v max="$((PARTS_MAX - 1))" -v total="$total" '
			{ sub("M$", "", $1); n = $2; sub(".*/", "", n); gsub("[|]", "/", n)
			  if ($1 < 1) next
			  if (NR <= max) { print n "|" $1; vu += $1 } }
			END { reste = total - vu; if (reste >= 1) print "le reste|" reste }'
}

afficher() {
	local dossier lignes
	dossier=$(realpath -e -- "$1" 2>/dev/null) && [ -d "$dossier" ] ||
		{ echo "Dossier introuvable : $1" >&2; exit 1; }
	export SUPERVISION_DOSSIER=$dossier
	lignes=$(parts "$dossier")
	[ -n "$lignes" ] || { echo "Rien de mesurable dans $dossier (vide, ou moins d'un Mo)." >&2; exit 1; }
	export DIALOGUE; DIALOGUE=$(dialogue_principal "$lignes" "$dossier")
	"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite principal' >/dev/null
}

suite() {
	# La sortie standard de sermo part vers /dev/null : écrire sur la sortie d'erreur.
	exec >&2
	case "$1" in
	principal)
		case "$EXIT" in
		actualiser) afficher "$SUPERVISION_DOSSIER" ;;
		choisir)
			export DIALOGUE; DIALOGUE=$(dialogue_choix "$SUPERVISION_DOSSIER")
			"$SERMO" --program=DIALOGUE --do='"$SERMO_SCRIPT" --suite choix' >/dev/null
			;;
		esac
		;;
	choix)
		[ "$EXIT" = examiner ] || exit 0
		[ -n "$DOSSIER" ] || { echo "Aucun dossier donné."; exit 1; }
		afficher "$DOSSIER"
		;;
	esac
}

main() {
	if [ "${1:-}" = --suite ]; then suite "$2"; exit; fi
	[ -n "${1:-}" ] && SERMO=$1
	[ -n "${2:-}" ] && SUPERVISION_DOSSIER=$2
	for c in du find sort awk realpath; do
		command -v "$c" >/dev/null || { echo "$c est absent : installez coreutils, findutils et gawk ou mawk." >&2; exit 1; }
	done
	afficher "$SUPERVISION_DOSSIER"
}

[ "${BASH_SOURCE[0]}" = "$0" ] && main "$@"
