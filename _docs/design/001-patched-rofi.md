# 001: hotrofi can build a rofi with two patches of its own

Status: accepted, 2026-12-02; install builds it since 2026-12-04.

## What we decided

- `patches/rofi/` holds two patches against rofi 2.1.0, applied in order:
  - `1-wayland-late-surface.patch` adds `-wayland-late-surface`: on Wayland, rofi creates its window only once its
    modes are loaded, just before it first draws. Without `-m`, the compositor then picks the screen at that moment.
  - `2-wait-for-signal.patch` adds `-wait-for-signal`: with `-show`, rofi loads its modes, then waits for `SIGUSR1`
    before it shows anything.
- Without their options, the patched rofi behaves as rofi 2.1.0. The new setting is the last field of rofi's
  `Settings`, so plugins built against rofi 2.1.0's headers keep their layout.
- `hotrofi build rofi` downloads rofi at a pinned commit (`ROFI_TAG`, `ROFI_COMMIT` in `hotrofi`), applies the
  patches and installs the result into `~/.local/lib/hotrofi/rofi`, then builds the plugins again for it. It builds
  rofi for Wayland only (`-Dxcb=disabled -Dimdkit=false`), so the build needs no X11 libraries; in an X11 session
  (`XDG_SESSION_TYPE=x11`) hotrofi runs the system's rofi instead.
- `hotrofi install` does it by default, before rofi-calc and the list plugin, which are built against the headers of
  the rofi that runs them. A stamp (`~/.local/lib/hotrofi/rofi/.hotrofi-build`: the pinned commit and a hash of the
  patches) says what the installed one was built from; `install` builds again only when it is missing or differs,
  and then builds rofi-calc and the plugin again too. `install --no-rofi` skips it. A build that fails does not
  stop `install`: it warns and goes on with the rofi that is there.
- The package lists in `system/` include the build's dependencies, so a normal `install` can build it. They stay
  when `--no-rofi` is given.
- When that rofi is there, hotrofi runs it everywhere (`rofi_bin`). hotrofid starts the waiting one with both
  options and no gate, and shows it with `SIGUSR1` once it has written its pid file. Without the list plugin, the
  windows only come through the gate, so hotrofid keeps the gate and the options off.
- KWin places the box on its active screen. When `screen` asks for another one (`"mouse"` without KDE's "Active
  screen follows mouse", or a fixed name), hotrofid starts the waiting rofi with `-m` for it, at once when the KWin
  script reports a change, or at the key if that comes first.

## Why now

On Wayland, rofi takes its screen when it creates its window, at startup. hotrofid starts the waiting rofi long
before the key, so the box opens on the screen that was active then. hotrofi also holds that rofi with a gate: a
tab whose list only comes when the key is pressed.

- With both patches, the compositor places the box when the key is pressed, on any compositor, and `SIGUSR1`
  replaces the gate.
- A KWin script that reports the screens, with the waiting rofi replaced when the screen changes: works with
  rofi as packaged, but only in KDE, and the first key after a change of screen waits for a new rofi.
- A KWin script that moves the box when it appears: works for a shown box in KWin, but the layer-shell protocol
  does not allow it, the waiting rofi has no window to move, and screens of different sizes are untested.
- rofi upstream: the right home for both patches, but they reach a distribution only after a rofi release.

## What we are not deciding

- Whether the patches are proposed to rofi upstream.

## What would make us revisit this

- A rofi release with both options, or with equivalents: hotrofi then uses it and drops `patches/rofi/`.
- A new rofi in the distribution whose plugin interface differs from 2.1.0: the plugins and the patched rofi
  must then be built against the same headers.
