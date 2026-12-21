// mu_window.c - the My Units window (home page entry "My Units", PLAN_V13 R4 / owner 2026-10-15: "I just don't
// understand how the my units thing is supposed to work"). One window: the units and teams of the My Units library
// (myunits.h; the library file, never a save), Compact Plus cards, "Add from wiki link" in ONE click (mu_link.h: the
// clipboard is read; only without a link a box asks to paste), short links, tick units -> "Save as team", Rename,
// Delete, and "New unit" / "Edit" when the Unit Builder is in the build (cm_builder_open).
// Owner 2026-10-25: "Delete team" asks each time ("Team and units" / "Team only"); "World units" under the teams lists
// the player's worlds (game saves and modded saves in one list, no group headings, as Load Campaign) with the newest
// save's units read only, and a snapshot copies ticked ones into My Units with their source (mu_worlds.h).
// Custom units stay out of regular saves: this window only edits the library file; Bring Units hands out copies. Saves
// are only read.
#include "mu_ui.h"
#include "mu_link.h"
#include "myunits.h"
#include "pvp_build.h"
#include "mu_save.h"
#include "mu_worlds.h"
#include "wk_export.h"
#include "mu_export.h"
#include "cm_home.h"
#include "cm_il.h"
#include "cm_win.h"
#include "tf_worlds.h"
#include "i18n/ds_i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* the Unit Builder's door (lane builder, PLAN_V13 section 4); absent = "New unit" / "Edit" hidden */
int mu_builder_present(void) { return cm_builder_open != NULL; }

static const DSLUi *U;
#define NMAX 400
#define WMAX 64                       /* worlds in the left list */
static struct {
    int open;
    int box_on;
    DSLObj box_add, box_cancel, b_rename_ok, b_rename_cancel;
    DSLObj win, status, box, box_field, rename_row, rename_field, left, right, bottom, pager;
    DSLObj b_add, b_new, b_close, b_team, b_rename, b_edit, b_delete, b_renteam, b_delteam, b_snap, b_export, t_pub, b_prev, b_next, t_sel, t_page;
    DSLObj team_btn[64]; int nteam_btn; DSLObj all_btn; char team_txt[64][300];   /* team rows and their texts (tests) */
    float bar_x0, bar_room, bar_w[6]; DSLObj bar_b[6]; int bar_n;   /* the bottom bar's library buttons (layout_bottom) */
    int ren_team, ren_on; char ren_tid[17];   /* the name box renames: 0 the ticked unit, 1 the team ren_tid (selected when opened); ren_on = it shows */
    DSLObj tick[16], card[16], note[16]; char card_id[16][17]; char card_guid[16][40]; char card_teams[16][400]; int ncard;
    float w, h, rx, ry, rw, rh, lw, lh, scale;
    jv *lib; char err[400];
    int sel_team;                     /* -1 = All units */
    char ids[NMAX][17]; int nids;     /* the list shown (all units or the team's) */
    char ticked[NMAX][17]; int nticked;
    int page, per_page;
    char msg[400]; uint32_t msg_col;
    /* World units: the player's worlds; sel_world >= 0 = that world's newest save shown (read only) */
    mu_world worlds[WMAX]; int nworlds, sel_world;
    DSLObj world_btn[WMAX]; int nworld_btn;
    mu_save_unit su[NMAX]; int nsu, su_for; char su_err[400];
    char wticked[NMAX][40]; int nwticked;
    int x_busy, x_n, x_pub;           /* "Open in Wiki Builder": a job runs (mu_export.h); its unit count and gallery switch */
    /* library cards with a source (a snapshot): the line inside the card (nsrc = drawn on this page; their text) */
    int nsrc; char card_src[16][200], card_src_full[16][400];
    /* "Delete team" box: Cancel / Team only / Team and units */
    int dlg_on; DSLObj dlg, dlg_units, dlg_only, dlg_cancel, dlg_x;
    mu_shell sh;                      /* the window's shell: backdrop, frame, title, red X (mu_ui.h) */
    int on_title, title_poll;         /* opened on the title screen: closed when the title goes away (U1) */
} W = { .sel_team = -1, .sel_world = -1, .su_for = -1 };

static void refresh(void);
static void win_poll(void);
static void export_poll(void);
static void poll_fn(void) { win_poll(); }
static int build_ui(void);
static void set_msg(const char *m, uint32_t col) {
    snprintf(W.msg, sizeof W.msg, "%s", m ? m : ""); W.msg_col = col;
    if (W.status) U->set_text(W.status, W.msg[0] ? W.msg : "");
}
static int is_ticked(const char *id) { for (int i = 0; i < W.nticked; i++) if (!strcmp(W.ticked[i], id)) return 1; return 0; }
static void untick(const char *id) { for (int i = 0; i < W.nticked; i++) if (!strcmp(W.ticked[i], id)) { memmove(W.ticked[i], W.ticked[i + 1], (size_t)(W.nticked - i - 1) * 17); W.nticked--; return; } }
static int is_wticked(const char *g) { for (int i = 0; i < W.nwticked; i++) if (!strcmp(W.wticked[i], g)) return 1; return 0; }
static void wuntick(const char *g) { for (int i = 0; i < W.nwticked; i++) if (!strcmp(W.wticked[i], g)) { memmove(W.wticked[i], W.wticked[i + 1], (size_t)(W.nwticked - i - 1) * 40); W.nwticked--; return; } }
static void load_lib(void) {
    if (W.lib) jfree(W.lib);
    W.lib = mu_load(W.err, sizeof W.err);
    for (int i = W.nticked - 1; i >= 0; i--) if (!W.lib || !mu_find(W.lib, W.ticked[i])) untick(W.ticked[i]);
    if (W.lib && W.sel_team >= (int)mu_team_count(W.lib)) W.sel_team = -1;
}
static int save_lib(void) {
    char e[400];
    if (!W.lib || mu_save(W.lib, e, sizeof e)) { char m[500]; snprintf(m, sizeof m, TR("Could not save My Units: %s"), W.lib ? e : W.err); set_msg(m, MU_C_BAD); return -1; }
    return 0;
}
static void name_of(const char *id, char *out, size_t cap) {
    out[0] = 0; mu_info inf;
    for (size_t i = 0, n = W.lib ? mu_count(W.lib) : 0; i < n; i++) if (!mu_info_at(W.lib, i, &inf) && !strcmp(inf.id, id)) { snprintf(out, cap, "%s", inf.name); return; }
}
static void list_ids(void) {
    W.nids = 0;
    if (!W.lib) return;
    if (W.sel_team >= 0) {
        char nm[200], ids[MU_TEAM_MAX][17];
        int n = mu_team_at(W.lib, (size_t)W.sel_team, nm, sizeof nm, ids);
        for (int i = 0; i < n && W.nids < NMAX; i++) memcpy(W.ids[W.nids++], ids[i], 17);
    } else {
        size_t n = mu_count(W.lib);
        for (size_t i = 0; i < n && W.nids < NMAX; i++) { mu_info inf; if (!mu_info_at(W.lib, i, &inf)) memcpy(W.ids[W.nids++], inf.id, 17); }
    }
}

/* ------------------------------------------------------------------ World units */
/* the folders Load Campaign lists: the game's own saves (DSML_GAME_SAVES) and the modded game's
   (SaveLoadHelper.GetSaveDirectory, else <persistentDataPath>/Saves). Shared with Test Fights (mu_worlds.h). */
