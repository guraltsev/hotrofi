#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Arch packages rofi-calc, so nothing is built.
pkgs=(rofi rofi-calc libqalculate wl-clipboard plocate python-gobject gcc pkgconf)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do pacman -Q "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "pacman -S --needed ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec pacman -S --needed "${missing[@]}"      # asks before it installs
