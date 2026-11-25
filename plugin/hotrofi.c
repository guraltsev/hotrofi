/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Gennady Uraltsev */
/* hotrofi's lists, as rofi modes. Built twice:
 *     -DAPPS      hotrofi-apps: windows, rofi's own programs (drun), and modules in one list
 *     (without)   hotrofi-windows: the windows alone
 * rofi still finds, ranks and starts the programs; here they are put in order, left out or put last
 * (rules.toml), and have a menu (Shift+Enter).
 *
 * Windows: the other rows are complete once loaded. These only come when the key is pressed: hotrofid writes
 * rows/windows, and we read it when rofi counts the rows to draw. So they can stand anywhere, without
 * anything having to load after the key.
 * The files, one per line, US = the character 0x1f:
 *     rows/windows: title US icon US uuid US class        rows/rules: section US name US hide|last
 */
#include <gio/gio.h>
#include <gmodule.h>
#include <string.h>
#include <cairo.h>
#include <rofi/mode.h>
#include <rofi/mode-private.h>
#include <rofi/helper.h>
#include <rofi/rofi-icon-fetcher.h>

G_MODULE_EXPORT Mode mode;
/* exported by rofi, in none of its headers */
Mode *rofi_collect_modes_search(const char *name);
Mode *script_mode_parse_setup(const char *str);

typedef struct { char *title, *icon, *uuid, *class, *text; uint32_t icon_id; } Win;
/* from: a rofi mode; else win. Neither: a rule for something not there now */
typedef struct { Mode *from; Win *win; unsigned int i; char *name; gboolean window; } Row;
typedef struct { const char *id, *icon; char *text; uint32_t icon_id; } Entry;  /* of a menu */
enum view { LIST, HIDDEN, MENU };
typedef struct {
    GPtrArray *wins, *rows, *hidden, *menu;
    GHashTable *rules;                          /* "section US name" -> "hide" or "last" */
    gboolean loaded;
    enum view view, back;
    Row target;                                 /* what the menu is about */
    char *error;
    Mode *go, *drun, *hub;
    uint32_t hidden_icon;
} Data;

/* --- loading --- */
static void win_free(gpointer p) {
    Win *w = p;
    g_free(w->title); g_free(w->icon); g_free(w->uuid); g_free(w->class); g_free(w->text); g_free(w);
}
static void row_free(gpointer p) { g_free(((Row *)p)->name); g_free(p); }
static void entry_free(gpointer p) { g_free(((Entry *)p)->text); g_free(p); }

#ifdef APPS
static const char *part(const char *name) {       /* go and hub, as rofi would run a tab */
    static char *s;
    char *cmd = g_build_filename(g_getenv("HOTROFI_REPO") ? g_getenv("HOTROFI_REPO") : "", "bin", "hotrofi-tab", NULL), *q = g_shell_quote(cmd);
    g_free(s);
    s = g_strconcat(name, ":", q, " ", name, NULL);
    g_free(cmd); g_free(q);
    return s;
}
#endif

static int init(Mode *sw) {
    if (mode_get_private_data(sw)) return TRUE;
    Data *d = g_new0(Data, 1);
    d->wins = g_ptr_array_new_with_free_func(win_free);
    d->rows = g_ptr_array_new_with_free_func(row_free);
    d->hidden = g_ptr_array_new_with_free_func(row_free);
    d->menu = g_ptr_array_new_with_free_func(entry_free);
    d->rules = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    mode_set_private_data(sw, d);
#ifdef APPS
    d->go = script_mode_parse_setup(part("go"));
    d->drun = rofi_collect_modes_search("drun");
    d->hub = script_mode_parse_setup(part("hub"));
    if (!d->go || !d->drun || !d->hub) return FALSE;
    if (!mode_init(d->go) || !mode_init(d->drun) || !mode_init(d->hub)) return FALSE;   /* hub may be the gate: last */
#endif
    return TRUE;
}

