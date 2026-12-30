# Journal des modifications — sermo (édition modulaire)

Format inspiré de [Keep a Changelog](https://keepachangelog.com/fr/).
Versionnage : voir [VERSIONING.md](VERSIONING.md).

La **2.7.3 est la première version 2.x publiée** ; les 2.7.4, 2.7.5, 2.7.7 et 2.8.2 la suivent (la 2.7.6, la 2.8.0 et la 2.8.1 n'ont été livrées qu'en paquets ; leur contenu est publié avec la version suivante). Les versions 2.0.0 à 2.7.2 sont
restées internes ; elles sont décrites ci-dessous pour garder la trace de ce qui a
changé depuis la 1.x. Pour passer de la 1.x à la 2.x : [MIGRATION.md](MIGRATION.md).

## [3.4.0] — 2026-12-30

### Ajouté

- **Rendus facultatifs des jauges, par une bibliothèque de rendu à part.**
  Quatre attributs de présentation, sans balise nouvelle :
  - `<levelbar render="gauge">` : la jauge en arc, avec `threshold-low` et
    `threshold-high` (zones marquées ; au-delà d'un seuil, autre teinte **et**
    triangle sous la valeur) ;
  - `<levelbar render="trend">` : la courbe des dernières valeurs, un point par
    `refresh` (`trend-points`, 60 par défaut) ; l'axe compte des `refresh`, pas
    des secondes ;
  - `<hbox render="ring">` ou `<vbox render="ring">` autour de jauges : un
    anneau, une part par jauge, total au centre, numéro et valeur en légende ;
  - `<hbox render="shape">` ou `<vbox render="shape">` autour de 3 à 12 jauges :
    une forme libre, un axe par jauge ramené à sa propre étendue, un point à la
    valeur exacte sur chaque axe ; `shape-echoes` (0 à 5) garde les formes
    précédentes, estompées.

  Le dessin vient de `libmetron-rendu`, une petite bibliothèque (Cairo et GLib
  seuls) écrite pour Metron, du même auteur, et placée dans sermo sous
  GPL-2.0-or-later (`libsermocore/rendus/metron/`). Elle est livrée par le
  paquet facultatif `libsermo-rendus1`, dans le dossier privé de sermo ; aucun
  port n'y est lié, elle n'est chargée que si un dialogue la demande. Sans ce
  paquet, avec `SERMO_NO_METRON=1`, ou si le contenu ne s'y prête pas : la barre
  ordinaire, au pixel près. **La valeur rendue ne dépend jamais du dessin.**
  gtk3 et gtk4 dessinent eux-mêmes ; qt6, fltk1, efl1, sdl3, lvgl et html
  passent par un module à part, `libsermo-rendus.so.1` (paquet
  `libsermo-rendus1`), chargé lui aussi à la demande : aucun de ces binaires
  n'est lié à Cairo ni à Pango. html ne dessine que la jauge, l'anneau et la
  forme (une page ne reçoit aucun `refresh`). ncurses garde ses barres.
- **Scripts métier : un treizième métier, la supervision**
  (`examples/metiers/13-supervision/`). Cinq scripts qui servent à un vrai
  travail et dessinent leurs mesures : état d'une machine en trois cadrans à
  seuil, latence réseau en courbe, occupation d'un dossier en anneau, profil
  d'un serveur en figure à six axes, température d'une cuve lue sur un
  automate Modbus en cadran et en courbe. Comme les soixante autres, ils sont
  joués sur les neuf ports par `examples/metiers/verifie.sh` : les rendus
  entrent ainsi dans le test de réussite des ports. Soixante-cinq scripts.
- **Exemples Modbus, OPC UA et drone** : `MODBUS_RENDU`, `OPCUA_RENDU`,
  `MAVLINK_RENDU` (`gauge` ou `trend`) dessinent leurs jauges en cadran ou en
  courbe.
- **Assistants IA, au niveau des rendus.** `sermoia-mcp` : un sujet `jauges`
  dans le catalogue (arc avec seuils, courbe, anneau, forme) et un sujet
  `levelbar`, trouvés en mots courants ; `sermo_check` avertit d'une valeur de
  `render` inconnue ou posée sur une balise qui ne la lit pas (sermo l'analyse
  sans erreur et dessine sans rendu). `sermoman-mcp` : `sermo_example` sert
  chaque script d'un dossier par son nom (`showcase/06-rendus`) et un exemple
  `levelbar`.
- **Gardes** : `tests/garde_{jauge,anneau,courbe,forme}_metron.sh`,
  `tests/garde_rendus_html.sh`, `tests/garde_nombres_gtk.sh`,
  `tests/garde_icone_fenetre.sh`, `tests/garde_metron_bibliotheque.sh`,
  `tests/garde_jauge_etendue.sh`, `tests/garde_calendrier_jour.sh` ; cas de
  comportement 96 à 103.

### Corrigé

- **Le bloc d'installation à copier pouvait installer sans avoir vérifié**
  (README, manuel utilisateur, site). Ses commandes s'enchaînaient sans
  condition : `sudo apt install` partait même après un téléchargement manqué,
  une signature refusée ou une somme fausse. Le bloc travaille maintenant dans
  un dossier neuf, exige la signature de la clé dont l'empreinte est sur sa
  ligne `E=`, vérifie que chaque paquet a sa somme dans la liste signée, et
  s'arrête à la première vérification manquée. Une ligne `P=` dit quoi
  installer : un port seul, ou la commande `gtkdialog` avec le port GTK 3 et
  `sermo-doc` qu'elle exige (le conseil « remplacez `gtk3` par `qt6` » laissait
  `sermo-gtkdialog` dans la commande). `tests/garde_bloc_installer.sh` exécute
  chaque bloc publié, avec un faux `curl`, un faux `sudo` et de vraies clés
  d'essai : `apt` une fois quand tout est bon, jamais dans six cas d'échec.
  Relevé par une relecture avant publication.

- **`<calendar day= month= year=>` dépendait du jour du lancement** (les neuf
  ports ; défaut présent dans la 3.3.0). Sans `<default>`, le calendrier part
  de la date du jour, et les trois attributs étaient appliqués un à un : un
  29, 30 ou 31, `day="3" month="1" year="2025"` rendait le 3 décembre 2025,
  « février » étant refusé avant que le jour soit lu. Les attributs donnés
  sont maintenant essayés ensemble d'abord. Le cas de comportement 91 le
  mesurait, mais seulement à la date du banc : vert jusqu'au 28, rouge
  ensuite. Garde `tests/garde_calendrier_jour.sh`, qui le joue à sept dates.

- **Jauge en arc, étendue sous zéro** (gtk3, gtk4) : de -20 à 20, l'arc
  restait à zéro, parce que GtkLevelBar refuse une borne négative et que le
  dessin lisait les bornes sur le widget. La valeur rendue était juste. Le
  dessin lit maintenant les bornes du XML ; garde
  `tests/garde_jauge_etendue.sh`.
- **Valeur d'une jauge hors de son étendue** (efl1) : de 0 à 10, une valeur
  de 55 sortait « 10 », quand les huit autres ports rendent « 55 ». efl1 rend
  maintenant la valeur reçue ; cas de comportement 103.
- **Bibliothèque de rendu : la sienne seulement.** sermo la cherche en deux
  lieux, par chemin complet : son dossier privé, puis le dossier de son
  programme. Elle n'est plus demandée par son seul nom au chargeur du
  système : ni `LD_LIBRARY_PATH`, ni une bibliothèque du même nom installée
  par un autre logiciel ne la remplacent.
- **`<levelbar>` sans attribut** (gtk4) : une variable était lue sans avoir
  été remplie. Sans effet dans les binaires construits, mais indéfini.
- **Étendue démesurée** (de -1e308 à 1e308) : l'écart déborde ; la jauge en
  arc, la courbe et la forme refusent maintenant de dessiner au lieu de
  calculer une position sans valeur.

- **Nombres coupés** : la valeur d'une échelle ou d'un compteur passait par un
  tampon de 32 octets ; un grand nombre à beaucoup de décimales sortait coupé à
  31 caractères. Tampon porté à 512 sur les neuf ports. C'est la taille
  retenue en amont par László Pere, auteur de gtkdialog, dans son dépôt
  gtkdialog3 (commit `9506cad`, publié en octobre 2026 : 32 octets portés à
  512, `snprintf`) : sermo en avait repris les autres corrections, pas
  celle-ci.
- **`save` et la langue** (gtk3, gtk4) : `save` d'une échelle, d'un compteur ou
  d'une `<levelbar>` écrivait « 2,50 » en français, relu « 2.00 ». Il écrit
  maintenant avec un point, comme la sortie des variables.
- **Logo de fenêtre** : sdl3, fltk1 et efl1 cherchaient leur icône dans le
  thème d'icônes, sous le nom du port puis sous son ancien nom ; une vieille
  icône restée sur le poste passait devant le logo, et lvgl n'en posait
  aucune. Les quatre portent maintenant le logo dans leur binaire, comme qt6.
- **Mesure des gardes d'image** : `compare -metric AE` ne rend plus un nombre
  de pixels avec ImageMagick 7.1.2 ; les gardes comptent par
  `tests/outils/ecart-pixels.sh`.
- **Manuels** : un « + » en début de ligne devenait une puce de liste dans
  `MANUEL_DEVELOPPEUR.md` et `PACKAGING.md`.
- **Échelles hors de 0 à 100 sur efl1** : `<hscale>` et `<vscale>` n'y lisaient
  que les anciens noms `min`, `max`, `step` ; `range-min`, `range-max` et
  `range-step` étaient ignorés. Toute échelle qui sortait de 0..100 rendait
  une valeur fausse : 250 dans 200..300 devenait 100. Aucun cas du banc ne
  sortait de cette plage.
- **Grandes étendues d'une échelle** : sur qt6, dont le curseur est un entier,
  la valeur était fausse dès que l'étendue dépassait ce qu'un entier tient
  (−2147483648 pour 250 milliards) ; la valeur réelle est maintenant gardée à
  part. Sur sdl3, une étendue au-delà de 3,4e38 (`range-max="1e70"`) arrêtait
  le programme sur une assertion ; ses échelles travaillent en double. Sur
  lvgl, la valeur rendue était juste, mais l'axe entier du curseur débordait
  (comportement indéfini, vu par UBSan) ; il est ramené. Cas de comportement
  102, joué sur les neuf ports.
- **qt6 : erreur de segmentation à la sortie après `closewindow:` de la seule
  fenêtre.** Les valeurs étaient écrites, puis le programme plantait pendant
  son arrêt, hors écran comme sur un serveur X ; présent depuis la 3.3.0.
- **Le banc de comportement acceptait un programme qui plante.** Il ne
  regardait le code de sortie que pour le délai dépassé : des valeurs justes
  suivies d'une assertion ou d'une erreur mémoire passaient au vert. Tout code
  de sortie non nul refuse maintenant le cas (« PLANTÉ »). C'est ce
  durcissement qui a trouvé le défaut de qt6 ci-dessus. Garde :
  `tests/garde_lanceur_comportement.sh`.
- **Écran de ncurses brouillé** : la sortie d'erreur est le terminal où
  l'écran se dessine ; les messages de sermo (« contient de la syntaxe
  shell », à chaque `refresh`) et les erreurs des commandes lancées
  s'écrivaient par-dessus. Tant que l'écran est ouvert, elle est retenue ; à
  la fermeture, tout ce qui a été retenu est écrit, sur l'écran normal (la
  fin seulement au-delà de 64 Kio, et c'est dit). Avec `2>fichier`, rien
  n'est retenu. Un arrêt brutal rend aussi ce qui était retenu. Windows :
  inchangé. Garde : `tests/garde_ncurses_erreurs.sh`.
- **Avertissements de html** : `htmlsermo` signait ses messages
  « [sdl3dialog] », nom recopié d'un autre port ; il signe « [htmlsermo] ».

### Paquets

- Dépendances de construction : `libcairo2-dev` et `libpango1.0-dev` (pour le
  module seulement).
- Paquet nouveau : `libsermo-rendus1`. Il livre la bibliothèque de rendu
  (`libmetron-rendu.so.0`, dans `<libdir>/sermo/`) et le module des ports sans
  Cairo. Les huit ports qui dessinent le suggèrent. Aucune dépendance dure.
- `debian/copyright` ne recopie plus le texte de la licence OFL 1.1 (polices
  embarquées avec LVGL) : il renvoie à `/usr/share/common-licenses/OFL-1.1`,
  comme pour la GPL. lintian 2.145.0 fait de la recopie une erreur ; les
  fichiers de licence de l'amont restent entiers dans les sources.

## [3.3.0] — 2026-11-18

### Corrigé

