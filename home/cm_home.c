// cm_home.c - the Custom Modes home (PLAN_V13 R4; interface in cm_home.h).
// Title button "Units Laboratory" (loader TITLE API, order 110 = right below the loader's "Mods" at 100; no hover card,
// owner v12 1). Its click opens the page the way Multiplayer > Host a game does: the stock title column is hidden and a
// column of the same kind takes its place, with one button per registered entry (lowest order first) and Back.
// How: the page column is a copy of the stock column (Object.Instantiate: same RectTransform, same layout group, so the
// same place and spacing), emptied, then filled with dsl_ui kit buttons (each a clone of the stock title button). The
// stock column is switched off as a whole while the page shows (the stock buttons, the multiplayer clones and the loader's
// buttons are in it), and on again on Back. Nothing is hooked; every il2cpp call goes by name through the host, so the
// same code builds for Windows.
#include "cm_home.h"
#include "cm_il.h"
#include "cm_i18n.h"
#include "cm_look.h"
#include "mu_look.h"
#include "fe/fe_json.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AT CM_AT

static const DSLHost *H; static DSLPlugin *ME; static const DSLUi *U;
const DSLHost *cm_host(void) { return H; }
DSLPlugin *cm_self(void) { return ME; }

/* ------------------------------------------------------------------ entries (label / tip: English, the key of TR) */
#define EMAX 12
typedef struct { char id[48], label[96], tip[400]; int order, seq; void (*open)(void); } Entry;
static Entry ents[EMAX]; static int nents, seq_n;
int cm_home_add(const char *id, const char *label, const char *tip, int order, void (*open)(void)) {
    if (!id || !*id || !label || !*label || !open || nents >= EMAX) return -1;
    for (int i = 0; i < nents; i++) if (!strcmp(ents[i].id, id)) return -1;
    Entry *e = &ents[nents++]; memset(e, 0, sizeof *e);
    snprintf(e->id, sizeof e->id, "%s", id); snprintf(e->label, sizeof e->label, "%s", label);
    snprintf(e->tip, sizeof e->tip, "%s", tip ? tip : "");
    e->order = order; e->seq = seq_n++; e->open = open;
    if (H) H->log(ME, "home: entry \"%s\" (order %d)", label, order);
    return 0;
}
static int ent_cmp(const void *a, const void *b) {
    const Entry *x = a, *y = b;
    return x->order != y->order ? (x->order < y->order ? -1 : 1) : x->seq - y->seq;
}

static int32_t f_credit = -1; static void *k_view; static int il_ok = -1;
static int il_init(void) {
    if (il_ok == 1) return 1;
    if (!cm_il_init(H, ME)) return 0;
    k_view = cm_il_class("Refactor.UI", "TitleMenuView");
    f_credit = cm_il_field(k_view, "_creditButton");
    if (!k_view || f_credit < 0) { H->log(ME, "home: TitleMenuView._creditButton not found"); return il_ok = 0; }
    return il_ok = 1;
}
#define alive cm_alive
#define go_of cm_go
#define tr_of cm_tr
#define set_active cm_set_active
#define tr_parent cm_parent
#define child_count cm_child_count
#define child_at cm_child
#define hget cm_il_hget
#define hset cm_il_hset

/* ------------------------------------------------------------------ the page */
static uintptr_t h_view, h_col, h_page;                     /* title view seen last, its stock column, our column (Transforms) */
static DSLObj bt[EMAX + 1]; static Entry ord[EMAX]; static int nbt, page_on;
static Obj title_view(void) {
    return cm_find(k_view, false);
}
static void on_entry(void *ud, DSLObj w) {
    (void)w; int i = (int)(intptr_t)ud;
    if (i < 0 || i >= nbt - 1) return;
    H->log(ME, "home: \"%s\" clicked", ord[i].label);
    ord[i].open();
}
static void on_back(void *ud, DSLObj w) { (void)ud; (void)w; H->log(ME, "home: Back"); cm_home_close(); }

