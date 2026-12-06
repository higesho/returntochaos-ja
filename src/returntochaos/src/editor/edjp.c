/* Return to Chaos エディタ（RTCEditor.exe V0.49）日本語化: winspool.drv として置く。
   エディタが Windows に渡す文（ダイアログ・メニュー・文字列表・メッセージなど）を、表示の直前に日本語へ差し替える */
#include "../rtcjp.h"
#include <stdio.h>
#include <stdarg.h>
#include <commctrl.h>
#include <prsht.h>
#include <commdlg.h>

#define ED_TIMESTAMP  0x481c11a3u   /* RTCEditor.exe V0.49 の PE の日付 */
#define ED_IMAGESIZE  0x233000u

int ws_init(void);

static HMODULE g_self;
static uint8_t *g_exe;
static uint32_t g_exesize;

#ifdef RTCJP_TEST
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

static int seen(const char *kind, const char *s)
{
    static uint32_t tab[16384];
    uint32_t h = 2166136261u;
    const char *p;
    int i;
    for (p = kind; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    for (p = s; *p; p++) h = (h ^ (uint8_t)*p) * 16777619u;
    if (!h) h = 1;
    for (i = 0; i < 16384; i++) {
        uint32_t *e = &tab[(h + i) & 16383];
        if (*e == h) return 1;
        if (!*e) { *e = h; return 0; }
    }
    return 1;
}

/* ログには改行やタブを \n \t の形で書く */
static void logs(const char *kind, const char *s)
{
    char buf[2048];
    int o = 0;
    if (!g_log || !s || seen(kind, s)) return;
    for (; *s && o < 2040; s++) {
        if (*s == '\n') { buf[o++] = '\\'; buf[o++] = 'n'; }
        else if (*s == '\r') { buf[o++] = '\\'; buf[o++] = 'r'; }
        else if (*s == '\t') { buf[o++] = '\\'; buf[o++] = 't'; }
        else buf[o++] = *s;
    }
    buf[o] = 0;
    tlog("%s\t%s", kind, buf);
}
#else
#define logs(k, s) ((void)0)
#endif

/* ---------- 訳を引く ---------- */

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

/* 英文の訳（UTF-16）。無ければ NULL。kind はログ用 */
/* 前後に空白や括弧を足した文（タブの題の "  Stats  "、左の欄の " (Action: Activate)" など）:
   中身を訳して同じ飾りを付け直す */
static const WCHAR *tr_padded(const char *s)
{
    static struct { char *en; WCHAR *ja; } cache[256];
    static int n;
    char core[512];
    const char *b = s, *e = s + lstrlenA(s);
    const WCHAR *w;
    WCHAR *r;
    int i, lead, trail, len, po = 0, pc = 0;
    while (*b == ' ' || *b == '(') { if (*b == '(') po++; b++; }
    while (e > b && (e[-1] == ' ' || e[-1] == ')')) { if (e[-1] == ')') pc++; e--; }
    lead = (int)(b - s); trail = lstrlenA(s) - (int)(e - s);
    if ((!lead && !trail) || po != pc || e - b <= 0 || e - b >= (int)sizeof core) return NULL;
    for (i = 0; i < n; i++) if (!lstrcmpA(cache[i].en, s)) return cache[i].ja;
    memcpy(core, b, e - b); core[e - b] = 0;
    w = text_lookup(core);
    if (!w || n >= 256) return NULL;
    len = lstrlenW(w);
    r = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, (lead + len + trail + 1) * sizeof(WCHAR));
    cache[n].en = (char *)HeapAlloc(GetProcessHeap(), 0, lstrlenA(s) + 1);
    if (!r || !cache[n].en) return NULL;
    for (i = 0; i < lead; i++) r[i] = (WCHAR)(BYTE)s[i];
    memcpy(r + lead, w, len * sizeof(WCHAR));
    for (i = 0; i < trail; i++) r[lead + len + i] = (WCHAR)(BYTE)e[i];
    r[lead + len + trail] = 0;
    lstrcpyA(cache[n].en, s);
    cache[n].ja = r;
    n++;
    return r;
}

static const WCHAR *tr(const char *s, const char *kind)
{
    const WCHAR *w;
    if (!s || IsBadStringPtrA(s, 8192) || !*s || has_high(s) || !has_letters(s)) return NULL;
    w = text_lookup(s);
    if (!w) w = tr_padded(s);
    if (!w) logs(kind, s);
    return w;
}

/* UTF-16 を ANSI（日本語の Windows なら Shift_JIS）にした、使い回しの領域 */
static char *to_acp(const WCHAR *w)
{
    static char ring[8][8192];
    static LONG pos;
    char *b = ring[InterlockedIncrement(&pos) & 7];
    if (!WideCharToMultiByte(CP_ACP, 0, w, -1, b, 8192, NULL, NULL)) b[0] = 0;
    return b;
}

static const char *tr_acp(const char *s, const char *kind)
{
    const WCHAR *w = tr(s, kind);
    return w ? to_acp(w) : s;
}

static const char *tr_rev(const char *s, const char *kind);
static void rev_add(const char *ja, const char *en);

/* ---------- 日本語用のフォント ---------- */

