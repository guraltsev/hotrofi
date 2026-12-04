# hotrofi

A fast launcher for KDE Plasma. Press the Win key: open windows, programs, projects, recent files, settings,
a live calculator and web search, in one box that is there at once.

![The box: open windows, then programs](docs/apps.png)

hotrofi is [rofi](https://github.com/davatorium/rofi), kept loaded and invisible so that it opens in about
25 ms, with a window switcher that works on Plasma's Wayland, a settings file explained line by line, and
modules that are single files.

- **Opens at once.** Nothing is started when you press the key.
- **Windows and programs in one list**, programs by how often you use them. Windows have a thin line on the left.
- **Tabs** (Ctrl+Tab) that keep what you typed: Apps, Windows, Projects, Recent, Files, Settings.
- **Shift+Enter** on a row: close the window, put it last, hide it.
- **Calculator and units** as you type (`20 EUR to USD`), through qalc.
- **Easy to extend**: a module is one script in any language.

## Requirements

| | |
|---|---|
| Desktop | KDE Plasma 6 on Wayland |
| System | Fedora, Debian/Ubuntu, Arch or openSUSE (or others, by hand), with systemd |
| Programs | rofi 2.0 or newer, Python 3.11 or newer with PyGObject, qalc (libqalculate), wl-clipboard, plocate |
| To build the plugins | a C compiler, pkg-config, the headers of rofi, GLib and cairo; for rofi-calc also git and meson |
| To build rofi with hotrofi's patches | git, meson, ninja, bison, flex, and the headers of GLib, cairo, Pango, gdk-pixbuf, xkbcommon and Wayland (no X11 libraries) |

`install` takes care of the packages. hotrofi is developed and used on Fedora 45 with Plasma 6.8 and rofi 2.1.
The package lists for the other systems have not been tried there: reports are welcome.
On other desktops the box works, but the key, KRunner and the windows are Plasma's: bind `hotrofi open` to a
key yourself.

## Installation

Clone this repository to a place where it can stay (the installation links to it), then in its folder:

    ./hotrofi install

In order, this

1. **checks the packages.** If some are missing, it prints the one command that installs them and asks whether
   to run it with sudo. You can run it yourself instead and start `install` again: sudo is not used then.
   `--no-sudo` never asks; `--no-packages` skips this step, e.g. on another system. The list includes what
   building rofi needs (step 4).
2. **creates `~/.config/hotrofi`** with the settings, leaving files that are there already. `~/.config/rofi` is
   not touched.
3. **links `~/.local/bin/hotrofi`.** (If `hotrofi` is not found afterwards, add `~/.local/bin` to your `PATH`.)
4. **builds three things as you**, into `~/.local/lib/hotrofi`: rofi with hotrofi's two patches (`patches/rofi/`;
   rofi 2.1.0 downloaded from GitHub at a pinned commit, for Wayland only, so the box opens on the screen that
   is active at the key; [why](_docs/design/001-patched-rofi.md)), the plugin for the lists (`plugin/hotrofi.c`),
   and [rofi-calc](https://github.com/svenstaro/rofi-calc), downloaded from GitHub at a pinned commit, unless your
   system has it. rofi is built only when it is missing or the pin or the patches changed since (`install` says
   "patched rofi: already there" otherwise); the other two are then built again for it. `--no-rofi` skips rofi
   and keeps whatever is there (the system's, if none). When the build fails, `install` says so and goes on
   with that rofi, which then opens on the screen that was active when the service started.
5. **takes the Win key and turns KRunner off** (its service is masked for your account and its shortcuts are
   freed). The app menu (Alt+F1) stays. To choose otherwise **before** installing: `./hotrofi config` creates
   the settings; then edit `key` and `krunner` in `~/.config/hotrofi/config.toml`.
6. **starts a systemd user service**, `hotrofi.service`.

Then press Win. `hotrofi doctor` checks everything.

`hotrofi help` lists the commands; `hotrofi help COMMAND` (or `hotrofi COMMAND --help`) explains one, with its
options and examples, and changes nothing. A wrong option or argument changes nothing either (exit status 2).

**Update:** `hotrofi install --ff`. hotrofi runs from this folder, so updating means bringing the folder up to
date and installing again:

- `hotrofi install` first asks the folder's upstream (`git fetch`, at most 30 s, never a password) and, at the
  end, says when it has newer commits that are not in use yet, with their titles, and that `--ff` gets them.
  It also points out files with uncommitted changes (they are in use too). It changes nothing in the folder.
- `hotrofi install --ff` first brings the folder up to date (`git merge --ff-only`), then installs with the code
  it pulled. When that is not possible it says what to solve, installs nothing and changes nothing:
  - **local changes in the way** (uncommitted changes to files the update changes): commit, stash or undo them;
  - **diverged** (the folder has commits of its own that upstream does not): `git rebase` or `git merge` there;
  - **upstream unreachable**, no upstream branch, or not a git checkout: there is nothing to pull from.

  Uncommitted changes to files the update does not touch stay as they are.

Examples:

    hotrofi install                  # install as it is; says "origin/main has 2 newer commit(s), not in use yet"
    hotrofi install --ff             # pull those 2 commits, then install them
    hotrofi install --ff --no-sudo   # the same, never running sudo
    git -C ~/src/hotrofi stash; hotrofi install --ff; git -C ~/src/hotrofi stash pop   # changes in the way

`git pull` followed by `./hotrofi install` still works the same.

**After an update of rofi** that breaks the calculator or the lists: `hotrofi build`.

**Uninstall:** `hotrofi uninstall` stops the service, gives the key and KRunner back, and removes the link and
the plugins. `~/.config/hotrofi` and the packages stay.

## Using it

| Key | |
|---|---|
| Win | open; again: close (Escape too) |
| Enter | start, or switch to the window |
| Shift+Enter | the row's menu (Apps and Windows) |
| Ctrl+Tab, Ctrl+Shift+Tab | next tab, tab before; your text stays |
| Ctrl+Enter | send the text on as typed, even if a row matches |
| Alt+1 | Projects: a terminal there. Files: the folder |

In **Apps**, text that matches nothing goes on:

| Type            | Enter does                                             |
|-----------------|--------------------------------------------------------|
| `2+2`, `= 2+2`  | opens the calculator with it                           |
| `20 EUR to USD` | the same: units, currencies, whatever qalc understands |
| `g rust books`  | searches the web; the engines are in `config.toml`     |
| `p hotrofi`      | opens the module with that keyword, text already typed |

### Modules

| Keyword | Module       | Tab | |
|---------|--------------|-----|---|
| `win`   | Windows      | yes | Enter switches |
| `p`     | Projects     | yes | git repositories in the folders you name |
| `r`     | Recent files | yes | |
| `f`     | Files        | yes | by name, from plocate's index: type words, then Enter |
| `s`     | Settings     | yes | KDE's settings pages |
| `=`     | Calculator   |     | live; Ctrl+Enter copies the result, Enter keeps it in the history |
| `web`   | Web search   |     | pick an engine, then type |
| `ssh`   | SSH          |     | hosts from your ssh configuration |
| `pw`    | Power        |     | lock, sleep, log out, restart, shut down; asks before the last three |

They are also rows at the end of Apps. `hotrofi list` shows them, yours included. `hotrofi open MODULE [TEXT]`
opens one directly, e.g. from a shortcut of your own.

### Hide, put last, close

![The menu of a window](docs/menu.png)

Shift+Enter opens a row's menu. **Put last** keeps a program below everything else that matches, however often
you use it. **Hide** takes it off the list; type `hidden` to see what is hidden and get it back. A program also
has **Forget how often I used it**. For windows, both apply to all windows of that app. Helper windows that
apps keep out of the taskbar and the switcher are not listed at all.

## Settings

In `~/.config/hotrofi`, made from `defaults/` when missing. The comments inside explain every setting.

| File                    | What                                                                          |
|-------------------------|-------------------------------------------------------------------------------|
| `config.toml`           | the key, KRunner, the screen, tabs, keywords, folders, search engines, terminal |
| `config.rasi`           | rofi's own options: matching, sorting, keys inside the box                    |
| `theme.rasi`, `colors/` | the look; `theme-dot.rasi` is another, with a dot for windows (`@theme` in `config.rasi`) |
| `rules.toml`            | what is hidden or put last; written by the Shift+Enter menu                   |
| `modules/`              | your own modules; one named like hotrofi's replaces it                         |

Changes apply when you save, the key included. A mistake in `config.toml` or `rules.toml` shows as a
notification, and the settings from before stay in force. New settings of later versions are in
`defaults/config.toml`; those missing in your file have their defaults.

### Your own modules

`hotrofi new NAME` writes a working example into `~/.config/hotrofi/modules`. It is in the box at once. A module
is any executable that speaks [rofi's script protocol](https://davatorium.github.io/rofi/current/rofi-script.5/):
it prints rows, and is called again with the one you chose. Its first lines say how it is listed:

    # DESC: shown in the box
    # ICON: icon name
    # KEY: keyword
    # LAUNCH: self        it starts rofi itself, and gets --launch TEXT
    # HIDDEN: not listed

For bash, `. "$HOTROFI_LIB"` gives the settings as variables and these helpers (`lib/module.sh`): `row`, `opt`,
`say`, `bg` and `need`.

## When something does not work

    hotrofi doctor
    journalctl --user -u hotrofi

| | |
|---|---|
| Win does nothing | Is the service running (`doctor`)? Has something else taken the key? `hotrofi install` takes it again. |
| A change has no effect | A mistake in the file: see the notification, or `doctor`. |
| No windows in Apps, or an empty calculator | rofi was updated: `hotrofi build`. |
| The box opens on the wrong screen | Is the patched rofi built (`doctor`)? `hotrofi install` builds it again (see its log, `~/.cache/hotrofi/rofi.log`). |
| A program is not listed | Is it hidden (type `hidden`)? Its `.desktop` file may say `NoDisplay`. |

## What it does to your system

It runs with your rights only; sudo is used for the packages, after asking. It sends nothing anywhere, except the
web searches you make, rofi-calc's and rofi's downloads while installing, and the
exchange rates qalc may fetch. It does not index your files: Files uses plocate's index. Outside the repository it
writes to `~/.config/hotrofi`, `~/.config/systemd/user`, `~/.local/bin/hotrofi`, `~/.local/lib/hotrofi`,
`~/.local/state/hotrofi`, `~/.cache/hotrofi` (with a list of settings pages beside it), `$XDG_RUNTIME_DIR/hotrofi`
and KDE's shortcuts.

## How it works

- **A loaded rofi always waits, invisible** (`bin/hotrofid`, about 25 MB together). rofi has no such mode: it
  loads its tabs from left to right, then draws. The last one does not answer until the key is pressed, so all
  is loaded by then. KWin tells hotrofid about the key over D-Bus, so no program starts. The waiting rofi is
  replaced when programs, settings or screens change, and after sleep. Without the service, `hotrofi open`
  starts an ordinary rofi.
- **The screen**: rofi takes its screen when it starts, long before the key. A KWin script
  (`system/kwin-screens.js`) tells hotrofid where the focused window and the mouse are, and the waiting rofi is
  replaced when the screen it should open on changes (`screen` in `config.toml`).
- **With the patched rofi** (`hotrofi install` builds it; `hotrofi build rofi` forces it), hotrofi runs a rofi with two patches of its own (`patches/rofi/`): it loads
  everything, waits for a signal instead of the last tab, and makes its window only then, so KWin puts the box on
  its active screen at the key. It is replaced only when that is not the screen `screen` asks for: with
  `"mouse"`, unless KDE's "Active screen follows mouse" is on.
- **Windows** come from KWin's D-Bus service for KRunner, as KWin has no protocol for rofi's own window mode.
  They are known only when the key is pressed, and rofi cannot change a loaded script's rows. So Apps and
  Windows are a plugin (`plugin/hotrofi.c`) that reads them when rofi counts its rows to draw. Programs come
  from rofi's own list; the plugin only orders and filters it. Without the plugin there is a slower Windows tab.
- **The service** starts after `graphical-session.target`: KDE reaches that only once KWin and the desktop are
  up and `WAYLAND_DISPLAY` is set. Should the shortcut service appear later or restart, hotrofid registers the
  key then; a rofi that cannot start is tried again.
- **Programs you start get a scope of their own**: stopping the service does not close them, and its memory
  rules are not theirs. (rofi 2 needs `gio-launch: false` for that, or it ignores `run-command`.)
- **rofi-calc's `-calc-command` is not used.** It passes results through a double-quoted shell, which turns
  `$21.60` into `1.60`. The `calc` module copies what rofi-calc prints.

## Development

| | |
|---|---|
| `hotrofi`          | the command |
| `bin/`            | `hotrofid` (the service), `hotrofi_conf.py` (settings), `hotrofi-open`, `hotrofi-tab` |
| `plugin/`         | the lists, as a rofi plugin in C |
| `modules/`, `lib/` | the modules and their helpers; `lib/upstream.sh`: `install` and `install --ff` (the same in gmail-sync and gcalendar-sync: change them together) |
| `system/`         | packages per system, the key in KDE, the service |
| `defaults/`       | the settings as installed |
| `patches/rofi/`   | two patches to rofi, built by `hotrofi install` (or `hotrofi build rofi`) into `~/.local/lib/hotrofi/rofi`; hotrofi runs that rofi when it is there ([why](_docs/design/001-patched-rofi.md)) |

Tests: `tests/run` (a few seconds, no rofi needed); `tests/windows` (D-Bus); `tests/kwin` (the key and the
service against a real KWin without a screen, about two minutes; needs rofi and Plasma); `tests/rofi` (`hotrofi build
rofi` and its patches against a real KWin with two screens, about a minute; downloads rofi). None touches your
settings. Issues and pull requests are welcome; please run `tests/run` first.

## License

[MIT](LICENSE). Copyright (c) 2026 Gennady Uraltsev.

hotrofi builds on [rofi](https://github.com/davatorium/rofi) by Qball Cow (Dave Davenport) and Sean Pringle,
[rofi-calc](https://github.com/svenstaro/rofi-calc) by Sven-Hendrik Haase, and
[qalc](https://github.com/Qalculate/libqalculate). None of them is part of this repository; their licenses are in
[THIRD-PARTY-LICENSES.md](THIRD-PARTY-LICENSES.md). hotrofi is an independent project, not affiliated with rofi or KDE.