static int build_page(Obj view) {
    Obj credit = AT(view, f_credit, Obj), col = tr_parent(tr_of(credit));
    if (!col) { H->log(ME, "home: title column not found"); return -1; }
    Obj par = tr_parent(col);
    Obj pt = cm_instantiate(col, par);                        /* a component in = its clone's component out */
    if (!alive(pt)) { H->log(ME, "home: page column copy failed"); return -1; }
    cm_set_sibling(pt, cm_sibling(col) + 1);
    for (int i = child_count(pt) - 1; i >= 0; i--) {              /* empty the copy (stock buttons, MP and loader clones) */
        Obj c = child_at(pt, i), g = go_of(c);
        set_active(g, false); cm_destroy(g);
    }
    memcpy(ord, ents, sizeof ents); qsort(ord, (size_t)nents, sizeof *ord, ent_cmp);
    nbt = 0;                                                      /* 52 high: the stock title buttons' height (44 looked thin) */
    for (int i = 0; i < nents; i++) {
        bt[nbt] = U->button((DSLObj)pt, 0, 0, 262, 52, TR(ord[i].label), on_entry, (void *)(intptr_t)i);
        cm_look_title_button(bt[nbt]);                            /* the stock column's label size (22, not the kit's 18) */
        if (bt[nbt] && ord[i].tip[0]) U->tooltip(bt[nbt], TR(ord[i].label), TR(ord[i].tip));
        nbt++;
    }
    char back[300]; snprintf(back, sizeof back, "<color=#A69085>%s</color>", cm_gw("TEXTKEY_Common_Back", TR_NOOP("Back")));
    bt[nbt] = U->button((DSLObj)pt, 0, 0, 262, 52, back, on_back, NULL);
    cm_look_title_button(bt[nbt++]);
    hset(&h_view, view); hset(&h_col, col); hset(&h_page, pt);
    H->log(ME, "home: page built (%d entries + Back)", nents);
    return 0;
}
void (*cm_home_on_open)(void);
/* Escape on the page = Back (kit 0.1.28 owns the key: the page is pushed while it shows; an older kit: no Escape here) */
static void home_esc(void *ud) { (void)ud; H->log(ME, "home: Back (Escape)"); cm_home_close(); }
void cm_home_open(void) {
    if (!U || !il_init()) { if (H) H->log(ME, "home: cannot open (kit %s, il2cpp %d)", U ? "ok" : "missing", il_ok); return; }
    Obj v = title_view(); if (!v) { H->log(ME, "home: no title screen"); return; }
    if (hget(h_view) != v || !alive(hget(h_page)) || !alive(hget(h_col))) {
        if (alive(hget(h_page))) cm_destroy(go_of(hget(h_page)));
        if (build_page(v)) return;
    }
    set_active(go_of(hget(h_col)), false);
    set_active(go_of(hget(h_page)), true);
    page_on = 1;
    dsl_esc_push(U, (DSLObj)hget(h_page), home_esc, NULL, 0);
    H->log(ME, "home: page open");
    if (cm_home_on_open) cm_home_on_open();
}
void cm_home_close(void) {
    if (!page_on) return;
    page_on = 0;
    dsl_esc_drop(U, (DSLObj)hget(h_page));
    set_active(go_of(hget(h_page)), false);
    set_active(go_of(hget(h_col)), true);
}
static void on_title(void *ud) { (void)ud; cm_home_open(); }

/* the picture at the left of the title button (owner, v0.1.13): a random recruit drawn by the game (units/mu_look.h:
   a face the recruit pool rolls, a weapon and armour the player can own), a new one each time the title menu shows.
   The loader keeps the box and the label's place (dsl_sdk.h title_button_icon), so the button never moves. The
   character, else the portrait (the game could not compose the character), else nothing. */
#define CM_ICON 40.f                                        /* units (button 52 high): the character about the label's cap height plus a little */
static void on_icon(void *ud, DSLObj box, int fresh) {
    (void)ud; static DSLObj pic;                              /* a new box is empty (the old one went with its button) */
    if (!fresh && pic) U->destroy(pic);
    pic = NULL;
    mu_look u; if (mu_look_random(&u)) { H->log(ME, "home: title icon: the game's tables are not there"); return; }
    const char *how = "character";
    if (!(pic = mu_look_sprite(box, 0, 0, CM_ICON, CM_ICON, &u))) how = (pic = mu_look_avatar(box, 0, 0, CM_ICON, &u)) ? "portrait" : "nothing";
    char g[300] = ""; size_t o = 0;
    for (int i = 0; i < u.ngear; i++) o += (size_t)snprintf(g + o, o < sizeof g ? sizeof g - o : 0, "%s%s", i ? "," : "", u.gear[i]);
    H->log(ME, "home: title icon (%s): %s %s [%s]", fresh ? "new" : "shown again", how, u.portrait, g);
}