- **Lecteur son et vidéo sous Wayland sans X11** : dans une session Wayland
  sans `DISPLAY` (pas de XWayland), mpv lancé dans sa cage mourait aussitôt
  (« vo_x11_init: Assertion `!vo->x11' failed », mpv 0.41, mesuré dans sway) :
  rien ne se lisait. `sermo-cible-media` lui nomme alors Wayland
  (`--gpu-context=wayland`) ; avec `DISPLAY`, ou une image dans la fenêtre
  du dialogue, rien ne change. Essayé à la main (lire, pause, aller, arrêter) ;
  aucun banc ne le rejoue.

- **`ci/construire.sh` sans les bibliothèques des programmes d'aide** : le
  script exigeait libmodbus, open62541, libmosquitto et libmpv, et échouait là
  où l'une manque (Termux). Avec `SERMO_SOURCE_FACULTATIF=1`, il saute les
  programmes d'aide concernés et dit lesquels ; sans elle, rien ne change.
  Essayé sur Debian en masquant deux bibliothèques, pas sur un appareil Termux.

- **qt6 : `<comboboxtext>` n'a plus de champ de saisie.** Il était éditable
  comme `<comboboxentry>` : y taper rendait un texte hors de la liste, que
  l'étalon gtk3 ne peut pas rendre, et jouait l'action. Seul
  `<comboboxentry>` est éditable désormais.

- **macOS : l'éditeur de liens d'Apple refuse `--gc-sections`.** L'option
  posée par cette version pour alléger les binaires l'était sans condition
  dans les neuf `CMakeLists.txt` ; le lieur d'Apple ne la connaît pas, son
  équivalent est `-dead_strip`. Chaque port choisit maintenant selon le
  système. Lu par la relecture des documents du 16/11 ; **non essayé sur un
  Mac** : le workflow macOS n'a pas tourné depuis.

- **Windows : `ncursessermo.exe` pesait 8,1 Mo au lieu de 1,7.** L'option
  `-fdata-sections`, posée par cette version, fait ranger par mingw-w64 les
  tableaux non initialisés dans le fichier : 6 Mio de zéros pour la pile des
  widgets (`stack.c`). Sous Windows, le cœur ne la passe plus ; les fonctions
  gardent leur section. Mesuré en compilation croisée et sous Wine, **pas
  sur un vrai Windows**. Rien ne change pour les autres systèmes.

- **qt6 construit avec QTermWidget : `<terminal>` lançait son shell sous
  `--render-png`.** Comme le terminal VTE de gtk3 et gtk4, QTermWidget démarre
  son shell lui-même, sans passer par `safe_system` : le refus de la 3.3.0 ne
  l'atteignait pas. Il le consulte maintenant. Le paquet Debian de qt6 n'est
  pas construit avec QTermWidget et n'était pas touché ; la branche corrigée
  n'a pas pu être compilée ici (bibliothèque absente du poste).

- **L'`<action>` d'une liste déroulante ne jouait pas hors GTK.** Sur gtk3 et
  gtk4, l'action d'un `<comboboxtext>` ou d'un `<comboboxentry>` joue quand
  le texte du widget change : un élément choisi, ou `refresh:`, `clear:` et
  `removeselected:` quand le choix n'est plus le même après. Sur qt6, fltk1,
  efl1, sdl3, lvgl, ncurses et html, elle ne jouait jamais et rien ne le
  disait. Les sept ports suivent maintenant la même règle, y compris « rien
  au démarrage », même quand `<default>` choisit un élément. Trois écarts de
  valeur partent avec : `clear:` vide la liste comme sur l'étalon (fltk1,
  sdl3, lvgl, ncurses et html gardaient les éléments et rendaient le premier ;
  efl1 gardait le dernier choix) ; `refresh:` efface le texte libre d'un
  `<comboboxentry>` (il restait sur fltk1, sdl3, lvgl, ncurses et html) ;
  `removeselected:` retire l'élément choisi et prend le précédent (sans effet
  sur les sept ports). Sur gtk4, `clear:`, `refresh:` et `removeselected:`
  laissaient en place le texte tapé dans un `<comboboxentry>`, et Entrée dans
  ce champ ne jouait rien : le champ de saisie était cherché au mauvais
  endroit. Cas de comportement 95, joué sur les neuf ports ; le choix d'un
  élément a été essayé à la main sur les huit ports qui ont un écran.

- **`activate:` sur un `<button>` ne faisait rien hors GTK.** Le manuel
  promet qu'`activate:NOM` joue les actions du widget « comme un clic sur un
  bouton » ; c'était vrai sur gtk3 et gtk4 seulement. Sur qt6, fltk1, efl1,
  sdl3, lvgl, ncurses et html, seuls les widgets à bascule étaient activés ;
  pour un bouton, rien ne jouait et rien ne le disait. Le contrat gagne une
  fonction facultative (`sermo_be_button_click`) que le cœur appelle pour un
  bouton : ses actions jouent toutes, et un bouton nu (`<button ok>`) ferme
  le dialogue avec sa valeur, comme sur l'étalon. Un bouton grisé joue aussi
  ses actions sous `activate:`, ce que font gtk3 et gtk4 (mesuré le 16/11).
  Cas de comportement 94.

- **gtk3, gtk4 : mémoire libérée relue quand une fenêtre se ferme par son
  propre widget.** Une barre de progression (ou tout widget passant par la
  boucle commune d'actions) dont une action est `closewindow:` de sa propre
  fenêtre, suivie d'autres actions : GTK détruisait le widget, et la boucle
  le relisait pour l'action suivante (`heap-use-after-free`, vu par ASan).
  Les actions qui suivaient n'étaient pas jouées, par accident. Le widget est
  maintenant tenu jusqu'à la fin de la boucle et la suite est jouée, comme
  sur les sept ports sans GTK, qui n'avaient pas le défaut. Trouvé en
  écrivant le cas que la relecture externe du 16/11 n'avait pas pu examiner
  (cas 04 des fenêtres) ; le banc des sanitizers joue désormais aussi les cas
  à plusieurs fenêtres.

- **Lecteur son et vidéo : le programme d'aide pouvait mourir sur `SIGPIPE`.**
  Si le lecteur ferme son socket entre les deux envois d'une commande, le
  programme était tué (code 141) au lieu de rendre son erreur ; mesuré une
  fois sur 200 contre un socket qui ferme aussitôt. Les envois ne lèvent plus
  le signal (`MSG_NOSIGNAL`), comme les programmes MQTT et MAVLink qui
  l'ignoraient déjà. Vu par la relecture externe du 16/11.

- **Banc des exemples réels : un dossier sans script passait en silence.**
  `tests/run_examples.sh` affichait « aucun script » et continuait sans
  compter d'échec : un exemple dont le point d'entrée aurait disparu laissait
  le banc vert sans avoir été essayé. Un tel dossier est maintenant un échec
  (deux exceptions nommées : `boites-a-outils`, qui a son banc, et
  `c_embedded`, une source C), et un passage qui ne joue aucun exemple
  échoue aussi. Trouvé par la relecture externe du 16/11.

- **`<comboboxentry>` : un `<default>` libre de plus de 255 octets sortait
  coupé sur sdl3, lvgl, ncurses et html.** Ces quatre ports rangeaient le
  texte absent de la liste dans un tampon de 256 octets ; les cinq autres le
  rendent entier. Le texte est maintenant gardé entier pour l'export (le
  tampon ne sert plus qu'à l'affichage). Trouvé par la relecture externe du
  16/11 ; cas de comportement 92, étendu (300 caractères).

- **`<calendar>` : un attribut hors de tout entier débordait.** `day`,
  `month` et `year` étaient lus par `atoi`, indéfini hors de `int`, et
  `month="2147483647"` faisait déborder le « + 1 » qui le ramène de 0 à 1
  (signalé par UBSan sur le cœur neutre et sur gtk3). La lecture est bornée ;
  un tel attribut est ignoré comme toute date qui n'existe pas. Trouvé par
  la relecture externe du 16/11 ; cas de comportement 91, étendu.

- **sermoman-mcp : une ligne sans fin épuisait la mémoire.** Le serveur lisait
  son entrée ligne par ligne sans plafond : 300 Mo sans saut de ligne le
  faisaient mourir (`MemoryError`). Une ligne de plus de 8 Mio — la borne de
  sermoia-mcp — est maintenant refusée (-32600) sans être gardée, et la
  requête suivante est servie. Trouvé par la relecture externe du 16/11 ;
  mesuré par `verifie-protocole.sh` sous 256 Mo de mémoire.

- **Fenêtres homonymes : l'action visait une variable de l'auteur nommée
  `NOM__W2`.** Si la première fenêtre déclare elle-même une variable
  `NOM__W2`, la copie de la seconde fenêtre est rangée sous `NOM__W2_2` ;
  mais une action de la seconde ne cherchait que `NOM__W2` et agissait donc
  sur la variable de l'auteur (`clear:NOM`, `$NOM` de la commande). La
  recherche suit maintenant les suffixes `_2`, `_3`… et ne retient que la
  variable de la fenêtre de l'action. Un nom de plus de 480 caractères, dont
  le suffixe serait coupé, reste partagé entre les fenêtres au lieu de
  bloquer le dialogue. Trouvé par la relecture externe du 16/11 ; cas 03 du
  banc des fenêtres homonymes, sur les neuf ports.

- **Pilotage MAVLink : `FENCE_TYPE` lu sans contrôle de plage.** Le contrôle
  qui permet le pilotage convertissait en entier la valeur reçue du drone
  après avoir seulement écarté NaN et les infinis ; un nombre fini mais
  énorme (un flottant va jusqu'à 3,4e38) rendait cette conversion indéfinie
  en C, et 7,5 passait pour 7. `FENCE_TYPE` doit maintenant être un entier
  de 0 à 65535, sinon la barrière est dite incohérente et rien n'est envoyé.
  Trouvé par la relecture externe du 16/11 ; deux cas au banc du faux drone
  (`--barriere-type`).

- **`--render-png` : le `<terminal>` de gtk3 et gtk4 lançait quand même sa
  commande.** Le refus de la 3.3.0 passe par `safe_system` et `safe_popen` ;
  VTE lance le shell ou les `argvN` du terminal lui-même, sans passer par
  eux. Un dialogue rendu en image exécutait donc `argv0="/bin/sh" argv1="-c"
  argv2="…"`. Le terminal consulte maintenant le même refus : rien n'est
  lancé, c'est dit sur la sortie d'erreur, et `SERMO_RENDER_EXEC=1` le
  permet comme pour le reste. Trouvé par la relecture externe du 16/11 ;
  `garde_render_sans_commande.sh` le mesure sur gtk3 et gtk4.

- **gtk3 : `<calendar>` rendait des dates qui n'existent pas.** GtkCalendar 3
  accepte tout attribut : `day="31" month="1"` rendait 2025-02-31, `day="0"`
  rendait 2025-03-00. Comme sur gtk4 et les ports sans GTK, la date est
  posée d'un seul geste et un attribut qui ne laisse pas une date existante
  est ignoré (cas de comportement 91, étendu).

- **`<chooser>` : une valeur que personne n'avait choisie sur gtk3, aucune sur
  gtk4 ; `save:` muet.**
  - gtk3 : le sélecteur embarqué choisit de lui-même la première entrée du
    dossier ; la variable rendait ce fichier
    (`/usr/share/accountsservice` pour `<default>/usr/share`).
  - gtk4 : la variable d'un `<chooser>` n'était jamais lue, elle sortait
    vide même après un choix.
  - Sur les deux, tant que l'utilisateur n'a rien choisi (ni clic ni touche),
    la variable rend maintenant `<default>`, comme `<filechooser>` et comme
    les sept ports sans GTK ; ensuite, le fichier choisi.
  - `save:` d'un `<chooser>` n'écrivait rien sur aucun port, celui d'un
    `<filechooser>` rien hors GTK : la valeur est écrite dans
    l'`<output file>` sur les neuf.

  Cas de comportement 93. `append:` vers un `<chooser>` reste propre à gtk3
  et gtk4 : il ajoute un raccourci de dossier au panneau du sélecteur
  embarqué, que le bouton des autres ports n'a pas.

- **`append:` vers une `<table>` n'était servi sur aucun port.** L'étalon
  répondait « Copy not implemented for this widget », les autres ports de
  même. Une rangée est maintenant ajoutée à la fin, découpée sur « | » comme
  un `<item>`, sur les neuf ports (cas de comportement 89). Avec cela, gtk4
  écrit par `save:` une `<table>` sans `<label>` sur une seule colonne, comme
  les huit autres ports — il en écrivait autant que sa première rangée (cas
  88).

- **Fenêtres homonymes : les actions de la seconde fenêtre visaient la
  première.** Dans une fenêtre dont une variable est rangée sous `NOM__W<id>`
  (nom déjà pris par une fenêtre ouverte), `refresh:NOM`, `clear:NOM`,
  `save:NOM`… et `$NOM` dans une commande touchaient le widget de la première
  fenêtre, sur les neuf ports : ouvert deux fois, un même dialogue pilotait
  toujours son premier exemplaire. Pendant une action, un nom se cherche
  maintenant d'abord dans la fenêtre du widget qui l'a déclenchée, et la
  commande reçoit aussi les variables de cette fenêtre sous leur nom
  d'origine. La sortie du dialogue ne change pas (`NOM` et `NOM__W<id>`).
  Manuel §9.2, cas 02 du banc « fenêtres homonymes ».

- **`<comboboxentry>` perdait son `<default>` sur sept ports.** Trois défauts
  distincts, mesurés le 2026-11-15 :
  - efl1 : la valeur du widget était lue par la fonction de `<combobox>` et
    sortait toujours vide, même pour un défaut présent dans la liste ;
  - gtk4 : un défaut absent de la liste devait devenir le texte du champ de
    saisie, mais il était posé sur la boîte interne du widget, donc nulle
    part ;
  - fltk1, sdl3, lvgl, ncurses, html : leur liste déroulante n'a pas de champ
    de saisie, le défaut absent de la liste était perdu. Il est maintenant
    gardé et exporté tant que rien n'est choisi (sdl3 l'affiche aussi).

  gtk3, l'étalon, perdait lui-même le défaut d'un `<comboboxentry>` sans
  `<item>` : corrigé aussi. Cas de comportement 92.

- **`<calendar day= month= year=>` : ignorés hors GTK, et dépendants du jour
  sur gtk4.** Ces trois attributs posent la date par-dessus le `<default>`
  (`month` compte de 0 : 1 = février). Les sept ports sans GTK les ignoraient
  et ouvraient le calendrier à la date du jour. gtk4 les posait un par un,
  dans l'ordre d'écriture, sur la date courante : `day="29" month="1"
  year="2024"` rendait 2024-11-29 un 15 novembre. La date est maintenant
  posée d'un seul geste sur les huit ports, comme gtk3 la rend ; un attribut
  qui ne laisse pas une date existante est ignoré (gtk3 rendait alors une
  date fausse telle que 2025-02-31 : corrigé ensuite, entrée « gtk3 :
  `<calendar>` » plus haut). Cas de comportement 91.

- **`save:` d'un `<tree>` et d'une `<table>` n'écrivait rien hors GTK, et
  `append:` vers un `<tree>` ajoutait une rangée vide.**
  - `save:` : sur les sept ports sans GTK, aucun fichier n'était écrit pour
    ces deux widgets. Chaque port rend maintenant ses rangées et le cœur leur
    donne la forme de l'étalon : autant de colonnes que le `<label>` en nomme
    (une seule sans `<label>`), et `icône|stock|` devant chaque rangée d'un
    `<tree>`.
  - `append:` vers un `<tree>` : gtk3 et gtk4 rangeaient la valeur entière
    dans la colonne du nom d'icône (la première colonne de texte du gtkdialog
    d'origine) : la rangée ajoutée s'affichait vide et `save:` l'écrivait
    `valeur|||`. Les sept autres ports n'ajoutaient rien. Sur les neuf, la
    rangée est maintenant ajoutée à la fin et découpée sur « | » comme un
    `<item>`.

  Cas de comportement 88 et 89. Reste hors de ce lot : `append:` vers un
  `<chooser>` (un raccourci de dossier, propre à GTK). `append:` vers une
  `<table>` et la `<table>` sans `<label>` de gtk4 ont été traités ensuite
  (entrée « `append:` vers une `<table>` », plus haut).

- **fltk1 : `clear:` ne vidait pas une `<list>`.** Seule la sélection tombait :
  la variable sortait vide, mais les rangées restaient à l'écran, `save:` les
  écrivait encore et un `append:` suivant s'ajoutait par-dessus. `clear:`
  retire maintenant les rangées, comme sur les huit autres ports (cas de
  comportement 90).

- **`append:` refusait les noms de variables à chiffres.** Le motif qui lit
  « append:SOURCE,CIBLE » n'acceptait que des lettres et « _ » :
  `append:SRC,T0` cherchait la variable « T » (« variable not found ») et
  `append:S1,T2` était refusé (« needs two parameters »), sur les neuf ports.
  Un nom peut maintenant porter des chiffres après sa première lettre. Les
  deux noms lus n'étaient pas libérés non plus : ils le sont.

- **Seconde fenêtre aux noms de variables déjà pris : ses widgets s'ouvraient
  vides sur gtk3 et gtk4.** Quand une fenêtre lancée par `launch:` déclare une
  variable qu'une fenêtre encore ouverte porte déjà, le cœur range son widget
  sous `NOM__W<id>`. Il l'initialisait ensuite par le nom écrit dans le XML :
  c'est le widget de la première fenêtre qui était rafraîchi une seconde fois,
  et celui de la seconde ne recevait ni son `<default>`, ni son `<input>` (un
  champ au défaut « deux » sortait `NOM__W2=""`) ; les attributs de la seconde
  fenêtre remplaçaient aussi ceux de la variable de la première. Les sept
  ports sans GTK posaient déjà le défaut. Le premier rafraîchissement vise
  maintenant la variable créée pour le widget. Le banc « fenêtres homonymes »,
  jusque-là joué sur gtk3 et gtk4, l'est sur les neuf ports, `<input>` compris.

- **Fenêtres multiples (`launch:`, `closewindow:`) sur qt6, fltk1, efl1 et
  sdl3.** Hors gtk3 et gtk4, une seconde fenêtre ne marchait sur aucun port :
  - qt6 : `launch:` relançait `QApplication::exec()`, que Qt refuse ; le
    dialogue sortait aussitôt en `EXIT="abort"` ;
  - fltk1 : `closewindow:` retirait les variables mais laissait la fenêtre à
    l'écran, ses minuteries en marche ;
  - efl1 : tous les `<window>` partageaient une seule fenêtre native (la
    seconde s'empilait dans la première), `closewindow:` ne fermait rien, et
    un second `launch:` du même nom s'arrêtait sur « syntax error » (code 1) ;
  - sdl3 : `launch:` ouvrait une seconde boucle de rendu au milieu d'une
    image, `closewindow:` laissait le dialogue figé, et le second `launch:`
    s'arrêtait lui aussi sur « syntax error ».

  Le contrat des ports gagne trois fonctions facultatives
  (`sermo_be_window_close`, `sermo_be_window_present`, `sermo_be_window_new`).
  qt6, fltk1 et efl1 ouvrent une vraie seconde fenêtre ; sdl3, qui n'a qu'une
  fenêtre native, y montre la dernière lancée et rend la place à la précédente
  à sa fermeture. efl1 et sdl3 n'exportent plus la variable d'une fenêtre :
  vide, elle écrasait le XML que `launch:` relit. Nouveau banc
  `tests/garde_fenetres_multiples.sh` (ouverture, fermeture et relance vues à
  l'écran, variables comparées à gtk3), vert sur gtk3, gtk4, qt6, fltk1, efl1
  et sdl3.
- **Fenêtres multiples sur lvgl, ncurses et html.** Les trois derniers ports :
  - lvgl : `launch:` rappelait la boucle au milieu d'un tour de LVGL, qui le
    refuse ; le dialogue restait figé. Les actions nées pendant un tour de
    LVGL (clic, tic de minuterie) sont maintenant jouées juste après lui,
    dans l'ordre ; chaque `<window>` a son écran LVGL, celui de la dernière
    lancée est affiché, la fenêtre native est retitrée ;
  - ncurses dans un terminal : la fenêtre lancée prenait l'écran et la
    première était perdue. La dernière lancée occupe l'écran, la précédente
    revient à sa fermeture, les minuteries de toutes continuent ;
  - html, ncurses sans terminal, lvgl sans affichage : seules les minuteries
    de la fenêtre lancée jouaient, puis le dialogue sortait en
    `EXIT="abort"` ; la page html était écrasée par la fenêtre lancée. Chaque
    minuterie de chaque fenêtre ouverte joue maintenant une fois, dans
    l'ordre où elle partirait à l'écran (horloge fictive : une fenêtre lancée
    arme les siennes à l'heure de son lancement) ; la page reste celle de la
    première fenêtre. lvgl sans affichage jouait ses minuteries dans l'ordre
    du document : il suit maintenant la même règle ;
  - les trois n'exportent plus la variable d'une fenêtre (même « syntax
    error » au second `launch:` que sur efl1 et sdl3).

  `tests/garde_fenetres_multiples.sh` est joué sur les neuf ports : à
  l'écran pour lvgl, dans un pseudo-terminal pour ncurses, sans écran pour
  html, ncurses et lvgl (manuel §9.2).
- **`disable:` d'une minuterie n'arrêtait rien hors GTK.** Sur gtk3 et gtk4,
  un `<timer>` désactivé ne joue plus ses actions et sa variable rend
  `false`. Sur qt6, fltk1, efl1, sdl3 et lvgl il continuait de les jouer (9
  tics en 2 s au lieu d'un, mesuré avec une minuterie de 200 ms qui se
  désactive elle-même) ; sur fltk1, efl1, sdl3, lvgl, ncurses et html sa
  variable rendait toujours `true`. Les sept ports suivent maintenant
  l'étalon. Cas `87-minuterie-desactivee`, vert sur les neuf ports.
- **sdl3 : un diagnostic d'ImGui sur la sortie standard.** Quand un widget se
  grisait lui-même pendant son rendu (une minuterie ou une case dont l'action
  est `disable:` de soi-même), sdl3sermo écrivait `[imgui-error] … Calling
  EndDisabled() too many times!` au milieu des variables, là où le manuel
  invite à passer la sortie à `eval`. L'état grisé est relevé une seule fois
  par image. Nouveau banc `tests/garde_sortie_variables_seules.sh`, joué sur
  les neuf ports.
- **`--render-png` exécutait les commandes du dialogue.** Rendre l'aperçu d'un
  XML qu'on n'a pas écrit lançait ses `<input>` ; seul le serveur sermoia-mcp
  s'en gardait, en posant lui-même `SERMO_ALLOWED_CMDS`. Le refus est
  maintenant dans le cœur : sous `--render-png`, aucune commande ne part —
  lancée directement, par le shell, ou celle d'une `<progressbar>` — et le
  refus est dit sur la sortie d'erreur. **Changement de comportement** : pour
  l'image d'un dialogue avec ses vraies valeurs, poser `SERMO_RENDER_EXEC=1`.
  Nouveau banc « rendu sans commande » sur les sept ports à image, avec son
  témoin ; les bancs de la barre et de la jauge posent la variable. Signalé
  par un audit externe de la 3.2.0.
- **Banc « source sans fin » rouge sur une GLib ancienne** : il cherchait
  « lecture arrêtée » sous `LC_ALL=C`, où la GLib 2.74 de Debian 12 remplace
  les accents par « ? ». Il cherche un fragment ASCII. Même audit.
- **Pilotage MAVLink, quatre refus manquants** (`sermo-cible-mavlink`) :
  - le type de l'appareil n'était pas lu : un avion ou un rover ArduPilot
    recevait des numéros de mode d'ArduCopter. `pilote=` est maintenant refusé
    hors multirotor et hélicoptère ;
  - sans `systeme=`, l'ordre allait au premier autopilote entendu même si un
    second battait sur la liaison : refus, avec les deux numéros de système ;
  - un second appui collé au premier (rebond, double clic) confirmait
    l'ordre : il ne compte plus à moins de 500 ms, la marque reste ;
  - en UDP, l'adresse où sermo écrit suivait le dernier datagramme reçu, quel
    qu'en soit l'auteur : elle est celle du battement adopté, et le même
    système vu depuis deux adresses fait tout refuser ;
  - une barrière d'autopilote à NaN ou à zéro passait les comparaisons : refus.
  Banc faux drone : 117 cas (avion, deux autopilotes, NaN, rebond, deux
  émetteurs UDP). Non rejoué contre ArduPilot SITL.
- **lvgl : un clic bref pouvait être perdu.** Le pilote X11 de LVGL ne relève
  le bouton que toutes les 33 ms ; la garde du port ne regardait la file qu'en
  début de tour et rendait la relâche après 60 ms. Un appui arrivé pendant le
  tour, ou une boucle suspendue, laissait passer appui et relâche entre deux
  relevés : aucun clic. La relâche est maintenant retenue à la lecture du
  pilote (`--wrap=XCheckIfEvent`) jusqu'à ce qu'un relevé ait vu l'appui.
  Mesuré machine saturée, banc « action mqtt/mavlink », essais alternés :
  2 clics perdus sur 40 avant, 0 sur 40 après.
- **`save:` et `append:` sur les sept ports sans GTK** (qt6, fltk1, efl1,
  sdl3, lvgl, ncurses, html) : `save:` n'y écrivait aucun fichier et `append:`
  n'y faisait rien, sans le dire. Comme sur gtk3sermo, mesuré widget par
  widget :
  - `save:` écrit dans l'`<output file>` la valeur de seize widgets (`<entry>`,
    `<edit>`, `<password>`, `<searchentry>`, `<checkbox>`, `<radiobutton>`,
    `<togglebutton>`, `<switch>`, `<spinbutton>`, `<hscale>`, `<vscale>`,
    `<colorbutton>`, `<fontbutton>`, `<calendar>`, `<linkbutton>`,
    `<statusbar>`, `<infobar>`) et toutes les rangées d'une `<list>`, d'un
    `<comboboxtext>` ou d'un `<comboboxentry>` ;
  - `append:` remplace le texte d'une `<entry>`, l'ajoute à un `<edit>`, ajoute
    une rangée en tête d'une `<list>` et la choisit ;
  - efl1 : choisir une rangée pas encore dessinée arrêtait le programme
    (`strdup(NULL)`), vu avec `append:` vers une liste vide.
  Deux fonctions facultatives au contrat des ports : `sermo_be_widget_append`
  et `sermo_be_widget_rows`. Cas de comportement 85 et 86, à parité sur les
  neuf ports. Restaient alors à écrire sur ces sept ports `save:` d'un `<tree>`
  et d'une `<table>` et `append:` vers un `<tree>` : faits depuis (entrées plus
  haut). `append:` vers un `<chooser>` reste propre à gtk3 et gtk4.
- **Manuel, tableau des balises** : il comptait 78 cas de comportement au
  2026-10-31 ; il y en a 87. Le total et les lignes qui avaient bougé sont
  recomptés sur les cas du dépôt.
- **`sermo.schema.json`** régénéré : il annonçait encore 3.2.0.
- **Mémoire et arrêts brutaux** :
  - html, ncurses, lvgl, sdl3 : le découpage de chaînes (`g_strsplit` des
    ports sans GLib) écrivait une case après son bloc quand la limite égalait
    sa capacité (table ou arbre à 8 ou 16 colonnes) ;
  - qt6 : une action `closewindow:` venue d'une minuterie, d'un bouton ou d'un
    menu arrêtait le programme sur une assertion (code 134), et `launch:`
    sur une erreur de segmentation : le cœur ne suppose plus de widget
    d'origine, et qt6 passe le sien ;
  - cœur : `closewindow:` suivi de `launch:` dans le même widget déréférençait
    un pointeur nul ;
  - gtk4 : `clear:` et `removeselected:` d'une `<list>` libéraient les rangées
    sans les retirer de la liste ; `<terminal>` avec 128 `argvN` n'avait pas
    de place pour le NULL final ;
  - lvgl : après la fermeture de la fenêtre, un dernier tour de boucle
    parcourait des objets détruits ;
  - gtk3 : `<table exported-column>` hors du modèle libérait une cellule
    jamais remplie ;
  - html, ncurses : `<notebook>` avec moins de libellés que de pages lisait
    après la fin du tableau des libellés.
  Quatre cas de comportement ajoutés (79 à 82), à parité sur les neuf ports.
- **Frontières de confiance** :
  - `sermoia-mcp` fermé lisait et écrivait encore des fichiers nommés par le
    XML (`<input file>`, `save:` vers `<output file>`) : nouvelle barrière
    `SERMO_NO_FILES` du cœur, posée par le serveur tant qu'il est fermé ;
  - un widget nommé `SERMO_ALLOWED_CMDS` remplaçait la liste blanche : les
    variables de widget aux noms réservés ne sont plus posées dans
    l'environnement ;
  - une variable de plus de 8 Kio n'était pas transmise aux commandes, sans
    un mot : c'est dit ; une condition de plus de 255 octets était coupée
    puis exécutée : 4096 octets, refus au-delà ;
  - `sermoman-mcp` mourait sur un JSON qui n'est pas un objet ou un octet hors
    UTF-8 : erreurs JSON-RPC, `ping`, nouveau banc de protocole ;
  - `htmlsermo` en mode serve : une connexion muette retenait le serveur,
    un formulaire coupé était pris pour la réponse, un client parti trop tôt
    pouvait tuer le programme (SIGPIPE) ; hôte étranger refusé (403),
    en-têtes de protection ;
  - `sermo-source-mqtt` : ESC, CR et NUL d'un message deviennent des
    espaces ; `sermo-cible-media` : un numéro de processus repris par un
    autre programme n'est plus signalé, et des identifiants sur `http://` ou
    `rtsp://` font dire qu'ils partent en clair.
- **Justesse du langage et parité des ports** :
  - un `\` dans un attribut entre guillemets (`title="C:\dossier"`) faisait
    perdre tout le texte qui le précédait ;
  - `append:` vers un `<edit>` n'insérait pas un texte accentué (longueur
    comptée en caractères, attendue en octets) — gtk3, gtk4 ;
  - fermer la fenêtre par sa croix ne rendait rien sur qt6, fltk1 et efl1 :
    `EXIT="abort"`, comme gtk3 ;
  - qt6 lisait en HTML le texte d'un `<text>`, d'une `<statusbar>` ou d'une
    `<infobar>` (sortie d'un `<input>` comprise) : texte brut, balisage sur
    `use-markup="true"` ; efl1 échappe la barre d'état et les cellules de
    table ;
  - fltk1 et efl1 lisaient `milliseconds` comme un nombre :
    `milliseconds="true" interval="200"` battait à 1 s (mesuré : 1,2 s, puis
    0,4 s) ;
  - gtk4 : un `<pixmap>` était rendu à la taille d'une icône (dialogue de
    27 × 89 pixels au lieu de 368 × 448) et une icône de thème était toujours
    l'image cassée ; `<table>` ne se rechargeait pas (`refresh:`), ne
    s'enregistrait pas (`save:`) et ne lançait pas ses actions.
  Nouveaux bancs : fermeture de fenêtre (sept ports), antislash, `append:`,
  taille du pixmap, table ; cas de comportement 83 et 84.
- **CI et bancs** :
  - les deux forges ne lançaient pas la CI pour un changement dans
    `sermo-source/`, `sermoia-mcp/`, `outils/`, `debian/`, `packaging/` ou
    `sermo.schema.json` : chemins ajoutés ;
  - ASan, UBSan et le fuzz de l'analyseur ne tournaient jamais en CI :
    nouveau job `sanitizers` (étiquette, pipeline planifié, à la demande) ;
  - un échec de `ci/bilan-json.sh` n'était pas compté : le job restait vert ;
  - archive amont du workflow GitHub des paquets : drapeau `S` de
    `--transform` (celui de GitLab l'avait) ;
  - workflows GitHub : `actions/checkout` et `actions/upload-artifact`
    épinglées par l'empreinte de leur commit (l'étiquette `v4` peut être
    déplacée) ; le workflow macOS ne se lance plus que pour ce qu'il
    construit ou joue. Syntaxe vérifiée, non exécutés depuis ;
  - `garde_echappement_sortie` essaie aussi le guillemet et la barre oblique
    inverse, et vérifie que `eval` rend la valeur d'origine ;
    `garde_fonctions_interdites` lit aussi les sources flex et bison, et
    `sermoia-mcp` ;
  - le cœur se compile avec `-Wall -Wextra` (il n'avait aucun avertissement
    demandé) : six comparaisons signé/non signé, une variable peut-être non
    initialisée et une troncature de nom de dossier d'icônes corrigées.
- **Fuites et performance** :
  - gtk3sermo et gtk4sermo gardaient des copies rendues par GTK : deux
    chaînes par rangée de `<tree>` à chaque redessin, deux par comparaison du
    tri naturel, le texte de chaque rangée d'une `<list>` remplie par une
    commande, le texte actif d'un `<comboboxtext>` à chaque `refresh:`, le
    contenu d'un `<edit>` à chaque `save:`, les titres d'onglets d'un
    `<notebook>` (30 Kio perdus en 30 tours, mesuré sous LeakSanitizer) ;
  - `<timer interval="0">` (ou négatif) : la minuterie tournait sans attente
    sur gtk3, gtk4 et qt6 (749 tics en 2 s sur qt6 ; sur gtk3 et gtk4 le
    reste du dialogue ne répondait plus). L'intervalle est borné à 1. Sur
    gtk3 et gtk4, la minuterie part aussi avec son widget : une fenêtre
    relancée ne se retrouve plus avec deux minuteries ;
  - ouverture d'un grand dialogue : chaque widget créé réexportait les
    variables de tous les autres. 2000 `<entry>` : 7,5 s → 0,7 s sur gtk3.
    L'export n'a plus lieu que pour un widget qui porte un `<input>` ;
  - icônes de thème (qt6, fltk1, efl1, sdl3, lvgl, ncurses, html) : chaque
    recherche relisait `index.theme` du thème, de ses parents, d'Adwaita et
    de hicolor. 400 boutons à icône : 12 à 22 s → 0,25 à 1,2 s. Les thèmes
    lus et les réponses sont gardés pour la durée du dialogue (un thème
    installé pendant ce temps n'est pas vu) ;
  - `linecutter` (découpe des `a|b|c`) recopiait la fin de la chaîne à chaque
    séparateur : 60 000 colonnes, 1254 ms → 7 ms ;
  - sdl3sermo redessinait tout 60 fois par seconde, même au repos (13 % d'un
    cœur, 50 % avec de grandes listes). Il attend maintenant le prochain
    évènement, au plus 250 ms, ou l'échéance d'une minuterie ; barres de
    progression, `<spinner>`, `<pulse>`, terminal et zone de dessin gardent
    leur cadence. Au repos : 2 % (7 % avec de grandes listes).
  Mesuré et laissé tel quel : ncurses (0 % au repos), lvgl (1 % au repos ;
  la création de plusieurs milliers de rangées y reste lente), efl1 (la
  création de 1000 `<entry>` prend 38 s dans EFL lui-même).
  Nouveaux bancs : fuites des widgets GTK, intervalle nul (neuf ports),
  ouverture d'un grand dialogue.
- **Paquets** :
  - les recettes Arch (`sha256sums=('SKIP')`), Termux (`SKIP_CHECKSUM`) et
    Alpine (`sha512sums="SKIP"`) ne vérifiaient pas l'archive qu'elles
    téléchargent, et le port OpenBSD n'avait pas de `distinfo` : tous portent
    la somme de l'archive de l'étiquette `v3.2.0` (8 588 340 octets,
    remesurée le 2026-11-14 ; la SHA-256 est celle de la formule Homebrew).
    Nouveau banc `garde_recettes_sommes` (pas de « SKIP », même version,
    sommes d'accord). Reste FreeBSD, dont le port tire une autre archive
    (API de GitLab) : `make makesum` sur FreeBSD ;
  - `debian/rules` : un dossier d'exemples manquant passait inaperçu (le
    `find` échouait dans un tube, `sermo-doc` sortait sans ces exemples) ;
    la construction s'arrête maintenant.
- **Code mort retiré** (environ 2 250 lignes, code machine inchangé) :
  - `libsermocore/include/qt6-compat.h` (1 235 lignes) : inclus par personne
    — le cœur neutre se compile avec `sermocore-shim.h`, le port Qt 6 avec sa
    propre copie — mais installé avec les en-têtes du cœur ;
  - la branche inotify de la surveillance de fichiers (32 blocs
    `#if HAVE_SYS_INOTIFY_H`) : la macro valait 0 ou n'était pas définie dans
    tous les ports, seule la branche GFileMonitor a jamais été compilée ;
  - 23 blocs de fonctions mises en commentaire (« Redundant: Not being
    used ») dans `stringman.c` et les copies de `stringman.h`.

### Modifié

- **Binaires plus légers sur les neuf ports.** Chaque fonction est compilée
  dans sa propre section et l'éditeur de liens retire celles que rien
  n'atteint (`-ffunction-sections -fdata-sections`, `-Wl,--gc-sections`,
  dans le `CMakeLists.txt` du cœur et de chaque port). Mesuré après `strip`,
  en Kio : gtk3 483 → 463, gtk4 495 → 467, qt6 539 → 519, fltk1 479 → 419,
  efl1 375 → 343, sdl3 1203 → 999, lvgl 2431 → 2047, ncurses 387 → 347,
  html 399 → 359. efl1 et html étaient à 5 et 1 Kio de leur plafond
  (`tests/poids-plafonds.txt`).
- **gtkdialog n'est plus l'argument, c'est l'origine.** Les descriptions des
  paquets Debian disent ce que fait sermo, puis « Scripts written for
  gtkdialog run unchanged » ; seule celle de `sermo-gtkdialog` rappelle le
  fork de gtkdialog 0.8.3. Même chose dans les recettes hors Debian
  (« gtkdialog successor » retiré), dans le manuel Texinfo (« né d'un fork »
  au lieu de « successeur ») et dans la fiche AppStream de qt6, qui parlait
  encore de « trois ports ». Les auteurs d'origine, la commande `gtkdialog`
  et `MIGRATION.md` ne changent pas. Au passage, les douze lignes trop
  longues que `lintian` relevait dans ces descriptions sont repliées.
- **Recettes hors Debian sur la 3.2.0** : Arch, Alpine, RPM, FreeBSD, OpenBSD,
  Termux, Slackware, Nix et le manifeste Windows annonçaient encore 3.0.0 ;
  l'ebuild Gentoo est renommé `sermo-3.2.0.ebuild` (il tire sa version de son
  nom). La formule Homebrew prend l'archive de l'étiquette `v3.2.0`.
- **Workflow macOS** : le numéro de l'archive d'essai est lu dans la formule
  (il était figé à 3.0.0, et `brew test` compare ce numéro à `--version`).

## [3.2.0] — 2026-11-04

### Modifié

- **En-têtes MAVLink embarqués rafraîchis** (`sermo-source/tiers/mavlink/`) :
  c_library_v2 `8c63a49` (12 oct.) → `a2d0ecf` (28 oct.). Même jeu de 254
  fichiers ; changements de commentaires (`coordinate_frame` « superseded »),
  `MAV_AUTOPILOT_BETAFLIGHT=22`, `MAV_SYS_STATUS_SENSOR_MOTOR_OUTPUTS`
  redéfini. Bancs faux drone rejoués : tout tient. `debian/copyright` suit.

### Corrigé

- **La documentation disait encore « pas de pilotage »** à dix endroits écrits
  en 3.1 : manuel utilisateur (fr/en), pages `man` des ports (section 1) et du
  langage XML (section 5, gtk3 et gtk4), manuel Texinfo, README de l'exemple
  `mavlink`, référence servie aux assistants IA par sermoman-mcp, complément
  de `sermo_schema` (sermoia-mcp). Ils décrivent maintenant le pilotage de la
  3.2.0 et sa garde, comme `SECURITY.md`. Trouvé en préparant le site, avant
  l'étiquette.
