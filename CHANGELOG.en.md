# Changelog — sermo (modular edition)

Format inspired by [Keep a Changelog](https://keepachangelog.com/).
Versioning: see [VERSIONING.en.md](VERSIONING.en.md).

**2.7.3 is the first published 2.x release**; 2.7.4, 2.7.5, 2.7.7 and 2.8.2 follow it (2.7.6, 2.8.0 and 2.8.1 were only delivered as packages; their content is published with the next release). Versions 2.0.0 to 2.7.2 stayed
internal; they are described below to keep track of what changed since 1.x. To
move from 1.x to 2.x: [MIGRATION.en.md](MIGRATION.en.md).

## [3.4.0] — 2026-12-30

### Added

- **Optional gauge renderings, through a separate rendering library.** Four
  presentation attributes, no new tag:
  - `<levelbar render="gauge">`: an arc gauge, with `threshold-low` and
    `threshold-high` (marked zones; past a threshold, another hue **and** a
    triangle under the value);
  - `<levelbar render="trend">`: the curve of the last values, one point per
    `refresh` (`trend-points`, 60 by default); the axis counts refreshes, not
    seconds;
  - `<hbox render="ring">` or `<vbox render="ring">` around level bars: one
    ring, one share per bar, total in the centre, number and value in the
    legend;
  - `<hbox render="shape">` or `<vbox render="shape">` around 3 to 12 level
    bars: a free shape, one axis per bar scaled to its own range, a dot at the
    exact value on each axis; `shape-echoes` (0 to 5) keeps the previous
    shapes, faded.

  The drawing comes from `libmetron-rendu`, a small library (Cairo and GLib
  only) written for Metron, by the same author, and placed in sermo under
  GPL-2.0-or-later (`libsermocore/rendus/metron/`). It is shipped by the
  optional `libsermo-rendus1` package, in sermo's private directory; no port
  is linked to it, it is loaded only when a dialog requests it. Without that
  package, with `SERMO_NO_METRON=1`, or when the content does not fit: the
  ordinary bar, pixel for pixel. **The returned value never depends on the drawing.** gtk3
  and gtk4 draw by themselves; qt6, fltk1, efl1, sdl3, lvgl and html go through
  a separate module, `libsermo-rendus.so.1` (package `libsermo-rendus1`), also
  loaded on demand: none of these binaries is linked to Cairo or Pango. html
  only draws the gauge, the ring and the shape (a page gets no `refresh`).
  ncurses keeps its bars.
- **Job scripts: a thirteenth job, monitoring**
  (`examples/metiers/13-supervision/`). Five scripts that do real work and
  draw their measurements: state of a machine as three dials with a
  threshold, network latency as a curve, what fills a folder as a ring,
  profile of a server as a six-axis figure, temperature of a tank read from a
  Modbus PLC as a dial and a curve. Like the sixty others, they are played on
  the nine ports by `examples/metiers/verifie.sh`: the renderings thus enter
  the acceptance test of the ports. Sixty-five scripts.
- **Modbus, OPC UA and drone examples**: `MODBUS_RENDU`, `OPCUA_RENDU`,
  `MAVLINK_RENDU` (`gauge` or `trend`) draw their level bars as a dial or a
  curve.
- **AI assistants, up to date with the renderings.** `sermoia-mcp`: a `jauges`
  topic in the catalog (arc with thresholds, curve, ring, shape) and a
  `levelbar` topic, found with everyday words; `sermo_check` warns about a
  `render` value that is unknown or set on a tag that does not read it (sermo
  parses it without error and draws without the rendering). `sermoman-mcp`:
  `sermo_example` serves each script of a folder by its name
  (`showcase/06-rendus`) and a `levelbar` example.
- **Guards**: `tests/garde_{jauge,anneau,courbe,forme}_metron.sh`,
  `tests/garde_rendus_html.sh`, `tests/garde_nombres_gtk.sh`,
  `tests/garde_icone_fenetre.sh`, `tests/garde_metron_bibliotheque.sh`,
  `tests/garde_jauge_etendue.sh`, `tests/garde_calendrier_jour.sh`; behaviour
  cases 96 to 103.

### Fixed

- **The install block to copy could install without having checked** (README,
  user manual, website). Its commands ran one after the other unconditionally:
  `sudo apt install` went ahead even after a failed download, a refused
  signature or a wrong checksum. The block now works in a fresh directory,
  requires the signature of the key whose fingerprint is on its `E=` line,
  checks that every package has its checksum in the signed list, and stops at
  the first failed check. A `P=` line says what to install: one port alone, or
  the `gtkdialog` command with the GTK 3 port and `sermo-doc` it requires (the
  advice "replace `gtk3` with `qt6`" left `sermo-gtkdialog` in the command).
  `tests/garde_bloc_installer.sh` runs every published block, with a fake
  `curl`, a fake `sudo` and real test keys: `apt` once when everything is
  right, never in six failure cases. Found by a review before release.

- **`<calendar day= month= year=>` depended on the day it was launched** (the
  nine ports; the defect was in 3.3.0). Without `<default>`, the calendar
  starts from today's date, and the three attributes were applied one by one:
  on a 29th, 30th or 31st, `day="3" month="1" year="2025"` returned 3 December
  2025, "February" being refused before the day was read. The attributes given
  are now tried together first. Behaviour case 91 measured it, but only on
  the date of the run: green until the 28th, red afterwards. Guard
  `tests/garde_calendrier_jour.sh`, which plays it on seven dates.

- **Arc gauge, range below zero** (gtk3, gtk4): from -20 to 20 the arc stayed
  at zero, because GtkLevelBar refuses a negative bound and the drawing read
  the bounds from the widget. The returned value was right. The drawing now
  reads the bounds from the XML; guard `tests/garde_jauge_etendue.sh`.
- **Value of a level bar outside its range** (efl1): from 0 to 10, a value of
  55 came out as "10", where the eight other ports return "55". efl1 now
  returns the value it received; behaviour case 103.
- **Rendering library: its own only.** sermo looks for it in two places, by
  full path: its private directory, then the directory of its program. It is
  no longer requested by name alone from the system loader: neither
  `LD_LIBRARY_PATH` nor a library of the same name installed by another
  program can replace it.
- **`<levelbar>` with no attribute** (gtk4): a variable was read without
  having been set. No effect in the built binaries, but undefined.
- **Oversized range** (from -1e308 to 1e308): the span overflows; the arc
  gauge, the curve and the shape now refuse to draw instead of computing a
  meaningless position.

- **Truncated numbers**: the value of a scale or a spin button went through a
  32-byte buffer; a large number with many decimals came out cut at 31
  characters. Buffer raised to 512 on the nine ports. This is the size
  chosen upstream by László Pere, the author of gtkdialog, in his gtkdialog3
  repository (commit `9506cad`, published in October 2026: 32 bytes raised to
  512, `snprintf`): sermo had taken its other fixes, not this one.
- **`save` and the locale** (gtk3, gtk4): `save` on a scale, a spin button or a
  `<levelbar>` wrote "2,50" under a French locale, read back as "2.00". It now
  writes with a dot, like the variable output.
- **Window logo**: sdl3, fltk1 and efl1 looked their icon up in the icon theme,
  under the port's name and then its former name; an old icon left on the
  machine won over the logo, and lvgl set none. The four now carry the logo in
  their binary, as qt6 does.
- **Image guard measure**: `compare -metric AE` no longer returns a pixel count
  with ImageMagick 7.1.2; the guards count through
  `tests/outils/ecart-pixels.sh`.
- **Manuals**: a "+" at the start of a line became a list bullet in
  `MANUEL_DEVELOPPEUR.md` and `PACKAGING.md`.
- **Scales outside 0 to 100 on efl1**: `<hscale>` and `<vscale>` only read the
  old names `min`, `max`, `step` there; `range-min`, `range-max` and
  `range-step` were ignored. Any scale outside 0..100 returned a wrong value:
  250 within 200..300 became 100. No bench case left that range.
- **Large ranges of a scale**: on qt6, whose slider is an integer, the value
  was wrong as soon as the range exceeded what an integer holds (−2147483648
  for 250 billion); the real value is now kept aside. On sdl3, a range beyond
  3.4e38 (`range-max="1e70"`) stopped the program on an assertion; its scales
  now work in double. On lvgl, the returned value was right, but the slider's
  integer axis overflowed (undefined behaviour, seen by UBSan); it is now
  scaled down. Behaviour case 102, played on the nine ports.
- **qt6: segmentation fault on exit after `closewindow:` on the only
  window.** The values were written, then the program crashed while shutting
  down, off-screen as well as on an X server; present since 3.3.0.
- **The behaviour bench accepted a program that crashes.** It only looked at
  the exit code for a timeout: right values followed by an assertion or a
  memory error passed as green. Any non-zero exit code now fails the case
  ("PLANTÉ"). This hardening is what found the qt6 defect above. Guard:
  `tests/garde_lanceur_comportement.sh`.
- **Garbled ncurses screen**: standard error is the terminal the screen is
  drawn on; sermo's messages ("contient de la syntaxe shell", on every
  `refresh`) and the errors of the commands it runs were written over it.
  While the screen is open, standard error is held back; on close, all that
  was held is written, on the normal screen (only the end beyond 64 KiB, and
  it says so). With `2>file`, nothing is held. An abrupt stop also gives back
  what was held. Windows: unchanged. Guard:
  `tests/garde_ncurses_erreurs.sh`.
- **html warnings**: `htmlsermo` signed its messages "[sdl3dialog]", a name
  copied from another port; it now signs "[htmlsermo]".

### Packages

- Build dependencies: `libcairo2-dev` and `libpango1.0-dev` (for the module
  only).
- New package: `libsermo-rendus1`. It ships the rendering library
  (`libmetron-rendu.so.0`, in `<libdir>/sermo/`) and the module of the ports
  without Cairo. The eight ports that draw suggest it. No hard dependency.
- `debian/copyright` no longer copies the text of the OFL 1.1 licence (fonts
  shipped with LVGL): it refers to `/usr/share/common-licenses/OFL-1.1`, as
  it does for the GPL. lintian 2.145.0 makes the copy an error; the upstream
  licence files stay whole in the sources.

## [3.3.0] — 2026-11-18

### Fixed

- **Sound and video player under Wayland without X11**: in a Wayland session
  with no `DISPLAY` (no XWayland), mpv started in its cage died at once
  ("vo_x11_init: Assertion `!vo->x11' failed", mpv 0.41, measured in sway):
  nothing played. `sermo-cible-media` now names Wayland to it
  (`--gpu-context=wayland`); with `DISPLAY`, or a picture inside the dialog
  window, nothing changes. Tried by hand (play, pause, seek, stop); no bench
  replays it.

- **`ci/construire.sh` without the helper programs' libraries**: the script
  required libmodbus, open62541, libmosquitto and libmpv, and failed where one
  is missing (Termux). With `SERMO_SOURCE_FACULTATIF=1` it skips the helper
  programs concerned and says which; without it, nothing changes. Tried on
  Debian with two libraries hidden, not on a Termux device.

- **qt6: `<comboboxtext>` no longer has a text field.** It was editable like
  `<comboboxentry>`: typing in it returned a text outside the list, which the
  gtk3 reference cannot return, and ran the action. Only `<comboboxentry>` is
  editable now.

- **macOS: Apple's linker rejects `--gc-sections`.** The option this version
  sets to make binaries lighter was unconditional in the nine
  `CMakeLists.txt`; Apple's linker does not know it, its equivalent is
  `-dead_strip`. Each port now picks according to the system. Read by the
  documentation review of 16 November; **not tried on a Mac**: the macOS
  workflow has not run since.

- **Windows: `ncursessermo.exe` weighed 8.1 MB instead of 1.7.** With
  `-fdata-sections`, set by this version, mingw-w64 stores uninitialised
  arrays in the file: 6 MiB of zeros for the widget stack (`stack.c`). On
  Windows the core no longer passes it; functions keep their own section.
  Measured by cross-compiling and under Wine, **not on a real Windows**.
  Nothing changes for other systems.

- **qt6 built with QTermWidget: `<terminal>` started its shell under
  `--render-png`.** Like the VTE terminal of gtk3 and gtk4, QTermWidget
  starts its shell itself, without going through `safe_system`: the 3.3.0
  refusal did not reach it. It now checks it. The Debian package of qt6 is not
  built with QTermWidget and was not affected; the fixed branch could not be
  compiled here (library missing on this machine).

- **The `<action>` of a drop-down list did not run outside GTK.** On gtk3 and
  gtk4, the action of a `<comboboxtext>` or `<comboboxentry>` runs when the
  widget's text changes: an item is chosen, or `refresh:`, `clear:` and
  `removeselected:` leave a different choice. On qt6, fltk1, efl1, sdl3,
  lvgl, ncurses and html it never ran, silently. The seven ports now follow
  the same rule, including "nothing at start-up", even when `<default>`
  picks an item. Three value differences go with it: `clear:` empties the
  list as the reference does (fltk1, sdl3, lvgl, ncurses and html kept the
  items and returned the first one; efl1 kept the last choice); `refresh:`
  erases the free text of a `<comboboxentry>` (it stayed on fltk1, sdl3,
  lvgl, ncurses and html); `removeselected:` removes the chosen item and
  takes the previous one (it did nothing on the seven ports). On gtk4,
  `clear:`, `refresh:` and `removeselected:` left the text typed in a
  `<comboboxentry>` in place, and Enter in that field ran nothing: the entry
  field was looked up in the wrong place. Behaviour case 95, played on the
  nine ports; choosing an item was tried by hand on the eight ports that
  have a screen.

- **`activate:` on a `<button>` did nothing outside GTK.** The manual
  promises that `activate:NAME` runs the widget's actions "like a click on a
  button"; that was true on gtk3 and gtk4 only. On qt6, fltk1, efl1, sdl3,
  lvgl, ncurses and html, only toggle widgets were activated; for a button,
  nothing ran and nothing said so. The contract gains an optional function
  (`sermo_be_button_click`) that the core calls for a button: all its
  actions run, and a bare button (`<button ok>`) closes the dialog with its
  value, as on the reference port. A greyed button also runs its actions
  under `activate:`, as gtk3 and gtk4 do (measured on 16/11). Behaviour case
  94.

- **gtk3, gtk4: freed memory read back when a window is closed by its own
  widget.** A progress bar (or any widget going through the common action
  loop) with an action `closewindow:` of its own window, followed by other
  actions: GTK destroyed the widget, and the loop read it again for the next
  action (`heap-use-after-free`, seen by ASan). The following actions were
  not run, by accident. The widget is now held until the end of the loop and
  the rest is run, as on the seven non-GTK ports, which did not have the
  defect. Found while writing the case the external review of 16/11 could not
  examine (windows case 04); the sanitizers bench now also plays the
  multi-window cases.

- **Sound and video player: the helper program could die on `SIGPIPE`.** If
  the player closes its socket between the two sends of a command, the
  program was killed (code 141) instead of returning its error; measured once
  in 200 against a socket that closes at once. The sends no longer raise the
  signal (`MSG_NOSIGNAL`), like the MQTT and MAVLink programs which already
  ignored it. Seen by the external review of 16/11.

- **Real-examples bench: a folder with no script passed silently.**
  `tests/run_examples.sh` printed "no script" and went on without counting
  a failure: an example whose entry point had vanished left the bench green
  without being tried. Such a folder is now a failure (two named exceptions:
  `boites-a-outils`, which has its own bench, and `c_embedded`, a C
  source), and a run that plays no example fails too. Found by the external
  review of 16/11.

- **`<comboboxentry>`: a free `<default>` over 255 bytes came out cut on
  sdl3, lvgl, ncurses and html.** These four ports stored the text missing
  from the list in a 256-byte buffer; the other five return it whole. The
  text is now kept whole for export (the buffer only serves the display).
  Found by the external review of 16/11; behaviour case 92, extended (300
  characters).

- **`<calendar>`: an attribute beyond any integer overflowed.** `day`,
  `month` and `year` were read with `atoi`, undefined outside `int`, and
  `month="2147483647"` overflowed the "+ 1" that brings it from 0-based to
  1-based (reported by UBSan on the neutral core and on gtk3). The read is
  bounded; such an attribute is ignored like any date that does not exist.
  Found by the external review of 16/11; behaviour case 91, extended.

- **sermoman-mcp: an endless line exhausted memory.** The server read its
  input line by line with no ceiling: 300 MB without a newline killed it
  (`MemoryError`). A line over 8 MiB — sermoia-mcp's bound — is now refused
  (-32600) without being kept, and the next request is served. Found by the
  external review of 16/11; measured by `verifie-protocole.sh` under 256 MB
  of memory.

- **Same-named windows: the action targeted an author's variable named
  `NOM__W2`.** If the first window itself declares a variable `NOM__W2`,
  the second window's copy is stored as `NOM__W2_2`; but an action of the
  second window only looked for `NOM__W2` and so acted on the author's
  variable (`clear:NOM`, `$NOM` in the command). The lookup now follows the
  `_2`, `_3`… suffixes and only keeps the variable of the action's window.
  A name longer than 480 characters, whose suffix would be cut, stays shared
  between the windows instead of hanging the dialog. Found by the external
  review of 16/11; case 03 of the same-named windows bench, on all nine
  ports.

- **MAVLink piloting: `FENCE_TYPE` read without a range check.** The check
  that allows piloting converted the value received from the drone to an
  integer after only ruling out NaN and infinities; a finite but huge number
  (a float goes up to 3.4e38) made that conversion undefined in C, and 7.5
  passed for 7. `FENCE_TYPE` must now be an integer from 0 to 65535,
  otherwise the fence is reported inconsistent and nothing is sent. Found by
  the external review of 16/11; two cases in the fake-drone bench
  (`--barriere-type`).

- **`--render-png`: the `<terminal>` of gtk3 and gtk4 still ran its
  command.** The 3.3.0 refusal goes through `safe_system` and `safe_popen`;
  VTE spawns the terminal's shell or `argvN` itself, bypassing them. A dialog
  rendered to an image therefore executed `argv0="/bin/sh" argv1="-c"
  argv2="…"`. The terminal now consults the same refusal: nothing is
  spawned, stderr says so, and `SERMO_RENDER_EXEC=1` allows it as for the
  rest. Found by the external review of 16/11; `garde_render_sans_commande.sh`
  measures it on gtk3 and gtk4.

- **gtk3: `<calendar>` returned dates that do not exist.** GtkCalendar 3
  accepts any attribute: `day="31" month="1"` gave 2025-02-31, `day="0"` gave
  2025-03-00. As on gtk4 and the non-GTK ports, the date is set in one step
  and an attribute that does not leave an existing date is ignored
  (behaviour case 91, extended).

- **`<chooser>`: a value nobody had chosen on gtk3, none on gtk4; silent
  `save:`.**
  - gtk3: the embedded picker selects the first entry of the folder by
    itself; the variable returned that file (`/usr/share/accountsservice`
    for `<default>/usr/share`).
  - gtk4: the variable of a `<chooser>` was never read, it came out empty
    even after a choice.
  - On both, as long as the user has chosen nothing (no click, no key), the
    variable now returns `<default>`, like `<filechooser>` and like the seven
    non-GTK ports; afterwards, the chosen file.
  - `save:` of a `<chooser>` wrote nothing on any port, that of a
    `<filechooser>` nothing outside GTK: the value is written to the
    `<output file>` on all nine.

  Behaviour case 93. `append:` to a `<chooser>` remains specific to gtk3 and
  gtk4: it adds a folder shortcut to the embedded picker's panel, which the
  button of the other ports does not have.

- **`append:` to a `<table>` was served on no port.** The reference answered
  "Copy not implemented for this widget", and so did the other ports. A row
  is now added at the end, split on "|" like an `<item>`, on all nine ports
  (behaviour case 89). Along with it, gtk4 now writes a `<table>` without
  `<label>` through `save:` as a single column, like the eight other ports —
  it used to write as many as its first row had (case 88).

- **Same-name windows: the second window's actions targeted the first.** In a
  window where a variable is stored under `NAME__W<id>` (name already taken
  by an open window), `refresh:NAME`, `clear:NAME`, `save:NAME`… and `$NAME`
  in a command acted on the first window's widget, on all nine ports: opened
  twice, a dialog always drove its first instance. During an action, a name
  is now looked up first in the window of the widget that triggered it, and
  the command also receives that window's variables under their original
  name. The dialog output does not change (`NAME` and `NAME__W<id>`). Manual
  §9.2, case 02 of the "fenêtres homonymes" bench.

- **`<comboboxentry>` lost its `<default>` on seven ports.** Three distinct
  defects, measured on 2026-11-15:
  - efl1: the widget value was read by the `<combobox>` function and always
    came out empty, even for a default present in the list;
  - gtk4: a default absent from the list was meant to become the text of the
    entry field, but it was set on the widget's internal box, hence nowhere;
  - fltk1, sdl3, lvgl, ncurses, html: their drop-down has no entry field, a
    default absent from the list was lost. It is now kept and exported as
    long as nothing is chosen (sdl3 also displays it).

  gtk3, the reference, itself lost the default of a `<comboboxentry>` without
  `<item>`: fixed too. Behaviour case 92.