/* いま選ばれているフォントと同じ大きさの日本語フォントを選ぶ。戻り値は元のフォント（変えなければ NULL） */
static HFONT select_jfont(HDC dc)
{
    static struct { LONG h; LONG wt; BYTE it; HFONT f; } cache[16];
    static int n;
    LOGFONTW lf;
    HFONT cur = (HFONT)GetCurrentObject(dc, OBJ_FONT), f = NULL;
    int i;
    if (!cur || !GetObjectW(cur, sizeof lf, &lf)) return NULL;
    if (lf.lfCharSet == SHIFTJIS_CHARSET) return NULL;
    for (i = 0; i < n; i++)
        if (cache[i].h == lf.lfHeight && cache[i].wt == lf.lfWeight && cache[i].it == lf.lfItalic) { f = cache[i].f; break; }
    if (!f) {
        lf.lfCharSet = SHIFTJIS_CHARSET;
        lf.lfPitchAndFamily = 0;
        lstrcpyW(lf.lfFaceName, L"MS UI Gothic");
        f = CreateFontIndirectW(&lf);
        if (!f) return NULL;
        if (n < 16) { cache[n].h = lf.lfHeight; cache[n].wt = lf.lfWeight; cache[n].it = lf.lfItalic; cache[n].f = f; n++; }
    }
    return (HFONT)SelectObject(dc, f);
}

/* ---------- ダイアログの型紙 ---------- */

typedef struct { uint8_t *p; int n, cap; } Buf;

static void put(Buf *b, const void *d, int n)
{
    if (b->n + n > b->cap) return;
    memcpy(b->p + b->n, d, n);
    b->n += n;
}

static void align4(Buf *b)
{
    static const uint8_t z[4];
    put(b, z, (4 - (b->n & 3)) & 3);
}

/* 名前か番号を写す。戻り値は次の位置 */
static const uint8_t *copy_sz_or_ord(Buf *b, const uint8_t *s)
{
    int n;
    if (*(const WORD *)s == 0xffff) { put(b, s, 4); return s + 4; }
    for (n = 0; ((const WCHAR *)s)[n]; n++);
    put(b, s, (n + 1) * 2);
    return s + (n + 1) * 2;
}

/* 文（UTF-16 の英語）を訳して書く。戻り値は次の位置 */
static const uint8_t *put_text(Buf *b, const uint8_t *s, int translate, const char *kind)
{
    const WCHAR *ws = (const WCHAR *)s, *w = NULL;
    char a[1024];
    int n, ok = 1;
    if (*(const WORD *)s == 0xffff) { put(b, s, 4); return s + 4; }
    for (n = 0; ws[n]; n++) if (ws[n] >= 0x80 || n >= 1023) ok = 0;
    if (translate && ok && n) {
        int i;
        for (i = 0; i <= n; i++) a[i] = (char)ws[i];
        w = tr(a, kind);
        if (w) rev_add(to_acp(w), a);
    }
    if (w) put(b, w, (lstrlenW(w) + 1) * 2);
    else put(b, s, (n + 1) * 2);
    return s + (n + 1) * 2;
}

static int is_label_class(const uint8_t *c)
{
    const WCHAR *w = (const WCHAR *)c;
    if (*(const WORD *)c == 0xffff) return ((const WORD *)c)[1] == 0x80 || ((const WORD *)c)[1] == 0x82;
    return !lstrcmpiW(w, L"Button") || !lstrcmpiW(w, L"Static");
}

/* 型紙を訳した写しを作る（フォントは MS UI Gothic 9 にする）。作れなければ NULL */
static void *tr_template(const void *tmpl)
{
    const uint8_t *s = (const uint8_t *)tmpl;
    int ex = ((const WORD *)s)[0] == 1 && ((const WORD *)s)[1] == 0xffff;
    DWORD style;
    int n, i;
    Buf b;
    __try {
        b.cap = 256 * 1024;
        b.p = (uint8_t *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, b.cap);
        b.n = 0;
        if (!b.p) return NULL;
        if (ex) { style = *(const DWORD *)(s + 12); n = *(const WORD *)(s + 16); put(&b, s, 26); s += 26; }
        else { style = *(const DWORD *)s; n = *(const WORD *)(s + 8); put(&b, s, 18); s += 18; }
        s = copy_sz_or_ord(&b, s);                 /* メニュー */
        s = copy_sz_or_ord(&b, s);                 /* 窓の種類 */
        s = put_text(&b, s, 1, "DLGCAP");          /* 題 */
        if (style & DS_SETFONT) {
            WORD pt = 9;
            put(&b, &pt, 2);
            s += 2;
            if (ex) {
                uint8_t wi[4];
                memcpy(wi, s, 4);
                wi[3] = SHIFTJIS_CHARSET;
                put(&b, wi, 4);
                s += 4;
            }
            while (*(const WCHAR *)s) s += 2;
            s += 2;
            put(&b, L"MS UI Gothic", sizeof L"MS UI Gothic");
        }
        for (i = 0; i < n; i++) {
            const uint8_t *cls;
            WORD extra;
            s = (const uint8_t *)(((uintptr_t)s + 3) & ~(uintptr_t)3);
            align4(&b);
            put(&b, s, ex ? 24 : 18);
            s += ex ? 24 : 18;
            cls = s;
            s = copy_sz_or_ord(&b, s);
            s = put_text(&b, s, is_label_class(cls), "DLG");
            extra = *(const WORD *)s;
            put(&b, s, 2 + extra);
            s += 2 + extra;
        }
        if (b.n >= b.cap) { HeapFree(GetProcessHeap(), 0, b.p); return NULL; }
        return b.p;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        tlog("TMPLFAIL %p", tmpl);
        return NULL;
    }
}

