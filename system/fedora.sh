#!/bin/bash
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
# Fedora packages. No option: install what is missing (as root).
# rofi-calc is not packaged: the last line is what building it needs.
pkgs=(rofi qalculate wl-clipboard plocate python3-gobject git-core gcc meson pkgconf-pkg-config
      rofi-devel cairo-devel glib2-devel)
# --missing (as anyone): the packages that are missing.  --command: what would run as root.
missing=()
for p in "${pkgs[@]}"; do rpm -q "$p" >/dev/null 2>&1 || missing+=("$p"); done
case ${1-} in
    --missing) echo "${missing[*]}"; exit ;;
    --command) echo "dnf install ${missing[*]}"; exit ;;
esac
(( ${#missing[@]} )) || exit 0
exec dnf install "${missing[@]}"      # asks before it installs