- **`<calendar day= month= year=>`: ignored outside GTK, and day-dependent on
  gtk4.** These three attributes set the date on top of `<default>` (`month`
  counts from 0: 1 = February). The seven non-GTK ports ignored them and
  opened the calendar on today's date. gtk4 applied them one by one, in
  writing order, to the current date: `day="29" month="1" year="2024"` gave
  2024-11-29 on a 15 November. The date is now set in one step on the eight
  ports, as gtk3 returns it; an attribute that does not leave an existing
  date is ignored (gtk3 itself then returned a wrong date such as 2025-02-31:
  fixed afterwards, entry "gtk3: `<calendar>`" above). Behaviour case 91.

- **`save:` of a `<tree>` and of a `<table>` wrote nothing outside GTK, and
  `append:` to a `<tree>` added an empty row.**
  - `save:`: on the seven non-GTK ports, no file was written for these two
    widgets. Each port now returns its rows and the core gives them the
    reference shape: as many columns as the `<label>` names (a single one
    without `<label>`), and `icon|stock|` in front of each `<tree>` row.
  - `append:` to a `<tree>`: gtk3 and gtk4 stored the whole value in the icon
    name column (the first text column of the original gtkdialog): the added
    row showed empty and `save:` wrote it as `value|||`. The seven other
    ports added nothing. On all nine, the row is now added at the end and
    split on "|" like an `<item>`.

  Behaviour cases 88 and 89. Left out of this batch: `append:` to a
  `<chooser>` (a folder shortcut, GTK only). `append:` to a `<table>` and
  gtk4's `<table>` without `<label>` were dealt with afterwards (entry
  "`append:` to a `<table>`", above).

- **fltk1: `clear:` did not empty a `<list>`.** Only the selection was dropped:
  the variable came out empty, but the rows stayed on screen, `save:` still
  wrote them and a following `append:` was added on top. `clear:` now removes
  the rows, as on the eight other ports (behaviour case 90).

- **`append:` refused variable names containing digits.** The pattern that
  reads "append:SOURCE,TARGET" only accepted letters and "_": `append:SRC,T0`
  looked for variable "T" ("variable not found") and `append:S1,T2` was
  refused ("needs two parameters"), on all nine ports. A name may now carry
  digits after its first letter. The two names read were not freed either:
  they are now.

- **Second window reusing variable names: its widgets opened empty on gtk3
  and gtk4.** When a window started by `launch:` declares a variable that a
  window still open already holds, the core stores its widget under
  `NAME__W<id>`. It then initialised it by the name written in the XML: the
  first window's widget was refreshed a second time, and the second window's
  one got neither its `<default>` nor its `<input>` (a field whose default is
  "deux" came out as `NOM__W2=""`); the second window's attributes also
  replaced those of the first window's variable. The seven non-GTK ports
  already set the default. The first refresh now targets the variable created
  for the widget. The "fenêtres homonymes" bench, so far played on gtk3 and
  gtk4, now runs on all nine ports, `<input>` included.

- **Multiple windows (`launch:`, `closewindow:`) on qt6, fltk1, efl1 and
  sdl3.** Outside gtk3 and gtk4, a second window worked on no port:
  - qt6: `launch:` called `QApplication::exec()` again, which Qt refuses; the
    dialog exited at once with `EXIT="abort"`;
  - fltk1: `closewindow:` dropped the variables but left the window on
    screen, its timers running;
  - efl1: every `<window>` shared a single native window (the second one was
    stacked inside the first), `closewindow:` closed nothing, and a second
    `launch:` of the same name stopped on "syntax error" (code 1);
  - sdl3: `launch:` started a second render loop in the middle of a frame,
    `closewindow:` left the dialog frozen, and the second `launch:` also
    stopped on "syntax error".

  The port contract gains three optional functions (`sermo_be_window_close`,
  `sermo_be_window_present`, `sermo_be_window_new`). qt6, fltk1 and efl1 open
  a real second window; sdl3, which has a single native window, shows the
  last launched one and gives the place back to the previous one when it
  closes. efl1 and sdl3 no longer export a window's variable: empty, it
  overwrote the XML that `launch:` reads again. New bench
  `tests/garde_fenetres_multiples.sh` (opening, closing and relaunching seen
  on screen, variables compared with gtk3), green on gtk3, gtk4, qt6, fltk1,
  efl1 and sdl3.
- **Multiple windows on lvgl, ncurses and html.** The last three ports:
  - lvgl: `launch:` re-entered the loop in the middle of an LVGL turn, which
    LVGL refuses; the dialog stayed frozen. Actions born during an LVGL turn
    (click, timer tick) now run right after it, in order; each `<window>` has
    its own LVGL screen, the last launched one is displayed and the native
    window is retitled;
  - ncurses in a terminal: the launched window took the screen and the first
    one was lost. The last launched window holds the screen, the previous one
    comes back when it closes, the timers of all keep running;
  - html, ncurses without a terminal, lvgl without a display: only the
    launched window's timers ran, then the dialog exited with
    `EXIT="abort"`; the html page was overwritten by the launched window.
    Each timer of each open window now runs once, in the order it would fire
    on screen (virtual clock: a launched window arms its own at the time of
    its launch); the page remains that of the first window. lvgl without a
    display used to run its timers in document order: it now follows the
    same rule;
  - all three no longer export a window's variable (same "syntax error" at
    the second `launch:` as on efl1 and sdl3).

  `tests/garde_fenetres_multiples.sh` runs on all nine ports: on screen for
  lvgl, in a pseudo-terminal for ncurses, without a screen for html, ncurses
  and lvgl (manual §9.2).
- **`disable:` on a timer stopped nothing outside GTK.** On gtk3 and gtk4, a
  disabled `<timer>` no longer runs its actions and its variable reads
  `false`. On qt6, fltk1, efl1, sdl3 and lvgl it kept running them (9 ticks in
  2 s instead of one, measured with a 200 ms timer that disables itself); on
  fltk1, efl1, sdl3, lvgl, ncurses and html its variable always read `true`.
  All seven ports now follow the reference. Case `87-minuterie-desactivee`,
  green on all nine ports.
- **sdl3: an ImGui diagnostic on standard output.** When a widget greyed
  itself out while being rendered (a timer or a checkbox whose action is
  `disable:` on itself), sdl3sermo wrote `[imgui-error] … Calling
  EndDisabled() too many times!` among the variables, where the manual invites
  passing the output to `eval`. The greyed state is now read once per frame.
  New bench `tests/garde_sortie_variables_seules.sh`, run on all nine ports.
- **`--render-png` ran the dialog's commands.** Rendering a preview of an XML
  you did not write launched its `<input>` elements; only the sermoia-mcp
  server guarded against it, by setting `SERMO_ALLOWED_CMDS` itself. The
  refusal is now in the core: under `--render-png` no command runs — launched
  directly, through the shell, or that of a `<progressbar>` — and the refusal
  is reported on standard error. **Behaviour change**: for the image of a
  dialog with its real values, set `SERMO_RENDER_EXEC=1`. New "render without
  command" bench on the seven image ports, with its witness; the bar and
  gauge benches set the variable. Reported by an external audit of 3.2.0.
- **"Endless source" bench red on an old GLib**: it looked for "lecture
  arrêtée" under `LC_ALL=C`, where Debian 12's GLib 2.74 replaces accented
  letters with "?". It now looks for an ASCII fragment. Same audit.
- **MAVLink piloting, four missing refusals** (`sermo-cible-mavlink`):
  - the vehicle type was not read: an ArduPilot plane or rover received
    ArduCopter mode numbers. `pilote=` is now refused unless the vehicle is a
    multirotor or a helicopter;
  - without `systeme=`, the order went to the first autopilot heard even when
    a second one was beating on the link: refused, naming both system ids;
  - a second press right after the first (bounce, double click) confirmed the
    order: it no longer counts under 500 ms, and the mark stays;
  - over UDP, the address sermo writes to followed the last datagram
    received, whoever sent it: it is now that of the adopted heartbeat, and
    the same system seen from two addresses refuses everything;
  - an autopilot fence set to NaN or zero passed the comparisons: refused.
  Fake-drone bench: 117 cases (plane, two autopilots, NaN, bounce, two UDP
  senders). Not replayed against ArduPilot SITL.
- **lvgl: a brief click could be lost.** LVGL's X11 driver samples the button
  only every 33 ms; the port's guard looked at the queue once, at the start of
  a loop turn, and gave the release back after 60 ms. A press arriving during
  the turn, or a stalled loop, let press and release through between two
  samples: no click. The release is now held where the driver reads it
  (`--wrap=XCheckIfEvent`) until a sample has seen the press. Measured on a
  saturated machine, "action mqtt/mavlink" bench, alternating runs: 2 lost
  clicks out of 40 before, 0 out of 40 after.
- **`save:` and `append:` on the seven non-GTK ports** (qt6, fltk1, efl1,
  sdl3, lvgl, ncurses, html): `save:` wrote no file there and `append:` did
  nothing, silently. As on gtk3sermo, measured widget by widget:
  - `save:` writes to the `<output file>` the value of sixteen widgets
    (`<entry>`, `<edit>`, `<password>`, `<searchentry>`, `<checkbox>`,
    `<radiobutton>`, `<togglebutton>`, `<switch>`, `<spinbutton>`, `<hscale>`,
    `<vscale>`, `<colorbutton>`, `<fontbutton>`, `<calendar>`, `<linkbutton>`,
    `<statusbar>`, `<infobar>`) and every row of a `<list>`, a
    `<comboboxtext>` or a `<comboboxentry>`;
  - `append:` replaces the text of an `<entry>`, adds it to an `<edit>`, adds
    a row at the top of a `<list>` and selects it;
  - efl1: selecting a row not yet drawn stopped the program (`strdup(NULL)`),
    seen with `append:` to an empty list.
  Two optional functions in the port contract: `sermo_be_widget_append` and
  `sermo_be_widget_rows`. Behaviour cases 85 and 86, at parity on the nine
  ports. Still to write at that point on these seven ports: `save:` of a
  `<tree>` and a `<table>` and `append:` to a `<tree>`; done since (entries
  above). `append:` to a `<chooser>` remains specific to gtk3 and gtk4.
- **Manual, tag table**: it counted 78 behaviour cases as of 2026-10-31;
  there are 87. The total and the rows that had moved are recounted from the
  cases in the repository.
- **`sermo.schema.json`** regenerated: it still announced 3.2.0.
- **Memory and crashes**:
  - html, ncurses, lvgl, sdl3: string splitting (`g_strsplit` of the ports
    without GLib) wrote one slot past its block when the limit equalled its
    capacity (table or tree with 8 or 16 columns);
  - qt6: a `closewindow:` action coming from a timer, a button or a menu
    stopped the program on an assertion (code 134), and `launch:` on a
    segmentation fault: the core no longer assumes an originating widget, and
    qt6 passes its own;
  - core: `closewindow:` followed by `launch:` in the same widget
    dereferenced a null pointer;
  - gtk4: `clear:` and `removeselected:` on a `<list>` freed the rows without
    removing them from the list; `<terminal>` with 128 `argvN` had no room
    for the final NULL;
  - lvgl: after the window was closed, one last loop turn walked destroyed
    objects;
  - gtk3: `<table exported-column>` outside the model freed a cell that was
    never filled;
  - html, ncurses: `<notebook>` with fewer labels than pages read past the
    end of the label array.
  Four behaviour cases added (79 to 82), at parity on the nine ports.
- **Trust boundaries**:
  - closed `sermoia-mcp` still read and wrote files named by the XML
    (`<input file>`, `save:` to `<output file>`): new core barrier
    `SERMO_NO_FILES`, set by the server while it is closed;
  - a widget named `SERMO_ALLOWED_CMDS` replaced the allow-list: widget
    variables with reserved names are no longer set in the environment;
  - a variable over 8 KiB was silently not passed to commands: it is now
    said; a condition over 255 bytes was cut then executed: 4096 bytes,
    refused beyond;
  - `sermoman-mcp` died on JSON that is not an object or on a non-UTF-8
    byte: JSON-RPC errors, `ping`, new protocol bench;
  - `htmlsermo` in serve mode: a silent connection held the server, a
    truncated form was taken as the answer, a client leaving early could
    kill the program (SIGPIPE); foreign host refused (403), protective
    headers;
  - `sermo-source-mqtt`: ESC, CR and NUL in a message become spaces;
    `sermo-cible-media`: a process id reused by another program is no longer
    signalled, and credentials on `http://` or `rtsp://` are reported as
    sent in clear.
- **Language correctness and port parity**:
  - a `\` in a quoted attribute (`title="C:\folder"`) lost all the text
    before it;
  - `append:` to an `<edit>` did not insert accented text (length counted in
    characters, expected in bytes) — gtk3, gtk4;
  - closing the window by its cross returned nothing on qt6, fltk1 and efl1:
    `EXIT="abort"`, like gtk3;
  - qt6 read the text of a `<text>`, `<statusbar>` or `<infobar>` as HTML
    (output of an `<input>` included): plain text, markup on
    `use-markup="true"`; efl1 escapes the status bar and table cells;
  - fltk1 and efl1 read `milliseconds` as a number: `milliseconds="true"
    interval="200"` ticked at 1 s (measured: 1.2 s, then 0.4 s);
  - gtk4: a `<pixmap>` was rendered at icon size (a 27 × 89 pixel dialog
    instead of 368 × 448) and a theme icon was always the broken image;
    `<table>` did not reload (`refresh:`), did not save (`save:`) and did not
    fire its actions.
  New benches: window closing (seven ports), backslash, `append:`, pixmap
  size, table; behaviour cases 83 and 84.
- **CI and benches**:
  - neither forge ran CI for a change in `sermo-source/`, `sermoia-mcp/`,
    `outils/`, `debian/`, `packaging/` or `sermo.schema.json`: paths added;
  - ASan, UBSan and the parser fuzz never ran in CI: new `sanitizers` job
    (tag, scheduled pipeline, on demand);
  - a failure of `ci/bilan-json.sh` was not counted: the job stayed green;
  - upstream archive of the GitHub packages workflow: `S` flag of
    `--transform` (GitLab's had it);
  - GitHub workflows: `actions/checkout` and `actions/upload-artifact` pinned
    to their commit hash (the `v4` tag can be moved); the macOS workflow now
    only runs for what it builds or plays. Syntax checked, not run since;
  - `garde_echappement_sortie` also tries the double quote and the backslash,
    and checks that `eval` returns the original value;
    `garde_fonctions_interdites` also reads the flex and bison sources, and
    `sermoia-mcp`;
  - the core is compiled with `-Wall -Wextra` (no warning was requested
    before): six signed/unsigned comparisons, one possibly uninitialised
    variable and one icon directory name truncation fixed.
- **Leaks and performance**:
  - gtk3sermo and gtk4sermo kept copies returned by GTK: two strings per
    `<tree>` row on every redraw, two per natural-sort comparison, the text
    of every row of a command-filled `<list>`, the active text of a
    `<comboboxtext>` on every `refresh:`, the content of an `<edit>` on every
    `save:`, the tab labels of a `<notebook>` (30 KiB lost in 30 rounds,
    measured under LeakSanitizer);
  - `<timer interval="0">` (or negative): the timer ran without waiting on
    gtk3, gtk4 and qt6 (749 ticks in 2 s on qt6; on gtk3 and gtk4 the rest of
    the dialog stopped responding). The interval is now at least 1. On gtk3
    and gtk4 the timer also goes away with its widget: a relaunched window no
    longer ends up with two timers;
  - opening a large dialog: every created widget re-exported the variables of
    all the others. 2000 `<entry>`: 7.5 s → 0.7 s on gtk3. The export now
    only happens for a widget that carries an `<input>`;
  - theme icons (qt6, fltk1, efl1, sdl3, lvgl, ncurses, html): every lookup
    re-read `index.theme` of the theme, its parents, Adwaita and hicolor.
    400 icon buttons: 12 to 22 s → 0.25 to 1.2 s. Loaded themes and answers
    are kept for the life of the dialog (a theme installed meanwhile is not
    seen);
  - `linecutter` (splitting `a|b|c`) copied the rest of the string at every
    separator: 60,000 columns, 1254 ms → 7 ms;
  - sdl3sermo redrew everything 60 times a second, even when idle (13 % of a
    core, 50 % with large lists). It now waits for the next event, 250 ms at
    most, or for a timer deadline; progress bars, `<spinner>`, `<pulse>`,
    terminal and drawing area keep their rate. Idle: 2 % (7 % with large
    lists).
  Measured and left as is: ncurses (0 % idle), lvgl (1 % idle; creating
  several thousand rows remains slow there), efl1 (creating 1000 `<entry>`
  takes 38 s inside EFL itself).
  New benches: GTK widget leaks, zero interval (nine ports), opening a large
  dialog.
- **Packages**:
  - the Arch (`sha256sums=('SKIP')`), Termux (`SKIP_CHECKSUM`) and Alpine
    (`sha512sums="SKIP"`) recipes did not verify the archive they download,
    and the OpenBSD port had no `distinfo`: all now carry the checksum of the
    `v3.2.0` tag archive (8,588,340 bytes, measured again on 2026-11-14; the
    SHA-256 is the one of the Homebrew formula). New bench
    `garde_recettes_sommes` (no "SKIP", same version, checksums agree).
    FreeBSD remains: its port pulls a different archive (GitLab API), so
    `make makesum` on FreeBSD;
  - `debian/rules`: a missing example directory went unnoticed (the `find`
    failed inside a pipe, `sermo-doc` shipped without those examples); the
    build now stops.
- **Dead code removed** (about 2,250 lines, machine code unchanged):
  - `libsermocore/include/qt6-compat.h` (1,235 lines): included by nothing
    (the neutral core builds with `sermocore-shim.h`, the Qt 6 port with its
    own copy) yet installed with the core headers;
  - the inotify branch of file monitoring (32 `#if HAVE_SYS_INOTIFY_H`
    blocks): the macro was 0 or undefined in every port, only the
    GFileMonitor branch was ever compiled;
  - 23 blocks of commented-out functions ("Redundant: Not being used") in
    `stringman.c` and the copies of `stringman.h`.

### Changed

- **Lighter binaries on all nine ports.** Each function is compiled into its
  own section and the linker drops those nothing reaches
  (`-ffunction-sections -fdata-sections`, `-Wl,--gc-sections`, in the
  `CMakeLists.txt` of the core and of each port). Measured after `strip`, in
  KiB: gtk3 483 → 463, gtk4 495 → 467, qt6 539 → 519, fltk1 479 → 419,
  efl1 375 → 343, sdl3 1203 → 999, lvgl 2431 → 2047, ncurses 387 → 347,
  html 399 → 359. efl1 and html were 5 and 1 KiB below their ceiling
  (`tests/poids-plafonds.txt`).
- **gtkdialog is no longer the pitch, it is the origin.** The Debian package
  descriptions say what sermo does, then "Scripts written for gtkdialog run
  unchanged"; only `sermo-gtkdialog` still recalls the fork of gtkdialog
  0.8.3. Same in the recipes outside Debian ("gtkdialog successor" removed),
  in the Texinfo manual ("started as a fork" instead of "successor") and in
  the qt6 AppStream file, which still said "three ports". The original
  authors, the `gtkdialog` command and `MIGRATION.md` do not change. In
  passing, the twelve over-long lines `lintian` reported in these
  descriptions are rewrapped.
- **Recipes outside Debian on 3.2.0**: Arch, Alpine, RPM, FreeBSD, OpenBSD,
  Termux, Slackware, Nix and the Windows manifest still said 3.0.0; the Gentoo
  ebuild is renamed `sermo-3.2.0.ebuild` (it takes its version from its name).
  The Homebrew formula uses the archive of the `v3.2.0` tag.
- **macOS workflow**: the number of the test archive is read from the formula
  (it was fixed at 3.0.0, and `brew test` compares that number to `--version`).

## [3.2.0] — 2026-11-04

### Changed

- **Bundled MAVLink headers refreshed** (`sermo-source/tiers/mavlink/`):
  c_library_v2 `8c63a49` (12 Oct) → `a2d0ecf` (28 Oct). Same set of 254
  files; comment changes (`coordinate_frame` "superseded"),
  `MAV_AUTOPILOT_BETAFLIGHT=22`, `MAV_SYS_STATUS_SENSOR_MOTOR_OUTPUTS`
  redefined. Fake-drone tests replayed: all hold. `debian/copyright` follows.

### Fixed

- **The documentation still said "no piloting"** in ten places written for
  3.1: user manual (fr/en), the ports' `man` pages (section 1) and the XML
  language ones (section 5, gtk3 and gtk4), the Texinfo manual, the `mavlink`
  example README, the reference served to AI assistants by sermoman-mcp, the
  `sermo_schema` complement (sermoia-mcp). They now describe 3.2.0 piloting and
  its safeguards, as `SECURITY.md` does. Found while preparing the website,
  before the tag.
- **Camera example: `ffplay` is a separate package** since ffmpeg 7:9 in
  Debian testing (seen 2026-11-03): `ci/dependances.txt` installs it (without
  it the "camera preview" bench returns 77, counted as a failure in CI); the
  example's messages and README say `apt install ffplay`. And when `bwrap` is
  installed but denied its namespaces (container under seccomp or AppArmor:
  "Creating new namespace failed"), `CA_BAC=auto` says so and plays without a
  sandbox instead of letting the player die; `require` refuses. Measured in
  three debian:testing containers (plain, no seccomp/AppArmor, privileged):
  the bench passes as soon as namespaces are allowed — the death of ffplay
  under bwrap seen on GitLab CI (2026-10-21) is not reproduced; the trace will
  now keep the reason (below).
