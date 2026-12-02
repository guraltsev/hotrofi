// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Gennady Uraltsev
// A KWin script: tells hotrofid on which screen the focused window is, and on which the mouse, each time one of
// them changes. hotrofid loads it, with HOTROFID replaced by its own name on the session bus.
// Wayland gives programs no way to ask this, and rofi takes its screen when it starts, long before the key.

var sent = "";

function name(output) {
    return output ? output.name : "";
}

function report() {
    var w = workspace.activeWindow;
    var now = [w ? name(w.output) : "", name(workspace.screenAt(workspace.cursorPos))];
    if (now.join("\n") === sent) {
        return;
    }
    sent = now.join("\n");
    callDBus("HOTROFID", "/hotrofid", "org.hotrofi.Daemon", "Screens", now[0], now[1]);
}

// the focused window moves to another screen without another window being focused
var watched = null;
workspace.windowActivated.connect(function (w) {
    try {
        watched.outputChanged.disconnect(report);
    } catch (e) {
        // none yet, or it was closed
    }
    watched = w;
    if (w) {
        w.outputChanged.connect(report);
    }
    report();
});
workspace.cursorPosChanged.connect(report);
workspace.screensChanged.connect(report);
if (workspace.activeWindow) {
    watched = workspace.activeWindow;
    watched.outputChanged.connect(report);
}
report();
