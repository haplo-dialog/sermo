# Packaging — sermo

[Français](PACKAGING.md)

sermo produces **separate** Debian packages: a shared development core and one
backend per toolkit. The `debian/` directory (debhelper) describes them; the
`packaging/construire-paquets.sh` script builds them and tests them in a clean
Debian testing system.

## What is produced

| Package | Contents | Depends on |
|---|---|---|
| `sermo-doc` | Texinfo manual (`info sermo-doc`), the common documentation (copyright, Debian changelog), the sixty-five job scripts (`examples/metiers`) and the four toolboxes (`examples/boites-a-outils`), the Modbus, OPC UA and MAVLink examples (`examples/modbus`, `examples/opcua`, `examples/mavlink`), and the fifteen 3.1.0 examples (network, home automation, sound and video, hardware), under `/usr/share/doc/sermo-doc/examples/` | no dependency |
| `sermo-core-dev` | `libsermocore.a`, headers (`/usr/include/sermo`), `sermocore.pc` | no dependency |
| `sermo-backend-gtk3` | `gtk3sermo` binary, man page, `haplo-dialog-xml(5)` page (the XML language), Texinfo manual | GTK 3, VTE (`<terminal>`), gtk-layer-shell (Wayland anchoring) |
| `sermo-backend-gtk4` | `gtk4sermo` binary, man page, `gtk4sermo-xml(5)` page (the XML language), Texinfo manual | GTK 4, VTE (`<terminal>`) |
| `sermo-backend-qt6` | `qt6sermo` binary, man page, Texinfo manual, menu entry | Qt 6 |
| `sermo-backend-fltk1` | `fltk1sermo` binary, man page, Texinfo manual | FLTK 1.4 |
| `sermo-backend-efl1` | `efl1sermo` binary, man page, Texinfo manual | Enlightenment/Elementary |
| `sermo-backend-sdl3` | `sdl3sermo` binary, man page, Texinfo manual | SDL 3 |
| `sermo-backend-lvgl` | `lvglsermo` binary (LVGL embedded), man page, Texinfo manual | X11, Wayland, xkbcommon, libpng |
| `sermo-backend-lvgl-leger` | the same `lvglsermo` without the ThorVG vector engine: about a third smaller, same dialogs and values, but no SVG icons from themes (PNG ones remain); replaces `sermo-backend-lvgl`, install one or the other | X11, Wayland, xkbcommon, libpng |
| `sermo-backend-ncurses` | `ncursessermo` binary, man page, Texinfo manual | ncursesw (terminal) |
| `sermo-backend-html` | `htmlsermo` binary (export as an HTML page), man page, Texinfo manual | no graphics library |
| `libsermo-rendus1` | rendering module `libsermo-rendus.so.1`, loaded on demand by the ports without Cairo (qt6, fltk1, efl1, sdl3, lvgl, html) for `render="gauge"`, `"trend"`, `"ring"`, `"shape"`; it also ships the rendering library `libmetron-rendu.so.0` (in `<libdir>/sermo/`, loaded on demand by gtk3, gtk4 and the module); optional | Cairo, Pango, GLib |
| `sermo-gtkdialog` | the `gtkdialog` command and the `gtkdialog(1)` page, links to gtk3sermo | `sermo-backend-gtk3` |
| `gtk3sermo`, `gtk4sermo`, `qt6sermo`, `gtksermo` | transitional packages, empty | the 2.x package that replaces them, and `sermo-doc` |
| `sermoia-mcp` | MCP server to write, check and see a dialog; its example catalogue | GLib, json-glib, one sermo port (`sermo-backend-qt6` recommended) |
| `sermoman-mcp` | MCP server for the manual, read-only | `python3` |
| `sermo-source-modbus` | helper for `<input modbus>` (`/usr/libexec/sermo`), read-only | libmodbus |
| `sermo-source-opcua` | helper for `<input opcua>` (`/usr/libexec/sermo`), read-only, certificates | open62541 |
| `sermo-source-mqtt` | helper for `<input mqtt>` (`/usr/libexec/sermo`), read-only (home automation); credentials in a 600 file | libmosquitto |
| `sermo-source-mavlink` | helper for `<input mavlink>` (`/usr/libexec/sermo`): drone telemetry, read-only, nothing sent on the link | bundled MAVLink headers |
| `sermo-cible-mqtt` | **write** program for `<action mqtt>` (`/usr/libexec/sermo`): a click publishes a value, if the allow-list (`~/.config/sermo/cibles-mqtt`, `/etc/sermo/cibles-mqtt`) permits it | libmosquitto |
| `sermo-cible-mavlink` | **write** program for `<action mavlink>` (`/usr/libexec/sermo`): a click sets a parameter of a disarmed drone, sends it a waypoint mission, gives a safety order or pilots it (ArduPilot: arm, take off, modes), if the allow-list (`~/.config/sermo/cibles-mavlink`, `/etc/sermo/cibles-mavlink`) permits it | bundled MAVLink headers |
| `sermo-source-media` | helper for `<input media>` (`/usr/libexec/sermo`): the state of a sound or video player (stopped, playing, paused, error; position and duration on request), read-only | recommends `sermo-cible-media` |
| `sermo-cible-media` | **command** program for `<action media>` (`/usr/libexec/sermo`): a click plays a sound or a video with mpv, pauses it, seeks, sets the volume or stops it; a network source is only played in a bubblewrap sandbox | `mpv`; recommends `bubblewrap` |