- **`ci/bancs.sh`: a "NON JOUÉ" bench copies its full reason into the trace**
  ("↳ …" line). Until now it stayed in the log, which the public job page does
  not show without an account, and the verdict line was cut at 80 characters.

### Added

- **`sermo.schema.json`: the XML language as read from the code**
  (`outils/schema/generer.py`). Tags and attribute-bearing tags (lexer),
  aliases, content tags and containers (grammar), stock buttons, sources and
  targets, action prefixes (`stringman.c`), signals (`signals.c`), and widget
  by widget the attributes each port reads (`get_tag_attribute`), with the
  list of ports; gtk3/gtk4 accept any GObject property (`attributs_libres`).
  Only hand-written part: each widget's family, and a widget without a family
  fails the generation. `tests/garde_schema.sh` (in `ci/bancs.sh`): identical
  regeneration, every tag used by the repository's 294 dialogs known, witness.
  No XSD: measured, 266 of those 294 dialogs are not strict XML
  (`<button ok>`, `<input file>`). Shipped by `sermo-doc`
  (`/usr/share/doc/sermo-doc/sermo.schema.json`).
- **sermoia-mcp: `sermo_schema` serves that file**, embedded at build time
  (CMake), plus the editorial complement (sources and targets, minimal
  example, output, rule); the hand-typed constant is gone. Its test checks
  that the widgets served are those of the file, at the same commit.
- **"sermo with an AI assistant" tutorial: a real session**, played on
  2026-11-04 with sermoman-mcp and sermoia-mcp over the MCP protocol (leave
  request: manual search, schema, examples, XML, `sermo_check`, `sermo_render`
  with a cut-off calendar then fixed, `sermo_run` with a timeout then the
  values, `sermo_vote`). Summary in `sermoia-mcp/README.md` (fr/en), full
  version with pictures on the website (AI assistant page). Only client
  shown: Claude Code; nothing made up.
- **Live badges at the top of the READMEs** (fr/en): GitLab pipeline state
  (native badge) and latest release (shields.io, which reads the GitLab API;
  GitLab's native "release" badge requires a session, measured: 403 to the
  sign-in page). Nothing written by hand. No GitHub Actions badge: the mirror
  has no run at all (API: 0), it would show "no status".
  `tests/garde_badges.sh` (release check, outside `ci/bancs.sh`) downloads each
  badge: 200, SVG, and a text that does not confess missing data ("unknown",
  "not found", "no status"); both READMEs must carry the same addresses;
  witness: a nonexistent project is seen dead.
- **One file of figures for the benches: `_journaux/bilan.json`**
  (`ci/bilan-json.sh`, run at the end of `ci/bancs.sh`). XML cases, behaviour
  cases, hardening guarantees, clicked widgets, escaping cases, opened
  examples, `--glade-xml` and `<terminal>` are READ from the logs, port by
  port, with each bench's verdict (`_journaux/bancs/verdicts.tsv`, new). The
  same data fits on one `BILAN-JSON: {…}` line at the end of the trace, which
  the public CI job page keeps. `ci/bilan-md.sh` rewrites from that JSON the
  "Dernière passe des bancs" block of `BILAN_SANTE.md` ("Par backend" table,
  between two invisible markers); the website takes the same file for "What
  the benches check". Before: copied by hand, and wrong (the report still said
  61 cases and 176 benches when CI ran 78 and 265). Bench:
  `tests/garde_bilan_json.sh` (fabricated logs, a tampered figure is seen).
- **`tests/garde_mavlink_amont.sh`**: release check for the frozen copy of
  `mavlink/c_library_v2` (`sermo-source/tiers/mavlink/`). Downloads the
  archive of the commit noted in `LISEZMOI`, compares SHA-256 and every file
  byte for byte, then reads the upstream head and reports the gap (commits,
  dates, files touched in the bundled dialects). 77 without network; not in
  `ci/bancs.sh` (upstream moves every week). Follows an external audit.
- **`<action mavlink>`: piloting (arm, take off, change mode, disarm)**
  (milestone M3a; ArduPilot Copter). `pilote=armer|desarmer|decoller` or
  `pilote=mode&mode=guided|loiter|poshold|brake|rtl|smart_rtl|land`; allow-list
  line `pilotage lat … lon … rayon … hauteur … decollage … modes …` (sermo's
  fence, fixed takeoff height, allowed modes; STABILIZE, ACRO, ALT_HOLD, AUTO
  never). Each order: two presses; 2.5 s at most from click to send (3.5 s to
  disarm), drone state read less than 0.5 s before; autopilot fence active and
  not wider; drone inside the fence (otherwise RTL/SMART_RTL/LAND only); arm
  and take off on the ground in GUIDED, never forced; disarm when seen landed
  for 2 s; refused with another station, another autopilot or signed messages.
  Landed state and position requested from the drone just before sending.
  Tests: fake drone 90 cases (including a slow radio by simulated latency),
  SITL 43 cases in real flight. Example `examples/mavlink/drone-pilotage.sh`.
- **`<action mavlink>`: going to a point** (milestone M3b; ArduPilot Copter).
  `pilote=aller&lat=…&lon=…&hauteur=…` (numbers or dialog variables); point
  and height (1 m at least) inside sermo's fence; drone armed, flying, already
  in GUIDED (the order never changes mode); `SET_POSITION_TARGET_GLOBAL_INT`
  with height relative to home, position only; success when the target read
  back from the drone is the same. Tests: fake drone 107 cases (frame and mask
  checked), SITL 47 cases (the drone flies to the point).
- **`<action media>`: photo and video from a camera** (sheet 06, J3):
  `commande=photo&fichier=/…jpg|png`, `commande=enregistrer&fichier=/….mkv&duree=1..600`
  (camera in MJPEG, frames copied without re-encoding), `commande=couper`.
  Running camera only; absolute normalised path, closed extension, folder of the
  user not writable by group or others, file created by `O_EXCL` in 600.
  "ENREGISTREMENT" in the title and the picture. The confirmation is the
  dialog's job: example **`camera-capture`** (`approbation` gate, exact path and
  duration shown).
- **RTSP with a password**: `identifiants=` applies to `rtsp(s)://`. mpv starts
  without a source (`--idle=once`); the address holding the password exists
  only in memory and goes through the private socket (`loadfile`). Key
  `transport=tcp|udp`.
- **Video inside the window under Wayland (gtk3)**: `<drawingarea embed="true"
  media="NAME">` exports `zone` outside X11; `<action media>` then starts
  `sermo-media-images` (libmpv, software rendering) inside the cage, without
  access to the screen; the area reads its picture file (`sermo_images.h`) with
  `pread`, bounded header. Measured under sway: 30 frames/s, gtk3sermo 14.5 %,
  decoder 11.4 % of a core (640x480). New build dependency: libmpv-dev.
- **qt6**: `<drawingarea embed="true">` has its own X11 window and exports it;
  video is embedded there as with gtk3.

### Tests

- `garde_sermo_media.sh`: photo, recording, couper, path refusals, RTSP through
  the socket (no secret in arguments nor in a file); `garde_camera_capture.sh`
  (without opening the camera).

## [3.1.2] — 2026-10-20

Security fix.

### Fixed

- **mpv's cage (`sermo-cible-media`): session sockets reachable.** Under
  `--ro-bind / /`, `connect()` to a socket of `/run/user/<uid>` succeeded inside
  the cage (measured): D-Bus session bus, agents. Now `--tmpfs /run/user` (and
  the session folder if it lives elsewhere); only the player's folder, pulse
  and Wayland are mounted back; `DBUS_SESSION_BUS_ADDRESS` is removed. PipeWire
  is not mounted (`pipewire-0` also gives the screen and cameras):
  `--ao=pulse,null` (otherwise mpv hung after PipeWire failed). Still open:
  abstract sockets, reachable for a network source (no `--unshare-net`), see
  [SECURITY.en.md](SECURITY.en.md).

- **efl1sermo: `<drawingarea>` takes the requested size.** The size read was
  set with `evas_object_resize`; inside a box the minimum size is what counts,
  and the area fell back to zero. Test `garde_render_zone.sh` (seven ports that
  render an image; old efl1: red).

### Changed

- **Documentation reread a second time against the code**, in French and
  English (camera, `<notebook>`, `width-request` port by port, XML pages,
  `<terminal>` port by port, `dans=` and `embed="true"`).
- When paused, the position read by `<input media>` may lag by 0.1 to 0.2 s
  (pulse subtracts its latency; 1.86 for a seek to 2, measured).

### Tests

- `garde_sermo_media.sh`: probe inside the cage (a session socket refused,
  pulse reached, bus variable absent), 4 red twins; step 16 at ±0.25 s.

## [3.1.1] — 2026-10-19

Fix release: video inside the dialog window.

### Added

- **`<action media>`: `dans=$VARIABLE` key**, the variable of a
  `<drawingarea embed="true">`. gtk3 under X11 exports the area's X11 id into it; mpv draws
  there (`--wid`), inside its bubblewrap cage when bwrap is installed, outside
  the sermo process.
  Empty or missing variable, or no X11 display: **fallback** to the separate
  window of 3.1.0, with the message "fenêtre séparée". A value that is not a
  number from 1 to 2³²−1: refused, mpv is not started. Embedded, mpv reads
  neither mouse nor keyboard from the window (measured under xfwm4: otherwise a
  click left on the button re-ran the action two or three times). Embedded
  camera: `CAMÉRA ACTIVE — <name>` written in the picture, since the title is
  no longer visible.

### Changed

- **`<drawingarea embed="true">` (gtk3, X11)**: the variable holds the area's
  X11 id once shown (empty string before, and under Wayland). Without `embed`
  nothing changes: the variable stays empty (the behaviour test required it: a
  number that changes at every run would be printed when the dialog closes).
- **`<drawingarea>` (gtk4)**: reads `width-request` and `height-request`, like
  gtk3, qt6, fltk1 and efl1 (sdl3, lvgl, ncurses and html read `<width>` and
  `<height>`); `width` and `height` are still accepted. Manual fixed (it
  said `width=`).

### Tests

- `garde_sermo_media.sh`: embedding, fallback, `dans=` refusals, camera
  indicator, mpv input switched off; number read under a French locale.

## [3.1.0] — 2026-10-19

Home automation, drones, sound and video, field by field; reading before
writing in each field. Done so far:

### Added

- **`<input mqtt>`: read home automation from the XML, read-only.**
  `<input mqtt>mqtt://host:1883?sujet=maison/salon/temperature</input>` shows
  the topic's retained message, otherwise the next one (at most `delai=`).
  Helper `sermo-source-mqtt` (libmosquitto), new package of the same name; same
  mechanics as Modbus and OPC UA (cache, `perime=`, pause after a failure,
  window never frozen). It subscribes and reads, it never publishes. `+` and
  `#` wildcards refused. **Credentials**: `identifiants=/path` to a
  `user:password` file, refused unless owned by the user and unreadable by
  others — never in the address, which `ps` shows. On `mqtt://`
  (unencrypted), credentials are **refused before any connection**: they
  would cross the network in clear. Only exception: the address carries
  `clair=oui`, written by the dialog's author for a trusted local network;
  `clair=` only accepts "oui" and only applies to `mqtt://`. The rule applies
  to `sermo-source-mqtt` as to `sermo-cible-mqtt`
  (`sermo-source/mqtt-commun.c`). Tests:
  `garde_sermo_source_mqtt.sh` (against two mosquitto brokers started for the
  test and a silent server; four mutations, all caught), `garde_input_source.sh`
  (nine ports) and the core unit test.
- **Encrypted `<input mqtt>`: `mqtts://`** (port 8883). `confiance=` (certificate
  of the authority that signed the server) is required: no "accept everything"
  mode; the server name is checked against its certificate. `certificat=` and
  `cle=` (key in `chmod 600`) for a server that requires a client certificate.
  Tests: three encrypted brokers started for the test (right authority,
  certificate for another name, client certificate required); eight mutations,
  all caught.
- **`<action mqtt>`: control home automation with a click** — sermo's only
  write, program `sermo-cible-mqtt` in its own package. Refused when the XML is
  read outside a `<button>` or a `<menuitem>` (timer, field, checkbox…), and
  the name `sermo-cible-` written by hand in an `<input>` or an `<action>`.
  Closed allow-list in a file (`~/.config/sermo/cibles-mqtt` in 600,
  `/etc/sermo/cibles-mqtt` owned by root) — the home folder comes from the
  account database, not `$HOME`; values bounded per topic (`on|off`,
  `18..24`); `valeur=$NAME` for a dialog variable; QoS 1, never repeated.
  Tests: `garde_sermo_cible_mqtt.sh` (witness subscribed to everything, lists in
  an isolated namespace; in CI, a throwaway root container),
  `garde_action_cible.sh` (nine ports: refused when read, nothing without a
  click, one click = one call; click not measurable under Xvfb for efl1 and
  html); eight mutations of the program, two of the XML reader, all caught. The
  code shared by reading and writing lives in `sermo-source/mqtt-commun.c`.
- **`<input mavlink>`: drone telemetry, read-only.** `udp://`,
  `tcp://` (simulator), `serie://` (USB radio); fourteen fields (voltage,
  battery, position, height, armed, mode…). Only the autopilot is listened to
  (ground station, camera ignored); nothing is sent on the link. Program
  `sermo-source-mavlink`, new package; MAVLink C headers bundled
  (`sermo-source/tiers/mavlink`: LGPL-3 with the MAVLink exception, MIT once
  built into the binary; Heimdal SHA-256 under BSD-3). Dashboard
  example and fake drone (pymavlink, an independent implementation) in
  `examples/mavlink/`. Test `garde_sermo_source_mavlink.sh` (three links, the
  drone receives no byte; six mutations caught).
- **`<action mavlink>`: drone ground settings and safety orders.** A click sets **one** autopilot parameter (drone disarmed), or gives
  **one** order: `rtl` (return to launch), `land` (land in place),
  `terminaison` (cut the motors, **two presses within 5 s**). Closed allow-list
  `cibles-mavlink` (parameter and range, allowed orders); families `ARMING_*`,
  `FLTMODE*`, `SERVOn_FUNCTION`, `BRD_SAFETY*`, `FENCE_*` never set, even when
  written in the list; refused while another ground station talks to the
  drone; success only on the drone's own proof (value read back, order
  "accepted"); no heartbeat sent. Program `sermo-cible-mavlink`, new package;
  the link code is shared with reading (`sermo-source/mavlink-commun.c`).
  Tests: `garde_sermo_cible_mavlink.sh` (fake drone, everywhere) and
  `garde_sermo_cible_mavlink_sitl.sh` (simulated ArduPilot Copter 4.7.2:
  setting read back, refusal in flight, return, landing, motor cut). Example
  `examples/mavlink/drone-commande.sh`.
- **`<action mavlink>`: sending a waypoint mission.**
  `mission=/path/flight.waypoints`, a "QGC WPL 110" file from Mission Planner
  or QGroundControl; waypoints only (height above home, wait 0 to 60 s), 100
  at most; allow-list line `mission rayon R hauteur H` (R m around the drone's
  current position, 0 to H m, H ≤ 120); drone disarmed; the mission is **read
  back from the drone** and compared point by point before reporting success;
  it is not started. Separate file reader (`sermo-source/mission-wpl.c`).
  Tests: 18 more fake-drone cases, 6 simulator cases.
- **`<action media>` and `<input media>`: sound and video.** A button plays
  a sound or a video with mpv:
  `<action media>media://name?commande=lire&source=file:///path/sound.ogg</action>`,
  then `pause`, `reprendre`, `arreter`, `aller` (0 to 86,400 s), `volume`
  (0 to 100), `muet`, `son`; `valeur=$NAME` for a dialog variable.
  `<input media>media://name?donnee=etat</input>` returns `stopped`,
  `playing`, `paused` or `error`, and on request `position` and `duree`; it
  only asks. Two programs, each in its own package: `sermo-cible-media`
  (starts and commands, depends on mpv, recommends bubblewrap) and
  `sermo-source-media` (reads the state, recommends `sermo-cible-media`).
  Like `<action mqtt>`, `<action media>` is refused outside a `<button>` or a
  `<menuitem>`. **Closed list of commands**: the program only sends mpv fixed
  requests and bounded numbers it writes itself (mpv's "run" command would
  start a shell). **Sources filtered before mpv**, which has no allow-list:
  `file://` (real path, regular file), `http(s)://`, `rtsp(s)://`,
  `v4l2://` (a camera, see below); never
  credentials in the address; HTTP(S) password through `identifiants=`, a
  file in 600, never as an argument; password-protected RTSP refused. **mpv
  runs in a bubblewrap cage**: system read-only, empty home folder, network
  cut for a local file or a camera. bwrap is required for a network source;
  for a local file or a camera, it is used when present, otherwise mpv runs
  without a cage and a message says so. mpv stops when the dialog closes; 4 players at most.
  Limits: the video shows in mpv's window, not yet in the dialog's; tried
  under X11, **Wayland not tried**. Test `garde_sermo_media.sh` (fake mpv,
  real mpv on a generated silent sound, real gtk3 window: a click starts,
  closing stops mpv); eleven mutations out of twelve caught (the twelfth,
  credentials in the address, is also refused by another check).
- **`<action media>`: the camera as a source.**
  `source=v4l2:///dev/videoN`; the node must be a real `/dev/videoN`, a
  character device, and the camera's image node (not a metadata node). The
  address given to mpv is built by the program from the real node, never
  copied from the text received. `taille=` (320x240, 640x480, 1280x720,
  1920x1080) and `format=` (mjpeg, yuyv422) in closed lists, refused for any
  other source. mpv's window carries the title "CAMÉRA ACTIVE". The cage only
  receives that node and has no network. A busy camera is refused, never
  forced: one single new attempt 1.5 s later, then a message
  (`sermo-source/sermo-cible-media.c`).
- **Fifteen ready-to-use examples**, shipped by `sermo-doc` under
  `/usr/share/doc/sermo-doc/examples/<folder>/`:
  - `approbation`: a human approval gate; before a risky action, a
    *Refuse* / *Allow* window, and the exit code gives the answer;
  - `bluetooth-scan`: the Bluetooth devices in range and those the machine
    already knows, read-only;
  - `bus-can`: listen to a CAN bus; a frame is only sent after the approval
    window;
  - `camera-apercu`: view a webcam or an IP camera on a click, recording
    nothing;
  - `certificat-tls`: a server's TLS certificate (chain, name, days before
    expiry), without privileges;
  - `dns-testeur`: resolve a name and compare up to six resolvers;
  - `domotique-mqtt`: read sensors and command with a click, in native MQTT
    tags, with a fake house for testing;
  - `gnss-moniteur`: the state of a GNSS/GPS receiver through gpsd
    (position, quality, satellites), with a demo mode;
  - `heure-ntp`: is the clock right? NTP, offset, time zone, read-only;
  - `journal-direct`: follow the systemd journal live, filtered by priority
    and by unit;
  - `lecteur-media`: play a sound or a video (play, pause, resume, stop,
    volume; state, position and duration);
  - `liaison-serie`: listen to a serial port; a line is only sent after
    approval;
  - `reseau-testeur`: TCP connections, port test, frame, HTTP, UDP datagram
    and ping, without special privileges;
  - `usb-moniteur`: the USB devices plugged in and live plug events,
    changing nothing;
  - `wifi-scan`: the Wi-Fi networks in range and channel use, read-only.
- **`tests/garde_spdx_scripts.sh`**: each tracked script (`.sh`, `.py`,
  executable with a shebang) must carry in its SPDX header the licence that
  `debian/copyright` gives it.

### Changed

- **system-tools only asks for one password** for the upgrade: a single
  `pkexec sh -c '…'` instead of two `pkexec`. The five showcase examples
  write their texts with their accents (Identité, Âge, Préférences…).
- **Recipes outside Debian** (Arch, Fedora/RPM, Alpine, Gentoo, Slackware,
  Nix): they build 3.0.0; they still targeted the 2.8.2 archive.
- **Documentation**: Windows, Android, BSD and macOS (ncurses port)
  described in the README, COMPILE, SECURITY and the user manual; SECURITY
  measured again on 2026-10-17 on the 3.0.0-1 packages (sermo never raises
  its privileges; system-tools, for its part, calls pkexec); the manual says
  that a `<text>` keeps the line ending of its `<input>`, while an `<entry>`
  removes it (behaviour inherited from gtkdialog, kept, with the workaround).

### Fixed

- **htmlsermo in serve mode now returns only the dialog's variables.** The
  small server printed, and put in the environment, every field it received:
  whoever fills in the page could add one (`PATH`, `LD_PRELOAD`…) with the
  browser's tools, and a script doing `eval "$(htmlsermo …)"` took it. The
  output is now that of the other ports: the variables declared by the dialog
  (value received, otherwise the starting value) and `EXIT`. And six fields
  had no name (`<comboboxtext>`, `<password>`, `<searchentry>`, `<switch>`,
  `<list>` with a child `<variable>`), and a `<togglebutton>` had no state: a
  browser never sent them. Test `garde_html_serve.sh` (red on the old binary:
  ten defects).
