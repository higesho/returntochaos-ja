/* Return to Chaos 日本語化: 入口。RTC.exe の DrawText を横取りして、訳があれば日本語で描く */
#include "rtcjp.h"
#include <stdio.h>
#include <stdarg.h>

DrawText_t orig_DrawText;
static HMODULE g_self;

/* メッセージ欄に文を足す関数（cdecl）。文は \ で行に分けて覚えられ、あとで 1 行ずつ DrawText で描かれる */
typedef void (__cdecl *AddMessage_t)(const char *s, int col);
static AddMessage_t orig_AddMessage;

#ifdef RTCJP_TEST
/* 試験版だけ: RTCJP_LOG=<ファイル> で、訳の無い文を記録する */
static FILE *g_log;
static CRITICAL_SECTION g_logcs;

void tlog(const char *fmt, ...)
{
    va_list ap;
    if (!g_log) return;
    EnterCriticalSection(&g_logcs);
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
    LeaveCriticalSection(&g_logcs);
}

static int seen(const char *s)
{
    /* 同じ文を何度も書かないように、簡単な表で覚える */
    static uint32_t tab[8192];
    uint32_t h = 2166136261u;
    const char *p;
    int i;
    for (p = s; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    if (!h) h = 1;
    for (i = 0; i < 8192; i++) {
        uint32_t *e = &tab[(h + i) & 8191];
        if (*e == h) return 1;
        if (!*e) { *e = h; return 0; }
    }
    return 1;
}
#endif

void patch_jmp(uint32_t at, void *to)
{
    uint8_t b[5];
    DWORD old;
    b[0] = 0xe9;
    *(int32_t *)(b + 1) = (int32_t)((uint32_t)to - (at + 5));
    VirtualProtect((void *)at, 5, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)at, b, 5);
    VirtualProtect((void *)at, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, 5);
}

