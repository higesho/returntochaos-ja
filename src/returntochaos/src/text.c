/* 訳の表を引く。完全に一致する文と、%s・%i などを含む型（パターン）の両方を扱う */
#include "rtcjp.h"
#include <string.h>
#include <stdlib.h>

typedef struct { const char *en; WCHAR *ja; int pat; } Ent;

int text_strict;                 /* 1 なら完全一致と型だけで引く（エディタ用） */
static Ent *g_ent;
static int g_nent;
static int *g_hash;            /* 完全一致用の開番地法の表（添字、-1 は空） */
static int g_hsize;
static int *g_pat;             /* 型の添字（字の長い順） */
static int g_npat;
static const WCHAR *g_gch;     /* 字の一覧（昇順） */
static const uint8_t *g_gbm;
static int g_ng;

static uint32_t hstr(const char *s)
{
    uint32_t h = 2166136261u;
    while (*s) h = (h ^ (uint8_t)*s++) * 16777619u;
    return h;
}

static WCHAR *u8to16(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, NULL, 0);
    WCHAR *w = (WCHAR *)malloc(n * sizeof(WCHAR));
    MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    return w;
}

static int lit_len(const char *s)
{
    int n = 0;
    for (; *s; s++) {
        if (*s == '%' && s[1]) { s++; if (*s == '*') s++; continue; }
        n++;
    }
    return n;
}

static int lit_letters(const char *s)
{
    int n = 0;
    for (; *s; s++) {
        if (*s == '%' && s[1]) {
            const char *t = s + 1;
            while (*t >= 'A' && *t <= 'Z' || *t == '_' || *t == '-') t++;
            if (*t == '%' && t > s + 1) { s = t; continue; }   /* %MEMBER_1% など */
            s++; if (*s == '*') s++;
            while (*s >= '0' && *s <= '9') s++;
            continue;
        }
        if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) n++;
    }
    return n;
}

static int cmp_pat(const void *a, const void *b)
{
    return lit_len(g_ent[*(const int *)b].en) - lit_len(g_ent[*(const int *)a].en);
}

int text_init(const uint8_t *d, int len)
{
    uint32_t n, g, plen, i;
    const uint8_t *ents, *pool;
    if (len < 16 || memcmp(d, "RTJ1", 4)) return 0;
    n = *(uint32_t *)(d + 8);
    g = *(uint32_t *)(d + 12);
    ents = d + 16;
    g_gch = (const WCHAR *)(ents + n * 8);
    g_gbm = (const uint8_t *)(g_gch + g);
    g_ng = g;
    plen = *(uint32_t *)(g_gbm + g * 24);
    pool = g_gbm + g * 24 + 4;
    (void)plen;
    g_ent = (Ent *)calloc(n, sizeof(Ent));
    g_hsize = 1;
    while (g_hsize < (int)n * 2 + 16) g_hsize <<= 1;
    g_hash = (int *)malloc(g_hsize * sizeof(int));
    memset(g_hash, 0xff, g_hsize * sizeof(int));
    g_pat = (int *)malloc((n + 1) * sizeof(int));
    for (i = 0; i < n; i++) {
        Ent *e = &g_ent[i];
        e->en = (const char *)pool + ((uint32_t *)ents)[i * 2];
        e->ja = u8to16((const char *)pool + ((uint32_t *)ents)[i * 2 + 1]);
        e->pat = strchr(e->en, '%') != NULL;
        /* 字がほとんど無い型（%s だけなど）は何にでも当たるので使わない */
        if (e->pat && lit_letters(e->en) >= 2) g_pat[g_npat++] = i;
        {
            uint32_t h = hstr(e->en) & (g_hsize - 1);
            while (g_hash[h] >= 0) h = (h + 1) & (g_hsize - 1);
            g_hash[h] = i;
        }
    }
    g_nent = n;
    qsort(g_pat, g_npat, sizeof(int), cmp_pat);
    return 1;
}

static const WCHAR *exact(const char *s)
{
    uint32_t h;
    if (!g_hash) return NULL;
    h = hstr(s) & (g_hsize - 1);
    while (g_hash[h] >= 0) {
        if (!strcmp(g_ent[g_hash[h]].en, s)) return g_ent[g_hash[h]].ja;
        h = (h + 1) & (g_hsize - 1);
    }
    return NULL;
}

/* ---- 型の照合 ---- */
#define MAXCAP 8
typedef struct { const char *p; int n; } Cap;

static int is_num(char c) { return c >= '0' && c <= '9'; }

