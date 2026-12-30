# sermo

English · **[Français](README.md)**

[![GitLab pipeline](https://gitlab.com/haplo-dialog/sermo/badges/main/pipeline.svg)](https://gitlab.com/haplo-dialog/sermo/-/pipelines) [![Latest release](https://img.shields.io/gitlab/v/release/haplo-dialog%2Fsermo?label=version)](https://gitlab.com/haplo-dialog/sermo/-/releases)

**sermo** opens a dialog box described in **XML** from a shell script, then
writes the values the user entered to its output (`NAME="Jane"`). The same
script runs on eight graphical libraries: GTK 3, GTK 4, Qt 6, FLTK, EFL, SDL 3,
LVGL, and ncurses in a terminal. A ninth port, html, opens nothing: it writes
the dialog as an HTML page.

![The same form rendered by the nine ports](doc/captures/formulaire-neuf-ports.png)

*The same script, [`examples/showcase/01-formulaire.sh`](examples/showcase/01-formulaire.sh),
rendered by the binaries of the 2.7.1-1 packages. efl1 keeps its dark theme even
when the light theme is requested ([TODO.md](TODO.md) (French only)). The image is rebuilt by
[`doc/captures/refaire.sh`](doc/captures/refaire.sh).*

## Where sermo comes from

sermo is a fork of **gtkdialog 0.8.3**, written by Pere László (2003-2007) and
then taken over by Thunor (2011-2013), under GPL-2.0-or-later. The original line
continues at Puppy Linux: <https://github.com/puppylinux-woof-CE/gtkdialog>. Who
did what, when, and where the other descendants stand (gtk3dialog, gtkdialog3):
[HISTOIRE.en.md](HISTOIRE.en.md).

sermo keeps gtkdialog's XML language and parser. It replaces GTK 2 with nine
rendering layers around a shared core, and puts bounds on command execution.
What comes from upstream and what was written here is counted file by file in
[LICENCES.en.md](LICENCES.en.md).

## Project status

- Version **3.4.0**. sermo has **a single maintainer**, S. Cage. There is no team
  behind it: an answer may take time.
- Part of the code, documentation and tests was written with the help of an AI
  (Claude, by Anthropic), under the maintainer's direction. The maintainer tests
  it and reports the defects found, but no longer reviews all of the code line by
  line: checking relies mainly on the tests, which anyone can re-run
  ([AUTHORS.en](AUTHORS.en)).
- **What is verified**: benches for XML parsing, exported values, security,
  clicks, opening the real examples and the MCP servers, on the nine ports and
  the helper programs. The figures of the latest full run are kept in one place
  only, [BILAN_SANTE.md](BILAN_SANTE.md) (French only), written by
  `ci/bancs.sh && ci/bilan-md.sh`; each one can be replayed with that command.
- **What sermo reads and writes outside**, through helper programs installed
  separately: a PLC over Modbus or OPC UA (read-only); MQTT home automation
  (read, and publish if an allow-list permits it); an ArduPilot Copter MAVLink
  drone (read its telemetry; set a parameter, send a mission without starting
  it, give a safety order; and, since 3.2.0, **fly** it: arm, take off, change
  mode, go to a point, disarm — only if a `pilotage` line of the allow-list
  permits it, two presses per order); sound and video, played by mpv. The
  packages are under "Install".
- **Optional gauge renderings** (3.4.0): a `<levelbar>` drawn as an arc with
  thresholds or as a curve, a box of gauges as a ring or a free shape, through
  the `render` attribute. The drawing comes from the optional
  `libsermo-rendus1` package; without it, ordinary bars and the same values. On eight ports: ncurses keeps its
  bars; not on Windows. See the [manual](MANUEL_UTILISATEUR.en.md),
  "levelbar".
- **Drone piloting is experimental.** Tested against a simulated ArduPilot
  Copter (SITL) and a fake drone, **never on a real drone**. Flying an aircraft is the
  remote pilot's responsibility and falls under the regulations of their
  country (in the European Union, Regulation (EU) 2019/947). sermo comes with
  no warranty (GPL, sections 11 and 12); see the
  [manual](MANUEL_UTILISATEUR.en.md), section on commanding a drone.
- **Known gaps**: the ports without GTK still differ from gtk3sermo on a few
  points (`auto-refresh`, the label of the Cancel button, `<terminal>`…). They are
  listed in [TODO.md](TODO.md) (French only).
- **No apt repository**: the Debian packages are attached to each release (see
  "Install").
- The manuals are in French for now. The entry documents (this README,
  [SECURITY](SECURITY.en.md), [CONTRIBUTING](CONTRIBUTING.en.md),
  [MIGRATION](MIGRATION.en.md), [COMPILE](COMPILE.en.md),
  [PACKAGING](PACKAGING.en.md), [VERSIONING](VERSIONING.en.md),
  [DEPENDENCIES](DEPENDENCIES.en.md), [LICENCES](LICENCES.en.md)) exist in English.

## Made with an AI: how each change is checked

Part of sermo is written by an AI, under the maintainer's direction (see
"Project status"). Trust therefore does not rest on a line-by-line review, but
on benches that anyone can replay:

- **Two commands, the same everywhere**: `bash ci/construire.sh` builds the core
  and the nine ports, `bash ci/bancs.sh` runs every bench. The CI runs these two
  scripts and nothing else; at home you get the same result. Last full run:
  with ASan and UBSan, 404 benches, 0 failures (2026-12-30); the bench against simulated ArduPilot,
  which only runs where it is installed, was played separately: green.
- **One reference**: gtk3sermo. The behaviour bench opens each case on the nine
  ports and compares the values returned with those of gtk3sermo. When a port
  differs, the port is fixed; the expected value is never changed.
- **No screen**: gtk3, gtk4, fltk1 and lvgl run under Xvfb, qt6, sdl3 and efl1 on
  their offscreen platform, ncurses in batch mode; html writes its page. Even on
  a workstation no window opens: the measurement is the CI's.
- **A bench that checked nothing counts as a failure** (missing tool, binary not
  found, hung bench): nothing is green by default.
- **Two forges, twin CIs**: `.gitlab-ci.yml` on GitLab and
  `.github/workflows/bancs.yml` on GitHub run the same two commands, so that a
  contribution enters through neither without a check. GitHub also builds the
  ncurses port on macOS (`macos.yml`).
- **Optional**: `SERMO_BANC_SANITIZERS=1` replays the behaviour bench under ASan
  and UBSan, with fatal errors.

The security claims that no bench guards (checked by hand or read in the code)
are listed in [SECURITY.en.md](SECURITY.en.md#what-no-automatic-bench-checks);
the known differences between ports, in [TODO.md](TODO.md) (French only).

## Example

```sh
export MAIN_DIALOG='
<window title="Hello">
  <vbox>
    <text><label>Your name?</label></text>
    <entry><variable>NAME</variable></entry>
    <hbox><button ok></button><button cancel></button></hbox>
  </vbox>
</window>'
sermo --program=MAIN_DIALOG --do='
    if [ "$EXIT" = "OK" ]; then
        echo "Hello $NAME"
    fi'
```

After typing "Jane" and clicking OK, the output is the same on every port that
displays the dialog:

```
NAME="Jane"
EXIT="OK"
Hello Jane
```

With `--do`, the values reach the command as environment variables: what the
user typed is **never read back as code** (a `$(id)` typed in the field stays
text). This is the recommended way ([SECURITY.en.md](SECURITY.en.md)).

**The gtkdialog legacy: `eval`.** sermo always writes the first two lines, like
gtkdialog. An existing script reads them with
`eval "$(sermo --program=MAIN_DIALOG)"` and works unchanged. sermo escapes what
the shell would expand inside double quotes (`$`, backquote, `\`, `"`), but
`eval` runs the whole output as shell: one quoting mistake in the script is
enough for the input to become a command. Keep it for existing scripts, not for
new ones.

## Security at a glance

- A dialog file **is a program**: its `<action>` tags run commands. Do not open
  an XML file from a source you would not run a shell script from.
- With `--do`, what the user types is never executed; with `eval`, see the limit
  above.
- For a kiosk, a guest session or a dialog written by an AI, two variables bound
  execution: `SERMO_NO_SHELL_FALLBACK` (no fallback to `/bin/sh -c`) and
  `SERMO_ALLOWED_CMDS` (only the listed commands). They are off by default so
  that gtkdialog scripts work unchanged.
- Threat model, hardening and known limits: [SECURITY.en.md](SECURITY.en.md).

## The nine ports

**Which port to choose.** Without a particular reason: **gtk3sermo** on a Linux
desktop, **ncursessermo** over SSH, **`ncursessermo.exe`** on Windows. The same XML
file opens on every port; changing port means changing the command (a few tags
exist only on some ports:
[tags by port](MANUEL_UTILISATEUR.en.md#59-tags-by-port)).

| Your case | Port | Why |
|---|---|---|
| A Linux desktop, no preference | **gtk3sermo** (default) | the reference: the other ports are measured against it; the only one with everything (`<terminal>`, `--glade-xml`, Wayland anchoring) |
| A GTK 4 desktop (recent GNOME) | gtk4sermo | also has `<terminal>` and `--glade-xml` |
| A KDE desktop, or Qt applications | qt6sermo | needs Qt ≥ 6.11.2 |
| As few libraries as possible | fltk1sermo | pulls in FLTK only, neither GTK nor Qt |
| The Enlightenment desktop | efl1sermo | Elementary widgets |
| A window without a desktop toolkit | sdl3sermo | SDL 3, drawn with Dear ImGui |
| A kiosk, an embedded screen, a console without a desktop | lvglsermo | LVGL ships in the package; Wayland or X11 window, or framebuffer. Light build (`sermo-backend-lvgl-leger`): a third smaller, no SVG icons |
| Over SSH, in a terminal, on a server without a screen | **ncursessermo** | needs ncurses only |
| Windows 10 or 11 | **`ncursessermo.exe`** | in the release zip, nothing to install; the only binary published outside Linux |
| Android, BSD, macOS | ncursessermo | to build from the recipes ("Other systems") |
| No window: a page in a browser | htmlsermo | writes a standalone HTML page; with `SERMO_HTML_MODE=serve`, sends back the values entered |

| Port | Library | Command | Package |
|---|---|---|---|
| gtk3 | GTK 3 | `gtk3sermo` | `sermo-backend-gtk3` |
| gtk4 | GTK 4 | `gtk4sermo` | `sermo-backend-gtk4` |
| qt6 | Qt 6 | `qt6sermo` | `sermo-backend-qt6` |
| fltk1 | FLTK 1.4 | `fltk1sermo` | `sermo-backend-fltk1` |
| efl1 | EFL (Enlightenment) | `efl1sermo` | `sermo-backend-efl1` |
| sdl3 | SDL 3 and Dear ImGui | `sdl3sermo` | `sermo-backend-sdl3` |
| lvgl | LVGL 9.6, embedded (Wayland, X11 or framebuffer) | `lvglsermo` | `sermo-backend-lvgl` |
| ncurses | ncurses, in a terminal | `ncursessermo` | `sermo-backend-ncurses` |
| html | none: a standalone HTML page | `htmlsermo` | `sermo-backend-html` |

- **gtk3sermo is the reference**: the eight other ports are measured against it.
- **html is an exporter**: it opens no window, it writes the dialog as one HTML
  page (embedded CSS, no JavaScript by default) into the file named by `SERMO_HTML_OUT`
  (default `sermo-output.html`). With `SERMO_HTML_MODE=serve`, a local
  micro-server serves the page and returns the values entered.
- Only gtk3 and gtk4 have the interactive terminal (VTE) and `--glade-xml`;
  elsewhere `<terminal>` shows its command's output, read-only. Only gtk3 has
  Wayland anchoring (`layer-shell`).
- Each package pulls in its own library only: `sermo-backend-fltk1` installs
  neither GTK nor Qt, `sermo-backend-ncurses` needs nothing but ncurses.

The core, `libsermocore` (XML parsing, variables, actions, command execution),
is linked into every binary; the backend only draws. The ncurses port was added
without changing a single line of the core. Architecture:
[MANUEL_DEVELOPPEUR.en.md](MANUEL_DEVELOPPEUR.en.md).

## Other systems

Outside Linux, a single port runs: **ncurses**, in a terminal.

| System | How to get it | Verified |
|---|---|---|
| Windows 10 and 11 | `sermo-<version>-windows-x86_64.zip`, attached to the release: a single `ncursessermo.exe`, nothing to install | behaviour test under Wine; display and accented letters on a real Windows 11, commands and accented letters on a real Windows 10 |
| Android (Termux) | recipe [`packaging/autres-os/termux/build.sh`](packaging/autres-os/termux/build.sh), built inside Termux | on a phone (Android 15, arm64) |
| FreeBSD, OpenBSD | ports [`packaging/autres-os/freebsd/`](packaging/autres-os/freebsd/) and [`openbsd/`](packaging/autres-os/openbsd/) | in virtual machines (FreeBSD 15.1, OpenBSD 7.9) |
| macOS | Homebrew formula [`packaging/autres-os/homebrew/sermo.rb`](packaging/autres-os/homebrew/sermo.rb) | on a macOS runner (Apple Silicon) |

"Verified" means: the port returns the same values as gtk3sermo on the behaviour
test and on the dialogs of the job scripts. Only Windows has a published binary;
for Android, the BSDs and macOS there are only the recipes.

- Building: [COMPILE.en.md](COMPILE.en.md) §7.
- What changes for security (no `<input>` cap on Windows, hardening depending on
  the processor): [SECURITY.en.md](SECURITY.en.md).
- Details of each test: [packaging/autres-os/README.md](packaging/autres-os/README.md) (French only).

## Install

There is no apt repository. The Debian packages are attached to the
[**v3.4.0**](https://gitlab.com/haplo-dialog/sermo/-/releases/v3.4.0) release,
with their checksums: download, check, install.

```sh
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

The block works in a fresh directory and **stops at the first failed check**: a
download that fails, a signature that is missing or made by another key than the
one whose fingerprint is on the `E=` line, a package missing from the signed list
or whose checksum differs — in all these cases `apt` is not called.

The `P=` line says what to install. Another port, alone (`gtk4`, `qt6`, `fltk1`,
`efl1`, `sdl3`, `lvgl`, `ncurses` or `html`):

```sh
P="sermo-backend-qt6_$V-1_amd64.deb"
```

The `gtkdialog` command, for existing scripts (it requires the GTK 3 port and
`sermo-doc`):

```sh
P="sermo-backend-gtk3_$V-1_amd64.deb sermo-gtkdialog_$V-1_all.deb sermo-doc_$V-1_all.deb"
```

The gauge renderings on top of a port: add `libsermo-rendus1_$V-1_amd64.deb`.

The packages are built on **Debian testing (amd64)** and require its
library versions (Qt ≥ 6.11.2 for qt6, glibc ≥ 2.43 for sdl3…). Elsewhere,
compile from source.

The checksums are signed with the haplo-dialog key. `gpg --verify` must report a
good signature from "haplo-dialog <devel@haplo-dialog.fr>", with the fingerprint:

```
66C7 F4AD 7A58 A037 967F  8339 3799 9F99 7570 F1ED
```

The public key is on the website (`https://haplo-dialog.fr/cle-haplo-dialog.asc`);
the fingerprint is here, in the repository. Compare it with the one in this
README on GitLab (<https://gitlab.com/haplo-dialog/sermo>) **and** on GitHub
(<https://github.com/haplo-dialog/sermo>): a key replaced on the website would
not be replaced everywhere at once.

What is signed is the list of checksums (`SHA256SUMS`), not each `.deb` one by
one: a package can be trusted because its checksum is in a list whose signature
is good. There is no signed apt repository either.

**Reading and writing outside**: each helper program has its own package, to
install on top of the port (same download, same check):

| For | Packages |
|---|---|
| reading a PLC | `sermo-source-modbus`, `sermo-source-opcua` |
| MQTT home automation | `sermo-source-mqtt` (read), `sermo-cible-mqtt` (publish) |
| a MAVLink drone | `sermo-source-mavlink` (read), `sermo-cible-mavlink` (set, mission, safety orders, piloting) |
| sound and video | `sermo-cible-media` (play; pulls in `mpv`, recommends `bubblewrap`), `sermo-source-media` (follow the state) |

Installing only the reading side cannot write anything. The allow-lists and
the guards are in [SECURITY.en.md](SECURITY.en.md) and the
[user manual](MANUEL_UTILISATEUR.en.md).

**Build the packages yourself** (Debian testing, Docker):
`bash packaging/construire-paquets.sh` builds in a clean container, runs lintian,
installs and purges the packages to check they leave nothing behind. On a Debian
testing system, `sudo apt build-dep ./` then `dpkg-buildpackage -us -uc -b`
works too. Details:
[PACKAGING.en.md](PACKAGING.en.md).

**Compile from source**: [COMPILE.en.md](COMPILE.en.md).

After installing:

- the **`sermo`** command points to one of the installed ports, chosen by
  `update-alternatives` (gtk3 first); `sudo update-alternatives --config sermo`
  picks another one;
- for old scripts that call **`gtkdialog`**, also install `sermo-gtkdialog`. It
  replaces the `gtkdialog` and `gtk3dialog` packages: keep one or the other, not
  both.

## Uninstall

```sh
sudo apt purge sermo-gtkdialog sermo-backend-gtk3
```

The purge leaves no file and no alternative behind (checked in a clean
container). Compiled from source without `install`: delete the build directory.

## Coming from 1.x

Install the current (3.4.0) packages of the ports you use (`sermo-backend-gtk3`,
`sermo-gtkdialog`…): apt removes the 1.x packages they replace (`gtk3sermo`,
`gtksermo`…). The commands keep their names. What changes and what to do:
[MIGRATION.en.md](MIGRATION.en.md).

## Documentation

- [User manual](MANUEL_UTILISATEUR.en.md) — writing dialogs: widgets,
  actions, variables, options.
- [Developer manual](MANUEL_DEVELOPPEUR.en.md) — the core, the backends,
  adding a port.
- `man sermo` and `info sermo`, installed with every port.
- [COMPILE.en.md](COMPILE.en.md) · [PACKAGING.en.md](PACKAGING.en.md) ·
  [VERSIONING.en.md](VERSIONING.en.md) · [DEPENDENCIES.en.md](DEPENDENCIES.en.md)
- [SECURITY.en.md](SECURITY.en.md) · [CONTRIBUTING.en.md](CONTRIBUTING.en.md) ·
  [CHANGELOG.en.md](CHANGELOG.en.md) · [ROADMAP.en.md](ROADMAP.en.md)
- [`sermoman-mcp`](sermoman-mcp/README.md) (French only) — a read-only MCP server that gives an
  AI assistant sermo's manual, architecture and examples.
- [`sermoia-mcp`](sermoia-mcp/README.en.md) — an MCP server that lets an AI
  assistant write, check and see a dialog; previews run no command.
- [`sermo.schema.json`](sermo.schema.json) — the XML language as read from the
  code (tags, containers, content, attributes read by each port, actions,
  signals), generated by `outils/schema/generer.py` and kept true by a test;
  for editors and AI assistants. Not an XSD: the dialect inherited from
  gtkdialog (`<button ok>`) is not strict XML.

## Reporting a problem

- **A bug**: open an issue at <https://gitlab.com/haplo-dialog/sermo/-/issues>,
  with a minimal XML script that reproduces it, the command you ran
  (`gtk3sermo`, `qt6sermo`…) and its `--version` output. Without a GitLab
  account, the same report is welcome at `devel@haplo-dialog.fr`.
- **A security vulnerability**: no public issue, see
  [SECURITY.en.md](SECURITY.en.md).

## License

GPL-2.0-or-later, like gtkdialog. A few files have another license (the boundary
contract under MIT, Dear ImGui, LVGL and ThorVG under MIT, the MAVLink headers
under MIT once compiled, some examples under CC0): see
[LICENCES.en.md](LICENCES.en.md).
