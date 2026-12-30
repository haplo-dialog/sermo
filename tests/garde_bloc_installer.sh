#!/bin/bash
# SPDX-License-Identifier: GPL-2.0-or-later
# tests/garde_bloc_installer.sh — haplo-dialog — 2026 — GPL-2.0-or-later
#
# Le bloc « télécharger, vérifier, installer » que la documentation fait copier
# enchaînait ses commandes sans condition : « sudo apt install » partait même
# après un téléchargement manqué, une signature refusée ou une somme fausse
# (relevé avant la 3.4.0). Ce banc EXÉCUTE chaque bloc publié, tel qu'il est
# écrit, avec un faux curl (un dossier local tient lieu de forge), un faux sudo
# (il note l'appel, n'installe rien) et de vraies clés gpg faites pour l'essai.
# L'empreinte attendue du bloc (ligne « E=… ») est remplacée par celle de la clé
# d'essai : c'est la seule retouche.
#   cas valide                     → apt appelé UNE fois, avec les fichiers du bloc
#   un paquet manque sur la forge  → zéro appel
#   signature absente              → zéro appel
#   signature d'une autre clé      → zéro appel
#   paquet absent de la liste      → zéro appel
#   somme différente               → zéro appel
#   fichier signé puis modifié     → zéro appel
# Témoin : l'ancien bloc (sans arrêt) doit être refusé par ce banc.
# Usage : garde_bloc_installer.sh [fichier…]   (défaut : README.md README.en.md
#         MANUEL_UTILISATEUR.md MANUEL_UTILISATEUR.en.md du dépôt)
# Un fichier .txt est pris tel quel comme UN bloc (pages du site, extraites ailleurs).
set -u
RACINE=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd) || exit 2
for o in gpg python3 sha256sum; do command -v "$o" >/dev/null || { echo "outil manquant : $o" >&2; exit 77; }; done
[ $# -gt 0 ] || set -- "$RACINE/README.md" "$RACINE/README.en.md" "$RACINE/MANUEL_UTILISATEUR.md" "$RACINE/MANUEL_UTILISATEUR.en.md"

mkdir -p "$RACINE/_build"
T=$(mktemp -d "$RACINE/_build/bloc-installer.XXXXXX") || exit 2
trap 'rm -rf "$T"' EXIT
fautes=0
faute() { printf 'ECHEC : %s\n' "$*"; fautes=$((fautes + 1)); }

# Deux clés d'essai : la bonne et une étrangère.
cle() {   # cle <dossier> <nom> → écrit l'empreinte sur la sortie
    mkdir -m 700 "$1"
    gpg --homedir "$1" --batch --quiet --pinentry-mode loopback --passphrase '' \
        --quick-generate-key "$2" ed25519 sign never 2>/dev/null || return 1
    gpg --homedir "$1" --batch --with-colons --list-keys 2>/dev/null | awk -F: '$1=="fpr"{print $10; exit}'
}
BONNE=$(cle "$T/k-bonne" "essai bonne <bonne@example.invalid>") && [ -n "$BONNE" ] || { echo "clé d'essai non créée" >&2; exit 77; }
AUTRE=$(cle "$T/k-autre" "essai autre <autre@example.invalid>") && [ -n "$AUTRE" ] || { echo "clé d'essai non créée" >&2; exit 77; }
gpg --homedir "$T/k-bonne" --batch --armor --export > "$T/cle-bonne.asc" 2>/dev/null

# Faux outils. curl : « -fLO <url> » sert le fichier de même nom du dossier FORGE.
mkdir "$T/bin"
cat > "$T/bin/curl" <<'EOF'
#!/bin/sh
for a in "$@"; do u=$a; done
n=${u##*/}
[ -f "$FORGE/$n" ] || { echo "curl: (22) 404 : $n" >&2; exit 22; }
cp "$FORGE/$n" "./$n"
EOF
cat > "$T/bin/sudo" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$APPELS"
EOF
chmod +x "$T/bin/curl" "$T/bin/sudo"

blocs() {   # blocs <fichier> <dossier> : écrit <dossier>/bloc-N, un par bloc d'installation
    python3 -I - "$1" "$2" <<'PY'
import html, io, os, re, sys
t = io.open(sys.argv[1], encoding="utf-8").read()
if sys.argv[1].endswith(".txt"):
    b = [t]
elif sys.argv[1].endswith(".html"):
    b = [html.unescape(re.sub(r"<[^>]+>", "", x)) for x in re.findall(r"<pre[^>]*>(.*?)</pre>", t, re.S)]
else:
    b = re.findall(r"^```[a-z]*\n(.*?)^```", t, re.S | re.M)
n = 0
for x in b:
    if "apt install" in x and "SHA256SUMS" in x:
        n += 1
        io.open(os.path.join(sys.argv[2], "bloc-%d" % n), "w", encoding="utf-8").write(x)
print(n)
PY
}

forge() {   # forge <dossier> <fichiers…> : une forge valide (paquets, sommes signées, clé)
    local d=$1; shift
    mkdir -p "$d"
    for f in "$@"; do printf 'contenu de %s\n' "$f" > "$d/$f"; done
    printf 'autre\n' > "$d/sans-rapport_1_all.deb"
    ( cd "$d" && sha256sum "$@" sans-rapport_1_all.deb > SHA256SUMS )
    gpg --homedir "$T/k-bonne" --batch --yes --armor --detach-sign -o "$d/SHA256SUMS.asc" "$d/SHA256SUMS" 2>/dev/null
    cp "$T/cle-bonne.asc" "$d/cle-haplo-dialog.asc"
}

jouer() {   # jouer <bloc> <forge> → nombre d'appels à sudo sur la sortie ; les appels dans $T/appels
    : > "$T/appels"
    sed "s/^\( *E=\)[0-9A-Fa-f]\{40\}/\1$BONNE/" "$1" > "$T/bloc-joue"
    ( cd "$T" && HOME="$T/maison" TMPDIR="$T/tmp" FORGE="$2" APPELS="$T/appels" PATH="$T/bin:$PATH" \
        timeout 60 bash "$T/bloc-joue" > "$T/sortie" 2>&1 )
    wc -l < "$T/appels"
}

eprouver() {   # eprouver <bloc> <étiquette> → 0 si le bloc tient les sept cas
    local bloc=$1 nom=$2 mal=0 f n
    mkdir -p "$T/maison" "$T/tmp"
    grep -q '^ *E=[0-9A-Fa-f]\{40\}' "$bloc" || { echo "  $nom : pas de ligne « E=<empreinte> » : la clé attendue n'est pas exigée"; return 1; }
    # Les paquets du bloc : tous les noms en .deb qu'il cite.
    # Les noms peuvent porter des variables ($V) : on les lit après expansion, par un essai à blanc.
    mapfile -t P < <( V=$(sed -n 's/^ *V=\([0-9.]*\).*/\1/p' "$bloc" | head -1); \
        grep -o '[A-Za-z0-9.+_$-]*\.deb' "$bloc" | sed "s/\$V/$V/g" | sort -u )
    [ ${#P[@]} -gt 0 ] || { echo "  $nom : aucun paquet cité"; return 1; }

    rm -rf "$T/f"; forge "$T/f" "${P[@]}"
    n=$(jouer "$bloc" "$T/f")
    if [ "$n" != 1 ]; then echo "  $nom, cas valide : apt appelé $n fois (attendu 1) — $(tail -2 "$T/sortie" | tr '\n' ' ')"; mal=1
    else
        grep -q '^apt install ' "$T/appels" || { echo "  $nom, cas valide : ce n'est pas « apt install » : $(cat "$T/appels")"; mal=1; }
        for f in "${P[@]}"; do grep -q -- "/$f\( \|\$\)" "$T/appels" || { echo "  $nom, cas valide : $f absent de l'appel"; mal=1; }; done
        grep -q 'sans-rapport' "$T/appels" && { echo "  $nom, cas valide : un paquet non demandé est installé"; mal=1; }
    fi

    cas() {   # cas <intitulé> : la forge $T/f a été abîmée ; zéro appel attendu
        n=$(jouer "$bloc" "$T/f")
        [ "$n" = 0 ] || { echo "  $nom, $1 : apt appelé $n fois (attendu 0)"; mal=1; }
    }
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"; rm "$T/f/${P[0]}";                cas "paquet manquant sur la forge"
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"; rm "$T/f/SHA256SUMS.asc";         cas "signature absente"
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"
    gpg --homedir "$T/k-autre" --batch --yes --armor --detach-sign -o "$T/f/SHA256SUMS.asc" "$T/f/SHA256SUMS" 2>/dev/null
    gpg --homedir "$T/k-autre" --batch --armor --export > "$T/f/cle-haplo-dialog.asc" 2>/dev/null;   cas "signature d'une autre clé"
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"
    ( cd "$T/f" && sha256sum sans-rapport_1_all.deb > SHA256SUMS )
    gpg --homedir "$T/k-bonne" --batch --yes --armor --detach-sign -o "$T/f/SHA256SUMS.asc" "$T/f/SHA256SUMS" 2>/dev/null
                                                                             cas "paquet absent de la liste signée"
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"; printf 'x\n' >> "$T/f/${P[${#P[@]}-1]}";   cas "somme différente"
    rm -rf "$T/f"; forge "$T/f" "${P[@]}"; printf 'x\n' >> "$T/f/SHA256SUMS";   cas "liste modifiée après signature"
    return $mal
}

total=0
for doc in "$@"; do
    [ -f "$doc" ] || { faute "$doc : absent"; continue; }
    d="$T/blocs-$total"; mkdir "$d"
    n=$(blocs "$doc" "$d")
    [ "$n" -gt 0 ] || { faute "$doc : aucun bloc d'installation trouvé (le banc ne mesurerait rien)"; continue; }
    for b in "$d"/bloc-*; do
        total=$((total + 1))
        eprouver "$b" "$(basename "$doc") $(basename "$b")" || faute "$(basename "$doc") : $(basename "$b") ne tient pas"
    done
done

# Témoin : l'ancien bloc, sans arrêt, doit être refusé (même avec une ligne E=).
cat > "$T/ancien" <<'EOF'
U=https://exemple.invalid/3.4.0
E=0000000000000000000000000000000000000000
for f in sermo-backend-gtk3_3.4.0-1_amd64.deb SHA256SUMS SHA256SUMS.asc; do
    curl -fLO "$U/$f"
done
curl -fLO https://exemple.invalid/cle-haplo-dialog.asc
gpg --import cle-haplo-dialog.asc
gpg --verify SHA256SUMS.asc SHA256SUMS
sha256sum --ignore-missing -c SHA256SUMS
sudo apt install ./sermo-backend-gtk3_3.4.0-1_amd64.deb
EOF
if eprouver "$T/ancien" "témoin" > "$T/temoin.log" 2>&1; then
    faute "témoin : l'ancien bloc passe le banc — le banc ne mesure rien"
fi

[ "$fautes" -eq 0 ] || exit 1
echo "OK : $total bloc(s) d'installation exécutés, sept cas chacun : apt une fois quand tout est bon, jamais sinon ; l'ancien bloc est refusé ($(grep -c 'attendu 0' "$T/temoin.log") cas)"
