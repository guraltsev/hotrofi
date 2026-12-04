#!/usr/bin/python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
"""hotrofi_conf.py: what config.toml says, over the defaults (defaults/config.toml).
    files          create the files missing in ~/.config/hotrofi
    check          report mistakes
    shell          everything as shell variables, for lib/module.sh
    get NAME       one setting
    rofi-bin       the rofi that hotrofi runs
    rule programs|windows NAME hide|last|show    change rules.toml
    rofi           an ordinary rofi with the tabs (without hotrofid)
Also imported by hotrofid and kde-key.
"""
import json, os, shlex, shutil, subprocess, sys, tomllib

REPO = os.path.dirname(os.path.dirname(os.path.realpath(__file__)))
HOME = os.path.expanduser("~")
CONF = os.path.join(os.environ.get("XDG_CONFIG_HOME") or HOME + "/.config", "hotrofi")
DEFAULTS = os.path.join(REPO, "defaults")
STATE = os.path.join(os.environ.get("XDG_STATE_HOME") or HOME + "/.local/state", "hotrofi")
RUN = os.path.join(os.environ.get("XDG_RUNTIME_DIR") or f"/run/user/{os.getuid()}", "hotrofi")
TABLES = ("tab_names", "keywords", "engines")           # any name may be in these


class Bad(Exception):
    pass


def files():
    """Copy the defaults that are not there. Returns the new files."""
    new = []
    for d, _, names in os.walk(DEFAULTS):
        to = os.path.join(CONF, os.path.relpath(d, DEFAULTS))
        os.makedirs(to, exist_ok=True)
        for n in names:
            f = os.path.normpath(os.path.join(to, n))
            if not os.path.lexists(f):
                shutil.copyfile(os.path.join(d, n), f)
                new.append(f)
    os.makedirs(os.path.join(CONF, "modules"), exist_ok=True)
    return new


def merge(base, mine, where=""):
    out = dict(base)
    for k, v in mine.items():
        name = where + k
        if k not in base and where.rstrip(".") not in TABLES:
            raise Bad(f"unknown setting: {name}")
        old = base.get(k, "")
        if k == "engines":
            for e, d in v.items() if isinstance(v, dict) else [("", 0)]:
                if not (isinstance(d, dict) and set(d) == {"name", "url"} and all(isinstance(x, str) for x in d.values())):
                    raise Bad(f"{name}.{e}: needs a name and a url, both text")
            out[k] = v
        elif type(v) is not type(old):
            want = {str: 'text in "quotes"', bool: "true or false", int: "a whole number", list: "a list in [brackets]", dict: f"a section, [{name}]"}
            raise Bad(f"{name}: should be {want[type(old)]}")
        elif isinstance(v, list) and not all(isinstance(x, str) for x in v):
            raise Bad(f"{name}: every item should be text in \"quotes\"")
        else:
            out[k] = merge(old, v, name + ".") if isinstance(v, dict) else v
    return out


def module(name):
    """Yours before ours."""
    for d in (CONF, REPO):
        f = os.path.join(d, "modules", name)
        if os.access(f, os.X_OK) and os.path.isfile(f):
            return f


def header(f, what):
    with open(f, errors="replace") as h:
        for _, line in zip(range(20), h):
            if line.startswith(f"# {what}"):
                return line.partition(":")[2].strip() or "yes"
    return ""


def load():
    try:
        return _load()
    except Bad as e:
        raise Bad(str(e) if str(e).startswith("config.toml: ") else f"config.toml: {e}")


def _load():
    with open(DEFAULTS + "/config.toml", "rb") as f:
        base = tomllib.load(f)
    try:
        with open(CONF + "/config.toml", "rb") as f:
            c = merge(base, tomllib.load(f))
    except FileNotFoundError:
        c = base
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e:
        raise Bad(f"config.toml: {e}")
    if c["krunner"] not in ("on", "off"):
        raise Bad('krunner: should be "on" or "off"')
    if not c["screen"].strip():
        raise Bad('screen: should be "window", "mouse" or the name of a screen')
    if c["apps"]["windows"] not in ("first", "last", "off"):
        raise Bad('apps.windows: should be "first", "last" or "off"')
    if not c["tabs"] or len(set(c["tabs"])) != len(c["tabs"]):
        raise Bad("tabs: at least one, each only once")
    for t in c["tabs"]:
        f = "/" not in t and module(t)
        if t != "apps" and (not f or t in c["modules"]["disabled"]):
            raise Bad(f'tabs: there is no module "{t}" (hotrofi list)')
        if f and t not in ("apps", "files") and header(f, "LAUNCH"):
            raise Bad(f'tabs: "{t}" opens a box of its own and cannot be a tab')
    if c["tabs"] == ["windows"]:
        raise Bad("tabs: windows needs another tab next to it")
    for k, v in c["tab_names"].items():
        if set(v) & set(",:"):
            raise Bad(f"tab_names.{k}: no commas or colons")
    if c["web"]["default"] not in c["web"]["engines"]:
        raise Bad(f'web.default: there is no engine "{c["web"]["default"]}"')
    if c["key"]:
        code(c["key"])
    return c


