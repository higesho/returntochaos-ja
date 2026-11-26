/* 本物の ddraw.dll（システムのもの）へ取り次ぐ */
#include <windows.h>

static HMODULE real;
static FARPROC p_create, p_enumA, p_createEx, p_enumW;

static void load_real(void)
{
    char path[MAX_PATH];
    if (real) return;
    GetSystemDirectoryA(path, MAX_PATH);
    lstrcatA(path, "\\ddraw.dll");
    real = LoadLibraryA(path);
    p_create = GetProcAddress(real, "DirectDrawCreate");
    p_enumA = GetProcAddress(real, "DirectDrawEnumerateA");
    p_createEx = GetProcAddress(real, "DirectDrawCreateEx");
    p_enumW = GetProcAddress(real, "DirectDrawEnumerateW");
}

HRESULT WINAPI my_DirectDrawCreate(void *g, void **dd, void *u)
{
    load_real();
    return ((HRESULT (WINAPI *)(void *, void **, void *))p_create)(g, dd, u);
}

HRESULT WINAPI my_DirectDrawEnumerateA(void *cb, void *ctx)
{
    load_real();
    return ((HRESULT (WINAPI *)(void *, void *))p_enumA)(cb, ctx);
}

HRESULT WINAPI my_DirectDrawCreateEx(void *g, void **dd, void *iid, void *u)
{
    load_real();
    return ((HRESULT (WINAPI *)(void *, void **, void *, void *))p_createEx)(g, dd, iid, u);
}

HRESULT WINAPI my_DirectDrawEnumerateW(void *cb, void *ctx)
{
    load_real();
    return ((HRESULT (WINAPI *)(void *, void *))p_enumW)(cb, ctx);
}