- **Exemple caméra : `ffplay` est un paquet à part** depuis ffmpeg 7:9 dans
  Debian testing (vu le 2026-11-03) : `ci/dependances.txt` l'installe (sans
  lui, le banc « aperçu caméra » rend 77, compté en échec en CI) ; les messages
  et le README de l'exemple disent `apt install ffplay`. Et quand `bwrap` est
  installé mais privé de ses espaces de noms (conteneur sous seccomp ou
  AppArmor : « Creating new namespace failed »), `CA_BAC=auto` le dit et joue
  sans bac au lieu de laisser le lecteur mourir ; `require` refuse. Mesuré dans
  trois conteneurs debian:testing (simple, sans seccomp/AppArmor, privilégié) :
  le banc passe dès que les espaces de noms sont permis — la mort de ffplay
  sous bwrap vue sur la CI GitLab (2026-10-21) n'est pas reproduite ; la trace
  en gardera désormais la raison (ci-dessous).
- **`ci/bancs.sh` : un banc « NON JOUÉ » recopie sa raison entière dans la
  trace** (ligne « ↳ … »). Jusqu'ici elle restait dans le journal, que la page
  publique du job ne montre pas sans compte, et la ligne de verdict était
  coupée à 80 caractères.

### Ajouté

- **`sermo.schema.json` : le langage XML lu dans le code** (`outils/schema/generer.py`).
  Balises et balises à attributs (lexer), alias, balises de contenu et conteneurs
  (grammaire), boutons de stock, sources et cibles, préfixes d'action
  (`stringman.c`), signaux (`signals.c`), et widget par widget les attributs que
  chaque port lit (`get_tag_attribute`), avec la liste des ports ; gtk3/gtk4
  acceptent toute propriété GObject (`attributs_libres`). Seule part écrite à la
  main : la famille de chaque widget, et un widget sans famille fait échouer la
  génération. `tests/garde_schema.sh` (dans `ci/bancs.sh`) : régénération à
  l'identique, chaque balise employée par les 294 dialogues du dépôt connue,
  témoin. Pas d'XSD : mesuré, 266 de ces 294 dialogues ne sont pas du XML strict
  (`<button ok>`, `<input file>`). Livré par `sermo-doc`
  (`/usr/share/doc/sermo-doc/sermo.schema.json`).
- **sermoia-mcp : `sermo_schema` sert ce fichier**, embarqué au build (CMake), plus
  le complément éditorial (sources et cibles, exemple minimal, sortie, règle) ;
  la constante tapée à la main disparaît. Son banc vérifie que les widgets servis
  sont ceux du fichier, au même commit.
- **Tutoriel « sermo avec un assistant IA » : une séance réelle**, jouée le
  2026-11-04 avec sermoman-mcp et sermoia-mcp par le protocole MCP (demande de
  congés : recherche dans le manuel, schéma, exemples, XML, `sermo_check`,
  `sermo_render` avec un calendrier coupé puis corrigé, `sermo_run` avec un
  délai tombé puis les valeurs, `sermo_vote`). Résumé dans
  `sermoia-mcp/README.md` (fr/en), version complète avec les images sur le
  site (page Assistant IA). Seul client montré : Claude Code ; rien d'inventé.
- **Badges lus en direct en tête des README** (fr/en) : état du pipeline GitLab
  (badge natif) et dernière version (shields.io, qui lit l'API GitLab ; le badge
  natif « release » de GitLab exige une session, mesuré : 403 vers la page de
  connexion). Rien d'écrit à la main. Pas de badge GitHub Actions : le miroir
  n'a aucune exécution (API : 0), il afficherait « no status ».
  `tests/garde_badges.sh` (banc de publication, hors `ci/bancs.sh`) télécharge
  chaque badge : 200, SVG, et un texte qui n'avoue pas l'absence de donnée
  (« unknown », « not found », « no status ») ; les deux README doivent porter
  les mêmes adresses ; témoin : un projet inexistant est vu mort.