- **gtk4sermo: `<levelbar>` follows `range-min` and `range-max`**, like the
  reference port and the seven others; a 0..100 gauge stayed on 0..1, full
  from 1. Test `garde_render_jauge.sh` on the seven ports that render an image.
- **`g_strdup` safe on `NULL` in five ports** (sdl3, lvgl, html, ncurses,
  efl1), like GLib: these ports imitated it with a bare `strdup`, which
  crashes on `NULL` where GLib returns `NULL` (qt6 and fltk1 already had the
  guard). Seen by gcc (`-Wnonnull`) on the `<notebook>` code. Running out of
  memory stops at once, like GLib.
- **gtk4sermo: `<drawingarea>` reads `width-request` and `height-request`**,
  like the other ports; `width` and `height`, the old spelling, are still
  read.
- **`<notebook>`: the `<input>` read at startup selects the page on every
  port.** gtk3sermo lost it: GtkNotebook refuses to switch to a page that is not
  shown yet, and the first pass comes before the window is displayed (`echo 1`
  left page 0); the page is now kept and applied once shown, as gtk4sermo
  already did. The seven other ports had copied that loss: they now apply the
  page read, and the `page="…"` attribute, which they ignored, wins on the first
  pass as in GTK. lvglsermo: resizing the view no longer switches tabs (LVGL
  recomputed the tab at the end of scrolling and landed on the wrong one in a
  large dialog); a user's click on a tab still counts. Bench: case 78.
- **`<input mqtt>` refused a broker reachable on only one of its addresses**
  ("localhost": ::1, where nothing listens, before 127.0.0.1). The non-blocking
  connect only tried the first address; it now tries them all, bounded by
  `delai=`.
- `sermo-source-mqtt` could end killed by SIGPIPE (exit 141) after a successful
  encrypted read.
- The `<input mqtt>` test would not have run in CI: started as root, mosquitto
  switched to the "mosquitto" account and could no longer read the test keys.
  It now keeps the account that started it.
- **XML language man pages shipped**: `haplo-dialog-xml(5)` (package
  `sermo-backend-gtk3`) and `gtk4sermo-xml(5)` (package `sermo-backend-gtk4`).
  The section 1 pages pointed to them, but they were not installed.
- **Player packages**: `sermo-cible-media` depends on mpv (without it,
  nothing plays); `sermo-source-media` recommends `sermo-cible-media`, not
  mpv. `ci/construire.sh` checks the eight helpers, not five.
- **The player code no longer uses `strcpy` or `strtod`**: bounded copy by
  `memcpy` (the length is checked just before); numbers read in the C locale
  (`strtod_l`): "12.5" reads the same whatever the machine's language.
- **`debian/copyright`**: sixteen files written for sermo under CC0 were
  declared GPL-2+ (examples block inherited from gtkdialog). The file is again
  produced by its generator (`packaging/copyright-dep5.py`) and completed:
  MAVLink declared as its text says (LGPL-3 in source form, MIT by exception
  once built into the binary); code built into `lvglsermo` and not declared:
  ThorVG's SVG parser (EFL BSD-2), Lottie interpolation (MPL-2.0), rapidjson
  (Expat), Montserrat and Font Awesome fonts (OFL-1.1); `lv_conf.h` under MIT;
  the TJpgDec text is its licence (`LICENSE.txt`), no longer its whole source.

### Security

- **The helpers were not hardened** (`sermo-source-modbus` and
  `sermo-source-opcua` in the published 3.0.0): no CET (IBT, SHSTK) and no
  FORTIFY, for lack of the options the ports carry. The hardening test only
  covered the ports, so it never saw it. The eight helpers now have the 8
  guarantees, and `ci/bancs.sh` checks them.

### Measured

- Full `ci/bancs.sh`: 262 tests, 0 failures (final run of 3.1.2, 2026-10-19).
- 2026-10-18: in the full run, one test was red, the forbidden-functions
  test on the player code (`strcpy`, `strtod`); fixed, then run again green.
  Behaviour: 78 cases, at parity on the 9
  ports. Build of the nine ports, light lvgl, sermoia-mcp and the eight
  helpers: 0 warnings (cc 16.2, cmake 4.3.4). 27 binary packages
  (`debian/control`), 20 of them architecture-specific.

### Not in this release, planned for 3.2.0

- Piloting a drone: arming, taking off, changing mode, moving.
- Video embedded in the dialog's window.
- Trying the sound and video player under Wayland.

## [3.0.0] — 2026-10-15

It joins two lines of work. The ncurses port leaves Linux: Windows 10/11,
Android (Termux), FreeBSD and OpenBSD; commands go through a single launcher,
whose shell is set by `SERMO_SHELL`. And sermo reads a PLC from the XML,
read-only: `<input modbus>`, `<input opcua>`. Neither the XML language nor the
contract between the core and the ports is broken (three optional functions
are added to the contract): moving to 3 is the maintainer's choice of number,
see [VERSIONING.en.md](VERSIONING.en.md).

### Added

- **`<input modbus>` and `<input opcua>`: read a PLC from the XML, read-only.**
  `<input modbus>tcp://host:502?registre=1&diviseur=10</input>`,
  `<input opcua>opc.tcp://host:4840?noeud=ns=1;s=name</input>` (certificates:
  `mode=chiffre&certificat=…&cle=…&confiance=…`). The core turns the tag into a
  command that runs a helper (`/usr/libexec/sermo`, new packages
  `sermo-source-modbus` and `sermo-source-opcua`), the address encoded as a
  single argument with no metacharacter: never `/bin/sh`, the
  `SERMO_ALLOWED_CMDS` allowlist applies, and the nine ports read it unchanged.
  Unknown parameter refused; 5 s pause after a failure; **the window never
  freezes**: a value under 10 s old (`perime=`) is shown at once and reread in
  the background, only the very first read of an address waits for the device
  (measured, device that never answers: 10 clicks on "Fermer", 10 closes in
  103 to 135 ms; before, 1 in 10 at 1.2 s); shared cache (`cache=`, 900 ms) and one read
  at a time per device: six widgets on the same address, one connection
  (measured through a counting relay). Benches: `garde_input_source.sh` (nine ports),
  `garde_sermo_source.sh` (helpers against a fake PLC and a fake server), unit
  test `test_sermo_source.c`.
- **`sermo-backend-lvgl-leger`**: the same `lvglsermo` built without ThorVG
  (option `SERMO_LVGL_LEGER`): 1,663 KiB instead of 2,399 (−31 %), same values
  (behaviour bench at parity), without SVG icons from themes. It replaces
  `sermo-backend-lvgl`: install one or the other.
- **Quality benches**: `garde_poids.sh` (weight ceiling per port,
  `tests/poids-plafonds.txt`) in `ci/bancs.sh`; `garde_sanitizers.sh` (nine
  ports under ASan + UBSan, fatal errors, a faulty witness that must stop), on
  request: `SERMO_BANC_SANITIZERS=1`.
- **Modbus and OPC UA examples shipped in `sermo-doc`** (sources only:
  `/usr/share/doc/sermo-doc/examples/modbus`, `…/opcua`).
