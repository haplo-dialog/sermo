#!/bin/sh
# SPDX-License-Identifier: CC0-1.0
# ───────────────────────────────────────────────────────────────────────────
# Repère visuel 6 : RENDUS DES JAUGES
#
# Teste : les quatre rendus facultatifs d'une <levelbar> ou d'une boîte de
#         jauges (sermo 3.4.0) :
#           render="gauge"  la jauge en arc, avec deux seuils ;
#           render="trend"  la courbe des dernières valeurs ;
#           render="ring"   l'anneau, une part par jauge ;
#           render="shape"  la forme libre, un axe par jauge, avec ses échos.
#         Un minuteur rejoue « refresh » chaque seconde : la courbe avance et
#         la forme laisse ses échos. Les valeurs montent et redescendent avec
#         l'heure ; aucune ne vient de la machine.
#
#         Le dessin vient du paquet facultatif libsermo-rendus1. Sans lui (ou avec
#         SERMO_NO_METRON=1), le même dialogue montre des barres ordinaires,
#         et les valeurs rendues sont les mêmes.
#
# Usage :  ./06-rendus.sh            (utilise gtk3sermo)
#          ./06-rendus.sh qt6sermo   (ou un autre port)
#
# Domaine public (CC0-1.0) : ce script est écrit pour sermo. Le reste
# d'examples/ vient en grande partie de gtkdialog et suit la GPL.
# Ce script-ci : copiez, modifiez, republiez sans condition.
# ───────────────────────────────────────────────────────────────────────────
DIALOG="${1:-gtk3sermo}"

# Chaque <input> calcule sa valeur sur place, sans rien demander d'autre que
# l'heure : une onde entre 10 et 90, de période 12 à 28 secondes selon la jauge.
# (Ni guillemet, ni « < », ni « & » dans ces commandes : le XML reste lisible.)

export MAIN_DIALOG='
<window title="Repère 6 - Rendus des jauges">
  <vbox>

    <hbox>
      <frame label="Jauge en arc, seuils à 20 et 80">
        <levelbar render="gauge" range-min="0" range-max="100" threshold-low="20" threshold-high="80">
          <variable>CHARGE</variable>
          <input>t=$(( ($(date +%s) + 0) % 16 )); if [ $t -gt 8 ]; then t=$(( 16 - t )); fi; echo $(( 10 + 10 * t ))</input>
        </levelbar>
      </frame>
      <frame label="Courbe des dernières valeurs">
        <levelbar render="trend" trend-points="30" range-min="0" range-max="100" threshold-low="20" threshold-high="80">
          <variable>TENDANCE</variable>
          <input>t=$(( ($(date +%s) + 0) % 16 )); if [ $t -gt 8 ]; then t=$(( 16 - t )); fi; echo $(( 10 + 10 * t ))</input>
        </levelbar>
      </frame>
    </hbox>

    <hbox>
      <frame label="Anneau : une part par jauge">
        <hbox render="ring">
          <levelbar range-min="0" range-max="100"><variable>PART1</variable><input>t=$(( ($(date +%s) + 0) % 16 )); if [ $t -gt 8 ]; then t=$(( 16 - t )); fi; echo $(( 10 + 10 * t ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>PART2</variable><input>t=$(( ($(date +%s) + 5) % 20 )); if [ $t -gt 10 ]; then t=$(( 20 - t )); fi; echo $(( 10 + 8 * t ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>PART3</variable><input>t=$(( ($(date +%s) + 3) % 12 )); if [ $t -gt 6 ]; then t=$(( 12 - t )); fi; echo $(( 10 + 80 * t / 6 ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>PART4</variable><input>t=$(( ($(date +%s) + 9) % 28 )); if [ $t -gt 14 ]; then t=$(( 28 - t )); fi; echo $(( 10 + 80 * t / 14 ))</input></levelbar>
        </hbox>
      </frame>
      <frame label="Forme : un axe par jauge, trois échos">
        <vbox render="shape" shape-echoes="3">
          <levelbar range-min="0" range-max="100"><variable>AXE1</variable><input>t=$(( ($(date +%s) + 0) % 16 )); if [ $t -gt 8 ]; then t=$(( 16 - t )); fi; echo $(( 10 + 10 * t ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>AXE2</variable><input>t=$(( ($(date +%s) + 5) % 20 )); if [ $t -gt 10 ]; then t=$(( 20 - t )); fi; echo $(( 10 + 8 * t ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>AXE3</variable><input>t=$(( ($(date +%s) + 3) % 12 )); if [ $t -gt 6 ]; then t=$(( 12 - t )); fi; echo $(( 10 + 80 * t / 6 ))</input></levelbar>
          <levelbar range-min="0" range-max="100"><variable>AXE4</variable><input>t=$(( ($(date +%s) + 9) % 28 )); if [ $t -gt 14 ]; then t=$(( 28 - t )); fi; echo $(( 10 + 80 * t / 14 ))</input></levelbar>
        </vbox>
      </frame>
    </hbox>

    <timer interval="1" visible="false">
      <variable>MINUTEUR</variable>
      <action>refresh:CHARGE</action>
      <action>refresh:TENDANCE</action>
      <action>refresh:PART1</action>
      <action>refresh:PART2</action>
      <action>refresh:PART3</action>
      <action>refresh:PART4</action>
      <action>refresh:AXE1</action>
      <action>refresh:AXE2</action>
      <action>refresh:AXE3</action>
      <action>refresh:AXE4</action>
    </timer>

    <hbox><button ok></button></hbox>

  </vbox>
</window>'

exec "$DIALOG" --program=MAIN_DIALOG --center
