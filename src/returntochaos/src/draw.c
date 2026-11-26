/* 日本語の文を描く。英数字はゲームの字（元の DrawText）、それ以外は東雲フォントで、どちらも 1 字 1 マス */
#include "rtcjp.h"

typedef struct {
    uint8_t *bits;
    int pitch, w, h, bpp;
    void *surf;
    int locked;
} Lk;

static int lock_bmp(void *bmp, Lk *lk)
{
    uint32_t *b = (uint32_t *)bmp;
    uint8_t *s;
    int r;
    if (!b) return 0;
    s = (uint8_t *)(b[1] ? b[1] : b[0]);
    if (!s) { tlog("LOCKFAIL nosurf bmp=%p %08x %08x %08x %08x %08x %08x", bmp, b[0], b[1], b[2], b[3], b[4], b[5]); return 0; }
    r = ((int (__fastcall *)(void *, void *))RTC_SURF_LOCK)(s, 0);
    lk->surf = s;
    lk->locked = r > 0;
    lk->bits = *(uint8_t **)(s + 0x28);
    lk->pitch = *(int *)(s + 0x14);
    lk->h = *(int *)(s + 0x0c);
    lk->w = *(int *)(s + 0x10);
    lk->bpp = *(int *)(s + 0x58) / 8;
    if (!lk->bits || lk->bpp < 2 || lk->bpp > 4) {
        tlog("LOCKFAIL r=%d bits=%p bpp=%d surf=%p bmp=%p", r, lk->bits, lk->bpp, s, bmp);
        if (lk->locked) ((void (__fastcall *)(void *, void *))RTC_SURF_UNLOCK)(s, 0);
        return 0;
    }
    return 1;
}

static void unlock_bmp(Lk *lk)
{
    if (lk->locked) ((void (__fastcall *)(void *, void *))RTC_SURF_UNLOCK)(lk->surf, 0);
}

static uint32_t getpx(Lk *lk, int x, int y)
{
    uint8_t *p = lk->bits + y * lk->pitch + x * lk->bpp;
    if (lk->bpp == 4) return *(uint32_t *)p;
    if (lk->bpp == 3) return p[0] | (p[1] << 8) | (p[2] << 16);
    return *(uint16_t *)p;
}

static void putpx(Lk *lk, int x, int y, uint32_t v)
{
    uint8_t *p;
    if (x < 0 || y < 0 || x >= lk->w || y >= lk->h) return;
    p = lk->bits + y * lk->pitch + x * lk->bpp;
    if (lk->bpp == 4) *(uint32_t *)p = v;
    else if (lk->bpp == 3) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); p[2] = (uint8_t)(v >> 16); }
    else *(uint16_t *)p = (uint16_t)v;
}

/* 字の色を調べる。字の一覧の絵の色は描くときに変換されるので、ゲームに実際に「A」を 1 字描かせて、
   変わった画素でいちばん多い色を取り、元の画素は戻す。色（と描き方）ごとに覚えておく */
#define NCOLCACHE 64
static struct { void *bmp; int flags; uint32_t fg; int ok; } g_col[NCOLCACHE];
static int g_ncol;

static int font_colour(RtcFont *f, void *dest, int col, int flags, int x, int y, uint32_t *fg)
{
    void *bmp;
    Lk lk;
    int i, gx, gy, best = 0, nv = 0, w, h;
    uint32_t save[32 * 32], vals[64];
    int cnt[64];
    if (col < 0 || col >= 64 || f->cw > 32 || f->ch > 32) return 0;
    bmp = f->bmp[col];
    if (!bmp || IsBadReadPtr(bmp, 8)) { tlog("COLFAIL nobmp col=%d", col); return 0; }
    for (i = 0; i < g_ncol; i++)
        if (g_col[i].bmp == bmp && g_col[i].flags == flags) { *fg = g_col[i].fg; return g_col[i].ok; }
    if (!lock_bmp(dest, &lk)) { tlog("COLFAIL lock1 col=%d dest=%p", col, dest); return 0; }
    w = f->cw; h = f->ch;
    if (x > lk.w - w) x = lk.w - w;
    if (y > lk.h - h) y = lk.h - h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (gy = 0; gy < h; gy++) for (gx = 0; gx < w; gx++) save[gy * w + gx] = getpx(&lk, x + gx, y + gy);
    unlock_bmp(&lk);
    orig_DrawText(f, 0, dest, "A", x, y, col, flags, 0);
    if (!lock_bmp(dest, &lk)) return 0;
    for (gy = 0; gy < h; gy++)
        for (gx = 0; gx < w; gx++) {
            uint32_t v = getpx(&lk, x + gx, y + gy);
            if (v == save[gy * w + gx]) continue;
            for (i = 0; i < nv && vals[i] != v; i++);
            if (i == nv && nv < 64) { vals[nv] = v; cnt[nv++] = 0; }
            if (i < nv) cnt[i]++;
            putpx(&lk, x + gx, y + gy, save[gy * w + gx]);
        }
    unlock_bmp(&lk);
    for (i = 1; i < nv; i++) if (cnt[i] > cnt[best]) best = i;
    if (nv == 0) { tlog("COLFAIL nv=0 col=%d fl=%d x=%d y=%d surf %dx%d", col, flags, x, y, lk.w, lk.h); return 0; }     /* 背景と同じ色で描かれた場合などは、覚えずに次に試す */
    i = g_ncol < NCOLCACHE ? g_ncol++ : (int)((uintptr_t)bmp >> 4) % NCOLCACHE;
    g_col[i].bmp = bmp;
    g_col[i].flags = flags;
    g_col[i].ok = 1;
    g_col[i].fg = vals[best];
    *fg = g_col[i].fg;
    tlog("COL	%d	fl=%d	fg=%08x	n=%d", col, flags, g_col[i].fg, nv);
    return 1;
}