int mu_player_worlds(mu_world *out, int max) {
    char g[1100], m[1100] = "";
    mu_game_saves_dir(g, sizeof g);
    if (cmw_saves_dir(m, sizeof m)) {
        char pdp[1200] = ""; cm_m pm = cm_il_method("UnityEngine", "Application", "get_persistentDataPath", 0, NULL);
        if (pm.fn) cm_il_utf8(CM_CALL(pm, Obj, const void *)(pm.mi), pdp, sizeof pdp);
        if (pdp[0]) snprintf(m, sizeof m, "%s/Saves", pdp);
    }
    const char *dirs[2] = { g, m };
    int n = mu_worlds_list(dirs, 2, out, max, tfw_is_test);
    mu_log("worlds: %d (game saves %s, modded saves %s)", n, g[0] ? "listed" : "none", m[0] ? "listed" : "none");
    return n;
}
int mu_world_units(const mu_world *w, mu_save_unit *out, int max, char *err, size_t errn) {
    int n = mu_save_units(w->path, out, max, err, errn);
    for (int i = 0; i < n; i++) {                                         /* the game's default names are text keys */
        if (!strncmp(out[i].name, "TEXTKEY_", 8)) { char t[96]; if (!cm_gettext(out[i].name, t, sizeof t)) snprintf(out[i].name, sizeof out[i].name, "%s", t); }
        if (!out[i].name[0]) snprintf(out[i].name, sizeof out[i].name, "%s", TR("Unit"));
    }
    return n;
}
static void load_worlds(void) {
    W.nworlds = mu_player_worlds(W.worlds, WMAX);
    W.sel_world = -1; W.su_for = -1; W.nsu = 0; W.nwticked = 0;
}
static void load_world_units(void) {
    if (W.su_for == W.sel_world) return;
    W.nsu = 0; W.su_err[0] = 0; W.su_for = W.sel_world;
    if (W.sel_world < 0 || W.sel_world >= W.nworlds) return;
    int n = mu_world_units(&W.worlds[W.sel_world], W.su, NMAX, W.su_err, sizeof W.su_err);
    W.nsu = n < 0 ? 0 : n;
    for (int i = W.nwticked - 1; i >= 0; i--) {                           /* ticks of units this save does not hold */
        int f = 0; for (int k = 0; k < W.nsu && !f; k++) f = !strcmp(W.su[k].guid, W.wticked[i]);
        if (!f) wuntick(W.wticked[i]);
    }
}

/* ------------------------------------------------------------------ actions */
static void dlg_close(void);
static void close_win(void) {
    if (!W.open) return;
    W.open = 0;
    mu_tick_remove(poll_fn);
    dlg_close();                                                       /* the Delete team box is on the screen layer, not in the window */
    mu_shell_close(&W.sh);
    W.win = NULL; W.box = W.rename_row = NULL; W.dlg = NULL; W.dlg_on = 0; W.ren_on = 0;
    if (W.lib) { jfree(W.lib); W.lib = NULL; }
    mu_save_cache_clear();                                             /* parsed saves (a few MB each) */
}
/* the window's Close (the template's red X and Escape: mu_shell). Escape on the boxes (kit 0.1.28 owns the key): the
   paste box and the name box = their Cancel (DSL_ESC_EDIT: also while their field has the keyboard); the Delete Team box =
   its Cancel. Each box is pushed when it shows (again after each build), dropped when it hides. */
static void win_close(void *ud) { (void)ud; mu_log("my units: closed"); close_win(); }
static void on_box_cancel(void *ud, DSLObj w);
static void esc_box(void *ud) { on_box_cancel(ud, NULL); }
/* the paste box takes the top of the lists while it shows: they move down under it (it hid the empty-list hint, the
   first card's name and "All units"). 1 = the lists were drawn again */
#define BOX_DY (W.box_on ? 54.f : 0.f)
static int show_box(int on) {
    int ch = W.box_on != on;
    W.box_on = on; if (!W.box) return 0;
    U->set_active(W.box, on);
    if (on) { cm_set_sibling(W.box, cm_child_count(cm_parent(W.box)) - 1); dsl_esc_push(U, W.box, esc_box, NULL, DSL_ESC_EDIT); }
    else dsl_esc_drop(U, W.box);
    if (ch && W.open && W.right) { refresh(); return 1; }
    return 0;
}
static void win_poll(void) {
    if (!W.open) return;
    /* opened on the title screen: the title went away (a world loads, a soft restart) = the window goes with it, never
       left over the game (U1). Checked about once a second (a scene search) */
    if (W.on_title && ++W.title_poll >= 20) { W.title_poll = 0; if (!cmw_title_shown()) { mu_log("my units: the title screen went away: closed"); close_win(); return; } }
    if (W.win) {
        float lw = 0, lh = 0;
        if (!cm_rect_size(cm_parent(W.win), &lw, &lh) && lw >= 100 && lh >= 100
            && (fabsf(lw - W.lw) > 1 || fabsf(lh - W.lh) > 1 || fabsf(mu_ui_scale() - W.scale) > 0.001f)) {
            mu_log("my units: screen layer %.0fx%.0f -> %.0fx%.0f, window built again", W.lw, W.lh, lw, lh);
            int dlg = W.dlg_on; dlg_close(); W.dlg_on = dlg;
            mu_shell_close(&W.sh); W.win = NULL; mu_drawn_reset();
            if (build_ui()) { close_win(); return; }
            refresh();
        }
    }
    if (W.x_busy) export_poll();
    mul_result r;
    int st = mul_poll(&r);
    if (st == MUL_DONE || st == MUL_FAILED) {
        set_msg(r.msg, st == MUL_DONE ? MU_C_GOLD : MU_C_BAD);
        mu_log("my units: link %s: %s", st == MUL_DONE ? "added" : "failed", r.msg);
        mul_reset();
        if (st == MUL_DONE) { load_lib(); W.sel_team = W.lib ? (int)mu_team_count(W.lib) - 1 : -1; W.page = 0; if (!show_box(0)) refresh(); }
    }
}
static void after_click(int st) {
    if (st == MUL_BUSY) { set_msg(TR("Reading the link..."), MU_C_SUB); show_box(0); }
    else if (st == MUL_NEED_BOX) {
        set_msg(TR("No wiki link on the clipboard. Paste one below."), MU_C_SUB);
        show_box(1); if (W.box_field) U->field_set(W.box_field, "");
    }
}
static void on_add(void *ud, DSLObj w) { (void)ud; (void)w; after_click(mul_click()); }
static void on_box_add(void *ud, DSLObj w) {
    (void)ud; (void)w; char t[4096] = ""; U->field_get(W.box_field, t, sizeof t);
    int st = mul_submit(t);
    if (st == MUL_NEED_BOX) set_msg(TR("That is not a wiki builder link. Copy the link from the wiki's Unit Builder."), MU_C_BAD);
    else after_click(st);
}
static void on_box_cancel(void *ud, DSLObj w) { (void)ud; (void)w; show_box(0); set_msg("", MU_C_SUB); }
static void builder_saved(const char *unit_id, void *ud) {
    (void)ud; if (!W.open) return;
    load_lib();
    if (unit_id && *unit_id && W.lib && mu_find(W.lib, unit_id) && !is_ticked(unit_id) && W.nticked < NMAX) memcpy(W.ticked[W.nticked++], unit_id, 17);
    set_msg(TR("Saved to My Units."), MU_C_GOLD);
    refresh();
}
static void on_new(void *ud, DSLObj w) { (void)ud; (void)w; if (cm_builder_open) cm_builder_open(NULL, builder_saved, NULL); }
static void on_edit(void *ud, DSLObj w) { (void)ud; (void)w; if (cm_builder_open && W.nticked == 1) cm_builder_open(W.ticked[0], builder_saved, NULL); }
static void on_team(void *ud, DSLObj w) {
    (void)w; if (W.sel_world >= 0) set_msg("", MU_C_SUB);
    W.sel_team = (int)(intptr_t)ud; W.sel_world = -1; W.page = 0; refresh();
}
static void on_world(void *ud, DSLObj w) {
    (void)w; int i = (int)(intptr_t)ud; if (i < 0 || i >= W.nworlds) return;
    if (i != W.sel_world) W.nwticked = 0;
    W.sel_world = i; W.sel_team = -1; W.page = 0;
    set_msg(TR("Read only: these units are in your save. Tick units, then press \"Save Snapshot\" to copy them to My Units."), MU_C_SUB);
    refresh();
}
static void on_tick(void *ud, DSLObj w) {
    int i = (int)(intptr_t)ud; if (i < 0 || i >= W.ncard) return;
    if (W.sel_world >= 0) {                                            /* a world's unit: ticked for a snapshot */
        const char *g = W.card_guid[i];
        if (U->toggle_get(w)) { if (!is_wticked(g) && W.nwticked < NMAX) snprintf(W.wticked[W.nwticked++], 40, "%s", g); }
        else wuntick(g);
        refresh(); return;
    }
    const char *id = W.card_id[i];
    if (U->toggle_get(w)) { if (!is_ticked(id) && W.nticked < NMAX) memcpy(W.ticked[W.nticked++], id, 17); }
    else untick(id);
    refresh();
}
/* CARD RULE (owner 2026-10-25): a click anywhere on a card toggles its tick, as its check box. The kit's template
   (dsl_card_toggle): each card and its tick sit in one holder; a click on the holder that is not on its own buttons
   flips the tick (its change callback runs), hover cards still show. */