int cm_home_test_state(char *out, size_t cap) {
    size_t o = 0; if (out && cap) out[0] = 0;
    int shown = page_on && il_ok == 1 && alive(hget(h_page)) && hget(h_view) == title_view();
    for (int i = 0; i < nbt && out; i++) {
        o += (size_t)snprintf(out + o, o < cap ? cap - o : 0, "%s%s", i ? ";" : "", i < nbt - 1 ? ord[i].label : "Back");
    }
    return shown;
}
/* by the entry's English label (the TR key, not the text on screen), its id, or "Back": the same in every language */
DSLObj cm_home_test_button(const char *label) {
    if (!label) return NULL;
    for (int i = 0; i < nbt; i++) {
        if (i == nbt - 1) { if (!strcmp(label, "Back")) return bt[i]; continue; }
        if (!strcmp(label, ord[i].label) || !strcmp(label, ord[i].id)) return bt[i];
    }
    return NULL;
}

/* ------------------------------------------------------------------ test registry */
#define TMAX 8
static struct { char prefix[16]; cm_test_find_fn find; cm_test_state_fn state; } tr[TMAX]; static int ntr;
int cm_test_register(const char *prefix, cm_test_find_fn find, cm_test_state_fn state) {
    if (!prefix || ntr >= TMAX) return -1;
    snprintf(tr[ntr].prefix, sizeof tr[ntr].prefix, "%s", prefix); tr[ntr].find = find; tr[ntr].state = state; ntr++;
    return 0;
}
DSLObj cm_test_target(const char *name) {
    const char *c = name ? strchr(name, ':') : NULL; if (!c) return NULL;
    for (int i = 0; i < ntr; i++)
        if (strlen(tr[i].prefix) == (size_t)(c - name) && !strncmp(name, tr[i].prefix, (size_t)(c - name)) && tr[i].find) return tr[i].find(c + 1);
    return NULL;
}
size_t cm_test_state(char *out, size_t cap) {
    size_t o = 0; if (!out || !cap) return 0; out[0] = 0;
    for (int i = 0; i < ntr; i++) {
        if (!tr[i].state) continue;
        o += (size_t)snprintf(out + o, o < cap ? cap - o : 0, "%s\"%s\":", o ? "," : "", tr[i].prefix);
        if (o < cap) o += tr[i].state(out + o, cap - o);
    }
    return o < cap ? o : cap - 1;
}
static size_t home_state(char *out, size_t cap) {
    char l[600]; int on = cm_home_test_state(l, sizeof l);
    return (size_t)snprintf(out, cap, "{\"open\":%d,\"buttons\":\"%s\"}", on, l);
}

/* the language changed (title screen, Options): the page is built again with the new texts (open again if it was open);
   the title button's label is the loader's copy, registered again when the loader takes that as an update */
static void lang_changed(void) {
    if (alive(hget(h_page))) {
        int was_on = page_on;
        if (was_on) cm_home_close();
        cm_destroy(go_of(hget(h_page))); hset(&h_page, NULL); hset(&h_view, NULL); nbt = 0;
        if (was_on) cm_home_open();
    }
    if (cm_i18n_loader_relabels()) dsl_title_add_button(H, ME, TR("Units Laboratory"), 110, NULL, on_title, NULL);
}

/* ------------------------------------------------------------------ supported game builds (mod.json) & runtime game info */
#define SUP_BMAX 16
static char sup_builds[SUP_BMAX][32];
static int nsup_builds, sup_any;

static void load_supported_builds(const DSLHost *host, DSLPlugin *self) {
    nsup_builds = 0; sup_any = 0;
    const char *md = cm_mod_dir();
    if (!md || !*md) return;
    char p[1240], e[200];
    snprintf(p, sizeof p, "%s/mod.json", md);
    jv *m = jload(p, e, sizeof e);
    if (!m) { host->log(self, "home: mod.json not read (%s): only host build accepted", e); return; }
    jv *a = jget(m, "game_builds");
    for (size_t i = 0; a && a->t == JN_ARR && i < a->cnt; i++) {
        if (!a->v[i] || a->v[i]->t != JN_STR || !a->v[i]->n) continue;
        if (a->v[i]->n == 1 && a->v[i]->s[0] == '*') { sup_any = 1; continue; }
        if (nsup_builds < SUP_BMAX)
            snprintf(sup_builds[nsup_builds++], sizeof sup_builds[0], "%.*s", (int)a->v[i]->n, a->v[i]->s);
    }
    jfree(m);
    host->log(self, "home: supported game_builds from mod.json: %d%s (host: %s)", nsup_builds, sup_any ? " (*)" : "",
              host->game_build ? host->game_build : "");
}