MODS = {"meta": 0x10000000, "ctrl": 0x04000000, "alt": 0x08000000, "shift": 0x02000000}
NAMED = {"space": 0x20, "tab": 0x01000001, "return": 0x01000004}


def code(key):
    """Qt's number for a key."""
    if key.lower() == "meta":
        return 0x01000022                                   # Win alone
    *mods, last = key.lower().split("+")
    n = NAMED.get(last) or (0x01000030 + int(last[1:]) - 1 if last[:1] == "f" and last[1:].isdigit() and 1 <= int(last[1:]) <= 35
                            else ord(last.upper()) if len(last) == 1 else None)
    if n is None or any(m not in MODS for m in mods):
        raise Bad(f'key: cannot read "{key}"; examples: Meta, Meta+Space, Ctrl+Alt+R, F9')
    return n + sum(MODS[m] for m in mods)


def label(c, t):
    return c["tab_names"].get(t) or t.capitalize()


PLUGINS = os.environ.get("ROFI_PLUGIN_PATH") or HOME + "/.local/lib/hotrofi"
PATCHED = PLUGINS + "/rofi/bin/rofi"                    # hotrofi build rofi
_plugin = (None, False)


def rofi_bin():
    """The rofi that hotrofi runs: the one hotrofi build rofi made, if it is there, else the system's.
    That one is built for Wayland only, so an X11 session keeps the system's."""
    if os.environ.get("XDG_SESSION_TYPE") == "x11":
        return "rofi"
    return PATCHED if os.access(PATCHED, os.X_OK) else "rofi"


def plugin():
    """Does rofi load plugin/hotrofi.c? Not after a rofi with another plugin interface, until hotrofi build.
    Asked again only when rofi or the plugin changed."""
    global _plugin
    try:
        now = [os.stat(f).st_mtime_ns for f in (PLUGINS + "/libhotrofi-apps.so", PLUGINS + "/libhotrofi-windows.so", shutil.which(rofi_bin()) or "")]
    except OSError:
        return False
    if _plugin[0] != now:
        r = subprocess.run([rofi_bin(), "-help"], capture_output=True, stdin=subprocess.DEVNULL, env=environ())
        _plugin = (now, b"hotrofi-windows" in r.stdout and b"hotrofi-apps" in r.stdout)
    return _plugin[1]


def gate(c):
    """The part at which a waiting rofi stops loading: the last one, as rofi loads them from left to right
    and what comes after takes some ms each. Not windows: the plugin only has them later. Without the
    plugin, windows itself, which then can only be listed after the key."""
    tabs = c["tabs"]
    if "windows" in tabs and not plugin():
        return "windows"
    last = [t for t in tabs if t != "windows"]
    return "hub" if last[-1] == "apps" else last[-1]        # hub: the last part of Apps


def rofi(c):
    """The command of the box."""
    q = shlex.quote
    tab = lambda t: q(os.path.join(REPO, "bin/hotrofi-tab")) + " " + q(t)
    win = plugin()
    parts = ["drun", f"hub:{tab('hub')}"]
    combi = ",".join([f"go:{tab('go')}", *parts])           # go first: it gets what matches nothing
    own = {"apps": "hotrofi-apps", "windows": "hotrofi-windows"} if win else {"apps": "combi"}
    name = lambda t: own.get(t) or label(c, t)
    modes = ",".join(own[t] if t in own else f"{name(t)}:{tab(t)}" for t in c["tabs"])
    return [*common(c), "-modes", modes, "-combi-modes", combi, "-display-combi", label(c, "apps"),
            *(["-display-hotrofi-windows", label(c, "windows"), "-display-hotrofi-apps", label(c, "apps")] if win else []), "-show", name(c["tabs"][0])]


def common(c):
    # programs get a scope of their own: not part of hotrofid's service (its memory, its end)
    scope = "systemd-run --user --scope --quiet --collect --slice=app.slice -- " if os.path.isdir("/run/systemd/system") else ""
    return [rofi_bin(), "-config", CONF + "/config.rasi", "-terminal", c["programs"]["terminal"],
            "-theme-str", "configuration { drun { gio-launch: false; } }",    # else rofi 2 ignores run-command
            "-run-command", scope + "{cmd}", "-run-shell-command", scope + "{terminal} -e {cmd}"]