/* 日本語 1 字の大きさ（小さいフォントでは 12 ドットのまま 2 マス使う） */
static int jw(RtcFont *f) { return f->cw < 8 ? f->cw * 2 : f->cw; }
static int jh(RtcFont *f) { return f->ch < 8 ? 12 : f->ch; }

static void put_glyph(Lk *lk, RtcFont *f, int x, int y, const uint8_t *g, uint32_t fg)
{
    int gx, gy, W = jw(f), H = jh(f);
    y -= H - f->ch;           /* 下をそろえる */
    for (gy = 0; gy < H; gy++) {
        int sy = gy * 12 / H;
        uint16_t row = (uint16_t)((g[sy * 2] << 8) | g[sy * 2 + 1]);
        for (gx = 0; gx < W; gx++) {
            int sx = gx * 12 / W;
            if (row & (0x8000 >> sx)) putpx(lk, x + gx, y + gy, fg);
        }
    }
}

static int is_ascii(WCHAR c) { return c >= 0x20 && c < 0x7f; }

/* 1 行を描く（\\ の手前まで）。英数字の続きは元の DrawText にまとめて渡す */
static void draw_line(RtcFont *f, void *dest, const WCHAR *w, int n, int x, int y, int col, int flags)
{
    int i = 0;
    Lk lk;
    uint32_t fg;
    int have = 0;
    while (i < n) {
        if (is_ascii(w[i])) {
            char buf[256];
            int k = 0, x0 = x;
            while (i < n && is_ascii(w[i]) && k < 255) { buf[k++] = (char)w[i++]; x += f->cw; }
            buf[k] = 0;
            /* ゲームの描き方はロック中の面に描けないことがあるので、いったん外す */
            if (have > 0) { unlock_bmp(&lk); have = 0; }
            orig_DrawText(f, 0, dest, buf, x0, y, col, flags, 0);
            continue;
        }
        if (w[i] != 0x3000) {
            const uint8_t *g = glyph_get(w[i]);
            if (g) {
                if (!have) have = font_colour(f, dest, col, flags, x, y, &fg) && lock_bmp(dest, &lk) ? 1 : -1;
                if (have > 0) put_glyph(&lk, f, x, y, g, fg);
            }
        }
        x += jw(f);
        i++;
    }
    if (have > 0) unlock_bmp(&lk);
}

void draw_text_ja(RtcFont *f, void *dest, const WCHAR *w, int x, int y, int col, int flags, int align)
{
    int lines = 1, li;
    const WCHAR *p;
    for (p = w; *p; p++) if (*p == '\\') lines++;
    if ((char)align == 3) y -= ((f->gap[0] + f->ch) * lines) / 2;
    for (li = 0; ; li++) {
        int n = 0, lx = x, pw = 0;
        while (w[n] && w[n] != '\\') { pw += is_ascii(w[n]) ? f->cw : jw(f); n++; }
        if ((char)align == 1) lx = x - pw;
        else if ((char)align == 2 || (char)align == 3) lx = x - pw / 2;
        draw_line(f, dest, w, n, lx, y, col, flags);
        if (!w[n]) break;
        w += n + 1;
        y += f->ch + (li < 3 ? f->gap[li] : f->gap[0]);
    }
}