static void destroy(Mode *sw) {
    Data *d = mode_get_private_data(sw);
    if (!d) return;
    if (d->go) mode_destroy(d->go);
    if (d->drun) mode_destroy(d->drun);
    if (d->hub) mode_destroy(d->hub);
    g_ptr_array_free(d->wins, TRUE); g_ptr_array_free(d->rows, TRUE);
    g_ptr_array_free(d->hidden, TRUE); g_ptr_array_free(d->menu, TRUE);
    g_hash_table_destroy(d->rules);
    g_free(d->target.name); g_free(d->error); g_free(d);
    mode_set_private_data(sw, NULL);
}

/* Calls f(d, fields) for each line of the file with n fields. FALSE if there is no such file. */
static gboolean each_line(Data *d, const char *name, guint n, void (*f)(Data *, char **)) {
    char *file = g_build_filename(g_get_user_runtime_dir(), "hotrofi", "rows", name, NULL), *all = NULL;
    gboolean ok = g_file_get_contents(file, &all, NULL, NULL);
    if (ok) {
        char **lines = g_strsplit(all, "\n", -1);
        for (char **l = lines; *l; l++) {
            char **v = g_strsplit(*l, "\x1f", n);
            if (g_strv_length(v) == n) f(d, v);
            g_strfreev(v);
        }
        g_strfreev(lines);
    }
    g_free(all); g_free(file);
    return ok;
}
static void add_win(Data *d, char **v) {
    Win *w = g_new0(Win, 1);
    w->title = g_utf8_make_valid(v[0], -1); w->icon = g_strdup(v[1]); w->uuid = g_strdup(v[2]); w->class = g_strdup(v[3]);
    w->text = g_strconcat(w->title, " ", w->icon, " ", w->class, NULL);     /* what typing searches */
    g_ptr_array_add(d->wins, w);
}
static void add_rule(Data *d, char **v) {
    g_hash_table_insert(d->rules, g_strconcat(v[0], "\x1f", v[1], NULL), g_strdup(v[2]));
}

/* --- the list --- */
static const char *rule_of(Data *d, const Row *r) {
    char *key = g_strconcat(r->window ? "windows" : "programs", "\x1f", r->name, NULL);
    const char *v = g_hash_table_lookup(d->rules, key);
    g_free(key);
    return v;
}

static void put(Data *d, GPtrArray *last, Mode *from, Win *w, unsigned int i) {
    Row *r = g_new0(Row, 1);
    r->from = from; r->win = w; r->i = i; r->window = w != NULL;
    r->name = w ? g_strdup(*w->class ? w->class : w->title) : mode_get_completion(from, i);
    if (!r->name) r->name = g_strdup("");
    const char *rule = rule_of(d, r);
    g_ptr_array_add(!rule ? d->rows : g_str_equal(rule, "hide") ? d->hidden : last, r);
}

static void windows(Data *d, GPtrArray *last) {
    for (guint i = 0; i < d->wins->len; i++) put(d, last, NULL, g_ptr_array_index(d->wins, i), i);
}