static DSLObj card_holder(float y) { return mu_plate(W.right, 2, y, W.rw - 10, MU_CARD_H, 0); }
/* "Save snapshot": the ticked units of the world's newest save become normal My Units units, each with its source */
static void on_snapshot(void *ud, DSLObj w) {
    (void)ud; (void)w; if (W.sel_world < 0 || W.sel_world >= W.nworlds || W.nwticked < 1) return;
    if (!W.lib) { set_msg(W.err, MU_C_BAD); return; }
    const mu_world *wd = &W.worlds[W.sel_world];
    int n = 0; char e[400] = "";
    for (int i = 0; i < W.nwticked; i++) {
        const char *nm = NULL;
        for (int k = 0; k < W.nsu; k++) if (!strcmp(W.su[k].guid, W.wticked[i])) nm = W.su[k].name;
        char id[17];
        if (mu_snapshot(W.lib, wd, W.wticked[i], nm, id, e, sizeof e)) { mu_log("my units: snapshot of %s failed: %s", W.wticked[i], e); break; }
        n++;
    }
    if (n < W.nwticked) { char m[500]; snprintf(m, sizeof m, TR("Could not save the snapshot: %s"), e); set_msg(m, MU_C_BAD); load_lib(); refresh(); return; }
    if (save_lib()) { load_lib(); refresh(); return; }
    char m[200]; snprintf(m, sizeof m, TRN("Saved a snapshot of %d unit to My Units.", "Saved a snapshot of %d units to My Units.", n), n); set_msg(m, MU_C_GOLD);
    mu_log("my units: snapshot of %d units from %s", n, wd->save);
    W.nwticked = 0;
    refresh();
}
/* "Open in Wiki Builder" (owner 2026-11-01, PLAN_v013 item 16): the ticked units of the world's newest save (none ticked
   and 8 or fewer in the save = all of them) open in the wiki's Character Builder, in the player's own browser, as one new
   team of his roster; the builder publishes it at once to the Build Gallery unless the switch says private (wk_export.h) */
#define EXPORT_PREF "wiki_export.txt"
static void export_pref_path(char *out, size_t n) {
    char p[1200]; mu_lib_path(p, sizeof p);
    char *s = strrchr(p, '/'); char *b = strrchr(p, '\\'); if (b > s) s = b;
    if (s) s[1] = 0; else p[0] = 0;
    snprintf(out, n, "%s%s", p, EXPORT_PREF);
}
static int export_pub_get(void) {                                     /* kept; default public (owner 2026-11-01) */
    char p[1300]; export_pref_path(p, sizeof p);
    FILE *f = fopen(p, "rb"); if (!f) return 1;
    char l[64] = ""; int pub = 1;
    while (fgets(l, sizeof l, f)) if (!strncmp(l, "public=", 7)) pub = l[7] != '0';
    fclose(f); return pub;
}
static void export_pub_set(int on) {
    char p[1300], t[1400]; export_pref_path(p, sizeof p); snprintf(t, sizeof t, "%s.tmp", p);
    FILE *f = fopen(t, "wb"); if (!f) { mu_log("my units: could not keep the gallery switch (%s)", p); return; }
    fprintf(f, "public=%d\n", on ? 1 : 0); fclose(f);
#ifdef _WIN32
    remove(p);
#endif
    if (rename(t, p)) mu_log("my units: could not keep the gallery switch (%s)", p);
}
static void on_pub(void *ud, DSLObj w) { (void)ud; export_pub_set(U->toggle_get(w)); mu_log("my units: export gallery switch %s", U->toggle_get(w) ? "public" : "private"); }
static int export_count(void) { return W.nwticked ? W.nwticked : (W.nsu <= WK_MAX_UNITS ? W.nsu : 0); }
static void on_export(void *ud, DSLObj w) {
    (void)ud; (void)w; if (W.sel_world < 0 || W.sel_world >= W.nworlds || W.x_busy) return;
    if (W.nwticked > WK_MAX_UNITS || (!W.nwticked && W.nsu > WK_MAX_UNITS)) {
        char m[200]; snprintf(m, sizeof m, TRN("A wiki team holds %d unit at most. Tick the units to open.", "A wiki team holds %d units at most. Tick the units to open.", WK_MAX_UNITS), WK_MAX_UNITS);
        set_msg(m, MU_C_BAD); return;
    }
    int n = export_count(); if (n < 1) return;
    const mu_world *wd = &W.worlds[W.sel_world];
    wk_build *b = calloc((size_t)n, sizeof *b); if (!b) return;
    char names[WK_MAX_UNITS][96]; const char *np[WK_MAX_UNITS];
    for (int i = 0; i < WK_MAX_UNITS; i++) { names[i][0] = 0; np[i] = names[i]; }
    char e[400] = "";
    for (int i = 0; i < n; i++) {
        const char *g = W.nwticked ? W.wticked[i] : W.su[i].guid, *nm = NULL;
        for (int k = 0; k < W.nsu; k++) if (!strcmp(W.su[k].guid, g)) nm = W.su[k].name;
        if (mu_save_build(wd->path, g, &b[i], e, sizeof e)) {
            char m[600]; snprintf(m, sizeof m, TR("Could not read a unit of this save: %s"), e); set_msg(m, MU_C_BAD);
            mu_log("my units: export of %s failed: %s", g, e); free(b); return;
        }
        if (nm && nm[0]) snprintf(names[i], sizeof names[i], "%s", nm);   /* the name the game shows (its own text, quotes kept) */
        else snprintf(names[i], sizeof names[i], "%s", b[i].name);
    }
    int pub = W.t_pub ? U->toggle_get(W.t_pub) : export_pub_get();
    mu_log("my units: export of %d units from %s (%s): reading the wiki's data", n, wd->save, pub ? "public" : "private");
    int st = mux_start(b, n, np, wd->name, pub, wk_wiki_lang(dsi_code()));
    free(b);
    if (st != MUX_BUSY) return;
    W.x_n = n; W.x_pub = pub; W.x_busy = 1;
    set_msg(TR("Checking the wiki..."), MU_C_SUB);
    if (W.b_export) U->set_enabled(W.b_export, 0);
}
/* the export job's end (mu_export.h), polled each frame */
static void export_poll(void) {
    char d[400] = ""; int st = mux_poll(d, sizeof d);
    if (st == MUX_IDLE || st == MUX_BUSY) return;
    W.x_busy = 0;
    char m[600]; int n = W.x_n;
    int dr = mux_dropped();
    if (mux_url()[0]) mu_log("my units: export url %s", mux_url());
    if (st == MUX_OPENED) {
        if (W.x_pub) snprintf(m, sizeof m, TRN("Opened %d unit in the wiki builder. It goes to the Build Gallery.", "Opened %d units in the wiki builder. They go to the Build Gallery.", n), n);
        else snprintf(m, sizeof m, TRN("Opened %d unit in the wiki builder. Private: not in the Build Gallery.", "Opened %d units in the wiki builder. Private: not in the Build Gallery.", n), n);
        if (dr > 0) {                                  /* the wiki no longer has some of it (a wiki data update) */
            size_t k = strlen(m);
            snprintf(m + k, sizeof m - k, " %s", TR("Some items, traits or skills are no longer on the wiki and were left out."));
        }
    } else if (st == MUX_OUTDATED) snprintf(m, sizeof m, "%s", TR("The wiki changed how it reads builds. Update Units Laboratory, then try again."));
    else if (st == MUX_OFFLINE) snprintf(m, sizeof m, TR("Could not reach the wiki: %s"), d);
    else if (st == MUX_NO_LINK) snprintf(m, sizeof m, "%s", TR("Could not make the wiki link for these units."));
    else snprintf(m, sizeof m, "%s", TR("Could not open your web browser."));
    set_msg(m, st == MUX_OPENED ? MU_C_GOLD : MU_C_BAD);
    mu_log("my units: export %s%s%s (wiki data %d, %d part(s) left out)", st == MUX_OPENED ? "browser opened" : st == MUX_OUTDATED ? "REFUSED" : st == MUX_OFFLINE ? "failed: wiki not reached" : st == MUX_NO_LINK ? "failed: link not made" : "failed: browser not opened",
           d[0] ? ": " : "", d, mux_fp(), dr);
    refresh();
}
static void on_save_team(void *ud, DSLObj w) {
    (void)ud; (void)w; if (!W.lib || W.nticked < 1) return;
    if (W.nticked > MU_TEAM_MAX) { char m[120]; snprintf(m, sizeof m, TRN("A team holds %d unit at most.", "A team holds %d units at most.", MU_TEAM_MAX), MU_TEAM_MAX); set_msg(m, MU_C_BAD); return; }
    char tid[17], e[300], nm[64];
    snprintf(nm, sizeof nm, TR("Team %zu"), mu_team_count(W.lib) + 1); dsi_utf8_fix_end(nm);
    if (mu_team_new(W.lib, nm, W.ticked, W.nticked, tid, e, sizeof e)) { set_msg(e, MU_C_BAD); return; }
    if (save_lib()) return;
    char m[200]; snprintf(m, sizeof m, TRN("Saved %d unit as %s.", "Saved %d units as %s.", W.nticked), W.nticked, nm); set_msg(m, MU_C_GOLD);
    W.sel_team = (int)mu_team_count(W.lib) - 1; W.page = 0; W.nticked = 0;
    refresh();
}
static void on_rename_cancel(void *ud, DSLObj w);
static void esc_rename(void *ud) { on_rename_cancel(ud, NULL); }
static void rename_show(int on) {
    W.ren_on = on && W.rename_row;
    if (W.rename_row) U->set_active(W.rename_row, on);
    if (W.bottom) U->set_active(W.bottom, !on);
    if (W.ren_on) dsl_esc_push(U, W.rename_row, esc_rename, NULL, DSL_ESC_EDIT);
    else if (W.rename_row) dsl_esc_drop(U, W.rename_row);
}
static void on_rename_ok(void *ud, DSLObj w);
/* the name box's field, made again when it switches between a unit and a team (its empty-field hint says which) */
static void rename_field_for(int team) {
    if (!W.rename_row || (W.rename_field && W.ren_team == team)) { W.ren_team = team; return; }
    if (W.rename_field) U->destroy(W.rename_field);
    W.ren_team = team;
    W.rename_field = U->field(W.rename_row, 80, 2, W.w - 40 - 80 - 260, 40, team ? TR("Team name") : TR("Unit name"), "", on_rename_ok, NULL);
}
static void on_rename(void *ud, DSLObj w) {
    (void)ud; (void)w; if (!W.lib || W.nticked != 1) return;
    char cur[64]; name_of(W.ticked[0], cur, sizeof cur);
    rename_field_for(0);
    U->field_set(W.rename_field, cur);
    rename_show(1);
}
/* "Rename team" (owner 2026-10-25: "no way to rename teams"): the selected team, in the same name box */
static void on_renteam(void *ud, DSLObj w) {
    (void)ud; (void)w; if (!W.lib || W.sel_team < 0 || W.sel_world >= 0) return;
    char nm[200], ids[MU_TEAM_MAX][17]; mu_team_at(W.lib, (size_t)W.sel_team, nm, sizeof nm, ids); dsi_utf8_fix_end(nm);
    if (mu_team_id_at(W.lib, (size_t)W.sel_team, W.ren_tid)) return;
    rename_field_for(1);
    U->field_set(W.rename_field, nm);
    rename_show(1);
}
static void on_rename_ok(void *ud, DSLObj w) {
    (void)ud; (void)w; char t[200] = ""; U->field_get(W.rename_field, t, sizeof t);
    char *s = t; while (*s == ' ') s++;
    size_t L = strlen(s); while (L && s[L - 1] == ' ') s[--L] = 0;
    if (!*s) { set_msg(TR("Type a name first."), MU_C_BAD); return; }
    if (W.ren_team) {
        if (W.lib && !mu_team_rename(W.lib, W.ren_tid, s) && !save_lib()) { set_msg(TR("Team renamed."), MU_C_GOLD); mu_log("my units: team %s renamed", W.ren_tid); }
    } else if (W.lib && W.nticked == 1 && !mu_rename(W.lib, W.ticked[0], s) && !save_lib()) set_msg(TR("Renamed."), MU_C_GOLD);
    rename_show(0); refresh();
}
static void on_rename_cancel(void *ud, DSLObj w) { (void)ud; (void)w; rename_show(0); }
static void del_ok(void *ud, DSLObj w) {
    (void)ud; (void)w; if (!W.open || !W.lib) return;
    int n = 0;
    for (int i = 0; i < W.nticked; i++) if (!mu_delete(W.lib, W.ticked[i])) n++;
    if (!save_lib()) { char m[120]; snprintf(m, sizeof m, TRN("Deleted %d unit.", "Deleted %d units.", n), n); set_msg(m, MU_C_GOLD); }
    W.nticked = 0; load_lib(); refresh();
}
static void on_delete(void *ud, DSLObj w) {
    (void)ud; (void)w; if (W.nticked < 1) return;
    char m[300]; snprintf(m, sizeof m, TRN("Delete %d unit from My Units?\nIt also leaves its teams. Your saves are not changed.",
                              "Delete %d units from My Units?\nThey also leave their teams. Your saves are not changed.", W.nticked), W.nticked);
    U->notice(m, TR("Delete"), TR("Cancel"), del_ok, NULL, NULL);
}
/* "Delete team" asks each time (owner 2026-10-25): a box with Cancel, "Team only" and "Team and units" (the game's notice
   box has two buttons). It says how many units go; a unit also in another team stays. As the game's notice box (UX U4):
   the whole screen dimmed under it, Cancel first (left), the choice that deletes the most last. */