- **Two industrial examples, read-only**: `examples/modbus/`
  (`modbus-lecture.sh` reads a Modbus/TCP PLC's registers through `mbpoll`)
  and `examples/opcua/` (`opcua-lecture.sh` and `opcua-lire`, a small open62541
  C client with no write service at all). Gauges and values refresh every
  second; a fake PLC (`faux-automate.py`, python3-pymodbus) and a fake server
  (`faux-serveur-opcua`) let you try them without hardware. Reading runs in the
  background: an unreachable device does not freeze the window.
- **OPC UA with certificates**: `opcua-lire -m sign|chiffre -c … -k … -T …`
  (and `OPCUA_MODE`, `OPCUA_CERTIFICAT`, `OPCUA_CLE`, `OPCUA_CONFIANCE` in the
  window). The client only trusts the certificates given with `-T`: there is no
  "accept everything" mode. `faux-serveur-opcua PORT --securise` and
  `certificats-essai.sh` let you try it.

- **Windows 10/11, native** (ncurses port): a single `ncursessermo.exe`,
  cross-compiled from Debian (mingw-w64, UCRT) and statically linked. UTF-8 text
  and console; commands through `CreateProcess` (default shell: cmd.exe, or
  busybox-w32 named by `SERMO_SHELL`); links through `ShellExecute`, for
  `http`, `https` and `mailto` only. The `<input>` limit (`SERMO_INPUT_MAX`)
  does not exist on Windows yet. Details:
  [packaging/autres-os/README.md](packaging/autres-os/README.md) (French only).
- **Termux (Android)**: a recipe for the ncurses port in termux-packages
  format. The graphical ports build there by hand, eight out of nine (not efl1:
  EFL does not exist in Termux); the steps are in the same README.
- **FreeBSD and OpenBSD**: a system port for the ncurses port.
- **`SERMO_SHELL`**: the shell that runs a command with shell syntax, until now
  a hard-coded `/bin/sh`. Used when it names an executable program by an
  absolute path; otherwise the one chosen at build time (`SERMO_SHELL_DEFAUT`,
  `/bin/sh` by default). A rejected value is reported once on stderr. Applies
  to all nine ports; the code that runs commands now lives in one place
  (`libsermocore/src/sermo_lanceur.c`).

### Security

- **Control-flow protection chosen by trial**: CET on x86, BTI/PAC on ARM64.
  Hard-coded, the x86 option stopped every ARM64 build. Objects compiled
  separately (`neutral_glist.c`, `image_load.c`, ImGui) are now hardened like
  the binary: on x86, the CET marking was set on a binary whose objects lacked
  the instructions; on ARM64, they made the whole binary lose the BTI/PAC
  marking.
- **sermoia-mcp: FORTIFY had no effect.** With no build type, CMake passed no
  optimisation and `_FORTIFY_SOURCE` did nothing. Release by default, like the
  ports.

### Fixed

- **`refresh` replays the `<input>` on all nine ports, like the reference.** On
  qt6, fltk1, efl1, sdl3, lvgl, html and ncurses, most widgets read their
  `<input>` only at creation (`<levelbar>`, `<hscale>`, `<vscale>`,
  `<spinbutton>`) or never (`<checkbox>`, `<switch>`, `<radiobutton>`,
  `<togglebutton>`, `<calendar>`, `<colorbutton>`, `<fontbutton>`,
  `<searchentry>`, `<statusbar>`, `<infobar>`, `<linkbutton>`, `<expander>`,
  `<notebook>`): a gauge driven by a `<timer>` stayed frozen while the
  neighbouring `<text>` widgets followed (seen on the Modbus example). Measured
  on 2026-10-13: 0 or 1 run of the command instead of 3. Reading now lives in
  `refresh`, which the core calls right after creation and on each `refresh:`;
  the measured rules of the gtk3sermo reference are followed: first line of the
  output; on the first pass a `<default>` wins over the `<input>` (calendar,
  colorbutton, fontbutton, searchentry and **every `<entry>`**), `<label>` for
  statusbar, `expanded=` for expander; toggle widgets set their state without
  playing actions on the first pass, then toggle like a click (actions
  included, the unchecked radio sibling first); a radio button is never
  unchecked by its `<input>`. Benches: behaviour cases 73 to 78, green on all
  nine ports. Remaining gaps: colour names ("blue") not read outside gtk;
  "2021-02-31" becomes 2021-02-28 on qt6; several `<input>` on one widget: only
  the first is read outside gtk.
- **qt6sermo no longer crashes on exit when a plain `<menuitem>` carries a
  `<variable>`** (segmentation fault on every `exit`); sdl3, lvgl, html and
  ncurses exported `false` for that menu item, the reference gives an empty value.
- **A `<progressbar>`'s value reaches the picture and the page.** Found by the
  website gallery ("Progress (should show 65 %)": empty bar). htmlsermo wrote
  the page before the bar had read its command: it now rewrites it once the bars
  are done. With `--render-png`, gtk3sermo, gtk4sermo, qt6sermo and efl1sermo
  captured before the first line; they wait for it, one second at most
  (`sermo_progress_en_attente()` in the core, and the same rule in the gtk3 and
  gtk4 bars). gtk4sermo did not even write a picture when a bar was present.
- **htmlsermo: numbers in the page are written with a dot.** Under a
  comma-decimal locale (fr_FR), `value="0,65"`, `step="0,5"`: browsers rejected
  them (empty bar, slider at the start).
- Two tests: `garde_html_valeurs_page.sh` (bar and slider in the page, under
  fr_FR) and `garde_render_barre.sh` (the 65 % bar does not look like the 0 %
  bar, on the seven graphical ports); each is red on the 2.8.2 binaries.
- **ncursessermo: `<edit>` is a multi-line area.** It fitted on one line
  ("[text]") and a multi-line text only showed its beginning. It is now a box of
  at least three lines, ten at most, that takes all its room when its column
  stretches it, like the reference's white area. Typing is still one line at
  the bottom of the screen.
- **Slackware 15.0: gtk3 and lvgl build.** Without gtk-layer-shell (missing from
  Slackware 15.0), the SlackBuild builds gtk3 without the Wayland anchoring and
  says so; lvgl takes `linux-dmabuf` from `unstable/` when wayland-protocols is
  old, and links `librt` when `shm_open` is not in libc (glibc 2.33). Man pages
  are no longer duplicated in the packages (`/usr/man` and `/usr/share/man`).
  Built, installed and run in a container.

- **Widgets in reverse with clang.** `push(_sum(pop(), pop()))` left the order
  of the two `pop()` calls to the compiler, which C does not fix. Built by clang
  (Termux, BSD, macOS…), every container laid out its children in reverse:
  initial focus on the last widget, notebook opened on the last tab, `<list>`
  never selected. The old `#ifdef __arm__` workaround is removed.
- **GTK 4: a read-only property** was never refused (`!flags &
  G_PARAM_WRITABLE` is always 0); it now is, as with GTK 3.
- **efl1 and lvgl with no reachable display**: abort (efl1), segmentation
  fault (lvgl). Now "cannot open display" and exit code 1, like GTK. lvgl
  opens the display only once: its connection is handed to LVGL's X11 driver
  (the first guard opened, closed, then LVGL reopened unchecked — occasional
  crash under the test benches).
- **lvgl on Android**: `shm_open`/`shm_unlink`, missing from bionic, are
  provided through `memfd_create` to LVGL's Wayland driver, without touching
  its code.
- **fltk1**: FLTK 1.4 required at configure time (with FLTK 1.3 the failure
  only came at compile time); `<terminal>` found with a separately installed
  FLTK; an `-include` coming from `fltk-config` no longer breaks the build.
- **Decimal numbers on FreeBSD and OpenBSD**: `strtod_l` was not declared
  (FreeBSD) or does not exist (OpenBSD); every decimal number in an XML would
  have been wrong.
- **Build without a single warning**, with gcc and with clang, for the core,
  the nine ports and sermoia-mcp. `ci/construire.sh` counts warnings whatever
  the language (bison's, in French, counted as zero). lvgl requires
  `wayland-protocols` at configure time.
- **Test benches**: `test_safe_exec` no longer assumes `/tmp` or `fopencookie`;
  the unreachable virtual display of GTK 4 and SDL 3 is recognised and the run
  retried. Its cause is found: Xvfb, started without `-noreset`, reset itself
  when its last client left and refused connections meanwhile; the benches now
  start it with `-noreset`.

### Measured

- Debian (gcc), `ci/bancs.sh` (14/10): 208 benches; on the joined line, 207
  green, then 208 out of 208 at 3.0.0. The first run's red one comes back now
  and then: lvglsermo stops on a segmentation fault when the X display does
  not open (LVGL does not check the opening); a defect older than this
  release, being fixed.
- ASan and UBSan (15/10): the nine ports built under both, behaviour bench
  run with fatal errors: **no error**, parity on all nine (the lvgl UBSan
  error, an integer overflow in a grid, seen on 14/10, is fixed). Leaks,
  measured on ncurses and html: about 31 bytes per widget refresh (variable
  export), being fixed.
- Weight (binary without symbols, as in the package): from 343 KiB (efl1) to
  1,167 KiB (sdl3) and 2,399 KiB (lvgl); one ceiling per port, checked by a
  bench.
- Android 15 arm64 (Termux, clang 21): nine targets out of ten built;
  behaviour bench 61/61 for gtk3, gtk4, qt6, sdl3, lvgl, ncurses, html and
  fltk1, under Xvfb.
- FreeBSD 15.1 and OpenBSD 7.9, in a virtual machine: ncurses 61/61; job
  scripts and toolboxes, 187 dialogs identical to gtk3sermo.
- Windows: behaviour bench 61/61 under Wine 10. On a real Windows 11: display,
  accents and output to a file. On a real Windows 10: commands (`cmd.exe`, and
  busybox-w32 through `SERMO_SHELL`), accents and opening an `https` link; a
  `calc.exe` is refused.

## [2.8.2] — 2026-10-11

PATCH release. Sixty job scripts and four toolboxes, now the acceptance test of
the ports, found gaps between the ports and the gtk3sermo reference: they are
fixed. Both MCP servers become packages.

### Security

- **sermoia-mcp: `sermo_render` ran the XML's commands.** An `<input>` ran
  during rendering: asking for a preview was enough to launch a command.
  Rendering now sets `SERMO_ALLOWED_CMDS` to a command that does not exist,
  which forbids everything (`sh -c` fallback included); the test checks it with
  a witness file. Only `sermo_run` runs commands, and says so.

### Measured

- `ci/bancs.sh`: 177 tests, 174 green on the first run, the three red ones
  explained and settled; `examples/metiers/verifie.sh`: 104 scripts, 187
  dialogs, nine ports, 0 gap.
  Details: [BILAN_SANTE.md](BILAN_SANTE.md) (French only).

### Added

- **Sixty job scripts** (`examples/metiers/`): five per job, for twelve jobs
  (system administration, development, support, integration, kiosks, workshop,
  small business and non-profits, teaching, multimedia, security, headless
  server, local web). Ready to run, safely: by default the command is printed
  instead of being run (`SERMO_A_BLANC=0` to act). They are also the **ports'
  acceptance test**: `examples/metiers/verifie.sh` plays each dialog on the
  nine ports and compares the values with gtk3sermo. Public domain (CC0-1.0).
- **Four toolboxes** (`examples/boites-a-outils/`): system (display, sound, Wi-Fi,
  time, keyboard…), server (nginx, certificates, SSH, fail2ban, log rotation,
  shares…), administrator (groups, permissions, packages, fstab, formatting,
  sudo…) and user (search, archives, password, reminder, printing…). Each: a
  launcher and ten tools. Same rules as the job scripts (dry run by default,
  confirmation before a destructive action, no `sudo` or `pkexec`, checked
  input); reviewed for security; played by the same bench on the nine ports.
  Public domain (CC0-1.0).
- **Signed checksums**: `SHA256SUMS.asc`, with the haplo-dialog key
  (`devel@haplo-dialog.fr`, fingerprint `66C7 F4AD 7A58 A037 967F 8339 3799 9F99
  7570 F1ED`, in the README); the public key is on the website.
- **`sermoia-mcp` and `sermoman-mcp` packages**: both MCP servers install
  (`/usr/bin/sermoia-mcp`, `/usr/bin/sermoman-mcp`). sermoia finds its
  installed catalogue, job scripts and toolboxes included; sermoman reports its version once
  installed. Job scripts and toolboxes ship in `sermo-doc`.
- **sermoman-mcp: `sermo_scripts`**, the inventory of the 104 scripts (need,
  wrapped command, suggested port, path), generated from their headers and
  included in the search; the "truth" test fails when it is out of date.
  **sermoia-mcp**: the catalogue has 16 topics (12 jobs, 4 boxes) and 187
  dialogs, and its test fails when it is out of date.

### Improved

- **sermoia-mcp**, behaviour:
  - timeouts on every tool, killing the whole process group (`xvfb-run`
    included); `sermo_run` takes a `timeout` argument;
  - `sermo_render` showed text instead of the picture of a small dialog (PNGs
    under ~800 bytes were discarded): the picture is judged by its header;
  - `sermo_run` without a display reports the error instead of "no value";
  - `sermo_check` returns "OK" or "ERREUR" with the parser's message, without
    the graphics libraries' noise;
  - `sermo_examples` searches by words ("contact form") in names and contents,
    ranks by relevance then vote, and gives the catalogue map without argument;
  - `sermo_vote` refuses a topic outside the catalogue;
  - protocol: `ping`, correct JSON-RPC error codes, versions 2025-06-18 and
    2025-03-26, `instructions` field, annotated tools (read-only, destructive);
  - temporary files in a private directory.
- **sermoia-mcp**, documentation: README rewritten (each tool with its
  arguments, answers and errors; recommended loop; security; timeouts;
  declaring it in Claude Code) and an English `README.en.md`. Test extended to
  five checks (picture, witness command, timeouts); four code mutations each
  make it fail.

### Fixed

- **ncursessermo: the output variables were wiped.** Run on a terminal without
  capture, it printed `NAME="…"` and `EXIT="…"` while the alternate screen
  was still open: they vanished with it. The contract gains an optional hook,
  `sermo_be_before_export()`, called before the export; the ncurses port
  restores the screen there. The other ports have nothing to provide.
- **`--do` receives `EXIT`.** The manual shows it (`[ "$EXIT" = "valide" ]`), but
  only the widgets' variables were exported: `EXIT` arrived empty, and a script
  could not tell which button had been clicked. It is now exported on every exit
  (button, close, abort), in the core and in the ports that print `EXIT`
  themselves. Found by the first job script.
- **efl1: a field's value came out as markup.** `<entry>`, `<password>` and
  `<searchentry>` returned "&laquo;" for "«", "&amp;" for "&"; a `<` in a default
  value was read as a tag. Plain text on write and read, as `<edit>` does.
- **XML entities decoded** in text and attributes: `&lt;` `&gt;` `&amp;`
  `&quot;` `&apos;`, `&#NN;` and `&#xHH;`. `<default>a &amp; b</default>` gave
  "a &amp; b"; it now gives "a & b", as any XML reader does. An unknown entity is
  left as is; a quoted string is not touched. A script that escapes its values
  (`&` → `&amp;`) now gets the original value back.
- **A value written on several lines keeps all its lines** (`<default>`,
  `<label>`…): only the last line was kept.
- **First row chosen as in the reference, on all nine ports.** `<list>`, `<tree>`
  and `<table>` choose their first row only when they are the first widget to
  take the focus in their window (visible and active); otherwise nothing is
  chosen. `<default>` chooses the wanted row everywhere, gtk3 and gtk4 included
  (gtk3 ignored it on `<list>`).
- **Radio button groups as in the reference, on all nine ports.** The first
  button of a group is checked when none has `<default>` (gtk4, qt6, fltk1,
  sdl3, lvgl, ncurses and html checked none); efl1 put every button of the
  window in a single group. A new container starts a new group.
- **Boxes laid out like the reference, on all nine ports.** `homogeneous="true"`
  gives equal cells over the whole length, a child that does not fill its cell
  being centred in it; `space-expand` / `space-fill` set on a `<vbox>` or an
  `<hbox>` apply to its children, with gtk3's exact rule (carried from one child
  to the next, defaults by type); an `<hbox>` packs whatever does not stretch to
  the right. Before, most ports ignored these settings: columns squeezed to one
  side, OK/Cancel buttons misplaced, frames not stretched.
- **Icon button: the icon and the label form one centred group** in the button
  (gtk3 pushed it right, gtk4 left); `image-position` is honoured everywhere.
- **Timers**: ncurses fired every `<timer>` on every frame (not at its
  interval); without a display, ncurses and html fired them in document order
  instead of shortest first. `milliseconds="true"` is read as a boolean on the
  four neutral ports.
- **fltk1: `<spinbutton digits>`** shared one format buffer between all fields:
  the last one created imposed its decimals on the others.
- **htmlsermo, `serve` mode**: `--do` receives the values sent by the browser (it
  received the defaults); `EXIT` is the button's exit (`exit:X` → "X"), no longer
  its label; a button whose actions do not close the dialog no longer submits
  the form.
- **gtk3: `<table>` is no longer sorted on its own.** Its rows were ordered
  by the first column on opening, even without `auto-sort`: the document order
  was lost, and the first chosen row differed from the other ports. As in
  gtkdialog, sorting happens only with `auto-sort` or on a header click.
- **`<text>` returns the text shown, on the nine ports**, as gtkdialog does: its
  label ("text" when it has none), then what `<input>` read. The neutral ports
  returned an empty value, and qt6, efl1, sdl3, lvgl, ncurses and html showed a
  `<default>`, which `<text>` does not have.
- **`<tree exported-column="N">` on the nine ports.** Only gtk3 and gtk4
  returned the requested column; the seven others always returned the first.
  Found by the "user" toolbox (the folder of a file found).
- **fltk1: an `<item>` containing "/" became a submenu** (`<comboboxtext>`,
  `<combobox>`): "Europe/Paris" returned "Paris". Items are added as they
  are, as `<input>` lines already were. Found by the "system" toolbox (time
  zone).
- **htmlsermo: the page has the shape of the window.** The window takes its
  width (`default-width`, `width-request`) instead of a fixed 640 px; a
  horizontal box no longer wraps and packs its children from the end, as
  gtkdialog does; what stretches (`space-expand`, and by default `<entry>`,
  `<edit>`, `<frame>`) takes the free space; tabs follow `tab-pos` (left, right,
  bottom); an image takes the requested size (`icon-size`, `<width>`/`<height>`)
  and keeps its ratio; a text keeps its line breaks and is centred as in GTK; a
  missing icon leaves an empty space, as gtk3 does. Reported on the website's
  "A complete system tool" picture.
- **Theme icons: looked up as GTK does, on the neutral ports.** The person's
  theme, then Adwaita, then hicolor; for each name, the `-symbolic` variant, then
  the generic name (`network-wired` → `network`). With no theme set (SSH, empty
  session), most icons were missing: Adwaita only has the symbolic variant of
  many of them. htmlsermo tints a symbolic icon with the text colour, as GTK does.
- **Icons: ports that could show them and did not** (found on the website's
  gallery): gtk4 showed a broken image in a button (it first asked the theme
  whether it had the icon, and the answer was always no); qt6 looked up an
  `<image icon-name>` only through Qt (one in five found) and now uses the core
  lookup, like its buttons; efl1 recolours symbolic icons in a light colour on
  its dark theme, where they were nearly invisible; lvgl draws SVG icons
  (ThorVG, shipped inside LVGL — the port now contains C++) and button icons,
  and tints a symbolic icon with the text colour. The core gains
  `sermo_icon_symbolique_teinte()`.
- **lvgl: tabs and stretched items.** A tab bar on the side takes the width of
  the longest label (36 px cut "Systeme" into "ystem") and its tabs keep their
  height, at the top; `tab-pos` right and bottom are read. An item with
  `space-expand` keeps at least its natural size: in a box sized to its
  content, LVGL squashed it to 0 px (the "Actions rapides" buttons and the
  "dmesg" frame of system-tools disappeared). As in gtkdialog, a row packs
  what does not stretch to the right, `<entry>`, `<edit>` and `<frame>`
  stretch by default, a column stretching in a row gives its width to its
  children, and the frames of a tab page fill its height; a bar, a slider or a
  field keeps its own height.
- **sermoia-mcp: `sermo_examples` ranks each example** (topic name, file name,
  content), no longer the whole topic: in a toolbox, "fail2ban" first showed
  the nginx site and the certificates. The test checks it.
- **fltk1: a row of columns (icon and label) overflowed** under the next
  frame: its height was read after the row had reset its children to its own
  height. Seen on the website's gallery ("Buttons and icons").
- **gtk3, gtk4: a label that is not valid Pango markup** is shown as plain text,
  without a warning.

## [2.8.1] — 2026-10-10

PATCH release. A review of the website screenshots, port by port against the
gtk3sermo reference, found widgets drawn wrong or not at all that the tests
did not see: they read values, not pictures.

### Security

- **lvgl: `<searchentry>` wrote to the wrong place.** Typed text went to
  `state.entry.buf`, which shares its memory with `state.list.items` (a
  pointer): it overwrote it. It now goes to `state.list.filter`, as on the
  other ports.

### Fixed

- **`<tree>` in columns, under its headers, on every neutral port** (qt6,
  fltk1, efl1, sdl3, lvgl, ncurses, html). The raw "a|b|c" line was shown;
  fltk1 even read the "/" of a path as a tree level. The exported variable is
  still the first column, as in the reference.
- **`<statusbar>`**: `<default>` wins over `<label>`, as in the reference. The
  bar stayed empty on the seven neutral ports; on qt6 the text was then drawn
  twice on top of itself.
- **`<text>`** shows what `<input>` read (lvgl, html, sdl3, ncurses), without
  the trailing newline (fltk1 showed "^J"); the variable keeps the whole text.
- **`<expander label="…">`**: the attribute is read by the seven neutral
  ports; sdl3 honours the open state; ncurses draws the title, which Enter
  opens and closes.
- **`<levelbar>`**: `range-min` / `range-max` are read (lvgl, html, ncurses,
  sdl3).
- **`--render-png` exits with code 0** on fltk1, qt6 and efl1. The picture was
  written, but the parser then started again and ended on "syntax error near
  `<window>`", code 1.
- **lvgl**, now drawn or redrawn: `<edit>` (invisible), `<calendar>`,
  `<pixmap>` and `<image>` (PNG), `<togglebutton>` (a pressed button, no longer
  a check box), `<linkbutton>` (underlined link), `<menubutton>` (drop-down),
  `<stack>` and `<wizard>` (one page at a time, wizard buttons), `<grid>`
  (rows), `<overlay>` (stacked layers), `<vscale>` (vertical), `<infobar>`
  (tinted by `message-type`), `<aspectframe label>`, vertical separator in a
  row, round and exclusive radio button, a single chosen row in `<list>`. A
  box's `width-request` is a minimum, and a requested window size no longer
  shrinks below its content: the 480×420 form was cut under its buttons.
- **html**: vertical `<vscale>`, `<infobar>` tint, `<aspectframe label>`.

### Measured

- `ci/bancs.sh`: 176 tests, 175 green on the first run; the red one (a guard
  that did not find its window in time, a test defect that also hits 2.8.0)
  is green when replayed alone. Behaviour 61/61 at parity on all nine ports.
  Details: [BILAN_SANTE.md](BILAN_SANTE.md) (French only).

## [2.8.0] — 2026-10-10

MINOR release. Two more ports — nine in all —, a second MCP server, package
recipes for six other systems, and the history of gtkdialog.

### Added

- **`htmlsermo`, the HTML port.** It writes the dialog into a standalone HTML
  page (embedded CSS, no external file; no JavaScript, except the `interactive`
  mode, which composes the result inside the page) instead of opening a
  window: `SERMO_HTML_OUT` picks the file (default `sermo-output.html`).
  `SERMO_HTML_MODE=serve` serves the page on the loopback and returns the entered
  values, like a real dialog window. No graphics library: it installs on a
  machine without a display. Package `sermo-backend-html`; `sermo` alternative at
  priority 1, it only takes it when installed alone.
- **`lvglsermo`, the LVGL port.** LVGL v9.6.0, embedded (not in Debian), MIT.
  Wayland or X11; framebuffer and evdev input on request only
  (`SERMO_LVGL_FBDEV`, `SERMO_LVGL_EVDEV`). Package `sermo-backend-lvgl`;
  priority 8.
- **`sermoia-mcp`**, a second MCP server, next to `sermoman-mcp` which serves the
  manual: it lets an AI write, check and see a dialog (`sermo_schema`,
  `sermo_check`, `sermo_run`, `sermo_render`, `sermo_examples`, `sermo_vote`).
  Its schema is checked against the parser's tags; it is not packaged. Test:
  `sermoia-mcp/tests/verifie.sh`.
- **Recipes beyond Debian** (`packaging/autres-os/`): Arch, RPM, Gentoo,
  Slackware, Alpine and NixOS, on a single build sequence (`construire-os.sh`).
- **`HISTOIRE.en.md`**: the history of gtkdialog, from László Pere to today,
  with sources.

### Fixed

- **Attributions**: `gtk3sermo`'s Wayland anchoring was written in gtkdialog at
  woof-CE (Puppy Linux), not at BunsenLabs; Thunor maintained gtkdialog from 2011
  to 2013; 0.8.3 dates from January 2013.
- **SECURITY.en.md** said `safe_exec.c` came in two copies: there is only one.

### Measured

- `htmlsermo` and `lvglsermo`: behaviour test 61/61, XML test 55/55. The guards
  that click or measure a window do not apply to html.

## [2.7.7] — 2026-10-04

PATCH release. An out-of-bounds read in the progress bar, and three fixes the
GTK4 core did not have yet.

### Security

- **Progress bar (gtk3, gtk4): out-of-bounds read.** The thread reading the
  `<input>` of a `<progressbar>` stripped the trailing newline without checking
  that the line was not empty. A line starting with a NUL byte made it read one
  byte before the buffer, and write it if that byte was a newline. This content
  comes from a command, hence from data the script author does not always
  control. Measured under AddressSanitizer on both ports
  (`stack-buffer-overflow`, `READ of size 1`); a guard closes the defect.

### Fixed

- **GTK4: two windows open at the same time with the same variable.** The second
  one took over the first one's variable and silently overwrote it: on exit, the
  variable carried the value of the wrong window. It is now stored as
  `NAME__W<id>`, with a warning — which gtk3 already did.
- **GTK4: a widget's `<default>` value was not visible to a neighbour's first
  `<input>`.** An `<input>` command reading `$A` found an empty variable where
  gtk3 found the default value of `A`.
- **GTK4: `g_setenv()` replaces `putenv()`** when exporting a variable (memory
  leak, and an environment entry pointing to a heap string).

These three fixes existed in `libsermocore/src`; they were missing from the
`libsermocore/src-gtk4` copy.

### Tests

- `tests/garde_progressbar_ligne_vide.sh`: static check with a witness (on an
  ordinary binary, reading one stack byte goes unnoticed).
- `tests/garde_fenetres_homonymes.sh` (gtk3, gtk4) and behaviour case
  `54-defaut-vu-par-input`, green on all seven ports. All three are red on the
  old code.

## [2.7.6] — 2026-10-03

Security PATCH release. Bypass of the `SERMO_ALLOWED_CMDS` allowlist through the
environment.

### Security

- **A widget variable named `LD_PRELOAD` got past the allowlist.** A script could
  name a variable `LD_PRELOAD` (or `LD_LIBRARY_PATH`, `LD_AUDIT`…); its value was
  exported, then inherited by the allowed command, which then loaded arbitrary
  code. When the allowlist is active, every `LD_*` variable is now removed from
  the command's environment and `PATH` is pinned to `/usr/bin:/bin`. Without an
  allowlist, nothing changes.

### Internal

- **Single source, first step.** The `WIDGET_*` enumeration lives in one header
  (`libsermocore/include/widget_types.h`) instead of being copied into every
  port, and five core files (`safe_exec`, `stack`, `attributes`, `stringman`,
  `actions`) no longer have a GTK4 copy: the GTK4 variant builds them from
  `libsermocore/src`. No behaviour change expected.

## [2.7.5] — 2026-10-01

Security PATCH release. Heap buffer overflow in `linecutter()`, inherited from
gtkdialog.

### Security

- **`linecutter()` overflowed beyond 127 separators (CWE-787).** This function
  splits `|`-separated values: `<table>` and `<tree>` columns, `<colorbutton>`,
  among others. It allocated 128 slots and never checked that limit; a value with
  127 separators or more wrote past the array. That content can come from a
  command or a file, hence from data the script author does not always control —
  which is what makes it a security risk, not merely a defect. The array now
  grows as needed. Fixed in **both** copies of the core (`libsermocore/src` and
  `libsermocore/src-gtk4`).

### Tests

- Regression unit test (`linecutter` over 200 fields), verified **red on the old
  code** under AddressSanitizer, then green on the fix.
- `run_unit_tests.sh` now exercises `stringman` against both copies of the core,
  as it already does for `safe_exec`.

## [2.7.4] — 2026-09-30

PATCH release. A gtk4 `<calendar>` could set the wrong month, depending on the
day the dialog was opened.

### Fixed

- **gtk4 — a `<calendar>` set the wrong month on days 29 to 31.** A `<default>`
  of 2000-02-29 gave 2000-09-29 on 30 September. The calendar starts from today,
  then receives the year, the month and the day, one at a time: starting from
  30 September, it went through 30 February 2000, which GTK silently refuses, and
  the month stayed September. Depending on the current day and the requested
  date, month ends and 29 February were affected; so was the reset to today. Day
  1, which exists in every month, is now set first. The six other ports were
  right. Seen on 2026-09-30 by the GitLab CI: the behaviour test was green the
  day before, on the 29th.

### Added

- **A calendar guard** (`tests/garde_calendrier_date_du_jour.sh`), run on the
  seven ports: it sets the binary's current date (`faketime`) to 31 January,
  30 September and, as a control, 15 June. On 2.7.3, gtk4 fails on both trap
  days.
- **CI: three missing packages** in `ci/dependances.txt`: `imagemagick` (the
  window-size guard reads the capture with `identify`), `libevas1-engines-x`
  (only "recommended": without it, EFL creates no window) and `faketime`. The
  workstation had them; the CI, never run before publication, failed 13 tests.

## [2.7.3] — 2026-09-24

PATCH release. What an `<input>` reads had no limit: an endless command (`yes`)
or an endless file (`/dev/zero`) made the dialog grow until memory ran out.
Setting the limit brought three nearby defects to light. All were measured on
the 2.7.2 packages.

### Added

- **A size limit for each `<input>`: 16 MiB.** Command or file, reading stops
  as if at end of file, and **one** warning goes to standard error — never to
  standard output, which an `eval` reads. The `SERMO_INPUT_MAX` environment
  variable changes the limit, in bytes; `0` removes it; an unreadable value is
  reported, and the default limit applies. Set in the core
  (`libsermocore/src/sermo_input.c`), it applies to all seven ports. Measured on
  2026-09-17 on 2.7.2: fed by `yes`, gtk3sermo went past 700 MB in 7 seconds,
  and ncurses ended on a segmentation fault.
- **The progress bar is not capped.** It keeps one line at a time, and must
  follow a long command to the end.

### Fixed

- **gtk3, gtk4 — the progress bar grew without end.** Each line read went to
  the main loop through its own `g_idle_add()`. A fast command (`yes 50`) filled
  that queue faster than it drained: 1,086 MB more in 3 seconds (measured on
  2026-09-24). A single update now waits. Crossings of 100 are still counted:
  the actions run as many times as before.
- **gtk3, gtk4 — a progress bar whose command is refused brought the dialog
  down.** When `SERMO_ALLOWED_CMDS` refused its command, the reader thread still
  started, on a null stream: segmentation fault (measured on 2026-09-24). The
  bar stays empty, the dialog lives on.
- **gtk3, gtk4 — `<edit>` read a file in one go.** It allocated the size given
  by `stat()`: an 8 GB file brought the program down ("failed to allocate",
  measured on 2026-09-24). The buffer was never freed, and a partial read
  displayed bytes that were never written. It now reads like its command, line
  by line, under the limit.
- **fltk1, efl1 — `<input file>` went through `g_file_get_contents()`**, which
  read `/dev/zero` forever. It is read as in the other ports.

### Tests

- `tests/garde_input_sans_fin.sh`, run on the seven ports by `ci/bancs.sh`:
  `yes` and `/dev/zero` stop at the exact limit and say so on standard error;
  an unlimited control run reads everything; the bar on `yes 50` keeps its
  memory; a refused bar lets the dialog live. Run on the 2.7.2 binaries, it
  sees the missing limit and the two progress bar defects.
- `tests/garde_lecture_input.sh`: no file opened for reading escapes the limit,
  apart from a named list of reads that are not `<input>` (the XML script
  itself, the icon theme…). On the 2.7.2 tree, it refuses 72 reads, including
  the `open()` of the gtk3 and gtk4 `<edit>`.
- `tests/unit/test_sermo_input.c`: the exact limit, one byte too many, `0`,
  unreadable values, the unlimited handover. Seven mutations of the code, seven
  failures seen. `test_safe_exec.c` also checks that each copy of
  `safe_exec.c` caps `safe_popen()`.
- `sermoman-mcp/tests/verifie-verite.sh` ties the documented limit (16 MiB) to
  the code.

### Documentation

- `SECURITY.en.md`: the "Size of what an `<input>` reads" section. The former
  known limit "`<input>` has no size limit" becomes: the cap applies to each
  `<input>`, not to the whole dialog.
- `SERMO_INPUT_MAX` in the man pages, the manuals and the documentation served
  by `sermoman-mcp`.

## [2.7.2] — 2026-09-20

PATCH release. What a window actually shows was checked by no bench: they all
read the exported **values**. Three layout defects lived there, and the site's
gallery published an empty image for weeks.

It also brings documentation fixes (the manual, `SECURITY.md`), the window
icon, and ports that did not give their own name.

### Fixed

- **Every port says its own name in `--version`.** The line is printed by the
  core, compiled once: it only knew its own name, and all seven binaries
  answered "sermocore version 2.7.1 sermo/libsermocore". Two **weak** symbols,
  filled in by `contract/sermo_port_id.c`, let each port name itself — a backend
  that does not fill them still links. Word positions do not move: the version
  stays the 3rd, which shipped examples read by rank.
- **sdl3 — off-screen rendering no longer runs away.** Its warm-up loop resized
  the window on every frame, twelve times, where the live loop does it once. A
  dialog asking for 560×420 came out at 560×1530, empty over two thirds.
- **sdl3 — an expanding child leaves room for its siblings.** In an `hbox` the
  first one took the whole width; in a `vbox`, the whole height — the bottom
  band and the button row were drawn below the window edge.
- **qt6 — the stretch factor was recorded nowhere.** `qt6_layout_register()`
  existed but was never called: the table stayed empty, the boxes concluded no
  child was expanding and inserted their right-alignment spring. On
  `system-tools` the content fitted in 258 px instead of 771.
- **qt6 — `--render-png` shows the right window, at the right size.**
  `adjustSize()` overrode `default-width`/`default-height` (500×320 rendered as
  200×142), and the chosen window could be an open drop-down list — a 2×2 pixel
  image, 4 tries out of 6. Replayed six times: 6/6 correct.
- **`examples/system-tools` hard-coded "gtk3sermo"** in its footer, whichever
  port was displaying it.
- **The manual was wrong about `<progressbar>`**: it claimed "between 0.0 and
  1.0" and its example wrote `echo 0.75`, which renders an empty bar on every
  port. The scale is 0 to 100.
- **`examples/c_embedded/example01.c` had no licence header**, and the SPDX
  bench did not look at `examples/`.
- **`examples/system-tools/system-tools.sh` hard-coded `gtk3sermo`** on its last
  line and ignored its first argument, unlike the five `showcase` examples: it
  would not start where another port was installed. It now takes the port as an
  argument, or the first of the seven it finds.
- ⛔ **Windows had no icon.** `debian/rules` installed none: only qt6 shipped
  one, at 32 px, through its own `CMakeLists`. The six graphical ports now ship
  the **HD logo** at the eight hicolor sizes (16 to 256 px), generated from
  `icon/haplo-dialog-hd.svg`. Three files still carried a dead name —
  `fltk1dialog.png`, `efl1dialog.png`, `sdl3dialog.png` — and so named nothing.
- **The ncurses port announced itself as the SDL 3 port.** Derived from it, it
  had kept its names: a window without a title showed `sdl3sermo` in its frame,
  and its warnings carried `[sdl3dialog]`. Measured in a real pseudo-terminal.
  A terminal cannot carry an icon, so the mark is now written there: the top
  frame shows "HD" before the title.
- ⛔ **`--help` sent all seven ports to `info qt6sermo`.** The string was frozen
  in the core; it now names the port that is running, the one whose info page is
  installed.
- **The manual taught six syntaxes the parser refuses** — found by feeding its 54
  XML blocks to `--print-ir` on the shipped binary: `<okbutton/>` and
  `<cancelbutton/>` (it takes `<button ok></button>`), `<width-request>` as a
  sub-element (it is an attribute, or `<width>`), unescaped Pango markup inside
  `<label>`, `<input file="path"></input>` (it takes `<input file>path</input>`),
  `<menu><label>` (the title is the `label=` attribute), and a self-closing
  `<menuitemseparator/>`. Six skeletons did not run either: an empty container is
  refused. **54 blocks out of 54 now pass**; the general rule — every tag is
  written opened then closed — is stated in §4.3.
- **The manual promised the values "when the user closes the window".** Closed by
  the window manager, the whole output is `EXIT="abort"`, with no variable at all.
  The manual now says what happens in both cases.
- **`SECURITY.md` listed only `<linkbutton>` as an escape from the two guards.**
  Two were missing, both measured on the package binary: `<terminal>` opens a
  `/bin/sh` through VTE, outside `SERMO_ALLOWED_CMDS` and
  `SERMO_NO_SHELL_FALLBACK`; and `--include` sends **every** command through
  `/bin/sh -c`, so it runs nothing once a list is set.
- Four `safe_exec.h` (fltk1, efl1, sdl3, ncurses) still claimed "no /bin/sh -c,
  no shell injection" two lines after describing the fallback.
- The `sdl3sermo` binary called itself `sdl3dialog` in its warning messages and in
  its default window title.
- `sermoman-mcp/data/architecture.md` announced **9 packages** where the
  repository builds 13 — contradicting `heritage.md` and `guide.md`, served by the
  same server. Same fix for `sermo-core-dev`, announced as depending on `libc6`
  when its `.deb` carries no `Depends` field at all.

### Changed

- **`VERSION` at the root becomes the single source of the number.** All eight
  CMake projects read it; the ncurses and sdl3 `config.h` are generated instead
  of hand-maintained; manual pages and the Texinfo manual are substituted at
  build time.
- **`install()` rules for the six backends that had none**: binary, manual page
  and icons now install from source too.
- **User and developer manuals translated into English**, and English documents
  linking to French ones now say so.
- Two continuous-integration recipes, one per forge, and a packages job that
  publishes nothing.

### Added

- `tests/garde_taille_fenetre.sh` — the first bench that looks at the
  **window**, not at exported values.
- `tests/garde_version.sh`, `tests/garde_identite_port.sh`,
  `tests/garde_liens_langue.sh`.

## [2.7.1] — 2026-09-17 — The terminal, Wayland anchoring and `<input>` keep their word

PATCH release: features the documentation promised, and that 1.x had, were
missing from 2.x without a word. Found while preparing the Debian packages, by
comparing the dependencies of the 1.x and 2.x packages, then measured.

### Fixed
- ⛔ **`<terminal>` no longer existed** on gtk3sermo and gtk4sermo since 2.0.0. The
  setting that compiled VTE only lived in the old `Makefile.am` files; CMake never
  picked it up (gtk4 even forced it to 0). The widget showed a "requires … libvte"
  label and its variable stayed empty. VTE is compiled and linked again: the
  variable returns the PID of the terminal's shell, and the output of the `<input>`
  command is typed into it as if on the keyboard. The core decides (option
  `SERMOCORE_VTE`, on by default), writes it into `sermocore.pc`, and the gtk3 and
  gtk4 backends follow; a missing VTE stops the build instead of producing a binary
  without a terminal. Built without VTE (option turned off), `<terminal>` also says
  so on standard error.
- ⛔ **gtk3sermo's Wayland anchoring was not compiled**: the `layer`, `edge`, `dist`
  and `reserve` attributes of `<window>` were ignored. gtk-layer-shell is linked
  again (option `SERMO_LAYER_SHELL`, on by default): under a compositor that speaks
  wlr-layer-shell, the window becomes a layer surface.
- ⛔ **`<input>` on the ports without GTK.** Depending on the port, widgets sent the
  raw directive to the shell ("Command:echo: not found"), did not read
  `<input file>`, or ran the command twice — a command that writes somewhere did so
  twice:
  - `<text>` read nothing on qt6, fltk1, sdl3 and ncurses; `<entry>` kept every line
    (fltk1, sdl3, ncurses) or glued them together (efl1); `<input file>` read
    nothing on qt6 for `<entry>`, `<text>`, `<spinbutton>`, `<hscale>`, `<vscale>`
    and `<levelbar>`; efl1's `<levelbar>` divided the value read by 100 (0.4 became
    0.004);
  - `<comboboxtext>`, `<list>`, `<tree>` and `<table>` received the raw directive on
    several ports (and `<table>` on gtk4); `<edit>` ran twice on qt6 and fltk1,
    `<list>` and `<combobox>` twice on fltk1; `<text>` lost its final newline on
    efl1 and qt6, `<edit>` on efl1.
  Everywhere, `<input>` goes through a single decoder (command or file) and is read
  once, at the refresh the core requests right after creation. Values follow the
  gtk3sermo reference: `<entry>` keeps the first line; `<text>` and `<edit>` the
  whole text, final newline included; `<comboboxtext>` makes one item per line (an
  empty line too) and selects the first one or its `<default>`; `<combobox>` does
  not implement `<input>`, like gtk3.