int cm_build_supported(const char *build_id) {
    if (!build_id || !*build_id) return 0;
    if (H && H->game_build && H->game_build[0] && !strcmp(build_id, H->game_build)) return 1;
    if (sup_any) return 1;
    for (int i = 0; i < nsup_builds; i++) if (!strcmp(build_id, sup_builds[i])) return 1;
    return 0;
}

int cm_game_version(char *out, size_t n) {
    if (!out || !n) return -1;
    out[0] = 0;
    static char cached[64];
    if (cached[0]) { snprintf(out, n, "%s", cached); return 0; }
    if (!H || cm_il_init(H, ME) != 1) return -1;
    cm_m m = cm_il_method("UnityEngine", "Application", "get_version", 0, NULL);
    if (!m.fn) return -1;
    Obj s = CM_CALL(m, Obj, const void *)(m.mi);
    char v[56] = "";
    if (s) cm_il_utf8(s, v, sizeof v);
    if (!v[0]) return -1;
    snprintf(cached, sizeof cached, "%s%s", strncmp(v, "DS_B.", 5) ? "DS_B." : "", v);
    snprintf(out, n, "%s", cached);
    return 0;
}

int cm_game_known(int kind, const char *key) {
    static void *k_dsm, *k_mtree, *k_stree;
    static void *(*f_by_name)(void *, const char *);
    static cm_m m_ready, m_item, m_aff, m_skill, m_prof;
    static int tried;
    if (!key || !*key) return 0;
    if (!H || cm_il_init(H, ME) != 1) return 1;
    if (!tried) {
        tried = 1;
        k_dsm = cm_il_class("Refactor.Util", "DataSheetManager");
        k_mtree = cm_il_class("Refactor", "MainSkillTreeType");
        k_stree = cm_il_class("Refactor", "SubSkillTreeType");
        *(void **)&f_by_name = H->il2cpp_fn ? H->il2cpp_fn("il2cpp_class_get_field_from_name") : NULL;
        m_ready = cm_il_method("Refactor.Util", "DataSheetManager", "get_IsReady", 0, NULL);
        m_item = cm_il_method("Refactor.Util", "DataSheetManager", "GetItemData", 1, "System.String");
        m_aff = cm_il_method("Refactor.Util", "DataSheetManager", "GetAffecterData", 1, "System.String");
        m_skill = cm_il_method("Refactor.Util", "DataSheetManager", "GetSkillData", 1, "System.String");
        m_prof = cm_il_method("Refactor.Util", "DataSheetManager", "GetUnitProfileData", 1, "System.String");
    }
    if (kind == 4) {
        if (!f_by_name || (!k_mtree && !k_stree)) return 1;
        return (k_mtree && f_by_name(k_mtree, key) != NULL) || (k_stree && f_by_name(k_stree, key) != NULL);
    }
    cm_m m = kind == 0 ? m_item : kind == 1 ? m_aff : kind == 2 ? m_skill : kind == 3 ? m_prof : (cm_m){ 0 };
    Obj dsm = k_dsm ? cm_find(k_dsm, true) : NULL;
    if (!m.fn || !cm_alive(dsm) || (m_ready.fn && !CM_CALL(m_ready, bool, Obj, const void *)(dsm, m_ready.mi))) return 1;
    return CM_CALL(m, Obj, Obj, Obj, const void *)(dsm, cm_il_str(key), m.mi) != NULL;
}

int cm_home_init(const DSLHost *host, DSLPlugin *self) {
    H = host; ME = self; U = cm_look_ui(host, self);
    load_supported_builds(host, self);
    cm_test_register("home", cm_home_test_button, home_state);
    if (!U) { host->log(self, "home: no widget kit (loader older than API 3): the Custom Modes button is off"); return 0; }
    int r = dsl_title_add_button(host, self, TR("Units Laboratory"), 110, NULL, on_title, NULL);
    host->log(self, "home: title button \"Custom Modes\" %s", r ? "refused" : "added");
#ifdef DSL_HAS_TITLE_BUTTON_ICON
    if (!r) host->log(self, "home: title icon %s", dsl_title_button_icon(host, self, on_title, NULL, CM_ICON, on_icon) ? "refused (older loader)" : "on");
#endif
    cm_i18n_on_change(lang_changed);
    return 0;
}