static void dlg_close(void) { if (W.dlg) { dsl_esc_drop(U, W.dlg); U->destroy(W.dlg); } W.dlg = W.dlg_units = W.dlg_only = W.dlg_cancel = W.dlg_x = NULL; W.dlg_on = 0; }
static void dlg_done(int with_units) {
    if (!W.open || !W.lib || W.sel_team < 0) { dlg_close(); return; }
    char tid[17]; int gone = 0;
    if (mu_team_id_at(W.lib, (size_t)W.sel_team, tid)) { dlg_close(); return; }
    int r = with_units ? mu_team_delete_units(W.lib, tid, &gone) : mu_team_delete(W.lib, tid);
    if (!r && !save_lib()) {
        char m[200];
        if (with_units) snprintf(m, sizeof m, TRN("Team deleted with %d unit.", "Team deleted with %d units.", gone), gone);
        else snprintf(m, sizeof m, "%s", TR("Team deleted. Its units stay in My Units."));
        set_msg(m, MU_C_GOLD);
        mu_log("my units: team %s deleted (%s, %d units deleted)", tid, with_units ? "team and units" : "team only", gone);
    }
    dlg_close();
    load_lib();                                                        /* the file as saved (and ticks of deleted units off) */
    W.sel_team = -1; W.page = 0; refresh();
}
static void on_dlg_units(void *ud, DSLObj w) { (void)ud; (void)w; dlg_done(1); }
static void on_dlg_only(void *ud, DSLObj w) { (void)ud; (void)w; dlg_done(0); }
static void on_dlg_cancel(void *ud, DSLObj w) { (void)ud; (void)w; dlg_close(); }
static void esc_dlg(void *ud) { (void)ud; dlg_close(); }
static float fit_w(DSLObj b, float w0);
static void dlg_show(void) {
    dlg_close();
    char tid[17], nm[200], ids[MU_TEAM_MAX][17];
    if (!W.lib || W.sel_team < 0 || mu_team_id_at(W.lib, (size_t)W.sel_team, tid)) return;
    int ngo = 0, nst = 0; mu_team_split(W.lib, tid, NULL, &ngo, &nst);
    mu_team_at(W.lib, (size_t)W.sel_team, nm, sizeof nm, ids);
    /* the whole screen dimmed (the window too) and its clicks taken, as the game's notice box; the box in its middle at the
       game's UI scale */
    W.dlg = mu_backdrop(0x000000C0u);
    if (!W.dlg) return;
    W.dlg_on = 1;
    dsl_esc_push(U, W.dlg, esc_dlg, NULL, 0);
    float bw = 640, bh = 240;
    DSLObj box = U->panel(W.dlg, 0, 0, bw, bh, 0);
    if (!box) return;
    mu_centre_scaled(box, bw, bh);
    dsl_rules_own(U, W.dlg, DSL_RULE_SCALE);                          /* KIT-SCALE: the box is scaled by mu_centre_scaled */
    mu_plate(box, 6, 6, bw - 12, bh - 12, MU_C_BODY);
    U->text(box, 60, 12, bw - 120, 34, TR("Delete Team"), 22, DSL_TXT_CENTER | DSL_TXT_TITLE, 0);
    W.dlg_x = mu_close_x(box, bw - 16 - 34, 12, 34, W.dlg, on_dlg_cancel, NULL);   /* the red X = Cancel (its Escape close) */
    char t[1200], a[300], b[300] = "", q[300];
    snprintf(q, sizeof q, TR("Delete the team \"%s\"?"), nm);
    snprintf(a, sizeof a, TRN("Team and units: %d unit goes.", "Team and units: %d units go.", ngo), ngo);
    if (nst) snprintf(b, sizeof b, TRN(" %d unit stays: it is also in another team.", " %d units stay: they are also in another team.", nst), nst);
    snprintf(t, sizeof t, "%s\n%s%s\n%s", q, a, b, TR("Team only: the units stay in My Units."));
    dsi_utf8_fix_end(t);
    mu_text(box, 24, 52, bw - 48, bh - 52 - 64, t, 15, DSL_TXT_LEFT | DSL_TXT_WRAP, MU_C_MAIN);
    /* the three buttons along the bottom in the game's order (Cancel first), each as wide as its label, the room shared out */
    W.dlg_cancel = mu_button(box, 0, bh - 58, 100, 40, TR("Cancel"), on_dlg_cancel, NULL);
    W.dlg_only = mu_button(box, 0, bh - 58, 100, 40, TR("Team Only"), on_dlg_only, NULL);
    W.dlg_units = mu_button(box, 0, bh - 58, 100, 40, TR("Team and Units"), on_dlg_units, NULL);
    DSLObj bb[3] = { W.dlg_cancel, W.dlg_only, W.dlg_units }; float ww[3], sum = 0, room = bw - 40, x = 20;
    for (int i = 0; i < 3; i++) sum += ww[i] = fit_w(bb[i], 120) + 10;
    for (int i = 0; i < 3; i++) {
        float k = sum > room ? ww[i] * room / sum : ww[i] + (room - sum) / 3;
        U->place(bb[i], x, bh - 58, k - 10, 40); x += k;
    }
}
static void on_delteam(void *ud, DSLObj w) {
    (void)ud; (void)w; if (W.sel_team < 0 || W.sel_world >= 0) return;
    dlg_show();
}
static void on_page(void *ud, DSLObj w) {
    (void)w; int d = (int)(intptr_t)ud, shown = W.sel_world >= 0 ? W.nsu : W.nids, pages = W.per_page ? (shown + W.per_page - 1) / W.per_page : 1;
    W.page += d; if (W.page < 0) W.page = 0; if (W.page >= pages) W.page = pages ? pages - 1 : 0;
    refresh();
}