- **Un seul fichier de chiffres pour les bancs : `_journaux/bilan.json`**
  (`ci/bilan-json.sh`, joué en fin de `ci/bancs.sh`). Les cas XML, de
  comportement, les garanties de durcissement, les widgets cliqués, les cas
  d'échappement, les exemples ouverts, `--glade-xml` et `<terminal>` sont LUS
  dans les journaux, port par port, avec le verdict de chaque banc
  (`_journaux/bancs/verdicts.tsv`, nouveau). La même chose tient sur une ligne
  `BILAN-JSON: {…}` en fin de trace, que la page publique du job de CI garde.
  `ci/bilan-md.sh` réécrit depuis ce JSON le bloc « Dernière passe des bancs »
  de `BILAN_SANTE.md` (tableau « Par backend », entre deux repères invisibles) ;
  le site reprend le même fichier pour « Ce que les bancs vérifient ». Avant :
  recopiés à la main, et faux (le bilan disait 61 cas et 176 bancs quand la CI
  en jouait 78 et 265). Banc : `tests/garde_bilan_json.sh` (journaux
  fabriqués, sabotage d'un chiffre vu).
- **`tests/garde_mavlink_amont.sh`** : banc de publication pour la copie figée
  de `mavlink/c_library_v2` (`sermo-source/tiers/mavlink/`). Télécharge
  l'archive du commit noté dans `LISEZMOI`, compare SHA-256 et chaque fichier
  octet à octet, puis lit la tête de l'amont et dit l'écart (commits, dates,
  fichiers touchés dans les dialectes embarqués). 77 sans réseau ; hors
  `ci/bancs.sh` (l'amont bouge chaque semaine). Suite d'un audit extérieur.
- **`<action mavlink>` : piloter (armer, décoller, changer de mode,
  désarmer)** (jalon M3a ; ArduPilot Copter). `pilote=armer|desarmer|decoller`
  ou `pilote=mode&mode=guided|loiter|poshold|brake|rtl|smart_rtl|land` ; ligne
  `pilotage lat … lon … rayon … hauteur … decollage … modes …` de la liste
  blanche (barrière de sermo, hauteur de décollage fixée, modes permis ;
  STABILIZE, ACRO, ALT_HOLD, AUTO jamais). Chaque ordre : deux appuis ; 2,5 s
  au plus du clic à l'envoi (3,5 s pour désarmer), état relu de moins de
  0,5 s ; barrière de l'autopilote active et pas plus large ; drone dans la
  barrière (sinon RTL/SMART_RTL/LAND seulement) ; armer et décoller au sol en
  GUIDED, jamais forcé ; désarmer vu posé 2 s ; refus si autre station, autre
  autopilote ou messages signés. État au sol et position demandés au drone
  juste avant l'envoi. Bancs : faux drone 90 cas (dont une radio lente par
  latence simulée), SITL 43 cas en vol réel. Exemple
  `examples/mavlink/drone-pilotage.sh`.
- **`<action mavlink>` : aller à un point** (jalon M3b ; ArduPilot Copter).
  `pilote=aller&lat=…&lon=…&hauteur=…` (nombres ou variables du dialogue) ;
  point et hauteur (1 m au moins) dans la barrière de sermo ; drone armé, en
  vol, déjà en GUIDED (l'ordre ne change jamais de mode) ;
  `SET_POSITION_TARGET_GLOBAL_INT` en hauteur relative au départ, position
  seule ; succès quand la cible relue sur le drone est la même. Bancs : faux
  drone 107 cas (cadre et masque vérifiés), SITL 47 cas (le drone va au point).
- **`<action media>` : photo et vidéo d'une caméra** (fiche 06, J3) :
  `commande=photo&fichier=/…jpg|png`, `commande=enregistrer&fichier=/….mkv&duree=1..600`
  (caméra en MJPEG, images recopiées sans réencodage), `commande=couper`. Caméra
  en cours seulement ; chemin absolu normalisé, extension fermée, dossier à
  l'utilisateur sans écriture groupe/autres, fichier créé par `O_EXCL` en 600.
  « ENREGISTREMENT » dans le titre et l'image. La confirmation est faite par le
  dialogue : exemple **`camera-capture`** (porte `approbation`, chemin exact et
  durée montrés).
- **RTSP à mot de passe** : `identifiants=` vaut pour `rtsp(s)://`. mpv démarre
  sans source (`--idle=once`) ; l'adresse avec le mot de passe n'existe qu'en
  mémoire et part par le socket privé (`loadfile`). Clé `transport=tcp|udp`.
- **Vidéo dans la fenêtre sous Wayland (gtk3)** : `<drawingarea embed="true"
  media="NOM">` exporte `zone` hors X11 ; `<action media>` lance alors
  `sermo-media-images` (libmpv, rendu logiciel) dans la cage, sans accès à
  l'écran ; la zone lit son fichier d'images (`sermo_images.h`) par `pread`,
  en-tête borné. Mesuré sous sway : 30 images/s, gtk3sermo 14,5 %, décodeur
  11,4 % d'un cœur (640x480). Nouvelle dépendance de construction : libmpv-dev.
- **qt6** : `<drawingarea embed="true">` a sa propre fenêtre X11 et l'exporte ;
  la vidéo s'y incruste comme avec gtk3.

### Bancs

- `garde_sermo_media.sh` : photo, enregistrement, couper, refus de chemins,
  RTSP par le socket (aucun secret en argument ni dans un fichier) ;
  `garde_camera_capture.sh` (sans ouvrir la caméra).

## [3.1.2] — 2026-10-20

Correctif de sécurité.

### Corrigé

- **Cage de mpv (`sermo-cible-media`) : sockets de session joignables.** Sous
  `--ro-bind / /`, `connect()` vers un socket de `/run/user/<uid>` réussissait
  dans la cage (mesuré) : bus D-Bus de session, agents. Désormais
  `--tmpfs /run/user` (et le dossier de session s'il est ailleurs) ; seuls le
  dossier du lecteur, pulse et Wayland sont remontés ;
  `DBUS_SESSION_BUS_ADDRESS` est retiré. PipeWire n'est pas remonté
  (`pipewire-0` donne aussi l'écran et les caméras) : `--ao=pulse,null` (sans
  quoi mpv restait bloqué après l'échec de PipeWire). Reste ouvert : les
  sockets abstraits, joignables pour une source réseau (pas de
  `--unshare-net`), voir [SECURITY.md](SECURITY.md).
- **efl1sermo : `<drawingarea>` prend la taille demandée.** La taille lue
  était posée par `evas_object_resize` ; dans une boîte, c'est la taille
  minimale qui compte, et la zone retombait à zéro. Banc
  `garde_render_zone.sh` (sept ports qui rendent une image ; ancien efl1 :
  rouge).

### Modifié

- **Documentation relue une seconde fois contre le code**, en français et en
  anglais (caméra, `<notebook>`, `width-request` port par port, pages du XML,
  `<terminal>` port par port, `dans=` et `embed="true"`).
- En pause, la position lue par `<input media>` peut retarder de 0,1 à 0,2 s
  (pulse retranche sa latence ; 1.86 pour un saut à 2, mesuré).

### Bancs

- `garde_sermo_media.sh` : sonde dans la cage (un socket de session refusé,
  pulse joint, variable du bus absente), 4 jumeaux rouges ; étape 16 à
  ±0,25 s.

## [3.1.1] — 2026-10-19

Correctif : la vidéo dans la fenêtre du dialogue.

### Ajouté

- **`<action media>` : clé `dans=$VARIABLE`**, la variable d'un `<drawingarea embed="true">`.
  gtk3 sous X11 y exporte l'identifiant X11 de la zone ; mpv y dessine
  (`--wid`), dans sa cage bubblewrap quand bwrap est installé, hors du
  processus sermo.
  Variable vide ou absente, ou pas d'affichage X11 : **repli** sur la fenêtre
  séparée de la 3.1.0, avec le message « fenêtre séparée ». Valeur qui n'est
  pas un nombre de 1 à 2³²−1 : refus, mpv n'est pas lancé. Incrusté, mpv ne lit
  ni la souris ni le clavier de la fenêtre (mesuré sous xfwm4 : sinon un clic
  laissé sur le bouton relançait l'action deux à trois fois). Caméra
  incrustée : `CAMÉRA ACTIVE — <nom>` écrit dans l'image, le titre n'étant
  plus visible.

### Modifié

- **`<drawingarea embed="true">` (gtk3, X11)** : la variable vaut l'identifiant
  X11 de la zone une fois affichée (chaîne vide avant, et sous Wayland). Sans
  `embed`, rien ne change : la variable reste vide (le banc de comportement
  l'a exigé : un nombre qui change à chaque lancement serait sorti à la
  fermeture du dialogue).
- **`<drawingarea>` (gtk4)** : lit `width-request` et `height-request`, comme
  gtk3, qt6, fltk1 et efl1 (sdl3, lvgl, ncurses et html lisent `<width>` et
  `<height>`) ; `width` et `height` restent acceptés. Manuel corrigé (il
  écrivait `width=`).

### Bancs

- `garde_sermo_media.sh` : incrustation, repli, refus de `dans=`, indicateur
  de caméra, entrée de mpv coupée ; lecture d'un nombre sous locale française.

## [3.1.0] — 2026-10-19

Domotique, drones, son et vidéo, domaine par domaine ; lecture avant écriture
dans chaque domaine. Ce qui est fait :

### Ajouté

- **`<input mqtt>` : lire la domotique depuis le XML, en lecture seule.**
  `<input mqtt>mqtt://hôte:1883?sujet=maison/salon/temperature</input>` montre
  le message retenu du sujet, sinon le prochain (au plus `delai=`). Programme
  d'aide `sermo-source-mqtt` (libmosquitto), nouveau paquet du même nom ; même
  mécanique que Modbus et OPC UA (cache, `perime=`, pause après échec, fenêtre
  jamais figée). Il s'abonne et lit, il ne publie jamais. Jokers `+` et `#`
  refusés. **Identifiants** : `identifiants=/chemin` vers un fichier
  `utilisateur:mot de passe`, refusé s'il n'est pas à l'utilisateur ou si un
  autre peut le lire — jamais dans l'adresse, qu'on lit avec `ps`. Sur
  `mqtt://` (non chiffré), des identifiants sont **refusés avant toute
  connexion** : ils passeraient en clair sur le réseau. Seule exception :
  l'adresse porte `clair=oui`, écrit par l'auteur du dialogue pour un réseau
  local de confiance ; `clair=` n'admet que « oui » et ne vaut qu'avec
  `mqtt://`. La règle vaut pour `sermo-source-mqtt` comme pour
  `sermo-cible-mqtt` (`sermo-source/mqtt-commun.c`). Bancs :
  `garde_sermo_source_mqtt.sh` (contre deux serveurs mosquitto lancés pour
  l'essai et un serveur muet ; quatre mutations, toutes attrapées),
  `garde_input_source.sh` (neuf ports) et le test unitaire du cœur.
- **`<input mqtt>` chiffré : `mqtts://`** (port 8883). `confiance=` (certificat
  de l'autorité qui a signé le serveur) est obligatoire : aucun mode « tout
  accepter » ; le nom du serveur est vérifié contre son certificat.
  `certificat=` et `cle=` (clé en `chmod 600`) pour un serveur qui exige un
  certificat du poste. Bancs : trois serveurs chiffrés lancés pour l'essai
  (bonne autorité, certificat au nom d'un autre, certificat du poste exigé) ;
  huit mutations, toutes attrapées.
- **`<action mqtt>` : commander la domotique d'un clic** — la seule écriture
  de sermo, programme `sermo-cible-mqtt` dans son propre paquet. Refusé à la
  lecture du XML hors d'un `<button>` ou d'un `<menuitem>` (minuteur, champ,
  case…), et le nom `sermo-cible-` écrit à la main dans un `<input>` ou une
  `<action>`. Liste blanche fermée en fichier (`~/.config/sermo/cibles-mqtt` en
  600, `/etc/sermo/cibles-mqtt` à root) — le dossier personnel vient de la base
  des comptes, pas de `$HOME` ; valeurs bornées par sujet (`on|off`,
  `18..24`) ; `valeur=$NOM` pour une variable du dialogue ; QoS 1, jamais
  répété. Bancs : `garde_sermo_cible_mqtt.sh` (témoin abonné à tout, listes
  dans un espace isolé ; en CI, conteneur root jetable), `garde_action_cible.sh`
  (neuf ports : refus à la lecture, rien sans clic, un clic = un appel ; clic non
  mesurable sous Xvfb pour efl1 et html) ; huit mutations du programme, deux du
  lecteur XML, toutes attrapées. Le code commun à la lecture et à l'écriture vit
  dans `sermo-source/mqtt-commun.c`.
- **`<input mavlink>` : la télémétrie d'un drone, en lecture seule.**
  `udp://`, `tcp://` (simulateur), `serie://` (radio USB) ; quatorze
  champs (tension, batterie, position, hauteur, armé, mode…). Seul l'autopilote
  est écouté (station sol, caméra ignorées) ; rien n'est émis sur le lien.
  Programme `sermo-source-mavlink`, nouveau paquet ; en-têtes C de MAVLink
  embarqués (`sermo-source/tiers/mavlink` : LGPL-3 avec l'exception MAVLink,
  MIT une fois intégrés au binaire ; SHA-256 de Heimdal en BSD-3).
  Exemple de tableau de bord et faux drone (pymavlink, une implémentation
  indépendante) dans `examples/mavlink/`. Banc `garde_sermo_source_mavlink.sh`
  (trois liaisons, le drone ne reçoit aucun octet ; six mutations attrapées).
- **`<action mavlink>` : régler un drone au sol, et les ordres de sécurité.**
  Un clic règle **un** paramètre de l'autopilote (drone désarmé),
  ou donne **un** ordre : `rtl` (retour au départ), `land` (atterrir sur
  place), `terminaison` (couper les moteurs, **deux appuis dans les 5 s**).
  Liste blanche fermée `cibles-mavlink` (paramètre et intervalle, ordres
  permis) ; familles `ARMING_*`, `FLTMODE*`, `SERVOn_FUNCTION`, `BRD_SAFETY*`,
  `FENCE_*` jamais réglées, même écrites dans la liste ; refus si une autre
  station sol parle au drone ; succès sur la seule preuve du drone (valeur
  relue, ordre « accepté ») ; aucun battement envoyé. Programme
  `sermo-cible-mavlink`, nouveau paquet ; le lien est partagé avec la lecture
  (`sermo-source/mavlink-commun.c`). Bancs : `garde_sermo_cible_mavlink.sh`
  (faux drone, partout) et `garde_sermo_cible_mavlink_sitl.sh` (ArduPilot
  Copter 4.7.2 simulé : réglage relu, refus en vol, retour, atterrissage,
  coupure). Exemple `examples/mavlink/drone-commande.sh`.
- **`<action mavlink>` : envoyer une mission de points de passage.**
  `mission=/chemin/vol.waypoints`, fichier « QGC WPL 110 » de Mission
  Planner ou QGroundControl ; points de passage seulement (hauteur au-dessus du
  départ, attente 0 à 60 s), 100 au plus ; ligne `mission rayon R hauteur H`
  de la liste blanche (R m autour de la position actuelle du drone, 0 à H m,
  H ≤ 120) ; drone désarmé ; la mission est **relue sur le drone** et comparée
  point par point avant d'annoncer le succès ; elle n'est pas lancée. Lecteur
  de fichier à part (`sermo-source/mission-wpl.c`). Bancs : 18 cas de plus au
  faux drone, 6 au simulateur.
- **`<action media>` et `<input media>` : le son et la vidéo.** Un bouton lit
  un son ou une vidéo par mpv :
  `<action media>media://nom?commande=lire&source=file:///chemin/son.ogg</action>`,
  puis `pause`, `reprendre`, `arreter`, `aller` (0 à 86 400 s), `volume`
  (0 à 100), `muet`, `son` ; `valeur=$NOM` pour une variable du dialogue.
  `<input media>media://nom?donnee=etat</input>` rend `stopped`, `playing`,
  `paused` ou `error`, et sur demande `position` et `duree` ; il ne fait que
  demander. Deux programmes, chacun dans son paquet : `sermo-cible-media`
  (lance et commande, dépend de mpv, recommande bubblewrap) et
  `sermo-source-media` (lit l'état, recommande `sermo-cible-media`).
  Comme `<action mqtt>`, `<action media>` est refusé hors d'un `<button>` ou
  d'un `<menuitem>`. **Liste fermée de commandes** : le programme n'envoie à
  mpv que des requêtes fixes et des nombres bornés écrits par lui (la commande
  « run » de mpv lancerait du shell). **Sources filtrées avant mpv**, qui n'a
  aucune liste blanche : `file://` (chemin réel, fichier ordinaire),
  `http(s)://`, `rtsp(s)://`, `v4l2://` (une caméra, voir plus bas) ; jamais d'identifiants dans l'adresse ; mot de
  passe HTTP(S) par `identifiants=`, un fichier en 600, jamais en argument ;
  RTSP à mot de passe refusé. **mpv tourne dans une cage bubblewrap** :
  système en lecture seule, dossier personnel vide, réseau coupé pour un
  fichier local ou une caméra. bwrap est obligatoire pour une source réseau ;
  pour un fichier local ou une caméra, il sert s'il est là, sinon mpv tourne
  sans cage et un message le dit. mpv s'arrête quand le dialogue se ferme ; 4 lecteurs au
  plus. Limites : la vidéo s'affiche dans la fenêtre de mpv, pas encore dans
  celle du dialogue ; essayé sous X11, **Wayland non essayé**. Banc
  `garde_sermo_media.sh` (faux mpv, vrai mpv sur un son silencieux fabriqué,
  vraie fenêtre gtk3 : un clic lance, la fermeture arrête mpv) ; onze
  mutations sur douze attrapées (la douzième, des identifiants dans
  l'adresse, est aussi refusée par un autre contrôle).
- **`<action media>` : la caméra comme source.**
  `source=v4l2:///dev/videoN` ; le nœud doit être un vrai `/dev/videoN`, un
  périphérique caractère, et le nœud d'image de la caméra (pas un nœud de
  métadonnées). L'adresse donnée à mpv est construite par le programme depuis
  le nœud réel, jamais recopiée du texte reçu. `taille=` (320x240, 640x480,
  1280x720, 1920x1080) et `format=` (mjpeg, yuyv422) en listes fermées,
  refusés pour une autre source. La fenêtre de mpv porte le titre
  « CAMÉRA ACTIVE ». La cage ne reçoit que ce nœud et n'a pas de réseau. Une
  caméra occupée est refusée, jamais forcée : une seule nouvelle tentative
  1,5 s plus tard, puis un message (`sermo-source/sermo-cible-media.c`).
- **Quinze exemples prêts à l'emploi**, livrés par `sermo-doc` sous
  `/usr/share/doc/sermo-doc/examples/<dossier>/` :
  - `approbation` : une porte d'approbation humaine ; avant une action
    risquée, une fenêtre *Refuser* / *Autoriser*, et le code de retour dit la
    réponse ;
  - `bluetooth-scan` : les appareils Bluetooth à portée et ceux que le poste
    connaît déjà, en lecture seule ;
  - `bus-can` : écouter un bus CAN ; une trame n'est envoyée qu'après la
    fenêtre d'approbation ;
  - `camera-apercu` : voir une webcam ou une caméra IP sur un clic, sans rien
    enregistrer ;
  - `certificat-tls` : le certificat TLS d'un serveur (chaîne, nom, jours
    avant expiration), sans droits ;
  - `dns-testeur` : résoudre un nom et comparer jusqu'à six résolveurs ;
  - `domotique-mqtt` : lire des capteurs et commander d'un clic, en balises
    natives MQTT, avec une fausse maison pour l'essai ;
  - `gnss-moniteur` : l'état d'un récepteur GNSS/GPS par gpsd (position,
    qualité, satellites), avec un mode démo ;
  - `heure-ntp` : l'horloge est-elle juste ? NTP, écart, fuseau, en lecture
    seule ;
  - `journal-direct` : suivre le journal systemd en direct, filtré par
    gravité et par unité ;
  - `lecteur-media` : lire un son ou une vidéo (lire, pause, reprendre,
    arrêter, volume ; état, position et durée) ;
  - `liaison-serie` : écouter un port série ; une ligne n'est envoyée
    qu'après approbation ;
  - `reseau-testeur` : connexions TCP, test de port, trame, HTTP, datagramme
    UDP et ping, sans droits particuliers ;
  - `usb-moniteur` : les appareils USB branchés et les branchements en
    direct, sans rien modifier ;
  - `wifi-scan` : les réseaux Wi-Fi à portée et l'occupation des canaux, en
    lecture seule.
- **`tests/garde_spdx_scripts.sh`** : chaque script suivi (`.sh`, `.py`,
  exécutable à shebang) doit porter dans son en-tête SPDX la licence que lui
  donne `debian/copyright`.

### Modifié

- **system-tools ne demande plus qu'un mot de passe** pour la mise à jour :
  un seul `pkexec sh -c '…'` au lieu de deux `pkexec`. Les cinq exemples
  showcase écrivent leurs textes avec leurs accents (Identité, Âge,
  Préférences…).
- **Recettes hors Debian** (Arch, Fedora/RPM, Alpine, Gentoo, Slackware,
  Nix) : elles construisent la 3.0.0 ; elles visaient encore l'archive 2.8.2.
- **Documentation** : Windows, Android, BSD et macOS (port ncurses) décrits
  dans le README, COMPILE, SECURITY et le manuel utilisateur ; SECURITY
  remesurée le 2026-10-17 sur les paquets 3.0.0-1 (sermo n'élève jamais ses
  droits ; system-tools, lui, appelle pkexec) ; le manuel dit qu'un `<text>`
  garde la fin de ligne de son `<input>`, alors qu'un `<entry>` la retire
  (comportement hérité de gtkdialog, gardé, avec la parade).

### Corrigé

- **htmlsermo en mode serve ne rend plus que les variables du dialogue.** Le
  micro-serveur imprimait, et posait dans l'environnement, chaque champ reçu :
  celui qui remplit la page pouvait en ajouter un (`PATH`, `LD_PRELOAD`…) avec
  les outils du navigateur, et un script qui fait `eval "$(htmlsermo …)"` le
  reprenait. La sortie est maintenant celle des autres ports : les variables
  déclarées par le dialogue (valeur reçue, sinon valeur de départ) et `EXIT`.
  Et six champs sortaient sans nom (`<comboboxtext>`, `<password>`,
  `<searchentry>`, `<switch>`, `<list>` en forme `<variable>` enfant), et un
  `<togglebutton>` sans état : un navigateur ne les renvoyait pas. Banc
  `garde_html_serve.sh` (rouge sur l'ancien binaire : dix défauts).
- **gtk4sermo : `<levelbar>` suit `range-min` et `range-max`**, comme l'étalon
  et les sept autres ports ; une jauge 0..100 restait sur 0..1, pleine dès 1.
  Banc `garde_render_jauge.sh` sur les sept ports qui rendent une image.
- **`g_strdup` sûr sur `NULL` dans cinq ports** (sdl3, lvgl, html, ncurses,
  efl1), comme GLib : ces ports l'imitaient par un `strdup` nu, qui plante sur
  `NULL` là où GLib rend `NULL` (qt6 et fltk1 avaient déjà la garde). Vu par
  gcc (`-Wnonnull`) sur le code de `<notebook>`. Un manque de mémoire arrête
  net, comme GLib.
- **gtk4sermo : `<drawingarea>` lit `width-request` et `height-request`**,
  comme les autres ports ; `width` et `height`, l'ancienne écriture, restent
  lus.
- **`<notebook>` : l'`<input>` lu à l'ouverture choisit la page sur tous les
  ports.** gtk3sermo le perdait : GtkNotebook refuse de changer de page tant
  qu'elle n'est pas montrée, et le premier passage arrive avant l'affichage
  (`echo 1` laissait la page 0) ; la page est désormais retenue et posée à
  l'affichage, comme gtk4sermo le faisait déjà. Les sept autres ports avaient
  copié cette perte : ils posent la page lue, et l'attribut `page="…"`, qu'ils
  ignoraient, l'emporte au premier passage comme chez GTK. lvglsermo : un
  redimensionnement de la vue ne change plus d'onglet (LVGL recalculait
  l'onglet à la fin du défilement et retombait à côté dans un grand dialogue) ;
  le clic de l'utilisateur sur un onglet compte toujours. Banc : cas 78.
- **`<input mqtt>` refusait un serveur joignable par une seule de ses adresses**
  (« localhost » : ::1, où rien n'écoute, avant 127.0.0.1). La connexion non
  bloquante n'essayait que la première adresse ; elle les essaie toutes,
  bornée par `delai=`.
- `sermo-source-mqtt` pouvait finir tué par SIGPIPE (code 141) après une
  lecture chiffrée réussie.
- Le banc de `<input mqtt>` n'aurait pas tourné en CI : lancé en root,
  mosquitto passait sous le compte « mosquitto » et ne lisait plus les clés
  d'essai. Il garde le compte qui l'a lancé.
- **Pages de manuel du langage XML livrées** : `haplo-dialog-xml(5)` (paquet
  `sermo-backend-gtk3`) et `gtk4sermo-xml(5)` (paquet `sermo-backend-gtk4`).
  Les pages de la section 1 y renvoyaient sans qu'elles soient installées.
- **Paquets du lecteur** : `sermo-cible-media` dépend de mpv (sans lui, rien
  ne se lit) ; `sermo-source-media` recommande `sermo-cible-media`, pas mpv.
  `ci/construire.sh` vérifie les huit programmes d'aide, pas cinq.
- **Le code du lecteur n'emploie plus `strcpy` ni `strtod`** : copie bornée
  par `memcpy` (la longueur est contrôlée juste avant) ; nombres lus en locale C
  (`strtod_l`) : « 12.5 » se lit pareil quelle que soit la langue du poste.
- **`debian/copyright`** : seize fichiers écrits pour sermo en CC0 étaient
  déclarés GPL-2+ (bloc des exemples hérité de gtkdialog). Le fichier est de
  nouveau produit par son générateur (`packaging/copyright-dep5.py`) et
  complété : MAVLink déclaré tel que son texte le dit (LGPL-3 sous forme
  source, MIT par exception une fois intégré au binaire) ; code compilé dans
  `lvglsermo` et non déclaré : analyseur SVG de ThorVG (BSD-2 des EFL),
  interpolation Lottie (MPL-2.0), rapidjson (Expat), polices Montserrat et
  Font Awesome (OFL-1.1) ; `lv_conf.h` en MIT ; le texte de TJpgDec est sa
  licence (`LICENSE.txt`), et non plus tout son source.

### Sécurité

- **Les programmes d'aide n'étaient pas durcis** (`sermo-source-modbus` et
  `sermo-source-opcua` de la 3.0.0 publiée) : ni CET (IBT, SHSTK) ni FORTIFY,
  faute des options que portent les ports. Le banc de durcissement ne visait
  que les ports, il ne l'a donc jamais vu. Les huit programmes d'aide ont
  désormais les 8 garanties, et `ci/bancs.sh` les contrôle.

### Mesuré

- `ci/bancs.sh` complet : 262 bancs, 0 échec (passage final de la 3.1.2, 2026-10-19).
- 2026-10-18 : au passage complet, un banc était rouge, celui des fonctions
  interdites sur le code du lecteur (`strcpy`, `strtod`) ; corrigé, puis
  rejoué vert. Comportement : 78 cas, à parité sur
  les 9 ports. Construction des neuf ports, de lvgl léger, de sermoia-mcp et
  des huit programmes d'aide : 0 avertissement (cc 16.2, cmake 4.3.4).
  27 paquets binaires (`debian/control`), dont 20 propres à une architecture.

### Pas dans cette version, prévu en 3.2.0

- Le pilotage d'un drone : armer, décoller, changer de mode, se déplacer.
- La vidéo intégrée dans la fenêtre du dialogue.
- L'essai du lecteur son et vidéo sous Wayland.

## [3.0.0] — 2026-10-15

Elle réunit deux lignes de travail. Le port ncurses sort de Linux : Windows
10/11, Android (Termux), FreeBSD et OpenBSD ; les commandes passent par un seul
lanceur, dont le shell se règle par `SERMO_SHELL`. Et sermo lit un automate
depuis le XML, en lecture seule : `<input modbus>`, `<input opcua>`. Ni le
langage XML ni le contrat entre le cœur et les ports ne sont rompus (trois
fonctions facultatives s'ajoutent au contrat) : le passage à 3 est un choix de
numéro du mainteneur, voir [VERSIONING.md](VERSIONING.md).

### Ajouté

- **`<input modbus>` et `<input opcua>` : lire un automate depuis le XML, en
  lecture seule.** `<input modbus>tcp://hôte:502?registre=1&diviseur=10</input>`,
  `<input opcua>opc.tcp://hôte:4840?noeud=ns=1;s=nom</input>` (certificats :
  `mode=chiffre&certificat=…&cle=…&confiance=…`). Le cœur traduit la balise en
  une commande qui lance un programme d'aide (`/usr/libexec/sermo`, nouveaux
  paquets `sermo-source-modbus` et `sermo-source-opcua`), l'adresse encodée en
  un seul argument sans métacaractère : jamais de `/bin/sh`, la liste blanche
  `SERMO_ALLOWED_CMDS` s'applique, et les neuf ports la lisent sans changement.
  Paramètre inconnu refusé ; pause de 5 s après un échec ; **la fenêtre ne se
  fige jamais** : une valeur de moins de 10 s (`perime=`) est montrée tout de
  suite et relue en arrière-plan, seule la toute première lecture d'une adresse
  attend l'équipement (mesuré, équipement qui ne répond jamais : 10 clics sur
  « Fermer », 10 fermetures en 103 à 135 ms ; avant, 1 sur 10 à 1,2 s) ; cache
  commun (`cache=`, 900 ms) et
  lectures une à une par équipement : six widgets sur la même adresse, une
  seule connexion (mesuré par un relais qui compte). Bancs : `garde_input_source.sh` (neuf
  ports), `garde_sermo_source.sh` (programmes d'aide contre un faux automate et
  un faux serveur), test unitaire `test_sermo_source.c`.
- **`sermo-backend-lvgl-leger`** : le même `lvglsermo` construit sans ThorVG
  (option `SERMO_LVGL_LEGER`) : 1 663 Kio au lieu de 2 399 (−31 %), mêmes
  valeurs (banc de comportement à parité), sans les icônes SVG des thèmes. Il
  remplace `sermo-backend-lvgl` : on installe l'un ou l'autre.
- **Bancs de qualité** : `garde_poids.sh` (plafond de poids par port,
  `tests/poids-plafonds.txt`) dans `ci/bancs.sh` ; `garde_sanitizers.sh` (neuf
  ports sous ASan + UBSan, erreurs fatales, témoin fautif qui doit s'arrêter),
  sur demande : `SERMO_BANC_SANITIZERS=1`.
- **Exemples Modbus et OPC UA livrés dans `sermo-doc`** (sources seulement :
  `/usr/share/doc/sermo-doc/examples/modbus`, `…/opcua`).
- **Deux exemples industriels, en lecture seule** : `examples/modbus/`
  (`modbus-lecture.sh` lit des registres d'un automate Modbus/TCP par
  `mbpoll`) et `examples/opcua/` (`opcua-lecture.sh` et `opcua-lire`, un petit
  client C open62541 sans aucun service d'écriture). Jauges et valeurs se
  mettent à jour chaque seconde ; un faux automate (`faux-automate.py`,
  python3-pymodbus) et un faux serveur (`faux-serveur-opcua`) permettent
  l'essai sans matériel. La lecture part en fond : un équipement injoignable ne
  fige pas la fenêtre.
- **OPC UA à certificats** : `opcua-lire -m sign|chiffre -c … -k … -T …` (et
  `OPCUA_MODE`, `OPCUA_CERTIFICAT`, `OPCUA_CLE`, `OPCUA_CONFIANCE` dans la
  fenêtre). Le client ne fait confiance qu'aux certificats donnés par `-T` : pas
  de mode « tout accepter ». `faux-serveur-opcua PORT --securise` et
  `certificats-essai.sh` permettent l'essai.

- **Windows 10/11, en natif** (port ncurses) : un seul `ncursessermo.exe`,
  compilé en croisé depuis Debian (mingw-w64, UCRT) et lié en statique. Texte et
  console en UTF-8 ; commandes par `CreateProcess` (shell par défaut : cmd.exe,
  ou busybox-w32 désigné par `SERMO_SHELL`) ; liens par `ShellExecute`, pour
  `http`, `https` et `mailto` seulement. La limite des `<input>`
  (`SERMO_INPUT_MAX`) n'existe pas encore sous Windows. Détail :
  [packaging/autres-os/README.md](packaging/autres-os/README.md).
- **Termux (Android)** : recette du port ncurses au format termux-packages. Les
  ports graphiques s'y construisent à la main, huit sur neuf (pas efl1 : EFL
  n'existe pas dans Termux) ; la marche à suivre est dans le même README.
- **FreeBSD et OpenBSD** : un port du système pour le port ncurses.
- **`SERMO_SHELL`** : le shell qui lance une commande à syntaxe shell, jusqu'ici
  `/bin/sh` écrit en dur. Retenu s'il désigne, par un chemin absolu, un
  programme exécutable ; sinon, celui choisi à la construction
  (`SERMO_SHELL_DEFAUT`, `/bin/sh` par défaut). Une valeur refusée est dite une
  fois sur stderr. Vaut pour les neuf ports ; le code qui lance les commandes
  n'existe plus qu'à un endroit (`libsermocore/src/sermo_lanceur.c`).

### Sécurité

- **Protection du flot de contrôle choisie après essai** : CET sur x86, BTI/PAC
  sur ARM64. Écrite en dur, l'option de x86 empêchait toute construction ARM64.
  Les objets compilés à part (`neutral_glist.c`, `image_load.c`, ImGui) sont
  désormais durcis comme le binaire : sur x86, la marque CET était posée sur un
  binaire dont ils n'avaient pas les instructions ; sur ARM64, ils faisaient
  perdre la marque BTI/PAC au binaire entier.
- **sermoia-mcp : FORTIFY n'agissait pas.** Sans type de construction, CMake ne
  passait aucune optimisation et `_FORTIFY_SOURCE` restait sans effet. Release
  par défaut, comme les ports.

### Corrigé

- **`refresh` rejoue l'`<input>` sur les neuf ports, comme l'étalon.** Sur
  qt6, fltk1, efl1, sdl3, lvgl, html et ncurses, l'`<input>` de la plupart des
  widgets n'était lu qu'à la création (`<levelbar>`, `<hscale>`, `<vscale>`,
  `<spinbutton>`) ou jamais (`<checkbox>`, `<switch>`, `<radiobutton>`,
  `<togglebutton>`, `<calendar>`, `<colorbutton>`, `<fontbutton>`,
  `<searchentry>`, `<statusbar>`, `<infobar>`, `<linkbutton>`, `<expander>`,
  `<notebook>`) : une jauge pilotée par un `<timer>` restait figée pendant que les
  `<text>` voisins suivaient (constaté sur l'exemple Modbus). Mesuré le
  2026-10-13 : 0 ou 1 appel de la commande au lieu de 3. La lecture vit
  désormais dans `refresh`, appelé par le cœur juste après la création puis à
  chaque `refresh:` ; les règles de l'étalon gtk3sermo, mesurées, sont suivies :
  première ligne de la sortie ; au premier passage, un `<default>` l'emporte sur
  l'`<input>` (calendar, colorbutton, fontbutton, searchentry et **toute
  `<entry>`**), `<label>` pour statusbar, `expanded=` pour expander ; les widgets
  à bascule posent leur état sans jouer d'action au premier passage, puis
  basculent comme un clic (actions comprises, le frère radio décoché d'abord) ;
  un bouton radio ne se décoche pas par son `<input>`. Bancs : cas de
  comportement 73 à 78, verts sur les neuf ports. Écarts restants : noms de
  couleur (« blue ») non lus hors gtk ; « 2021-02-31 » rendu 2021-02-28 par qt6 ;
  plusieurs `<input>` sur un widget : seul le premier est lu hors gtk.
- **qt6sermo ne tombe plus à la sortie quand un `<menuitem>` simple porte une
  `<variable>`** (erreur de segmentation à chaque `exit`) ; sdl3, lvgl, html et
  ncurses exportaient `false` pour ce menuitem, l'étalon rend une valeur vide.
- **La valeur d'une `<progressbar>` arrive dans l'image et dans la page.**
  Trouvé par la galerie du site (« Progression (doit afficher 65 %) » : barre
  vide). htmlsermo écrivait la page avant que la barre ait lu sa commande : elle
  la réécrit quand les barres ont fini. Avec `--render-png`, gtk3sermo, gtk4sermo,
  qt6sermo et efl1sermo capturaient avant la première ligne ; ils l'attendent,
  une seconde au plus (`sermo_progress_en_attente()` dans le cœur, et la même
  règle dans les barres de gtk3 et gtk4). gtk4sermo n'écrivait même aucune image
  dès qu'une barre était là.
- **htmlsermo : les nombres de la page s'écrivent avec un point.** Sous une
  langue à virgule (fr_FR), `value="0,65"`, `step="0,5"` : les navigateurs les
  refusaient (barre vide, curseur au début).
- Deux bancs : `garde_html_valeurs_page.sh` (barre et curseur dans la page,
  sous fr_FR) et `garde_render_barre.sh` (la barre à 65 % ne ressemble pas à la
  barre à 0 %, sur les sept ports graphiques) ; chacun rouge sur les binaires de
  la 2.8.2.
- **ncursessermo : `<edit>` est une zone de plusieurs lignes.** Il tenait sur
  une ligne (« [texte] ») et un texte de plusieurs lignes n'en montrait que le
  début. C'est un cadre d'au moins trois lignes, dix au plus, qui prend toute sa
  place quand sa colonne l'étire, comme la zone blanche de l'étalon. La saisie
  reste une ligne tapée au bas de l'écran.
- **Slackware 15.0 : gtk3 et lvgl se construisent.** Sans gtk-layer-shell (absent
  de Slackware 15.0), le SlackBuild construit gtk3 sans l'ancrage Wayland et le
  dit ; lvgl prend `linux-dmabuf` dans `unstable/` quand wayland-protocols est
  ancien, et lie `librt` quand `shm_open` n'est pas dans la libc (glibc 2.33).
  Les pages de manuel ne sont plus en double dans les paquets (`/usr/man` et
  `/usr/share/man`). Construits, installés et lancés en conteneur.

- **Widgets à l'envers avec clang.** `push(_sum(pop(), pop()))` laissait au
  compilateur l'ordre des deux `pop()`, que le C ne fixe pas. Construit par
  clang (Termux, BSD, macOS…), chaque conteneur rangeait ses enfants à
  l'envers : focus initial sur le dernier widget, notebook ouvert sur le dernier
  onglet, `<list>` jamais choisie. L'ancien contournement `#ifdef __arm__` est
  retiré.
- **GTK 4 : une propriété en lecture seule** n'était jamais refusée
  (`!flags & G_PARAM_WRITABLE` vaut toujours 0) ; elle l'est, comme en GTK 3.
- **efl1 et lvgl sans écran joignable** : abort (efl1), erreur de segmentation
  (lvgl). Désormais « cannot open display » et code 1, comme GTK. lvgl
  n'ouvre plus l'écran qu'une fois : sa connexion est remise au pilote X11 de
  LVGL (le premier garde ouvrait, refermait, puis LVGL rouvrait sans test —
  plantage par moments sous les bancs).
- **lvgl sous Android** : `shm_open`/`shm_unlink`, absents de bionic, sont
  fournis par `memfd_create` au pilote Wayland de LVGL, sans toucher à son code.
- **fltk1** : FLTK 1.4 exigé dès la configuration (avec un FLTK 1.3, l'échec
  n'arrivait qu'à la compilation) ; `<terminal>` reconnu avec un FLTK installé
  à part ; un `-include` venu de `fltk-config` ne casse plus la compilation.
- **Nombres décimaux sous FreeBSD et OpenBSD** : `strtod_l` n'était pas déclaré
  (FreeBSD) ou n'existe pas (OpenBSD) ; chaque nombre décimal d'un XML aurait
  été faux.
- **Construction sans aucun avertissement**, avec gcc comme avec clang, pour le
  cœur, les neuf ports et sermoia-mcp. `ci/construire.sh` compte les
  avertissements quelle que soit la langue (ceux de bison, en français,
  passaient pour zéro). lvgl exige `wayland-protocols` dès la configuration.
- **Bancs** : `test_safe_exec` ne suppose plus `/tmp` ni `fopencookie` ; l'écran
  virtuel injoignable de GTK 4 et de SDL 3 est reconnu, et l'essai refait.
  Sa cause est trouvée : Xvfb, lancé sans `-noreset`, se réinitialisait au
  départ de son dernier client et refusait les connexions pendant ce temps ;
  les bancs le lancent désormais avec `-noreset`.

### Mesuré

- Debian (gcc), `ci/bancs.sh` (14/10) : 208 bancs ; sur la ligne réunie, 207
  verts, puis 208 sur 208 en 3.0.0. Le rouge du premier passage revient par
  moments : lvglsermo s'arrête sur une erreur de segmentation quand l'écran X ne
  s'ouvre pas (LVGL n'en teste pas l'ouverture) ; défaut antérieur à cette
  version, en correction.
- ASan et UBSan (15/10) : les neuf ports construits sous les deux, banc de
  comportement joué erreurs fatales : **aucune erreur**, parité sur les neuf
  (l'erreur UBSan de lvgl, débordement d'entier dans une grille, vue le 14/10,
  est corrigée). Fuites, mesurées sur ncurses et html : environ 31 octets par
  rafraîchissement d'un widget (export des variables), en correction.
- Poids (binaire sans symboles, comme dans le paquet) : de 343 Kio (efl1) à
  1 167 Kio (sdl3) et 2 399 Kio (lvgl) ; un plafond par port, vérifié par banc.
- Android 15 arm64 (Termux, clang 21) : neuf cibles sur dix construites ; banc
  de comportement 61/61 pour gtk3, gtk4, qt6, sdl3, lvgl, ncurses, html et
  fltk1, sous Xvfb.
- FreeBSD 15.1 et OpenBSD 7.9, en machine virtuelle : ncurses 61/61 ; scripts
  métier et boîtes à outils, 187 dialogues identiques à gtk3sermo.
- Windows : banc de comportement 61/61 sous Wine 10. Sur un vrai Windows 11 :
  affichage, accents et sortie vers un fichier. Sur un vrai Windows 10 : les
  commandes (`cmd.exe`, et busybox-w32 par `SERMO_SHELL`), les accents et
  l'ouverture d'un lien `https` ; un `calc.exe` est refusé.

## [2.8.2] — 2026-10-11

Version CORRECTIF. Soixante scripts métier et quatre boîtes à outils, devenus le
test de réussite des ports, ont trouvé des écarts entre les ports et l'étalon
gtk3sermo : ils sont corrigés. Les deux serveurs MCP deviennent des paquets.

### Sécurité

- **sermoia-mcp : `sermo_render` exécutait les commandes du XML.** Un `<input>`
  s'exécutait pendant le rendu : demander un aperçu suffisait à lancer une
  commande. Le rendu pose désormais `SERMO_ALLOWED_CMDS` sur une commande qui
  n'existe pas, ce qui interdit tout (repli `sh -c` compris) ; le banc le vérifie
  par un fichier témoin. Seul `sermo_run` exécute, et le dit.

### Mesuré

- `ci/bancs.sh` : 177 bancs, 174 verts au premier passage, les trois rouges
  expliqués et réglés ; `examples/metiers/verifie.sh` : 104 scripts, 187
  dialogues, neuf ports, 0 écart. Détail : [BILAN_SANTE.md](BILAN_SANTE.md).

### Ajouté

- **Soixante scripts métier** (`examples/metiers/`) : cinq par métier, pour douze
  métiers (administration système, développement, support, intégration,
  bornes, atelier, PME et associations, enseignement, multimédia, sécurité,
  serveur sans écran, web local). Prêts à lancer, sans risque : par défaut,
  la commande est affichée au lieu d'être lancée (`SERMO_A_BLANC=0` pour agir).
  Ils sont aussi le **test de réussite des ports** : `examples/metiers/verifie.sh`
  joue chaque dialogue sur les neuf ports et compare les valeurs à gtk3sermo.
  Domaine public (CC0-1.0).
- **Quatre boîtes à outils** (`examples/boites-a-outils/`) : système (écran, son,
  Wi-Fi, heure, clavier…), serveur (nginx, certificats, SSH, fail2ban, rotation
  des journaux, partages…), administrateur (groupes, droits, paquets, fstab,
  formatage, sudo…) et utilisateur (recherche, archives, mot de passe, rappel,
  impression…). Chacune : un lanceur et dix outils. Mêmes règles que les scripts
  métier (à blanc par défaut, confirmation avant une action destructive, ni
  `sudo` ni `pkexec`, saisies vérifiées) ; relues pour la sécurité ; jouées par le
  même banc sur les neuf ports. Domaine public (CC0-1.0).
- **Sommes de contrôle signées** : `SHA256SUMS.asc`, par la clé de haplo-dialog
  (`devel@haplo-dialog.fr`, empreinte `66C7 F4AD 7A58 A037 967F 8339 3799 9F99
  7570 F1ED`, dans le README) ; la clé publique est sur le site.
- **Paquets `sermoia-mcp` et `sermoman-mcp`** : les deux serveurs MCP
  s'installent (`/usr/bin/sermoia-mcp`, `/usr/bin/sermoman-mcp`). sermoia trouve
  son catalogue installé, scripts métier et boîtes à outils compris ; sermoman annonce sa version
  une fois installé. Scripts métier et boîtes à outils sont livrés dans `sermo-doc`.
- **sermoman-mcp : `sermo_scripts`**, l'inventaire des 104 scripts (besoin,
  commande enrobée, port conseillé, chemin), engendré à partir de leurs en-têtes
  et compris dans la recherche ; le banc « vérité » échoue s'il n'est plus à jour.
  **sermoia-mcp** : le catalogue compte 16 sujets (12 métiers, 4 boîtes) et
  187 dialogues, et son banc échoue s'il n'est plus à jour.

### Amélioré

- **sermoia-mcp**, fonctionnement :
  - délais sur chaque outil, qui tuent tout le groupe de processus (`xvfb-run`
    compris) ; `sermo_run` prend un argument `timeout` ;
  - `sermo_render` montrait du texte au lieu de l'image d'un petit dialogue (les
    PNG de moins de ~800 octets étaient jetés) : l'image est jugée sur son
    en-tête ;
  - `sermo_run` sans affichage signale l'erreur au lieu de « aucune valeur » ;
  - `sermo_check` rend « OK » ou « ERREUR » avec le message de l'analyseur, sans
    le bruit des bibliothèques graphiques ;
  - `sermo_examples` cherche par mots (« formulaire de contact ») dans les noms et
    le contenu, classe par pertinence puis par vote, et donne la carte du
    catalogue sans argument ;
  - `sermo_vote` refuse un sujet hors catalogue ;
  - protocole : `ping`, codes d'erreur JSON-RPC justes, versions 2025-06-18 et
    2025-03-26, champ `instructions`, outils annotés (lecture seule, destructif) ;
  - fichiers temporaires dans un dossier privé.
- **sermoia-mcp**, documentation : README réécrit (chaque outil avec ses
  arguments, ses réponses et ses erreurs ; boucle conseillée ; sécurité ; délais ;
  déclaration dans Claude Code) et version anglaise `README.en.md`. Banc étendu à
  cinq contrôles (rendu en image, témoin de commande, délais) ; quatre mutations
  du code le font chacune échouer.

### Corrigé

- **ncursessermo : les variables de sortie restaient effacées.** Lancé sur un
  terminal sans capture, il écrivait `NOM="…"` et `EXIT="…"` pendant que
  l'écran alterné était encore ouvert : elles disparaissaient avec lui. Le
  contrat gagne un crochet facultatif, `sermo_be_before_export()`, appelé avant
  l'export ; le port ncurses y rend l'écran. Les autres ports n'ont rien à
  fournir.
- **`--do` reçoit `EXIT`.** Le manuel le montre (`[ "$EXIT" = "valide" ]`), mais
  seules les variables des widgets étaient exportées : `EXIT` arrivait vide, et
  un script ne pouvait pas savoir quel bouton avait été cliqué. Il est exporté à
  chaque sortie (bouton, fermeture, abandon), dans le cœur et dans les ports qui
  écrivent `EXIT` eux-mêmes. Trouvé par le premier script métier.
- **efl1 : la valeur d'un champ sortait en balisage.** `<entry>`, `<password>` et
  `<searchentry>` rendaient « &laquo; » pour « « », « &amp; » pour « & » ; un `<`
  dans une valeur par défaut était lu comme une balise. Texte brut à l'écriture
  et à la lecture, comme `<edit>`.
- **Entités XML décodées** dans le texte et les attributs : `&lt;` `&gt;` `&amp;`
  `&quot;` `&apos;`, `&#NN;` et `&#xHH;`. `<default>a &amp; b</default>` rendait
  « a &amp; b » ; il rend « a & b », comme tout lecteur XML. Une entité inconnue
  reste telle quelle ; une chaîne entre guillemets n'est pas touchée. Un script
  qui échappe ses valeurs (`&` → `&amp;`) obtient enfin la valeur d'origine.
- **Une valeur sur plusieurs lignes garde toutes ses lignes** (`<default>`,
  `<label>`…) : seule la dernière ligne était gardée.
- **Première ligne choisie, comme l'étalon, sur les neuf ports.** `<list>`,
  `<tree>` et `<table>` ne choisissent leur 1re ligne que s'ils sont le premier
  widget à prendre le focus dans leur fenêtre (visible et actif) ; sinon rien
  n'est choisi. `<default>` choisit la ligne voulue partout, gtk3 et gtk4
  compris (gtk3 l'ignorait sur `<list>`).
- **Groupes de boutons radio, comme l'étalon, sur les neuf ports.** Le premier
  bouton d'un groupe est coché quand aucun n'a `<default>` (gtk4, qt6, fltk1,
  sdl3, lvgl, ncurses et html n'en cochaient aucun) ; efl1 mettait tous les
  boutons de la fenêtre dans un seul groupe. Un nouveau conteneur ouvre un
  nouveau groupe.
- **Boîtes rangées comme l'étalon, sur les neuf ports.** `homogeneous="true"`
  donne des cases égales sur toute la longueur, un enfant qui ne remplit pas sa
  case y étant centré ; `space-expand` / `space-fill` posés sur une `<vbox>` ou
  une `<hbox>` valent pour ses enfants, avec la règle exacte de gtk3 (report
  d'un enfant aux suivants, défauts par type) ; une `<hbox>` cale à droite ce
  qui ne s'étire pas. Avant, la plupart des ports ignoraient ces réglages :
  colonnes serrées d'un côté, boutons OK/Annuler mal placés, cadres non étirés.
- **Bouton à icône : l'icône et le libellé forment un groupe centré** dans le
  bouton (gtk3 le calait à droite, gtk4 à gauche) ; `image-position` est suivi
  partout.
- **Minuteurs** : ncurses tirait chaque `<timer>` à chaque image (et non à son
  intervalle) ; sans affichage, ncurses et html les tiraient dans l'ordre du
  document au lieu du plus court d'abord. `milliseconds="true"` est lu comme un
  booléen sur les quatre ports neutres.
- **fltk1 : `<spinbutton digits>`** partageait un même tampon de format entre
  tous les champs : le dernier créé imposait ses décimales aux autres.
- **htmlsermo, mode `serve`** : `--do` reçoit les valeurs envoyées par le
  navigateur (il recevait les valeurs par défaut) ; `EXIT` vaut la sortie du
  bouton (`exit:X` → « X »), plus son libellé ; un bouton dont les actions ne
  ferment pas le dialogue n'envoie plus le formulaire.
- **gtk3 : `<table>` n'est plus triée d'office.** Ses lignes étaient rangées
  sur la 1re colonne dès l'ouverture, même sans `auto-sort` : l'ordre du
  document était perdu, et la 1re ligne choisie différait des autres ports.
  Comme gtkdialog, le tri n'a lieu qu'en `auto-sort` ou au clic sur un en-tête.
- **`<text>` rend le texte affiché, sur les neuf ports**, comme gtkdialog : son
  libellé (« text » s'il n'en a pas), puis ce que `<input>` a lu. Les ports
  neutres rendaient une valeur vide, et qt6, efl1, sdl3, lvgl, ncurses et html
  montraient un `<default>`, que `<text>` n'a pas.
- **`<tree exported-column="N">` sur les neuf ports.** Seuls gtk3 et gtk4
  rendaient la colonne demandée ; les sept autres rendaient toujours la 1re.
  Trouvé par la boîte à outils « utilisateur » (le dossier d'un fichier trouvé).
- **fltk1 : un `<item>` contenant « / » devenait un sous-menu**
  (`<comboboxtext>`, `<combobox>`) : « Europe/Paris » rendait « Paris ». Les
  éléments sont ajoutés tels quels, comme le faisaient déjà ceux d'`<input>`.
  Trouvé par la boîte à outils « système » (fuseau horaire).
- **htmlsermo : la page a la forme de la fenêtre.** La fenêtre prend sa largeur
  (`default-width`, `width-request`) au lieu de 640 px fixes ; une boîte
  horizontale ne passe plus à la ligne et range ses enfants par la fin, comme
  gtkdialog ; ce qui s'étire (`space-expand`, et par défaut `<entry>`, `<edit>`,
  `<frame>`) prend la place libre ; les onglets se placent selon `tab-pos`
  (gauche, droite, bas) ; une image prend la taille demandée (`icon-size`,
  `<width>`/`<height>`) en gardant son ratio ; un texte garde ses sauts de ligne
  et se centre comme dans GTK ; une icône introuvable laisse une place vide,
  comme gtk3. Signalé sur la capture « Un outil système complet » du site.
- **Icônes de thème : recherche comme GTK, sur les ports neutres.** Le thème de la
  personne, puis Adwaita, puis hicolor ; pour chaque nom, la variante
  `-symbolic`, puis le nom générique (`network-wired` → `network`). Sans thème
  réglé (SSH, session vide), la plupart des icônes manquaient : Adwaita n'a plus
  que la variante symbolique de beaucoup d'entre elles. htmlsermo teint une icône
  symbolique à la couleur du texte, comme GTK.
- **Icônes : ports qui pouvaient les montrer et ne le faisaient pas** (relevé sur
  la galerie du site) : gtk4 montrait une image cassée dans un bouton (il
  demandait d'abord au thème s'il avait l'icône, et la réponse était toujours
  non) ; qt6 ne cherchait l'icône d'un `<image icon-name>` que par Qt (une sur
  cinq trouvée) et passe désormais par la recherche du cœur, comme ses boutons ;
  efl1 recolore en clair les icônes symboliques sur son thème sombre, où elles
  étaient presque invisibles ; lvgl dessine les icônes SVG (ThorVG, embarqué
  dans LVGL — le port contient désormais du C++) et celles des boutons, et teint
  une icône symbolique à la couleur du texte. Le cœur gagne
  `sermo_icon_symbolique_teinte()`.
- **lvgl : onglets et éléments étirés.** Une barre d'onglets sur le côté prend la
  largeur du plus long libellé (36 px coupaient « Systeme » en « ystem ») et ses
  onglets restent à leur hauteur, en haut ; `tab-pos` droite et bas sont lus. Un
  élément en `space-expand` garde au moins sa taille naturelle : dans une boîte
  taillée sur son contenu, LVGL l'écrasait à 0 px (les boutons « Actions
  rapides » et le cadre « dmesg » de system-tools disparaissaient). Comme
  gtkdialog, une rangée cale à droite ce qui ne s'étire pas, `<entry>`,
  `<edit>` et `<frame>` s'étirent par défaut, une colonne qui s'étire dans une
  rangée donne sa largeur à ses enfants, et les cadres d'une page d'onglet en
  remplissent la hauteur ; une barre, un curseur ou un champ gardent leur
  hauteur propre.
- **sermoia-mcp : `sermo_examples` classe chaque exemple** (nom du sujet, nom du
  fichier, contenu), et non plus le sujet entier : dans une boîte à outils,
  « fail2ban » montrait d'abord le site nginx et les certificats. Le banc le
  vérifie.
- **fltk1 : une rangée de colonnes (icône et libellé) débordait** sous le
  cadre suivant : sa hauteur était lue après que la rangée avait remis ses
  enfants à sa propre hauteur. Vu sur la galerie du site (« Boutons et
  icônes »).
- **gtk3, gtk4 : un libellé qui n'est pas du balisage Pango valide** s'affiche en
  texte brut, sans avertissement.

## [2.8.1] — 2026-10-10

Version CORRECTIF. Une revue des captures du site, port par port contre l'étalon
gtk3sermo, a trouvé des widgets mal ou pas dessinés que les bancs ne voyaient
pas : ils lisent les valeurs, pas l'image.

### Sécurité

- **lvgl : `<searchentry>` écrivait au mauvais endroit.** Le texte saisi allait
  dans `state.entry.buf`, qui partage la même mémoire que `state.list.items`
  (un pointeur) : il l'écrasait. Il va désormais dans `state.list.filter`,
  comme sur les autres ports.

### Corrigé

- **`<tree>` en colonnes, sous ses en-têtes, sur tous les ports neutres**
  (qt6, fltk1, efl1, sdl3, lvgl, ncurses, html). La ligne brute « a|b|c »
  s'affichait ; fltk1 lisait même le « / » d'un chemin comme un niveau
  d'arborescence. La variable exportée reste la 1re colonne, comme l'étalon.
- **`<statusbar>`** : `<default>` l'emporte sur `<label>`, comme l'étalon. La
  barre restait vide sur les sept ports neutres ; sous qt6, le texte s'écrivait
  ensuite deux fois l'un sur l'autre.
- **`<text>`** montre ce que `<input>` a lu (lvgl, html, sdl3, ncurses), sans
  le saut de ligne final (fltk1 affichait « ^J ») ; la variable garde le texte
  entier.
- **`<expander label="…">`** : l'attribut est lu par les sept ports neutres ;
  sdl3 respecte l'état ouvert ; ncurses dessine le titre, qu'Entrée ouvre et
  ferme.
- **`<levelbar>`** : `range-min` / `range-max` lus (lvgl, html, ncurses, sdl3).
- **`--render-png` sort en code 0** sur fltk1, qt6 et efl1. L'image était
  écrite, mais l'analyseur repartait ensuite et finissait sur « syntax error
  near `<window>` », code 1.
- **lvgl**, dessinés ou redessinés : `<edit>` (invisible), `<calendar>`,
  `<pixmap>` et `<image>` (PNG), `<togglebutton>` (bouton enfoncé, non plus une
  case), `<linkbutton>` (lien souligné), `<menubutton>` (liste déroulante),
  `<stack>` et `<wizard>` (une page à la fois, boutons de l'assistant),
  `<grid>` (rangées), `<overlay>` (couches superposées), `<vscale>` (verticale),
  `<infobar>` (teinte selon `message-type`), `<aspectframe label>`, séparateur
  vertical dans une rangée, bouton radio rond et exclusif, une seule ligne
  choisie dans `<list>`. `width-request` d'une boîte est un minimum, et une
  taille de fenêtre demandée ne descend plus sous le contenu : le formulaire
  480×420 sortait coupé sous ses boutons.
- **html** : `<vscale>` verticale, teinte de `<infobar>`, `<aspectframe label>`.

### Mesuré

- `ci/bancs.sh` : 176 bancs, 175 verts au premier passage ; le rouge (un garde
  qui n'a pas trouvé sa fenêtre à temps, défaut du banc qui touche aussi la
  2.8.0) est vert rejoué seul. Comportement 61/61 à parité sur les neuf ports.
  Détail : [BILAN_SANTE.md](BILAN_SANTE.md).

## [2.8.0] — 2026-10-10

Version MINEURE. Deux ports de plus — neuf en tout —, un second serveur MCP, des
recettes de paquets pour six autres systèmes, et l'histoire de gtkdialog.

### Ajouté

- **`htmlsermo`, le port HTML.** Il écrit le dialogue dans une page HTML autonome
  (CSS embarqué, aucun fichier externe ; sans JavaScript, sauf le mode
  `interactive` qui compose le résultat dans la page) au lieu d'ouvrir une
  fenêtre : `SERMO_HTML_OUT` choisit le fichier (défaut `sermo-output.html`).
  `SERMO_HTML_MODE=serve` sert la page sur la boucle locale et renvoie les valeurs
  saisies, comme une vraie fenêtre de dialogue. Aucune bibliothèque graphique :
  il s'installe sur une machine sans affichage. Paquet `sermo-backend-html` ;
  alternative `sermo` à la priorité 1, il ne la prend que seul installé.
- **`lvglsermo`, le port LVGL.** LVGL v9.6.0, embarqué (absent de Debian), MIT.
  Wayland ou X11 ; framebuffer et entrées evdev sur demande seulement
  (`SERMO_LVGL_FBDEV`, `SERMO_LVGL_EVDEV`). Paquet `sermo-backend-lvgl` ;
  priorité 8.
- **`sermoia-mcp`**, second serveur MCP, à côté de `sermoman-mcp` qui sert le
  manuel : il fait écrire, vérifier et voir un dialogue (`sermo_schema`,
  `sermo_check`, `sermo_run`, `sermo_render`, `sermo_examples`, `sermo_vote`).
  Son schéma est vérifié contre les balises de l'analyseur ; il n'est pas
  empaqueté. Banc : `sermoia-mcp/tests/verifie.sh`.
- **Recettes hors Debian** (`packaging/autres-os/`) : Arch, RPM, Gentoo,
  Slackware, Alpine et NixOS, sur une seule suite de construction
  (`construire-os.sh`).
- **`HISTOIRE.md`** : l'histoire de gtkdialog, de László Pere à aujourd'hui,
  sources à l'appui.

### Corrigé

- **Attributions** : l'ancrage Wayland de `gtk3sermo` a été écrit dans gtkdialog
  chez woof-CE (Puppy Linux), pas chez BunsenLabs ; Thunor a maintenu gtkdialog
  de 2011 à 2013 ; la 0.8.3 date de janvier 2013.
- **SECURITY.md** disait `safe_exec.c` en deux copies : il n'y en a qu'une.

### Mesuré

- `htmlsermo` et `lvglsermo` : banc de comportement 61/61, banc XML 55/55.
  Les gardes qui cliquent ou mesurent une fenêtre ne s'appliquent pas à html.

## [2.7.7] — 2026-10-04

Version CORRECTIF. Une lecture hors tampon dans la barre de progression, et trois
correctifs que le cœur GTK4 n'avait pas encore.

### Sécurité

- **Barre de progression (gtk3, gtk4) : lecture hors tampon.** Le thread qui lit
  l'`<input>` d'une `<progressbar>` retirait le saut de ligne final sans vérifier
  que la ligne n'était pas vide. Une ligne commençant par un octet nul faisait
  lire un octet avant le tampon, et l'écrire si cet octet valait un saut de
  ligne. Ce contenu vient d'une commande, donc de données que l'auteur du script
  ne maîtrise pas toujours. Mesuré sous AddressSanitizer sur les deux ports
  (`stack-buffer-overflow`, `READ of size 1`) ; une garde ferme le défaut.

### Corrigé

- **GTK4 : deux fenêtres ouvertes en même temps avec la même variable.** La
  seconde reprenait la variable de la première et l'écrasait en silence : à la
  sortie, la variable portait la valeur de la mauvaise fenêtre. Elle est
  désormais rangée sous `NOM__W<id>`, avec un avertissement — ce que gtk3 faisait
  déjà.
- **GTK4 : la valeur `<default>` d'un widget n'était pas visible du premier
  `<input>` d'un voisin.** Une commande d'`<input>` qui lisait `$A` trouvait une
  variable vide là où gtk3 trouvait la valeur par défaut de `A`.
- **GTK4 : `g_setenv()` remplace `putenv()`** à l'export d'une variable (fuite
  mémoire, et entrée d'environnement pointant sur une chaîne du tas).

Ces trois correctifs existaient dans `libsermocore/src` ; ils manquaient dans la
copie `libsermocore/src-gtk4`.

### Tests

- `tests/garde_progressbar_ligne_vide.sh` : banc statique avec témoin (sur un
  binaire ordinaire, la lecture d'un octet de pile ne se voit pas).
- `tests/garde_fenetres_homonymes.sh` (gtk3, gtk4) et cas de comportement
  `54-defaut-vu-par-input`, vert sur les sept ports. Les trois bancs sont rouges
  sur l'ancien code.

## [2.7.6] — 2026-10-03

Version CORRECTIF de sécurité. Contournement de la liste blanche
`SERMO_ALLOWED_CMDS` par l'environnement.

### Sécurité

- **Une variable de widget nommée `LD_PRELOAD` franchissait la liste blanche.**
  Un script pouvait nommer une variable `LD_PRELOAD` (ou `LD_LIBRARY_PATH`,
  `LD_AUDIT`…) ; sa valeur était exportée, puis héritée par la commande
  autorisée, qui chargeait alors du code arbitraire. Quand la liste blanche est
  active, toute variable `LD_*` est désormais retirée de l'environnement de la
  commande et `PATH` est figé à `/usr/bin:/bin`. Sans liste blanche, rien ne
  change.

### Interne

- **Source unique, première étape.** L'énumération `WIDGET_*` vit dans un seul
  en-tête (`libsermocore/include/widget_types.h`) au lieu d'être recopiée dans
  chaque port, et cinq fichiers du cœur (`safe_exec`, `stack`, `attributes`,
  `stringman`, `actions`) n'ont plus de copie GTK4 : la variante GTK4 les
  compile depuis `libsermocore/src`. Aucun changement de comportement attendu.

## [2.7.5] — 2026-10-01

Version CORRECTIF de sécurité. Débordement de tas dans `linecutter()`, hérité de
gtkdialog.

### Sécurité

- **`linecutter()` débordait au-delà de 127 séparateurs (CWE-787).** Cette
  fonction découpe les valeurs séparées par `|` : colonnes de `<table>` et
  `<tree>`, `<colorbutton>`, entre autres. Elle réservait 128 cases et ne
  vérifiait jamais cette limite ; une valeur de 127 séparateurs ou plus écrivait
  hors du tableau. Ce contenu peut venir d'une commande ou d'un fichier, donc de
  données que l'auteur du script ne maîtrise pas toujours — c'est ce qui en fait
  un risque de sécurité, pas seulement un défaut. Le tableau s'agrandit
  désormais au besoin. Corrigé dans les **deux** copies du cœur
  (`libsermocore/src` et `libsermocore/src-gtk4`).

### Tests

- Test unitaire de non-régression (`linecutter` sur 200 champs), vérifié **rouge
  sur l'ancien code** sous AddressSanitizer puis vert sur le correctif.
- `run_unit_tests.sh` éprouve désormais `stringman` sur les deux copies du cœur,
  comme il le fait déjà pour `safe_exec`.

## [2.7.4] — 2026-09-30

Version CORRECTIF. Un `<calendar>` de gtk4 pouvait poser le mauvais mois, selon
le jour où le dialogue s'ouvrait.

### Corrigé

- **gtk4 — un `<calendar>` posait le mauvais mois les jours 29 à 31.** Un
  `<default>` 2000-02-29 rendait 2000-09-29 le 30 septembre. Le calendrier part
  de la date du jour, puis reçoit l'année, le mois et le jour, un par un : parti
  du 30 septembre, il passait par le 30 février 2000, que GTK refuse sans rien
  dire, et le mois restait septembre. Selon le jour courant et la date demandée,
  les fins de mois et le 29 février étaient touchés ; la remise à la date du jour
  aussi. Le jour 1, qui existe dans tous les mois, est désormais posé d'abord.
  Les six autres ports étaient justes. Vu le 2026-09-30 par la CI de GitLab : le
  banc de comportement était vert la veille, le 29.

### Ajouté

- **Une garde du calendrier** (`tests/garde_calendrier_date_du_jour.sh`), jouée
  sur les sept ports : elle fixe la date du jour du binaire (`faketime`) au
  31 janvier, au 30 septembre et, en témoin, au 15 juin. Sur la 2.7.3, gtk4 y est
  rouge les deux jours pièges.
- **CI : trois paquets qui manquaient** à `ci/dependances.txt` : `imagemagick`
  (la garde de taille de fenêtre lit la capture avec `identify`),
  `libevas1-engines-x` (seulement « recommandé » : sans lui, EFL ne crée aucune
  fenêtre) et `faketime`. Le poste de travail les avait ; la CI, jamais jouée
  avant la publication, était rouge sur 13 bancs.

## [2.7.3] — 2026-09-24

Version CORRECTIF. Ce que lit un `<input>` n'avait pas de limite : une commande
sans fin (`yes`) ou un fichier sans fin (`/dev/zero`) faisait grossir le
dialogue jusqu'à manquer de mémoire. En posant la limite, trois défauts voisins
sont apparus. Tous ont été mesurés sur les paquets 2.7.2.

### Ajouté

- **Une limite de taille pour chaque `<input>` : 16 Mio.** Commande ou fichier,
  la lecture s'arrête comme sur une fin de fichier, et **un** avertissement part
  sur la sortie d'erreur — jamais sur la sortie, qu'un `eval` lit. La variable
  d'environnement `SERMO_INPUT_MAX` change la limite, en octets ; `0` la
  retire ; une valeur illisible est signalée, et la limite par défaut
  s'applique. Posée dans le cœur (`libsermocore/src/sermo_input.c`), elle vaut
  pour les sept ports. Mesuré le 2026-09-17 sur la 2.7.2 : branché sur `yes`,
  gtk3sermo passait 700 Mo en 7 secondes, et ncurses finissait sur une erreur
  de segmentation.
- **La barre de progression n'est pas plafonnée.** Elle ne garde qu'une ligne à
  la fois, et doit suivre une longue commande jusqu'au bout.

### Corrigé

- **gtk3, gtk4 — la barre de progression grossissait sans fin.** Chaque ligne
  lue partait vers la boucle principale par son propre `g_idle_add()`. Une
  commande rapide (`yes 50`) remplissait cette file plus vite qu'elle ne se
  vidait : 1 086 Mo de plus en 3 secondes (mesuré le 2026-09-24). Une seule
  mise à jour attend désormais. Les passages à 100 restent comptés : les
  actions tournent autant de fois qu'avant.
- **gtk3, gtk4 — une barre dont la commande est refusée faisait tomber le
  dialogue.** Quand `SERMO_ALLOWED_CMDS` refusait sa commande, le fil de
  lecture partait quand même, sur un flux nul : erreur de segmentation (mesuré
  le 2026-09-24). La barre reste vide, le dialogue vit.
- **gtk3, gtk4 — `<edit>` lisait un fichier d'un seul tenant.** Il allouait la
  taille annoncée par `stat()` : un fichier de 8 Go faisait tomber le
  programme (« failed to allocate », mesuré le 2026-09-24). Le tampon n'était
  jamais libéré, et une lecture partielle affichait des octets jamais écrits.
  Il lit maintenant comme sa commande, ligne à ligne, sous la limite.
- **fltk1, efl1 — `<input file>` passait par `g_file_get_contents()`**, qui
  lisait `/dev/zero` sans fin. Il est lu comme dans les autres ports.

### Tests

- `tests/garde_input_sans_fin.sh`, joué sur les sept ports par `ci/bancs.sh` :
  `yes` et `/dev/zero` s'arrêtent à la limite pile et le disent sur la sortie
  d'erreur ; un témoin sans limite lit tout ; la barre sur `yes 50` garde sa
  mémoire ; une barre refusée laisse vivre le dialogue. Lancé sur les binaires
  2.7.2, il voit l'absence de limite et les deux défauts de la barre.
- `tests/garde_lecture_input.sh` : aucune ouverture de fichier en lecture
  n'échappe à la limite, hors d'une liste nommée de lectures qui ne sont pas des
  `<input>` (le script XML lui-même, le thème d'icônes…). Sur l'arbre 2.7.2, il
  refuse 72 lectures, dont l'`open()` du `<edit>` de gtk3 et gtk4.
- `tests/unit/test_sermo_input.c` : la limite pile, un octet de trop, `0`, les
  valeurs illisibles, la reprise sans limite. Sept mutations du code, sept
  échecs vus. `test_safe_exec.c` vérifie en plus que chaque copie de
  `safe_exec.c` plafonne `safe_popen()`.
- `sermoman-mcp/tests/verifie-verite.sh` relie la limite documentée (16 Mio)
  au code.

### Documentation

- `SECURITY.md` : la section « Taille de ce que lit un `<input>` ». L'ancienne
  limite connue « `<input>` n'a pas de plafond » devient : le plafond vaut pour
  chaque `<input>`, pas pour tout le dialogue.
- `SERMO_INPUT_MAX` dans les pages de manuel, les manuels et la documentation
  servie par `sermoman-mcp`.

## [2.7.2] — 2026-09-20

Version CORRECTIF. Ce que montre une fenêtre n'était vérifié par aucun banc :
tous lisent les **valeurs** exportées. Trois défauts de mise en page ont vécu
là, et la galerie du site a publié pendant des semaines une image vide.

S'y ajoutent des corrections de la documentation (le manuel, `SECURITY.md`),
l'icône des fenêtres, et des ports qui ne disaient pas leur nom.

### Corrigé

- **Chaque port dit son nom dans `--version`.** La ligne est imprimée par le
  cœur, compilé une fois : il ne connaissait que son propre nom, et les sept
  binaires répondaient « sermocore version 2.7.1 sermo/libsermocore ». Deux
  symboles **faibles**, remplis par `contract/sermo_port_id.c`, laissent chaque
  port se nommer — un backend qui ne les remplit pas se lie quand même. La
  position des mots ne bouge pas : la version reste le 3e, que des exemples
  livrés lisent par rang.
- **sdl3 — le rendu hors écran ne s'emballe plus.** Sa boucle de chauffe
  redimensionnait la fenêtre à chaque frame, douze fois, quand la boucle vivante
  ne le fait qu'une. Un dialogue demandant 560×420 sortait en 560×1530, vide sur
  les deux tiers.
- **sdl3 — un enfant extensible laisse la place à ses frères.** Dans un `hbox`,
  le premier prenait toute la largeur ; dans une `vbox`, toute la hauteur — le
  bandeau bas et la rangée de boutons étaient dessinés sous le bord de la
  fenêtre.
- **qt6 — le facteur d'étirement n'était noté nulle part.**
  `qt6_layout_register()` existait sans être appelée : la table restait vide,
  les boîtes concluaient qu'aucun enfant n'était extensible et posaient leur
  ressort de calage à droite. Sur `system-tools`, le contenu tenait dans 258 px
  au lieu de 771.
- **qt6 — `--render-png` montre la bonne fenêtre, à la bonne taille.**
  `adjustSize()` écrasait `default-width`/`default-height` (500×320 rendus en
  200×142), et la fenêtre choisie pouvait être une liste déroulante ouverte —
  image de 2×2 pixels, 4 essais sur 6. Rejoué six fois : 6/6 corrects.
- **`examples/system-tools` nommait « gtk3sermo » en dur** dans son pied de
  page, quel que soit le port qui l'affichait.
- **Le manuel se trompait sur `<progressbar>`** : il annonçait « entre 0.0 et
  1.0 » et son exemple écrivait `echo 0.75`, qui rend une barre vide sur tous
  les ports. L'échelle est 0 à 100.
- **`examples/c_embedded/example01.c` n'avait pas d'en-tête de licence**, et le
  banc SPDX ne voyait pas `examples/`.
- **`examples/system-tools/system-tools.sh` codait `gtk3sermo` en dur** à sa
  dernière ligne et ignorait son premier argument, contrairement aux cinq
  exemples de `showcase` : il ne démarrait pas là où un autre port était
  installé. Il prend maintenant le port en argument, ou le premier des sept
  qu'il trouve.
- ⛔ **Les fenêtres n'avaient pas d'icône.** `debian/rules` n'en installait
  aucune : seul qt6 en livrait une, en 32 px, par son propre `CMakeLists`. Les
  six ports graphiques livrent désormais le **logo HD** aux huit tailles du
  thème hicolor (16 à 256 px), engendré depuis `icon/haplo-dialog-hd.svg`.
  Trois fichiers portaient encore un nom mort — `fltk1dialog.png`,
  `efl1dialog.png`, `sdl3dialog.png` — et n'auraient donc rien nommé.
- **Le port ncurses s'annonçait comme le port SDL 3.** Dérivé de lui, il en
  avait gardé les noms : une fenêtre sans titre affichait `sdl3sermo` dans son
  filet, et ses avertissements portaient `[sdl3dialog]`. Mesuré dans un vrai
  pseudo-terminal. Un terminal ne pouvant pas porter d'icône, la marque y est
  maintenant écrite : le filet du haut affiche « HD » avant le titre.
- ⛔ **`--help` renvoyait les sept ports vers `info qt6sermo`.** La chaîne était
  figée dans le cœur ; elle nomme désormais le port qui tourne, celui dont la
  page info est installée.
- **Le manuel enseignait six syntaxes que l'analyseur refuse** — trouvées en
  passant ses 54 blocs XML au `--print-ir` du binaire livré : `<okbutton/>` et
  `<cancelbutton/>` (il faut `<button ok></button>`), `<width-request>` en
  sous-élément (c'est un attribut, ou `<width>`), le balisage Pango non échappé
  dans `<label>`, `<input file="chemin"></input>` (il faut
  `<input file>chemin</input>`), `<menu><label>` (le titre est l'attribut
  `label=`), et `<menuitemseparator/>` auto-fermante. Six squelettes ne tournaient
  pas non plus : un conteneur vide est refusé. **54 blocs sur 54 passent
  maintenant** ; la règle générale — toute balise s'écrit ouverte puis fermée — est
  écrite au §4.3.
- **Le manuel promettait les valeurs « quand l'utilisateur ferme la fenêtre ».**
  Fermée par le gestionnaire de fenêtres, la sortie complète est `EXIT="abort"`,
  sans aucune variable. Le manuel dit désormais ce qui se passe dans les deux cas.
- **`SECURITY.md` ne citait que `<linkbutton>` comme échappatoire aux deux
  garde-fous.** Il en manquait deux, mesurées sur le binaire du paquet :
  `<terminal>` ouvre un `/bin/sh` par VTE, hors de `SERMO_ALLOWED_CMDS` et de
  `SERMO_NO_SHELL_FALLBACK` ; et `--include` fait passer **toute** commande par
  `/bin/sh -c`, donc n'exécute plus rien dès qu'une liste est posée.
- Quatre `safe_exec.h` (fltk1, efl1, sdl3, ncurses) annonçaient encore
  « no /bin/sh -c, no shell injection » deux lignes après avoir décrit le repli.
- Le binaire `sdl3sermo` se nommait `sdl3dialog` dans ses messages
  d'avertissement et dans le titre par défaut de sa fenêtre.
- `sermoman-mcp/data/architecture.md` annonçait **9 paquets** quand le dépôt en
  produit 13 — il contredisait `heritage.md` et `guide.md`, servis par le même
  serveur. Même correction pour `sermo-core-dev`, annoncé dépendant de `libc6`
  alors que son `.deb` ne porte aucun champ `Depends`.

### Changé

- **`VERSION` à la racine devient la seule source du numéro.** Les huit projets
  CMake le lisent ; les `config.h` de ncurses et sdl3 sont engendrés au lieu
  d'être tenus à la main ; les pages de manuel et le manuel Texinfo sont
  substitués à la construction.
- **Règles `install()` pour les six backends qui n'en avaient pas** : binaire,
  page de manuel et icônes s'installent aussi depuis les sources.
- **Manuels utilisateur et développeur traduits en anglais**, et les liens des
  documents anglais qui menaient au français le disent désormais.
- Deux recettes d'intégration continue, une par forge, et un job de paquets qui
  ne publie rien.

### Ajouté

- `tests/garde_taille_fenetre.sh` — le premier banc qui regarde la **fenêtre**,
  et non les valeurs exportées.
- `tests/garde_version.sh`, `tests/garde_identite_port.sh`,
  `tests/garde_liens_langue.sh`.

## [2.7.1] — 2026-09-17 — Le terminal, l'ancrage Wayland et `<input>` tiennent parole

Version CORRECTIF : des fonctions que la documentation promettait, et que la 1.x
avait, manquaient à la 2.x sans un message. Trouvées en préparant les paquets
Debian, en comparant les dépendances des paquets 1.x et 2.x, puis mesurées.

### Corrigé
- ⛔ **`<terminal>` n'existait plus** sur gtk3sermo et gtk4sermo depuis la 2.0.0.
  Le réglage qui compilait VTE ne vivait que dans les anciens `Makefile.am` ; sous
  CMake il n'a jamais été repris (gtk4 le forçait même à 0). Le widget affichait
  une étiquette « requires … libvte » et sa variable restait vide. VTE est de
  nouveau compilé et lié : la variable rend le PID du shell du terminal, et la
  sortie de la commande `<input>` y est tapée comme au clavier. Le cœur décide
  (option `SERMOCORE_VTE`, activée par défaut), l'écrit dans `sermocore.pc`, et les
  backends gtk3 et gtk4 suivent ; VTE absent arrête la construction au lieu de
  produire un binaire sans terminal. Construit sans VTE (option coupée),
  `<terminal>` le dit aussi sur la sortie d'erreur.
- ⛔ **L'ancrage Wayland de gtk3sermo n'était pas compilé** : les attributs
  `layer`, `edge`, `dist` et `reserve` de `<window>` étaient ignorés. gtk-layer-shell
  est de nouveau lié (option `SERMO_LAYER_SHELL`, activée par défaut) : sous un
  compositeur qui parle wlr-layer-shell, la fenêtre devient une surface de couche.
- ⛔ **`<input>` sur les ports sans GTK.** Selon le port, des widgets envoyaient la
  directive brute au shell (« Command:echo : not found »), ne lisaient pas
  `<input file>`, ou exécutaient la commande deux fois — une commande qui écrit
  quelque part le faisait deux fois :
  - `<text>` ne lisait rien sur qt6, fltk1, sdl3 et ncurses ; `<entry>` gardait
    toutes les lignes (fltk1, sdl3, ncurses) ou les collait bout à bout (efl1) ;
    `<input file>` ne lisait rien sur qt6 pour `<entry>`, `<text>`, `<spinbutton>`,
    `<hscale>`, `<vscale>` et `<levelbar>` ; `<levelbar>` d'efl1 divisait la valeur
    lue par 100 (0.4 devenait 0.004) ;
  - `<comboboxtext>`, `<list>`, `<tree>` et `<table>` recevaient la directive brute
    sur plusieurs ports (et `<table>` sur gtk4) ; `<edit>` s'exécutait deux fois sur
    qt6 et fltk1, `<list>` et `<combobox>` deux fois sur fltk1 ; `<text>` perdait
    son saut de ligne final sur efl1 et qt6, `<edit>` sur efl1.
  Partout, `<input>` passe par un seul décodeur (commande ou fichier) et se lit une
  seule fois, au rafraîchissement que le cœur demande juste après la création. Les
  valeurs suivent l'étalon gtk3sermo : `<entry>` garde la première ligne ; `<text>`
  et `<edit>` tout le texte, saut de ligne final compris ; `<comboboxtext>` fait un
  élément par ligne (une ligne vide aussi) et sélectionne le premier ou son
  `<default>` ; `<combobox>` n'implémente pas `<input>`, comme chez gtk3.
- ⛔ **`<table>` sans `<label>`** : sdl3sermo plantait (en-têtes absents lus au
  rendu) ; gtk4sermo prenait le premier `<item>` pour les en-têtes. L'étalon en
  fait une rangée.
- ⛔ **`<chooser>` faisait avorter les cinq ports sans GTK** : le cœur y créait le
  sélecteur embarqué par un appel GTK qui rend NULL, puis l'enregistrement de la
  variable avortait (« ASSERT FAILED: widget != NULL », code 134). Un dialogue qui
  contenait un `<chooser>` ne s'ouvrait donc pas du tout sur qt6, fltk1, efl1, sdl3
  et ncurses. Le tag y devient le `<filechooser>` du port — un bouton qui ouvre le
  dialogue du toolkit —, avec la même variable et le même `<default>` ; gtk3 et gtk4
  gardent le sélecteur dans la fenêtre. La référence et le manuel le disent
  désormais. `<filechooser>` de fltk1, révélé par le même cas : il exportait son
  libellé d'invite « (Aucun) » au lieu d'une valeur vide.
- fltk1 : une ligne de plus de 1 023 octets dans une liste déroulante écrasait la
  pile — FLTK 1.4.4 recopie le libellé dans un tampon fixe. Les lignes venues de
  `<input>` sont bornées. `clear:` puis `refresh:` d'un `<tree>` faisait planter le
  programme.
- sdl3 et ncurses : après `clear:`, `<edit>` gardait la capacité de son ancien
  tampon ; sur sdl3, la saisie qui suit aurait pu écrire au-delà du nouveau
  (défaut lu dans le code, corrigé sans l'avoir déclenché). efl1 : `<edit>`
  perdait ses sauts de ligne (« a\nb » devenait « ab ») ; `<list>` et `<tree>`
  perdaient la mémoire de chaque rangée à chaque `clear:` ou `refresh:` (sous
  valgrind, après correction, plus aucune rangée parmi les pertes).
- Manuel : l'exemple de `<terminal>` (`echo "ls -la" | bash`) aurait tapé le
  RÉSULTAT de `ls` dans le terminal ; celui de `<timer>` (`milliseconds="1000"`)
  prenait un booléen pour une durée.

### Retiré
- Les fichiers autotools morts : `Makefile.am` et `Makefile.in` de gtk3, gtk4, fltk1
  et efl1, `Makefile.am` des données de qt6, et un double mort de `gtk4-compat.c`.
  C'est là que vivaient les réglages perdus ; plus rien ne les lisait.

### Paquets Debian
- `debian/` (debhelper) produit 13 paquets : `sermo-core-dev`, les sept
  `sermo-backend-*`, `sermo-gtkdialog`, et `gtk3sermo`, `gtk4sermo`, `qt6sermo`,
  `gtksermo` devenus paquets de transition depuis la 1.x. Dépendances calculées à
  la construction ; alternative `sermo` avec sa page de manuel et son manuel
  Texinfo ; `debian/copyright` produit depuis l'arbre suivi par git.
- `packaging/construire-paquets.sh` remplace `build-debs.sh` : construction dans
  une Debian testing vierge, lintian, installation, vérification et purge, passage
  depuis la 1.x par un dépôt apt local.
- `sermo-backend-gtk3` dépend désormais de VTE et de gtk-layer-shell,
  `sermo-backend-gtk4` de VTE.
- `libsermocore` : répertoire d'installation réglable (`SERMOCORE_LIBDIR`) ; les
  en-têtes générés par bison et flex ne s'installent plus (ils portaient le chemin
  du dossier de construction).
- `debian/copyright` déclare les métadonnées AppStream de qt6 sous FSFAP et la table
  des kanji de Dear ImGui sous CC BY 4.0 (aussi dans LICENCES) ; l'archive amont
  n'emporte plus `debian/`.

### Bancs
- Banc de comportement : **53 cas**. 53 : `<chooser>` sur les sept ports. 43 : `<entry>` et `<text>` par fichier et par
  commande, une seule exécution ; 44 : `<comboboxtext>`, `<combobox>`, `<edit>` ;
  45 à 50 : `<list>`, `<tree>` et `<table>`, par commande et par fichier, chacun
  seul dans sa fenêtre (chez l'étalon, leur 1re rangée ne ressort qu'avec le
  focus) ; 51 : ligne vide et nombres lus dans un fichier ; 52 : table sans
  `<label>`. Chaque cas joue dans un dossier de travail neuf garni de
  `cas/donnees/`.
- Les écarts à l'étalon mesurés en chemin mais laissés hors de cette version sont
  listés dans le TODO (sélection liée au focus, plusieurs `<input>`, `<item>` et
  `<input>` mêlés, `auto-refresh` hors GTK…).
- `tests/garde_terminal.sh` (sept ports) et `tests/garde_layer_shell.sh` (gtk3 : le
  lien, puis, si sway est là et qu'on n'est pas root, une vraie surface de couche
  sous un sway sans écran, contre un témoin), joués par `ci/bancs.sh`.
- `tests/run_examples.sh` attend une fenêtre jusqu'à 10 s au lieu de 3 : sous une
  charge voisine, un exemple différent rougissait à chaque passe, sans défaut.
- `packaging/bancs-sur-paquets.sh` : `ci/bancs.sh` tel quel, mais sur les binaires
  extraits des paquets `.deb` (sommes SHA-256 comparées) ; chaque binaire doit
  trouver ses symboles de débogage dans son paquet `-dbgsym`.

### Compatibilité
- Construire gtk3 ou gtk4 demande `libvte-2.91-dev` / `libvte-2.91-gtk4-dev`, et
  gtk3 `libgtk-layer-shell-dev` — ou le refus explicite par option.
- `<combobox>` rempli par `<input>` : plus chargé sur qt6, fltk1 et efl1, comme sur
  gtk3 qui ne l'a jamais fait. Utiliser `<comboboxtext>`.
- `<text>` et `<edit>` remplis par `<input>` gardent le saut de ligne final partout.

### Vérifié, pas supposé
- Clone neuf de la 2.7.1 (`087ca97`), limité à deux cœurs : `ci/construire.sh`
  construit les dix projets en 110 s (11 avertissements, les mêmes, fichier par
  fichier, qu'en 2.7.0), `--version` rend 2.7.1 sur les sept binaires et « Glade,
  VTE » sur gtk3 et gtk4 ; `ci/bancs.sh` joue **108 bancs en 18 min 52 s** : 104
  verts d'une traite et 4 rouges — le clic et les exemples réels de gtk4 et de
  fltk1, chaque fois une fenêtre pas encore ouverte dans le délai —, tombés pendant
  des charges lancées à côté sur les mêmes cœurs. Rejoués seuls sur le même clone :
  clic 17/17 et exemples 55/55 (gtk4), clic 17/17 et exemples 54/54 (fltk1).
- Comportement **53/53** sur les sept backends ; XML 55/55 ; `garde_terminal.sh`
  verte sur les sept (vrai terminal sur gtk3 et gtk4 : PID exporté, fichier témoin
  écrit par la ligne tapée) ; `garde_layer_shell.sh` verte, niveau 2 joué sous un
  sway sans écran (témoin : fenêtre ordinaire ; `layer="top"` : surface de couche).
- Rouges sur les binaires de la 2.7.0 : le cas 43 sur qt6, fltk1, efl1, sdl3 et
  ncurses ; les cas 49 et 50 sur gtk4 ; `garde_terminal.sh` sur gtk3 et gtk4 ;
  `garde_layer_shell.sh` (non lié, fenêtre ordinaire) ; la table sans `<label>`
  plantait sdl3 et rendait « 3 » sur gtk4.
- Construit sans VTE ni layer-shell (options coupées) : construction réussie,
  avertissements de CMake, rien de lié, `<terminal>` avertit sur la sortie
  d'erreur.
- efl1 sous valgrind, list et tree rechargés en boucle : aucune lecture ni écriture
  invalide, aucune rangée parmi les pertes.
- FLTK : « stack smashing detected » dès 1 100 caractères avec `Fl_Choice::add` à
  cinq arguments ; 1 023 « / » ou « \ » échappés (2 046 octets en entrée) passent —
  la borne porte sur le libellé déséchappé.
- Paquets, dans des conteneurs `debian:testing` vierges : construction source et
  binaires, tests de construction verts ; lintian sans erreur ni avertissement
  (2 informations, 3 remarques pédantes) ; les 13 paquets installés, `--version`
  2.7.1 sur les sept binaires, `sermo-backend-gtk3` dépend de libvte-2.91-0 et de
  libgtk-layer-shell0 ; purge sans reste ; passage 1.x → 2.7.1-1 par `apt upgrade`.
- Sur les binaires LIVRÉS (`packaging/bancs-sur-paquets.sh`, paquets 2.7.1-1, clone
  de `087ca97`, deux cœurs) : les sept binaires des paquets mis en place (sommes
  comparées), symboles de débogage trouvés pour les sept ; `ci/bancs.sh` : 108 bancs,
  **108 verts** à la première passe. Deux passes de plus, faites pour éprouver le
  script après deux corrections (sortie traduite de `readelf`, `grep -q` sous
  `pipefail`), ont donné 107 puis 106 verts : chaque rouge était un exemple
  différent dont la fenêtre n'était pas encore ouverte au bout de 3 s (gtk4
  `pfontview` ; qt6 `list`, efl1 `togglebutton`), vert dans les autres passes.

## [2.7.0] — 2026-09-16 — Glade revient, et la barre de progression avance partout

Version MINEURE : une capacité (`--glade-xml` sur gtk3 et gtk4) et quatre défauts
corrigés, tous trouvés par les bancs réparés de la 2.6.8.

### Nouveau
- **`--glade-xml` charge un fichier d'interface GtkBuilder** (le format de Glade)
  sur **gtk3sermo** et **gtk4sermo**, chacun dans le format de sa version de GTK.
  La fenêtre est l'objet que `--program` désigne (`MAIN_WINDOW` par défaut) ;
  chaque widget à identifiant devient une variable de ce nom ; un gestionnaire de
  signal est une action sermo (commande, `exit:`…) soumise aux mêmes règles que
  `<action>` ; sur `realize`, sa sortie remplit le widget. L'option supposait
  libglade, qui n'existe ni pour GTK 3 ni pour GTK 4 : elle était compilée
  « ignorée » partout, et tout script qui s'en servait avortait. Le code GtkBuilder
  existait, jamais compilé, avec trois défauts, corrigés : un gestionnaire sur deux
  jamais branché (des accolades manquaient), des variables nommées d'après le TYPE
  du widget, un avortement sur fichier illisible (code 1 et message désormais).
  En GTK 4, les gestionnaires passent par un `GtkBuilderScope`.
- `examples/glade/` : versions GTK 4 des deux exemples (`*-gtk4.ui`) ; les scripts
  choisissent leur fichier d'après `GTKDIALOG`.

### Corrigé
- ⛔ **`<progressbar>` ne vivait que sur gtk3 et gtk4.** qt6 lisait la première
  ligne de la commande `<input>` puis fermait le tube ; fltk1, efl1, sdl3 et ncurses
  la lisaient en entier avant d'ouvrir la fenêtre (3,5 s d'écran vide sur
  `examples/progressbar`). Aucun des cinq ne faisait avancer la barre, et l'action
  prévue à 100 ne partait jamais : un dialogue qui s'en remettait à elle pour se
  fermer restait ouvert. La lecture, écrite une fois dans le cœur
  (`sermo_progress`), suit la commande ligne par ligne sans bloquer la boucle du
  port, comme l'étalon : un nombre fait avancer la barre, un texte devient son
  libellé, la ligne qui vaut 100 déclenche les actions.
- ⛔ **`--include` avec un nom relatif ne chargeait rien.** Chaque commande devient
  « . FICHIER; commande », et sous `/bin/sh` (dash sur Debian) « . » cherche un nom
  sans « / » dans le `PATH`, jamais dans le dossier courant : une `<input>` qui
  appelait une fonction du fichier rendait du vide, sans un mot, sur les sept
  ports. Le chemin devient absolu au lancement, et cité pour le shell : une espace
  ou une apostrophe ne le cassent plus.
- **Un `<frame>` n'affichait que son premier enfant** sur fltk1, efl1, sdl3 et
  ncurses ; les suivants étaient créés mais jamais dessinés (efl1 en laissait
  traîner un morceau hors du cadre). Ils y sont tous, comme chez l'étalon, qui les
  range dans une boîte verticale.
- **Les ports sans GTK refusent `--glade-xml`** en le disant (code 1), au lieu de
  l'ignorer puis d'avorter.

### Bancs
- Banc de comportement : **42 cas**. Le 41e, une barre de progression qui ferme le
  dialogue à 100 ; le 42e, un cadre à plusieurs enfants. Les deux échouent sur les
  binaires de la 2.6.8 ; le 42e aussi sur un sabotage de la seule correction du
  cadre.
- `tests/garde_glade.sh` et `tests/garde_include.sh` (nouveaux), joués par
  `ci/bancs.sh` sur les sept ports ; rouges sur les binaires de la 2.6.8.
- `tests/run_examples.sh` : un exemple réservé à certains ports le dit dans un
  fichier `PORTS` ; ailleurs il est annoncé « réservé », visiblement, et compté ni
  réussi ni en échec. Le banc transmet `GTKDIALOG` aux exemples.

### Compatibilité
- `--glade-xml` sur qt6, fltk1, efl1, sdl3 et ncurses : refusé (code 1). Il n'y a
  jamais fonctionné.
- `--include` : un chemin relatif est résolu depuis le dossier de lancement.

### Vérifié, pas supposé
- Clone neuf de la 2.7.0, limité à deux cœurs : `ci/construire.sh` construit les
  dix projets en 98 s (11 avertissements — celui du `#endif` de glade_support.c
  est parti), `--version` rend 2.7.0 sur les sept binaires ; `ci/bancs.sh` joue
  **100 bancs en 17 min 33 s, aucun en échec**.
- XML 55/55 et comportement **42/42** sur les sept backends ; exemples réels
  55/55 sur gtk3 et gtk4, 54/54 sur qt6, fltk1, efl1 et sdl3 (`glade` réservé) ;
  `garde_glade.sh` et `garde_include.sh` verts sur les sept ; durcissement, liste
  de commandes, `--do`, limite de widgets, échappement, clic et mot de passe
  masqué verts ; FORTIFY du cœur 13/14, 6/13 et 8/14 objets ; tests unitaires
  3/3 ; sermoman-mcp : 6/6 contre le code, 392 exécutions sans échec.
- Les cas 41 et 42 échouent sur les binaires de la 2.6.8 ; le 42 aussi quand on
  sabote la seule correction du cadre (ncurses). `garde_glade.sh` et
  `garde_include.sh` échouent sur les sept binaires de la 2.6.8, pour les raisons
  attendues.
- Sur `examples/progressbar`, qui compte jusqu'à 100 en 3,3 s : fenêtre ouverte
  en 150 ms et fermeture seule en 3,0 à 3,1 s, `EXIT="Ready"`, sur qt6, fltk1,
  efl1, sdl3 et ncurses. Rendu PNG d'un cadre à trois enfants sur fltk1 et efl1 :
  un enfant avant, trois après.

## [2.6.8] — 2026-09-16 — Des bancs qui ne disent plus vert à tort

Version CORRECTIF : un défaut de clic, des bancs qui disaient OK sans avoir
vérifié, et la vérification automatique à la racine du dépôt.

### Corrigé
- **sdl3, ncurses : cliquer sur un `<fontbutton>` fermait le dialogue**, avec
  `EXIT` égal au nom de la police. Le choix de police y est construit comme un
  bouton, et un bouton sans action ferme le dialogue. Côté ncurses, c'est la
  correction de la 2.6.7 (un bouton nu sort enfin) qui avait ouvert la porte.
- La 2.6.7 attribuait l'échec de `garde_clic_widgets.sh` sur sdl3 à l'absence
  d'OpenGL sous Xvfb. **C'était faux** : la garde cherchait la fenêtre par un
  titre que xdotool ne lit pas en UTF-8. Réparée, elle a mesuré sdl3 pour la
  première fois, et trouvé le défaut ci-dessus.

### Bancs
- ⛔ **`run_unit_tests.sh` affichait « OK » sans rien lancer** : il visait des
  dossiers de la 1.x. Il éprouve maintenant les deux copies de `safe_exec.c` du
  cœur et `stringman.c` ; zéro test lancé est un échec.
- ⛔ **`tests/xml/run_tests.sh` pouvait tester la 1.x installée** à la place du
  binaire construit, et comptait un dépassement de temps comme une réussite. Un
  nom n'est plus cherché que dans l'arbre construit ; un XML mal formé sert de
  témoin.
- `run_all.sh` et le mode `all` du banc XML échouent quand un port manque, sauf
  `SERMO_PORTS_OPTIONNELS=1`.
- Le test de qt6 éprouvait une copie de `safe_exec.c` que rien ne liait au
  binaire : il éprouve celle du cœur, et la copie quitte le dépôt.
- `garde_spdx.sh` descend dans les sous-dossiers et lit aussi `.cpp .hpp .l .y` ;
  témoins ajoutés à `garde_spdx`, `garde_fonctions_interdites` et
  `garde_progressbar_thread`. `run_fuzz.sh` visait lui aussi l'ancienne
  disposition.
- `tests/run_examples.sh`, qui ouvre pour de bon chaque exemple, rendait des
  verdicts faux : sdl3 « sans fenêtre » sur 54 exemples (titre UTF-8 illisible
  par xdotool), qt6 en « syntax error » sur 50 (le programme, laissé en vie,
  mourait de la disparition du serveur X en écrivant ce faux message). Recherche
  aussi par classe, arrêt de tout le groupe de processus, verdict sur la sortie
  relevée avant l'arrêt : 54 exemples sur 55 sur ces deux ports.

### Nouveau
- **La vérification automatique, à la racine.** `ci/construire.sh` construit le
  cœur et les sept backends, `ci/bancs.sh` enchaîne tous les bancs, et
  `.gitlab-ci.yml` n'appelle que ces deux scripts, dans une Debian testing munie
  de `ci/dependances.txt`, sous une locale française. Ce que voit la CI se rejoue
  chez soi à l'identique. Un banc rouge, figé, ou qui n'a rien vérifié fait
  échouer l'ensemble. La recette de `sermoman-mcp`, que GitLab ne lisait pas
  (elle n'était pas à la racine), est retirée.
- **`tests/verifie-facade.sh`** contrôle qu'aucun en-tête d'horodatage de poste,
  renvoi à un document de travail interne, marque d'attribution ou chemin
  personnel ne sort : dans l'arbre, dans tout l'historique (identités et
  étiquettes comprises) ou dans des paquets. Un témoin fabriqué doit être vu en
  entier. La CI le lance sur l'arbre, sans contrôler l'identité : une
  contribution garde le nom de son auteur. Avant de publier, le mainteneur lance
  `SERMO_BANC_PUBLICATION=1 bash ci/bancs.sh`.

### Documentation
- Le paquet EFL s'appelle `libefl-all-dev` : `libefl-dev`, écrit dans trois
  documents, n'existe pas dans Debian.
- Les pages de manuel de gtk3sermo et gtk4sermo promettaient que `--glade-xml`
  charge un fichier Glade. L'option est acceptée et **sans effet** : cette édition
  n'a pas de bibliothèque Glade (libglade n'existe ni pour GTK 3 ni pour GTK 4),
  comme le disait déjà `--help`.
- `CONTRIBUTING`, `COMPILE` et le manuel développeur expliquent comment tout
  rejouer comme la CI ; le banc de comportement compte 40 cas, et non 24 ou 22.

### Vérifié, pas supposé
- Clone neuf, limité à deux cœurs (la taille d'un exécuteur partagé de CI) :
  `ci/construire.sh` construit les dix projets en 99 s (12 avertissements, aucune
  erreur), `--version` rend 2.6.8 sur les sept binaires ; `ci/bancs.sh` joue
  86 bancs en 17 minutes.
- XML 55/55 et comportement 40/40 sur les sept backends ; durcissement, liste de
  commandes, `--do` et limite de widgets verts sur les sept ; échappement et clic
  (17 widgets) verts sur les six ports graphiques, sdl3 compris ; mot de passe
  masqué vert sur ncurses ; FORTIFY du cœur 13/13, 6/13 et 8/14 objets ; tests
  unitaires 3/3 ; sermoman-mcp : 6 contrôles sur 6 contre le code, 392
  exécutions sans échec.
- `ci/bancs.sh` éprouvé sur quatre bancs fabriqués : vert, rouge, « rien
  vérifié » (code 77) et figé sont classés comme il faut, et les trois derniers
  le font échouer.
- Restent rouges, pour les raisons dites plus haut : les exemples réels, 54 sur
  55 sur gtk3, gtk4, qt6 et sdl3 (`glade`), 53 sur 55 sur fltk1 et efl1 (`glade`,
  `progressbar`).
- Trouvé en chemin, non corrigé (voir TODO.md) : avec `--program`, efl1 arrêté
  par SIGTERM (il sort alors en code 1) et qt6 privé de son serveur X écrivent un
  faux « syntax error » ; les notes CET sont posées au lien, mais ni la glibc ni
  les toolkits de Debian testing n'en portent.

## [2.6.7] — 2026-09-16 — Des protections promises, rendues réelles

Version CORRECTIF : quatre défauts de sécurité, deux défauts du terminal, et le
ménage qui précède la publication.

### Sécurité
- ⛔ **FORTIFY_SOURCE ne protégeait pas le cœur.** `-D_FORTIFY_SOURCE=3` était bien
  passé, mais le cœur, gtk3, gtk4, fltk1 et efl1 compilaient sans aucun `-O` :
  sans optimisation, FORTIFY ne fait rien. Mesuré : zéro appel `__*_chk` dans les
  trois variantes de `libsermocore.a`. Ils choisissent maintenant le type
  `Release` par défaut, comme qt6, sdl3 et ncurses. `-w`, qui taisait
  l'avertissement de la glibc, quitte notre code.
- ⛔ **`garde_durcissement.sh` répondait OK à tort** : il prenait `__stack_chk_fail`
  pour une preuve de FORTIFY. Il l'exclut, et porte un témoin.
  `garde_fortify_coeur.sh` (nouveau) contrôle la bibliothèque du cœur, que le
  backend optimisé de qt6, sdl3 et ncurses masquait.
- ⛔ **`SERMO_ALLOWED_CMDS` se contournait par un homonyme.** Seul le nom de base
  était comparé : `/tmp/x/ls` passait dès que `ls` était listé. La comparaison
  porte sur la commande telle qu'elle sera lancée : un nom seul, le chemin où le
  `PATH` le trouve, ou un chemin listé tel quel.
- **Les réglages de la 1.x ne sont plus perdus.** `HAPLO_ALLOWED_CMDS` et
  `HAPLO_NO_SHELL_FALLBACK` sont relus quand le nom `SERMO_…` n'est pas posé, avec
  un avertissement.
- **ncurses n'affiche plus le mot de passe** pendant la saisie : une étoile par
  caractère. `garde_ncurses_mot_de_passe.sh` (nouveau) le vérifie dans un vrai
  pseudo-terminal.

### Corrigé
- **ncurses : aucun champ texte ne se remplissait en terminal.** La saisie
  abandonnait au bout de 100 ms, avant toute frappe, et un « q » tapé ensuite
  quittait le programme. Un bouton nu comme `<button ok>` ne fermait pas non plus
  le dialogue.
- **`--version` annonçait 2.0.0** sur les sept ports : le numéro vient désormais du
  `CMakeLists.txt` du cœur.
- La documentation écrit `eval "$(sermo …)"` : sans guillemets, le shell
  développait les jokers de la sortie.

### Documentation et licences
- `LICENCES.md` dit ce que le dépôt contient vraiment : le contrat MIT, Dear ImGui
  (MIT) embarqué dans sdl3, les tests et exemples neufs en CC0, et le fait que
  188 des 210 fichiers d'`examples/` viennent de gtkdialog. Le nom de l'auteur
  d'origine, abîmé dans 88 en-têtes, est rétabli ; `AUTHORS` crédite tout l'amont.
- Les renvois vers des documents de travail non publiés ont quitté le dépôt,
  comme la skill `for-claude/` : `sermoman-mcp` reste le seul outil pour l'IA.

### Compatibilité
- ⚠️ **`SERMO_ALLOWED_CMDS` est plus stricte.** Une commande écrite avec un chemin
  n'est acceptée que si ce chemin est listé, ou si c'est celui où le `PATH` trouve
  un nom listé. Sur un système où le `PATH` trouve `/usr/bin/echo`, lister `echo`
  n'autorise plus `/bin/echo` : listez `/bin/echo`, ou écrivez `echo`.
- Un build `Debug` n'a pas FORTIFY : il n'agit qu'avec l'optimisation.

### Vérifié, pas supposé
- Clone neuf, sans type de build imposé : les dix projets (cœur ×3, sept backends)
  se construisent en `Release`, 12 avertissements en tout, aucune erreur.
- `--version` : `sermocore version 2.6.7` sur les sept binaires.
- `garde_fortify_coeur.sh` : 13 objets fortifiés sur 13 (cœur neutre), 6 sur 13
  (GLib), 8 sur 14 (GTK 4) ; avant : 0 dans les trois.
- Banc XML 55/55 et banc de comportement 40/40 sur les sept backends.
- `garde_durcissement.sh` et `garde_allowed_cmds.sh` verts sur les sept ;
  `garde_ncurses_mot_de_passe.sh` vert. Chacune échoue sur le binaire d'avant ou
  sur un sabotage volontaire : elles mesurent quelque chose.
- Bancs de sermoman-mcp : documentation conforme au code (6/6), 56 exemples sur les
  sept backends (392 exécutions, 0 échec).
- Restent rouges, et l'étaient avant : `garde_clic_widgets.sh` sur sdl3 (aucune
  fenêtre sous Xvfb sans OpenGL) et `garde_fonctions_interdites.sh` lancé hors de
  son périmètre sur `libsermocore/include` (`strtod` voulu de la couche de
  compatibilité).

## [2.6.6] — 2026-09-15 — Cinq cent quatre-vingt-six en-têtes qui dataient

Version CORRECTIF : aucun changement de code. **586 fichiers source** cessent
d'annoncer une version dans leur en-tête.

### Corrigé
- ⛔ **Un en-tête de source portait un numéro de version — donc il mentait.**
  586 fichiers se présentaient sous quinze étiquettes différentes, presque toutes
  mortes : `sermo 2.0.0` (138), `qt6sermo 1.0.0` (102), `fltk1dialog 1.0.0` (82),
  `efl1dialog 1.0.0` (77), `sermo 2.5.0` (65), `gtk4sermo 1.0.0` (24)… Quatre
  portaient même l'ANCIEN nom du produit, celui d'avant le renommage.
  Le numéro n'est pas mis à jour, il est **retiré** : la ligne dit désormais
  `sermo — haplo-dialog <devel@haplo-dialog.fr>`, sans chiffre. Un fichier source
  n'a aucune raison de porter une version : c'est précisément ainsi qu'il se
  périme sans que personne ne le voie — deux fois aujourd'hui, une fois dans un
  exemple, une fois ici.
  ⚠️ Le nettoyage de la 2.1.0 en avait traité 216 et n'avait regardé que les
  NOMS ; les numéros, eux, ont continué de dériver derrière.

### Ce qui n'a pas bougé
- Les lignes de **copyright** et les **SPDX** : intactes, fichier par fichier.
  La provenance et la propriété ne dépendent pas d'un numéro de version.
- Le code : la passe ne touche qu'une ligne de commentaire par fichier.

### Vérifié, pas supposé
- Les trois variantes du cœur et les sept backends recompilent ; comportement
  **7 ports × 40 cas** au vert ; `garde_spdx` verte sur les neuf dossiers source.

## [2.6.5] — 2026-09-15 — Trois défauts empilés sous un seul clic

Version CORRECTIF : sur `fltk1`, ouvrir un `<expander>` brouillait toute la
fenêtre. Trois défauts empilés, tous invisibles au banc.

### Corrigé
- ⛔ **Les voisins n'étaient jamais replacés.** Le rappel de bascule agrandissait
  le groupe de l'expander et s'arrêtait là. Or ce port **épingle** chaque enfant
  d'une boîte à sa hauteur (`Fl_Flex::fixed()`) au moment de la construction : un
  enfant qui grandit ENSUITE chevauche ses voisins au lieu de les pousser.
  Mesuré : l'étiquette du bas remontait par-dessus le titre. La bascule remonte
  désormais la chaîne des boîtes — épingle remise à la hauteur réelle, boîte
  agrandie du même delta (sans quoi `layout()` prend la place aux voisins au lieu
  de l'ajouter), répartition refaite — et la fenêtre suit.
- ⛔ **Le groupe étirait ses propres enfants.** Un `Fl_Group` dont le `resizable`
  est lui-même redimensionne TOUS ses enfants au prorata : le bouton d'en-tête
  grandissait avec le groupe (titre flottant au milieu d'une bande haute) et le
  corps atterrissait par-dessus le widget suivant. La géométrie intérieure n'est
  plus déduite, elle est **écrite** : en-tête à `HEADER_H`, corps juste dessous,
  à la création comme à chaque bascule.
- ⛔ **`@v` n'est pas un symbole FLTK.** Le port l'employait pour la flèche de
  l'état ouvert : FLTK ne dessinait donc **rien**. La rotation s'écrit avec le
  chiffre du pavé numérique — `@2>` pointe vers le bas. L'expander ouvert a de
  nouveau une flèche.

### Vérifié, pas supposé
- Clic réel sous Xvfb, trois captures : replié, ouvert, refermé. Le titre reste,
  le contenu tient dans son cadre, le voisin est poussé vers le bas puis remonte,
  et la fenêtre grandit puis reprend sa taille.
- Comportement **7 ports × 40 cas** au vert ; XML 55/55 sur `fltk1` ;
  `garde_clic_widgets` 17 widgets sans plantage ; durcissement, SPDX et fonctions
  interdites verts.

### Ce que cela met au jour
- ⚠️ **159 fichiers source** de `fltk1` (82) et `efl1` (77) se présentent encore
  dans leur en-tête comme « fltk1dialog 1.0.0 » / « efl1dialog 1.0.0 » : l'ancien
  nom du produit et une version morte. Le nettoyage de la 2.1.0 en avait traité
  216 et laissé ceux-là.

## [2.6.4] — 2026-09-15 — Le titre que le clic effaçait

Version CORRECTIF : deux dettes soldées sur `<expander>` — le titre qu'un clic
effaçait sur `fltk1`, et la documentation qui n'existait pas.

### Corrigé
- ⛔ **`fltk1` effaçait le titre de l'expander au premier clic.** Le rappel de
  bascule réécrivait l'étiquette du bouton d'en-tête avec la SEULE flèche
  (`btn->label("@v  ")`) : un expander nommé « Détails » devenait anonyme dès
  qu'on l'ouvrait, et le restait. Le titre est désormais gardé dans l'état du
  widget et réécrit à chaque bascule, par la même fonction qui le pose à la
  création — une seule façon de composer l'en-tête, donc plus de divergence.
  ⚠️ Aucun banc ne pouvait le voir : le banc de comportement compare des
  VALEURS, pas l'écran. Mesuré au clic réel, sous Xvfb, captures à l'appui.

### Documentation
- **`<expander>` n'était documenté nulle part** dans le manuel utilisateur : ni
  la balise, ni son attribut, ni la valeur qu'elle exporte. Il l'est, avec les
  trois choses qu'un script doit savoir : l'état exporté (`true`/`false`),
  `expanded=` qui ouvre au démarrage (et son absence qui **replie**), et les
  deux écritures possibles du titre.
- ⚠️ **La référence servie par le MCP était fausse sur ce point.** Elle
  affirmait que `<expander><label>…</label>` « ne passe pas l'analyseur ; seul
  `label="…"` fonctionne ». Vérifié aux quatre formes : `<label>` **APRÈS** le
  contenu passe, `label="…"` passe, `<label>` **avant** le contenu est refusé,
  `<expander Titre>` est refusé. Ce n'est pas la forme qui était en cause, c'est
  la PLACE — la grammaire est `<expander>` contenu, puis attributs. Corrigé.

### Ce que cela met au jour
- ⚠️ **`fltk1` brouille la disposition quand l'expander s'ouvre** : le groupe
  grandit (`parent->size()`), mais les widgets voisins ne sont pas replacés — ils
  se chevauchent et le contenu sort du cadre. Vu à la capture, non corrigé ici :
  c'est une question de mise en page du parent, pas d'étiquette.

## [2.6.3] — 2026-09-15 — L'expander qui naissait du mauvais côté

Version CORRECTIF : `<expander>` naissait dans le mauvais état sur les cinq ports
neutres — et les deux moitiés se trompaient en sens inverse.

### Ajouté
- **Un cas au banc de comportement** (40-expander) : corpus 39 → **40 cas**. Il
  joue DEUX expanders, un ouvert et un replié, chacun avec un enfant qui exporte
  une vraie valeur : l'état initial et la survie de l'enfant sont mesurés
  ensemble.

### Corrigé
- ⛔ **`expanded=` n'était lu par aucun port neutre.** L'étalon lit l'ATTRIBUT DE
  BALISE `expanded=` (« true », « yes » ou 1) et **replie par défaut**. Les cinq
  ports se partageaient deux erreurs opposées :
  - `qt6` et `fltk1` repliaient toujours — `<expander expanded="true">` exportait
    « false » ;
  - `efl1`, `sdl3` et `ncurses` ouvraient toujours — un expander sans attribut
    exportait « true » là où l'étalon exporte « false ».
  Ces trois-là lisaient `<default>`, que l'étalon **ignore** pour ce tag : ils
  répondaient à une syntaxe qui n'existe nulle part ailleurs. Ils lisent
  maintenant `expanded=`, avec la règle exacte de l'étalon.
- `fltk1` ouvre désormais aussi sa zone de contenu et pose la flèche vers le bas
  quand l'expander naît ouvert : l'état exporté et l'état à l'écran ne divergent
  pas.

### Vérifié, pas supposé
- Comportement **7 ports × 40 cas** au vert, 0 écart ; XML **55/55** sur les
  sept ; durcissement, SPDX et fonctions interdites verts sur les cinq ports
  touchés.

### Ce que cela met au jour
- ⚠️ **`<expander>` n'est documenté nulle part** dans le manuel utilisateur : ni
  la balise, ni son attribut `expanded=`, ni la valeur qu'elle exporte. Un tag
  livré sur sept ports que la documentation ignore, c'est le même trou
  documentaire sous une autre forme.

## [2.6.2] — 2026-09-15 — Le cadre qui taisait son titre

Version CORRECTIF : `<frame>` exporte enfin son titre sur les cinq ports
neutres. Le défaut est sorti en écrivant les cas de banc qui manquaient aux deux
plus gros conteneurs du langage.

### Ajouté
- **Deux cas au banc de comportement** (38-frame, 39-notebook) : corpus 37 →
  **39 cas**, joués sur les sept ports. `<frame>` et `<notebook>` sont livrés
  partout depuis longtemps et **aucun cas ne les jouait** — exactement l'état
  dans lequel étaient `<flowbox>`, `<overlay>` et `<revealer>` la veille. Les
  deux cas portent des enfants qui exportent de VRAIES valeurs : un conteneur
  n'exporte rien par lui-même, et un `.attendu` vide est un cas mort.

### Corrigé
- ⛔ **`<frame>` n'exportait pas son titre sur cinq ports.** L'étalon exporte
  `gtk_frame_get_label()` ; `qt6`, `fltk1`, `efl1`, `sdl3` et `ncurses` rendaient
  une chaîne vide — `qt6` rendait même `NULL`. Mesuré par le cas 38 : l'étalon
  rend `FR="Options"`, les cinq rendaient `FR=""`. Le titre était pourtant là
  dans chaque port (`QGroupBox::title`, `Fl_Widget::label`,
  `elm_object_text_get`, `node->label`) — il n'était simplement jamais relu.
  ⚠️ `fltk1` portait un commentaire disant « Les frames n'exportent pas de
  valeur » : honnête, et faux comme politique. Même motif que la note d'`efl1`
  sur `<levelbar>`, corrigée en 2.3.1 — un port ne décrète pas seul ce que le
  langage exporte.
- Le cas 38 couvre AUSSI le cadre **sans** titre, qui doit rendre une chaîne
  vide. Sans lui, la correction aurait pu se contenter d'inventer un titre.

### Vérifié, pas supposé
- `<notebook>` était déjà juste sur les sept ports : page courante exportée,
  enfants des DEUX onglets préservés. Le cas 39 le fixe pour qu'il le reste.
- Comportement **7 ports × 39 cas** au vert, 0 écart ; XML **55/55** sur les
  sept ; durcissement, SPDX et fonctions interdites verts sur les cinq ports
  touchés.

## [2.6.1] — 2026-09-15 — Ce que le journal avait oublié

Version CORRECTIF : rien de neuf dans le langage. Un correctif arrivé le 14 et
jamais écrit ici, un numéro de version qui mentait dans dix-neuf endroits, et du
mort sorti du dépôt — une promesse de backend, sept pages de manuel, un kit
d'empaquetage.

### Corrigé
- ⛔ **`execute_action` redéclaré à la main dans six fichiers.** `actions.h` la
  déclare `int execute_action(GtkWidget*, const char*, const char*)` ; quatre
  backends la redéclaraient sur place, avec un autre type de retour et sans les
  `const`. Même symbole, deux signatures : c'est une violation de l'ODR, donc un
  comportement indéfini. Le compilateur n'a crié que sur `qt6` ; le défaut était
  dans `widget_wizard` et `widget_menubutton` de `qt6` et `fltk1`, et dans
  `widget_wizard` de `gtk3` et `gtk4`. Tous incluent désormais l'en-tête — qui
  porte pourtant sa garde `extern "C"`, si bien que rien n'avait jamais empêché
  de l'inclure. `efl1` faisait déjà ainsi : c'est son patron qui est repris.
  Aucun appel n'utilisait la valeur de retour et les arguments passés sont
  compatibles : le comportement observable ne change pas, l'indéfini disparaît.
  ⚠️ **Le correctif est dans l'arbre depuis le 14**, avant même l'entrée 2.6.0 —
  il n'avait simplement jamais été journalisé. Il l'est ici : un correctif qu'on
  ne peut pas retrouver dans le journal n'existe pas pour qui relira.

- ⛔ **Le numéro de version était faux dans dix-neuf endroits**, dont trois qui
  **sortent avec le paquet** : `sermocore.pc` annonçait `Version: 2.0.0` — un
  backend exigeant `sermocore>=2.3` aurait été refusé par un cœur pourtant plus
  récent que sa demande — et `man sermo` comme `info sermo` affichaient 2.0.0 en
  pied de page. Les seize autres sont documentaires : VERSIONING, PACKAGING (des
  noms de `.deb` à copier-coller qui n'existaient pas), le manuel utilisateur, le
  bilan de santé, la documentation du MCP, et les projets CMake de `sermocore`, `qt6`,
  `sdl3` et `ncurses`. Le numéro ne vivait en vérité que dans le script
  d'empaquetage. Les mentions **historiques** de la 2.0.0 restent : « la ligne
  2.x s'est ouverte sur 2.0.0 » est vrai ; ce qui était faux, c'était de
  l'annoncer comme la version courante.

- ⛔ **La seule page de manuel par backend qui soit VRAIMENT installée mentait.**
  `sermo-backend-qt6/src/qt6sermo.1` est posée dans `share/man/man1` par le
  CMakeLists de qt6, et elle s'intitulait `QT6DIALOG` — l'ancien nom du produit —
  en annonçant `qt6sermo 1.0.0`. Corrigée. Dans la foulée, le
  `message(STATUS "qt6sermo 1.0.0 …")` du même CMakeLists suit désormais
  `${PROJECT_VERSION}` : ce numéro-là ne pourra plus dériver.

### Retiré
- **La promesse d'un backend « web ».** La feuille de route (FR et EN), les deux
  README et la documentation du MCP annonçaient un moteur de rendu web à venir.
  La porte reste ouverte — c'est par elle qu'est arrivé le port `ncurses` — mais
  elle ne nomme plus de moteur : le produit n'annonce que les sept ports qu'il
  livre.

- **Sept pages de manuel mortes.** Cinq `.1` (`gtk3sermo`, `gtk4sermo`,
  `fltk1dialog`, `efl1dialog`, `sdl3dialog`) et deux références XML en `.5`
  annonçaient encore `1.0.0` ou `1.1.1`, et trois portaient l'ANCIEN nom du
  produit. Aucune n'était livrée — l'édition modulaire installe `doc/sermo.1`
  pour les sept ports — et quatre d'entre elles figurent dans les `CLEANFILES`
  de leur `Makefile.am` : le build lui-même les tient pour des produits, elles
  n'auraient jamais dû être suivies. Leurs modèles `.in` restent.
- **Le kit d'empaquetage d'un produit disparu** : `sermo-backend-qt6/packaging/`
  (21 fichiers), recettes arch, rpm, gentoo, slackware et debian pour un
  **`qt6sermo 1.0.0` autonome**. L'édition modulaire ne produit plus ce paquet
  mais `sermo-backend-qt6`, par `packaging/build-debs.sh` à la racine. Aucun
  autre backend n'avait son kit, rien ne le référençait, et il embarquait même
  un journal de build (`qt6sermo.debhelper.log`). Qui voudra empaqueter pour une
  autre distribution devra viser les sept backends, pas ce fantôme.

### Documentation
- Le commentaire du lexer qui suit les règles `<flowbox>` / `<overlay>` /
  `<revealer>` décrivait encore ces trois tags comme un trou ouvert sur six
  ports. Ils sont portés depuis la 2.6.0. Il dit maintenant ce qui a eu lieu, et
  garde la leçon : un jeton dans la grammaire sans `case` dans le cœur donne un
  tag qui fait semblant, et sans cas de banc personne ne le voit.

### Vérifié, pas supposé
- Les trois variantes du cœur et les sept backends recompilent ; comportement
  **7 ports × 37 cas** au vert, 0 écart ; XML **55/55** sur les sept ;
  durcissement vert sur les sept binaires ; SPDX et fonctions interdites verts
  sur les dossiers source touchés.

## [2.6.0] — 2026-09-14 — Le flot, la superposition et le rideau

Version MINEURE : **trois balises de plus** — `<flowbox>`, `<overlay>`,
`<revealer>` — sur les sept ports. Aucun changement du contrat cœur↔backend.

### Corrigé — trois tags qui faisaient semblant
Ces trois balises avaient **déjà un jeton** dans la grammaire, et une
implémentation sur le **seul** port gtk4. Sur les six autres, le cœur n'avait
même pas de `case` : le tag s'analysait sans erreur et **ne produisait rien**.
Un script qui les employait obtenait une fenêtre silencieusement amputée.
Aucun cas de banc ne les jouait — personne ne pouvait le voir.

Ils sont désormais portés partout, avec un cas de banc qui le prouve.

### Ajouté
- **`<flowbox>`** : les enfants remplissent une ligne puis passent à la
  suivante. Attributs `min-children-per-line`, `max-children-per-line`,
  `column-spacing`, `row-spacing`, `selection-mode`. Variable : l'index de
  l'enfant sélectionné.
  ⚠️ gtk3 et gtk4 refluent vraiment quand la fenêtre rétrécit (GtkFlowBox) ;
  les autres ports rangent en **N colonnes fixes** — Qt et FLTK n'ont pas de
  disposition en flot, et `elm_gengrid` ne range que des items construits par
  une classe de rappel, pas des widgets quelconques. Seuls gtk3/gtk4 savent
  **sélectionner** : ailleurs la variable reste vide.
- **`<overlay>`** : le premier enfant est le fond, les suivants flottent
  par-dessus — le seul conteneur du langage qui superpose. `QStackedLayout` en
  mode `StackAll` (qt6), `Fl_Group` à géométrie commune (fltk1), `elm_table`
  à cellule unique (efl1), curseur replacé avant chaque couche (sdl3).
  ⚠️ **Un terminal ne superpose pas** : ncurses dessine le fond puis les
  couches l'une sous l'autre, précédées d'un repère. Le contenu reste lisible
  et la dégradation se voit.
- **`<revealer>`** : un enfant qui apparaît et disparaît. Attributs
  `transition`, `duration`, `reveal`. Variable : `true` ou `false`.
  ⚠️ **L'animation n'existe que sur gtk3 et gtk4** ; ailleurs le port montre
  ou cache. L'attribut `transition` est accepté et ignoré — c'est dit dans le
  manuel plutôt que tu.
- **Un cas au banc de comportement** (37) : corpus 36 → **37 cas**, joué sur
  les sept ports.

### Corrigé — deux défauts que le banc ne pouvait pas voir
Un conteneur exporte une chaîne vide : le banc de comportement compare des
VALEURS, il ne regarde pas l'écran. Ces deux-là ne sont sortis qu'à la capture,
en jouant deux `<button>` dans un `<overlay>` sur chaque port.
- ⛔ **`qt6` superposait à l'envers.** `QStackedLayout` en mode `StackAll`
  montre tout, mais **relève l'enfant COURANT** — et `currentIndex` vaut 0 par
  défaut. Le FOND passait donc au-dessus de tout le reste : l'étalon affichait
  « DESSUS (second) », qt6 affichait « FOND (premier enfant) ». Le dernier
  enfant est désormais relevé, comme `GtkOverlay`.
- ⛔ **`sdl3` écrivait sur la SORTIE STANDARD.** Après la pile, le port
  replaçait le curseur sans soumettre d'item : ImGui refuse d'agrandir la
  fenêtre ainsi et se plaignait **à chaque image** — bandeau rouge à l'écran,
  et le texte de l'erreur sur `stdout`, le canal même où sermo écrit
  `VAR="valeur"`. Un `Dummy()` ferme la pile proprement.

## [2.5.0] — 2026-09-14 — Quatre tags de plus

Version MINEURE : **quatre balises nouvelles** — `<toolbar>`, `<stack>`,
`<wizard>`, `<menubutton>` — sur les sept ports.

### Ajouté
- **`<toolbar>`** : une rangée qui se DIT barre d'outils. ⚠️ Pas de
  `GtkToolbar` : GTK 4 l'a **retiré**, GTK 3 le déprécie — une `GtkBox` avec la
  classe CSS « toolbar » donne le même rendu, le même code des deux côtés, et
  aucune API condamnée. Pas d'`elm_toolbar` non plus : il range des ITEMS, pas
  des widgets quelconques.
- **`<stack>`** : N pages, une seule visible — `<notebook>` sans les onglets.
  `page=` choisit l'étape initiale, `switcher="true"` ajoute une rangée de
  boutons. Export : l'index de la page visible.
- **`<wizard>`** : une suite d'étapes avec Précédent / Suivant / Terminer.
  ⚠️ **Composé, pas emprunté** : GTK 4 a retiré `GtkAssistant` et `QWizard` est
  une **fenêtre**, pas un conteneur. Chaque port l'assemble avec SON mécanisme
  de pages. « Terminer » joue l'`<action>` du tag et ne ferme rien de lui-même.
- **`<menubutton>`** : un menu LÀ OÙ ON EST, pas seulement en tête de fenêtre.
  Ses enfants sont des `<menuitem>` ordinaires. Export : le libellé du dernier
  élément choisi.
- **Quatre cas au banc de comportement** (33 à 36) : corpus 32 → **36 cas**.

### Corrigé
- ⛔ **Collision de noms avec le port gtk4.** Il avait DÉJÀ un `widget_stack.c`
  — un `GtkStack` natif qui exporte le NOM de la page — et le nouveau tag l'a
  écrasé avant qu'on s'en aperçoive. Restauré ; le tag commun s'appelle
  désormais `widget_stackpages_*` dans les sept ports.
- ⛔ **Deux règles `<stack>` dans le lexer.** L'ancienne était
  ombragée par la nouvelle — deux règles pour un même motif, c'est la première
  qui gagne. Retirée, avec la raison écrite sur place.
- **`<menubutton>` ne s'affichait pas sur gtk3** : `gtk_container_add()` sur un
  `GtkMenuButton` ne met rien (il a déjà son enfant, la flèche). `set_label`
  est la bonne porte.
- **Le `<wizard>` de gtk3 restait invisible** : une `GtkStack` ne choisit une
  page que parmi les enfants **montrés**, et le cœur ne montre l'arbre qu'à la
  fin. Trouvé en capture, pas au banc — l'export, lui, était juste.

### Ce que cela met au jour, et qui reste ouvert
- ⚠️ **`<stack>` existait déjà**… mais ne marchait que sur gtk4 : sur les six
  autres ports, le cœur neutre n'avait même pas de `case` — le tag s'analysait
  et ne produisait **rien**. **`<flowbox>`, `<overlay>` et `<revealer>` sont
  dans cet état**, aujourd'hui encore : un jeton dans la grammaire, une
  implémentation sur un seul port. Trois tags à porter ou à retirer.

## [2.4.0] — 2026-09-14 — Un nombre, une écriture

Version MINEURE : le **comportement d'export change** pour quatre tags —
`<hscale>`, `<vscale>`, `<spinbutton>` et `<progressbar>` — sur les sept ports.
Aucun tag nouveau. C'est la suite directe de 2.3.1 : la même maladie, le reste
de la famille.

### Changé — ce qu'un script recevait, et ce qu'il reçoit maintenant
- **Le nombre s'écrit avec un POINT, partout et toujours.** L'étalon écrivait
  par `g_snprintf("%.2f")`, qui suit la locale : sous `fr_FR` un `<hscale
  digits="2">` rendait « 2,50 », sous `LC_ALL=C` « 2.50 ». Même binaire, même
  script, deux sorties. Désormais `g_ascii_formatd` — vérifié sous `fr_FR`,
  `C` et `de_DE`.
- **`digits=` décide des décimales, sur les sept ports.** L'étalon l'honorait
  déjà ; les six autres l'ignoraient. Mesuré avant correction sur
  `<hscale digits="2"><default>2.5</default>` : l'étalon rendait « 2,50 » ;
  `qt6`, `efl1`, `sdl3` et `ncurses` rendaient « 2 » ; `fltk1` rendait
  « 2,5 ».
- **`<progressbar>` n'exporte RIEN**, comme l'étalon — c'est un afficheur, pas
  une saisie. Cinq ports rendaient « 50 ».
- **`<spinbutton>` sans `digits=` rend un entier.** `qt6` partait de DEUX
  décimales par défaut (« 4.25 » au lieu de « 4 ») ; les ports neutres
  rendaient « %g », qui ignore l'attribut.

### Corrigé
- **`qt6` perdait la partie décimale à la création** : `QSlider` ne connaît que
  des entiers, et le port posait `setValue((int)valeur)`. L'axe est désormais
  mis à l'échelle de 10^digits — `digits=` a enfin un effet à l'écran aussi.
  ⚠️ L'arrondi suit `nearbyint`, pas « +0.5 » : `printf` arrondit au pair le
  plus proche (« %.0f » de 2.5 rend 2), et l'étalon fait pareil.
- ⛔ **`fltk1` : deux types `SermoScale` distincts.** Le cœur route `<vscale>`
  vers `widget_hscale_create` mais son export vers
  `widget_vscale_envvar_construct` : l'objet est créé dans une unité de
  compilation et relu dans une autre. Avec une classe définie dans le namespace
  anonyme de CHAQUE fichier, le `dynamic_cast` échouait **en silence** et les
  décimales étaient perdues (`<vscale digits="1">` rendait « 4 » pour 3.5). Le
  type vit maintenant dans un en-tête partagé, `sermo_scale.h`.
- **`efl1`** rangeait sa valeur sans décimales : `digits` voyage désormais dans
  les données de l'objet Evas — il doit suivre l'OBJET, puisque création et
  export vivent dans deux fichiers différents.

### Ajouté
- **Un cas au banc de comportement** (32-echelles-decimales) : corpus 31 →
  **32 cas**. Il fixe les six valeurs ensemble, avec et sans `digits=`.

## [2.3.1] — 2026-09-14 — La valeur qui dépendait de la machine

Version CORRECTIVE : aucun tag nouveau. `<levelbar>` et `<drawingarea>`
rendaient une valeur différente d'un port à l'autre — et l'étalon lui-même
changeait de réponse selon la LOCALE de la machine.

### Corrigé
- **L'étalon exportait un nombre à la locale.** `g_strdup_printf("%g", 0.5)`
  écrit « 0,5 » sous `fr_FR` et « 0.5 » sous `LC_ALL=C` : même binaire, même
  script, deux sorties. Un script shell qui compare « 0.5 » ne reconnaissait
  plus rien selon la machine. `g_ascii_formatd` partout — c'est la règle de
  `g_ascii_strtod` appliquée à l'**écriture**. Vérifié sous `fr_FR`, `C` et
  `de_DE` : la sortie ne bouge plus.
- **`<levelbar>` était muet sur quatre ports** (`qt6`, `efl1`, `sdl3`,
  `ncurses`) : les widgets étaient portés, mais le répartiteur d'export ne les
  appelait pas — ils tombaient dans le `default:`. `efl1` portait même une note
  disant que c'était voulu ; c'était honnête et c'était faux comme politique.
- **`<levelbar>` rendait n'importe quoi ailleurs** : `fltk1` tronquait à
  l'entier (« 0 » pour 0.5) *et* lisait la valeur avec `atof`, qui rend ZÉRO
  sous une locale française ; `qt6` exportait la **fraction** interne de sa
  barre (0.005) au lieu de la valeur écrite dans le script ; `efl1` rendait
  « 0.500 » là où l'étalon rend « 0.5 ».
- **`<drawingarea>` bavardait** : `gtk4` rendait ses dimensions (« 40:20 »),
  `sdl3`/`ncurses` rendaient « canvas ». L'étalon rend une chaîne vide.
- ⛔ **`<progressbar>` faisait ABORTER le port fltk1** quand il n'avait aucun
  attribut de balise : `get_tag_attribute()` asserte que `attr` n'est pas NUL.
  Le tag le plus banal qui soit, et le programme s'arrêtait.
- **Seize `atof` de plus dans fltk1** (`hscale`, `vscale`, `spinbutton`,
  `progressbar`, `timer`) : même piège de locale, remplacés par
  `g_ascii_strtod`.

### Changé
- ⚠️ **La garde des fonctions interdites ne regardait pas le C++.** Elle
  parcourait `*.c` et `*.h` seulement — or `qt6` et `fltk1` ont TOUTE leur
  couche widget en `.cpp`. Elle annonçait « aucun appel interdit » sans avoir
  ouvert les fichiers. Elle prend désormais `*.cpp`, `*.cc` et `*.hpp` — et
  elle a immédiatement trouvé les seize `atof` ci-dessus.
- **Un cas au banc de comportement** (31-levelbar-drawingarea) : corpus 30 →
  **31 cas**. Il fixe les deux valeurs ensemble, ce qui garde aussi contre
  l'interversion des deux types corrigée le 2026-09-13.

## [2.3.0] — 2026-09-14 — La poignée

Version MINEURE : **une balise nouvelle**, `<paned>`, rétro-compatible.
Les deux conteneurs prévus sont livrés.

### Ajouté
- **`<paned>`, sur les sept ports.** Deux zones et une poignée que
  l'**utilisateur** déplace : `<hbox>` fige le partage à l'écriture du script,
  `<paned>` le laisse bouger. Attributs : `orientation` (horizontal par défaut
  | vertical), `position` (pixels ou `%`), `resizable`.
  ⚠️ **Exactement deux enfants** ; un troisième est **refusé avec un message**,
  jamais avalé en silence — c'est le défaut qu'avait `<eventbox>`.
- Par port : `GtkPaned` (gtk3, gtk4), `QSplitter` (qt6), `Fl_Tile` (fltk1),
  `elm_panes` (efl1), poignée glissable fabriquée à l'`InvisibleButton` (sdl3),
  frontière déplaçable aux flèches (ncurses).
- **Un cas au banc de comportement** (30-paned) : corpus 29 → **30 cas**.
- `<paned>` rejoint la liste des enfants extensibles des boîtes (gtk3, gtk4,
  efl1) : une poignée sans place à partager ne sert à rien.

### Corrigé
- ⛔ **Le contenu d'un `<edit>` était lu au mauvais endroit de l'union**, sur
  le port `ncurses` : `state.text.content` est un POINTEUR de tas,
  `state.entry.buf` un tableau de 1 024 octets **au même emplacement**. Lire
  `entry.buf` rendait les octets du pointeur puis lisait au-delà jusqu'au
  premier zéro — **débordement de lecture**. Mesuré : `value="��jU"` au lieu du
  texte. Pire encore, la saisie ÉCRIVAIT dans `entry.buf`, écrasant le pointeur
  (fuite, puis `free()` sur un pointeur fabriqué). Lecture et écriture passent
  désormais par `state.text`.

## [2.2.0] — 2026-09-13 — Une grille, enfin

Version MINEURE : **une balise nouvelle**, `<grid>`, rétro-compatible — aucun
script existant ne change de rendu.

### Ajouté
- **`<grid columns="N">`, sur les sept ports.** Les enfants se rangent en flot
  (ordre du document, retour à la ligne tous les N) et les colonnes sont
  **alignées d'une rangée à l'autre**. Jusqu'ici le langage avait 62 types de
  widgets et **deux** conteneurs de disposition : un formulaire s'écrivait en
  empilant des `<hbox>` dans une `<vbox>`, et chaque rangée se largeur-ajustait
  toute seule. Attributs : `columns`, `row-spacing`, `column-spacing`,
  `homogeneous` ; `space-expand`/`space-fill` par enfant.
  ⚠️ `<grid>` n'est pas `<table>` : `<table>` est la liste à colonnes des
  données, héritée de gtkdialog.
- Par port : `gtk_grid_attach` (gtk3, gtk4), `QGridLayout` (qt6), `Fl_Grid`
  (fltk1, nouveau en FLTK 1.4), boîtes alignées à la main (efl1),
  `ImGui::BeginTable` (sdl3), colonnes de largeur égale (ncurses).
- **Deux cas au banc de comportement** (28-grid, 29-grid-flot) : le corpus
  passe de 27 à **29 cas**. Écrits AVANT le code, `.attendu` fabriqués par
  l'étalon gtk3.

### Corrigé
- **fltk1 intervertissait `<levelbar>` et `<drawingarea>`.** Sa copie locale de
  `automaton.h` donnait 0xBE à DRAWINGAREA et 0xBF à LEVELBAR — l'inverse du
  cœur, qui crée les widgets avec SES valeurs. Mesuré : l'étalon rend
  `LB="0,5" DA=""`, fltk1 rendait `LB="" DA="0"`, les deux valeurs croisées.
  Même famille que le bogue des deux énums de la variante GTK4 (corrigé le
  2026-09-09). ⛔ Une copie locale de `automaton.h` ne renumérote JAMAIS.
- **L'installation des en-têtes de la variante GTK4 sautait silencieusement.**
  `file(INSTALL)` compare les HORODATAGES, pas le contenu : `include/` étant
  installé juste avant avec les mêmes noms, un `automaton.h` de `src-gtk4/`
  plus ancien était ignoré — et le backend gtk4 compilait contre l'énum de
  l'étalon. Symptômes observés : `<filechooser>` rendait une date,
  `<password>` rendait « 1 », `<calendar>` rendait vide. Le `CMakeLists.txt`
  du cœur efface désormais nommément les en-têtes que `src-gtk4/` va fournir.

## [2.1.1] — 2026-09-13 — Les tags qui faisaient semblant

Version CORRECTIVE : aucun tag nouveau, aucun changement du langage XML — on
**rend vrai** ce qui était annoncé. Trois backends portaient un fichier
`widget_stubs.c` : le tag était accepté, affichait un avertissement, et ne
faisait rien. Deux autres (`qt6`, `fltk1`) n'avaient pas de fichier de stubs
mais le même trou, **invisible faute de banc**. Trois cas d'épreuve ont été
ajoutés (25-eventbox, 26-linkbutton, 27-pulse) : ils ont mesuré l'écart avant
la correction, ils le gardent après.

### Corrigé
- **`<eventbox>` perdait son contenu.** Sur `efl1`, `sdl3` et `ncurses`, le
  stub ne dépilait pas la pile : l'enfant emballé disparaissait purement et
  simplement (mesuré : le `<text>` d'un eventbox n'apparaissait plus dans la
  sortie). Sur `fltk1`, seul le PREMIER enfant était repris, et il était écrasé
  à 100 × 30 — un `<frame>` emballé sortait de l'écran. Les quatre ports
  enveloppent désormais leur contenu comme une `<vbox>`.
- **`<linkbutton>` n'exportait pas son URI.** Cinq ports sur sept rendaient
  `LB=""` là où l'étalon gtk3 rend l'adresse : trois par stub, `qt6` en
  exportant le LIBELLÉ affiché au lieu de l'URI (et en la lisant dans `<input>`
  au lieu de `<default>`), `fltk1` en ne lisant jamais l'URI et en ne faisant
  rien au clic.
- **`<pulse>` n'exportait pas `pulse`.** Même compte : cinq ports rendaient une
  chaîne vide. `qt6` routait son export vers celui du `<spinner>` ; `fltk1`
  n'affichait qu'une étiquette, sans barre.
- **`<image>` exportait une chaîne vide** sur `efl1`, `sdl3` et `ncurses` : le
  répartiteur d'export court-circuitait le widget réel, pourtant présent.
  L'export rend désormais le **nom d'icône**, comme l'étalon gtk3.

### Ajouté
- **`<filechooser>` choisit vraiment un fichier.** `sdl3` ouvre le **sélecteur
  natif du système** via `SDL_ShowOpenFileDialog` / `SDL_ShowSaveFileDialog` /
  `SDL_ShowOpenFolderDialog` (portail XDG sous Wayland) — API SDL 3.2, aucune
  dépendance ajoutée. `efl1` ouvre `elm_fileselector_button`. `ncurses` ouvre un
  **navigateur de fichiers en terminal** (flèches, `..`, `h` pour les fichiers
  cachés, Échap pour renoncer). Attribut de balise `action` : `open` (défaut),
  `save`, `select-folder`.
- **`<pulse>` s'anime** partout : `elm_progressbar` en mode pulse (efl1),
  `ImGui::ProgressBar` à fraction négative (sdl3), bloc qui va et vient dessiné
  à la main (fltk1, ncurses).
- **`<linkbutton>` ouvre vraiment le lien** : `SDL_OpenURL` (sdl3), `xdg-open`
  lancé **sans shell** (fork + execlp, URI en `argv[1]`) pour `ncurses`, `efl1`
  et `fltk1` — une URL
  de requête contient couramment un `&`, et passer par `/bin/sh` rouvrirait une
  injection. Une URI commençant par `-` est refusée.
- **Trois cas au banc de comportement** (25 à 27) : le corpus passe de 24 à
  **27 cas**, rejoués sur les sept ports.

### Retiré
- Les fichiers `widget_stubs.c` des trois backends qui en portaient un. Le
  créateur de `<menu>`, qui y vivait sans être un stub, rejoint
  `widget_menubar.c`.

## [2.1.0] — 2026-09-12 — La maison mise en ordre

Version MINEURE : ajouts rétro-compatibles, aucun changement du contrat
cœur↔backend ni du langage XML.

### Ajouté
- `contract/` : l'en-tête `sermo-contract.h` (MIT) est **dans le dépôt**.

### Corrigé
- **Un clone ne compilait pas.** Six backends incluaient `sermo-contract.h`
  depuis `../../sermo-contract`, un dépôt voisin absent de tout clone. Corrigé
  en rapatriant l'en-tête ; sa licence MIT est reproduite dans
  `contract/LICENSE.MIT`.
- **`qt6` délesté de 9 198 lignes mortes** : neuf sources du moteur d'amont
  présentes dans son `src/` et **jamais compilées** (le cœur vient de
  `libsermocore`). Il rejoint le niveau de ses voisins.
- **Trois octets NUL** dans des `dialog_state.h` rendaient ces en-têtes binaires
  pour git — aucun diff lisible. Retirés.
- En-têtes de fichiers : 216 se présentaient sous un autre nom que le leur
  (`sdl3dialog 1.0.0`, `SDL3/ImGui` dans le port ncurses…). Trace du chemin de
  fabrication, corrigée.

### Propriété et provenance
- **602 fichiers** portaient une licence sans dire à qui ils appartenaient. Ils
  portent désormais un copyright. **Zéro orphelin** sur les cinq ports non-GTK.
- **Provenance mesurée**, plus seulement affirmée : comparaison fichier par
  fichier contre l'archive d'amont `gtkdialog 0.8.3` (GTK2 uniquement, d'où le
  fait que la couche de rendu des cinq ports non-GTK est nécessairement neuve).
  Table dans `LICENCES.md`.
- `gtk3` a un **second amont** consigné : l'ancrage Wayland `layer-shell` vient
  de la lignée reprise après Pere — copyrights Dima Krasner et Mick Amadio,
  conservés.

## [2.0.0] — 2026-09-09 — Édition modulaire

Première version de l'édition modulaire (non publiée). Elle est faite pour
remplacer la lignée monolithique 1.x. Le bump MAJEUR tient au **changement du
contrat de frontière cœur↔backend** (`sermo_backend.h`) : un backend de la lignée
monolithique ne se lie plus au nouveau cœur. Le **langage XML reste
rétro-compatible** : les scripts gtkdialog / sermo 1.x restent valides.

### Ajouté
- **7e backend `ncurses`** (terminal, le plus léger) : TUI, chemin headless,
  parité comportement 24/24 + XML 55/55 ; réglage `SERMO_NCURSES_THEME`
  (clair|sombre|bleu|gris) et occultation des images/icônes.
- **Thème clair/sombre par backend**, piloté par `SERMO_DARK`
  (`sermo_desktop_is_dark()` dans le cœur).
- Banc `tests/run_examples.sh` : ouvre réellement les 210 exemples contre un
  binaire donné (au-delà du parse et des 24 cas de comportement).

### Modifié
- **Phase 3** : le contrat cœur↔backend est renommé `qt6_*` →
  **`sermo_be_*`** (le cœur ne nomme plus aucun toolkit ; boucle =
  `sermo_be_run_loop`).
- **Version unifiée à 2.0.0** pour le cœur et les sept backends livrés ensemble.

## [1.1.1] — Modularisation (Phase 1)

L'édition modulaire sépare le sermo monolithique en un **cœur** unique
(`libsermocore`) et des **backends de rendu** autonomes, un par toolkit. Le
langage XML et le comportement observable restent identiques à sermo 1.1.x.

### Ajouté

- **`libsermocore`** : cœur syntaxique (lexer/parser Flex/Bison) + exécution
  durcie (`safe_system`/`safe_popen`), variables, actions, automate — **sans
  aucune dépendance graphique** dans la variante neutre.
- **Trois variantes de build du cœur** depuis une source largement unifiée :
  neutre (shim + stubs, familles qt6/fltk1/efl1/sdl3/ncurses), `SERMOCORE_GLIB` (vraie
  GLib/GTK 3), `SERMOCORE_GTK4` (fichiers cœur réécrits de gtk4sermo).
- **Sept backends** consommant le cœur via pkg-config (`sermocore.pc`) :
  `sermo-backend-{gtk3,gtk4,qt6,fltk1,efl1,sdl3,ncurses}`.
- **Contrat de frontière** `sermo_backend.h` : hook
  `sermo_backend_toolkit_init()` remplaçant l'appel `gtk_init` en dur.
- **Packaging séparé** : `sermo-core-dev` (statique + en-têtes + `.pc`, ne dépend
  que de libc6) et un `sermo-backend-<t>` par toolkit, aux dépendances
  **disjointes** (dérivées de `ldd` → `dpkg -S`). Alias `sermo` via
  `update-alternatives` ; commande `gtkdialog` via le paquet séparé
  `sermo-gtkdialog` (lien → gtk3sermo ; Conflicts/Replaces/Provides `gtkdialog,
  gtk3dialog, haplo-dialog` pour éviter le conflit de fichier avec le gtkdialog
  original et le `gtk3dialog` de BunsenLabs).

### Modifié

- Le bridge d'attributs GObject (`try_set_property` + `widget_set_tag_attributes`)
  **sort du cœur** vers chaque backend (`tag_set_property.c`), le cœur ne gardant
  que les helpers indépendants du toolkit.
- `main()` vit désormais dans le cœur (`gtkdialog.c`) et rappelle le hook d'init
  du backend.

### Corrigé

- **efl1** : rognage du pied de page (fenêtre figée) → `default-width/height`
  traités comme **minimums**, la fenêtre grandit au contenu.
- **efl1** : `calendar` renvoyait la date à J-1 (round-trip `time_t` d'`elm_calendar`
  cassé à travers les saisons heure d'été/hiver) → date canonique gardée hors du
  round-trip. efl1 repassé 24/24.
- **gtk4** : 3 écarts de valeur (`05-filechooser`→date, `11-infobar`→type,
  `13-password`→`1`) dus à **deux énums `WIDGET_*` distincts** dans la variante
  `SERMOCORE_GTK4` : le parser généré voyait l'`automaton.h` de l'étalon tandis
  que les fichiers cœur de gtk4sermo voyaient le leur (bloc 0xB4–0xC3 réordonné).
  `GTK4SRC` placé en tête du chemin d'inclusion → un seul énum. gtk4 repassé 24/24.
- **qt6** : icônes de boutons absentes sous Xvfb nu → repli `sermo_icon_lookup`
  quand `QIcon::fromTheme` échoue faute de thème de plateforme.
- **Thème système** : détection partagée `sermo_desktop_is_dark()`
  (`SERMO_DARK` → `GTK_THEME` → `settings.ini` → xsettings ; clair par défaut) ;
  chaque port suit le thème du système en cours. efl1 reste sombre par défaut.

### État des ports (Phase 1)

| Port | Sur `libsermocore` | XML · comportement · garde |
|---|---|---|
| qt6, gtk3, fltk1, efl1, sdl3 | oui | 55/55 · 24/24 · 4/4 |
| gtk4 | oui (variante dédiée) | 55/55 · 24/24 · 4/4 |
| ncurses (terminal) | oui (variante neutre) | 55/55 · 24/24 · source (durcissement/SPDX) |

**Les sept ports à parité complète (24/24)** — six en GUI, ncurses en terminal
(banc comportement rejoué en mode batch headless). gtk4 tourne sur la variante
`SERMOCORE_GTK4` (GTK 4 a retiré `gtk_main`/`gtk_socket`/l'ancien modèle
d'évènements). Deux bugs résiduels corrigés (voir *Corrigé* ci-dessus) :
calendar efl1 à J-1, et 3 écarts gtk4 dus à un mélange d'énums `WIDGET_*`.

### Connu / à venir

- **Part 3** : généraliser les ponts `qt6_*` → `sermo_be_*`, sortir la
  boucle d'évènements côté backend. Cela permettra de remettre gtk4 sur la source
  unifiée, une `.so` partagée propre, puis un cloisonnement de processus (IPC).

---

## Historique amont

Cette édition modulaire reprend la lignée **sermo** (elle-même issue de **gtkdialog**,
GPL-2.0-or-later). L'historique des versions monolithiques de sermo
(1.0.0 → 1.1.x : 43+ widgets, durcissement `safe_system`, échappement de sortie,
unification du lexer/parser sur l'étalon gtk3sermo) est conservé dans les dépôts
sermo d'origine. Cette édition modulaire en repart au niveau fonctionnel 1.1.1.
