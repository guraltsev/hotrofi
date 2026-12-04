#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Debian, Ubuntu. rofi below 2.0 there runs through XWayland.
# The last line is what building rofi with hotrofi's patches needs (hotrofi install; Wayland only, so no X11 libraries).
pkgs=(rofi qalc wl-clipboard plocate python3-gi git gcc meson pkg-config rofi-dev libcairo2-dev libglib2.0-dev
      ninja-build bison flex libpango1.0-dev libgdk-pixbuf-2.0-dev libxkbcommon-dev libwayland-dev wayland-protocols)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do dpkg -s "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "apt-get install ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec apt-get install "${missing[@]}"      # asks before it installs