static int in_exe(const void *p)
{
    return (const uint8_t *)p >= g_exe && (const uint8_t *)p < g_exe + g_exesize;
}

/* 型紙の訳は、エディタの中の型紙なら覚えておく */
static const void *tr_template_cached(const void *tmpl)
{
    static struct { const void *src; void *dst; } cache[512];
    static int n;
    void *t;
    int i;
    if (!tmpl) return tmpl;
    if (in_exe(tmpl))
        for (i = 0; i < n; i++) if (cache[i].src == tmpl) return cache[i].dst;
    t = tr_template(tmpl);
    if (!t) return tmpl;
    if (in_exe(tmpl) && n < 512) { cache[n].src = tmpl; cache[n].dst = t; n++; }
    return t;
}

/* ---------- 横取りする関数 ---------- */

static int (WINAPI *o_LoadStringA)(HINSTANCE, UINT, LPSTR, int);
static HMENU (WINAPI *o_LoadMenuA)(HINSTANCE, LPCSTR);
static HWND (WINAPI *o_CreateDialogIndirectParamA)(HINSTANCE, LPCDLGTEMPLATEA, HWND, DLGPROC, LPARAM);
static BOOL (WINAPI *o_SetWindowTextA)(HWND, LPCSTR);
static int (WINAPI *o_MessageBoxA)(HWND, LPCSTR, LPCSTR, UINT);
static int (WINAPI *o_DrawTextA)(HDC, LPCSTR, int, LPRECT, UINT);
static LRESULT (WINAPI *o_SendMessageA)(HWND, UINT, WPARAM, LPARAM);
static BOOL (WINAPI *o_TextOutA)(HDC, int, int, LPCSTR, int);
static BOOL (WINAPI *o_ExtTextOutA)(HDC, int, int, UINT, const RECT *, LPCSTR, UINT, const INT *);
static BOOL (WINAPI *o_AppendMenuA)(HMENU, UINT, UINT_PTR, LPCSTR);
static BOOL (WINAPI *o_InsertMenuA)(HMENU, UINT, UINT, UINT_PTR, LPCSTR);
static BOOL (WINAPI *o_ModifyMenuA)(HMENU, UINT, UINT, UINT_PTR, LPCSTR);
static HPROPSHEETPAGE (WINAPI *o_CreatePropertySheetPageA)(LPCPROPSHEETPAGEA);
static INT_PTR (WINAPI *o_PropertySheetA)(LPCPROPSHEETHEADERA);

static int WINAPI h_LoadStringA(HINSTANCE h, UINT id, LPSTR buf, int max)
{
    int r = o_LoadStringA(h, id, buf, max);
    if (r > 0 && max > 1) {
        const WCHAR *w = tr(buf, "STR");
        if (w) {
            char *a = to_acp(w);
            lstrcpynA(buf, a, max);
            r = lstrlenA(buf);
        }
    }
    return r;
}

static void tr_menu(HMENU m)
{
    int i, n = GetMenuItemCount(m);
    for (i = 0; i < n; i++) {
        char buf[512];
        MENUITEMINFOW mi;
        const WCHAR *w;
        HMENU sub = GetSubMenu(m, i);
        if (GetMenuStringA(m, i, buf, sizeof buf, MF_BYPOSITION) > 0 && (w = tr(buf, "MENU")) != NULL) {
            memset(&mi, 0, sizeof mi);
            mi.cbSize = sizeof mi;
            mi.fMask = MIIM_STRING;
            mi.dwTypeData = (LPWSTR)w;
            SetMenuItemInfoW(m, i, TRUE, &mi);
        }
        if (sub) tr_menu(sub);
    }
}

static HMENU WINAPI h_LoadMenuA(HINSTANCE h, LPCSTR name)
{
    HMENU m = o_LoadMenuA(h, name);
    if (m) tr_menu(m);
    return m;
}

static BOOL WINAPI h_AppendMenuA(HMENU m, UINT fl, UINT_PTR id, LPCSTR s)
{
    if (!(fl & (MF_BITMAP | MF_OWNERDRAW | MF_SEPARATOR))) s = tr_acp(s, "MENU");
    return o_AppendMenuA(m, fl, id, s);
}

static BOOL WINAPI h_InsertMenuA(HMENU m, UINT pos, UINT fl, UINT_PTR id, LPCSTR s)
{
    if (!(fl & (MF_BITMAP | MF_OWNERDRAW | MF_SEPARATOR))) s = tr_acp(s, "MENU");
    return o_InsertMenuA(m, pos, fl, id, s);
}

static BOOL WINAPI h_ModifyMenuA(HMENU m, UINT pos, UINT fl, UINT_PTR id, LPCSTR s)
{
    if (!(fl & (MF_BITMAP | MF_OWNERDRAW | MF_SEPARATOR))) s = tr_acp(s, "MENU");
    return o_ModifyMenuA(m, pos, fl, id, s);
}