- ⛔ **`<table>` without `<label>`**: sdl3sermo crashed (missing headers read while
  drawing); gtk4sermo took the first `<item>` as headers. The reference makes it a
  row.
- ⛔ **`<chooser>` aborted the five ports without GTK**: the core built the embedded
  file selector through a GTK call that returns NULL, then registering the variable
  aborted ("ASSERT FAILED: widget != NULL", exit 134). A dialog containing a
  `<chooser>` therefore never opened on qt6, fltk1, efl1, sdl3 and ncurses. There the
  tag now becomes the port's `<filechooser>` — a button that opens the toolkit's
  dialog — with the same variable and the same `<default>`; gtk3 and gtk4 keep the
  in-window selector. The reference and the manual now say so. fltk1's
  `<filechooser>`, found by the same case: it exported its prompt label "(Aucun)"
  instead of an empty value.
- fltk1: a line longer than 1,023 bytes in a drop-down list smashed the stack —
  FLTK 1.4.4 copies the label into a fixed buffer. Lines coming from `<input>` are
  bounded. `clear:` then `refresh:` on a `<tree>` crashed the program.
- sdl3 and ncurses: after `clear:`, `<edit>` kept the capacity of its old buffer; on
  sdl3, typing afterwards could have written past the new one (defect read in the
  code, fixed without having triggered it). efl1: `<edit>` lost its newlines
  ("a\nb" became "ab"); `<list>` and `<tree>` leaked the memory of every row on
  each `clear:` or `refresh:` (under valgrind, after the fix, no row is among the
  losses any more).
- Manual: the `<terminal>` example (`echo "ls -la" | bash`) would have typed the
  OUTPUT of `ls` into the terminal; the `<timer>` one (`milliseconds="1000"`) took a
  boolean for a duration.

### Removed
- The dead autotools files: `Makefile.am` and `Makefile.in` of gtk3, gtk4, fltk1 and
  efl1, the `Makefile.am` of qt6's data, and a dead duplicate of `gtk4-compat.c`.
  That is where the lost settings lived; nothing read them any more.

### Debian packages
- `debian/` (debhelper) produces 13 packages: `sermo-core-dev`, the seven
  `sermo-backend-*`, `sermo-gtkdialog`, and `gtk3sermo`, `gtk4sermo`, `qt6sermo`,
  `gtksermo` turned into transitional packages from 1.x. Dependencies computed at
  build time; `sermo` alternative with its man page and Texinfo manual;
  `debian/copyright` generated from the git-tracked tree.
- `packaging/construire-paquets.sh` replaces `build-debs.sh`: build in a pristine
  Debian testing, lintian, install, checks and purge, upgrade from 1.x through a
  local apt repository.
- `sermo-backend-gtk3` now depends on VTE and gtk-layer-shell, `sermo-backend-gtk4`
  on VTE.
- `libsermocore`: adjustable install directory (`SERMOCORE_LIBDIR`); the headers
  generated by bison and flex are no longer installed (they carried the path of the
  build directory).
- `debian/copyright` declares qt6's AppStream metadata under FSFAP and Dear ImGui's
  kanji table under CC BY 4.0 (also in LICENCES); the upstream tarball no longer
  carries `debian/`.

### Benches
- Behaviour bench: **53 cases**. 53: `<chooser>` on the seven ports. 43: `<entry>` and `<text>` from a file and from a
  command, run once; 44: `<comboboxtext>`, `<combobox>`, `<edit>`; 45 to 50:
  `<list>`, `<tree>` and `<table>`, from a command and from a file, each alone in its
  window (on the reference, their first row only comes out with the focus); 51: an
  empty line and numbers read from a file; 52: a table without `<label>`. Each case
  runs in a fresh working directory stocked with `cas/donnees/`.
- The differences from the reference measured along the way but left out of this
  release are listed in the TODO (focus-dependent selection, several `<input>`,
  mixed `<item>` and `<input>`, `auto-refresh` outside GTK…).
- `tests/garde_terminal.sh` (seven ports) and `tests/garde_layer_shell.sh` (gtk3: the
  link, then, when sway is present and not running as root, a real layer surface
  under a headless sway, against a control), run by `ci/bancs.sh`.
- `tests/run_examples.sh` waits up to 10 s for a window instead of 3: under a load
  next door, a different example turned red on each pass, with no defect.
- `packaging/bancs-sur-paquets.sh`: `ci/bancs.sh` as is, but on the binaries
  extracted from the `.deb` packages (SHA-256 sums compared); each binary must find
  its debug symbols in its `-dbgsym` package.

### Compatibility
- Building gtk3 or gtk4 requires `libvte-2.91-dev` / `libvte-2.91-gtk4-dev`, and gtk3
  `libgtk-layer-shell-dev` — or the explicit opt-out option.
- `<combobox>` filled by `<input>`: no longer loaded on qt6, fltk1 and efl1, like on
  gtk3, which never did. Use `<comboboxtext>`.
- `<text>` and `<edit>` filled by `<input>` keep the final newline everywhere.

### Verified, not assumed
- Fresh clone of 2.7.1 (`087ca97`), limited to two cores: `ci/construire.sh` builds
  the ten projects in 110 s (11 warnings, the same ones, file by file, as in
  2.7.0), `--version` returns 2.7.1 on the seven binaries and "Glade, VTE" on gtk3
  and gtk4; `ci/bancs.sh` runs **108 benches in 18 min 52 s**: 104 green in one go
  and 4 red — the click and real-examples benches of gtk4 and fltk1, each time a
  window not yet open within the delay —, which fell during loads started alongside
  on the same cores. Run again alone on the same clone: click 17/17 and examples
  55/55 (gtk4), click 17/17 and examples 54/54 (fltk1).
- Behaviour **53/53** on the seven backends; XML 55/55; `garde_terminal.sh` green on
  all seven (a real terminal on gtk3 and gtk4: PID exported, witness file written by
  the typed line); `garde_layer_shell.sh` green, level 2 run under a headless sway
  (control: an ordinary window; `layer="top"`: a layer surface).
- Red on the 2.7.0 binaries: case 43 on qt6, fltk1, efl1, sdl3 and ncurses; cases 49
  and 50 on gtk4; `garde_terminal.sh` on gtk3 and gtk4; `garde_layer_shell.sh` (not
  linked, ordinary window); the table without `<label>` crashed sdl3 and returned
  "3" on gtk4.
- Built without VTE or layer-shell (options off): the build succeeds, with CMake
  warnings, nothing linked, and `<terminal>` warns on standard error.
- efl1 under valgrind, list and tree reloaded in a loop: no invalid read or write,
  no row among the losses.
- FLTK: "stack smashing detected" from 1,100 characters with the five-argument
  `Fl_Choice::add`; 1,023 escaped "/" or "\\" (2,046 input bytes) go through — the
  bound applies to the unescaped label.
- Packages, in pristine `debian:testing` containers: source and binary build, build
  tests green; lintian with no error or warning (2 informational, 3 pedantic tags);
  the 13 packages installed, `--version` 2.7.1 on the seven binaries,
  `sermo-backend-gtk3` depends on libvte-2.91-0 and libgtk-layer-shell0; purge
  leaves nothing; upgrade 1.x → 2.7.1-1 through `apt upgrade`.
- On the DELIVERED binaries (`packaging/bancs-sur-paquets.sh`, packages 2.7.1-1,
  clone of `087ca97`, two cores): the seven package binaries put in place (sums
  compared), debug symbols found for all seven; `ci/bancs.sh`: 108 benches, **108
  green** on the first pass. Two more passes, run to exercise the script after two
  fixes (translated `readelf` output, `grep -q` under `pipefail`), gave 107 then 106
  green: each red was a different example whose window was not open yet after 3 s
  (gtk4 `pfontview`; qt6 `list`, efl1 `togglebutton`), green in the other passes.

## [2.7.0] — 2026-09-16 — Glade is back, and the progress bar moves everywhere

MINOR release: one capability (`--glade-xml` on gtk3 and gtk4) and four defects
fixed, all found by the benches repaired in 2.6.8.

### New
- **`--glade-xml` loads a GtkBuilder interface file** (the format Glade saves) on
  **gtk3sermo** and **gtk4sermo**, each in the format of its GTK version. The
  window is the object `--program` names (`MAIN_WINDOW` by default); every widget
  with an id becomes a variable of that name; a signal handler is a sermo action
  (command, `exit:`…) under the same rules as `<action>`; on `realize`, its output
  fills the widget. The option relied on libglade, which exists for neither GTK 3
  nor GTK 4: it was compiled as "ignored" everywhere, and any script using it
  aborted. The GtkBuilder code existed, never compiled, with three defects, now
  fixed: every other handler never connected (missing braces), variables named
  after the widget's TYPE, an abort on an unreadable file (status 1 and a message
  now). On GTK 4, handlers go through a `GtkBuilderScope`.
- `examples/glade/`: GTK 4 versions of both examples (`*-gtk4.ui`); the scripts
  pick their file from `GTKDIALOG`.

### Fixed
- ⛔ **`<progressbar>` only lived on gtk3 and gtk4.** qt6 read the first line of the
  `<input>` command and closed the pipe; fltk1, efl1, sdl3 and ncurses read all of
  it before opening the window (3.5 s of empty screen on `examples/progressbar`).
  None of the five moved the bar, and the action set for 100 never ran: a dialog
  relying on it to close stayed open. The reading, written once in the core
  (`sermo_progress`), follows the command line by line without blocking the port's
  loop, like the reference: a number moves the bar, a text becomes its label, the
  line that reads 100 runs the actions.
- ⛔ **`--include` with a relative name loaded nothing.** Each command becomes
  ". FILE; command", and under `/bin/sh` (dash on Debian) "." looks a name without
  "/" up in `PATH`, never in the current directory: an `<input>` calling a function
  from the file returned nothing, silently, on all seven ports. The path is made
  absolute at start-up, and quoted for the shell: a space or an apostrophe no
  longer break it.
- **A `<frame>` only showed its first child** on fltk1, efl1, sdl3 and ncurses; the
  others were created but never drawn (efl1 left a piece of one outside the frame).
  They are all there now, as with the reference, which packs them in a vertical
  box.
- **Ports without GTK refuse `--glade-xml`** and say so (status 1), instead of
  ignoring it and then aborting.

### Benches
- Behaviour bench: **42 cases**. Case 41, a progress bar that closes the dialog at
  100; case 42, a frame with several children. Both fail on the 2.6.8 binaries;
  case 42 also on a sabotage of the frame fix alone.
- `tests/garde_glade.sh` and `tests/garde_include.sh` (new), run by `ci/bancs.sh`
  on all seven ports; red on the 2.6.8 binaries.
- `tests/run_examples.sh`: an example meant for some ports says so in a `PORTS`
  file; elsewhere it is shown as "reserved", visibly, and counted neither as
  passed nor as failed. The bench passes `GTKDIALOG` to the examples.

### Compatibility
- `--glade-xml` on qt6, fltk1, efl1, sdl3 and ncurses: refused (status 1). It never
  worked there.
- `--include`: a relative path is resolved against the start-up directory.

### Verified, not assumed
- Fresh clone of 2.7.0, limited to two cores: `ci/construire.sh` builds the ten
  projects in 98 s (11 warnings — the glade_support.c `#endif` one is gone),
  `--version` returns 2.7.0 on the seven binaries; `ci/bancs.sh` runs **100
  benches in 17 min 33 s, none failing**.
- XML 55/55 and behaviour **42/42** on the seven backends; real examples 55/55 on
  gtk3 and gtk4, 54/54 on qt6, fltk1, efl1 and sdl3 (`glade` reserved);
  `garde_glade.sh` and `garde_include.sh` green on all seven; hardening, command
  list, `--do`, widget limit, escaping, click and masked password green; core
  FORTIFY 13/14, 6/13 and 8/14 objects; unit tests 3/3; sermoman-mcp: 6/6 against
  the code, 392 runs without failure.
- Cases 41 and 42 fail on the 2.6.8 binaries; case 42 also when the frame fix
  alone is sabotaged (ncurses). `garde_glade.sh` and `garde_include.sh` fail on
  the seven 2.6.8 binaries, for the expected reasons.
- On `examples/progressbar`, which counts to 100 in 3.3 s: window open in 150 ms
  and closing on its own in 3.0 to 3.1 s, `EXIT="Ready"`, on qt6, fltk1, efl1,
  sdl3 and ncurses. PNG rendering of a frame with three children on fltk1 and
  efl1: one child before, three after.

## [2.6.8] — 2026-09-16 — Benches that no longer say green by mistake

PATCH release: a click defect, benches that said OK without checking, and the
automatic verification at the root of the repository.

### Fixed
- **sdl3, ncurses: clicking a `<fontbutton>` closed the dialog**, with `EXIT` set
  to the font name. There, the font chooser is built as a button, and a button
  without an action closes the dialog. On ncurses, the 2.6.7 fix (a bare button
  finally exits) had opened that door.
- 2.6.7 blamed the failure of `garde_clic_widgets.sh` on sdl3 on the lack of
  OpenGL under Xvfb. **That was wrong**: the guard looked for the window by a
  title that xdotool cannot read in UTF-8. Once repaired, it measured sdl3 for
  the first time, and found the defect above.

### Benches
- ⛔ **`run_unit_tests.sh` printed "OK" without running anything**: it targeted
  1.x directories. It now tests both copies of the core's `safe_exec.c`, and
  `stringman.c`; zero tests run is a failure.
- ⛔ **`tests/xml/run_tests.sh` could test the installed 1.x** instead of the
  built binary, and counted a timeout as a success. A name is only looked up in
  the build tree; a malformed XML file serves as a witness.
- `run_all.sh` and the `all` mode of the XML bench fail when a port is missing,
  unless `SERMO_PORTS_OPTIONNELS=1`.
- The qt6 test exercised a copy of `safe_exec.c` that nothing linked into the
  binary: it now exercises the core's, and the copy leaves the repository.
- `garde_spdx.sh` descends into subdirectories and also reads `.cpp .hpp .l .y`;
  witnesses added to `garde_spdx`, `garde_fonctions_interdites` and
  `garde_progressbar_thread`. `run_fuzz.sh` also targeted the old layout.
- `tests/run_examples.sh`, which really opens every example, gave false
  verdicts: sdl3 "no window" on 54 examples (a UTF-8 title xdotool cannot read),
  qt6 "syntax error" on 50 (the program, left running, died when the X server
  went away and printed that false message). Search by class too, stop the whole
  process group, judge the output recorded before stopping: 54 examples out of
  55 on both ports.