static void arrange(Data *d) {
    g_ptr_array_set_size(d->rows, 0);
    g_ptr_array_set_size(d->hidden, 0);
    GPtrArray *last = g_ptr_array_new();
#ifdef APPS
    const char *where = g_getenv("HOTROFI_WINDOWS");     /* first, last, off */
    if (!g_strcmp0(where, "first")) windows(d, last);
    for (unsigned int i = 0, n = mode_get_num_entries(d->drun); i < n; i++) put(d, last, d->drun, NULL, i);
    if (!g_strcmp0(where, "last")) windows(d, last);
    for (unsigned int i = 0, n = mode_get_num_entries(d->hub); i < n; i++) put(d, last, d->hub, NULL, i);
#else
    windows(d, last);
#endif
    for (guint i = 0; i < last->len; i++) g_ptr_array_add(d->rows, g_ptr_array_index(last, i));
    g_ptr_array_free(last, TRUE);
    /* hidden, but not there now: a closed window, a removed program */
    GHashTableIter it;
    gpointer key, what;
    g_hash_table_iter_init(&it, d->rules);
    while (g_hash_table_iter_next(&it, &key, &what)) {
        gboolean window = g_str_has_prefix(key, "windows\x1f"), there = FALSE;
        if (!g_str_equal(what, "hide")) continue;
#ifndef APPS
        if (!window) continue;                          /* only windows in the Windows tab */
#endif
        const char *name = strchr(key, 0x1f) + 1;
        for (guint i = 0; i < d->hidden->len && !there; i++) {
            Row *r = g_ptr_array_index(d->hidden, i);
            there = r->window == window && g_str_equal(r->name, name);
        }
        if (there) continue;
        Row *r = g_new0(Row, 1);
        r->window = window;
        r->name = g_strdup(name);
        g_ptr_array_add(d->hidden, r);
    }
}

static unsigned int num_entries(const Mode *sw) {
    Data *d = mode_get_private_data(sw);
    if (!d) return 0;
    /* without hotrofid (no gate) nobody writes the windows: the rest all the same */
    if (!d->loaded && (each_line(d, "windows", 4, add_win) || !g_getenv("HOTROFI_GATE"))) {
        d->loaded = TRUE;
        each_line(d, "rules", 3, add_rule);
        arrange(d);
    }
    if (d->view == MENU) return d->menu->len;
    if (d->view == HIDDEN) return d->hidden->len;
    return d->rows->len + 1;                            /* one more: "Hidden" */
}

static Row *row(Data *d, unsigned int i) {
    if (!d || d->view == MENU) return NULL;
    GPtrArray *a = d->view == HIDDEN ? d->hidden : d->rows;
    return i < a->len ? g_ptr_array_index(a, i) : NULL;
}
static gboolean is_hidden_row(Data *d, unsigned int i) { return d->view == LIST && i == d->rows->len; }
static Entry *entry(Data *d, unsigned int i) { return d->view == MENU && i < d->menu->len ? g_ptr_array_index(d->menu, i) : NULL; }

/* --- the menu --- */
static void add(Data *d, const char *id, const char *icon, const char *text) {
    Entry *e = g_new0(Entry, 1);
    e->id = id; e->icon = icon; e->text = g_strdup(text);
    g_ptr_array_add(d->menu, e);
}

static void open_menu(Data *d, Row *r) {
    const char *rule = rule_of(d, r);
    g_free(d->target.name);
    d->target = *r;
    d->target.name = g_strdup(r->name);
    g_ptr_array_set_size(d->menu, 0);
    if (!r->win && !r->from) ;                          /* not there: only its rule */
    else if (r->win) {
        add(d, "start", "go-jump", "Switch to it");
        add(d, "close", "window-close", "Close it");
    } else add(d, "start", "system-run", "Start");
    const char *of = r->window ? " (all windows of this app)" : "";
    char *t;
    if (rule) { t = g_strconcat(g_str_equal(rule, "hide") ? "Show again" : "No longer put last", of, NULL); add(d, "show", "edit-undo", t); g_free(t); }
    if (!rule || !g_str_equal(rule, "last")) { t = g_strconcat("Put last", of, NULL); add(d, "last", "go-bottom", t); g_free(t); }
    if (!rule || !g_str_equal(rule, "hide")) { t = g_strconcat("Hide", of, NULL); add(d, "hide", "view-hidden", t); g_free(t); }
    if (r->from && r->from == d->drun) add(d, "forget", "edit-clear-history", "Forget how often I used it");
    add(d, "back", "go-previous", "Back");
    d->back = d->view;
    d->view = MENU;
}

