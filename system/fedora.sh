#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Fedora packages. No option: install what is missing (as root).
# rofi-calc is not packaged: the third line is what building it needs.
# The fourth is what building rofi with hotrofi's patches needs (hotrofi install; Wayland only, so no X11 libraries).
pkgs=(rofi qalculate wl-clipboard plocate python3-gobject git-core gcc meson pkgconf-pkg-config
      rofi-devel cairo-devel glib2-devel
      ninja-build bison flex pango-devel gdk-pixbuf2-devel libxkbcommon-devel wayland-devel wayland-protocols-devel)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do rpm -q "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "dnf install ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec dnf install "${missing[@]}"      # asks before it installs