That is **28 packages**, plus one `-dbgsym` package (debug symbols) per backend, for `sermoia-mcp`, for each `sermo-source-*` and for each `sermo-cible-*`.
The dependencies are computed by `dh_shlibdeps` from the libraries actually
linked: they are neither guessed nor copied by hand.

### What is NOT in the packages

**The upstream changelog.** `debhelper` installed it in each of the thirteen
packages: `CHANGELOG.md` weighs 51 kB plain, 19.8 kB gzipped — and being
already compressed, it went through the `.deb` compression without shrinking,
where `copyright` (27.9 kB of text) packs down well. That was **251 kB across
the set, 13 % of the shipped weight**, for one file repeated thirteen times.
It stays in the repository and on the website.

**A copy of the common documentation, for the architecture independent
packages.** The five of them (`sermo-gtkdialog` and the four transitional ones)
attach their `/usr/share/doc` to `sermo-doc`'s through a symlink. A
transitional package held nothing else: `gtk3sermo` went from 32 kB to
**1.2 kB**.

⚠️ The twenty-one architecture dependent packages (the core, the ten backends
including `sermo-backend-lvgl-leger`, `libsermo-rendus1`, `sermoia-mcp` and the eight helper
programs `sermo-source-*` and `sermo-cible-*`) **keep their own `copyright`**, as policy requires: `--link-doc` does not cross the "all" / "any" boundary, and
`debhelper` actively rejects the combination since compatibility level 10
(CAVEAT 2 of `dh_installdocs`). `sermoman-mcp`, which does not depend on
`sermo-doc`, keeps its own as well.

Measured on 2026-09-20 against packages built in a pristine Debian:
**2011 kB → 1700 kB, that is −15 %**, lintian 0 errors 0 warnings.

## Why the backends do NOT depend on the core (static linking)

A fair question: shouldn't `sermo-backend-fltk1` have `Depends: sermo-core-dev`
to pull in the C engine? **No — on purpose.**

The `libsermocore` core is a **static** library (`.a`), **linked into every
backend binary at build time**. `ldd fltk1sermo` therefore shows **no**
`libsermocore`: the C engine is **embedded** in the binary. Consequences:

- **No run-time dependency on the core.** A user who installs
  `sermo-backend-fltk1` gets a **self-contained** binary (the engine is inside).
  Adding `Depends: sermo-core-dev` would be a **mistake**: it would force
  **build** files (`.a` + headers) on users who have no use for them at run time.
- **`sermo-core-dev` is a DEVELOPMENT package only**: it contains nothing but
  `libsermocore.a` + headers + `sermocore.pc` (no `.so`). Its only use is to
  **build a new backend**. The library and `sermocore.pc` live in the multiarch
  directory (`/usr/lib/x86_64-linux-gnu/…`).
- **No need for a trimmed run-time package** (`sermo-core.deb`): the "run time"
  of a non-developer user is the **backend package itself**, self-contained. You
  install `sermo-backend-<toolkit>` (and possibly `sermo-gtkdialog`), nothing
  else.