def rules():
    """{"programs": {name: "hide" or "last"}, "windows": {...}}"""
    r = {"programs": {}, "windows": {}}
    try:
        with open(CONF + "/rules.toml", "rb") as f:
            new = tomllib.load(f)
    except FileNotFoundError:
        return r
    except (tomllib.TOMLDecodeError, UnicodeDecodeError) as e:
        raise Bad(f"rules.toml: {e}")
    for s, d in new.items():
        if s not in r or not isinstance(d, dict):
            raise Bad(f"rules.toml: {s}: the sections are [programs] and [windows]")
        for k, v in d.items():
            if v not in ("hide", "last"):
                raise Bad(f'rules.toml: {s}: {k}: should be "hide" or "last"')
            if set(k) & set("\n\x1f"):
                raise Bad(f"rules.toml: {s}: no line breaks in names")
        r[s] = d
    return r


def set_rule(section, name, what):
    r = rules()
    r[section].pop(name, None)
    if what != "show":
        r[section][name] = what
    with open(DEFAULTS + "/rules.toml") as f:
        out = f.read().partition("\n[programs]")[0].rstrip() + "\n"
    for s in r:
        out += f"\n[{s}]\n" + "".join(f"{json.dumps(k, ensure_ascii=False)} = {json.dumps(r[s][k])}\n" for k in sorted(r[s], key=str.casefold))
    tomllib.loads(out)
    os.makedirs(CONF, exist_ok=True)
    f = os.path.realpath(CONF + "/rules.toml")
    with open(f + ".new", "w") as new:
        new.write(out)
    os.replace(f + ".new", f)


def environ(c=None):
    """What modules and rofi need."""
    e = dict(os.environ, HOTROFI_WINDOWS=c["apps"]["windows"] if c else "first", HOTROFI=REPO + "/hotrofi", HOTROFI_LIB=REPO + "/lib/module.sh", HOTROFI_REPO=REPO)
    e.setdefault("ROFI_PLUGIN_PATH", PLUGINS)
    return e


def shell(c):
    arr = lambda n, v: f"{n}=({' '.join(map(shlex.quote, v))})"
    tab = lambda n, d: f"declare -gA {n}=({' '.join(f'[{shlex.quote(k)}]={shlex.quote(v)}' for k, v in d.items())})"
    eng = c["web"]["engines"]
    home = lambda p: os.path.expanduser(p)
    return "\n".join([
        arr("ROFI", [*common(c), "-theme-str", "mode-switcher { enabled: false; }"]),       # one module: no tabs
        f"TERMINAL={shlex.quote(c['programs']['terminal'])}", f"SHOW_MODULES={int(c['apps']['show_modules'])}",
        arr("DISABLED", c["modules"]["disabled"]), tab("KEYWORDS", c["keywords"]),
        arr("PROJECT_DIRS", map(home, c["projects"]["folders"])), f"PROJECT_DEPTH={c['projects']['depth']}",
        f"FILE_ROWS={c['files']['rows']}", f"RECENT_ROWS={c['recent']['rows']}", arr("QALC_OPTIONS", c["calculator"]["options"]),
        f"WEB_DEFAULT={shlex.quote(c['web']['default'])}", arr("WEB_KEYS", eng),
        tab("WEB_NAME", {k: v["name"] for k, v in eng.items()}), tab("WEB_URL", {k: v["url"] for k, v in eng.items()})]) + "\n"


def main(a):
    if a == ["plugin"]:
        sys.exit(not plugin())
    if a == ["rofi-bin"]:
        return print(rofi_bin())
    if a[:1] == ["rule"] and len(a) == 4 and a[1] in ("programs", "windows") and a[3] in ("hide", "last", "show"):
        try:
            return set_rule(*a[1:])
        except Bad as e:
            sys.exit(str(e))
    if a == ["files"]:
        for f in files():
            print("created", f)
        return
    try:
        c = load()
        if a == ["check"]:
            rules()
    except Bad as e:
        if a == ["check"]:
            sys.exit(f"{CONF}: {e}")
        print(f"hotrofi: {CONF}: {e}; using the defaults", file=sys.stderr)
        with open(DEFAULTS + "/config.toml", "rb") as f:
            c = tomllib.load(f)
    if a == ["shell"]:
        sys.stdout.write(shell(c))
    elif a == ["rofi"]:
        files()
        os.execvpe(rofi_bin(), rofi(c), environ(c))
    elif a[:1] == ["get"] and len(a) == 2:
        print(c[a[1]])
    elif a != ["check"]:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