/* ------------------------------------------------------------------ drawing */
/* the left list: All units, then one row per team headed by its icon (the first unit's portrait) and, for a team from the
   Wiki Build Gallery, the builder's name under the team name (owner 2026-10-17); then "World units": the worlds of the
   game saves and the modded saves in one list, newest first (no group headings: owner 2026-10-25), one row per world with
   its save time */
#define LEFT_W 250.f
#define TEAM_H 64.f
#define WORLD_H 52.f
static void draw_left(void) {
    if (W.left) U->destroy(W.left);
    W.left = U->scroll(W.win, 20, W.ry + BOX_DY, LEFT_W, W.rh - BOX_DY);
    W.nteam_btn = W.nworld_btn = 0;
    if (!W.left) return;
    float y = 0, bw = LEFT_W - 8; char t[200], all[160];
    int all_sel = W.sel_team < 0 && W.sel_world < 0;
    snprintf(all, sizeof all, TR("All Units (%zu)"), W.lib ? mu_count(W.lib) : (size_t)0);
    snprintf(t, sizeof t, "%s%s%s", all_sel ? "<color=#D9BE8F>" : "", all, all_sel ? "</color>" : "");
    W.all_btn = mu_button(W.left, 0, y, bw, 44, t, on_team, (void *)(intptr_t)-1); y += 48;
    size_t nt = W.lib ? mu_team_count(W.lib) : 0;
    for (size_t i = 0; i < nt && W.nteam_btn < 64; i++) {
        char nm[200], au[128], by[200], ids[MU_TEAM_MAX][17]; int n = mu_team_at(W.lib, i, nm, sizeof nm, ids);
        int sel = W.sel_team == (int)i, has_au = mu_team_author(W.lib, i, au, sizeof au);
        DSLObj b = mu_button(W.left, 0, y, bw, TEAM_H, "", on_team, (void *)(intptr_t)i);
        if (b) {
            mu_info lead;
            if (!mu_team_lead(W.lib, i, &lead)) {
                if (lead.portrait[0] && cm_icon(CM_ICON_PORTRAIT, lead.portrait)) mu_icon(b, 8, 8, TEAM_H - 16, CM_ICON_PORTRAIT, lead.portrait, 0, NULL);
                else mu_icon(b, 8, 8, TEAM_H - 16, CM_ICON_AFFECTER, lead.race, 0, NULL);
            }
            float tx = TEAM_H, tw = bw - TEAM_H - 6;
            snprintf(t, sizeof t, "%s (%d)", nm, n); dsi_utf8_fix_end(t);
            snprintf(W.team_txt[W.nteam_btn], sizeof W.team_txt[0], "%s%s%s", t, has_au ? "|by " : "", has_au ? au : "");
            /* the name on up to two lines (a gallery name is long: "Shield & Greatsword Fellowship"), the builder under it */
            mu_text(b, tx, has_au ? 3 : 6, tw, has_au ? 38 : TEAM_H - 12, t, 14, DSL_TXT_LEFT | DSL_TXT_WRAP, sel ? MU_C_GOLD : MU_C_MAIN);
            if (has_au) { snprintf(by, sizeof by, TR("by %s"), au); dsi_utf8_fix_end(by); mu_text(b, tx, 41, tw, 20, by, 12, DSL_TXT_LEFT, MU_C_SUB); }
        }
        W.team_btn[W.nteam_btn++] = b; y += TEAM_H + 4;
    }
    /* World units */
    y += 8;
    mu_text(W.left, 4, y, bw - 8, 26, TR("World Units"), 16, DSL_TXT_LEFT, MU_C_GOLD); y += 28;
    if (!W.nworlds) { mu_text(W.left, 4, y, bw - 8, 44, TR("No saves found."), 13, DSL_TXT_LEFT | DSL_TXT_WRAP, MU_C_SUB); y += 46; }
    for (int i = 0; i < W.nworlds && W.nworld_btn < WMAX; i++) {
        DSLObj b = mu_button(W.left, 0, y, bw, WORLD_H, "", on_world, (void *)(intptr_t)i);
        if (b) {
            char when[80]; snprintf(when, sizeof when, TR("Saved %s"), W.worlds[i].when); dsi_utf8_fix_end(when);
            mu_text(b, 12, 4, bw - 20, 24, W.worlds[i].name, 14, DSL_TXT_LEFT, W.sel_world == i ? MU_C_GOLD : MU_C_MAIN);
            mu_text(b, 12, 27, bw - 20, 20, when, 12, DSL_TXT_LEFT, MU_C_SUB);
        }
        W.world_btn[W.nworld_btn++] = b; y += WORLD_H + 4;
    }
    U->scroll_height(W.left, y);
}
static void draw_cards(void) {
    if (W.right) U->destroy(W.right);
    /* one plain colour under the cards (the game's panel sprite), as the multiplayer copy (the tinted Box sprite had a darker
       lower band) */
    W.right = mu_plate(W.win, W.rx, W.ry + BOX_DY, W.rw, W.rh - BOX_DY, MU_C_WELL);
    W.ncard = 0;
    if (!W.right) return;
    mu_drawn_reset();
    W.nsrc = 0;
    if (W.sel_world >= 0) {                                            /* a world: its newest save's units, read only */
        load_world_units();
        if (!W.nsu) { mu_text(W.right, 16, 16, W.rw - 32, 90, W.su_err[0] ? W.su_err : TR("No units of your clan are stored in this save."), 16, DSL_TXT_WRAP, MU_C_SUB); return; }
        W.per_page = (int)((W.rh - BOX_DY - 8) / (MU_CARD_H + 8)); if (W.per_page < 1) W.per_page = 1; if (W.per_page > 16) W.per_page = 16;
        int pages = (W.nsu + W.per_page - 1) / W.per_page; if (W.page >= pages) W.page = pages - 1;
        const char *path = W.worlds[W.sel_world].path;
        for (int k = 0; k < W.per_page; k++) {
            int i = W.page * W.per_page + k; if (i >= W.nsu) break;
            float y = 8 + k * (MU_CARD_H + 8);
            static wk_build b; static mu_card c; static mu_save_extra x; char e[300] = "";
            snprintf(W.card_guid[W.ncard], 40, "%s", W.su[i].guid); W.card_id[W.ncard][0] = 0; W.note[W.ncard] = NULL; W.card_teams[W.ncard][0] = W.card_src[W.ncard][0] = W.card_src_full[W.ncard][0] = 0;
            DSLObj hd = card_holder(y), cp = hd ? hd : W.right; float hx = hd ? 0 : 2, hy = hd ? 0 : y;
            mu_plate(cp, hx, hy + (MU_CARD_H - 44) / 2, 48, 44, MU_C_BAND);
            W.tick[W.ncard] = U->toggle(cp, hx, hy + (MU_CARD_H - 36) / 2, 48, "", is_wticked(W.su[i].guid), on_tick, (void *)(intptr_t)W.ncard);
            if (!mu_save_build_ex(path, W.su[i].guid, &b, &x, e, sizeof e) && !mu_card_of(&b, &c)) {
                const char *bar[8]; for (int q = 0; q < x.nbar && q < 8; q++) bar[q] = x.bar[q];
                W.card[W.ncard] = mu_card_draw(cp, hx + 50, hy, W.rw - 60, &c, W.su[i].name, W.su[i].level, W.su[i].portrait, bar, x.nbar, NULL, 0, NULL, 0, NULL);   /* a save's unit: no teams */
            } else {
                DSLObj p = U->panel(cp, hx + 50, hy, W.rw - 60, MU_CARD_H, MU_C_ROW);
                mu_text(p, 12, 10, W.rw - 84, MU_CARD_H - 20, e[0] ? e : TR("This unit cannot be shown."), 14, DSL_TXT_WRAP, MU_C_BAD);
                W.card[W.ncard] = p;
            }
            if (hd) dsl_card_toggle(U, hd, W.tick[W.ncard], NULL, NULL);
            W.ncard++;
        }
        return;
    }
    if (!W.lib) { mu_text(W.right, 16, 16, W.rw - 32, 60, W.err, 15, DSL_TXT_WRAP, MU_C_BAD); return; }
    if (!W.nids) {
        mu_text(W.right, 16, 16, W.rw - 32, 90, W.sel_team < 0
            ? TR("No units yet. On the wiki, open the Unit Builder, copy the link of a unit or a team, then press \"Add from Wiki Link\".")
            : TR("This team has no units."), 16, DSL_TXT_WRAP, MU_C_SUB);
        return;
    }
    float slot = MU_CARD_H + 8;                                        /* every line inside the card: 4 per page at UI scale 1 */
    W.per_page = (int)((W.rh - BOX_DY - 8) / slot); if (W.per_page < 1) W.per_page = 1; if (W.per_page > 16) W.per_page = 16;
    int pages = (W.nids + W.per_page - 1) / W.per_page; if (W.page >= pages) W.page = pages - 1;
    for (int k = 0; k < W.per_page; k++) {
        int i = W.page * W.per_page + k; if (i >= W.nids) break;
        float y = 8 + k * slot;
        wk_build b; mu_card c; char e[300];
        memcpy(W.card_id[W.ncard], W.ids[i], 17); W.note[W.ncard] = NULL; W.card_teams[W.ncard][0] = W.card_src[W.ncard][0] = W.card_src_full[W.ncard][0] = 0;
        DSLObj hd = card_holder(y), cp = hd ? hd : W.right; float hx = hd ? 0 : 2, hy = hd ? 0 : y, cx = hx + 50, cy = hy;
        mu_plate(cp, hx, hy + (MU_CARD_H - 44) / 2, 48, 44, MU_C_BAND);   /* a plain slot (the panel sprite drew orange lines) */
        /* the kit's check box sits 24 from the toggle's right edge (centre): 48 wide puts it in the slot's middle */
        W.tick[W.ncard] = U->toggle(cp, hx, hy + (MU_CARD_H - 36) / 2, 48, "", is_ticked(W.ids[i]), on_tick, (void *)(intptr_t)W.ncard);
        if (!mu_build_of(W.lib, W.ids[i], &b, e, sizeof e) && !mu_card_of(&b, &c)) {
            char nm[64]; name_of(W.ids[i], nm, sizeof nm);
            /* the teams it is in (owner 2026-10-25), from the library as it is now: every action draws the cards again */
            static char tn[16][200]; const char *tp[16]; int ntn = 0;
            for (size_t t = 0, nt = mu_team_count(W.lib); t < nt && ntn < 16; t++) {
                char ids[MU_TEAM_MAX][17]; int k = mu_team_at(W.lib, t, tn[ntn], sizeof tn[0], ids);
                for (int q = 0; q < k; q++) if (!strcmp(ids[q], W.ids[i])) { dsi_utf8_fix_end(tn[ntn]); tp[ntn] = tn[ntn]; ntn++; break; }
            }
            /* a snapshot: where and when, on the right of the race line (short forms when the room is small, the full
               line on hover) */
            mu_source src; static char sf[4][200]; const char *sp[4]; int nsf = 0;
            if (mu_source_of(W.lib, W.ids[i], &src)) { nsf = mu_source_forms(&src, sf); for (int q = 0; q < nsf; q++) sp[q] = sf[q]; }
            W.card[W.ncard] = mu_card_draw(cp, cx, cy, W.rw - 60, &c, nm, 0, NULL, NULL, 0, tp, ntn, nsf ? sp : NULL, nsf, nsf ? sf[0] : NULL);
            snprintf(W.card_teams[W.ncard], sizeof W.card_teams[0], "%s", mu_card_teams_shown());
            if (nsf) { snprintf(W.card_src[W.ncard], sizeof W.card_src[0], "%s", mu_card_note_shown()); snprintf(W.card_src_full[W.ncard], sizeof W.card_src_full[0], "%s", sf[0]); W.nsrc++; }
            W.note[W.ncard] = nsf ? mu_card_note_obj() : NULL;
        } else {
            DSLObj p = U->panel(cp, cx, cy, W.rw - 60, MU_CARD_H, MU_C_ROW);
            mu_text(p, 12, 10, W.rw - 84, MU_CARD_H - 20, e, 14, DSL_TXT_WRAP, MU_C_BAD);
            W.card[W.ncard] = p;
        }
        if (hd) dsl_card_toggle(U, hd, W.tick[W.ncard], NULL, NULL);
        W.ncard++;
    }
}
/* a button as wide as its label on one line (the label measured at its size + the frame), at least w0. The kit wraps a
   label that does not fit a 40-high button to two lines (DE "Als Team speichern") */