static gboolean run(const char *what, const Win *w) {
    GDBusConnection *bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus) return FALSE;
    char *id = g_strconcat(what, "_", w->uuid, NULL);
    GVariant *r = g_dbus_connection_call_sync(bus, "org.kde.KWin", "/WindowsRunner", "org.kde.krunner1", "Run",
        g_variant_new("(ss)", id, ""), NULL, G_DBUS_CALL_FLAGS_NO_AUTO_START, 1000, NULL, NULL);
    gboolean ok = r != NULL;
    if (r) g_variant_unref(r);
    g_free(id);
    g_object_unref(bus);
    return ok;
}

/* Write the rule to rules.toml, then follow it ourselves. */
static void set_rule(Data *d, const char *what) {
    const char *section = d->target.window ? "windows" : "programs";
    char *prog = g_build_filename(g_getenv("HOTROFI_REPO") ? g_getenv("HOTROFI_REPO") : "", "bin", "hotrofi_conf.py", NULL), *err = NULL;
    char *argv[] = {prog, "rule", (char *)section, d->target.name, (char *)what, NULL};
    int status = 1;
    GError *e = NULL;
    if (!g_spawn_sync(NULL, argv, NULL, G_SPAWN_STDOUT_TO_DEV_NULL, NULL, NULL, NULL, &err, &status, &e) || status) {
        d->error = g_strdup(e ? e->message : err && *err ? g_strchomp(err) : "rules.toml could not be changed");
        g_clear_error(&e);
    } else {
        char *key = g_strconcat(section, "\x1f", d->target.name, NULL);
        if (g_str_equal(what, "show")) { g_hash_table_remove(d->rules, key); g_free(key); }
        else g_hash_table_insert(d->rules, key, g_strdup(what));
        arrange(d);
    }
    g_free(err); g_free(prog);
}

static ModeMode start(Data *d, Row *r, int ret, char **input) {
    if (r->from) return mode_result(r->from, ret, input, r->i);
    run("0", r->win);
    return MODE_EXIT;
}

static ModeMode menu_result(Data *d, Entry *e) {
    const char *id = e->id;
    char *none = g_strdup("");
    ModeMode m = RESET_DIALOG;
    if (g_str_equal(id, "start")) {
        m = start(d, &d->target, MENU_OK, &none);
        g_free(none);
        return m;
    }
    d->view = d->back;
    if (g_str_equal(id, "close")) {
        if (run("1", d->target.win)) {
            g_ptr_array_remove(d->wins, d->target.win);
            arrange(d);
        } else d->error = g_strdup("KWin did not answer");
    } else if (g_str_equal(id, "forget")) {
        mode_result(d->drun, MENU_ENTRY_DELETE, &none, d->target.i);
        arrange(d);
    } else if (!g_str_equal(id, "back")) set_rule(d, id);
    if (d->view == HIDDEN && !d->hidden->len) d->view = LIST;
    g_free(none);
    return m;
}

/* --- what rofi calls --- */
static ModeMode result(Mode *sw, int ret, char **input, unsigned int i) {
    Data *d = mode_get_private_data(sw);
    if (ret & (MENU_NEXT | MENU_PREVIOUS | MENU_QUICK_SWITCH)) d->view = LIST;
    if (ret & MENU_NEXT) return NEXT_DIALOG;
    if (ret & MENU_PREVIOUS) return PREVIOUS_DIALOG;
    if (ret & MENU_QUICK_SWITCH) return ret & MENU_LOWER_MASK;
    if (ret & MENU_CANCEL) return MODE_EXIT;
    g_clear_pointer(&d->error, g_free);
    if (ret & MENU_CUSTOM_INPUT) {
        if (d->view == LIST && d->go && !(ret & MENU_CUSTOM_ACTION)) return mode_result(d->go, ret, input, i);
        if (d->view == HIDDEN && !d->hidden->len) { d->view = LIST; return RESET_DIALOG; }
        return RELOAD_DIALOG;
    }
    if (!(ret & MENU_OK)) return RELOAD_DIALOG;         /* Shift+Delete too: it meant two things */
    Entry *e = entry(d, i);
    if (e) return menu_result(d, e);
    if (is_hidden_row(d, i)) { d->view = HIDDEN; return RESET_DIALOG; }
    Row *r = row(d, i);
    if (!r) return RELOAD_DIALOG;
    if (ret & MENU_CUSTOM_ACTION || d->view == HIDDEN) { open_menu(d, r); return RESET_DIALOG; }
    return start(d, r, ret, input);
}

