# TODO — sermo

État : la 3.4.0 est datée du 2026-12-30 : rendus facultatifs des jauges par un
paquet facultatif, nombres, logo de fenêtre (voir
[CHANGELOG.md](CHANGELOG.md)). La 3.3.0 (2026-11-18) avait apporté l'audit
complet et les sept ports sans GTK au niveau de l'étalon gtk3. La 3.2.0
(2026-11-04) avait apporté le pilotage d'un drone ArduPilot Copter sous liste
blanche, la caméra et le schéma du langage XML. Neuf backends sur
`libsermocore`, empaquetage séparé. Reste ci-dessous.

## Rendus des jauges (faits en 3.4.0), ce qui reste

- [x] **`render="gauge"`, `"trend"`, `"ring"`, `"shape"`** sur huit ports, par
      le paquet facultatif `libsermo-rendus1` (3.4.0).
- [ ] **efl1 : garde du redessin à l'écran.** La capture d'une fenêtre EFL sous
      écran virtuel est noire : la courbe et les échos après `refresh` ne sont
      pas mesurés par une garde sur ce port (vus à l'œil sur un vrai bureau le
      2026-12-27).
- [ ] **Windows** : les rendus n'y sont pas portés (barres ordinaires).
- [ ] **html** : pas de courbe ni d'échos — une page ne reçoit aucun `refresh`.
- [ ] **qt6 : fond d'un rendu dans un cadre.** Trois niveaux sur 255 d'écart
      avec le fond du cadre, sous le seuil de la garde ; laissé.
- [ ] **lvgl sous Wayland** : pas d'icône de fenêtre (le logo incorporé est
      posé par un chemin propre à X11).
- [ ] **Fuzz** : seul le fuzzeur de repli a tourné (afl n'est pas installé sur
      le poste du mainteneur).
- [ ] **Barre ordinaire à borne négative** (gtk3, gtk4) : GtkLevelBar refuse
      une borne sous zéro, le remplissage de la barre est alors faux. Hérité
      de GTK ; la valeur rendue est juste, et les rendus `render` dessinent
      juste depuis la 3.4.0.
- [ ] **Étendue démesurée** : le repli n'est pas le même partout (barre sur
      gtk3, cadre vide sur gtk4 et qt6). Aucun plantage.
- [ ] **Forme libre** (gtk3, gtk4) : une valeur illisible efface les échos
      déjà tracés. Lu dans le code, pas reproduit.
- [ ] **`rendu-oscilloscope.c`** est construit dans la bibliothèque mais
      sermo ne s'en sert pas.
- [ ] **sdl3, dans l'arbre de construction seulement** : le binaire porte un
      chemin de recherche qui finit par « : » (le dossier courant). Les
      paquets n'en portent aucun.

## Trouvés pendant la 3.4.0, corrigés avant sa sortie

- [x] **`<calendar day= month= year=>` dépendait du jour du lancement (29/12).**
      Trouvé en préparant la publication un 29 : le cas 91 passait le 28.
      Les neuf ports, depuis la 3.3.0. `tests/garde_calendrier_jour.sh`.
- [x] **Repli sur la bibliothèque d'un autre logiciel, supprimé (28/12).**
      Sans son paquet de rendus, sermo prenait une `libmetron-rendu.so.0`
      installée par Metron. Il ne charge plus que la sienne, par chemin
      complet.
- [x] **Relecture indépendante du code des rendus (28/12).** Quatre défauts
      corrigés : arc d'une jauge à étendue négative sur gtk3 et gtk4, valeur
      hors étendue ramenée à la borne sur efl1, variable non initialisée sur
      gtk4, étendue démesurée. Cas 103 et `tests/garde_jauge_etendue.sh`.
- [x] **La nouveauté n'était pas installable.** Les rendus demandaient une
      bibliothèque d'un autre projet, publiée nulle part. Elle est maintenant
      dans sermo (`libsermocore/rendus/metron/`, GPL-2.0-or-later) et livrée
      par le paquet `libsermo-rendus1`.

- [x] **efl1 : échelles hors de 0 à 100.** `range-min` et `range-max` étaient
      ignorés ; la valeur rendue était fausse.
- [x] **qt6 : grandes étendues d'une échelle** (valeur fausse) ; **sdl3 :
      étendue énorme** (arrêt sur une assertion).