**Accepted trade-off**: each backend embeds its own copy of the core (about
170 KB of code). The idiomatic Debian model — a shared `libsermocore1` `.so`
(run time) + `libsermocore-dev` (headers), with backends depending on the run
time — is NOT possible today: the core calls back into backend symbols
(`widget_*_create`, the `sermo_be_*` bridges), so a standalone `.so` would have
unresolved symbols. An intermediate representation and inverting the event loop
would make the `.so` + run-time split possible and remove the duplication.

Three variants of the core are used for the build: neutral (qt6, fltk1, efl1,
sdl3, lvgl, ncurses, html), GLib (gtk3) and GTK 4 (gtk4). Only the neutral variant ships in
`sermo-core-dev`.

## The `sermo` alias

Each backend registers with `update-alternatives` for `/usr/bin/sermo`
(`debian/sermo-backend-<t>.alternatives`, installed by `dh_installalternatives`).
Priorities: gtk3=50, gtk4=45, qt6=40, fltk1=30, efl1=20, sdl3=10, lvgl=8,
light lvgl=7, ncurses=5, html=1; the GTK 3 backend is therefore the default when several are
installed, and html, which opens no window, only answers to "sermo" when it is
the only one installed. The `sermo(1)`
page and the `sermo` Texinfo manual follow the same choice.

```sh
update-alternatives --display sermo          # who answers to "sermo"
sudo update-alternatives --config sermo      # pick another one
```

## gtkdialog compatibility — a separate package

The `gtkdialog` **command** (for legacy scripts) lives in a **separate**
package, `sermo-gtkdialog`:

- it contains only the links `/usr/bin/gtkdialog → gtk3sermo` and
  `gtkdialog.1.gz → gtk3sermo.1.gz`;
- `Depends: sermo-backend-gtk3` (it needs the real binary);
- `Provides: gtkdialog`, `Conflicts: gtk3dialog, gtkdialog, haplo-dialog`,
  `Replaces: gtk3dialog, gtkdialog, haplo-dialog`.

**Why separate**: other projects also own `/usr/bin/gtkdialog` — the original
`gtkdialog` and above all **BunsenLabs' `gtk3dialog`**. Shipping the command
from the backend itself would create a **file conflict** with them. As a separate,
mutually exclusive package (`Conflicts`/`Replaces`), the user installs
`sermo-gtkdialog` **or** one of the others, never both — without breaking the
GTK 3 backend installation for those who already have a `gtkdialog`.

## Moving from 1.x

1.x shipped under the names `gtk3sermo`, `gtk4sermo`, `qt6sermo` and `gtksermo`,
as `.deb` files attached to the release. Installing the wanted current (3.4.0)
packages from their files removes the 1.x packages they replace:

```sh
sudo apt install ./sermo-backend-gtk3_3.4.0-1_amd64.deb ./sermo-gtkdialog_3.4.0-1_all.deb \
                 ./sermo-doc_3.4.0-1_all.deb
```

Tested on 2026-09-17 in a clean Debian testing container, without network,
starting from `gtk3sermo`, `gtk4sermo`, `gtksermo` 1.1.4-2 and `qt6sermo`
1.0.2-2 (outside `construire-paquets.sh`). The full guide is
[MIGRATION.en.md](MIGRATION.en.md).

For those who serve the packages from an apt repository of their own (there is
no public apt repository), these names are also **transitional packages**: empty, they depend on the package that replaces them
(`sermo-backend-gtk3`, `sermo-backend-gtk4`, `sermo-backend-qt6`,
`sermo-gtkdialog`). The new packages declare `Breaks` and `Replaces` on the old
ones `(<< 2.0~)`. A plain `apt upgrade` therefore brings in the 2.x backends.

The transitional packages can then go. **First** mark the 2.x packages you use as
wanted: they came in as dependencies, they are recorded as "automatically
installed", and `apt autoremove` would remove them along with the transitional
packages.

```sh
sudo apt install sermo-backend-gtk3 sermo-gtkdialog      # the ones you use
sudo apt purge gtk3sermo gtk4sermo qt6sermo gtksermo
```

## Building the packages

### In a clean Debian testing system (reference method)

```sh
bash packaging/construire-paquets.sh
SERMO_PAQUETS_1X=/path/to/1.x-packages bash packaging/construire-paquets.sh   # + the move from 1.x
```

