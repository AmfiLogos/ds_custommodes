// mu_init.c - My Units' entry point in custom-modes.dylib (cm_units_init, PLAN_V13 section 4) and its test hooks.
#include "mu_ui.h"
#include "mu_link.h"
#include "myunits.h"
#include "pvp_build.h"
#include "cm_home.h"
#include "cm_il.h"
#include "mu_save.h"
#include "fe/fe_json.h"
#include "cm_i18n.h"
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void mu_window_open(void);
DSLObj mu_window_test_find(const char *n);
size_t mu_window_test_state(char *out, size_t cap);
void mu_window_relang(void);
static void units_relang(void) { mu_window_relang(); }
void mu_warm_start(void);

/* Resolve Application.version lazily after UnityPlayer/PlayerSettings is up: calling Application.get_version()
   during dsl_plugin_init (right after il2cpp_init) crashes on Windows with NULL + 0x3d8 in UnityPlayer.dll. */
static int ver_synced;
static void sync_game_version(void) {
    if (ver_synced) return;
    char gv[64];
    if (!cm_game_version(gv, sizeof gv)) {
        pb_set_game_version(gv);
        ver_synced = 1;
    }
}
static void on_home_open(void) {
    sync_game_version();
    mu_warm_start();
}
#if defined(DSL_API_VERSION) && DSL_API_VERSION >= 7
static void on_scene_ev(void *ud, const DSLEvent *ev) {
    (void)ud;
    if (!ver_synced && ev && (ev->scene == DSL_SCENE_TITLE || ev->scene == DSL_SCENE_WORLD))
        sync_game_version();
}
#endif

void cm_units_init(const DSLHost *host, DSLPlugin *self) {
    mu_ui_init(host, self);
    mu_set_game_build(host && host->game_build ? host->game_build : NULL);
    pb_set_known_check(cm_game_known);
    fe_log_hook = mu_log;                                                /* the detail behind short save / link / My Units messages */
#if defined(DSL_API_VERSION) && DSL_API_VERSION >= 7
    dsl_on_event(host, self, DSL_EV_SCENE, 0, NULL, on_scene_ev, NULL);
#endif
    if (!mu_kit()) { host->log(self, "My Units: no widget kit (loader older than API 3)"); return; }
    cm_home_add("my-units", TR_NOOP("My Units"), NULL, 10, mu_window_open);
    cm_home_on_open = on_home_open;                                      /* sync game version + load icons ahead while the page shows */
    cm_i18n_on_change(units_relang);
    cm_test_register("mu", mu_window_test_find, mu_window_test_state);
}

/* ------------------------------------------------------------------ test calls (driver "call": int fn(s, out, cap)) */
#define TEST_API __attribute__((visibility("default")))
TEST_API int mu_test_clip(const char *s, char *out, size_t cap) {          /* the DSMP_CLIP_PB test pasteboard ("" = empty) */
    int rc = mu_clip_test_put(s ? s : "");
    snprintf(out, cap, "%d", rc);
    return rc;
}
/* every text and icon of the cards on screen: inside its card? texts: rendered width <= box width? */
typedef struct { float x, y, z; } V3f;
typedef struct { V3f c, e; } Bounds;
TEST_API int mu_test_overflow(const char *s, char *out, size_t cap) {
    (void)s;
#ifdef _WIN32
    int (*rect)(DSLObj, float *) = NULL;                                  /* tests run on the Mac */
#else
    int (*rect)(DSLObj, float *) = (int (*)(DSLObj, float *))dlsym(RTLD_DEFAULT, "dsl_ui_test_rect");
#endif
    if (!rect) { snprintf(out, cap, "no dsl_ui_test_rect"); return -1; }
    static cm_m m_bounds; if (!m_bounds.fn) m_bounds = cm_il_method("TMPro", "TMP_Text", "get_textBounds", 0, NULL);
    void *k_tmp = cm_il_class("TMPro", "TMP_Text");
    const mu_drawn *d; int n = mu_drawn_list(&d), bad = 0, texts = 0, icons = 0, cut = 0; size_t o = 0;
    o += (size_t)snprintf(out + o, cap - o, "[");
    for (int i = 0; i < n; i++) {
        float r[4], c[4]; DSLObj card = d[i].card >= 0 ? mu_drawn_card(d[i].card) : NULL;
        if (rect(d[i].o, r) <= 0) continue;                                  /* not shown */
        if (card && rect(card, c) <= 0) continue;
        int out_of = card && (r[0] < c[0] - 1 || r[1] < c[1] - 1 || r[2] > c[2] + 1 || r[3] > c[3] + 1);
        if (!card) memcpy(c, r, sizeof c);
        float bw = 0, boxw = 0;
        if (d[i].is_text) {
            texts++;
            Obj t = cm_text_of(d[i].o); (void)k_tmp;
            if (t && m_bounds.fn) { Bounds b = CM_CALL(m_bounds, Bounds, Obj, const void *)(t, m_bounds.mi); bw = 2 * b.e.x; }
            cm_rect_size(t ? cm_tr(t) : d[i].o, &boxw, NULL);
            if (bw > boxw + 1) out_of = 1;
            if (cm_text_truncated(d[i].o)) cut++;
        } else icons++;
        if (out_of) {
            bad++;
            if (o + 200 < cap) o += (size_t)snprintf(out + o, cap - o, "%s{\"card\":%d,\"text\":%d,\"r\":[%.0f,%.0f,%.0f,%.0f],\"c\":[%.0f,%.0f,%.0f,%.0f],\"bw\":%.1f,\"boxw\":%.1f}",
                                                     bad > 1 ? "," : "", d[i].card, d[i].is_text, r[0], r[1], r[2], r[3], c[0], c[1], c[2], c[3], bw, boxw);
        }
    }
    if (o + 100 < cap) o += (size_t)snprintf(out + o, cap - o, "] texts %d icons %d ellipsis %d outside %d", texts, icons, cut, bad);
    return bad;
}

/* ------------------------------------------------------------------ rig commands (multiplayer's test socket, "mu_" prefix;
   registered by cm_module.c when multiplayer runs; test control only): mu_open (My Units), mu_state, mu_overflow.
   Returns malloc'd JSON. */
static char *dupf(const char *fmt, const char *a) { size_t n = strlen(fmt) + (a ? strlen(a) : 0) + 1; char *s = malloc(n); if (s) snprintf(s, n, fmt, a ? a : ""); return s; }
char *mu_rig_exec(const char *cmd, const char *line) {
    static char out[32768];
    if (!strcmp(cmd, "mu_open")) { void mu_window_open(void); mu_window_open(); mu_window_test_state(out, sizeof out); return dupf("%s", out); }
    if (!strcmp(cmd, "mu_state")) { mu_window_test_state(out, sizeof out); return dupf("%s", out); }
    if (!strcmp(cmd, "mu_overflow")) {
        static char o2[16384]; int bad = mu_test_overflow("", o2, sizeof o2);
        char e[17000]; size_t n = 0; for (const char *c = o2; *c && n + 2 < sizeof e; c++) { if (*c == '"' || *c == '\\') e[n++] = '\\'; e[n++] = *c; } e[n] = 0;
        char *s = malloc(n + 64); if (s) snprintf(s, n + 64, "{\"outside\":%d,\"detail\":\"%s\"}", bad, e); return s;
    }
    return NULL;
}
