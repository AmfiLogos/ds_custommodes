/* sg_cache - see sg_cache.h */
#include "sg_cache.h"
#include "cm_http.h"
#include "i18n/ds_i18n.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <io.h>
#define mkdir_one(p) _mkdir(p)
#else
#include <unistd.h>
#define mkdir_one(p) mkdir(p, 0755)
#endif

static const char *SCRIPTS[3] = { "data.js", "builder.js", "savegen.js" };
#define SCRIPT_MAX ((size_t)16 << 20)
#define TEMPLATE_MAX ((size_t)64 << 20)

void sgc_init(sgc *c, const char *root) {
    memset(c, 0, sizeof *c);
    snprintf(c->root, sizeof c->root, "%s", root);
    c->timeout_ms = 30000;
}

void sgc_prefer_build(sgc *c, const char *game_build) {
    if (!c) return;
    snprintf(c->prefer_build, sizeof c->prefer_build, "%s", game_build ? game_build : "");
}

void sgc_default_root(const char *pdp, char *out, size_t n) {
#ifdef _WIN32
    snprintf(out, n, "%s\\Mods\\custom-modes\\wiki", pdp);
#else
    snprintf(out, n, "%s/Mods/custom-modes/wiki", pdp);
#endif
}

static void mkdirs(const char *path) {
    char p[1100]; snprintf(p, sizeof p, "%s", path);
    for (char *s = p + 1; *s; s++) if (*s == '/' || *s == '\\') { char k = *s; *s = 0; mkdir_one(p); *s = k; }
    mkdir_one(p);
}

static char *slurp(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long L = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = L >= 0 ? malloc((size_t)L + 1) : NULL;
    if (b && fread(b, 1, (size_t)L, f) != (size_t)L) { free(b); b = NULL; }
    if (b) { b[L] = 0; if (n) *n = (size_t)L; }
    fclose(f);
    return b;
}

/* write to <path>.part then rename over <path> */
static int put_file(const char *path, const char *data, size_t n) {
    char tmp[1100]; snprintf(tmp, sizeof tmp, "%s.part", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) return -1;
    int ok = fwrite(data, 1, n, f) == n;
    if (fclose(f)) ok = 0;
    if (!ok) { remove(tmp); return -1; }
#ifdef _WIN32
    if (!MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING)) { remove(tmp); return -1; }
#else
    if (rename(tmp, path)) { remove(tmp); return -1; }
#endif
    return 0;
}

static int is_digits(const char *s) {
    if (!s || !*s) return 0;
    for (; *s; s++) if (!isdigit((unsigned char)*s)) return 0;
    return 1;
}
static int find_savegen_str(const char *s, size_t n, const char *field, int hex_only, char *out, size_t on) {
    const char *anchor = "\"savegen\"";
    size_t al = strlen(anchor), fl = strlen(field);
    for (size_t i = 0; i + al < n; i++) {
        if (memcmp(s + i, anchor, al)) continue;
        size_t j = i + al;
        while (j < n && isspace((unsigned char)s[j])) j++;
        if (j >= n || s[j] != ':') continue;
        j++;
        while (j < n && isspace((unsigned char)s[j])) j++;
        if (j >= n || s[j] != '{') continue;
        j++;
        size_t lim = j + 256 < n ? j + 256 : n;
        for (; j + fl < lim && s[j] != '}'; j++) {
            if (memcmp(s + j, field, fl)) continue;
            size_t p = j + fl;
            while (p < n && isspace((unsigned char)s[p])) p++;
            if (p >= n || s[p] != ':') continue;
            p++;
            while (p < n && isspace((unsigned char)s[p])) p++;
            if (p >= n || (s[p] != '"' && s[p] != '\'')) continue;
            char q = s[p++];
            size_t k = 0;
            while (p < n && s[p] != q && k + 1 < on) {
                unsigned char ch = (unsigned char)s[p];
                if (hex_only ? !isxdigit(ch) : (ch < 0x20 || ch == '\\')) break;
                out[k++] = s[p++];
            }
            out[k] = 0;
            if (k && p < n && s[p] == q) return 0;
        }
    }
    return -1;
}
int sgc_tag_of_data(const char *d, size_t n, char *out, size_t on) { return find_savegen_str(d, n, "\"tag\"", 1, out, on); }
int sgc_tag_of_savegen(const char *s, size_t n, char *out, size_t on) {
    for (size_t i = 0; i + 4 < n; i++) {
        if (s[i] != 'T' || s[i + 1] != 'A' || s[i + 2] != 'G') continue;
        if (i > 0 && (isalnum((unsigned char)s[i - 1]) || s[i - 1] == '_' || s[i - 1] == '$')) continue;
        size_t j = i + 3;
        if (i > 0 && (s[i - 1] == '"' || s[i - 1] == '\'') && j < n && s[j] == s[i - 1]) j++;
        while (j < n && isspace((unsigned char)s[j])) j++;
        if (j >= n || s[j] != ':') continue;
        j++;
        while (j < n && isspace((unsigned char)s[j])) j++;
        if (j >= n || (s[j] != '\'' && s[j] != '"')) continue;
        char q = s[j++];
        size_t k = 0;
        while (j < n && s[j] != q && isdigit((unsigned char)s[j]) && k + 1 < on) out[k++] = s[j++];
        out[k] = 0;
        if (k && j < n && s[j] == q) return 0;
    }
    return -1;
}