The script archives the **current commit** (`git archive`: nothing uncommitted
gets into the packages), then, in throwaway `debian:testing` containers:

1. installs the build dependencies and builds (`dpkg-buildpackage`) as an
   ordinary user;
2. runs `lintian` (no error allowed; the exceptions are justified in
   `debian/*.lintian-overrides`);
3. installs every package in a clean system: each binary finds its libraries and
   answers `--version`, the `sermo` alternative and the `gtkdialog` command lead
   to gtk3sermo, a dialog runs in a terminal; then purges, and checks that no file
   and no alternative remain;
4. if `SERMO_PAQUETS_1X` is set: installs 1.x, serves the 2.x packages through a
   local apt repository, checks that `apt upgrade` plans the transition, performs
   it, then removes the transitional packages as described above and checks that
   the 2.x backends remain.

Results and logs go to `packaging/sortie/`. The containers download from the
Debian mirrors (around 550 MB the first time); the `packaging/sortie/cache-apt`
cache and the workstation's apt cache shorten later runs. Docker is required.

### Replaying the benches on the packaged binaries

A package's binary is not the CI's binary: `dpkg-buildflags` adds its flags, the
debug symbols move into the `-dbgsym` package. That binary is what ships, so that
binary is what gets measured:

```sh
SERMO_TASKSET=0,1 bash packaging/bancs-sur-paquets.sh packaging/sortie/paquets <commit>
```

The script clones the commit, builds the tree (the core benches need it),
replaces the tree's nine binaries with those extracted from the `.deb` files
(SHA-256 sums compared), checks that each binary finds its symbols in its
`-dbgsym` package, then runs `ci/bancs.sh` unchanged. `SERMO_TASKSET` restricts
the measurement to given CPU cores, like a shared CI runner: run nothing else on
them meanwhile, since the graphical benches wait a bounded time for their windows
(10 s for the examples).

### Directly, on Debian testing

```sh
sudo apt build-dep ./
dpkg-buildpackage -us -uc -b
```

`debian/rules` builds the three core variants, the nine backends, the light
variant of lvgl, the eight helper programs and `sermo-media-images`
(`sermo-source/`, all their libraries required) and `sermoia-mcp`. During the build it replays the unit
tests, and the XML bench on each of the nine backend binaries
(`DEB_BUILD_OPTIONS=nocheck` skips them). The packages land in the parent
directory.

### Licenses: `debian/copyright`

`debian/copyright` (DEP-5 format) is **generated** by
`packaging/copyright-dep5.py` from the files tracked by git: every file list is
exact. Run it again when files come or go (CC0 test cases, sources taken from
upstream…). Provenance, port by port, is detailed in
[LICENCES.en.md](LICENCES.en.md).

## Installing and uninstalling

```sh
sudo apt install ./sermo-backend-gtk3_3.4.0-1_amd64.deb      # GTK 3
sudo apt install ./sermo-gtkdialog_3.4.0-1_all.deb ./sermo-doc_3.4.0-1_all.deb   # + the gtkdialog command (needs sermo-doc)
sudo apt install ./sermo-core-dev_3.4.0-1_amd64.deb          # to build a backend

sudo apt purge sermo-gtkdialog sermo-backend-gtk3            # remove everything
```

### Checking what you downloaded

There is no apt repository: the packages are attached to each release, with
the `SHA256SUMS` file (one SHA-256 checksum per package) and its detached
signature `SHA256SUMS.asc`, made with the haplo-dialog key
(`devel@haplo-dialog.fr`).

```sh
curl -fLO https://haplo-dialog.fr/cle-haplo-dialog.asc
gpg --import cle-haplo-dialog.asc
gpg --verify SHA256SUMS.asc SHA256SUMS
sha256sum --ignore-missing -c SHA256SUMS
```

`gpg --verify` must report "Good signature from haplo-dialog <devel@haplo-dialog.fr>"
and show the fingerprint `66C7 F4AD 7A58 A037 967F  8339 3799 9F99 7570 F1ED`.
Compare it with the one in the README on GitLab **and** on GitHub: a key
replaced on the website would not be replaced everywhere at once. The full
command is in the [README](README.en.md#install).

What is signed is the list of checksums, not each `.deb` one by one: a package
can be trusted because its checksum is in a list whose signature is good. There
is no signed apt repository either.
