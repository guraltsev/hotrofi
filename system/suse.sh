#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# openSUSE packages rofi-calc, so only rofi with hotrofi's patches is built (hotrofi install; Wayland only, so no X11 libraries).
# The last line is what that needs.
pkgs=(rofi rofi-calc qalculate wl-clipboard plocate python3-gobject gcc pkgconf rofi-devel glib2-devel cairo-devel
      git-core meson ninja bison flex pango-devel gdk-pixbuf-devel libxkbcommon-devel wayland-devel wayland-protocols-devel)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do rpm -q "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "zypper install ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec zypper install "${missing[@]}"      # asks before it installs
