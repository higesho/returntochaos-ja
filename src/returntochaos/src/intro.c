/* カオスの逆襲の導入の絵（640×400 の 8 枚）のうち、英文が描き込まれた 5 枚に日本語を描く。
   RTC.exe は libpng13.dll を GetProcAddress で使い、png_read_png のあと png_get_rows で行を受け取って
   BMP に直す。その png_get_rows を差し替え、受け取った行（BGR、1 点 3 バイト）が対象の絵なら、
   英文を消して訳を描く。 */
#include <string.h>
#include "rtcjp.h"

#define RTC_IAT_GETPROCADDRESS 0x4db118   /* RTC.exe の取り込み表の GetProcAddress */

typedef void *(__cdecl *png_get_rows_t)(void *png, void *info);
typedef uint32_t (__cdecl *png_get_u32_t)(void *png, void *info);
typedef uint8_t (__cdecl *png_get_u8_t)(void *png, void *info);

static FARPROC (WINAPI *orig_GetProcAddress)(HMODULE, LPCSTR);
static png_get_rows_t orig_get_rows;
static png_get_u32_t get_width, get_height;
static png_get_u8_t get_channels;

/* 絵ごとの決まり: 元の絵の指紋（BGR の行を並べた FNV-1a）、地が青か、英文を消す範囲、訳を描く左上 */
typedef struct {
    uint32_t hash;
    int blue;
    int x0, y0, x1, y1;
    int tx, ty;
    const char *key;
} Scene;

static const Scene g_scene[] = {
    {0x3574add1, 1,   0,  14, 640,  96,  26,  26, "#CSBINTRO2"},
    {0x17742b29, 1,   0, 288, 640, 400,  62, 300, "#CSBINTRO3"},
    {0x27c17b71, 1,   0,  12, 640, 210,  24,  24, "#CSBINTRO4"},
    {0x54daf389, 1,   0, 148, 640, 232,  48, 160, "#CSBINTRO5"},
    {0xbf79ec15, 0, 320,  48, 640, 134, 332,  60, "#CSBINTRO6"},
};

#define W 640
#define H 400
#define LINE_PITCH 38
#define SCALE 2

/* 英文の点か: 青い絵では赤みのある点すべて（字と、地の色と混ざった縁）、赤い絵では明るい赤
   （地は 32、ひびは 50〜64、字とその縁は 140 以上） */
static int is_text(const uint8_t *p, int blue)
{
    return blue ? p[2] > p[0] : p[2] >= 100;
}

static uint8_t g_mask[H][W];

/* (x,y) から (dx,dy) の向きに進んで、最初の消していない点までの距離（範囲の外に出たら大きな値） */
static int reach(const Scene *s, int x, int y, int dx, int dy)
{
    int n = 0;
    do { x += dx; y += dy; n++; } while (x >= s->x0 && x < s->x1 && y >= s->y0 && y < s->y1 && g_mask[y][x]);
    return (x >= s->x0 && x < s->x1 && y >= s->y0 && y < s->y1) ? n : 9999;
}

static void erase(uint8_t **rows, const Scene *s)
{
    static const int dir[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    int x, y, k;
    for (y = s->y0; y < s->y1; y++)
        for (x = s->x0; x < s->x1; x++) g_mask[y][x] = (uint8_t)is_text(rows[y] + x * 3, s->blue);
    /* 上下左右でいちばん近い、消していない点の色で埋める（元の絵の色だけを使う） */
    for (y = s->y0; y < s->y1; y++)
        for (x = s->x0; x < s->x1; x++) {
            int best = 9999, bk = -1, d;
            const uint8_t *src;
            if (!g_mask[y][x]) continue;
            for (k = 0; k < 4; k++) {
                d = reach(s, x, y, dir[k][0], dir[k][1]);
                if (d < best) { best = d; bk = k; }
            }
            if (bk < 0) continue;
            src = rows[y + dir[bk][1] * best] + (x + dir[bk][0] * best) * 3;
            rows[y][x * 3] = src[0];
            rows[y][x * 3 + 1] = src[1];
            rows[y][x * 3 + 2] = src[2];
        }
}

/* 12×12 の字を 2 倍にして、元の英文と同じ赤（224,0,0）で描く */
static void put_glyph(uint8_t **rows, int x, int y, const uint8_t *g)
{
    int i, j, dy, dx;
    for (i = 0; i < 12; i++) {
        unsigned bits = (g[i * 2] << 8) | g[i * 2 + 1];
        for (j = 0; j < 12; j++) {
            if (!(bits & (0x8000u >> j))) continue;
            for (dy = 0; dy < SCALE; dy++)
                for (dx = 0; dx < SCALE; dx++) {
                    int px = x + j * SCALE + dx, py = y + i * SCALE + dy;
                    uint8_t *p;
                    if (px < 0 || px >= W || py < 0 || py >= H) continue;
                    p = rows[py] + px * 3;
                    p[0] = 0; p[1] = 0; p[2] = 224;
                }
        }
    }
}

static void draw(uint8_t **rows, const Scene *s, const WCHAR *w)
{
    int x = s->tx, y = s->ty;
    for (; *w; w++) {
        const uint8_t *g;
        if (*w == L'\\') { x = s->tx; y += LINE_PITCH; continue; }
        g = glyph_get(*w);
        if (g) put_glyph(rows, x, y, g);
        x += 12 * SCALE;
    }
}

static void *__cdecl hk_get_rows(void *png, void *info)
{
    uint8_t **rows = (uint8_t **)orig_get_rows(png, info);
    uint32_t h = 0x811c9dc5;
    int y, x, i;
    if (!rows || !get_width || get_width(png, info) != W || get_height(png, info) != H || get_channels(png, info) != 3)
        return rows;
    for (y = 0; y < H; y++)
        for (x = 0; x < W * 3; x++) h = (h ^ rows[y][x]) * 0x01000193;
    for (i = 0; i < (int)(sizeof g_scene / sizeof g_scene[0]); i++) {
        const WCHAR *w;
        if (g_scene[i].hash != h) continue;
        w = text_lookup(g_scene[i].key);
        if (!w) break;
        erase(rows, &g_scene[i]);
        draw(rows, &g_scene[i], w);
        tlog("INTRO\t%s", g_scene[i].key);
        break;
    }
    return rows;
}

static FARPROC WINAPI hk_GetProcAddress(HMODULE m, LPCSTR name)
{
    FARPROC f = orig_GetProcAddress(m, name);
    if (f && HIWORD((ULONG_PTR)name) && !strcmp(name, "png_get_rows")) {
        get_width = (png_get_u32_t)orig_GetProcAddress(m, "png_get_image_width");
        get_height = (png_get_u32_t)orig_GetProcAddress(m, "png_get_image_height");
        get_channels = (png_get_u8_t)orig_GetProcAddress(m, "png_get_channels");
        if (get_width && get_height && get_channels) {
            orig_get_rows = (png_get_rows_t)f;
            return (FARPROC)hk_get_rows;
        }
    }
    return f;
}

void intro_init(void)
{
    FARPROC *slot = (FARPROC *)RTC_IAT_GETPROCADDRESS;
    DWORD old;
    if (!*slot) return;
    orig_GetProcAddress = (FARPROC (WINAPI *)(HMODULE, LPCSTR))*slot;
    VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &old);
    *slot = (FARPROC)hk_GetProcAddress;
    VirtualProtect(slot, sizeof *slot, old, &old);
}