- [x] **qt6 : erreur de segmentation à la sortie** après `closewindow:` de la
      seule fenêtre.
- [x] **Lanceur de comportement** : un cas dont le programme sort en erreur
      est refusé, quelles que soient les valeurs affichées.

## Pilotage de drone (fait en 3.2.0, reste expérimental)

- [x] **Piloter un drone** : armer, décoller, changer de mode, aller à un
      point, désarmer (3.2.0).
- [ ] **Essai en vol réel** : jusqu'ici ArduPilot Copter simulé (SITL) et le
      faux drone des bancs seulement. Tant qu'il manque, le pilotage reste marqué expérimental
      partout (README, manuel, site).

## Reporté de la 3.2.0

- [ ] **Vidéo intégrée, suite** : gtk3 l'affiche dans le dialogue sous X11
      (3.1.1) et sous Wayland (3.2.0), qt6 sous X11 (3.2.0) ; ailleurs (autres
      ports, qt6 sous Wayland), elle reste dans la fenêtre de mpv.
- [ ] **Lecteur son et vidéo sous Wayland** : l'incrustation gtk3 a été
      mesurée sous Wayland (sway, 3.2.0). Le 2026-11-17, le lecteur seul
      (`sermo-cible-media`, vrai mpv 0.41 dans sa cage) a été essayé dans un
      sway sans écran, sans X11 : lire, pause, aller, arrêter passent, image
      vue dans la fenêtre de mpv — après correction (mpv mourait sans
      `DISPLAY`, voir le journal 3.3.0). Reste : aucun banc ne le rejoue, et
      rien n'a été essayé dans une vraie session Wayland (GNOME, KDE) ni
      depuis un dialogue des ports autres que gtk3.
- [ ] **Console lvgl en mode graphique** : à essayer sur une vraie console.

## Court terme

- [ ] **Échec d'allocation dans les ports à `WidgetNode`** (sdl3, lvgl,
      ncurses, html) : mesuré le 2026-11-16 sur html et ncurses, construits à
      part sous ASan et UBSan, en faisant échouer tour à tour chacune des
      allocations du port (259 et 230) sur un dialogue à listes, `<tree>`,
      `<table>`, `append:`, `save:`, `refresh:`. Le dialogue s'arrête dans
      deux cas sur trois : soit par l'arrêt voulu « out of memory » (70 fois),
      soit sur un pointeur nul non testé (`g_list_append` du shim surtout,
      `widget_node_new` non vérifié à la création des widgets, `g_strsplit`,
      `sermo_be_widget_rows`). Aucune écriture hors tampon ni relecture de
      mémoire libérée : c'est un arrêt, pas une corruption — ce que fait
      aussi GLib sur les ports GTK. À faire si on veut un arrêt propre
      partout : tester ces quatre points d'entrée. sdl3 et lvgl partagent ce
      code mais n'ont pas été instrumentés.
Trouvé le 2026-09-16 par les bancs réparés (`ci/bancs.sh`), **ouvert** :

- [ ] **Écran virtuel parfois injoignable dans les bancs** (vu le 2026-09-30) : `xvfb-run -a`
      tient l'écran pour bon dès que Xvfb vit ; le port lancé trop tôt s'arrête
      (« could not connect to display », qt6 en 200 ms sur la CI de GitLab). Pris d'abord
      pour un défaut d'efl1. `run_examples.sh` et `garde_clic_widgets.sh` attendent que
      l'écran réponde et refont l'essai une fois, en le disant (« refait »). Vu ensuite sur
      GitLab : 3 refaits sur gtk3, dont un injoignable DEUX fois. Depuis le 2026-10-01,
      `ci/bancs.sh` passe par `tests/outils/xvfb-run` (Xvfb `-displayfd`, éteint et attendu).
      Cause exacte jamais reproduite : fermer ce point quand plusieurs pipelines
      seront verts sans « refait ». Cause trouvée le 2026-10-14
      (`tests/outils/xvfb-run`) : lancé sans `-noreset`, Xvfb se réinitialise au
      départ de son dernier client et refuse les connexions pendant ce temps ;
      les bancs le lancent désormais avec `-noreset`. Reste à voir les pipelines.
