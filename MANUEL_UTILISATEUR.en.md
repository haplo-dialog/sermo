# User Manual — sermo

[Français](MANUEL_UTILISATEUR.md)

**Version:** 3.4.0
**Licence:** GPL-2.0-or-later | **Distributor:** haplo-dialog (devel@haplo-dialog.fr)

---

## Table of contents

1. [Introduction](#1-introduction)
2. [Installation](#2-installation)
3. [First steps](#3-first-steps)
4. [Basic syntax](#4-basic-syntax)
5. [Widget reference](#5-widget-reference)
6. [Actions and signals](#6-actions-and-signals)
7. [Variables and input/output](#7-variables-and-inputoutput)
8. [Practical examples](#8-practical-examples)
9. [Integrating into a shell script](#9-integrating-into-a-shell-script)
10. [FAQ and troubleshooting](#10-faq-and-troubleshooting)

---

## 1. Introduction

`sermo` is a command-line utility that builds **graphical interfaces** from any
shell, Python, Perl or other interpreted script — without writing a single line
of graphical code.

The principle is simple: you describe your interface in **XML**, and sermo
displays it. When the dialog ends **through a button**, the values entered are
returned on standard output as shell variables.

**This manual describes the XML language**, which is **identical across sermo's
nine backends** (gtk3, gtk4, qt6, fltk1, efl1, sdl3, lvgl, ncurses, html): the
same script renders an equivalent interface everywhere; html writes it as an
HTML page instead of displaying it. In this document `sermo` means the
backend selected by default on your system (`update-alternatives`), but you can
also call a specific backend (`gtk3sermo`, `qt6sermo`…).

**Minimal example:**

```bash
export DIALOG='
<window title="Welcome">
  <vbox>
    <text><label>Enter your name:</label></text>
    <entry><variable>NAME</variable></entry>
    <button><label>OK</label><action>EXIT:ok</action></button>
  </vbox>
</window>'

sermo --program=DIALOG
# Output: NAME="John"  EXIT="ok"
```

### 1.1 Compatibility

sermo is **compatible** with historical gtkdialog scripts. The
`sermo-gtkdialog` package (which provides the virtual `gtkdialog` package) makes
the `gtkdialog` command a link to the GTK 3 backend, so scripts calling
`gtkdialog` keep working. Visible differences:

- The look follows the **current system theme** (light/dark).
- Colours are given as `rgba(r,g,b,a)` or `#RRGGBB`.
- The interactive embedded terminal requires VTE (gtk3sermo, gtk4sermo); on the
  other ports, `<terminal>` shows the output of its command (see §5).

---

## 2. Installation

### 2.1 From packages

sermo ships **separate** Debian packages — one backend per toolkit, each with
the core linked into its binary. There is no apt repository: the packages are
attached to each release, with the `SHA256SUMS` file and its signature
`SHA256SUMS.asc`. Download, check, install:

```bash
(
set -eu
V=3.4.0
U=https://gitlab.com/api/v4/projects/85674825/packages/generic/sermo/$V
E=66C7F4AD7A58A037967F833937999F997570F1ED
P="sermo-backend-gtk3_$V-1_amd64.deb"
D=$(mktemp -d); chmod 755 "$D"; cd "$D"
for f in $P SHA256SUMS SHA256SUMS.asc; do curl -fLO "$U/$f"; done
curl -fLO https://haplo-dialog.fr/cle-haplo-dialog.asc
export GNUPGHOME="$D/cles"; mkdir -m 700 "$GNUPGHOME"
gpg --quiet --import cle-haplo-dialog.asc
gpg --status-fd 1 --verify SHA256SUMS.asc SHA256SUMS 2>/dev/null \
    | grep -q "^\[GNUPG:\] VALIDSIG .* $E\$" || { echo "signature refused: nothing is installed" >&2; exit 1; }
for f in $P; do
    grep -x "[0-9a-f]\{64\}  $f" SHA256SUMS | sha256sum -c - || { echo "$f : checksum missing or wrong: nothing is installed" >&2; exit 1; }
done
sudo apt install $(printf ' ./%s' $P)
)
```

The block stops at the first failed check: `apt` is called only if the signature
comes from the expected key (`E=` line) and every package has its checksum in the
signed list. The `P=` line says what to install:

```bash
P="sermo-backend-fltk1_$V-1_amd64.deb"      # FLTK, without pulling in GTK or Qt
P="sermo-backend-gtk3_$V-1_amd64.deb sermo-gtkdialog_$V-1_all.deb sermo-doc_$V-1_all.deb"   # + the gtkdialog command
```

The `-1` is the Debian revision of the release (the number after the dash):
use the one of the files attached to the release.

The key fingerprint must be
`66C7 F4AD 7A58 A037 967F  8339 3799 9F99 7570 F1ED`: compare it with the one in
the README on GitLab and on GitHub. The checksums are signed, not each `.deb`.
Download and details: [README.en.md](README.en.md#install).

The `sermo` alias (`/usr/bin/sermo`) is managed by `update-alternatives`: every
installed backend registers there and you choose the default.

### 2.2 From source

See [COMPILE.en.md](COMPILE.en.md). In short, you first build the `libsermocore`
core, then the backend of your choice against that core.

### 2.3 Checking the installation

```bash
echo '<window><vbox>
  <text><label>sermo works!</label></text>
  <button><label>Close</label><action>EXIT:ok</action></button>
</vbox></window>' | sermo --stdin
```

A window should appear. If it opens, the installation succeeded.

---
## 3. First steps

### 3.1 Ways to use it

sermo accepts its XML in three ways:

**From stdin:**
```bash
echo '<window>...</window>' | sermo --stdin
```

**From an environment variable:**
```bash
export MY_DIALOG='<window>...</window>'
sermo --program=MY_DIALOG
```

**From a file:**
```bash
sermo --file=my_interface.xml
```

### 3.2 Getting the values back

When the dialog ends through an `EXIT:` action — which is what a button does —
sermo prints on stdout the values of every named widget, then the `EXIT` line. To
use them in your script:

```bash
export DIALOG='
<window title="Form">
  <vbox>
    <entry><variable>FIRSTNAME</variable></entry>
    <entry><variable>LASTNAME</variable></entry>
    <button><label>Confirm</label><action>EXIT:confirm</action></button>
    <button><label>Cancel</label><action>EXIT:cancel</action></button>
  </vbox>
</window>'

# --do: the values arrive as environment variables, never going back through
# the shell. This is the recommended route (see §8.1).
sermo --program=DIALOG --do='
    if [ "$EXIT" = "confirm" ]; then
        echo "Hello $FIRSTNAME $LASTNAME!"
    fi'
```

⚠️ **Closing the window with the cross returns no value at all.** If the user
closes through the window manager (the cross, `Alt+F4`), the whole output is
`EXIT="abort"`: no `FIRSTNAME=…` line. Measured on 2026-09-19 against the 2.7.1
package binary. Likewise, the `closewindow:` action on the last window returns
only `EXIT="closewindow"`. Your script must therefore treat both values as an
abandon, and rely on the variables only when `EXIT` carries the value of one of
your buttons.

### 3.3 Off-screen PNG rendering (`--render-png`)

To produce an image of the interface **without opening a window** — a
deterministic capture for documentation, a thumbnail or a visual test:

```bash
sermo --render-png output.png --file=my_interface.xml
```

**`--render-png` runs no command.** `<input>` elements that launch a command
stay empty in the image, and each refusal is reported on standard error: you
can thus render a preview of an XML you did not write. For the image of a
dialog with its real values (a bar, a gauge, a dashboard), ask for it:
`SERMO_RENDER_EXEC=1 sermo --render-png …` — keep it for XML you trust.
`<input file>` elements are read in both cases; `SERMO_NO_FILES=1` closes
them. Up to 3.2.0, `--render-png` ran the dialog's commands.

Off-screen rendering is available on **seven graphical backends** (`gtk3`,
`gtk4`, `qt6`, `fltk1`, `efl1`, `sdl3`, `lvgl`) — `gtk3`/`gtk4`/`fltk1` through a virtual
display (xvfb) where the backend writes the PNG itself, `qt6`/`efl1`/`sdl3`
through their offscreen platform, and `lvgl` by drawing the image without
opening a window. `ncurses` stays a **terminal** display (no image; text
preview through `--print-ir`), and `html` writes a page, not an image.

The size asked for through `default-width`/`default-height` is honoured on the
first six; `lvgl` renders 500×330 for 500×320 asked. Up to 2.7.1, `qt6` ignored it and sometimes produced a 2×2 pixel image when
the window held a drop-down list — `tests/garde_taille_fenetre.sh` now checks
this on every graphical port.

---

## 4. Basic syntax

### 4.1 Structure of a document

```xml
<window title="Window title" resizable="true" default-width="400" default-height="300">
  <vbox>
    <text><label>Your widgets here</label></text>
  </vbox>
</window>
```

Every sermo document starts with `<window>`. Widgets are nested inside containers
(`<vbox>`, `<hbox>`, `<frame>`, `<notebook>`).

### 4.2 Attributes common to all widgets

| Attribute | Values | Description |
|----------|---------|-------------|
| `sensitive` | `true` / `false` | Enable/disable the widget |
| `visible` | `true` / `false` | Show/hide the widget |
| `tooltip-text` | text | Tooltip on hover (gtk3 and gtk4 only) |
| `width-request` | number | Minimum width in pixels (depends on the port, see below) |
| `height-request` | number | Minimum height in pixels (depends on the port, see below) |

**`width-request` and `height-request` do not apply everywhere.** What each
port reads (re-read in the code on 2026-10-19):

- **gtk3, gtk4**: every widget (it is a property of every GTK widget).
- **qt6, fltk1**: most input and display widgets (button, entry, list,
  `<edit>`, `<drawingarea>`…), widget by widget; not `<hbox>`, `<paned>`,
  `<switch>`, `<spinner>`, `<calendar>` or `<timer>`.
- **efl1**: `<window>`, `<drawingarea>`, `<paned>` (to place the divider
  `position=` given in pixels) and `height-request` of `<image>` (icon size).
- **sdl3, lvgl, ncurses, html**: `<window>` only, plus `height-request` of
  `<image>` (icon size). Their `<drawingarea>` reads the `<width>` and
  `<height>` sub-elements.

Elsewhere, the attribute is accepted and has no effect.

### 4.3 Common content tags

| Tag | Description |
|--------|-------------|
| `<variable>NAME</variable>` | Name of the variable exported on output (see §3.2) |
| `<label>text</label>` | Label shown in the widget |
| `<default>value</default>` | Initial value of the widget |
| `<input>command</input>` | Shell command whose output feeds the widget |
| `<action>ACTION:arg</action>` | Action triggered by an interaction |
| `<sensitive>false</sensitive>` | Disable the widget at startup |
| `<width>N</width>` and `<height>N</height>` | Size read by some widgets only: most gtk3 and gtk4 widgets, `<pixmap>` on qt6 and html, `<drawingarea>` on sdl3, lvgl, ncurses and html |

**Every tag is written opened then closed.** The self-closing form is not
recognised by the parser: `<hseparator></hseparator>` and not `<hseparator/>`,
`<button ok></button>` and not `<okbutton/>`. An empty container is refused too:
a `<vbox>` must contain at least one widget.

---

## 5. Widget reference

### 5.1 Containers

#### `<window>` — Main window

```xml
<window title="My Application" resizable="true" default-width="500" default-height="400">
  <vbox>
    <text><label>Window content</label></text>
  </vbox>
</window>
```

Specific attributes:

| Attribute | Read by |
|----------|--------|
| `title` | all nine ports |
| `default-width`, `default-height` | all nine ports: starting size, in pixels |
| `resizable` | gtk3, gtk4, qt6, fltk1 |
| `decorated`, `icon-name` | gtk3 and gtk4 only |

⚠️ `width` and `height` set **as attributes** on `<window>` are read by no
port: the window keeps its natural size. Write `default-width` and
`default-height`.

gtk3 and gtk4 also apply, as a GTK property, any attribute named after a
property of the widget (this is how `tooltip-text`, `decorated` or `icon-name`
work there); the other ports only read the attributes they know.

#### `<vbox>` and `<hbox>` — Layout boxes

```xml
<vbox space-expand="true" space-fill="true">
  <hbox homogeneous="false" spacing="5">
    <text><label>Left</label></text>
    <text><label>Right</label></text>
  </hbox>
</vbox>
```

`<vbox>` stacks vertically, `<hbox>` horizontally. Attributes: `homogeneous`,
`spacing`, `space-expand`, `space-fill`.

#### `<frame>` — Titled frame

```xml
<frame label="Options" label-xalign="0.0">
  <vbox><text><label>Frame content</label></text></vbox>
</frame>
```

#### `<notebook>` — Tabs

```xml
<notebook tab-labels="Tab 1|Tab 2">
  <vbox><text><label>Content of tab 1</label></text></vbox>
  <vbox><text><label>Content of tab 2</label></text></vbox>
</notebook>
```

The tab titles come from `tab-labels="A|B"`, in page order.

Page shown at startup: the `page="1"` attribute (pages are counted from 0), or
an `<input>` whose first line gives the page number. If both are present,
`page=` wins at startup; a `refresh:` then re-reads the `<input>`. Same rule on
all 9 ports.

Variable: **the index of the visible page** (`0` for the first one).

#### `<expander>` — Collapsible section

```xml
<expander expanded="true">
  <vbox><text><label>Collapsed content</label></text></vbox>
  <label>Details</label>
  <variable>OPEN</variable>
</expander>
```

A section the user opens and collapses. It **exports its state**: `true` when
open, `false` otherwise.

- `expanded="true"` (or `yes`, or `1`) opens it at startup. **Without that
  attribute the section is collapsed** — that is the reference behaviour.
- The title can be written either way: as a tag attribute `label="Details"`, or
  as an element `<label>Details</label>`. Both work.
  ⚠️ **The `<label>` element goes AFTER the content**, with the other attributes:
  the grammar is `<expander>` content, then attributes. Placed before it, the
  parser refuses it — `syntax error near '<label>'`.
  ⚠️ The short form `<expander Title>` does not exist here.

#### Scrollable area — the `scrollable` attribute

There is **no** `<scrolledwindow>` tag. Scrolling is an **attribute** set on a
box, `<vbox>` or `<hbox>`:

```xml
<vbox scrollable="true" height-request="200">
  <text><label>Line 1</label></text>
  <text><label>Line 2</label></text>
  <text><label>…</label></text>
</vbox>
```

`scrollable="true"` (or `yes`, or `1`) wraps the box in a scrollable area when
it is created. The attribute is only read on `<vbox>` and `<hbox>`, and only by
the automaton of the gtk3 and gtk4 ports; the other ports do not read it. On
another widget, it has no effect.

`<tree>`, `<list>`, `<table>` and `<terminal>` do not need it: on gtk3 and gtk4,
they are **always** placed in a scrollable area.

---

### 5.2 Input widgets

#### `<entry>` — Single-line text field

```xml
<entry>
  <variable>TEXT</variable>
  <default>initial value</default>
  <action signal="activate">EXIT:ok</action>
</entry>
```

#### `<edit>` — Multi-line text area

```xml
<edit width-request="400" height-request="200">
  <variable>CONTENT</variable>
  <default>Line 1
Line 2</default>
</edit>
```

#### `<spinbutton>` — Numeric selector

```xml
<spinbutton range-min="0" range-max="100" range-step="1" digits="0">
  <variable>VALUE</variable>
  <default>50</default>
</spinbutton>
```

#### `<hscale>` / `<vscale>` — Slider

```xml
<hscale range-min="0" range-max="255" range-step="1" draw-value="true">
  <variable>BRIGHTNESS</variable>
  <default>128</default>
</hscale>
```

---

### 5.3 Selection widgets

#### `<checkbox>` — Checkbox

```xml
<checkbox>
  <label>Enable notifications</label>
  <variable>NOTIF</variable>
  <default>true</default>
  <action>REFRESH:OTHER_WIDGET</action>
</checkbox>
```

The variable is `true` or `false`.

#### `<radiobutton>` — Radio button (exclusive choice)

```xml
<vbox>
  <radiobutton><label>Option A</label><variable>CHOICE_A</variable></radiobutton>
  <radiobutton><label>Option B</label><variable>CHOICE_B</variable></radiobutton>
</vbox>
```

The buttons of one container form a group. When none of them has
`<default>true</default>`, the first one is checked (on all nine ports since
2.8.2).

#### `<comboboxtext>` — Simple drop-down list

```xml
<comboboxtext>
  <variable>COLOUR</variable>
  <item>Red</item>
  <item>Green</item>
  <item>Blue</item>
  <default>Green</default>
</comboboxtext>
```

`<comboboxentry>` is written the same way and adds a free-text field on gtk3,
gtk4 and qt6; elsewhere it is a plain list. A `<default>` that is not in the
list stays the value of a `<comboboxentry>` as long as nothing is chosen, on
the nine ports.

The `<action>` of a drop-down list runs when the widget's text changes: an
item is chosen, or `refresh:`, `clear:`, `removeselected:` leave a different
choice. It never runs at start-up, even when `<default>` picks an item.
`clear:` empties the list; `refresh:` reloads it and erases the free text;
`removeselected:` removes the chosen item and takes the previous one. Same
rule on the nine ports since 3.3.0.

#### `<list>` — List with selection

```xml
<list>
  <variable>SELECTION</variable>
  <item>Item 1</item>
  <item>Item 2</item>
</list>
```

Without `<default>`, the first row of a `<list>`, `<tree>` or `<table>` is
chosen only if that widget takes the focus when the window opens, that is if it
is the first focusable widget of the window (visible and sensitive); otherwise
nothing is chosen. `<default>` chooses the row you
want. Same rule on all nine ports since 2.8.2.

#### `<tree>` — Multi-column tree/table

```xml
<tree selection-mode="single" column-header-active="true">
  <variable>ROW</variable>
  <label>Name|Size|Date</label>
  <input>ls -lh --time-style=short | awk 'NR>1{print $9"|"$5"|"$6" "$7}'</input>
</tree>
```

---

### 5.4 Buttons and actions

#### `<button>` — Generic button

```xml
<button>
  <label>Click here</label>
  <action>EXIT:clicked</action>
</button>
```

With an icon:
```xml
<button>
  <input file stock="gtk-open"></input>
  <label>Open</label>
  <action>FILESELECT:FILE</action>
</button>
```

#### Standard dialog buttons

```xml
<hbox>
  <button ok></button>
  <button cancel></button>
</hbox>
```

These buttons carry the standard labels and shortcuts and produce `EXIT="OK"` or
`EXIT="Cancel"`.

Five forms exist: `<button ok>`, `<button cancel>`, `<button help>`,
`<button yes>` and `<button no>`. They are written **exactly like that** — a
single space, and a closing `</button>` tag: the parser recognises them as a
whole (`gtkdialog_lexer.l`), there is no `<okbutton/>` tag.

#### `<togglebutton>` — Toggle button

```xml
<togglebutton>
  <label>Enable</label>
  <variable>STATE</variable>
  <default>false</default>
  <action>REFRESH:OTHER</action>
</togglebutton>
```

---

### 5.5 Display

#### `<text>` — Text label

```xml
<text use-markup="true">
  <label>&lt;b&gt;Bold text&lt;/b&gt; and &lt;i&gt;italic&lt;/i&gt;</label>
</text>
```

⚠️ **A `<text>` keeps the trailing newline of its `<input>`.** With
`<input>echo 21.5</input>` (or an `<input mqtt>` receiving `21.5`), the exported
value is `"21.5⏎"`, newline included; an `<entry>` removes it. This is the
behaviour inherited from gtkdialog, identical on gtk3, gtk4, qt6, fltk1, sdl3,
efl1, lvgl and ncurses (measured on 2026-10-18, packages 3.1.0-6): it is kept so
that the values existing scripts read do not change. For a value without a
newline, use `printf` rather than `echo`, or strip it in the script that reads
the output (`v=${TEMPERATURE%$'\n'}`).

#### `<pixmap>` — Image

```xml
<pixmap width-request="64" height-request="64">
  <input file>/path/to/image.png</input>
</pixmap>
```

#### Common rule for numeric values

`<hscale>`, `<vscale>` and `<spinbutton>` export their value
according to the **`digits=`** attribute: `digits="0"` (the default) gives an
integer, `digits="2"` gives two decimals. `<levelbar>` does not read
`digits=`: it writes its value in the shortest form (`0.5`, `1`).

The number is **always written with a dot**, never a comma, whatever the
machine's locale. A script comparing against `"2.50"` gets the same thing
everywhere.

`<progressbar>` **exports nothing**: it is a display, not an input.

#### `<progressbar>` — Progress bar

```xml
<progressbar>
  <variable>PROGRESS</variable>
  <input>echo 75</input>
</progressbar>
```

The expected value is a **percentage, between `0` and `100`** — not a fraction.
This manual long claimed "between `0.0` and `1.0`", and its example wrote
`echo 0.75`: measured on 2026-09-20 against sdl3sermo, `0.75` gives a bar at
**0 %**, `75` fills it three quarters of the way.

⚠️ **Write an integer.** gtk3 reads the value with `strtol`: `0.75` is `0` there.
The neutral ports divide by 100: `0.75` gives 0.75 % — empty to the eye. A
decimal does not "sort of work" anywhere.

`<progressbar>` **exports nothing**: it is a display, not an input. For a level
gauge, see `<levelbar>`, which has its own `range-min` / `range-max`.

#### `<statusbar>` — Status bar

```xml
<statusbar>
  <variable>STATUS</variable>
  <default>Ready</default>
</statusbar>
```

---

### 5.6 Special widgets

#### `<colorbutton>` — Colour picker

```xml
<colorbutton>
  <variable>COLOUR_HEX</variable>
  <default>#ff6600</default>
</colorbutton>
```

#### `<fontbutton>` — Font picker

```xml
<fontbutton>
  <variable>FONT</variable>
  <default>Sans 12</default>
</fontbutton>
```

#### `<terminal>` — Embedded terminal

```xml
<terminal width-request="600" height-request="300">
  <variable>TERMINAL</variable>
  <input>echo "ls -la"</input>
</terminal>
```

The terminal starts a shell (`/bin/sh`, or the `argv0`, `argv1`… attributes). The
**output** of the `<input>` command is typed into that shell, as if from the
keyboard: here, `ls -la` runs in the terminal. The variable returns the shell's
PID.

This interactive shell exists only on gtk3 and gtk4 (VTE), and on qt6 built
with QTermWidget (the Debian package is not: it does not ask for
qtermwidget6). Elsewhere (qt6 without QTermWidget, fltk1, efl1, sdl3, lvgl,
ncurses, html), `<terminal>` runs the `<input>` command and shows its output,
read-only; fltk1 shows it in an `Fl_Terminal`, which renders ANSI colours.

#### `<timer>` — Timer

```xml
<timer milliseconds="true" interval="1000" visible="false">
  <variable>CLOCK</variable>
  <action>REFRESH:DISPLAY</action>
</timer>
```

Fires an action at a regular interval: `interval` counts whole seconds, or
milliseconds when `milliseconds="true"` (a boolean, not a duration). A zero or
negative `interval` counts as 1. `disable:NAME` stops the timer: it no longer
runs its actions and its variable returns `false`, on the nine ports.

---

### 5.7 Menus

```xml
<menubar>
  <menu label="File">
    <menuitem>
      <label>Open</label>
      <action>FILESELECT:FILE</action>
    </menuitem>
    <menuitemseparator></menuitemseparator>
    <menuitem>
      <label>Quit</label>
      <action>EXIT:quit</action>
    </menuitem>
  </menu>
</menubar>
```

### 5.8 Additional widgets

Available on every backend (native on GTK, reimplemented elsewhere):

#### switch — On/off switch

```xml
<switch><variable>MY_SWITCH</variable><default>true</default></switch>
```

Variable: `true` when on, `false` otherwise.

#### filechooser — File/folder picker

```xml
<filechooser>
  <label>Choose a file</label>
  <variable>FILE</variable>
  <default>/home/user</default>
</filechooser>
```

For a folder: `<filechooser action="select-folder">`.

The `<chooser>` tag, on the other hand, embeds the picker INSIDE the window (GTK
3 and GTK 4); its `<default>` is the folder shown, and the value of the variable
as long as nothing is chosen. On the other ports it becomes a `<filechooser>`: a button
opening the toolkit's dialog.
Variable: absolute path of the selected file/folder.

Depending on the port: gtk3/gtk4 and qt6 open their toolkit's picker, `sdl3` the
**system** one (XDG portal), `efl1` `elm_fileselector`, `ncurses` a browser
**inside the terminal** (arrow keys, `..`, `h` for hidden files).

#### calendar — Date picker

```xml
<calendar><variable>DATE</variable><default>2026-05-21</default></calendar>
```

Variable: date in ISO 8601 `YYYY-MM-DD` format.

The `year`, `month` and `day` attributes set the date on top of `<default>`
(or, without one, on top of today's date); `month` counts from 0 (`month="1"`
is February). An attribute that does not leave an existing date is ignored.
Same rule on the nine ports since 3.3.0.

#### linkbutton — Hyperlink button

```xml
<linkbutton>
  <label>Visit haplo-dialog</label>
  <default>https://haplo-dialog.fr</default>
  <variable>LINK</variable>
</linkbutton>
```

Variable: the URI (`<default>`), not the displayed label. Clicking opens the
address in the default application.

#### searchentry — Search field

```xml
<searchentry>
  <label>Search...</label>
  <variable>TERM</variable>
  <action>grep "$TERM" /var/log/syslog | head -20</action>
</searchentry>
```

#### infobar — Notification bar

```xml
<infobar>
  <label>Operation succeeded.</label>
  <default>info</default>
  <variable>STATUS</variable>
</infobar>
```

Types for `<default>`: `info`, `warning`, `error`, `question`, `other`.

#### grid — Table layout

```xml
<grid columns="2" row-spacing="4" column-spacing="8">
  <text><label>Name</label></text>   <entry><variable>NAME</variable></entry>
  <text><label>Email</label></text>  <entry><variable>MAIL</variable></entry>
</grid>
```

Children are placed **in flow**: in document order, left to right, wrapping every
`columns` children. Columns are **aligned from one row to the next** — something
a stack of `<hbox>` inside a `<vbox>` cannot do.

Attributes: `columns` (required in practice; without it, a single column and a
warning), `row-spacing`, `column-spacing`, `homogeneous`. Per child, as in the
boxes: `space-expand`, `space-fill`.

⚠️ **`<grid>` is not `<table>`.** `<table>` is the column list inherited from
gtkdialog: **data**. `<grid>` is a **layout**.

Variable: empty string — a container has no value of its own.

#### paned — Two areas and a handle

```xml
<paned orientation="horizontal" position="35%">
  <list><variable>FILES</variable><item>a.txt</item><item>b.txt</item></list>
  <edit><variable>CONTENT</variable></edit>
</paned>
```

Gives the **user** a way to redistribute space between two areas. `<hbox>` fixes
the split when the script is written; `<paned>` lets it move.

Attributes: `orientation` (`horizontal` by default — two areas side by side,
vertical handle; `vertical` — one above the other), `position` (initial
position, in pixels or as a `%`), `resizable="false"` (frozen handle).

⚠️ **Exactly two children.** A third is **refused with a message** on standard
error — to put more, wrap them in a `<vbox>`.

Depending on the port: `GtkPaned` (gtk3, gtk4), `QSplitter` (qt6), `Fl_Tile`
(fltk1), `elm_panes` (efl1), a draggable immediate-mode handle (sdl3). In a
terminal the handle moves with the **arrow keys** when it has focus.

Variable: empty string — a container has no value of its own.

#### levelbar — Level gauge

```xml
<levelbar range-min="0" range-max="1"><variable>LEVEL</variable><default>0.5</default></levelbar>
```

A gauge: it shows **where you stand** within a range. For progress that advances,
use `<progressbar>`; for activity with no known end, `<pulse>`.

Variable: the value, written with a decimal **dot** — never a comma, whatever the
machine's locale. A script comparing against `"0.5"` gets the same thing
everywhere.

**Optional renderings (since 3.4.0).** The `render` attribute changes how the
gauge is **drawn**, never its value:

| On `<levelbar>` | Drawing |
|---|---|
| `render="gauge"` | an arc. `threshold-low` and `threshold-high` set two thresholds: zones marked on the arc; beyond a threshold, another tint **and** a triangle under the value |
| `render="trend"` | the curve of the latest values, one point per `refresh`. `trend-points` says how many to keep (60 by default, 2 to 2000). The axis counts `refresh` calls, not seconds |

| On an `<hbox>` or a `<vbox>` that holds only `<levelbar>` | Drawing |
|---|---|
| `render="ring"` | a ring, one share per gauge, the total in the centre, number and value in the legend. Twelve gauges at most, whose range starts at 0 |
| `render="shape"` | a free shape, one axis per gauge scaled to its own range (3 to 12 gauges, different units allowed). `shape-echoes` (0 to 5) keeps the previous shapes, faded |

```xml
<levelbar render="gauge" range-min="0" range-max="100" threshold-low="20" threshold-high="80">
  <variable>LOAD</variable><input>echo 60</input>
</levelbar>
<hbox render="ring">
  <levelbar range-min="0" range-max="100"><variable>A</variable><input>echo 30</input></levelbar>
  <levelbar range-min="0" range-max="100"><variable>B</variable><input>echo 80</input></levelbar>
</hbox>
```

The drawing comes from the **optional `libsermo-rendus1` package**: installing
it is enough, on the eight ports that draw. sermo loads it only when a dialog
uses `render`, and works without it. Without that package, with
`SERMO_NO_METRON=1`, or when the content does not fit (anything other than
gauges in the box, a range that does not start at 0 for the ring, fewer than
three gauges for the shape): **ordinary bars, and the same values**. ncurses
always keeps its bars. html draws the gauge, the ring and the shape into the
page; it leaves the curve as a bar and ignores `shape-echoes`, because a page
receives no `refresh`. The renderings are not ported to Windows. A complete
dialog: `examples/showcase/06-rendus.sh`.

#### drawingarea — Drawing area

```xml
<drawingarea width-request="200" height-request="120">
  <width>200</width><height>120</height>
  <variable>AREA</variable>
</drawingarea>
```

A free surface, reserved for drawing. **Variable: empty string.** With
`embed="true"`, and only with gtk3 or qt6 under X11, it holds the X11 id of the area once
shown: this is what lets a video play inside it (`<action media>`, key
`dans=$AREA`). The number changes at every run.
With gtk3, `media="NAME"` also makes the area paint the pictures of the player
`NAME` rendered "in the area"; outside X11, the variable (with `embed="true"`)
then holds `zone`.

Size: gtk3, gtk4, qt6, fltk1 and efl1 read the `width-request` /
`height-request` attributes; sdl3, lvgl, ncurses and html read the `<width>` /
`<height>` sub-elements. Writing both, as above, gives the same size on all 9
ports. Without a size, the area is 300 × 200 on sdl3, lvgl, ncurses and html,
200 × 150 on efl1.

#### wizard — A sequence of steps

```xml
<wizard>
  <vbox><text><label>Step 1</label></text></vbox>
  <vbox><text><label>Step 2</label></text></vbox>
  <variable>STEP</variable>
  <action>echo "wizard finished"</action>
</wizard>
```

Each child is a **step**; the tag builds the navigation — Back, Next, Finish.
"Finish" runs the wizard's `<action>`; it **closes nothing** by itself, that is
for the script to decide (a `<button ok>` does that).

In a terminal, the left/right arrows change step when the row has focus.
Variable: **the index of the current step**.

#### menubutton — A local menu

```xml
<menubutton>
  <menuitem><label>Copy</label><action>…</action></menuitem>
  <menuitem><label>Paste</label><action>…</action></menuitem>
  <label>Actions</label>
  <variable>CHOICE</variable>
</menubutton>
```

A menu **where you are**, not only at the top of the window like `<menubar>`. Its
children are ordinary `<menuitem>`.

⚠️ **Order matters**: the `<menuitem>` first, then `<label>` and `<variable>` —
as with `<eventbox>`.

Variable: **the label of the last item chosen**, empty before any choice.

#### stack — Pages without tabs

```xml
<stack page="0" switcher="true">
  <vbox><text><label>Page 0</label></text></vbox>
  <vbox><text><label>Page 1</label></text></vbox>
  <variable>PAGE</variable>
</stack>
```

This is `<notebook>` **without the tabs**: a single page is shown, and the script
(or the wizard) decides which. Attributes: `page` (index of the initial page,
0-based), `switcher="true"` (adds a row of numbered buttons to change page).

Variable: **the index of the visible page**, like `<notebook>`.

#### flowbox — Children that arrange themselves

```xml
<flowbox max-children-per-line="3" column-spacing="8" row-spacing="6">
  <button><label>One</label></button>
  <button><label>Two</label></button>
  <button><label>Three</label></button>
  <button><label>Four</label></button>
</flowbox>
```

Children fill a line then move on to the next. Where `<grid>` fixes the number of
columns, this one adapts to it.

Attributes: `min-children-per-line`, `max-children-per-line`, `column-spacing`,
`row-spacing`, `selection-mode` (`none` by default | `single` | `browse` |
`multiple`).

Variable: **the index of the selected child**, empty if there is none.

⚠️ **Depending on the port**: gtk3 and gtk4 genuinely reflow when the window
shrinks (GtkFlowBox). The others arrange into **N fixed columns** — same initial
rendering, without reflow. And only gtk3/gtk4 can **select**: elsewhere the
variable stays empty.

#### overlay — Stacked children

```xml
<overlay>
  <pixmap><input file>/usr/share/pixmaps/debian-logo.png</input></pixmap>
  <text><label>badge</label></text>
</overlay>
```

The **first** child is the background; the following ones float above it. It is
the only container in the language that superimposes.

⚠️ **In a terminal nothing is superimposed**: the ncurses port draws the
background then the layers one below the other, each preceded by a "· above:"
marker. The content stays readable, and the degradation is visible.

Variable: empty string — it is a container.

#### revealer — A child that shows and hides itself

```xml
<revealer transition="slide-down" duration="300" reveal="true">
  <text><label>This text appears</label></text>
</revealer>
```

Attributes: `transition` (`none` | `crossfade` | `slide-left` | `slide-right` |
`slide-up` | `slide-down`), `duration` (milliseconds), `reveal` (`true` to start
visible). `<default>true</default>` does the same thing.

⚠️ **A single child**; a second one is refused with a message.
⚠️ **The transition is only animated on gtk3 and gtk4**: the other ports show or
hide, without animation. The attribute is accepted and ignored — said rather than
left unsaid.

Variable: **`true`** or **`false`**.

#### toolbar — Action bar

```xml
<toolbar spacing="6">
  <button><label>Open</label><action>…</action></button>
  <checkbox><label>Bold</label><variable>BOLD</variable></checkbox>
</toolbar>
```

A row that **declares itself** a toolbar: the theme gives it its background and
spacing. It holds whatever you want — buttons, checkboxes, fields.

Attributes: `orientation` (`horizontal` by default | `vertical`), `spacing`.
Variable: empty string — it is a container.

#### pulse — Indeterminate activity bar

```xml
<pulse text="Downloading…"><variable>ACTIVITY</variable></pulse>
```

A bar with NO value: it says "work is happening", not "42 %". For a percentage,
use `<progressbar>`. Variable: the fixed string `pulse`.

#### eventbox — An area that catches clicks

```xml
<eventbox>
  <text><label>Click here</label></text>
  <variable>AREA</variable>
  <action>echo click</action>
</eventbox>
```

An invisible container: it wraps its content to give it a clickable area.
**Order matters** — the content first, then `<variable>` and `<action>`.
Variable: empty string (the `<action>` carries the effect).

---

### 5.9 Tags by port

The same XML opens on all nine ports. For each tag, this table says two things:

- **Same values on all 9 ports**: the tag is in the behaviour bench
  (`tests/comportement/run_all.sh`), which opens each case on the nine ports and
  compares the variables returned with those of gtk3sermo. Run in full on
  2026-12-28: 103 cases, 9 ports, 0 differences. "—": the tag is not in that
  bench (`<terminal>` has its own bench, `tests/garde_terminal.sh`).
- **What changes by port**: the display or feature differences written in this
  manual (§4.2 and §5). "Nothing reported" means the manual describes none, not
  that the display is pixel-identical.

| Tag | Same values on all 9 ports | What changes by port |
|---|---|---|
| `<window>` | yes (103 cases) | `resizable`: gtk3, gtk4, qt6, fltk1; `decorated`, `icon-name`: gtk3, gtk4 |
| `<vbox>` | yes (103 cases) | nothing reported |
| `<hbox>` | yes (2 cases) | nothing reported |
| `<frame>` | yes (2 cases) | nothing reported |
| `<notebook>` | yes (4 cases) | nothing reported |
| `<expander>` | yes (3 cases) | nothing reported |
| `<grid>` | yes (2 cases) | nothing reported |
| `<table>` | yes (7 cases) | nothing reported |
| `<aspectframe>` | — | nothing reported |
| `<eventbox>` | yes (1 case) | nothing reported |
| `<paned>` | yes (1 case) | native handle (GtkPaned, QSplitter, Fl_Tile, elm_panes); sdl3: draggable handle; ncurses: with the arrow keys |
| `<stack>` | yes (1 case) | nothing reported |
| `<wizard>` | yes (1 case) | nothing reported |
| `<flowbox>` | yes (1 case) | reflow and selection: gtk3, gtk4 only; elsewhere N fixed columns, empty variable |
| `<overlay>` | yes (1 case) | ncurses: nothing overlaps, layers are shown one below the other |
| `<revealer>` | yes (1 case) | animated transition: gtk3, gtk4 only |
| `<entry>` | yes (47 cases) | nothing reported |
| `<password>` | yes (1 case) | nothing reported |
| `<searchentry>` | yes (2 cases) | nothing reported |
| `<edit>` | yes (8 cases) | nothing reported |
| `<spinbutton>` | yes (6 cases) | nothing reported |
| `<hscale>` `<vscale>` | yes (8 cases) | nothing reported |
| `<checkbox>` | yes (11 cases) | nothing reported |
| `<radiobutton>` | yes (4 cases) | nothing reported |
| `<switch>` | yes (4 cases) | nothing reported |
| `<togglebutton>` | yes (4 cases) | nothing reported |
| `<comboboxtext>` | yes (6 cases) | nothing reported |
| `<combobox>` | yes (3 cases) | nothing reported |
| `<comboboxentry>` | yes (3 cases) | free-text field: gtk3, gtk4, qt6; elsewhere a plain list |
| `<list>` | yes (9 cases) | nothing reported |
| `<tree>` | yes (5 cases) | nothing reported |
| `<calendar>` | yes (4 cases) | nothing reported |
| `<colorbutton>` | yes (3 cases) | nothing reported |
| `<fontbutton>` | yes (3 cases) | nothing reported |
| `<filechooser>` | yes (2 cases) | toolkit picker (gtk3, gtk4, qt6), system picker through the XDG portal (sdl3), `elm_fileselector` (efl1), in-terminal browser (ncurses) |
| `<chooser>` | yes (2 cases) | picker embedded in the window: gtk3, gtk4; elsewhere the `<filechooser>` button; `append:` (folder shortcut): gtk3, gtk4 |
| `<button>` | yes (4 cases) | nothing reported |
| `<linkbutton>` | yes (3 cases) | nothing reported |
| `<menubutton>` | yes (1 case) | nothing reported |
| `<menubar>` `<menuitem>` | yes (3 cases) | nothing reported |
| `<toolbar>` | yes (1 case) | nothing reported |
| `<text>` | yes (11 cases) | nothing reported |
| `<pixmap>` | — | nothing reported |
| `<image>` | — | nothing reported |
| `<progressbar>` | yes (3 cases) | nothing reported |
| `<pulse>` | yes (1 case) | nothing reported |
| `<levelbar>` | yes (8 cases) | nothing reported |
| `<spinner>` | — | nothing reported |
| `<statusbar>` | yes (3 cases) | nothing reported |
| `<infobar>` | yes (3 cases) | nothing reported |
| `<hseparator>` `<vseparator>` | — | nothing reported |
| `<drawingarea>` | yes (1 case) | `embed`: gtk3, qt6 under X11; `media`: gtk3; size from attributes (gtk3, gtk4, qt6, fltk1, efl1) or from `<width>`/`<height>` (sdl3, lvgl, ncurses, html) |
| `<terminal>` | — | interactive shell: gtk3, gtk4 (and qt6 built with QTermWidget, not the Debian package); elsewhere, the command output, read-only |
| `<timer>` | yes (101 cases) | nothing reported |

Attributes that do not apply everywhere:

| Attribute | Read by |
|---|---|
| `tooltip-text` | gtk3, gtk4 |
| `scrollable` | gtk3, gtk4 |
| `width-request`, `height-request` | every widget on gtk3 and gtk4; most on qt6 and fltk1; a few elsewhere (details in §4.2) |

Options specific to some ports: `--glade-xml` (gtk3, gtk4), Wayland
`layer-shell` anchoring (gtk3), `--render-png` (all but ncurses and html, §3.3).

## 6. Actions and signals

### 6.1 Available actions

| Action | Syntax | Description |
|--------|---------|-------------|
| `EXIT` | `EXIT:value` | Closes the window, exports EXIT=value |
| `CLOSEWINDOW` | `CLOSEWINDOW:WIDGET_NAME` | Closes the window holding the named widget. The prefix really is `closewindow`: an unknown prefix is not reported, it goes to the shell as an ordinary command. |
| `LAUNCH` | `LAUNCH:VAR_NAME` | Opens the window described in the environment variable `VAR_NAME` (see §9.2) |
| `REFRESH` | `REFRESH:WIDGET_NAME` | Re-runs a widget's `<input>` |
| `SAVE` | `SAVE:WIDGET_NAME` | Writes the widget's value to the file named by its `<output file>path</output>`: a field's text, a checkbox's state, the date, the colour…; every row of a `<list>`, a drop-down list, a `<tree>` or a `<table>` (as many columns as the `<label>` names); the path of a `<chooser>` or `<filechooser>`. On the nine ports since 3.3.0. Without `<output file>`, a warning; with `SERMO_NO_FILES`, refused. |
| `CLEAR` | `CLEAR:WIDGET_NAME` | Empties a widget's content (a field's text, the rows of a list or of a drop-down list) |
| `APPEND` | `APPEND:SOURCE,TARGET` | Copies the value of widget `SOURCE` into widget `TARGET`: replaces the text of an `<entry>`, inserts it into an `<edit>`, adds a row at the top of a `<list>` (and selects it) or at the end of a `<tree>` or `<table>` (split on "\|" like an `<item>`). On the nine ports since 3.3.0. Into a `<chooser>`: a folder shortcut, gtk3 and gtk4 only. An empty source copies nothing; any other target is refused with a warning. A name may carry digits (`append:SRC,T0`). |
| `INSERT` | `INSERT:SOURCE,TARGET` | Same effect as `APPEND` (the core calls the same function) |
| `REMOVESELECTED` | `REMOVESELECTED:WIDGET_NAME` | Removes the selected row or rows of a list or a tree; on a drop-down list, removes the chosen item and takes the previous one |
| `FILESELECT` | `FILESELECT:VAR_NAME` | Opens a file picker |
| `ENABLE` / `DISABLE` | `ENABLE:WIDGET_NAME` | Enables/disables a widget; `DISABLE` stops a `<timer>` |
| `SHOW` / `HIDE` | `SHOW:WIDGET_NAME` | Shows/hides a widget |
| `GRABFOCUS` | `GRABFOCUS:WIDGET_NAME` | Gives keyboard focus |
| `PRESENTWINDOW` | `PRESENTWINDOW:NAME` | Brings the window to the front |
| `ACTIVATE` | `ACTIVATE:WIDGET_NAME` | Activates the widget like a click: a button runs its actions (even greyed out; a bare `<button ok>` closes the dialog), a checkbox, radio button, toggle button or switch toggles and runs its own. On the nine ports since 3.3.0. On gtk3 and gtk4 only, `activate:` also stands for the Enter key in a field. |
| `COMMAND` | `COMMAND:command` | Runs the command, like an action without a prefix (§6.3) |
| `BREAK` | `BREAK:` | Stops the list: the following `<action>`s of the same signal do not run |
| `PULSE` | `PULSE:WIDGET_NAME` | Moves the motion of a `<progressbar>` one step ("activity" mode, no percentage) |
| `START` / `STOP` | `START:WIDGET_NAME` | Starts / stops the animation of a `<spinner>` |

The prefix can be written in upper or lower case (`exit:` is `EXIT:`). It can
also be given by the `function` attribute: `<action
function="refresh">NAME</action>` is `<action>refresh:NAME</action>`. A
widget's `<action>`s run in document order. After a `LAUNCH:`, the following
actions do not run: the new window takes over.

### 6.2 Available signals

By default, `<action>` reacts to the widget's main signal (a click for a button).
For other signals:

```xml
<entry>
  <action signal="activate">EXIT:ok</action>          <!-- Enter key -->
  <action signal="changed">REFRESH:PREVIEW</action>   <!-- On every keystroke -->
</entry>
```

Common signals: `activate`, `changed`, `clicked`, `toggled`, `value-changed`,
`cursor-changed`, `select-row`.

### 6.3 Running a shell command

```xml
<button>
  <label>Open the browser</label>
  <action>xdg-open https://example.com</action>
</button>
```

Any action not recognised as a keyword is run as a shell command through the
core's `safe_system()`.

A command **without** shell syntax is started directly, without a shell. A
command containing some (`|`, `;`, `$`, `>`…) goes through a shell:

- the default shell: `/bin/sh`; on Windows, the one named by `%ComSpec%`
  (usually `cmd.exe`);
- or the program named by the **`SERMO_SHELL`** variable, by its absolute path
  (for instance `SERMO_SHELL=/bin/bash`). Any other value (relative path,
  non-executable file) is refused, a message says so, and the default shell is
  used.

With `SERMO_NO_SHELL_FALLBACK` or `SERMO_ALLOWED_CMDS` set, a command that
contains shell syntax is **refused**: it goes through no shell, and a message
says so on standard error.

**On Windows**, the default shell is `cmd.exe`: commands are written in cmd syntax
(`echo %NOM%`, `&` to chain them). cmd's built-in commands (`echo`, `dir`,
`cd`…) also go through it. For commands written for `sh`, point `SERMO_SHELL` at a
Unix shell, for instance busybox-w32 copied as `sh.exe` (sermo does not ship it):

```bat
set SERMO_SHELL=%CD%\sh.exe
ncursessermo.exe --file=dialog.xml
```

In the values written to the output, a backslash is doubled
(`C:\\Users\\…`): the line can then be read back by a script safely. See also
[SECURITY.en.md](SECURITY.en.md), "Outside Linux".

### 6.4 Conditional actions

```xml
<button>
  <label>Action depending on state</label>
  <action condition="command_is_true(echo $BOX)">REFRESH:WIDGET_A</action>
  <action condition="active_is_false(OPTION)">REFRESH:WIDGET_B</action>
</button>
```

Here, `WIDGET_A` is only refreshed if `BOX` holds a non-zero number (or
`true`, `yes`), and `WIDGET_B` only if the `OPTION` checkbox is not ticked.

The `condition` attribute decides whether the action runs. Five forms, each with
its `_false` opposite:

| Condition | True when |
|-----------|-----------|
| `command_is_true(command)` | the **first line printed** by the command is `true`, `yes` or a non-zero number. It is not the exit status: a command that prints nothing gives "false". |
| `command_is_false(command)` | that first line is `false`, `no` or `0` |
| `file_is_true(path)` / `file_is_false(path)` | same rule, on the first line of the file |
| `active_is_true(NAME)` / `active_is_false(NAME)` | widget `NAME` is ticked, pressed or expanded (checkbox, toggle button, switch, `<expander>`) |
| `sensitive_is_true(NAME)` / `sensitive_is_false(NAME)` | widget `NAME` is enabled (not greyed out) |
| `visible_is_true(NAME)` / `visible_is_false(NAME)` | widget `NAME` is visible |

A condition longer than 4095 bytes is refused, with a message: the action
does not run. An unknown condition still lets the action run. It is reported on standard
error only if it has parentheses; without parentheses, it is ignored with no
message (only `active_is_true` and `active_is_false` are accepted bare, for a
`<timer>`). An unknown `NAME` makes the condition false.
On a port that cannot tell a widget's state, `active_is_true` and
`active_is_false` are both false, and `sensitive_is_…` / `visible_is_…` see it
as enabled and visible.

On a checkbox, a radio button, a toggle button, a switch (`<switch>`), an
`<expander>` or a check menu item, an action can also start with `if true ` or
`if false `: it only runs if the widget has just been ticked, or expanded (or
the opposite). With a `condition` attribute, both must be true.

---

## 7. Variables and input/output

### 7.1 Naming a widget

```xml
<entry><variable>MY_VALUE</variable></entry>
```

On closing, sermo emits on stdout: `MY_VALUE="text entered"`.

The dialog's commands also get every variable in their environment
(`$MY_VALUE`). Two exceptions, each reported by a warning: a variable named
`SERMO_*`, `HAPLO_*`, `LD_*`, `PATH`, `IFS`, `ENV`, `BASH_ENV`, `SHELLOPTS` or
`PS4` is not set there (it is still printed at the end), and a value over
8 KiB is not passed on.

### 7.2 Feeding a widget from a command

```xml
<text>
  <variable>DATE_TIME</variable>
  <input>date "+%H:%M:%S"</input>
</text>
```

The command is re-run on every `REFRESH:DATE_TIME`.

### 7.3 Feeding from a file

```xml
<edit><input file>/etc/hostname</input></edit>
```

What an `<input>` reads — command or file — stops at **16 MiB**, with a warning
on standard error. The `SERMO_INPUT_MAX` environment variable changes this
limit, in bytes; `0` removes it. The progress bar is not capped. See
[SECURITY.en.md](SECURITY.en.md#size-of-what-an-input-reads).

`SERMO_NO_FILES=1` forbids every file named by the XML: `<input file>`,
`save:` to an `<output file>`, the `file_is_true()` condition. Images are not
concerned.

#### Reading a PLC: `<input modbus>`, `<input opcua>`

```xml
<levelbar range-min="0" range-max="100">
  <variable>TEMP</variable>
  <input modbus>tcp://plc:502?esclave=1&registre=1&diviseur=10</input>
</levelbar>
<text>
  <variable>PIECES</variable>
  <input opcua>opc.tcp://server:4840?noeud=ns=1;s=pieces</input>
</text>
```

An **all-in-one address** says what to read; the widget gets the value, as
from a command. **Read-only**: nothing is ever written to the device. These
tags need their package: `sermo-source-modbus` or `sermo-source-opcua`
(helpers in `/usr/libexec/sermo`). Parameter names are French.

| Modbus (`tcp://host[:port]`, port 502 by default, or `rtu:///dev/ttyUSB0`) | |
|---|---|
| `registre` (register) | required, numbered from 1 (1 to 65536; the read must not go past register 65536) |
| `type` | `maintien` (holding, default), `entree` (input), `bobine` (coil), `discret` (discrete) |
| `esclave` (slave), `nombre` (count) | defaults 1 and 1 (one value per line); `esclave` from 0 to 255 (1 to 247 in RTU), `nombre` from 1 to 125 |
| `format`, `ordre` (word order) | `entier` (default), `signe`, `entier32`, `signe32`, `flottant`; `abcd` (default), `cdab`, `badc`, `dcba` (neither for `bobine` and `discret`) |
| `diviseur` (divisor), `delai` (timeout) | defaults 1 (a positive number, decimal point) and 1500 ms (from 10 to 60,000) |
| `cache`, `perime` | shared cache freshness, default 900 ms, from 0 to 60,000 (`0`: direct read, nothing kept); age beyond which a value is no longer shown, default 10,000 ms, from 0 to 600,000 (a `perime` smaller than `cache` counts as `cache`) |
| `vitesse`, `parite`, `bits`, `arret` | RTU only: defaults 19200 (from 50 to 4,000,000), `E` (`N`, `E` or `O`), 8 (7 or 8), 1 (1 or 2) |

| OPC UA (`opc.tcp://host:port`) | |
|---|---|
| `noeud` (node) | required: `ns=1;s=name`, `ns=0;i=2258`… |
| `delai` (timeout), `cache`, `perime` | defaults 1500, 900 and 10,000 ms; same bounds as Modbus |
| `mode` | `none` (default), `sign`, `chiffre` (sign and encrypt) |
| `certificat`, `cle`, `confiance`, `uri` | with `sign`/`chiffre` only (refused with `none`): this machine's files, trusted server certificate(s) (repeatable, 16 at most), ApplicationUri (default `urn:sermo:opcua-lire`). `certificat`, `cle` and at least one `confiance` are **required** with `sign` and `chiffre` |

An unknown parameter is refused (a typo does not pass for the default). An
address is 4096 bytes at most, with 32 parameters at most; an empty or too long
address, or one containing a control character, is refused when the dialog is
read. A literal `&` or `%` in a value is written `%26` or `%25`. After a failure, the
same device is not asked again for 5 s: an unreachable PLC does not freeze
the window on every refresh. An answer is kept 900 ms (`cache=`) and reads
to the same device go one at a time: a gauge and its text on the same
address make only ONE connection per round. Different addresses make one
each: for many values, prefer one `<input modbus>` with `nombre=` in a
`<tree>`.

**The window never freezes.** A value kept for less than 10 s (`perime=`) is
shown at once and reread in the background: the next round shows the new one.
Beyond that, the field is emptied rather than showing an old value as if it
were current. Only the **very first** read of an address waits for the device
(at most `delai=`), so that a dialog without a timer gets its value. If a slow
device is read at many addresses, a full round can exceed `perime=` and the
values empty out: group them (`nombre=`) or raise `perime=`. With
`SERMO_ALLOWED_CMDS`, name the helper (`/usr/libexec/sermo/sermo-source-modbus`);
`SERMO_SOURCE_DIR` changes its folder.

#### Reading home automation: `<input mqtt>`

```xml
<text>
  <variable>SALON</variable>
  <input mqtt>mqtt://broker:1883?sujet=maison/salon/temperature</input>
</text>
```

The widget shows the message of an MQTT topic: the **retained** message if
there is one (it arrives at once), otherwise the next one published, waited
for at most `delai=`. Same mechanics as Modbus and OPC UA (cache, `perime=`,
5 s pause after a failure, window never frozen). **Read-only**: the helper
subscribes and reads, it never publishes. Package: `sermo-source-mqtt`.

| MQTT (`mqtt://host[:port]`, port 1883; encrypted: `mqtts://host[:port]`, port 8883) | |
|---|---|
| `sujet` | required: one precise topic; the `+` and `#` wildcards are refused (a widget shows ONE value) |
| `delai`, `cache`, `perime` | defaults 1500, 900 and 10,000 ms; same bounds as Modbus |
| `identifiants` | **absolute** path of a file holding `user:password` on its first line. On `mqtt://` (unencrypted), refused without `clair=oui` |
| `clair` | `mqtt://` only, the only value accepted: `oui` (yes). Allows `identifiants=` without encryption (see below) |
| `confiance` | `mqtts://`: **required**, certificate (PEM) of the authority that signed the server; the server name is checked against its certificate |
| `certificat`, `cle` | `mqtts://`, together: certificate and key of this machine, for a server that requires one; key in `chmod 600` |

A message larger than 64 KiB (65,536 bytes) is refused, and the reason is
given; so is an empty message.

**The password is never in the address**: the address is a program argument,
which any user of the machine can read (`ps`). It lives in the `identifiants`
file, which is **refused** if it is not yours or if anyone else can read it:
`chmod 600 file`. With `mqtts://` there is **no "accept everything" mode**: without
`confiance=` the read is refused, and a server whose certificate is not signed by
that authority, or bears another name, is refused.

**No cleartext password without saying so.** On `mqtt://`, nothing is
encrypted: the password would cross the network in clear. `identifiants=` is
therefore **refused before any connection**, and a message suggests `mqtts://`.
On a trusted local network, the dialog author can accept it themselves by
adding `clair=oui` to the address:

```xml
<input mqtt>mqtt://broker?sujet=maison/salon/temperature&identifiants=/path/to/mqtt-id&clair=oui</input>
```

`clair=` only accepts `oui`, and is only accepted with `mqtt://` (with
`mqtts://` it is refused: the connection is already encrypted). The rule holds
for reading (`<input mqtt>`) and for writing (`<action mqtt>`).

#### Controlling home automation: `<action mqtt>`

```xml
<button><label>Living room on</label>
  <action mqtt>mqtt://broker?sujet=maison/salon/lampe&valeur=on</action>
</button>
<hscale range-min="15" range-max="25"><variable>CONSIGNE</variable></hscale>
<button><label>Set</label>
  <action mqtt>mqtt://broker?sujet=maison/salon/consigne&valeur=$CONSIGNE</action>
</button>
```

A click publishes **one** value on **one** topic. It is one of sermo's three
writes to a device, with `<action mavlink>` and `<action media>`, and it is
framed:

- **only a click**: `<action mqtt>` is accepted only in a `<button>` or a
  `<menuitem>`. In a `<timer>`, a field, a checkbox… (which can play their
  actions without a click), the dialog is **refused when read**;
- **closed allow-list**, in a file written on purpose:
  `~/.config/sermo/cibles-mqtt` (yours, `chmod 600`) and
  `/etc/sermo/cibles-mqtt` (root's, `chmod 644`). Without a list nothing is
  sent. A badly protected file is refused as a whole;
- **bounded values** per topic: a list (`on|off`) or a range (`18..24`); a
  value outside is refused, and the reason is given;
- **separate package**: `sermo-cible-mqtt`. Without it, sermo reads home
  automation but never publishes.

One line of the list: `<server> <topic> <values>` (`#` comments).

```
mqtt://broker maison/salon/lampe     on|off
mqtt://broker maison/salon/consigne  18..24
```

| `<action mqtt>` key | |
|---|---|
| `sujet` | required, one precise topic (`+` and `#` wildcards refused) |
| `valeur` | required: the value to publish, or `$NAME` |
| `delai` | total time limit (connection and server acknowledgement), default 1500 ms, from 10 to 60,000 |
| `identifiants`, `clair`, `confiance`, `certificat`, `cle` | as for `<input mqtt>` |

`valeur=$NAME` takes the dialog variable `NAME` (a slider, a list), checked like
a hard-written value. Published with QoS 1, **not retained** (the broker does
not keep it for future subscribers), never repeated.

**Limit, said plainly**: a dialog author can still run a command of their own
(for instance `mosquitto_pub`) in an action. This frame guarantees that **sermo
itself** never writes without a click nor outside your list; it does not protect
against a malicious dialog. The name `sermo-cible-` written by hand in an
`<input>` or an `<action>` is refused.

#### Reading a drone: `<input mavlink>`

```xml
<levelbar range-min="0" range-max="100">
  <variable>BATT</variable>
  <input mavlink>udp://:14550?champ=batterie</input>
</levelbar>
<text><variable>HAUT</variable><input mavlink>udp://:14550?champ=hauteur</input></text>
```

The widget shows a telemetry value from a drone's **autopilot** (MAVLink
protocol). **Read-only**: nothing is sent on the link — no command, no
heartbeat, no stream request. Package: `sermo-source-mavlink`.

| Link | |
|---|---|
| `udp://[host]:port` | UDP listen (default `127.0.0.1`: a local relay such as MAVProxy sends there; `udp://0.0.0.0:14550` for the whole network) |
| `tcp://host:port` | TCP connection (SITL simulator: `5760`) |
| `serie:///dev/ttyUSB0` | USB radio; `vitesse=` (default 57600; accepted: 9600, 19200, 38400, 57600, 115200, 230400, 460800, 921600; refused outside `serie://`) |

| Key | |
|---|---|
| `champ` | required: `tension` (V), `courant` (A), `batterie` (%), `latitude`, `longitude`, `altitude` (m, sea level), `hauteur` (m, above home), `cap` (°), `vitesse` (m/s), `montee` (m/s), `satellites`, `fix`, `arme` (1/0), `mode` |
| `systeme` | the system to read (1 to 255); without it, the first autopilot heard |
| `delai`, `cache`, `perime` | as for Modbus (defaults 1500, 900 and 10,000 ms) |

Only the autopilot is listened to: a ground station, a camera or a gimbal
talking on the same link are ignored. A value the autopilot reports as "not
measured" is refused, and the reason is given. **Limit**: since sermo sends
nothing, it does not request streams; on a bare radio, without a ground station
or relay, only the heartbeat (`arme`, `mode`) arrives. The fix is on the drone:
on ArduPilot 4.7, the parameters `MAV1_EXT_STAT`, `MAV1_POSITION` and
`MAV1_EXTRA2` (for example at 2, twice a second) make it broadcast battery,
position and speed on the first link; before 4.7 they were called `SR0_…`, and
the old names are silently ignored. Full example and a fake drone (no
hardware): `examples/mavlink/`.

#### Commanding a drone: `<action mavlink>`

> **Before flying anything.** Piloting (`pilote=…`) is **experimental**: it
> has been tested against a simulated ArduPilot Copter (SITL) and against the
> benches' fake drone, **never on a real drone**. Always start in simulation, then in open ground, with nobody
> underneath and a radio transmitter ready to take back control. **The remote
> pilot alone remains responsible for the flight** and for following the rules
> (category, zone, height, line of sight): in the European Union, Regulation
> (EU) 2019/947 (categories, training, registration). sermo **is not a
> certified ground station**, its piloting is **not meant for flights beyond
> visual line of sight**, and it comes with **no warranty** (GPL, sections 11
> and 12).

```xml
<button><label>Return to launch</label>
  <action mavlink>tcp://127.0.0.1:5760?ordre=rtl</action>
</button>
<hscale range-min="1" range-max="15"><variable>VITESSE</variable></hscale>
<button><label>Set the mission speed</label>
  <action mavlink>tcp://127.0.0.1:5760?parametre=WP_SPD&valeur=$VITESSE</action>
</button>
```

A click sets **one** autopilot parameter, gives it **one** safety order (`rtl`
brings the drone back to its launch point, `land` sets it down in place), sends
it **one** mission (sent, **never started**), or, since 3.2.0, **pilots** it:
arm, take off, change mode, go to a point, disarm — only if a `pilotage` line of
the allow-list permits it, with two presses per order (see **Piloting**,
below). Same framework as `<action mqtt>`:

- **only a click**: inside a `<button>` or a `<menuitem>`, refused anywhere else
  when the dialog is read;
- **closed allow-list**: `~/.config/sermo/cibles-mavlink` (yours, `chmod 600`)
  and `/etc/sermo/cibles-mavlink` (root's, `chmod 644`);
- **separate package**: `sermo-cible-mavlink`.

One line of the list: `parametre NAME min..max`, `ordre rtl`, `ordre land`,
`ordre terminaison`, `mission rayon R hauteur H`, or a `pilotage` line (see
below; `#` comments).

```
parametre WP_SPD 1..15
ordre rtl
ordre land
```

| Key | |
|---|---|
| `parametre` + `valeur` | an exact name (`A-Z`, `0-9`, `_`, 16 characters at most) and a number (decimal point), or `$NAME` (dialog variable) |
| `ordre` | `rtl` (return to launch), `land` (land in place), `terminaison` (cut the motors) |
| `mission` | absolute path of a mission file (waypoints, see below) |
| `pilote` (+ `mode`) | `armer`, `desarmer`, `decoller`, `mode` with `mode=guided`, `loiter`, `poshold`, `brake`, `rtl`, `smart_rtl`, `land`, or `aller` with `lat=`, `lon=`, `hauteur=` (see below) |
| `systeme`, `vitesse` | as for `<input mavlink>` |
| `delai` | total time limit in ms (default 5000, 20,000 for a mission; from 2000 to 60,000) |

An address gives **exactly one** of the keys `parametre`, `ordre` or
`mission`; `valeur` only goes with `parametre`.

The safeguards, in the order they apply:

- **families never set**, neither in the address nor in the list: `ARMING_*`,
  `FLTMODE*`, `SERVOn_FUNCTION`, `BRD_SAFETY*`, `FENCE_*` (arming, modes, motor
  outputs, safety switch, fence). A list containing one is refused as a whole;
- **allow-list**: the permission must be there (for a parameter, with the value
  inside its range); for a mission, the height of each point is checked here,
  before any network;
- **cutting the motors needs confirming**: the first press sends nothing, does
  not even open the link, and says so; a second press **within 5 s**, towards
  the same drone (same link, same `systeme=`), sends the order. The drone
  falls. A second press less than half a second after the first (button
  bounce, double click) confirms nothing: press again. The confirmation needs `$XDG_RUNTIME_DIR` (absolute path, a directory
  only you can use): without it, nothing is sent;
- **a single sender**: sermo waits for the autopilot's heartbeat, sends it a
  **read request** (ArduPilot only relays messages from other links to a link
  that has already talked to it), then listens for a little over a second; if
  another ground station is already talking to the drone, nothing is set or
  ordered;
- **settings on the ground only**: a parameter is set, and a mission sent, only
  if the drone is disarmed, according to its heartbeat read just before
  sending; the parameter must exist on the autopilot, and an integer refuses a
  decimal value;
- **proof from the drone**: a setting succeeds only if the drone sends back the
  same value; an order, only if it answers "accepted". One attempt, never
  repeated.

sermo never sends a heartbeat: ArduPilot watches its ground station's heartbeat
to trigger a failsafe, and a heartbeat that stops when the command ends could
trigger it in flight.

**Sending a mission** (waypoints, drone on the ground):

```xml
<button><label>Send the inspection flight</label>
  <action mavlink>tcp://127.0.0.1:5760?mission=/srv/flights/roof.waypoints</action>
</button>
```

The file is the one Mission Planner or QGroundControl save ("QGC WPL 110"),
absolute path, yours, that nobody else can modify. Only **waypoints** are
accepted: height above home, wait at the point from 0 to 60 s. A takeoff, a
landing, a jump, a speed change or a camera order refuses the whole file, and
the reason is given. 100 points at most. The file is 256 KiB at most, and a
symbolic link is refused. The allow-list bounds the mission:

```
mission rayon 500 hauteur 120
```

Each point must be within 500 m of the **drone's current position**, and
between 0 and 120 m high. In the list, `rayon` goes from 1 to 10,000 m and
`hauteur` from 1 to 120 m; with two `mission` lines, the stricter one counts. After sending, sermo
**reads the whole mission back from the drone** and compares it point by point:
success is reported only if it is identical. The mission is **not started**:
starting it is piloting. Without the drone's position (on ArduPilot 4.7:
`MAV1_POSITION`), nothing is sent. `delai` defaults to 20,000 ms for a mission.

**Piloting** (arm, take off, change mode, disarm):

```xml
<button><label>Arm (2 presses)</label>
  <action mavlink>tcp://127.0.0.1:5760?pilote=armer</action>
</button>
<button><label>Take off (2 presses)</label>
  <action mavlink>tcp://127.0.0.1:5760?pilote=decoller</action>
</button>
<button><label>Hold position (2 presses)</label>
  <action mavlink>tcp://127.0.0.1:5760?pilote=mode&mode=loiter</action>
</button>
```

Before any test: read again the warning at the top of "Commanding a drone".

ArduPilot Copter only. Allow-list line, separate from the others (without it,
no piloting order is sent):

```
pilotage lat 45.1234 lon 5.7654 rayon 300 hauteur 60 decollage 20 modes 4,5,6,9
```

- **sermo's fence**: the reference point, a radius (m) and a height (120 m at
  most); the **takeoff height** is fixed there, never typed in;
- **modes**: GUIDED (4), LOITER (5), POSHOLD (16), BRAKE (17), RTL (6),
  SMART_RTL (21), LAND (9) — those of the line; STABILIZE, ACRO, ALT_HOLD and
  AUTO are **never** pilotable. LOITER, POSHOLD, BRAKE in flight only.

Each order is **confirmed by two presses** within 5 s: the first writes what
would be sent; a second press less than half a second after the first does
not count (bounce, double click). Then, before sending:

- **the vehicle**: a multirotor or a helicopter running ArduPilot (the type
  its heartbeat announces); a plane or a rover is refused, its mode numbers do
  not mean the same thing;
- **one vehicle, one sender**: if two autopilots beat on the link, say which
  one with `systeme=N`, otherwise nothing is sent; over UDP, the order goes to
  the address the autopilot's heartbeat came from, and if the same system
  speaks from two addresses, nothing is sent;

- **delay**: 2.5 s at most between the second press and sending (3.5 s to
  disarm), and the drone's state read less than 0.5 s before; a link that is
  too slow means refusal, and the click is lost;
- the **autopilot's fence** active (`FENCE_ENABLE`, an action, circle and
  height), not wider nor higher than sermo's — otherwise only RTL, SMART_RTL
  and LAND pass;
- the drone must be **inside sermo's fence** — otherwise only RTL, SMART_RTL
  and LAND pass;
- **arm**: disarmed, on the ground, in GUIDED (never forced); **take off**:
  armed, on the ground, in GUIDED; **disarm**: seen landed for 2 s (height
  < 1 m, vertical speed < 0.3 m/s);
- refused if another ground station is talking, if the drone **signs** its
  messages, or if it is not an ArduPilot.

The landed state and the position are **requested** from the drone just before
sending (plain reads). Tried against a simulated ArduPilot Copter 4.7.2: full
flight (GUIDED, arm, take off to 10 m, go to a point, LOITER, LAND), refusal while
climbing, outside the fence, fence off, slow radio. **Not tried on a real
drone.**

**Going to a point**:

```xml
<button><label>Go to the point (2 presses)</label>
  <action mavlink>tcp://127.0.0.1:5760?pilote=aller&lat=$LAT&lon=$LON&hauteur=$H</action>
</button>
```

`lat`, `lon` (degrees) and `hauteur` (m **above the home point**): a number,
or a dialog variable. The first press writes the point, the height and its
distance to the reference; changing the point between the two presses starts
over. Refused if the point is outside sermo's fence or the height is not
between 1 m and the list's; if the drone is not armed, flying and **already in
GUIDED** (this order never changes mode: outside GUIDED, ArduPilot would
ignore it). The order is sent with height relative to home, position only (no
speed or heading imposed). There is no acknowledgement for this order: success
is reported only if the **target read back from the drone** is the same.

Each call writes its conclusion, one line, to standard error and to
`$XDG_RUNTIME_DIR/sermo-cible-mavlink/message` (if `XDG_RUNTIME_DIR` is an
absolute path; otherwise, to standard error only). A dialog shows it with
`<input file>` and a `refresh:` after the action (see
`examples/mavlink/drone-commande.sh`).

**Tried against a real simulated autopilot** (ArduPilot Copter 4.7.2 in SITL):
setting read back, refusal in flight, return to launch, landing, confirmed
motor cut. **Not tried on a real drone.** Parameter names change between
ArduPilot versions (`WPNAV_SPEED` became `WP_SPD`): a name the drone does not
know is refused, and the reason is given.

#### Playing a sound or a video: `<input media>` / `<action media>`

A button starts a player (mpv), other buttons command it, and an `<input>` reads
its state. Two helper programs, each in its own package: `sermo-cible-media` (the
commands) and `sermo-source-media` (the state). Packages: `sermo-cible-media`,
`sermo-source-media`, and `mpv` (with `bubblewrap` for network streams).

```xml
<button><label>Play</label>
  <action media>media://lounge?commande=lire&amp;source=file:///srv/sounds/notice.ogg</action></button>
<button><label>Pause</label><action media>media://lounge?commande=pause</action></button>
<hscale range-min="0" range-max="100"><variable>VOLUME</variable></hscale>
<button><label>Volume</label><action media>media://lounge?commande=volume&amp;valeur=$VOLUME</action></button>
<text><variable>STATE</variable><input media>media://lounge?donnee=etat</input></text>
<timer interval="1" visible="false"><action>refresh:STATE</action></timer>
```

- **Player name** (`lounge`): letters, digits, `_` and `-`, 32 at most. One mpv per
  name, **4 players at most** at a time. Running `lire` again on a name replaces
  what it plays.
- **Commands** (closed list; the keywords are French): `lire&source=…` (play),
  `pause`, `reprendre` (resume), `arreter` (stop), `aller&valeur=SECONDS` (seek,
  0 to 86400), `volume&valeur=0..100`, `muet` (mute), `son` (unmute).
  `valeur=$NAME` takes the dialog variable `NAME` (a slider, a field).
- **Data** from `<input media>`: `donnee=etat` (default) is always `stopped`,
  `playing`, `paused` or `error`; `position` and `duree` (duration) in seconds
  (`12.3`), empty when nothing plays.
- **Sources**: `file:///path` (a readable regular file), `http://`, `https://`,
  `rtsp://`, `rtsps://`, 2048 bytes at most. **Refused**: any other scheme (except `v4l2://` for a camera, below) (mpv
  would accept `edl://`, `av://lavfi:…`: sermo does not), an address carrying
  credentials (`u:pass@host`).
- **Playlist**: it is not refused, but mpv does not follow its unsafe entries
  (it is started with `--load-unsafe-playlists=no` and
  `--access-references=no`).
- **Camera**: `source=v4l2:///dev/video0`, optionally with `taille=` (size:
  `320x240`, `640x480` by default, `1280x720`, `1920x1080`) and `format=` (`mjpeg`
  by default, `yuyv422`). The node must be a real camera (not a metadata node).
  mpv's window is titled "sermo — CAMÉRA ACTIVE — <name>". If `bwrap` is
  installed, only the camera is visible inside the sandbox, with no network. `lire` answers only once the first
  frame arrives. A camera **busy** with another program is refused after one
  retry, nothing is forced; mpv does not tell "busy" from "unavailable", so the
  message says both.
- **Inside the window**: `dans=$AREA` (the variable of a `<drawingarea embed="true">`) shows the
  picture in that area instead of a separate window. With gtk3 and qt6 under X11.
  **Under Wayland, with gtk3**, add `media="NAME"` (the player's name): the
  variable then holds `zone`, and the picture is rendered by `sermo-media-images`
  (libmpv, inside the cage, **without any access to the screen**), then painted
  by the area. Elsewhere (other ports under Wayland, area not shown yet) the
  variable is empty: the video opens in its own window, and the message says so.
  An embedded camera shows "CAMÉRA ACTIVE — <name>" written in the picture.
  A `dans=` that is not of the form `$NAME`, or a variable whose value is not a
  number (from 1 to 2³²−1), is refused: code 1, mpv is not started.
  ```xml
  <drawingarea width-request="320" height-request="240" embed="true" media="film"><variable>AREA</variable></drawingarea>
  <button><label>Play</label>
    <action media>media://film?commande=lire&amp;source=file:///path/film.mp4&amp;dans=$AREA</action>
  </button>
  ```
- **HTTP(S) stream with a password**: `identifiants=/path` of a file you own, in
  mode **exactly** `600` (`chmod 600`), holding one line `user:password`. It reaches mpv through a private
  header file, deleted once read, **never as an argument**.
- **RTSP(S) stream with a password**: the same `identifiants=` file. mpv starts
  without a source; the address `rtsp://user:password@…` exists only in memory and
  reaches mpv through its private socket, **never as an argument** nor in a file.
  `transport=tcp` or `transport=udp` (RTSP only) picks the transport, when the
  camera refuses the one mpv tries first.
- **Photo and video from a camera** (ANOTHER gesture than the preview; the dialog
  puts a confirmation showing the path and the duration before it, like the
  `camera-capture` example): `commande=photo&fichier=/path/photo.jpg` (`.jpg` or
  `.png`), `commande=enregistrer&fichier=/path/video.mkv&duree=30` (1 to 600 s,
  camera in `format=mjpeg`), `commande=couper` to stop earlier. For a running
  camera only. The file never overwrites anything, it is created in mode `600`,
  in a folder you own that neither the group nor others can write.
  "ENREGISTREMENT" shows in the title and in the picture.
- **Sandbox**: a network stream plays **only** inside `bwrap` (refused without it);
  a local file or a camera plays inside it when `bwrap` is installed, with no
  network. Without `bwrap`, a local file or a camera plays **without a sandbox**,
  and only a message says so ("bwrap absent, mpv tourne sans bac à sable").
  Inside the cage, sound goes through pulse (`--ao=pulse,null`): under PipeWire,
  `pipewire-pulse` is needed, otherwise playback has no sound.
- **`XDG_RUNTIME_DIR`** must be set, as an absolute path: each player has its
  private folder there (`sermo-media/NAME/`). Without it, no player starts (a
  message says so), and `<input media>` answers `stopped`.
- **A gesture**: `<action media>` is only allowed on a button or a menu item (no
  autoplay, no timer starting a sound).
- **No end event**: a `<timer>` re-reading `etat` sees `playing` turn into
  `stopped`.
- When the window closes (even if sermo is killed), the player stops. A video is
  shown in mpv's own window, except with `dans=` (gtk3 and qt6 under X11; gtk3 under Wayland with `media=`).

Full example: `examples/lecteur-media/`.

### 7.4 Including a file of functions

```bash
sermo --include=/path/functions.sh --program=DIALOG
```

Lets you use shell functions defined in `functions.sh` inside the `<input>` and
`<action>` attributes. A relative path starts from the directory the program was
launched in. The file is read **before every command**: put only functions in
it, not the script itself (see §9.1).

### 7.5 An interface drawn with Glade (gtk3, gtk4)

```bash
gtk3sermo --glade-xml=interface.ui --program=main_window
```

`--glade-xml` replaces sermo's XML with a GtkBuilder interface file, the format
Glade saves. Only gtk3sermo and gtk4sermo load it, each in its own GTK version's
format; the other ports refuse the option.

- The window shown is the object whose identifier `--program` gives
  (`MAIN_WINDOW` by default).
- Every widget with an identifier becomes a variable of that name, exported on
  output like the others.
- A signal handler is not a C function but a **sermo action**:
  `<signal name="clicked" handler="exit:OK"/>`, or a shell command, subject to
  the same rules as `<action>` (`SERMO_ALLOWED_CMDS`, `--include`…).
- On `realize`, the handler's output **fills** the widget, like `<input>`.

A complete example, in GTK 3 and GTK 4: `examples/glade/`.

---

## 8. Practical examples

### 8.1 Confirmation box

> ⚠️ **`eval` and entered values.** The examples below pass the program's output
> to `eval`. That is gtkdialog's historical usage — but a field's value is
> **typed by whoever uses the dialog**, not necessarily by whoever wrote the
> script.
>
> sermo escapes the four characters the shell expands inside double quotes
> (`\`, `"`, `$` and the backtick): `eval` no longer runs them, and
> `tests/garde_echappement_sortie.sh` checks this on every push.
>
> If the dialog may be used by someone other than you, prefer
> `--do`: the values arrive through the environment and are never read back as
> code.

```bash
#!/bin/bash
FILE="$1"        # the file to delete, given as the script's argument
[ -f "$FILE" ] || { echo "usage: $0 FILE" >&2; exit 1; }

CONFIRM='
<window title="Confirm" resizable="false">
  <vbox>
    <text><label>Do you want to delete this file?</label></text>
    <hbox>
      <button><label>Yes</label><action>EXIT:yes</action></button>
      <button><label>No</label><action>EXIT:no</action></button>
    </hbox>
  </vbox>
</window>'

eval "$(echo "$CONFIRM" | sermo --stdin)"
[ "$EXIT" = "yes" ] && rm "$FILE" && echo "Deleted."
```

### 8.2 A complete form with validation

```bash
#!/bin/bash
export FORM='
<window title="New profile" default-width="350">
  <vbox>
    <frame label="Details">
      <vbox>
        <hbox>
          <text><label>First name:</label></text>
          <entry><variable>FIRSTNAME</variable></entry>
        </hbox>
        <hbox>
          <text><label>Age:</label></text>
          <spinbutton range-min="1" range-max="120">
            <variable>AGE</variable><default>25</default>
          </spinbutton>
        </hbox>
        <hbox>
          <text><label>Country:</label></text>
          <comboboxtext>
            <variable>COUNTRY</variable>
            <item>France</item><item>Belgium</item><item>Switzerland</item>
          </comboboxtext>
        </hbox>
      </vbox>
    </frame>
    <hbox><button ok></button><button cancel></button></hbox>
  </vbox>
</window>'

sermo --program=FORM --do='
    [ "$EXIT" = "OK" ] && echo "Profile: $FIRSTNAME, $AGE years old, $COUNTRY"'
```

### 8.3 A live process monitor

```bash
#!/bin/bash
export MONITOR='
<window title="Running processes" default-width="600" default-height="400">
  <vbox>
    <tree column-header-active="true">
      <variable>PROC</variable>
      <label>PID|User|CPU%|Command</label>
      <input>ps aux --no-headers | awk '"'"'{print $2"|"$1"|"$3"|"$11}'"'"' | head -20</input>
    </tree>
    <hbox>
      <button><label>Refresh</label><action>REFRESH:PROC</action></button>
      <button><label>Close</label><action>EXIT:ok</action></button>
    </hbox>
  </vbox>
</window>'

sermo --program=MONITOR
```

### 8.4 Reading a PLC (Modbus, OPC UA)

Two complete examples, **read-only**, show live shop-floor values (gauge +
value, refreshed by a `<timer>`):

- `examples/modbus/modbus-lecture.sh`: a Modbus/TCP PLC's registers, read by
  `mbpoll` (package `mbpoll`). Settings: `MODBUS_HOTE`, `MODBUS_PORT`,
  `MODBUS_ESCLAVE`; registers are described in the `REGISTRES` table.
- `examples/opcua/opcua-lecture.sh`: an OPC UA server's variables, read by
  `opcua-lire`, a small C client in the same folder (`make`, package
  `libopen62541-1.4-dev`). Setting: `OPCUA_ADRESSE`; variables are described
  in the `VARIABLES` table. For a server that requires certificates:
  `OPCUA_MODE=sign` or `chiffre`, `OPCUA_CERTIFICAT` and `OPCUA_CLE` (this
  machine's), `OPCUA_CONFIANCE` (the server's certificate; no other is
  accepted). `certificats-essai.sh` makes test ones.

These two examples go through a script; the `<input modbus>` and
`<input opcua>` tags (section 7.3) do the same reading directly in the XML.
Without hardware, `faux-automate.py` (package `python3-pymodbus`) and
`faux-serveur-opcua` simulate the device on the machine itself. Neither
example writes to the device. Reading runs in the background: an unreachable
device shows "pas de réponse" (no answer) without freezing the window.

### 8.5 Ready-to-use examples

Version 3.1.0 adds fifteen complete examples, one folder each, with its
`README.md` (French only). The `sermo-doc` package installs them under
`/usr/share/doc/sermo-doc/examples/<folder>/`; in the sources, they are under
`examples/<folder>/`.

| Folder | What it does |
|--------|--------------|
| `approbation` | a *Refuse* / *Allow* window before a risky action by an AI agent or a program; only a click on *Allow* counts as consent |
| `bluetooth-scan` | the Bluetooth devices in range and those the machine knows, read-only |
| `bus-can` | listen to a CAN bus; send a frame only after the approval window |
| `camera-apercu` | watch a webcam or an IP camera, recording nothing |
| `certificat-tls` | a server's TLS certificate: chain, name, days before expiry |
| `dns-testeur` | resolve a name and compare up to 6 resolvers |
| `domotique-mqtt` | read sensors (`<input mqtt>`) and control with a click (`<action mqtt>`), with a fake test broker |
| `gnss-moniteur` | the state of a GNSS/GPS receiver (position, quality, satellites), with a demo mode |
| `heure-ntp` | is the machine's clock right? (NTP, offset, summary) |
| `journal-direct` | follow the systemd journal live, filtered by priority, unit or text |
| `lecteur-media` | play a sound or a video (`<action media>`, `<input media>`) |
| `liaison-serie` | listen to a serial port; write to it only after the approval window |
| `reseau-testeur` | TCP connections, port test, ping, TCP or UDP frame, HTTP request |
| `usb-moniteur` | the USB devices plugged in, and plug events live |
| `wifi-scan` | the Wi-Fi networks in range and channel occupancy, read-only |

Each folder's `README.md` says how to run the example, with which sermo binary,
and what to install.

---

## 9. Integrating into a shell script

### 9.1 A complete script template

The functions go in **a separate file**, `my_app-functions.sh`:

```sh
# my_app-functions.sh — loaded by sermo before every command
load_config() { cat ~/.my_app/config 2>/dev/null || echo "No config"; }
save_config() { mkdir -p ~/.my_app; printf '%s\n' "$1" > ~/.my_app/config; }
```

```bash
#!/bin/bash
# my_app.sh — a sermo application
DIR=$(dirname "$(readlink -f "$0")")
FUNCTIONS="$DIR/my_app-functions.sh"
. "$FUNCTIONS"          # the script uses them too, after the dialog

export INTERFACE='
<window title="My Application">
  <vbox>
    <edit><variable>CONFIG</variable><input>load_config</input></edit>
    <hbox>
      <button><label>Save</label><action>EXIT:save</action></button>
      <button cancel></button>
    </hbox>
  </vbox>
</window>'

eval "$(sermo --include="$FUNCTIONS" --program=INTERFACE)"

case "$EXIT" in
    save) save_config "$CONFIG"; echo "Saved." ;;
    *) echo "Cancelled." ;;
esac
```

⚠️ **Do not write `--include="$0"`.** sermo reads the included file **before
every `<input>` and every action** (`. file; command`). Including the script
itself would run it again in full each time, with its call to sermo. The
included file is read by `/bin/sh` (or `SERMO_SHELL`): write functions in `sh`
syntax there.

### 9.2 Multiple windows

Each window has **its own environment variable**, exported before starting
sermo:

```bash
#!/bin/bash
export MAIN='
<window title="Main">
  <vbox>
    <button><label>Open settings</label><action>LAUNCH:SETTINGS</action></button>
    <button><label>Quit</label><action>EXIT:quit</action></button>
  </vbox>
  <variable>MAIN</variable>
</window>'

export SETTINGS='
<window title="Settings">
  <vbox>
    <text><label>Settings window</label></text>
    <button><label>Close</label><action>closewindow:SETTINGS</action></button>
  </vbox>
  <variable>SETTINGS</variable>
</window>'

sermo --program=MAIN
```

- `LAUNCH:SETTINGS` reads the XML from the environment variable `SETTINGS`. If
  a window already open holds a widget of that name, it is only brought back to
  the front. A `LAUNCH:` works neither from a `<timer>`, nor before the first
  window has fully loaded (a warning says so).
- `closewindow:SETTINGS` looks for the **widget** named `SETTINGS` and closes
  the window holding it. Hence the window's `<variable>SETTINGS</variable>`
  (after its content): that is what the action finds. Closing the last window
  ends sermo with `EXIT="closewindow"` (§3.2).
- **Depending on the port.** gtk3, gtk4, qt6, fltk1 and efl1 open a real
  second window, next to the first. sdl3 and lvgl have a single native
  window, and ncurses a single terminal: the launched window takes the place
  of the previous one, which comes back on screen at `closewindow:`; the
  timers of both keep running.
- **Without a screen** (html, ncurses without a terminal, lvgl without a
  display) there is no clock: each timer of each open window runs **once**,
  in the order it would fire on screen — a launched window adds its own, a
  closed window takes its own away, a relaunched window runs them again. The
  html page remains that of the first window. A dialog that launches more
  than 64 windows stops with `EXIT="abort"`.
- **Two windows, the same variable name.** If a launched window declares a
  variable that a window still open already holds (the same dialog opened
  twice, for instance), the first keeps `NAME`; the second is stored under
  `NAME__W<id>` (`NAME__W2` for the second window opened), with a warning,
  and the values come out under these two names at the end. An action run
  **inside** the second window targets its own: its command reads `$NAME`
  from its window, and `refresh:NAME`, `clear:NAME`, `save:NAME`… act on its
  widget. A name it does not hold remains the other window's.
- Verified by `tests/garde_fenetres_multiples.sh` and
  `tests/garde_fenetres_homonymes.sh` on all nine ports.

---

## 10. FAQ and troubleshooting

**Q: The window does not appear, `Cannot open display`**
A: An SSH session without graphical forwarding. Run `export DISPLAY=:0` or
`ssh -X`.

**Q: Which backend is used when I call `sermo`?**
A: The one chosen by `update-alternatives`. To force it, call the backend's
binary: `gtk3sermo`, `gtk4sermo`, `qt6sermo`, `fltk1sermo`, `efl1sermo`,
`sdl3sermo`, `lvglsermo`, `ncursessermo` or `htmlsermo`.

**Q: The `<terminal>` widget does not show**
A: The interactive shell requires VTE and exists only on `gtk3sermo` and `gtk4sermo`
(and on qt6 built with QTermWidget, which the Debian package is not). Check the
binary was built with it: `gtk3sermo --version` must print "Built with
additional support for: …, VTE". On the other ports, `<terminal>` runs the
`<input>` command and shows its output, read-only (see §5.6).

**Q: How do I pass large amounts of data to `<edit>`?**
A: Use `<input file>/path/file</input>` rather than a shell command.

**Q: Can I use sermo from Python?**
A: Yes. Build the XML string and pass it through
`subprocess.run(['sermo', '--stdin'], input=xml_str, text=True)`.

**Q: How do I debug an interface?**
A: Run it with `sermo --debug --program=VAR` and redirect stderr:
`sermo --program=VAR 2>debug.log`. To check the parse without a display:
`sermo --program=VAR --print-ir`.

---