static int match(const Mode *sw, rofi_int_matcher **tokens, unsigned int i) {
    Data *d = mode_get_private_data(sw);
    Entry *e = entry(d, i);
    if (e) return helper_token_match(tokens, e->text);
    if (is_hidden_row(d, i)) return helper_token_match(tokens, "Hidden");
    Row *r = row(d, i);
    if (!r) return 0;
    return r->from ? mode_token_match(r->from, tokens, r->i) : helper_token_match(tokens, r->win ? r->win->text : r->name);
}

static char *display(const Mode *sw, unsigned int i, int *state, GList **attrs, int get_entry) {
    Data *d = mode_get_private_data(sw);
    Entry *e = entry(d, i);
    Row *r = row(d, i);
    if (r && r->from) return mode_get_display_value(r->from, r->i, state, attrs, get_entry);
#ifdef APPS
    if (r && r->win) *state |= 2;                       /* rofi's "active": theme.rasi marks windows with it */
#endif
    if (!get_entry) return NULL;
    if (e) return g_strdup(e->text);
    if (is_hidden_row(d, i)) return g_strdup_printf("Hidden (%u)", d->hidden->len);
    return g_strdup(!r ? "" : r->win ? r->win->title : r->name);
}

static cairo_surface_t *icon(const Mode *sw, unsigned int i, unsigned int height) {
    Data *d = mode_get_private_data(sw);
    Entry *e = entry(d, i);
    Row *r = row(d, i);
    uint32_t *id;
    const char *name;
    if (r && r->from) return mode_get_icon(r->from, r->i, height);
    if (e) { id = &e->icon_id; name = e->icon; }
    else if (r && r->win) { id = &r->win->icon_id; name = *r->win->icon ? r->win->icon : "application-x-executable"; }
    else if (is_hidden_row(d, i)) { id = &d->hidden_icon; name = "view-hidden"; }
    else return NULL;
    if (!*id) *id = rofi_icon_fetcher_query(name, height);
    return rofi_icon_fetcher_get(*id);
}

static char *completion(const Mode *sw, unsigned int i) {
    Data *d = mode_get_private_data(sw);
    Row *r = row(d, i);
    if (r && r->from) return mode_get_completion(r->from, r->i);
    return g_strdup(!r ? "" : r->win ? r->win->title : r->name);
}

static char *message(const Mode *sw) {
    Data *d = mode_get_private_data(sw);
    if (!d) return NULL;
    if (d->error) return g_markup_escape_text(d->error, -1);
    if (d->view == MENU) return g_markup_escape_text(d->target.win ? d->target.win->title : d->target.name, -1);
    if (d->view == HIDDEN) return g_strdup(d->hidden->len ? "Hidden. Enter: what to do with it" : "Nothing is hidden. Enter: back");
    return NULL;
}

Mode mode = {
    .abi_version = ABI_VERSION,
#ifdef APPS
    .name = "hotrofi-apps", .cfg_name_key = "display-hotrofi-apps",
#else
    .name = "hotrofi-windows", .cfg_name_key = "display-hotrofi-windows",
#endif
    ._init = init, ._destroy = destroy, ._get_num_entries = num_entries, ._result = result, ._token_match = match,
    ._get_display_value = display, ._get_icon = icon, ._get_completion = completion, ._get_message = message,
    .type = MODE_TYPE_SWITCHER,
};