- [ ] **Faux « syntax error » à l'arrêt, avec `--program`** : efl1 arrêté par
      SIGTERM (et il sort alors en code 1) écrit `Error in line 1, near token
      '<window>': syntax error` — le cœur relance l'analyse d'un texte déjà
      consommé. Rien avec `--file` ; rien sur gtk3, gtk4, qt6, fltk1, sdl3, lvgl
      (rejoué le 2026-11-02 sur master et sur les binaires 3.1.2-2). Le cas qt6
      « privé de son serveur X » noté en 2.7.1 n'existe plus : qt6 s'arrête en
      code 134 (abort) sur un message de Qt, sans « syntax error ». Trouvé en
      route : sdl3 privé de son serveur X sort en **code 0** avec `EXIT="abort"`
      et un seul message SDL (un script ne voit pas l'échec) ; arrêté par SIGTERM
      il écrit aussi `EXIT="abort"`. Sa fenêtre fait toujours 800 px de large.
      Rejoué le 2026-11-16 sur la 3.3.0 : efl1 arrêté par SIGTERM avec
      `--program` n'écrit plus « syntax error », seulement `EXIT="abort"`. Le
      reste du point (sdl3) n'a pas été rejoué.
- [x] **`<notebook>` : l'`<input>` lu au premier passage ne change pas de page
      sur gtk3sermo** (mesuré le 2026-10-13 : `echo 1` à l'ouverture laisse la
      page 0 ; aux `refresh` suivants la page suit). gtk4sermo change bien de
      page. **Tranché par SC le 2026-10-18 : défaut de GTK 3, corrigé** —
      gtk3 retient la page et la pose à l'affichage ; les sept autres ports
      posent la page lue, `page="…"` l'emporte au premier passage (règle de
      gtk4, mesurée). Cas 78 : NB2 à NB4.
- [x] **CET sans effet à l'exécution** : les notes IBT/SHSTK sont forcées au
      lien (`-Wl,-z,ibt -Wl,-z,shstk`), mais ni la glibc ni les bibliothèques des
      toolkits de Debian testing n'en portent (mesuré au `readelf`). Dit dans
      SECURITY.md le 2026-09-17 ; rien de plus à faire côté sermo tant que la
      distribution ne porte pas ces notes.

Trouvé le 2026-09-17 en préparant les paquets Debian, **ouvert** — écarts à
l'étalon gtk3sermo mesurés (ou lus, quand c'est dit) pendant la réparation de
`<input>`, laissés hors de la 2.7.1 :

- [ ] **Attributs GTK « libres » que les sept autres ports ignorent** (rendu par
      `tests/garde_schema.sh`, 2026-11-04) : les exemples du dépôt posent 15
      attributs@widget que seuls gtk3 et gtk4 appliquent (toute propriété
      GObject passe par `tag_set_property.c`), et qu'aucun autre port ne lit —
      sur ces ports, l'attribut est muet, sans avertissement. Par poids :
      `editable@edit` (25 fichiers), `draw-value@hscale` (22), `column-spacing@grid`
      et `row-spacing@grid` (9), `editable@entry` (5), `accel@menuitem` (2),
      `width-chars@entry` (2), et un fichier chacun : `decorated@window`,
      `digits@levelbar`, `draw-value@vscale`, `icon-name@window`, `rules-hint@tree`,
      `text@progressbar`, `tooltip-text@eventbox`, `tooltip-text@spinbutton`.
      À trancher par attribut : le lire sur les autres ports (`editable`,
      `draw-value`, `*-spacing`, `width-chars` ont un sens partout), ou le dire
      « gtk seulement » dans le manuel. La garde en tient la liste à jour, elle
      ne fait pas échouer.