/* at の先頭 n バイト（命令の切れ目）を写して、続きへ飛ぶ小さな関数を作る */
void *make_tramp(uint32_t at, int n)
{
    uint8_t *t = (uint8_t *)VirtualAlloc(NULL, 32, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    memcpy(t, (void *)at, n);
    t[n] = 0xe9;
    *(int32_t *)(t + n + 1) = (int32_t)(at + n - ((uint32_t)t + n + 5));
    return t;
}

static int has_letters(const char *s)
{
    for (; *s; s++) if ((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z')) return 1;
    return 0;
}

static int has_high(const char *s)
{
    for (; *s; s++) if ((uint8_t)*s >= 0x80) return 1;
    return 0;
}

static void __fastcall hk_DrawText(void *font, void *edx, void *dest, const char *s, int x, int y,
                                   int col, int flags, int align)
{
    RtcFont *f = (RtcFont *)font;
    const WCHAR *w = NULL;
    WCHAR wbuf[1024];
    if (s && f && f->cw >= 4 && f->ch >= 4 && f->cw <= 32 && f->ch <= 32) {
        if (has_high(s)) {
            /* すでに訳して UTF-8 にした文（メッセージ欄など） */
            if (MultiByteToWideChar(CP_UTF8, 0, s, -1, wbuf, 1024) > 0) w = wbuf;
        } else {
            w = text_lookup(s);
        }
    }
#ifdef RTCJP_TEST
    if (g_log && s && !w && has_letters(s) && !seen(s)) tlog("NO\t%d\t%d\t%s", f ? f->cw : 0, col, s);
    if (g_log && s && w && !seen(s)) {
        char u8[2048];
        WideCharToMultiByte(CP_UTF8, 0, w, -1, u8, sizeof u8, NULL, NULL);
        tlog("JA\t%d\t%d\t%s\t%s", f ? f->cw : 0, col, has_high(s) ? "(utf8)" : s, u8);
        if (dest) {
            uint32_t *d = (uint32_t *)dest;
            tlog("  dest=%p x=%d y=%d al=%d fl=%d: %08x %08x %08x %08x %08x %08x %08x %08x", dest, x, y, align, flags,
                 d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]);
        }
    }
#endif
    if (w) draw_text_ja(f, dest, w, x, y, col, flags, align);
    else orig_DrawText(font, edx, dest, s, x, y, col, flags, align);
}

/* メッセージは行に分けられる前に、丸ごと訳して UTF-8 で渡す（UTF-8 には \ や @ のバイトが現れない） */
static void __cdecl hk_AddMessage(const char *s, int col)
{
    const WCHAR *w = (s && !has_high(s)) ? text_lookup(s) : NULL;
    char buf[4096];
    if (w && WideCharToMultiByte(CP_UTF8, 0, w, -1, buf, sizeof buf, NULL, NULL) > 0) {
        orig_AddMessage(buf, col);
        return;
    }
#ifdef RTCJP_TEST
    if (g_log && s && has_letters(s) && !seen(s)) tlog("NOMSG\t%d\t%s", col, s);
#endif
    orig_AddMessage(s, col);
}

#ifdef RTCJP_TEST
/* 解凍のあとで中身を書き出す（試験版だけ。RTCJP_DUMP=フォルダ） */
typedef void (__fastcall *Unpack_t)(void *self, void *edx);
static Unpack_t orig_Unpack;
static char g_dump[MAX_PATH];
static int g_ndump;

static void __fastcall hk_Unpack(void *self, void *edx)
{
    uint32_t *o = (uint32_t *)self;
    char path[MAX_PATH + 32];
    FILE *f;
    orig_Unpack(self, edx);
    sprintf(path, "%s\\%04d.bin", g_dump, g_ndump++);
    f = fopen(path, "wb");
    if (f) { fwrite((void *)o[1], 1, o[2], f); fclose(f); }
}
#endif

static void load_data(void)
{
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA);
    HGLOBAL g;
    if (!r) return;
    g = LoadResource(g_self, r);
    if (!g) return;
    text_init((const uint8_t *)LockResource(g), SizeofResource(g_self, r));
}

static void init(void)
{
#ifdef RTCJP_TEST
    char path[MAX_PATH];
    InitializeCriticalSection(&g_logcs);
    if (GetEnvironmentVariableA("RTCJP_LOG", path, MAX_PATH)) g_log = fopen(path, "a");
    /* 試験のときは窓で動かす（画面の解像度を切り替えない）。既定の「全画面」の 1 を 0 にする */
    if (GetEnvironmentVariableA("RTCJP_WINDOWED", path, MAX_PATH) && *(uint32_t *)0x4064c6 == 0x18f405c6) {
        DWORD old;
        VirtualProtect((void *)0x4064cc, 1, PAGE_EXECUTE_READWRITE, &old);
        *(uint8_t *)0x4064cc = 0;
        VirtualProtect((void *)0x4064cc, 1, old, &old);
    }
    if (GetEnvironmentVariableA("RTCJP_DUMP", g_dump, MAX_PATH)) {
        orig_Unpack = (Unpack_t)make_tramp(0x47c0b0, 5);
        patch_jmp(0x47c0b0, hk_Unpack);
    }
#endif
    load_data();
    orig_DrawText = (DrawText_t)make_tramp(RTC_DRAWTEXT, 5);
    patch_jmp(RTC_DRAWTEXT, hk_DrawText);
    if (*(uint8_t *)RTC_ADDMESSAGE == 0xb8) {
        orig_AddMessage = (AddMessage_t)make_tramp(RTC_ADDMESSAGE, 5);
        patch_jmp(RTC_ADDMESSAGE, hk_AddMessage);
    }
    intro_init();
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID p)
{
    (void)p;
    if (r == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        /* RTC.exe V0.49 のときだけ働く（ほかの版やほかのプログラムでは、ただの ddraw.dll） */
        __try {
            if (*(uint32_t *)RTC_DRAWTEXT == RTC_DRAWTEXT_SIG) init();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    return TRUE;
}