### New
- **Automatic verification, at the root.** `ci/construire.sh` builds the core and
  the seven backends, `ci/bancs.sh` runs every bench, and `.gitlab-ci.yml` only
  calls these two scripts, in a Debian testing with `ci/dependances.txt`, under a
  French locale. What the CI sees can be replayed at home, identically. A bench
  that is red, hung, or verified nothing fails the whole run. The `sermoman-mcp`
  recipe, which GitLab never read (it was not at the root), is removed.
- **`tests/verifie-facade.sh`** checks that no workstation timestamp header,
  reference to an internal working document, attribution trailer or personal
  path goes out: in the tree, in the whole history (identities and tags
  included) or in packages. A fabricated witness must be seen in full. The CI
  runs it on the tree without checking identity: a contribution keeps its
  author's name. Before publishing, the maintainer runs
  `SERMO_BANC_PUBLICATION=1 bash ci/bancs.sh`.

### Documentation
- The EFL package is `libefl-all-dev`: `libefl-dev`, written in three documents,
  does not exist in Debian.
- The gtk3sermo and gtk4sermo man pages promised that `--glade-xml` loads a Glade
  file. The option is accepted and **has no effect**: this edition has no Glade
  library (libglade exists for neither GTK 3 nor GTK 4), as `--help` already
  said.
- `CONTRIBUTING`, `COMPILE` and the developer manual explain how to replay
  everything like the CI; the behaviour bench has 40 cases, not 24 or 22.

### Verified, not assumed
- Fresh clone, limited to two cores (the size of a shared CI runner):
  `ci/construire.sh` builds the ten projects in 99 s (12 warnings, no error),
  `--version` returns 2.6.8 on the seven binaries; `ci/bancs.sh` runs 86 benches
  in 17 minutes.
- XML 55/55 and behaviour 40/40 on the seven backends; hardening, command list,
  `--do` and widget limit green on all seven; escaping and click (17 widgets)
  green on the six graphical ports, sdl3 included; masked password green on
  ncurses; core FORTIFY 13/13, 6/13 and 8/14 objects; unit tests 3/3;
  sermoman-mcp: 6 checks out of 6 against the code, 392 runs without failure.
- `ci/bancs.sh` tested on four fabricated benches: green, red, "verified
  nothing" (code 77) and hung are classified correctly, and the last three fail
  the run.
- Still red, for the reasons given above: real examples, 54 of 55 on gtk3, gtk4,
  qt6 and sdl3 (`glade`), 53 of 55 on fltk1 and efl1 (`glade`, `progressbar`).
- Found along the way, not fixed (see TODO.md): with `--program`, efl1 stopped by
  SIGTERM (it then exits with code 1) and qt6 losing its X server print a false
  "syntax error"; CET notes are set at link time, but neither glibc nor the
  toolkits of Debian testing carry them.

## [2.6.7] — 2026-09-16 — Promised protections, made real

PATCH release: four security defects, two terminal defects, and the clean-up
that comes before publication.

### Security
- ⛔ **FORTIFY_SOURCE did not protect the core.** `-D_FORTIFY_SOURCE=3` was passed,
  but the core, gtk3, gtk4, fltk1 and efl1 compiled without any `-O`: without
  optimisation, FORTIFY does nothing. Measured: zero `__*_chk` call in the three
  variants of `libsermocore.a`. They now pick the `Release` build type by
  default, like qt6, sdl3 and ncurses. `-w`, which silenced the glibc warning,
  leaves our code.
- ⛔ **`garde_durcissement.sh` wrongly answered OK**: it took `__stack_chk_fail`
  as proof of FORTIFY. It now excludes it, and carries a witness.
  `garde_fortify_coeur.sh` (new) checks the core library, which the optimised
  backend of qt6, sdl3 and ncurses was hiding.
- ⛔ **`SERMO_ALLOWED_CMDS` could be bypassed by a namesake.** Only the base name
  was compared: `/tmp/x/ls` passed as soon as `ls` was listed. The comparison is
  now on the command as it will be run: a bare name, the path where `PATH` finds
  it, or a path listed as such.
- **1.x settings are no longer lost.** `HAPLO_ALLOWED_CMDS` and
  `HAPLO_NO_SHELL_FALLBACK` are read again when the `SERMO_…` name is not set,
  with a warning.
- **ncurses no longer shows the password** while it is typed: one star per
  character. `garde_ncurses_mot_de_passe.sh` (new) checks it in a real
  pseudo-terminal.

### Fixed
- **ncurses: no text field could be filled in a terminal.** Input gave up after
  100 ms, before any keystroke, and a "q" typed afterwards quit the program. A
  bare button such as `<button ok>` did not close the dialog either.
- **`--version` announced 2.0.0** on the seven ports: the number now comes from
  the core's `CMakeLists.txt`.
- The documentation writes `eval "$(sermo …)"`: without quotes, the shell
  expanded wildcards in the output.

### Documentation and licenses
- `LICENCES.md` states what the repository really contains: the MIT contract,
  Dear ImGui (MIT) embedded in sdl3, new tests and examples under CC0, and the
  fact that 188 of the 210 files in `examples/` come from gtkdialog. The original
  author's name, damaged in 88 headers, is restored; `AUTHORS` credits the whole
  upstream.
- References to unpublished working documents have left the repository, as has
  the `for-claude/` skill: `sermoman-mcp` remains the only tool for AI.

### Compatibility
- ⚠️ **`SERMO_ALLOWED_CMDS` is stricter.** A command written with a path is only
  accepted if that path is listed, or if it is where `PATH` finds a listed name.
  On a system where `PATH` finds `/usr/bin/echo`, listing `echo` no longer allows
  `/bin/echo`: list `/bin/echo`, or write `echo`.
- A `Debug` build has no FORTIFY: it only works with optimisation.

### Verified, not assumed
- Fresh clone, no build type forced: the ten projects (core ×3, seven backends)
  build as `Release`, 12 warnings in total, no error.
- `--version`: `sermocore version 2.6.7` on the seven binaries.
- `garde_fortify_coeur.sh`: 13 fortified objects out of 13 (neutral core), 6 out
  of 13 (GLib), 8 out of 14 (GTK 4); before: 0 in all three.
- XML suite 55/55 and behaviour suite 40/40 on the seven backends.
- `garde_durcissement.sh` and `garde_allowed_cmds.sh` green on the seven;
  `garde_ncurses_mot_de_passe.sh` green. Each one fails on the previous binary or
  on a deliberate sabotage: they measure something.
- sermoman-mcp suites: documentation matches the code (6/6), 56 examples on the
  seven backends (392 runs, 0 failure).
- Still red, as they were before: `garde_clic_widgets.sh` on sdl3 (no window under
  Xvfb without OpenGL) and `garde_fonctions_interdites.sh` run outside its scope on
  `libsermocore/include` (deliberate `strtod` in the compatibility layer).

## [2.6.6] — 2026-09-15 — Five hundred and eighty-six dated headers

PATCH release: no code change. **586 source files** stop announcing a version in
their header.

### Fixed
- ⛔ **A source header carrying a version number was, by construction, lying.**
  586 files introduced themselves under fifteen different labels, nearly all
  dead: `sermo 2.0.0` (138), `qt6sermo 1.0.0` (102), `fltk1dialog 1.0.0` (82),
  `efl1dialog 1.0.0` (77), `sermo 2.5.0` (65), `gtk4sermo 1.0.0` (24)… Four of
  them even carried the product's FORMER name, from before the rename.
  The number is not updated, it is **removed**: the line now reads
  `sermo — haplo-dialog <devel@haplo-dialog.fr>`, with no digit. A source file
  has no reason to carry a version: that is exactly how it goes stale without
  anyone seeing it — twice today, once in an example, once here.
  ⚠️ The 2.1.0 clean-up handled 216 of them and only looked at NAMES; the numbers
  kept drifting behind it.

### What did not move
- The **copyright** lines and the **SPDX** identifiers: untouched, file by file.
  Provenance and ownership do not depend on a version number.
- The code: the pass touches one comment line per file.

### Verified, not assumed
- The three core variants and the seven backends rebuild; behaviour **7 ports ×
  40 cases** green; `garde_spdx` green on the nine source directories.

## [2.6.5] — 2026-09-15 — Three defects stacked under one click

PATCH release: on `fltk1`, opening an `<expander>` scrambled the whole window.
Three stacked defects, all invisible to the bench.

### Fixed
- ⛔ **Neighbours were never repositioned.** The toggle callback grew the
  expander's group and stopped there. But this port **pins** every child of a box
  to its height (`Fl_Flex::fixed()`) at construction time: a child that grows
  AFTERWARDS overlaps its neighbours instead of pushing them. Measured: the label
  below climbed on top of the title. The toggle now walks up the chain of boxes —
  pin reset to the real height, box grown by the same delta (otherwise `layout()`
  takes the space from the neighbours instead of adding it), layout redone — and
  the window follows.
- ⛔ **The group was stretching its own children.** An `Fl_Group` whose
  `resizable` is itself resizes ALL its children proportionally: the header
  button grew with the group (title floating in the middle of a tall band) and
  the body landed on top of the next widget. The inner geometry is no longer
  inferred, it is **written**: header at `HEADER_H`, body right below, at creation
  as on every toggle.
- ⛔ **`@v` is not an FLTK symbol.** The port used it for the open-state arrow, so
  FLTK drew **nothing**. Rotation is written with the numeric-keypad digit —
  `@2>` points down. An open expander has its arrow back.

### Verified, not assumed
- Real click under Xvfb, three captures: collapsed, open, closed again. The title
  stays, the content fits in its frame, the neighbour is pushed down then comes
  back, and the window grows then returns to its size.
- Behaviour **7 ports × 40 cases** green; XML 55/55 on `fltk1`;
  `garde_clic_widgets` 17 widgets with no crash; hardening, SPDX and forbidden
  functions green.

### What this brings to light
- ⚠️ **159 source files** of `fltk1` (82) and `efl1` (77) still introduce
  themselves in their header as “fltk1dialog 1.0.0” / “efl1dialog 1.0.0”: the
  product's former name and a dead version. The 2.1.0 clean-up handled 216 and
  left those behind.

## [2.6.4] — 2026-09-15 — The title the click erased

PATCH release: two debts settled on `<expander>` — the title a click erased on
`fltk1`, and documentation that did not exist.

### Fixed
- ⛔ **`fltk1` erased the expander's title on the first click.** The toggle
  callback rewrote the header button's label with the ARROW ALONE
  (`btn->label("@v  ")`): an expander named “Details” became anonymous as soon as
  it was opened, and stayed that way. The title is now kept in the widget's state
  and rewritten on every toggle, by the same function that sets it at creation —
  one single way to compose the header, so no divergence.
  ⚠️ No bench could see it: the behaviour bench compares VALUES, not the screen.
  Measured with a real click, under Xvfb, with captures.

### Documentation
- **`<expander>` was documented nowhere** in the user manual: neither the tag,
  nor its attribute, nor the value it exports. It is now, with the three things a
  script needs: the exported state (`true`/`false`), `expanded=` which opens it
  at startup (and whose absence **collapses** it), and the two ways of writing
  the title.
- ⚠️ **The reference served by the MCP was wrong on that point.** It claimed that
  `<expander><label>…</label>` “does not pass the parser; only `label="…"`
  works”. Checked against all four forms: `<label>` **AFTER** the content passes,
  `label="…"` passes, `<label>` **before** the content is refused, and
  `<expander Titre>` is refused. The form was never the problem, the PLACE was —
  the grammar is `<expander>` content, then attributes. Corrected.

### What this brings to light
- ⚠️ **`fltk1` scrambles the layout when the expander opens**: the group grows
  (`parent->size()`), but the neighbouring widgets are not repositioned — they
  overlap and the content spills out of the frame. Seen on capture, not fixed
  here: that is a parent-layout question, not a label one.

## [2.6.3] — 2026-09-15 — The expander born on the wrong side

PATCH release: `<expander>` was born in the wrong state on the five neutral
ports — and the two halves were wrong in opposite directions.

### Added
- **One behaviour bench case** (40-expander): corpus 39 → **40 cases**. It plays
  TWO expanders, one open and one collapsed, each with a child that exports a
  real value: the initial state and the child's survival are measured together.

### Fixed
- ⛔ **`expanded=` was read by no neutral port.** The reference reads the TAG
  ATTRIBUTE `expanded=` (“true”, “yes” or 1) and **collapses by default**. The
  five ports shared two opposite mistakes:
  - `qt6` and `fltk1` always collapsed — `<expander expanded="true">` exported
    “false”;
  - `efl1`, `sdl3` and `ncurses` always opened — an expander with no attribute
    exported “true” where the reference exports “false”.
  Those last three read `<default>`, which the reference **ignores** for this
  tag: they answered a syntax that exists nowhere else. They now read
  `expanded=`, with the reference's exact rule.
- `fltk1` now also opens its content area and points the arrow down when the
  expander is born open: the exported state and the state on screen no longer
  diverge.

### Verified, not assumed
- Behaviour **7 ports × 40 cases** green, 0 discrepancy; XML **55/55** on all
  seven; hardening, SPDX and forbidden functions green on the five ports touched.

### What this brings to light
- ⚠️ **`<expander>` is documented nowhere** in the user manual: neither the tag,
  nor its `expanded=` attribute, nor the value it exports. A tag shipped on seven
  ports that the documentation ignores is the same documentation hole in another shape.

## [2.6.2] — 2026-09-15 — The frame that kept its title quiet

PATCH release: `<frame>` finally exports its title on the five neutral ports. The
defect surfaced while writing the bench cases that the language's two largest
containers were missing.

### Added
- **Two behaviour bench cases** (38-frame, 39-notebook): corpus 37 → **39
  cases**, played on the seven ports. `<frame>` and `<notebook>` have shipped
  everywhere for a long time and **no case exercised them** — exactly the state
  `<flowbox>`, `<overlay>` and `<revealer>` were in the day before. Both cases
  carry children that export REAL values: a container exports nothing by itself,
  and an empty `.attendu` is a dead case.

### Fixed
- ⛔ **`<frame>` did not export its title on five ports.** The reference exports
  `gtk_frame_get_label()`; `qt6`, `fltk1`, `efl1`, `sdl3` and `ncurses` returned
  an empty string — `qt6` even returned `NULL`. Measured by case 38: the
  reference renders `FR="Options"`, the five rendered `FR=""`. The title was
  there in every port all along (`QGroupBox::title`, `Fl_Widget::label`,
  `elm_object_text_get`, `node->label`) — it was simply never read back.
  ⚠️ `fltk1` carried a comment saying “frames do not export a value”: honest, and
  wrong as a policy. Same pattern as `efl1`'s note about `<levelbar>`, fixed in
  2.3.1 — a port does not decide on its own what the language exports.
- Case 38 ALSO covers the frame **without** a title, which must render an empty
  string. Without it, the fix could have settled for inventing a title.

### Verified, not assumed
- `<notebook>` was already correct on all seven ports: current page exported,
  the children of BOTH tabs preserved. Case 39 pins it so it stays that way.
- Behaviour **7 ports × 39 cases** green, 0 discrepancy; XML **55/55** on all
  seven; hardening, SPDX and forbidden functions green on the five ports touched.

## [2.6.1] — 2026-09-15 — What the changelog had forgotten

PATCH release: nothing new in the language. One faulty declaration repaired in
four ports, a version number that lied in nineteen places, and dead weight taken
out of the repository — one promised backend, seven man pages, one packaging
kit.

### Fixed
- ⛔ **`execute_action` redeclared by hand in six files.** `actions.h` declares
  it as `int execute_action(GtkWidget*, const char*, const char*)`; four
  backends redeclared it on the spot, with a different return type and without
  the `const`. Same symbol, two signatures: an ODR violation, therefore
  undefined behaviour. The compiler only complained on `qt6`; the defect was in
  `widget_wizard` and `widget_menubutton` of `qt6` and `fltk1`, and in
  `widget_wizard` of `gtk3` and `gtk4`. They all include the header now — which
  carries its `extern "C"` guard, so nothing had ever prevented including it.
  `efl1` already did so: its pattern is the one adopted. No call used the return
  value and the arguments passed are compatible: observable behaviour is
  unchanged, the undefined behaviour is gone.
  ⚠️ **The fix has been in the tree since the 14th**, before the 2.6.0 entry
  itself — it had simply never been written down. It is written here: a fix that
  cannot be found in the changelog does not exist for whoever reads it later.

- ⛔ **The version number was wrong in nineteen places**, three of which **ship
  with the package**: `sermocore.pc` announced `Version: 2.0.0` — a backend
  requiring `sermocore>=2.3` would have been turned away by a core that is in
  fact newer than its request — and both `man sermo` and `info sermo` showed
  2.0.0 in the footer. The other sixteen are documentation: VERSIONING,
  PACKAGING (copy-pasteable `.deb` names that did not exist), the user manual,
  the health report, the MCP knowledge base, and the CMake projects of
  `sermocore`, `qt6`, `sdl3` and `ncurses`. The number really only lived in the
  packaging script. **Historical** mentions of 2.0.0 stay: “the 2.x line opened
  with 2.0.0” is true; what was false was announcing it as the current version.

- ⛔ **The one per-backend man page that is actually INSTALLED was lying.**
  `sermo-backend-qt6/src/qt6sermo.1` is placed in `share/man/man1` by qt6's
  CMakeLists, and it was titled `QT6DIALOG` — the product's former name — while
  announcing `qt6sermo 1.0.0`. Fixed. Along the way, the same CMakeLists'
  `message(STATUS "qt6sermo 1.0.0 …")` now follows `${PROJECT_VERSION}`: that
  number can no longer drift.

### Removed
- **The promise of a “web” backend.** The roadmap (French and English), both
  READMEs and the MCP documentation announced a forthcoming web rendering
  engine. The door stays open — it is the door the `ncurses` port came through —
  but it no longer names an engine: the product announces only the seven ports
  it ships.

- **Seven dead man pages.** Five `.1` (`gtk3sermo`, `gtk4sermo`, `fltk1dialog`,
  `efl1dialog`, `sdl3dialog`) and two `.5` XML references still announced `1.0.0`
  or `1.1.1`, and three carried the product's FORMER name. None of them shipped —
  the modular edition installs `doc/sermo.1` for all seven ports — and four of
  them appear in their `Makefile.am`'s `CLEANFILES`: the build itself treats them
  as products, they should never have been tracked. Their `.in` templates stay.
- **The packaging kit of a product that no longer exists**:
  `sermo-backend-qt6/packaging/` (21 files), arch, rpm, gentoo, slackware and
  debian recipes for a **standalone `qt6sermo 1.0.0`**. The modular edition no
  longer produces that package but `sermo-backend-qt6`, through
  `packaging/build-debs.sh` at the root. No other backend had such a kit, nothing
  referenced it, and it even carried a build log (`qt6sermo.debhelper.log`).

### Documentation
- The lexer comment that follows the `<flowbox>` / `<overlay>` / `<revealer>`
  rules still described those three tags as an open hole on six ports. They have
  been ported since 2.6.0. It now states what happened, and keeps the lesson: a
  token in the grammar without a matching `case` in the core yields a tag that
  pretends, and without a bench case nobody sees it.

### Verified, not assumed
- The three core variants and the seven backends rebuild; behaviour **7 ports ×
  37 cases** green, 0 discrepancy; XML **55/55** on all seven; hardening green on
  the seven binaries.

## [2.6.0] — 2026-09-14 — The flow, the overlay and the curtain

MINOR release: **three more tags** — `<flowbox>`, `<overlay>`, `<revealer>` — on
the seven ports. No change to the core↔backend contract.

### Fixed — three tags that were pretending
These three tags **already had a token** in the grammar, and an implementation on
the **single** gtk4 port. On the six others the core had no `case` at all: the
tag parsed without error and **produced nothing**. A script using them got a
silently truncated window. No bench case exercised them — nobody could see it.

They are now ported everywhere, with a bench case that proves it.

### Added
- **`<flowbox>`**: children fill a line, then wrap to the next. Attributes
  `min-children-per-line`, `max-children-per-line`, `column-spacing`,
  `row-spacing`, `selection-mode`. Variable: the index of the selected child.
  ⚠️ gtk3 and gtk4 genuinely reflow as the window shrinks (GtkFlowBox); the other
  ports lay children out in **N fixed columns** — Qt and FLTK have no flow
  layout, and `elm_gengrid` only arranges items built by a callback class, not
  arbitrary widgets. Only gtk3/gtk4 can **select**: elsewhere the variable stays
  empty.
- **`<overlay>`**: the first child is the background, the following ones float
  above it — the only container in the language that superimposes.
  `QStackedLayout` in `StackAll` mode (qt6), `Fl_Group` with shared geometry
  (fltk1), a single-cell `elm_table` (efl1), cursor reset before each layer
  (sdl3).
  ⚠️ **A terminal does not superimpose**: ncurses draws the background, then the
  layers one below the other, each preceded by a marker. The content stays
  readable and the degradation is visible.
- **`<revealer>`**: a child that appears and disappears. Attributes `transition`,
  `duration`, `reveal`. Variable: `true` or `false`.
  ⚠️ **The animation exists on gtk3 and gtk4 only**; elsewhere the port shows or
  hides. The `transition` attribute is accepted and ignored — said in the manual
  rather than left unsaid.
- **One behaviour bench case** (37): corpus 36 → **37 cases**, played on the
  seven ports.