- [ ] **`auto-refresh`** (surveillance d'un `<input file>`) ne vit que sur gtk3 et
      gtk4 (GFileMonitor de la vraie GLib) : les sept autres ports (qt6, fltk1,
      efl1, sdl3, lvgl, ncurses, html) ne relisent pas le fichier — seuls les
      widgets de gtk3 et gtk4 appellent `widget_file_monitor_try_create()`
      (relu le 2026-10-11 ; rejoué le 2026-11-02 sur les sept ports graphiques,
      master et binaires 3.1.2-2 : `E="nouveau"` sur gtk3 et gtk4 seulement). Non documenté dans les manuels ; deux exemples
      l'emploient.
- [x] **Sélection initiale de `<list>`, `<tree>`, `<table>`** : chez l'étalon, la
      1re rangée ne ressort que si le widget a le focus clavier (1er widget
      focalisable de la fenêtre) ; les autres ports la sélectionnaient toujours.
      **Fermé en 2.8.2** (2026-10-11) : le cœur dit à chaque port si le widget
      prend le focus (`libsermocore/src/sermo_focus.c`, `sermo_focus_initial()`,
      appelé par les huit ports autres que gtk3) ; `examples/metiers/verifie.sh`,
      0 écart sur les neuf ports. Reste à revoir [NON VÉRIFIÉ] : après
      `refresh:`, l'étalon ne sélectionne plus rien ; efl1 gardait la 1re rangée.
- [ ] **Plusieurs `<input>` sur un widget** : l'étalon les lit toutes, dans
      l'ordre ; les ports sans GTK ne lisent que la première reconnue.
- [ ] **`<item>` et `<input>` mêlés** : l'étalon charge `<input>` d'abord ; qt6,
      fltk1 et efl1 (list, table) mettent les `<item>` d'abord. (L'étalon triait
      aussi `<table>` sur sa 1re colonne dès la création : plus depuis la 2.8.2,
      le tri n'a lieu qu'en `auto-sort`, `sermo-backend-gtk3/src/widget_table.c`.)
- [ ] **`<edit>` avec `<default>` et `<input>`** : l'étalon garde `<default>` au
      démarrage ; qt6, fltk1 et efl1 gardent `<input>` (sdl3 et ncurses suivent
      l'étalon).
- [ ] **`<comboboxentry>`** : `<default>` est rendu sur les neuf ports depuis la
      3.3.0 (cas 92 ; absent de la liste, il reste le texte du widget — sans
      champ de saisie sur fltk1, efl1, sdl3, lvgl, ncurses et html, où il n'est
      affiché que par sdl3). Saisie au clavier rejouée le 2026-11-16 avec de
      vraies frappes (xdotool, xfwm4) : le texte tapé est rendu sur gtk3, gtk4
      et qt6 ; fltk1 (Fl_Choice) et efl1 (hoversel) n'ont pas de champ, le
      texte tapé y est perdu, comme sur lvgl. Le cas 23 passe par hasard. FLTK
      fusionne deux éléments de même libellé dans `<comboboxtext>`.
- [x] **`<action>` d'une liste déroulante hors GTK** (`<comboboxtext>`,
      `<comboboxentry>`) : corrigé en 3.3.0 sur qt6, fltk1, efl1, sdl3, lvgl,
      ncurses et html, selon la règle de l'étalon (cas 95 : rien au démarrage ;
      `refresh:`, `clear:` et `removeselected:` jouent l'action si le texte du
      widget change). Le choix par l'utilisateur a été essayé à la main le
      2026-11-16 (xdotool sous Xvfb pour les sept ports à fenêtre, pseudo-
      terminal pour ncurses) : l'action joue partout. Aucun banc ne rejoue ce
      choix : le banc de clic ne regarde que la survie. html n'a pas de choix
      interactif (formulaire rendu d'un coup). Levé : sur qt6 un
      `<comboboxtext>` avait un champ de saisie que l'étalon n'a pas ; il
      n'en a plus (3.3.0, seul `<comboboxentry>` est éditable ; frappe essayée
      au clavier sur qt6 et gtk3 : même valeur, aucune action).
- [ ] **`<input>` brut restant** : `<terminal>` des ports sans GTK (non promis),
      `<pixmap>` d'efl1 (« file:… » passé tel quel), et, lu dans le code de qt6
      [NON VÉRIFIÉ] : `<image>`/`<button>` comparent « file: » en tenant compte de
      la casse alors que le cœur stocke « File: », `<linkbutton>` prend la valeur
      brute pour adresse. qt6 : `<checkbox>` suit `refresh:` d'un `<input>` ET
      `activate:` (rejoué le 2026-11-02 sur master et sur les binaires 3.1.2-2,
      `CB="true"` sur les sept ports graphiques) — l'écart noté en 2.7.1 est clos.