static HWND WINAPI h_CreateDialogIndirectParamA(HINSTANCE h, LPCDLGTEMPLATEA t, HWND parent, DLGPROC proc, LPARAM lp)
{
    return o_CreateDialogIndirectParamA(h, (LPCDLGTEMPLATEA)tr_template_cached(t), parent, proc, lp);
}

static HPROPSHEETPAGE WINAPI h_CreatePropertySheetPageA(LPCPROPSHEETPAGEA p)
{
    PROPSHEETPAGEA c;
    if (!p || p->dwSize < PROPSHEETPAGEA_V1_SIZE || p->dwSize > sizeof c) return o_CreatePropertySheetPageA(p);
    memcpy(&c, p, p->dwSize);
    if ((c.dwFlags & PSP_DLGINDIRECT) && c.pResource) c.pResource = (LPCDLGTEMPLATE)tr_template_cached(c.pResource);
    if ((c.dwFlags & PSP_USETITLE) && HIWORD((UINT_PTR)c.pszTitle)) {
        const WCHAR *w = tr(c.pszTitle, "PAGE");
        if (w) {
            int n = WideCharToMultiByte(CP_ACP, 0, w, -1, NULL, 0, NULL, NULL);
            char *a = (char *)HeapAlloc(GetProcessHeap(), 0, n + 1);
            if (a) { WideCharToMultiByte(CP_ACP, 0, w, -1, a, n, NULL, NULL); c.pszTitle = a; }
        }
    }
    return o_CreatePropertySheetPageA(&c);
}

static INT_PTR WINAPI h_PropertySheetA(LPCPROPSHEETHEADERA p)
{
    PROPSHEETHEADERA c;
    if (!p || p->dwSize > sizeof c || p->dwSize < PROPSHEETHEADERA_V1_SIZE) return o_PropertySheetA(p);
    memcpy(&c, p, p->dwSize);
    if (HIWORD((UINT_PTR)c.pszCaption)) c.pszCaption = tr_acp(c.pszCaption, "SHEET");
    /* ページの並びをそのまま渡す形（MFC の CPropertySheet）: 各ページの型紙と題を訳した写しを渡す */
    if ((c.dwFlags & PSH_PROPSHEETPAGE) && c.ppsp && c.nPages > 0 && c.nPages < 64) {
        UINT i, sz = c.ppsp->dwSize;
        BYTE *a;
        if (sz >= PROPSHEETPAGEA_V1_SIZE && sz <= 1024 && (a = (BYTE *)HeapAlloc(GetProcessHeap(), 0, sz * c.nPages)) != NULL) {
            memcpy(a, c.ppsp, sz * c.nPages);
            for (i = 0; i < c.nPages; i++) {
                PROPSHEETPAGEA *q = (PROPSHEETPAGEA *)(a + sz * i);
                if ((q->dwFlags & PSP_DLGINDIRECT) && q->pResource)
                    q->pResource = (LPCDLGTEMPLATE)tr_template_cached(q->pResource);
                if ((q->dwFlags & PSP_USETITLE) && HIWORD((UINT_PTR)q->pszTitle)) {
                    const char *t = tr_acp(q->pszTitle, "PAGE");
                    char *d;
                    if (t != q->pszTitle && (d = (char *)HeapAlloc(GetProcessHeap(), 0, lstrlenA(t) + 1)) != NULL) {
                        lstrcpyA(d, t);      /* 表示している間は残す（小さいので解放しない） */
                        q->pszTitle = d;
                    }
                }
            }
            c.ppsp = (LPCPROPSHEETPAGEA)a;
            {
                INT_PTR r = o_PropertySheetA(&c);
                HeapFree(GetProcessHeap(), 0, a);
                return r;
            }
        }
    }
    return o_PropertySheetA(&c);
}

/* 訳してよい窓か（ボタン・見出し・ダイアログの題）。入力欄やリストの中身は変えない */
static int label_window(HWND h)
{
    char cls[64];
    if (!h || !GetClassNameA(h, cls, sizeof cls)) return 0;
    if (!lstrcmpiA(cls, "Button") || !lstrcmpiA(cls, "Static") || !lstrcmpiA(cls, "#32770")) return 1;
    return 0;
}

static BOOL WINAPI h_SetWindowTextA(HWND h, LPCSTR s)
{
    if (label_window(h)) s = tr_rev(s, "WTEXT");
#ifdef RTCJP_TEST
    else if (s && !IsBadStringPtrA(s, 4096) && has_letters(s)) {
        char cls[64] = "";
        GetClassNameA(h, cls, sizeof cls);
        if (lstrcmpiA(cls, "Edit")) logs("WTEXT-OTHER", s);
    }
#endif
    return o_SetWindowTextA(h, s);
}