static int match(const char *f, const char *s, Cap *cap, int nc)
{
    for (;;) {
        if (*f == '%' && f[1] == '%') {
            if (*s != '%') return -1;
            f += 2; s++;
            continue;
        }
        if (*f == '%') {
            const char *t;
            char k;
            f++;
            if (*f == '*') {  /* %*i: 空白で詰めた数 */
                f++;
                k = *f++;
                t = s;
                while (*t == ' ') t++;
                if (*t == '-') t++;
                if (!is_num(*t)) return -1;
                while (is_num(*t)) t++;
                if (nc < MAXCAP) { cap[nc].p = s; cap[nc].n = (int)(t - s); }
                nc++; s = t;
                continue;
            }
            while (is_num(*f)) f++;   /* %02i など */
            k = *f++;
            if (k == 'i' || k == 'd' || k == 'u') {
                t = s;
                if (*t == '-') t++;
                if (!is_num(*t)) return -1;
                while (is_num(*t)) t++;
                if (nc < MAXCAP) { cap[nc].p = s; cap[nc].n = (int)(t - s); }
                nc++; s = t;
                continue;
            }
            if (k == 'c') {
                if (!*s) return -1;
                if (nc < MAXCAP) { cap[nc].p = s; cap[nc].n = 1; }
                nc++; s++;
                continue;
            }
            if (k == 's') {   /* 短い順に試す（空は不可） */
                for (t = s + 1; ; t++) {
                    int r;
                    if (nc < MAXCAP) { cap[nc].p = s; cap[nc].n = (int)(t - s); }
                    r = match(f, t, cap, nc + 1);
                    if (r >= 0) return r;
                    if (!*t) return -1;
                }
            }
            return -1;
        }
        if (*f != *s) return -1;
        if (!*f) return nc;
        f++; s++;
    }
}

/* 結果の文を作る。訳の中の %s・%i など（%1〜%9 は番号指定）を、取り出した部分（訳せる語は訳す）に置き換える */
static WCHAR *fill(const WCHAR *ja, const char *en, Cap *cap, int nc)
{
    WCHAR buf[2048];
    int o = 0, next = 0;
    (void)en;
    while (*ja && o < 2000) {
        if (*ja == '%' && ja[1] == '%') { buf[o++] = '%'; ja += 2; continue; }
        if (*ja == '%' && ja[1]) {
            int idx;
            ja++;
            if (*ja >= '1' && *ja <= '9') { idx = *ja - '1'; ja++; }
            else {
                idx = next++;
                if (*ja == '*') ja++;
                while (*ja >= '0' && *ja <= '9') ja++;
                if (*ja) ja++;
            }
            if (idx < nc && idx < MAXCAP) {
                char tmp[512];
                const WCHAR *tr;
                int n = cap[idx].n < 511 ? cap[idx].n : 511;
                memcpy(tmp, cap[idx].p, n);
                tmp[n] = 0;
                tr = exact(tmp);
                if (tr) {
                    while (*tr && o < 2000) buf[o++] = *tr++;
                } else {
                    int i;
                    for (i = 0; i < n && o < 2000; i++) buf[o++] = (uint8_t)tmp[i];
                }
            }
            continue;
        }
        buf[o++] = *ja++;
    }
    buf[o] = 0;
    {
        WCHAR *r = (WCHAR *)malloc((o + 1) * sizeof(WCHAR));
        memcpy(r, buf, (o + 1) * sizeof(WCHAR));
        return r;
    }
}

/* 型で作った結果の置き場（同じ文を毎フレーム作り直さないように） */
#define CACHE 512
static struct { char *en; WCHAR *ja; } g_cache[CACHE];
static int g_cpos;

static WCHAR *wdup_ascii(const char *s, int n)
{
    WCHAR *w = (WCHAR *)malloc((n + 1) * sizeof(WCHAR));
    int i;
    for (i = 0; i < n; i++) w[i] = (uint8_t)s[i];
    w[n] = 0;
    return w;
}

static WCHAR *join3(const WCHAR *a, const WCHAR *mid, const WCHAR *b, const WCHAR *tail)
{
    int la = lstrlenW(a), lm = lstrlenW(mid), lb = lstrlenW(b), lt = lstrlenW(tail);
    WCHAR *w = (WCHAR *)malloc((la + lm + lb + lt + 1) * sizeof(WCHAR));
    memcpy(w, a, la * 2);
    memcpy(w + la, mid, lm * 2);
    memcpy(w + la + lm, b, lb * 2);
    memcpy(w + la + lm + lb, tail, (lt + 1) * 2);
    return w;
}