- [ ] **Actions des widgets à bascule, ce qui reste** : depuis les cas 62 à 67,
      la case à cocher, le bouton radio, le bouton à bascule et l'interrupteur
      jouent leurs actions sur les neuf ports (« if true »/« if false » compris,
      au clic et par `activate:`). L'interrupteur ne les jouait sur AUCUN port,
      l'étalon compris : seul `signal="changed"` passait (corrigé dans les deux
      cœurs GTK). `condition=` est lu par les neuf ports depuis les cas 68 et 69.
      L'ordre entre le radio décoché et le radio choisi est celui de GTK sur les
      neuf ports (le décoché d'abord, cas 72). Reste : les commandes des menus
      (rangées en chaîne) perdent leur `condition=` (lu dans
      action_avec_fonction() [NON VÉRIFIÉ]).
      Avec `condition=` derrière « if true »/« if false », il faut désormais le
      préfixe ET la condition, partout, l'étalon compris (cas 69) : l'étalon
      laissait la condition seule décider.
- [x] **Deuxième fenêtre aux noms de variables déjà pris** (`launch:`) : le cœur
      l'enregistre sous « NOM__W<id> » et l'initialise désormais elle, pas son
      homonyme de la première fenêtre (`<default>` et `<input>` mesurés sur les
      neuf ports, banc « fenêtres homonymes », 2026-11-15). Une action jouée
      dans la seconde fenêtre vise sa propre variable (`refresh:NOM`, `$NOM`),
      cas 02 du même banc.
- [ ] **Widgets numériques** de fltk1 : `<input>` lu à la création seulement, pas
      relu par `refresh:`.
- [ ] **`<entry>` sur une seule ligne très longue** (mesuré le 2026-09-24 sur les
      binaires 2.7.3, `<input>yes | tr -d '\n'</input>`, limite 20 000 octets) :
      l'étalon ne garde que les 511 premiers octets (il lit une ligne de 512), gtk4
      aussi ; sdl3 et ncurses lisent tout, puis gardent 1 023 octets ; qt6, fltk1 et
      efl1 gardent tout, jusqu'à la limite des `<input>`.
- [x] **Taille de `<input>` sans plafond** (revue de sécurité du 2026-09-17) :
      corrigé en 2.7.3. Chaque `<input>` lit au plus 16 Mio (`SERMO_INPUT_MAX`),
      avec un avertissement sur la sortie d'erreur ; la barre de progression
      n'est pas plafonnée. Trois défauts voisins corrigés avec : la barre gtk3/gtk4
      qui grossissait sur `yes 50` et tombait sur une commande refusée, et le
      `<edit>` gtk3/gtk4 qui lisait un fichier d'un seul tenant. Bancs :
      `garde_input_sans_fin.sh` (sept ports), `garde_lecture_input.sh`,
      `tests/unit/test_sermo_input.c`.
- [ ] **ncurses sans écran : une barre de progression sans fin bloque.** Le mode
      sans écran lit chaque barre jusqu'au bout AVANT les minuteries
      (`render_ncurses.c`, `run_headless`). Voulu, et sans risque mémoire ; mais
      un `exit` par minuterie n'y part jamais tant qu'une barre lit `yes`.
- [x] **Petites pertes mémoire à chaque export des variables** (cœur,
      `variables_export_all`, mesuré sous valgrind sur efl1) : quelques octets par
      variable à chaque `refresh:` ou action ; lent, mais sans fin dans une boucle
      de rafraîchissement. **Fermé en 3.0.0** (2026-10-15) :
      `widget_get_text_value()` rend toujours une chaîne allouée, que le cœur
      libère ; banc `tests/garde_fuite_refresh.sh` (LeakSanitizer), joué par
      `ci/bancs.sh` sur ncurses et html.
- [ ] **`<list>` et `<table>` rafraîchies en boucle** : chaque `refresh:` AJOUTE ses
      rangées, comme l'étalon ; un script qui rafraîchit sans `clear:` grossit sans
      fin. Comportement hérité de gtkdialog, à documenter.
- [ ] **`<terminal>` hors GTK** : il montre la sortie de sa commande, en lecture
      seule (manuel §5.6) ; pas de terminal interactif. Reste : Fl_Terminal (fltk1)
      compilé mais variable vide ; QTermWidget (qt6) absent de la construction ;
      détection `ecore-exe` d'efl1 fausse (Ecore_Exe fait partie d'ecore).

Trouvé le 2026-09-17 en fabriquant les pages des ports du site, **fermé** :

