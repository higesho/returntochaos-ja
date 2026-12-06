"""配布用の zip を作る。
  python -I make_zip.py      release/ReturnToChaos_JP.zip = ddraw.dll・winspool.drv（配布版）+ release/pkg の文書
はじめにお読みください.txt と、ほかの文書（ダンジョン作成の手引き.txt）は release/pkg に置いておく（.txt はすべて BOM 付き・改行 CRLF にして入れる）。
"""
import os, sys, zipfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
REL = os.path.join(ROOT, 'release')
PKG = os.path.join(REL, 'pkg')
README = 'はじめにお読みください.txt'


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    dll = open(os.path.join(ROOT, 'build', 'ddraw.dll'), 'rb').read()   # 配布版（build.bat 引数なし）
    if b'RTCJP_LOG' in dll or b'RTCJP_WINDOWED' in dll:
        sys.exit('試験版の DLL です。src\\build.bat を引数なしで作り直してください')
    ed = open(os.path.join(ROOT, 'build', 'winspool.drv'), 'rb').read()   # エディタ用の配布版
    if b'RTCJP_LOG' in ed:
        sys.exit('試験版の winspool.drv です。src\\editor\\build.bat を引数なしで作り直してください')
    docs = [README] + sorted(f for f in os.listdir(PKG) if f.endswith('.txt') and f != README)
    out = os.path.join(REL, 'ReturnToChaos_JP.zip')
    if os.path.exists(out):
        os.remove(out)
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
        z.writestr('ddraw.dll', dll)
        z.writestr('winspool.drv', ed)
        for name in docs:
            txt = open(os.path.join(PKG, name), encoding='utf-8-sig').read()
            txt = '\ufeff' + txt.replace('\r\n', '\n').replace('\n', '\r\n')   # BOM 付き・CRLF
            z.writestr(name, txt.encode('utf-8'))
    with zipfile.ZipFile(out) as z:
        for i in z.infolist():
            print(i.filename, i.file_size, hex(i.flag_bits))
    print(out, os.path.getsize(out), 'bytes')


if __name__ == '__main__':
    main()