/* the library buttons of the bottom bar, the shown ones from the left at their label width; too little room: all shrink by
   the same factor (the kit then sizes the labels down). team = Rename team / Delete team shown (a team's view) */
static void layout_bottom(int team) {
    float sum = 0, bx = W.bar_x0; int idx[6], n = 0;
    for (int i = 0; i < W.bar_n; i++) {
        if (!team && (W.bar_b[i] == W.b_renteam || W.bar_b[i] == W.b_delteam)) continue;
        idx[n++] = i; sum += W.bar_w[i];
    }
    for (int k = 0; k < n; k++) {
        float b = sum > W.bar_room ? W.bar_w[idx[k]] * W.bar_room / sum : W.bar_w[idx[k]];
        U->place(W.bar_b[idx[k]], bx, 2, b - 6, 40); bx += b;
    }
}
static float fit_w(DSLObj b, float w0) {
    float p = b ? cm_text_preferred_w(b) : -1, w = p > 0 ? p + 28 : w0;
    return w > w0 ? w : w0;
}
static void refresh(void) {
    if (!W.open) return;
    list_ids();
    draw_left();
    draw_cards();
    if (W.box_on && W.box) cm_set_sibling(W.box, cm_child_count(cm_parent(W.box)) - 1);   /* the paste box lies over the list */
    if (W.dlg) cm_set_sibling(W.dlg, cm_child_count(cm_parent(W.dlg)) - 1);   /* the Delete team box lies over everything */
    int wv = W.sel_world >= 0, shown = wv ? W.nsu : W.nids, nt = wv ? W.nwticked : W.nticked;
    int pages = W.per_page ? (shown + W.per_page - 1) / W.per_page : 1; if (pages < 1) pages = 1;
    char t[64]; snprintf(t, sizeof t, TRN("%d selected", "%d selected", nt), nt); U->set_text(W.t_sel, t);
    snprintf(t, sizeof t, "%d / %d", W.page + 1, pages); U->set_text(W.t_page, t);
    U->set_enabled(W.b_prev, W.page > 0); U->set_enabled(W.b_next, W.page + 1 < pages);
    /* a world's units are read only: Save snapshot instead of the library's buttons */
    U->set_active(W.b_team, !wv); U->set_active(W.b_rename, !wv); U->set_active(W.b_delete, !wv);
    if (W.b_edit) U->set_active(W.b_edit, !wv);
    if (W.b_snap) { U->set_active(W.b_snap, wv); U->set_enabled(W.b_snap, W.nwticked >= 1); }
    if (W.b_export) { U->set_active(W.b_export, wv); U->set_enabled(W.b_export, wv && !W.x_busy && (W.nwticked >= 1 || (W.nsu >= 1 && W.nsu <= WK_MAX_UNITS))); }
    if (W.t_pub) U->set_active(W.t_pub, wv);
    U->set_enabled(W.b_team, W.nticked >= 1); U->set_enabled(W.b_rename, W.nticked == 1);
    U->set_enabled(W.b_delete, W.nticked >= 1);
    if (W.b_edit) U->set_enabled(W.b_edit, W.nticked == 1);
    U->set_active(W.b_delteam, !wv && W.sel_team >= 0);
    U->set_active(W.b_renteam, !wv && W.sel_team >= 0);
    if (!wv) layout_bottom(W.sel_team >= 0);
}