- [x] **`<chooser>` faisait avorter les cinq ports sans GTK** : le cœur y créait le
      sélecteur embarqué par un appel GTK qui rend NULL, puis
      `variables_new_with_widget()` avortait (« ASSERT FAILED: widget != NULL »,
      code 134) — un dialogue qui contenait un `<chooser>` ne s'ouvrait pas du tout
      sur qt6, fltk1, efl1, sdl3 et ncurses. Le tag y devient maintenant le
      `<filechooser>` du port (bouton + dialogue du toolkit), avec la même variable
      et le même `<default>` ; la référence le dit. Cas de comportement **53**,
      rouge avant sur les cinq, vert sur les sept après.
- [x] **`<filechooser>` de fltk1 exportait son libellé d'invite** « (Aucun) » au lieu
      d'une valeur vide quand rien n'était choisi : le filtre de l'export cherchait
      un ancien libellé. Trouvé par le cas 53 ; libellé mis en une seule constante.

Trouvé le 2026-09-17 en faisant l'image du README (binaires des paquets
2.7.1-1), **ouvert** :

- [ ] **efl1 ignore `SERMO_DARK`** : `--render-png` donne la même image sombre
      avec `SERMO_DARK=0` et `SERMO_DARK=1`, alors que gtk3, gtk4, qt6, fltk1 et
      sdl3 basculent. `ELM_PALETTE=light` n'y change rien. Toujours vrai : aucun
      fichier de `sermo-backend-efl1/src` ne lit `SERMO_DARK` (2026-10-11).
- [ ] **Libellé de `<button cancel>`** : « Cancel » sur gtk3, gtk4 et qt6 (écrit
      en dur en anglais), « Annuler » sur fltk1, efl1, sdl3, lvgl, ncurses et
      html, quelle que soit la langue du système (relu dans les
      `widget_button.*` le 2026-10-11).

Trouvé le même jour, **fermé en 2.7.1** (voir [CHANGELOG.md](CHANGELOG.md)) :

- [x] **Bancs graphiques sensibles à la charge** : `run_examples.sh` attendait une
      fenêtre 3 s ; sur un poste chargé, un exemple différent rougissait à chaque
      passe sans défaut. Attente maximale portée à 10 s (`EXAMPLE_DELAY`), l'écran
      étant interrogé toutes les 0,1 s.

- [x] **`<terminal>` et l'ancrage Wayland absents de la 2.x** : le `-DHAVE_VTE` et le
      `-DHAVE_LAYER_SHELL` ne vivaient que dans les anciens `Makefile.am`. Options
      `SERMOCORE_VTE` et `SERMO_LAYER_SHELL` (actives, absentes = arrêt de la
      construction) ; `tests/garde_terminal.sh`, `tests/garde_layer_shell.sh`.
- [x] **`<input>` sur les ports sans GTK** : directive brute envoyée au shell,
      `<input file>` non lu, commande exécutée deux fois (entry, text, edit,
      comboboxtext, combobox, list, tree, table ; numériques de qt6 ; table de
      gtk4) ; levelbar d'efl1 divisé par 100 ; table sans `<label>` : premier
      `<item>` pris pour en-têtes (gtk4), plantage (sdl3). Cas 43 à 52.

Trouvé le 2026-09-16, **fermé en 2.7.0** (voir [CHANGELOG.md](CHANGELOG.md)) :

- [x] **`<progressbar>` ne vivait que sur gtk3 et gtk4** : qt6 lisait une ligne,
      fltk1/efl1/sdl3/ncurses toute la commande avant d'ouvrir ; la barre
      n'avançait pas et l'action à 100 ne partait jamais. Lecture au fil de
      l'eau dans le cœur (`sermo_progress`) ; cas de comportement 41.
- [x] **`--glade-xml`** supposait libglade, absente pour GTK 3 et 4 : option
      « ignorée », scripts qui avortaient. gtk3sermo et gtk4sermo chargent un
      fichier GtkBuilder ; les autres ports refusent ; `tests/garde_glade.sh`.
- [x] **`--include` relatif** ne chargeait rien sous dash (« . » cherche dans le
      PATH) : chemin rendu absolu et cité ; `tests/garde_include.sh`.
- [x] **`<frame>` à plusieurs enfants** : seul le premier était dessiné sur
      fltk1, efl1, sdl3, ncurses ; cas de comportement 42.

- [x] **Boucher les stubs** (2026-09-13) : `<eventbox>`, `<linkbutton>`,
      `<pulse>` et `<filechooser>` étaient inopérants sur `efl1`, `sdl3` et
      `ncurses` (fichiers `widget_stubs.c`), et `<linkbutton>` / `<pulse>`
      l'étaient AUSSI sur `qt6` et `fltk1` sans que rien ne le signale. Trois
      cas de banc (25-27) mesurent maintenant ces trois tags sur les sept
      ports. Voir [CHANGELOG.md](CHANGELOG.md) 2.1.1.