void sgc_sources_free(sg_sources *s) {
    if (!s) return;
    free((char *)s->data_js); free((char *)s->builder_js); free((char *)s->savegen_js);
    memset(s, 0, sizeof *s);
}

static int load_cached(sgc *c, sg_sources *o) {
    char p[1100];
    memset(o, 0, sizeof *o);
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[0]); o->data_js = slurp(p, &o->data_n);
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[1]); o->builder_js = slurp(p, &o->builder_n);
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[2]); o->savegen_js = slurp(p, &o->savegen_n);
    if (!o->data_js || !o->builder_js || !o->savegen_js) { sgc_sources_free(o); return -1; }
    return 0;
}

static int cached_build_tag(sgc *c, char *out, size_t on) {
    char p[1100];
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[2]);
    size_t n = 0; char *s = slurp(p, &n);
    if (s) {
        int rc = sgc_tag_of_savegen(s, n, out, on);
        free(s);
        if (!rc && is_digits(out)) return 0;
    }
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[0]);
    char *d = slurp(p, &n);
    if (!d) return -1;
    int rc = sgc_tag_of_data(d, n, out, on);
    free(d);
    return rc;
}

/* all three or nothing; numeric tags must agree (one deploy), or hex data.js tag + siteVer with numeric savegen.js TAG.
   Returns 0 downloaded, 1 kept exact-match cache (wiki serves another build), -1 error. */
static int download_set(sgc *c, int keep_exact, char *err, size_t errn) {
    cmh_resp r[3]; memset(r, 0, sizeof r);
    int rc = -1;
    for (int i = 0; i < 3; i++) {
        char url[512]; snprintf(url, sizeof url, CM_WIKI "/builder/%s", SCRIPTS[i]);
        if (cmh_get(url, c->timeout_ms, SCRIPT_MAX, &r[i], err, errn)) goto out;
        if (r[i].status != 200 || r[i].n < 1000) { snprintf(err, errn, TR("the wiki did not send its files (error %d)"), r[i].status); goto out; }
    }
    char t1[32], t2[32], sv[64] = "";
    if (sgc_tag_of_data(r[0].body, r[0].n, t1, sizeof t1) || sgc_tag_of_savegen(r[2].body, r[2].n, t2, sizeof t2)) {
        snprintf(err, errn, "%s", TR("the wiki's files do not say which game version they are for")); goto out;
    }
    if (is_digits(t1) && strlen(t1) <= 9) {
        if (strcmp(t1, t2)) { snprintf(err, errn, TR("the wiki is between two updates (data %s, generator %s); try again in a minute"), t1, t2); goto out; }
    } else if (!is_digits(t2) || find_savegen_str(r[0].body, r[0].n, "\"siteVer\"", 0, sv, sizeof sv)) {
        snprintf(err, errn, TR("the wiki is between two updates (data %s, generator %s); try again in a minute"), t1, t2); goto out;
    }
    if (keep_exact && c->prefer_build[0] && strcmp(t2, c->prefer_build)) { rc = 1; goto out; }
    char dir[1100]; snprintf(dir, sizeof dir, "%s/builder", c->root); mkdirs(dir);
    for (int i = 0; i < 3; i++) {
        char p[1100]; snprintf(p, sizeof p, "%s/%s", dir, SCRIPTS[i]);
        if (put_file(p, r[i].body, r[i].n)) { snprintf(err, errn, TR("could not save the wiki's files on this computer (%s)"), strerror(errno)); goto out; }
    }
    rc = 0;
out:
    for (int i = 0; i < 3; i++) cmh_free(&r[i]);
    return rc;
}