/* the window's widgets; again (same state) when the kit's screen layer changes size: on the very first window of a run
   the layer is laid out one frame later, and the game window or the UI scale can change while it is open */
static int build_ui(void) {
    float w, h;
    /* 746 high: 4 cards fit the list at UI scale 1 under the template's header (owner 2026-10-17) */
    W.win = mu_shell_open(&W.sh, TR("My Units"), 1100, 746, 0, &w, &h, win_close, NULL, NULL);
    if (!W.win) { mu_log("my units: kit not ready"); return -1; }
    W.w = w; W.h = h; W.left = W.right = NULL; W.ncard = W.nteam_btn = W.nworld_btn = 0; W.b_snap = W.b_export = W.t_pub = NULL;
    W.dlg = W.dlg_units = W.dlg_only = W.dlg_cancel = W.dlg_x = NULL;
    W.lw = W.lh = 0; cm_rect_size(cm_parent(W.win), &W.lw, &W.lh); W.scale = mu_ui_scale();
    /* top bar under the header (the red X closes: no Close button) */
    float x = 20, y = MU_SHELL_BAND + 10;
    W.b_add = mu_button(W.win, x, y, 220, 40, TR("Add from Wiki Link"), on_add, NULL);
    { float bw = fit_w(W.b_add, 220); if (bw > 340) bw = 340; U->place(W.b_add, x, y, bw, 40); x += bw + 10; }
    U->tooltip(W.b_add, TR("Add from Wiki Link"), TR("Copy a unit or team link in the wiki's Unit Builder, then press here: it is read from the clipboard."));
    W.b_new = NULL;
    if (mu_builder_present()) { W.b_new = mu_button(W.win, x, y, 150, 40, TR("New Unit"), on_new, NULL);
                                float bw = fit_w(W.b_new, 150); if (bw > 220) bw = 220; U->place(W.b_new, x, y, bw, 40); x += bw + 10; }
    W.b_close = W.sh.x;
    W.status = mu_text(W.win, x, y, w - 20 - x, 40, "", 14, DSL_TXT_LEFT, MU_C_SUB);
    /* paste box (only when the clipboard holds no link): at the top of the lists, which move down while it shows */
    W.box = U->panel(W.win, 20, y + 46, w - 40, 52, MU_C_BAND);
    if (W.box) {
        W.box_field = U->field(W.box, 8, 6, w - 40 - 16 - 250, 40, TR("Paste a wiki builder link"), "", on_box_add, NULL);
        W.box_add = mu_button(W.box, w - 40 - 250, 6, 120, 40, TR("Add"), on_box_add, NULL);
        W.box_cancel = mu_button(W.box, w - 40 - 125, 6, 117, 40, TR("Cancel"), on_box_cancel, NULL);
        U->set_active(W.box, 0);
    }
    /* lists */
    W.ry = y + 48; W.rh = h - W.ry - 64; W.rx = 20 + LEFT_W + 12; W.rw = w - W.rx - 20;
    /* bottom bar */
    float by = h - 54;
    W.bottom = mu_plate(W.win, 20, by, w - 40, 44, 0);              /* a holder only: a Box panel drew frame lines out of line */
    if (W.bottom) {
        int nb = mu_builder_present() ? 5 : 4;                      /* Edit only with the Unit Builder */
        float bx = 8, room = w - 40 - 160 - 140 - 8;
        W.t_sel = mu_text(W.bottom, bx + 4, 0, 124, 44, "", 14, DSL_TXT_LEFT, MU_C_SUB); bx += 136;   /* 12 from the left, off the edge */
        W.b_team = mu_button(W.bottom, bx, 2, 100, 40, TR("Save as Team"), on_save_team, NULL);
        W.b_rename = mu_button(W.bottom, bx, 2, 100, 40, TR("Rename"), on_rename, NULL);
        W.b_edit = nb == 5 ? mu_button(W.bottom, bx, 2, 100, 40, TR("Edit"), on_edit, NULL) : NULL;
        W.b_delete = mu_button(W.bottom, bx, 2, 100, 40, TR("Delete"), on_delete, NULL);
        W.b_renteam = mu_button(W.bottom, bx, 2, 100, 40, TR("Rename Team"), on_renteam, NULL);
        W.b_delteam = mu_button(W.bottom, bx, 2, 100, 40, TR("Delete Team"), on_delteam, NULL);
        /* each button as wide as its label on one line, placed by layout_bottom (the team buttons only in a team's view) */
        nb += 1;                                                    /* Rename team */
        DSLObj bb[6] = { W.b_team, W.b_rename, W.b_delete, W.b_renteam, W.b_delteam, NULL };
        if (W.b_edit) { bb[2] = W.b_edit; bb[3] = W.b_delete; bb[4] = W.b_renteam; bb[5] = W.b_delteam; }
        W.bar_n = nb; W.bar_x0 = bx; W.bar_room = room;
        for (int i = 0; i < nb; i++) { W.bar_b[i] = bb[i]; W.bar_w[i] = fit_w(bb[i], 90) + 6; }
        /* a world's view: Save snapshot where Save as team is */
        W.b_snap = mu_button(W.bottom, 136 + 8, 2, 160, 40, TR("Save Snapshot"), on_snapshot, NULL);
        { float sw = fit_w(W.b_snap, 160); if (sw > room) sw = room; U->place(W.b_snap, 136 + 8, 2, sw, 40); }
        U->tooltip(W.b_snap, TR("Save Snapshot"), TR("Copies the ticked units into My Units as they are in this save. Your save is not changed."));
        /* a world's view: Open in Wiki Builder + its Build Gallery switch after Save snapshot, each as wide as its label;
           too little room: all three shrink by the same factor (as layout_bottom) */
        W.b_export = mu_button(W.bottom, 0, 2, 200, 40, TR("Open in Wiki Builder"), on_export, NULL);
        U->tooltip(W.b_export, TR("Open in Wiki Builder"), TR("Opens the ticked units (or all units of the save, up to 8) in the wiki's Character Builder in your browser, as a new team you can edit. Your save is not changed."));
        W.t_pub = U->toggle(W.bottom, 0, 2, 280, TR("Public in the Build Gallery"), export_pub_get(), on_pub, NULL);
        {
            float ws = fit_w(W.b_snap, 160) + 6, we = fit_w(W.b_export, 200) + 6, wt = 300, sum = ws + we + wt, k = sum > room ? room / sum : 1, x0 = 136 + 8;
            U->place(W.b_snap, x0, 2, ws * k - 6, 40); x0 += ws * k;
            U->place(W.b_export, x0, 2, we * k - 6, 40); x0 += we * k;
            if (W.t_pub) U->place(W.t_pub, x0, 2, wt * k - 6, 40);
        }
        W.b_prev = mu_button(W.bottom, w - 40 - 160, 2, 44, 40, "<", on_page, (void *)(intptr_t)-1);
        W.t_page = mu_text(W.bottom, w - 40 - 112, 0, 64, 44, "", 14, DSL_TXT_CENTER, MU_C_SUB);
        W.b_next = mu_button(W.bottom, w - 40 - 44, 2, 44, 40, ">", on_page, (void *)(intptr_t)1);
    }
    W.rename_row = U->panel(W.win, 20, by, w - 40, 44, MU_C_BAND);
    if (W.rename_row) {
        mu_text(W.rename_row, 8, 0, 70, 44, TR("Name"), 14, DSL_TXT_LEFT, MU_C_SUB);
        W.rename_field = U->field(W.rename_row, 80, 2, w - 40 - 80 - 260, 40, W.ren_team ? TR("Team name") : TR("Unit name"), "", on_rename_ok, NULL);
        W.b_rename_ok = mu_button(W.rename_row, w - 40 - 250, 2, 120, 40, TR("Save"), on_rename_ok, NULL);
        W.b_rename_cancel = mu_button(W.rename_row, w - 40 - 125, 2, 120, 40, TR("Cancel"), on_rename_cancel, NULL);
        U->set_active(W.rename_row, 0);
    }
    W.ren_on = 0;
    show_box(W.box_on);
    if (W.msg[0]) U->set_text(W.status, W.msg);
    if (W.dlg_on) dlg_show();                                          /* the Delete team box again (window built again) */
    return 0;
}
void mu_window_open(void) {
    U = mu_kit(); if (!U) return;
    if (W.open) close_win();
    W.page = 0; W.nticked = 0; W.sel_team = -1; W.msg[0] = 0; W.box_on = 0; W.dlg_on = 0;
    char p[1200] = "";
    { cm_m m = cm_il_method("UnityEngine", "Application", "get_persistentDataPath", 0, NULL);
      if (m.fn) { cm_il_utf8(CM_CALL(m, Obj, const void *)(m.mi), p, sizeof p); if (p[0]) mu_set_data_dir(p); } }
    { char gv[64]; if (!cm_game_version(gv, sizeof gv)) pb_set_game_version(gv); }
    load_lib();
    load_worlds();
    if (build_ui()) return;
    W.open = 1; W.on_title = cmw_title_shown(); W.title_poll = 0;
    mu_tick_add(poll_fn);
    if (!W.lib) set_msg(W.err, MU_C_BAD);
    refresh();
    mu_log("my units: window open (%d units, %zu teams, %d worlds)", W.lib ? (int)mu_count(W.lib) : -1, W.lib ? mu_team_count(W.lib) : (size_t)0, W.nworlds);
}
int mu_window_is_open(void) { return W.open; }
/* the language changed: the open window is built again (same state), as after a screen layer change */
void mu_window_relang(void) {
    if (!W.open || !W.win) return;
    W.su_for = -1;                                                     /* the units' default names again, in the new language */
    int dlg = W.dlg_on; dlg_close(); W.dlg_on = dlg;
    mu_shell_close(&W.sh); W.win = NULL; mu_drawn_reset();
    if (build_ui()) { close_win(); return; }
    refresh();
}
void mu_window_close(void) { close_win(); }