- [x] **gtk4 — 3 écarts de valeur** (`05-filechooser`, `11-infobar`,
      `13-password`) : corrigés le 2026-09-09. Cause = **deux énums `WIDGET_*`**
      dans la variante `SERMOCORE_GTK4` (parser généré vs fichiers cœur de
      gtk4sermo voyant chacun un `automaton.h` différent, bloc 0xB4–0xC3
      réordonné). `GTK4SRC` mis en tête du chemin d'inclusion. gtk4 = 24/24.
- [x] **efl1 — calendar à J-1** : corrigé (date canonique hors round-trip
      `time_t` d'`elm_calendar`).
- [x] Intégrer **gtk4** dans `packaging/build-debs.sh` — fait le
      2026-09-09 ; `build-debs.sh` produit 9 `.deb`, dépendances disjointes.

## Moyen terme — Part 3 (architecture propre)

- [x] Renommer les ponts `qt6_*` → `sermo_be_*` (cœur neutre + 5 backends
      neutres) : le cœur ne nomme plus un port. Boucle = `sermo_be_run_loop()`.
- [x] **Dépendance à l'ancienne édition monolithique retirée** : le cœur GTK4 (`SERMOCORE_GTK4`)
      est **vendoré** dans `libsermocore/src-gtk4/` — le dépôt se construit seul
      (gtk4 : XML 55/55 · comportement 24/24). qt6 pointe aussi sur
      `libsermocore/src` pour le lexer/parser.
- [ ] **Source unique** gtk3+gtk4 (supprimer `SERMOCORE_GTK4`) : cinq fichiers
      cœur divergent (GTK 4 a retiré `gtk_main`/`gtk_socket`/le modèle d'évts) ;
      les réconcilier reste le vrai travail.
- [ ] Formaliser une **IR** consommée par le backend → permettre une `.so`
      partagée propre (le cœur n'appellerait plus `widget_*_create`).

## Langage

- [x] **`<grid>`** (livré le 2026-09-13) : sept ports,
      bancs 7 × 29 au vert, captures à l'appui. Voir CHANGELOG 2.2.0.
- [x] **`<paned>`** (livré le 2026-09-14) : sept ports, bancs
      7 × 30 au vert, poignée vérifiée à l'écran (souris sur les six GUI,
      flèches en terminal). Voir CHANGELOG 2.3.0.

## Exports numériques — la même famille, pas encore traitée

- [x] `<levelbar>` et `<drawingarea>` alignés sur les sept ports le 2026-09-14
      (CHANGELOG 2.3.1), écriture rendue insensible à la locale.
- [x] **La famille numérique est alignée** (2026-09-14, CHANGELOG 2.4.0) :
      `<hscale>`, `<vscale>`, `<spinbutton>`, `<progressbar>` rendent la même
      valeur sur les sept ports, `digits=` est honoré partout, et le nombre
      s'écrit avec un POINT quelle que soit la locale (vérifié fr_FR, C, de_DE).
      Cas de banc 32.

## Langage

- [x] **`<toolbar>`, `<stack>`, `<wizard>`, `<menubutton>`** livrés le
      2026-09-14 sur les sept ports (CHANGELOG 2.5.0). Bancs 7 × 36 au vert.
- [x] **`<flowbox>`, `<overlay>`, `<revealer>` portés** le 2026-09-14 sur les
      sept ports (CHANGELOG 2.6.0) : ils avaient un jeton dans la grammaire et
      une implémentation sur le seul gtk4 ; sur les six autres le tag
      s'analysait et ne produisait RIEN. Cas de banc 37.

## Long terme

- [ ] Cloisonnement de processus (IPC) : le shell confiné au cœur, backend séparé.
- [ ] Backends supplémentaires possibles via le contrat de frontière.

## Toujours vrai (garde-fous)

- Ne jamais régresser ce que joue **`ci/bancs.sh`** (XML 55 · comportement 95 ·
  gardes · exemples réels · scripts métier et boîtes à outils sur les neuf
  ports).
- Ne jamais retirer un drapeau de durcissement (voir [SECURITY.md](SECURITY.md)).
