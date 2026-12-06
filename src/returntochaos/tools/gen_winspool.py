"""エディタ用 DLL（winspool.drv の代わり）の書き出し表と中継の関数を作る。
  python -I gen_winspool.py   → src/editor/winspool.def と src/editor/wsproxy.c
本物の winspool.drv（Windows の SysWOW64）のすべての書き出しを、同じ名前・同じ番号で本物へ中継する。
（comdlg32.dll なども同じ名前の winspool.drv を使うので、エディタが使わない関数も全部中継する）
"""
import os
import pefile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SRC = os.path.join(os.environ.get('SystemRoot', r'C:\Windows'), 'SysWOW64', 'winspool.drv')


def main():
    pe = pefile.PE(SRC)
    syms = sorted(pe.DIRECTORY_ENTRY_EXPORT.symbols, key=lambda s: s.ordinal)
    out = os.path.join(ROOT, 'src', 'editor')
    os.makedirs(out, exist_ok=True)
    d = ['LIBRARY "winspool.drv"', 'EXPORTS']
    c = ['/* 自動で作ったファイル（tools/gen_winspool.py）。本物の winspool.drv へ中継する */',
         '#include <windows.h>', '', '#define WS_N %d' % len(syms), 'static FARPROC g_ws[WS_N];', '',
         'static const struct { const char *name; WORD ord; } g_wsname[WS_N] = {']
    for s in syms:
        c.append('    { %s, %d },' % ('"%s"' % s.name.decode() if s.name else 'NULL', s.ordinal))
    c += ['};', '']
    for i, s in enumerate(syms):
        c.append('__declspec(naked) void ws_%d(void) { __asm jmp dword ptr [g_ws + %d] }' % (i, i * 4))
        if s.name:
            d.append('    %s=ws_%d @%d' % (s.name.decode(), i, s.ordinal))
        else:
            d.append('    ws_%d @%d NONAME' % (i, s.ordinal))
    c += ['', '/* 本物を読み込んで、中継先を埋める */',
          'int ws_init(void)',
          '{',
          '    char path[MAX_PATH];',
          '    HMODULE h;',
          '    int i;',
          '    UINT n = GetSystemDirectoryA(path, MAX_PATH - 16);',
          '    if (!n || n >= MAX_PATH - 16) return 0;',
          '    lstrcatA(path, "\\\\winspool.drv");',
          '    h = LoadLibraryA(path);',
          '    if (!h) return 0;',
          '    for (i = 0; i < WS_N; i++)',
          '        g_ws[i] = GetProcAddress(h, g_wsname[i].name ? g_wsname[i].name : (LPCSTR)(UINT_PTR)g_wsname[i].ord);',
          '    return 1;',
          '}', '']
    open(os.path.join(out, 'winspool.def'), 'w', encoding='utf-8', newline='\r\n').write('\n'.join(d) + '\n')
    open(os.path.join(out, 'wsproxy.c'), 'w', encoding='utf-8', newline='\r\n').write('\n'.join(c))
    print(len(syms), '個を中継')


if __name__ == '__main__':
    main()