static int WINAPI h_MessageBoxA(HWND h, LPCSTR text, LPCSTR cap, UINT type)
{
    const WCHAR *wt = tr(text, "MSG"), *wc = tr(cap, "MSGCAP");
    if (wt || wc) {
        WCHAR bt[4096], bc[512];
        if (!wt) { MultiByteToWideChar(CP_ACP, 0, text ? text : "", -1, bt, 4096); wt = bt; }
        if (!wc) { MultiByteToWideChar(CP_ACP, 0, cap ? cap : "", -1, bc, 512); wc = cap ? bc : NULL; }
        return MessageBoxW(h, wt, wc, type);
    }
    return o_MessageBoxA(h, text, cap, type);
}

/* 長さ n の文を 0 終わりにした写し */
static const char *nstr(LPCSTR s, int n, char *buf, int max)
{
    if (!s || IsBadReadPtr(s, 1)) return NULL;
    if (n < 0) return s;
    if (n >= max) return NULL;
    memcpy(buf, s, n);
    buf[n] = 0;
    return buf;
}

static int WINAPI h_DrawTextA(HDC dc, LPCSTR s, int n, LPRECT rc, UINT fmt)
{
    char buf[4096];
    const char *z = nstr(s, n, buf, sizeof buf);
    const WCHAR *w = z ? tr(z, "DRAW") : NULL;
    if (w && !(fmt & DT_MODIFYSTRING)) {
        HFONT old = select_jfont(dc);
        int r = DrawTextW(dc, w, -1, rc, fmt);
        if (old) SelectObject(dc, old);
        return r;
    }
    return o_DrawTextA(dc, s, n, rc, fmt);
}

static BOOL WINAPI h_TextOutA(HDC dc, int x, int y, LPCSTR s, int n)
{
    char buf[4096];
    const char *z = nstr(s, n, buf, sizeof buf);
    const WCHAR *w = z ? tr(z, "TEXTOUT") : NULL;
    if (w) {
        HFONT old = select_jfont(dc);
        BOOL r = TextOutW(dc, x, y, w, lstrlenW(w));
        if (old) SelectObject(dc, old);
        return r;
    }
    return o_TextOutA(dc, x, y, s, n);
}

static BOOL WINAPI h_ExtTextOutA(HDC dc, int x, int y, UINT o, const RECT *rc, LPCSTR s, UINT n, const INT *dx)
{
    char buf[4096];
    const char *z = (!dx && !(o & ETO_GLYPH_INDEX)) ? nstr(s, (int)n, buf, sizeof buf) : NULL;
    const WCHAR *w = z ? tr(z, "EXTTEXT") : NULL;
    if (w) {
        HFONT old = select_jfont(dc);
        BOOL r = ExtTextOutW(dc, x, y, o, rc, w, lstrlenW(w), NULL);
        if (old) SelectObject(dc, old);
        return r;
    }
    return o_ExtTextOutA(dc, x, y, o, rc, s, n, dx);
}

/* 文の幅を測る: 訳して描く文なら、訳文を日本語のフォントで測った幅を返す（中央寄せなどが合うように） */
static BOOL (WINAPI *o_GetTextExtentPoint32A)(HDC, LPCSTR, int, LPSIZE);
static BOOL (WINAPI *o_GetTextExtentPointA)(HDC, LPCSTR, int, LPSIZE);

static BOOL extent_ja(HDC dc, LPCSTR s, int n, LPSIZE sz)
{
    char buf[4096];
    const char *z = nstr(s, n, buf, sizeof buf);
    const WCHAR *w = z ? tr(z, "EXTENT") : NULL;
    HFONT old;
    BOOL r;
    if (!w) return -1;
    old = select_jfont(dc);
    r = GetTextExtentPoint32W(dc, w, lstrlenW(w), sz);
    if (old) SelectObject(dc, old);
    return r;
}

static BOOL WINAPI h_GetTextExtentPoint32A(HDC dc, LPCSTR s, int n, LPSIZE sz)
{
    BOOL r = extent_ja(dc, s, n, sz);
    return r != -1 ? r : o_GetTextExtentPoint32A(dc, s, n, sz);
}

static BOOL WINAPI h_GetTextExtentPointA(HDC dc, LPCSTR s, int n, LPSIZE sz)
{
    BOOL r = extent_ja(dc, s, n, sz);
    return r != -1 ? r : o_GetTextExtentPointA(dc, s, n, sz);
}

/* ファイルを選ぶダイアログ: 題と、種類の欄の説明（「RTC Text Files *.txt」など。*.txt などの型はそのまま）を訳す。
   元の構造体の題と種類だけを呼ぶ間だけ差し替える（結果は元の構造体にそのまま入る） */
static BOOL (WINAPI *o_GetOpenFileNameA)(LPOPENFILENAMEA);
static BOOL (WINAPI *o_GetSaveFileNameA)(LPOPENFILENAMEA);

static BOOL file_dialog(BOOL (WINAPI *fn)(LPOPENFILENAMEA), LPOPENFILENAMEA p)
{
    LPCSTR title, filter;
    char tbuf[512], fbuf[4096];
    BOOL r;
    if (!p) return fn(p);
    title = p->lpstrTitle; filter = p->lpstrFilter;
    if (title && !IsBadStringPtrA(title, 512)) {
        lstrcpynA(tbuf, tr_acp(title, "FILEDLG"), sizeof tbuf);
        p->lpstrTitle = tbuf;
    }
    if (filter) {
        const char *q = filter;
        int o = 0, k = 0, ok = 1;
        while (*q && ok) {
            const char *a = (k & 1) ? q : tr_acp(q, "FILEDLG");
            int n = lstrlenA(a);
            if (o + n + 2 >= (int)sizeof fbuf) { ok = 0; break; }
            memcpy(fbuf + o, a, n + 1);
            o += n + 1;
            q += lstrlenA(q) + 1;
            k++;
        }
        if (ok) { fbuf[o] = 0; p->lpstrFilter = fbuf; }
    }
    r = fn(p);
    p->lpstrTitle = title; p->lpstrFilter = filter;
    return r;
}

