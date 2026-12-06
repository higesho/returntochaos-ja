/* Return to Chaos 日本語化 DLL（ddraw.dll として置く）の共通の定義 */
#pragma once
#include <windows.h>
#include <stdint.h>

/* RTC.exe V0.49 の番地 */
#define RTC_DRAWTEXT      0x4012c0   /* RTCFont::DrawText（thiscall、引数 7 個） */
#define RTC_DRAWTEXT_SIG  0x4fd8e4a1 /* その先頭 4 バイト（版の確認用） */
#define RTC_ADDMESSAGE    0x410930   /* AddMessage(文, 色)（cdecl） */
#define RTC_SURF_LOCK     0x474f50   /* 面のロック（thiscall、戻り値 > 0 で成功） */
#define RTC_SURF_UNLOCK   0x474ff0   /* 面のアンロック（thiscall） */

/* フォントオブジェクト（RTCFont）の中身 */
typedef struct {
    void *vtbl;
    int cw, ch;        /* 1 文字の幅・高さ */
    int gap[3];        /* 行の間（1〜3 行目、4 行目からは gap[0]） */
    void *gfx;
    void *bmp[64];     /* 色ごとの字の一覧の絵（+0x20 から） */
} RtcFont;

typedef void (__fastcall *DrawText_t)(void *font, void *edx, void *dest, const char *s, int x, int y,
                                      int col, int flags, int align);
extern DrawText_t orig_DrawText;

/* main.c */
void patch_jmp(uint32_t at, void *to);
void *make_tramp(uint32_t at, int n);
#ifdef RTCJP_TEST
void tlog(const char *fmt, ...);
#else
#define tlog(...) ((void)0)
#endif

/* text.c */
int text_init(const uint8_t *dat, int len);
extern int text_strict;                       /* 1 なら完全一致と型だけで引く（エディタ用） */
const WCHAR *text_lookup(const char *en);     /* 訳があれば UTF-16 の文（'\\' で改行）、無ければ NULL */
const uint8_t *glyph_get(WCHAR c);            /* 12×12 の字（24 バイト）、無ければ NULL */

/* draw.c */
void draw_text_ja(RtcFont *f, void *dest, const WCHAR *w, int x, int y, int col, int flags, int align);

/* intro.c（カオスの逆襲の導入の絵の英文を日本語にする） */
void intro_init(void);
