#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Arch packages rofi-calc, so only rofi with hotrofi's patches is built (hotrofi install; Wayland only, so no X11 libraries).
# The last line is what that needs; Arch's packages carry their headers.
pkgs=(rofi rofi-calc libqalculate wl-clipboard plocate python-gobject gcc pkgconf
      git meson ninja bison flex glib2 cairo pango gdk-pixbuf2 libxkbcommon wayland wayland-protocols)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do pacman -Q "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "pacman -S --needed ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec pacman -S --needed "${missing[@]}"      # asks before it installs