int sgc_scripts(sgc *c, long max_age_s, sg_sources *out, char *status, size_t sn, char *err, size_t errn) {
    char p[1100], e2[300] = "", ctag[32] = "";
    snprintf(p, sizeof p, "%s/builder/%s", c->root, SCRIPTS[0]);
    struct stat st;
    int have = stat(p, &st) == 0;
    int have_exact = have && c->prefer_build[0] && !cached_build_tag(c, ctag, sizeof ctag) && !strcmp(ctag, c->prefer_build);
    long age = have ? (long)(time(NULL) - st.st_mtime) : -1;
    int want = !have || (max_age_s >= 0 && (age > max_age_s || (c->prefer_build[0] && ctag[0] && !have_exact)));
    const char *what = "cached";
    if (want) {
        int dr = download_set(c, have_exact, e2, sizeof e2);
        if (dr == 0) what = "downloaded";
        else if (dr == 1) what = "cached";
        else if (!have) { snprintf(err, errn, "%s", e2); return -1; }
        else what = "offline";
    }
    if (load_cached(c, out)) {
        /* a damaged set: one fresh try */
        if (download_set(c, 0, e2, sizeof e2) || load_cached(c, out)) { snprintf(err, errn, TR("the cached wiki files are unreadable: %s"), e2); return -1; }
        what = "downloaded";
    }
    if (status && sn) {
        if (!strcmp(what, "offline")) {
            char d[32]; struct tm tmv; time_t mt = st.st_mtime;
#ifdef _WIN32
            localtime_s(&tmv, &mt);
#else
            localtime_r(&mt, &tmv);
#endif
            strftime(d, sizeof d, "%Y-%m-%d", &tmv);
            snprintf(status, sn, "offline: using the wiki files from %s (%s)", d, e2);
        } else snprintf(status, sn, "%s", what);
    }
    return 0;
}

/* "<lowercase/_ name>_<digits>.json" only: the name goes into a path and a URL */
static int good_template_name(const char *f) {
    const char *u = strrchr(f, '_'), *dot = strrchr(f, '.');
    if (!u || !dot || dot < u || strcmp(dot, ".json") || u == f) return 0;
    for (const char *s = f; s < u; s++) if (!(islower((unsigned char)*s) || *s == '_')) return 0;
    for (const char *s = u + 1; s < dot; s++) if (!isdigit((unsigned char)*s)) return 0;
    return dot > u + 1;
}
/* a complete JSON object (a cut-off download ends mid-file) */
static int looks_complete(const char *s, size_t n) {
    size_t a = 0; while (a < n && isspace((unsigned char)s[a])) a++;
    while (n > a && isspace((unsigned char)s[n - 1])) n--;
    return n > a + 1 && s[a] == '{' && s[n - 1] == '}';
}

int sgc_template(void *user, const char *file, char **text, size_t *len, char *err, size_t errn) {
    sgc *c = user;
    *text = NULL; *len = 0;
    if (!good_template_name(file)) { snprintf(err, errn, "bad template name %.80s", file); return -1; }
    char dir[1100], p[1200];
    snprintf(dir, sizeof dir, "%s/saves", c->root);
    snprintf(p, sizeof p, "%s/%s", dir, file);
    size_t n = 0; char *t = slurp(p, &n);
    if (t && looks_complete(t, n)) { *text = t; *len = n; return 0; }
    free(t);
    char url[512]; snprintf(url, sizeof url, CM_WIKI "/assets/saves/%s", file);
    cmh_resp r;
    if (cmh_get(url, c->timeout_ms * 4, TEMPLATE_MAX, &r, err, errn)) return -1;
    if (r.status != 200 || !looks_complete(r.body, r.n)) {
        snprintf(err, errn, "%s", r.status == 200 ? TR("a file from the wiki arrived incomplete") : TR("the wiki is missing a file for this fight"));
        cmh_free(&r); return -1;
    }
    mkdirs(dir);
    put_file(p, r.body, r.n);          /* a cache that cannot be written still serves this run */
    *text = r.body; *len = r.n;
    return 0;
}
