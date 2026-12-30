#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# sermoman-mcp/tests/verifie-exemple-par-nom.sh — haplo-dialog — 2026
#
# Tout exemple qui est dans les données se demande par son nom.
#
# POURQUOI
#
# « showcase » est un dossier de six scripts. sermo_example n'en rendait que le
# premier, et ne disait pas le nom des cinq autres : l'exemple des rendus des
# jauges (06-rendus.sh) était livré, mais un assistant ne pouvait pas le
# demander (vu le 2026-12-28 en interrogeant le serveur du paquet). Et aucun
# exemple ne s'appelait « levelbar ».
#
# CE QUI EST TENU
#   - la liste nomme « showcase/06-rendus » et « levelbar » ;
#   - « showcase/06-rendus » rend le script des rendus (il contient render=) ;
#   - « levelbar » rend un dialogue qui montre les quatre rendus ;
#   - « showcase » rend toujours son premier script, et dit comment demander
#     les autres ;
#   - un nom qui sort du dossier (« showcase/../../server ») est refusé.
#
# Usage : verifie-exemple-par-nom.sh [serveur.py]     (défaut : ../server.py)
# Codes : 0 = tient · 1 = un défaut · 77 = python3 absent
set -u
ICI=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
SERVEUR="${1:-$ICI/../server.py}"
command -v python3 >/dev/null || { echo "IGNORÉ : python3 manquant" >&2; exit 77; }
[ -f "$SERVEUR" ] || { echo "serveur introuvable : $SERVEUR" >&2; exit 1; }
T=$(mktemp -d) || exit 77; trap 'rm -rf "$T"' EXIT

python3 -I - > "$T/req.jsonl" <<'PY'
import json
def appel(i, args): return {"jsonrpc": "2.0", "id": i, "method": "tools/call", "params": {"name": "sermo_example", "arguments": args}}
m = [{"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": "2025-06-18", "capabilities": {}, "clientInfo": {"name": "verifie", "version": "0"}}},
     {"jsonrpc": "2.0", "method": "notifications/initialized"},
     appel(2, {}), appel(3, {"name": "showcase/06-rendus"}), appel(4, {"name": "levelbar"}),
     appel(5, {"name": "showcase"}), appel(6, {"name": "showcase/../../server"}),
     appel(7, {"name": "showcase/06-rendus.sh"})]
for x in m: print(json.dumps(x))
PY
timeout 60 python3 -I "$SERVEUR" < "$T/req.jsonl" > "$T/rep.jsonl" 2> "$T/erreurs"
verdict=$(python3 -I - "$T/rep.jsonl" <<'PY'
import json, sys
r = {}
for l in open(sys.argv[1], encoding="utf-8"):
    try: d = json.loads(l)
    except ValueError: continue
    if "result" in d: r[d.get("id")] = " ".join(c.get("text", "") for c in d["result"].get("content", []))
err = []
liste = r.get(2, "").split("----------")[0]
for nom in ("showcase/06-rendus", "showcase/01-formulaire", "levelbar"):
    if nom not in liste: err.append("la liste ne nomme pas « %s »" % nom)
if 'render="gauge"' not in r.get(3, "") or 'render="shape"' not in r.get(3, ""):
    err.append("« showcase/06-rendus » ne rend pas le script des rendus")
if any('render="%s"' % v not in r.get(4, "") for v in ("gauge", "trend", "ring", "shape")):
    err.append("« levelbar » ne montre pas les quatre rendus")
if "01-formulaire" not in r.get(5, "") and "<window" not in r.get(5, ""):
    err.append("« showcase » ne rend plus son premier script")
if "showcase/06-rendus" not in r.get(5, ""):
    err.append("« showcase » ne dit pas comment demander ses autres scripts")
if "introuvable" not in r.get(6, "") or "import " in r.get(6, ""):
    err.append("un nom qui sort du dossier n'est pas refusé")
if r.get(7, "x") != r.get(3, "y"):
    err.append("« showcase/06-rendus.sh » (avec l'extension) ne rend pas le même script")
print("\n".join(err) if err else "OK")
PY
)
if [ "$verdict" != OK ]; then
    echo "ECHEC : sermo_example ne sert pas tous les exemples par leur nom"
    printf '%s\n' "$verdict" | sed 's/^/  /'
    exit 1
fi
echo "OK : la liste nomme chaque script de showcase et « levelbar » ; « showcase/06-rendus » et « levelbar » rendent les rendus ; un nom hors du dossier est refusé"
