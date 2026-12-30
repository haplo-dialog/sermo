#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_ncurses_erreurs.sh — haplo-dialog — 2026 — GPL-2.0-or-later
#
# ncurses dessine son écran sur le terminal ; la sortie d'erreur est ce même
# terminal. Jusqu'à la 3.4.0, tout ce qui s'y écrivait pendant le dialogue —
# les messages de sermo (« contient de la syntaxe shell ») comme les erreurs
# des commandes lancées (« ls: impossible d'accéder… ») — tombait PAR-DESSUS
# l'écran et le brouillait (vu le 2026-12-27 sur une capture pour le site).
#
# Ce que la garde tient, dans un vrai pseudo-terminal (script(1)) :
#   1. pendant que l'écran est ouvert, rien de la sortie d'erreur n'arrive au
#      terminal ;
#   2. à la fermeture, tout ce qui a été retenu est rendu : rien n'est perdu ;
#   3. avec « 2>fichier », rien n'est retenu : le fichier reçoit tout.
#
# Mesure : dans ce que le terminal a reçu, les deux marques (le message de
# sermo, l'erreur de la commande) sont cherchées avant et après la séquence
# qui quitte l'écran alterné (rmcup, « ESC [ ? 1049 l »).
#
# Usage : garde_ncurses_erreurs.sh <ncursessermo>
# Codes : 0 = tient · 1 = défaut · 2 = outil ou binaire manquant
set -u
export LC_ALL=C
BIN="${1:?usage: garde_ncurses_erreurs.sh /chemin/vers/ncursessermo}"
[[ -x "$BIN" ]] || { echo "binaire introuvable : $BIN" >&2; exit 2; }
BIN=$(readlink -f -- "$BIN")
for t in script python3 timeout; do command -v "$t" >/dev/null || { echo "outil manquant : $t" >&2; exit 2; }; done
T=$(mktemp -d) || exit 2; trap 'rm -rf "$T"' EXIT
E=0

# Une commande à syntaxe shell (message de sermo) qui écrit elle-même une
# erreur (ls sur un chemin absent). Elle est lancée une première fois avant que
# l'écran s'ouvre (ce qui ne brouille rien), puis rejouée par « refresh » écran
# OUVERT : c'est ce second passage que la garde mesure. Le minuteur ferme ensuite.
GARDE_N='<window title="garde"><vbox><text><label>ecran ouvert</label></text><entry><variable>V</variable><input>ls /inexistant-garde-ncurses; echo valeur</input></entry><timer visible="false" milliseconds="true" interval="700"><variable>M</variable><action>refresh:V</action><action>exit:fin</action></timer></vbox></window>'
export GARDE_N

# positions <fichier> : « smcup rmcup sermo_pendant sermo_apres cmd_pendant cmd_apres »
# (positions des séquences d'écran ; nombre de marques écran ouvert, puis après rmcup)
positions() {
    python3 -I - "$1" <<'FIN'
import sys
d = open(sys.argv[1], 'rb').read()
smcup, rmcup = d.find(b'\x1b[?1049h'), d.rfind(b'\x1b[?1049l')
def compte(marque):          # (pendant que l'écran est ouvert, après sa fermeture)
    if smcup < 0 or rmcup < 0:
        return d.count(marque), 0
    return d[smcup:rmcup].count(marque), d[rmcup:].count(marque)
a = compte(b'syntaxe shell'); b = compte(b'inexistant-garde-ncurses')
# la commande est citée dans le message de sermo : l'erreur de ls, elle, dit « ls: »
c = compte(b'ls: ')
print(smcup, rmcup, a[0], a[1], c[0], c[1])
FIN
}

# --- 1 et 2. Dans un pseudo-terminal : rien pendant l'écran, tout après ------
( cd "$T" && TERM=xterm timeout 30 script -qfec "'$BIN' --program=GARDE_N" "$T/terminal.txt" >/dev/null 2>&1 )
[ -s "$T/terminal.txt" ] || { echo "ECHEC DU TEMOIN : le pseudo-terminal n'a rien reçu"; exit 1; }
read -r smcup rmcup sa sp ca cp < <(positions "$T/terminal.txt")
{ [ "$smcup" -ge 0 ] && [ "$rmcup" -gt "$smcup" ]; } \
    || { echo "ECHEC DU TEMOIN : l'écran alterné n'a pas été ouvert puis quitté (smcup $smcup, rmcup $rmcup) — rien n'est mesuré"; exit 1; }
[ $((sa + sp)) -ge 1 ] || { echo "ECHEC : le message de sermo du refresh (« syntaxe shell ») n'arrive jamais au terminal — il est perdu, ou le refresh n'a pas eu lieu"; E=1; }
[ $((ca + cp)) -ge 1 ] || { echo "ECHEC : l'erreur de la commande du refresh (« ls: ») n'arrive jamais au terminal — elle est perdue, ou le refresh n'a pas eu lieu"; E=1; }
[ "$sa" -eq 0 ] || { echo "ECHEC : le message de sermo s'écrit sur l'écran ouvert ($sa fois)"; E=1; }
[ "$ca" -eq 0 ] || { echo "ECHEC : l'erreur de la commande s'écrit sur l'écran ouvert ($ca fois)"; E=1; }

# --- 3. Avec « 2>fichier » : tout va au fichier, rien au terminal ------------
( cd "$T" && TERM=xterm timeout 30 script -qfec "'$BIN' --program=GARDE_N 2>'$T/erreurs.txt'" "$T/terminal2.txt" >/dev/null 2>&1 )
grep -q 'syntaxe shell' "$T/erreurs.txt" 2>/dev/null || { echo "ECHEC : avec 2>fichier, le message de sermo n'est pas dans le fichier"; E=1; }
grep -q '^ls: ' "$T/erreurs.txt" 2>/dev/null || { echo "ECHEC : avec 2>fichier, l'erreur de la commande n'est pas dans le fichier"; E=1; }
read -r _ _ sa2 sp2 ca2 cp2 < <(positions "$T/terminal2.txt")
[ $((sa2 + sp2 + ca2 + cp2)) -eq 0 ] || { echo "ECHEC : avec 2>fichier, des messages arrivent quand même au terminal"; E=1; }

[ -n "${GARDE_GARDER:-}" ] && cp "$T"/*.txt "$GARDE_GARDER"/ 2>/dev/null
[ "$E" -eq 0 ] || exit 1
echo "OK : écran ouvert sans un mot de la sortie d'erreur ; à la fermeture, le message de sermo ($sp) et l'erreur de la commande ($cp) sont rendus ; avec 2>fichier, tout va au fichier"