/* ------------------------------------------------------------------ tests (ext/units13/driver "mu:<name>") */
DSLObj mu_window_test_find(const char *n) {
    if (!W.open) return NULL;
    static const struct { const char *n; DSLObj *o; } map[] = {
        { "add", &W.b_add }, { "new", &W.b_new }, { "close", &W.b_close }, { "box", &W.box }, { "box_field", &W.box_field },
        { "save_team", &W.b_team }, { "rename", &W.b_rename }, { "edit", &W.b_edit }, { "delete", &W.b_delete },
        { "delete_team", &W.b_delteam }, { "rename_team", &W.b_renteam }, { "prev", &W.b_prev }, { "next", &W.b_next }, { "rename_field", &W.rename_field }, { "rename_ok", &W.b_rename_ok }, { "rename_cancel", &W.b_rename_cancel },
        { "status", &W.status }, { "box_add", &W.box_add }, { "box_cancel", &W.box_cancel }, { "win", &W.win }, { "all", &W.all_btn }, { "right", &W.right },
        { "snapshot", &W.b_snap }, { "export", &W.b_export }, { "export_pub", &W.t_pub }, { "dlg", &W.dlg }, { "dlg_units", &W.dlg_units }, { "dlg_only", &W.dlg_only }, { "dlg_cancel", &W.dlg_cancel }, { "dlg_x", &W.dlg_x } };
    for (size_t i = 0; i < sizeof map / sizeof *map; i++) if (!strcmp(n, map[i].n)) return *map[i].o;
    int k;
    if (sscanf(n, "tip%d", &k) == 1) return mu_tip_test_target(k);       /* the k-th icon with a game hover card */
    if (sscanf(n, "tick%d", &k) == 1 && k >= 0 && k < W.ncard) return W.tick[k];
    if (sscanf(n, "card%d", &k) == 1 && k >= 0 && k < W.ncard) return W.card[k];
    if (sscanf(n, "note%d", &k) == 1 && k >= 0 && k < W.ncard) return W.note[k];
    if (sscanf(n, "team%d", &k) == 1 && k >= 0 && k < W.nteam_btn) return W.team_btn[k];
    if (sscanf(n, "world%d", &k) == 1 && k >= 0 && k < W.nworld_btn) return W.world_btn[k];
    return NULL;
}
static void jesc(char *o, size_t cap, const char *s) { size_t n = 0; for (; *s && n + 3 < cap; s++) { if (*s == '"' || *s == '\\') o[n++] = '\\'; if ((unsigned char)*s < 0x20) continue; o[n++] = *s; } o[n] = 0; }
size_t mu_window_test_state(char *out, size_t cap) {
    char m[600]; jesc(m, sizeof m, W.msg);
    char tip[400]; mu_tip_test_state(tip, sizeof tip);
    /* World units: each world "name|group|save file|when" and the shown save's unit guids */
    char wl[2400] = ""; size_t o = 0;
    for (int i = 0; i < W.nworlds && o + 400 < sizeof wl; i++) {
        char a[200], b[220]; jesc(a, sizeof a, W.worlds[i].name); jesc(b, sizeof b, W.worlds[i].save);
        o += (size_t)snprintf(wl + o, sizeof wl - o, "%s\"%s|%d|%s|%s\"", i ? "," : "", a, W.worlds[i].group, b, W.worlds[i].when);
    }
    char gl[1800] = ""; o = 0;
    for (int i = 0; W.sel_world >= 0 && i < W.nsu && o + 50 < sizeof gl; i++) o += (size_t)snprintf(gl + o, sizeof gl - o, "%s\"%s\"", i ? "," : "", W.su[i].guid);
    char lp[1200], lpe[1300]; mu_lib_path(lp, sizeof lp); jesc(lpe, sizeof lpe, lp);
    /* the cards on screen: library id ("" = a save's unit) and the teams text each shows */
    char tr[6000] = ""; o = 0;                                           /* the left list's team rows as drawn */
    for (int i = 0; i < W.nteam_btn && o + 700 < sizeof tr; i++) { char te[620]; jesc(te, sizeof te, W.team_txt[i]); o += (size_t)snprintf(tr + o, sizeof tr - o, "%s\"%s\"", i ? "," : "", te); }
    char cl[16000] = ""; o = 0;
    for (int i = 0; i < W.ncard && o + 2100 < sizeof cl; i++) {
        char te[800], se[400], fe[800]; jesc(te, sizeof te, W.card_teams[i]); jesc(se, sizeof se, W.card_src[i]); jesc(fe, sizeof fe, W.card_src_full[i]);
        o += (size_t)snprintf(cl + o, sizeof cl - o, "%s{\"id\":\"%s\",\"teams\":\"%s\",\"src\":\"%s\",\"src_full\":\"%s\"}", i ? "," : "", W.card_id[i], te, se, fe);
    }
    return (size_t)snprintf(out, cap, "{\"open\":%d,\"units\":%d,\"teams\":%d,\"sel_team\":%d,\"shown\":%d,\"cards\":%d,\"ticked\":%d,"
                            "\"page\":%d,\"per_page\":%d,\"box\":%d,\"link\":%d,\"msg\":\"%s\",\"builder\":%d,\"w\":%.0f,\"h\":%.0f,"
                            "\"worlds\":[%s],\"sel_world\":%d,\"wunits\":[%s],\"wticked\":%d,\"dlg\":%d,\"rename\":%d,\"src_lines\":%d,\"lib\":\"%s\",\"card_list\":[%s],\"team_rows\":[%s],\"x_busy\":%d,\"x_pub\":%d,%s}",
                            W.open, W.lib ? (int)mu_count(W.lib) : -1, W.lib ? (int)mu_team_count(W.lib) : -1, W.sel_team, W.nids,
                            W.ncard, W.nticked, W.page, W.per_page, W.box_on, mul_poll(NULL), m, mu_builder_present(), W.w, W.h,
                            wl, W.sel_world, gl, W.nwticked, W.dlg_on, W.ren_on, W.nsrc, lpe, cl, tr, W.x_busy, W.t_pub ? U->toggle_get(W.t_pub) : -1, tip);
}