### Fixed — two defects the bench could not see
A container exports an empty string: the behaviour bench compares VALUES, it does
not look at the screen. These two only surfaced on capture, playing two
`<button>` inside an `<overlay>` on each port.
- ⛔ **`qt6` superimposed the wrong way round.** `QStackedLayout` in `StackAll`
  mode shows everything, but **raises the CURRENT child** — and `currentIndex`
  defaults to 0. The background therefore came out on top of everything: the
  reference showed “ABOVE (second)”, qt6 showed “BACKGROUND (first child)”. The
  last child is now raised, like `GtkOverlay`.
- ⛔ **`sdl3` wrote on STANDARD OUTPUT.** After the stack, the port reset the
  cursor without submitting an item; ImGui refuses to grow the window that way
  and complained **on every frame** — a red banner on screen, and the error text
  on `stdout`, the very channel where sermo writes `VAR="value"`. A `Dummy()`
  closes the stack cleanly.

## [2.5.0] — 2026-09-14 — Four more tags

MINOR release: **four new tags** — `<toolbar>`, `<stack>`, `<wizard>`,
`<menubutton>` — on the seven ports.

### Added
- **`<toolbar>`**: a row that calls itself a toolbar. ⚠️ No `GtkToolbar`: GTK 4
  **removed** it and GTK 3 deprecates it — a `GtkBox` with the CSS class
  “toolbar” gives the same rendering, the same code on both sides, and no
  condemned API. No `elm_toolbar` either: it arranges ITEMS, not arbitrary
  widgets.
- **`<stack>`**: N pages, one visible — `<notebook>` without the tabs. `page=`
  picks the initial step, `switcher="true"` adds a row of buttons. Export: the
  index of the visible page.
- **`<wizard>`**: a sequence of steps with Previous / Next / Finish.
  ⚠️ **Composed, not borrowed**: GTK 4 removed `GtkAssistant`, and `QWizard` is
  a **window**, not a container. Each port assembles it with ITS own page
  mechanism. “Finish” plays the tag's `<action>` and closes nothing by itself.
- **`<menubutton>`**: a menu WHERE YOU ARE, not only at the top of the window.
  Its children are ordinary `<menuitem>`. Export: the label of the last item
  chosen.
- **Four behaviour bench cases** (33 to 36): corpus 32 → **36 cases**.

### Fixed
- ⛔ **Name collision with the gtk4 port.** It ALREADY had a `widget_stack.c` —
  a native `GtkStack` exporting the page NAME — and the new tag overwrote it
  before anyone noticed. Restored; the common tag is now called
  `widget_stackpages_*` in all seven ports.
- ⛔ **Two `<stack>` rules in the lexer.** The old one was shadowed by
  the new one — two rules for the same pattern, the first one wins. Removed,
  with the reason written on the spot.
- **`<menubutton>` did not show on gtk3**: `gtk_container_add()` on a
  `GtkMenuButton` adds nothing (it already has its child, the arrow).
  `set_label` is the right door.
- **gtk3's `<wizard>` stayed invisible**: a `GtkStack` only picks a page among
  the children that are **shown**, and the core only shows the tree at the end.
  Found on capture, not at the bench — the export itself was correct.

### What this brought to light
- ⚠️ **`<stack>` already existed**… but only worked on gtk4: on the six other
  ports the neutral core had no `case` at all — the tag parsed and produced
  **nothing**. `<flowbox>`, `<overlay>` and `<revealer>` were found to be in
  that same state (see 2.6.0).

## [2.4.0] — 2026-09-14 — One number, one spelling

MINOR release: the **export behaviour changes** for four tags — `<hscale>`,
`<vscale>`, `<spinbutton>` and `<progressbar>` — on the seven ports. No new tag.
It is the direct sequel to 2.3.1: the same disease, the rest of the family.

### Changed — what a script used to receive, and what it receives now
- **The number is written with a DOT, everywhere and always.** The reference
  port wrote through `g_snprintf("%.2f")`, which follows the locale: under
  `fr_FR` an `<hscale digits="2">` rendered “2,50”, under `LC_ALL=C` “2.50”.
  Same binary, same script, two outputs. Now `g_ascii_formatd` — verified under
  `fr_FR`, `C` and `de_DE`.
- **`digits=` decides the decimals, on all seven ports.** The reference already
  honoured it; the six others ignored it. Measured before the fix on
  `<hscale digits="2"><default>2.5</default>`: the reference rendered “2,50”;
  `qt6`, `efl1`, `sdl3` and `ncurses` rendered “2”; `fltk1` rendered “2,5”.
- **`<progressbar>` exports NOTHING**, like the reference — it is a display, not
  an input. Five ports rendered “50”.
- **`<spinbutton>` without `digits=` renders an integer.** `qt6` started from TWO
  decimals by default (“4.25” instead of “4”); the neutral ports rendered “%g”,
  which ignores the attribute.

### Fixed
- **`qt6` lost the decimal part at creation**: `QSlider` only knows integers, and
  the port called `setValue((int)value)`. The axis is now scaled by 10^digits —
  `digits=` finally has an effect on screen too. ⚠️ Rounding follows
  `nearbyint`, not “+0.5”: `printf` rounds to even (“%.0f” of 2.5 gives 2), and
  the reference does the same.
- ⛔ **`fltk1`: two distinct `SermoScale` types.** The core routes `<vscale>` to
  `widget_hscale_create` but its export to `widget_vscale_envvar_construct`: the
  object is created in one translation unit and read back in another. With a
  class defined in the anonymous namespace of EACH file, the `dynamic_cast`
  failed **silently** and the decimals were lost (`<vscale digits="1">` rendered
  “4” for 3.5). The type now lives in a shared header, `sermo_scale.h`.
- **`efl1`** stored its value without decimals: `digits` now travels inside the
  Evas object's data — it must follow the OBJECT, since creation and export live
  in two different files.

### Added
- **One behaviour bench case** (32-echelles-decimales): corpus 31 → **32 cases**.
  It pins the six values together, with and without `digits=`.

## [2.3.1] — 2026-09-14 — The value that depended on the machine

PATCH release: no new tag. `<levelbar>` and `<drawingarea>` rendered a different
value from one port to the next — and the reference port itself changed its
answer depending on the machine's LOCALE.

### Fixed
- **The reference exported a locale-dependent number.**
  `g_strdup_printf("%g", 0.5)` writes “0,5” under `fr_FR` and “0.5” under
  `LC_ALL=C`: same binary, same script, two outputs. A shell script comparing
  “0.5” no longer recognised anything depending on the machine. `g_ascii_formatd`
  everywhere — the rule of `g_ascii_strtod` applied to **writing**. Verified
  under `fr_FR`, `C` and `de_DE`: the output no longer moves.
- **`<levelbar>` was mute on four ports** (`qt6`, `efl1`, `sdl3`, `ncurses`): the
  widgets were ported, but the export dispatcher never called them — they fell
  into the `default:`. `efl1` even carried a note saying it was intentional; that
  was honest, and wrong as a policy.
- **`<levelbar>` rendered anything at all elsewhere**: `fltk1` truncated to the
  integer (“0” for 0.5) *and* read the value with `atof`, which returns ZERO
  under a French locale; `qt6` exported its bar's internal **fraction** (0.005)
  instead of the value written in the script; `efl1` rendered “0.500” where the
  reference renders “0.5”.
- **`<drawingarea>` was chatty**: `gtk4` rendered its dimensions (“40:20”),
  `sdl3` and `ncurses` rendered “canvas”. The reference renders an empty string.
- ⛔ **`<progressbar>` made the fltk1 port ABORT** when it had no tag attribute
  at all: `get_tag_attribute()` asserts that `attr` is not NULL. The most
  ordinary tag there is, and the program stopped.
- **Sixteen more `atof` in fltk1** (`hscale`, `vscale`, `spinbutton`,
  `progressbar`, `timer`): the same locale trap, replaced by `g_ascii_strtod`.

### Changed
- ⚠️ **The forbidden-functions guard was not looking at C++.** It walked `*.c`
  and `*.h` only — yet `qt6` and `fltk1` have their ENTIRE widget layer in
  `.cpp`. It announced “no forbidden call” without having opened the files. It
  now takes `*.cpp`, `*.cc` and `*.hpp` — and it immediately found the sixteen
  `atof` above.
- **One behaviour bench case** (31-levelbar-drawingarea): corpus 30 → **31
  cases**.

## [2.3.0] — 2026-09-14 — The handle

MINOR release: **one new tag**, `<paned>`, backward compatible. Both
planned containers are delivered.

### Added
- **`<paned>`, on the seven ports.** Two areas and a handle the **user** drags:
  `<hbox>` freezes the split when the script is written, `<paned>` lets it move.
  Attributes: `orientation` (horizontal by default | vertical), `position`
  (pixels or `%`), `resizable`.
  ⚠️ **Exactly two children**; a third is **refused with a message**, never
  swallowed in silence — that was `<eventbox>`'s defect.
- Per port: `GtkPaned` (gtk3, gtk4), `QSplitter` (qt6), `Fl_Tile` (fltk1),
  `elm_panes` (efl1), a draggable handle built from an `InvisibleButton` (sdl3),
  an arrow-key movable boundary (ncurses).
- **One behaviour bench case** (30-paned): corpus 29 → **30 cases**.

### Fixed
- ⛔ **The content of an `<edit>` was read at the wrong place in the union**, on
  the `ncurses` port: `state.text.content` is a HEAP POINTER, `state.entry.buf` a
  1,024-byte array **at the same location**. Reading `entry.buf` returned the
  pointer's bytes then read past them until the first zero — a **read
  overflow**. Measured: `value="\xef\xbf\xbdjU"` instead of the text. Worse,
  typing WROTE into `entry.buf`, overwriting the pointer (a leak, then a
  `free()` on a fabricated pointer). Reading and writing now both go through
  `state.text`.

## [2.2.0] — 2026-09-13 — A grid, at last

MINOR release: **one new tag**, `<grid>`, backward compatible — no existing
script changes its rendering.

### Added
- **`<grid columns="N">`, on the seven ports.** Children are laid out in flow
  (document order, wrapping every N) and the columns are **aligned from one row
  to the next**. Until now the language had 62 widget types and **two** layout
  containers: a form was written by stacking `<hbox>` inside a `<vbox>`, and each
  row sized itself on its own. Attributes: `columns`, `row-spacing`,
  `column-spacing`, `homogeneous`; `space-expand`/`space-fill` per child.
  ⚠️ `<grid>` is not `<table>`: `<table>` is the column list of data inherited
  from gtkdialog.
- Per port: `gtk_grid_attach` (gtk3, gtk4), `QGridLayout` (qt6), `Fl_Grid`
  (fltk1, new in FLTK 1.4), hand-aligned boxes (efl1), `ImGui::BeginTable`
  (sdl3), equal-width columns (ncurses).
- **Two behaviour bench cases** (28-grid, 29-grid-flot): corpus 27 → **29
  cases**. Written BEFORE the code, with `.attendu` files produced by the gtk3
  reference.

### Fixed
- **fltk1 swapped `<levelbar>` and `<drawingarea>`.** Its local copy of
  `automaton.h` gave 0xBE to DRAWINGAREA and 0xBF to LEVELBAR — the opposite of
  the core, which creates widgets with ITS values. Measured: the reference
  renders `LB="0,5" DA=""`, fltk1 rendered `LB="" DA="0"`, both values crossed.
  Same family as the two-enum bug of the GTK4 variant (fixed on 2026-09-09).
  ⛔ A local copy of `automaton.h` NEVER renumbers.
- **Installing the GTK4 variant's headers silently skipped files.**
  `file(INSTALL)` compares TIMESTAMPS, not content: since `include/` was
  installed just before with the same names, an older `automaton.h` from
  `src-gtk4/` was ignored — and the gtk4 backend compiled against the
  reference's enum. Observed symptoms: `<filechooser>` rendered a date,
  `<password>` rendered “1”, `<calendar>` rendered empty. The core's
  `CMakeLists.txt` now deletes by name the headers that `src-gtk4/` is going to
  provide.

## [2.1.1] — 2026-09-13 — The tags that were pretending

PATCH release: no new tag, no XML language change — what was advertised is now
**made true**. Three backends carried a `widget_stubs.c` file: the tag was
accepted, printed a warning, and did nothing. Two more (`qt6`, `fltk1`) had no
stub file but the same hole, **invisible for lack of a bench case**. Three test
cases were added (25-eventbox, 26-linkbutton, 27-pulse): they measured the gap
before the fix, and they guard it after.

> Note: this English changelog has no 2.1.0 entry — the mirror lags behind the
> French one, which is the master. See [CHANGELOG.md](CHANGELOG.md).

### Fixed
- **`<eventbox>` dropped its content.** On `efl1`, `sdl3` and `ncurses` the
  stub never popped the stack: the wrapped child simply vanished. On `fltk1`
  only the FIRST child was kept, crushed to 100 x 30 — a wrapped `<frame>` went
  off screen. All four ports now wrap their content like a `<vbox>`.
- **`<linkbutton>` did not export its URI.** Five ports out of seven returned
  `LB=""` where the gtk3 reference returns the address: three through stubs,
  `qt6` by exporting the displayed LABEL instead of the URI (and reading it
  from `<input>` instead of `<default>`), `fltk1` by never reading the URI and
  doing nothing on click.
- **`<pulse>` did not export `pulse`.** Same count: five ports returned an empty
  string. `qt6` routed its export to the `<spinner>` one; `fltk1` only drew a
  label, with no bar.
- **`<image>` exported an empty string** on `efl1`, `sdl3` and `ncurses`: the
  export dispatcher short-circuited the real widget, which existed. It now
  returns the **icon name**, like the gtk3 reference.

### Added
- **`<filechooser>` really picks a file.** `sdl3` opens the **system native
  picker** through `SDL_ShowOpenFileDialog` / `SDL_ShowSaveFileDialog` /
  `SDL_ShowOpenFolderDialog` (XDG portal under Wayland) — SDL 3.2 API, no added
  dependency. `efl1` opens `elm_fileselector_button`. `ncurses` opens a real
  **in-terminal file browser** (arrows, `..`, `h` for hidden files, Esc to give
  up). Tag attribute `action`: `open` (default), `save`, `select-folder`.
- **`<pulse>` animates** everywhere: `elm_progressbar` pulse mode (efl1),
  `ImGui::ProgressBar` with a negative fraction (sdl3), a hand-drawn block going
  back and forth (fltk1, ncurses).
- **`<linkbutton>` really opens the link**: `SDL_OpenURL` (sdl3), `xdg-open`
  spawned **without a shell** (fork + execlp, URI as `argv[1]`) for `ncurses`,
  `efl1` and `fltk1` —
  a query URL commonly contains `&`, and going through `/bin/sh` would reopen an
  injection. A URI starting with `-` is refused.
- **Three behaviour bench cases** (25 to 27): the corpus grows from 24 to
  **27 cases**, replayed on all seven ports.

### Removed
- The `widget_stubs.c` files of the three backends that had one. The `<menu>`
  creator, which lived there without being a stub, moves to `widget_menubar.c`.

## [2.1.0] — 2026-09-12 — The house put in order

MINOR release: backward-compatible additions, no change to the core↔backend
contract nor to the XML language.

### Added
- `contract/`: the `sermo-contract.h` header (MIT) is **in the repository**.

### Fixed
- **A clone did not build.** Six backends included `sermo-contract.h` from
  `../../sermo-contract`, a neighbouring repository absent from any clone. Fixed
  by bringing the header in; its MIT licence is reproduced in
  `contract/LICENSE.MIT`.
- **`qt6` relieved of 9,198 dead lines**: nine upstream engine sources sitting in
  its `src/` and **never compiled** (the core comes from `libsermocore`). It now
  matches the level of its neighbours.
- **Three NUL bytes** in `dialog_state.h` files made those headers binary as far
  as git was concerned — no readable diff. Removed.
- File headers: 216 introduced themselves under a name that was not theirs
  (`sdl3dialog 1.0.0`, `SDL3/ImGui` inside the ncurses port…). A trace of the
  path they were built along, corrected.

### Ownership and provenance
- **602 files** carried a licence without saying who they belonged to. They now
  carry a copyright. **Zero orphans** across the five non-GTK ports.
- **Provenance measured**, no longer merely asserted: a file-by-file comparison
  against the upstream `gtkdialog 0.8.3` archive (GTK2 only, which is why the
  rendering layer of the five non-GTK ports is necessarily new). Table in
  `LICENCES.md`.
- `gtk3` has a **second upstream** on record: the Wayland `layer-shell` anchoring
  comes from the lineage taken up after Pere — copyrights Dima Krasner and Mick
  Amadio, preserved.

## [2.0.0] — 2026-09-09 — Modular edition

First version of the modular edition (not published). It is meant to replace the
monolithic 1.x lineage. The MAJOR bump reflects the **change of the core↔backend
boundary contract** (`sermo_backend.h`): a backend from the monolithic lineage no
longer links against the new core. The **XML language stays backward-compatible**:
gtkdialog / sermo 1.x scripts stay valid.

### Added
- **7th backend `ncurses`** (terminal, the lightest): TUI, headless path,
  behaviour parity 24/24 + XML 55/55; `SERMO_NCURSES_THEME`
  (light|dark|blue|grey) setting and image/icon suppression.
- **Light/dark theme per backend**, driven by `SERMO_DARK`
  (`sermo_desktop_is_dark()` in the core).
- `tests/run_examples.sh` bench: actually opens the 210 examples against a given
  binary (beyond parsing and the 24 behaviour cases).

### Changed
- **Phase 3**: the core↔backend contract is renamed `qt6_*` →
  **`sermo_be_*`** (the core no longer names any toolkit; loop =
  `sermo_be_run_loop`).
- **Version unified to 2.0.0** for the core and the seven backends shipped
  together.

## [1.1.1] — Modularisation (Phase 1)

The modular edition splits monolithic sermo into a single **core**
(`libsermocore`) and autonomous **rendering backends**, one per toolkit. The XML
language and observable behaviour stay identical to sermo 1.1.x.

### Added

- **`libsermocore`**: syntactic core (Flex/Bison lexer/parser) + hardened
  execution (`safe_system`/`safe_popen`), variables, actions, automaton — with
  **no graphical dependency** in the neutral variant.
- **Three core build variants** from a largely unified source: neutral (shim +
  stubs, for qt6/fltk1/efl1/sdl3/ncurses), `SERMOCORE_GLIB` (real GLib/GTK 3),
  `SERMOCORE_GTK4` (gtk4sermo's rewritten core files).
- **Seven backends** consuming the core via pkg-config (`sermocore.pc`).
- **Frontier contract** `sermo_backend.h`: hook `sermo_backend_toolkit_init()`
  replacing the hard-coded `gtk_init`.
- **Separate packaging**: `sermo-core-dev` (static + headers + `.pc`, depends on
  libc6 only) plus one `sermo-backend-<t>` per toolkit with **disjoint**
  dependencies (derived from `ldd` → `dpkg -S`). `sermo` alias via
  `update-alternatives`; the `gtkdialog` command ships in a separate
  `sermo-gtkdialog` package (link → gtk3sermo; Conflicts/Replaces/Provides
  `gtkdialog, gtk3dialog, haplo-dialog` to avoid a file clash with the original
  gtkdialog and BunsenLabs' `gtk3dialog`).

### Changed

- The GObject attribute bridge moves out of the core into each backend
  (`tag_set_property.c`).
- `main()` now lives in the core and calls the backend's init hook.

### Fixed

- **efl1**: footer clipping (fixed window) → default width/height treated as
  **minimums**, the window grows to content.
- **efl1**: `calendar` returned the date off by one day (broken `elm_calendar`
  `time_t` round-trip across DST) → canonical date kept outside that round-trip.
  efl1 back to 24/24.
- **gtk4**: 3 value discrepancies (`05-filechooser`→date, `11-infobar`→type,
  `13-password`→`1`) caused by **two distinct `WIDGET_*` enums** in the
  `SERMOCORE_GTK4` variant (the generated parser saw the reference `automaton.h`
  while gtk4sermo's core files saw their own; the 0xB4–0xC3 block is reordered).
  `GTK4SRC` put first on the include path → a single enum. gtk4 back to 24/24.
- **qt6**: missing button icons under bare Xvfb → `sermo_icon_lookup` fallback.
- **System theme**: shared `sermo_desktop_is_dark()` detection; each port follows
  the current system theme. efl1 stays dark by default.

### Port status (Phase 1)

All seven ports at full parity (24/24) — six in GUI, ncurses in a terminal
(behaviour bench replayed headless in batch mode). gtk4 runs on the dedicated
`SERMOCORE_GTK4` variant (GTK 4 dropped `gtk_main`/`gtk_socket`/the old event
model). See [BILAN_SANTE.md](BILAN_SANTE.md) (French only).

### Coming

- **Part 3**: generalise the `qt6_*` bridges to `sermo_be_*`, move the
  event loop into the backend. Enables reuniting gtk4 on the unified source, a
  clean shared `.so`, then process isolation (IPC).

---

## Upstream history

This modular edition continues the **sermo** lineage (itself from **gtkdialog**,
GPL-2.0-or-later). The monolithic sermo version history is kept in the original
sermo repositories. This modular edition restarts from functional level 1.1.1.