/* 1 行（\ を含まない）を訳す。訳せなければ NULL。返す文は malloc したもの */
static WCHAR *one(const char *s)
{
    const WCHAR *r = exact(s);
    int i, n = (int)strlen(s);
    char buf[512];
    if (r) return _wcsdup(r);
    for (i = 0; i < g_npat; i++) {
        Cap cap[MAXCAP];
        const Ent *e = &g_ent[g_pat[i]];
        int nc;
        if (e->en[0] != '%' && e->en[0] != s[0]) continue;
        nc = match(e->en, s, cap, 0);
        if (nc >= 0) return fill(e->ja, s, cap, nc);
    }
    if (n >= 511 || text_strict) return NULL;
    /* 「名前 称号」のように、空白で 2 つに分けると両方とも訳がある文 */
    {
        const char *sp;
        for (sp = strchr(s, ' '); sp; sp = strchr(sp + 1, ' ')) {
            const WCHAR *x, *y;
            int k = (int)(sp - s);
            if (k <= 0) continue;
            memcpy(buf, s, k);
            buf[k] = 0;
            x = exact(buf);
            y = x ? exact(sp + 1) : NULL;
            if (x && y) return join3(x, L" ", y, L"");
        }
    }
    /* 「名前(状態)」「名前 (状態)」 */
    if (n > 3 && s[n - 1] == ')') {
        const char *op = strrchr(s, '(');
        if (op && op > s) {
            const WCHAR *x, *y;
            int k = (int)(op - s);
            int sp = s[k - 1] == ' ';
            memcpy(buf, s, k - sp);
            buf[k - sp] = 0;
            x = exact(buf);
            memcpy(buf, op + 1, n - k - 2);
            buf[n - k - 2] = 0;
            y = exact(buf);
            if (x || y) {
                WCHAR *xa = x ? NULL : wdup_ascii(s, k - sp), *ya = y ? NULL : wdup_ascii(buf, lstrlenA(buf)), *w;
                w = join3(x ? x : xa, L"（", y ? y : ya, L"）");
                free(xa); free(ya);
                return w;
            }
        }
    }
    return NULL;
}

/* 複数行の文は、行ごとに訳す（訳せない行はそのまま） */
static WCHAR *multi(const char *s)
{
    WCHAR out[2048];
    int o = 0, any = 0;
    const char *p = s;
    for (;;) {
        const char *e = strchr(p, '\\');
        int n = e ? (int)(e - p) : (int)strlen(p);
        char line[512];
        WCHAR *t = NULL;
        if (n < 511) {
            memcpy(line, p, n);
            line[n] = 0;
            t = n ? one(line) : NULL;
        }
        if (t) {
            int k = lstrlenW(t);
            if (o + k < 2000) { memcpy(out + o, t, k * 2); o += k; }
            free(t);
            any = 1;
        } else {
            int k;
            for (k = 0; k < n && o < 2000; k++) out[o++] = (uint8_t)p[k];
        }
        if (!e) break;
        if (o < 2000) out[o++] = '\\';
        p = e + 1;
    }
    out[o] = 0;
    return any ? _wcsdup(out) : NULL;
}

const WCHAR *text_lookup(const char *s)
{
    const WCHAR *r;
    WCHAR *w;
    int i;
    if (!s || !*s || !g_ent) return NULL;
    r = exact(s);
    if (r) return r;
    for (i = 0; i < CACHE; i++)
        if (g_cache[i].en && !strcmp(g_cache[i].en, s)) return g_cache[i].ja;
    w = strchr(s, '\\') ? NULL : one(s);
    if (!w && strchr(s, '\\')) {
        /* 丸ごとの型を先に試す */
        for (i = 0; i < g_npat && !w; i++) {
            Cap cap[MAXCAP];
            const Ent *e = &g_ent[g_pat[i]];
            int nc;
            if (!strchr(e->en, '\\') || (e->en[0] != '%' && e->en[0] != s[0])) continue;
            nc = match(e->en, s, cap, 0);
            if (nc >= 0) w = fill(e->ja, s, cap, nc);
        }
        if (!w && !text_strict) w = multi(s);
    }
    /* 訳の無い文も覚えておく（何度も型を試さないように） */
    i = g_cpos++ % CACHE;
    free(g_cache[i].en);
    free((void *)g_cache[i].ja);
    g_cache[i].en = _strdup(s);
    g_cache[i].ja = w;
    return w;
}

const uint8_t *glyph_get(WCHAR c)
{
    int lo = 0, hi = g_ng - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (g_gch[m] == c) return g_gbm + m * 24;
        if (g_gch[m] < c) lo = m + 1; else hi = m - 1;
    }
    return NULL;
}