static BOOL WINAPI h_GetOpenFileNameA(LPOPENFILENAMEA p) { return file_dialog(o_GetOpenFileNameA, p); }
static BOOL WINAPI h_GetSaveFileNameA(LPOPENFILENAMEA p) { return file_dialog(o_GetSaveFileNameA, p); }

/* ---------- リストの中身と、読み返しのときの英語への戻し ---------- */

/* 訳して渡した文（ANSI）→ 元の英語。プログラムが表示中の文を読み返したとき、英語に戻して渡す */
#define RSIZE 8192
static struct { char *ja; char *en; } g_rev[RSIZE];
static CRITICAL_SECTION g_revcs;

static uint32_t hstr32(const char *s)
{
    uint32_t h = 2166136261u;
    for (; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
    return h;
}

static void rev_add(const char *ja, const char *en)
{
    uint32_t i, h;
    if (!ja || !en || ja == en || !lstrcmpA(ja, en)) return;
    EnterCriticalSection(&g_revcs);
    h = hstr32(ja);
    for (i = 0; i < RSIZE; i++) {
        uint32_t k = (h + i) & (RSIZE - 1);
        if (!g_rev[k].ja) {
            g_rev[k].ja = _strdup(ja);
            g_rev[k].en = _strdup(en);
            break;
        }
        if (!lstrcmpA(g_rev[k].ja, ja)) break;
    }
    LeaveCriticalSection(&g_revcs);
}

static const char *rev_get(const char *ja)
{
    uint32_t i, h;
    const char *r = NULL;
    if (!ja || !*ja || !has_high(ja)) return NULL;
    EnterCriticalSection(&g_revcs);
    h = hstr32(ja);
    for (i = 0; i < RSIZE; i++) {
        uint32_t k = (h + i) & (RSIZE - 1);
        if (!g_rev[k].ja) break;
        if (!lstrcmpA(g_rev[k].ja, ja)) { r = g_rev[k].en; break; }
    }
    LeaveCriticalSection(&g_revcs);
    return r;
}

/* 訳して、戻し表にも入れる */
static const char *tr_rev(const char *s, const char *kind)
{
    const char *a = tr_acp(s, kind);
    if (a != s) rev_add(a, s);
    return a;
}

/* 並べ替えをするリストか（訳すと並びが変わるので、中身を訳さない） */
static int sorted_list(HWND h)
{
    char cls[64];
    LONG st = GetWindowLongA(h, GWL_STYLE);
    if (!GetClassNameA(h, cls, sizeof cls)) return 1;
    if (!lstrcmpiA(cls, "ComboBox")) return (st & CBS_SORT) != 0;
    if (!lstrcmpiA(cls, "ListBox") || !lstrcmpiA(cls, "ComboLBox")) return (st & LBS_SORT) != 0;
    if (!lstrcmpiA(cls, WC_LISTVIEWA)) return (st & (LVS_SORTASCENDING | LVS_SORTDESCENDING)) != 0;
    return 1;
}

static int ok_str(LPARAM lp)
{
    return lp && HIWORD(lp) && !IsBadStringPtrA((LPCSTR)lp, 8192);
}

/* buf（大きさ max）の中身が訳なら英語に書き換える。戻り値は字数 */
static int rev_fix(char *buf, int len, int max)
{
    const char *en;
    if (len <= 0 || !buf || max <= 0) return len;
    en = rev_get(buf);
    if (!en) return len;
    lstrcpynA(buf, en, max);
    return lstrlenA(buf);
}

static int (WINAPI *o_GetWindowTextA)(HWND, LPSTR, int);
static int (WINAPI *o_GetWindowTextLengthA)(HWND);

static int WINAPI h_GetWindowTextA(HWND h, LPSTR buf, int max)
{
    char tmp[8192];
    int n = o_GetWindowTextA(h, tmp, sizeof tmp);
    const char *en = n > 0 ? rev_get(tmp) : NULL;
    if (!buf || max <= 0) return 0;
    lstrcpynA(buf, en ? en : tmp, max);
    return n > 0 ? lstrlenA(buf) : n;
}

static int WINAPI h_GetWindowTextLengthA(HWND h)
{
    char tmp[8192];
    int n = o_GetWindowTextA(h, tmp, sizeof tmp);
    const char *en = n > 0 ? rev_get(tmp) : NULL;
    return en ? lstrlenA(en) : o_GetWindowTextLengthA(h);
}

static LRESULT WINAPI h_SendMessageA(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SETTEXT:
        if (label_window(h)) lp = (LPARAM)tr_rev((LPCSTR)lp, "WTEXT");
        break;
    case WM_GETTEXT: {
        char tmp[8192];
        LRESULT n = o_SendMessageA(h, WM_GETTEXT, sizeof tmp, (LPARAM)tmp);
        const char *en = n > 0 ? rev_get(tmp) : NULL;
        if (!en || !lp || !wp) break;
        lstrcpynA((LPSTR)lp, en, (int)wp);
        return lstrlenA((LPSTR)lp);
    }
    case WM_GETTEXTLENGTH: {
        char tmp[8192];
        LRESULT n = o_SendMessageA(h, WM_GETTEXT, sizeof tmp, (LPARAM)tmp);
        const char *en = n > 0 ? rev_get(tmp) : NULL;
        if (en) return lstrlenA(en);
        break;
    }
    case LVM_INSERTCOLUMNA:
    case LVM_SETCOLUMNA: {
        LVCOLUMNA c, *p = (LVCOLUMNA *)lp;
        if (p && (p->mask & LVCF_TEXT) && p->pszText && p->pszText != LPSTR_TEXTCALLBACKA) {
            const char *a = tr_acp(p->pszText, "COLUMN");
            if (a != p->pszText) {
                c = *p;
                c.pszText = (LPSTR)a;
                return o_SendMessageA(h, msg, wp, (LPARAM)&c);
            }
        }
        break;
    }
    case TCM_INSERTITEMA:
    case TCM_SETITEMA: {
        TCITEMA c, *p = (TCITEMA *)lp;
        if (p && (p->mask & TCIF_TEXT) && p->pszText) {
            const char *a = tr_acp(p->pszText, "TAB");
            if (a != p->pszText) {
                c = *p;
                c.pszText = (LPSTR)a;
                return o_SendMessageA(h, msg, wp, (LPARAM)&c);
            }
        }
        break;
    }
    case SB_SETTEXTA: {
        char cls[64];
        if (GetClassNameA(h, cls, sizeof cls) && !lstrcmpiA(cls, STATUSCLASSNAMEA) && HIWORD(lp))
            lp = (LPARAM)tr_acp((LPCSTR)lp, "STATUS");
        break;
    }
    /* 選択欄・リストに入れる文 */
    case CB_ADDSTRING: case CB_INSERTSTRING: case LB_ADDSTRING: case LB_INSERTSTRING:
        if (ok_str(lp) && !sorted_list(h)) lp = (LPARAM)tr_rev((LPCSTR)lp, "LIST");
        break;
    /* 選択欄・リストから文で探す: 訳して入れた文なら訳で探す */
    case CB_FINDSTRING: case CB_FINDSTRINGEXACT: case CB_SELECTSTRING:
    case LB_FINDSTRING: case LB_FINDSTRINGEXACT: case LB_SELECTSTRING:
        if (ok_str(lp) && !sorted_list(h)) {
            const WCHAR *w = text_lookup((LPCSTR)lp);
            if (w) lp = (LPARAM)to_acp(w);
        }
        break;
    /* 選択欄・リストの文を読み返す: 英語に戻す */
    case CB_GETLBTEXT: case LB_GETTEXT: {
        char tmp[8192];
        UINT lenmsg = msg == CB_GETLBTEXT ? CB_GETLBTEXTLEN : LB_GETTEXTLEN;
        LRESULT n = o_SendMessageA(h, lenmsg, wp, 0);
        const char *en;
        if (n <= 0 || n >= (LRESULT)sizeof tmp || !lp) break;
        if (o_SendMessageA(h, msg, wp, (LPARAM)tmp) <= 0) break;
        en = rev_get(tmp);
        if (!en) break;
        lstrcpyA((LPSTR)lp, en);
        return lstrlenA(en);
    }
    case CB_GETLBTEXTLEN: case LB_GETTEXTLEN: {
        char tmp[8192];
        LRESULT n = o_SendMessageA(h, msg, wp, lp);
        const char *en;
        if (n <= 0 || n >= (LRESULT)sizeof tmp) return n;
        if (o_SendMessageA(h, msg == CB_GETLBTEXTLEN ? CB_GETLBTEXT : LB_GETTEXT, wp, (LPARAM)tmp) <= 0) return n;
        en = rev_get(tmp);
        return en ? lstrlenA(en) : n;
    }
    /* 一覧表（リストビュー）の文 */
    case LVM_INSERTITEMA: case LVM_SETITEMA: case LVM_SETITEMTEXTA: {
        LVITEMA c, *p = (LVITEMA *)lp;
        if (p && (msg == LVM_SETITEMTEXTA || (p->mask & LVIF_TEXT)) && p->pszText && p->pszText != LPSTR_TEXTCALLBACKA &&
            ok_str((LPARAM)p->pszText) && !sorted_list(h)) {
            const char *a = tr_rev(p->pszText, "LV");
            if (a != p->pszText) {
                c = *p;
                c.pszText = (LPSTR)a;
                return o_SendMessageA(h, msg, wp, (LPARAM)&c);
            }
        }
        break;
    }
    case LVM_GETITEMTEXTA: case LVM_GETITEMA: {
        LVITEMA *p = (LVITEMA *)lp;
        LRESULT r = o_SendMessageA(h, msg, wp, lp);
        if (p && p->pszText && p->cchTextMax > 0 && (msg == LVM_GETITEMTEXTA || (p->mask & LVIF_TEXT))) {
            int n = rev_fix(p->pszText, lstrlenA(p->pszText), p->cchTextMax);
            if (msg == LVM_GETITEMTEXTA) r = n;
        }
        return r;
    }
    case LVM_FINDITEMA: {
        LVFINDINFOA c, *p = (LVFINDINFOA *)lp;
        if (p && (p->flags & (LVFI_STRING | LVFI_PARTIAL)) && ok_str((LPARAM)p->psz)) {
            const WCHAR *w = text_lookup(p->psz);
            if (w) {
                c = *p;
                c.psz = to_acp(w);
                return o_SendMessageA(h, msg, wp, (LPARAM)&c);
            }
        }
        break;
    }
    }
    return o_SendMessageA(h, msg, wp, lp);
}

