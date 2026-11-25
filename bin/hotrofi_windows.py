#!/usr/bin/python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2026 Gennady Uraltsev
"""The open windows, from KWin. Used by hotrofid and modules/windows."""
from gi.repository import Gio, GLib

_info = {}              # uuid: (class, whether it is a helper window). Asked once for each window


def _call(bus, path, interface, method, *args, timeout):
    return bus.call_sync("org.kde.KWin", path, interface, method, GLib.Variant("(" + "s" * len(args) + ")", args),
                         None, Gio.DBusCallFlags.NO_AUTO_START, timeout, None)


def info(bus, uuid):
    if uuid not in _info:
        try:
            d = _call(bus, "/KWin", "org.kde.KWin", "getWindowInfo", uuid, timeout=100).unpack()[0]
        except GLib.Error:
            return "", False                                # not remembered: asked again
        # What apps and KWin say of windows that are no business of the user's, e.g. Xwayland Video Bridge
        _info[uuid] = (d.get("desktopFile") or d.get("resourceClass") or "", bool(d.get("skipTaskbar") and d.get("skipSwitcher")))
    return _info[uuid]


def windows(bus, timeout):
    """[(title, icon, uuid, class)]. GLib.Error if KWin does not answer."""
    reply = _call(bus, "/WindowsRunner", "org.kde.krunner1", "Match", "", timeout=timeout).get_child_value(0)
    out, seen = [], set()
    for i in range(reply.n_children()):
        # Only these three: the rest holds icons as raw pixels, and unpacking those took seconds
        row = reply.get_child_value(i)
        wid, title, icon = (row.get_child_value(k).get_string() for k in range(3))
        action, _, uuid = wid.partition("_")
        if action != "0" or not uuid.startswith("{") or uuid in seen:
            continue
        seen.add(uuid)
        cls, helper = info(bus, uuid)
        if not helper:
            clean = lambda s: " ".join(s.replace("\0", "").replace("\x1f", "").split())
            out.append((clean(title) or "(untitled)", clean(icon), uuid, clean(cls)))
    for gone in _info.keys() - seen:
        del _info[gone]
    return out