/* ---------- 取り込み表（IAT）の書き換え ---------- */

static void hook_iat(const char *dll, const char *name, void *fn, void **orig)
{
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)g_exe;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(g_exe + dos->e_lfanew);
    IMAGE_DATA_DIRECTORY *dd = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *imp = (IMAGE_IMPORT_DESCRIPTOR *)(g_exe + dd->VirtualAddress);
    for (; imp->Name; imp++) {
        IMAGE_THUNK_DATA *nameth, *addrth;
        if (lstrcmpiA((const char *)(g_exe + imp->Name), dll)) continue;
        nameth = (IMAGE_THUNK_DATA *)(g_exe + imp->OriginalFirstThunk);
        addrth = (IMAGE_THUNK_DATA *)(g_exe + imp->FirstThunk);
        for (; nameth->u1.AddressOfData; nameth++, addrth++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            DWORD old;
            if (IMAGE_SNAP_BY_ORDINAL(nameth->u1.Ordinal)) continue;
            ibn = (IMAGE_IMPORT_BY_NAME *)(g_exe + nameth->u1.AddressOfData);
            if (lstrcmpA((const char *)ibn->Name, name)) continue;
            *orig = (void *)addrth->u1.Function;
            VirtualProtect(&addrth->u1.Function, 4, PAGE_READWRITE, &old);
            addrth->u1.Function = (DWORD)(UINT_PTR)fn;
            VirtualProtect(&addrth->u1.Function, 4, old, &old);
            return;
        }
    }
    tlog("NOHOOK %s!%s", dll, name);
}

#define HOOK(dll, f) hook_iat(dll, #f, (void *)h_##f, (void **)&o_##f)

static void load_data(void)
{
    HRSRC r = FindResourceA(g_self, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA);
    HGLOBAL g;
    if (!r) return;
    g = LoadResource(g_self, r);
    if (!g) return;
    text_init((const uint8_t *)LockResource(g), SizeofResource(g_self, r));
}

static int is_editor(void)
{
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)g_exe;
    IMAGE_NT_HEADERS *nt;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    nt = (IMAGE_NT_HEADERS *)(g_exe + dos->e_lfanew);
    g_exesize = nt->OptionalHeader.SizeOfImage;
    return nt->FileHeader.TimeDateStamp == ED_TIMESTAMP && g_exesize == ED_IMAGESIZE;
}

static void init(void)
{
#ifdef RTCJP_TEST
    char path[MAX_PATH];
    InitializeCriticalSection(&g_logcs);
    if (GetEnvironmentVariableA("RTCJP_LOG", path, MAX_PATH)) g_log = fopen(path, "a");
    tlog("EDITOR start");
#endif
    text_strict = 1;
    InitializeCriticalSection(&g_revcs);
    load_data();
    HOOK("USER32.dll", LoadStringA);
    HOOK("USER32.dll", LoadMenuA);
    HOOK("USER32.dll", AppendMenuA);
    HOOK("USER32.dll", InsertMenuA);
    HOOK("USER32.dll", ModifyMenuA);
    HOOK("USER32.dll", CreateDialogIndirectParamA);
    HOOK("USER32.dll", SetWindowTextA);
    HOOK("USER32.dll", MessageBoxA);
    HOOK("USER32.dll", DrawTextA);
    HOOK("USER32.dll", SendMessageA);
    HOOK("USER32.dll", GetWindowTextA);
    HOOK("USER32.dll", GetWindowTextLengthA);
    HOOK("GDI32.dll", TextOutA);
    HOOK("GDI32.dll", ExtTextOutA);
    HOOK("GDI32.dll", GetTextExtentPoint32A);
    HOOK("GDI32.dll", GetTextExtentPointA);
    HOOK("comdlg32.dll", GetOpenFileNameA);
    HOOK("comdlg32.dll", GetSaveFileNameA);
    HOOK("COMCTL32.dll", CreatePropertySheetPageA);
    HOOK("COMCTL32.dll", PropertySheetA);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID p)
{
    (void)p;
    if (r == DLL_PROCESS_ATTACH) {
        g_self = h;
        DisableThreadLibraryCalls(h);
        if (!ws_init()) return FALSE;
        g_exe = (uint8_t *)GetModuleHandleA(NULL);
        /* RTCEditor.exe V0.49 のときだけ日本語化する（ほかのプログラムでは、ただの winspool.drv） */
        __try {
            if (is_editor()) init();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    return TRUE;
}
