"""ゲームの窓を、前面の窓ではなく固有のタイトル（と起動したプロセス）で探して操作する道具。
  python -I win.py start [引数..]     RTC.exe を起動（プロセス番号を work/pid.txt に記録）
  python -I win.py shot 名前          窓の中身を capture/名前.png に保存（前面でなくてよい）
  python -I win.py click X Y [r]      窓の中の座標（ゲーム画面 640x480 基準）を左（r で右）クリック
  python -I win.py key 名前 [..]       キーを押す（enter esc space tab back up down left right f1.. a..z 0..9 np0..np9）
  python -I win.py type 文字列        文字を打つ
  python -I win.py wait ミリ秒
  python -I win.py stop               ゲームを終わらせる
  python -I win.py info               窓の情報
"""
import sys, os, time, ctypes, subprocess
from ctypes import wintypes as W

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
GAME = os.path.abspath(os.path.join(ROOT, '..'))
PIDF = os.path.join(ROOT, 'work', 'pid.txt')
TITLE = 'Return To Chaos'
CLASS = 'NewRTCWndClass'

u32 = ctypes.WinDLL('user32', use_last_error=True)
g32 = ctypes.WinDLL('gdi32')
u32.FindWindowExW.restype = W.HWND
u32.FindWindowExW.argtypes = [W.HWND, W.HWND, W.LPCWSTR, W.LPCWSTR]
u32.GetWindowThreadProcessId.argtypes = [W.HWND, ctypes.POINTER(W.DWORD)]
u32.PostMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
u32.SendMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
u32.GetClientRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
u32.PrintWindow.argtypes = [W.HWND, W.HDC, W.UINT]
u32.GetDC.argtypes = [W.HWND]
u32.GetDC.restype = W.HDC
u32.ReleaseDC.argtypes = [W.HWND, W.HDC]
g32.CreateCompatibleDC.argtypes = [W.HDC]
g32.CreateCompatibleDC.restype = W.HDC
g32.CreateCompatibleBitmap.argtypes = [W.HDC, ctypes.c_int, ctypes.c_int]
g32.CreateCompatibleBitmap.restype = W.HBITMAP
g32.SelectObject.argtypes = [W.HDC, W.HGDIOBJ]
g32.SelectObject.restype = W.HGDIOBJ
g32.GetDIBits.argtypes = [W.HDC, W.HBITMAP, W.UINT, W.UINT, ctypes.c_void_p, ctypes.c_void_p, W.UINT]
g32.DeleteObject.argtypes = [W.HGDIOBJ]
g32.DeleteDC.argtypes = [W.HDC]
g32.BitBlt.argtypes = [W.HDC, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int, W.HDC, ctypes.c_int, ctypes.c_int, W.DWORD]

VK = {'enter': 0x0d, 'esc': 0x1b, 'space': 0x20, 'tab': 0x09, 'back': 0x08, 'up': 0x26, 'down': 0x28,
      'left': 0x25, 'right': 0x27, 'ctrl': 0x11, 'shift': 0x10, 'del': 0x2e, 'home': 0x24, 'end': 0x23,
      'pgup': 0x21, 'pgdn': 0x22}
for i in range(1, 13): VK['f%d' % i] = 0x6f + i
for i in range(10): VK['np%d' % i] = 0x60 + i; VK[str(i)] = 0x30 + i
for c in 'abcdefghijklmnopqrstuvwxyz': VK[c] = ord(c.upper())


def pid():
    try: return int(open(PIDF).read())
    except Exception: return None


def hwnd():
    """起動したプロセスの、タイトルが TITLE の窓だけを返す（前面の窓は見ない）。"""
    want = pid()
    h = None
    while True:
        h = u32.FindWindowExW(None, h, None, TITLE)
        if not h: break
        p = W.DWORD()
        u32.GetWindowThreadProcessId(h, ctypes.byref(p))
        if want is None or p.value == want: return h
    raise SystemExit('ゲームの窓（%s）が見つからない' % TITLE)


def client_size(h):
    r = W.RECT(); u32.GetClientRect(h, ctypes.byref(r)); return r.right, r.bottom


def shot(name):
    from PIL import Image
    h = hwnd()
    w, ht = client_size(h)
    hdc = u32.GetDC(h)
    mdc = g32.CreateCompatibleDC(hdc)
    bmp = g32.CreateCompatibleBitmap(hdc, w, ht)
    old = g32.SelectObject(mdc, bmp)
    if not u32.PrintWindow(h, mdc, 3):           # PW_CLIENTONLY | PW_RENDERFULLCONTENT
        g32.BitBlt(mdc, 0, 0, w, ht, hdc, 0, 0, 0x00CC0020)
    class BIH(ctypes.Structure):
        _fields_ = [('biSize', W.DWORD), ('biWidth', W.LONG), ('biHeight', W.LONG), ('biPlanes', W.WORD),
                    ('biBitCount', W.WORD), ('biCompression', W.DWORD), ('biSizeImage', W.DWORD),
                    ('a', W.LONG), ('b', W.LONG), ('c', W.DWORD), ('d', W.DWORD)]
    bi = BIH(ctypes.sizeof(BIH), w, -ht, 1, 32, 0, 0, 0, 0, 0, 0)
    buf = ctypes.create_string_buffer(w * ht * 4)
    g32.GetDIBits(mdc, bmp, 0, ht, buf, ctypes.byref(bi), 0)
    g32.SelectObject(mdc, old); g32.DeleteObject(bmp); g32.DeleteDC(mdc); u32.ReleaseDC(h, hdc)
    im = Image.frombuffer('RGBA', (w, ht), buf.raw, 'raw', 'BGRA', 0, 1).convert('RGB')
    os.makedirs(os.path.join(ROOT, 'capture'), exist_ok=True)
    out = os.path.join(ROOT, 'capture', name + '.png')
    im.save(out)
    print(out, im.size)


def scale(h, x, y):
    w, ht = client_size(h)
    return int(x * w / 640), int(y * ht / 480)


def activate(h):
    # ゲームは WM_ACTIVATEAPP で「無効」になると入力を受けないので、前面にせずに「有効」とだけ知らせる
    u32.SendMessageW(h, 0x1c, 1, 0)


def click(x, y, right=False):
    h = hwnd()
    activate(h)
    cx, cy = scale(h, x, y)
    lp = (cy << 16) | (cx & 0xffff)
    dn, up, mk = (0x204, 0x205, 2) if right else (0x201, 0x202, 1)
    u32.PostMessageW(h, 0x200, 0, lp)
    time.sleep(0.05)
    u32.PostMessageW(h, dn, mk, lp)
    time.sleep(0.08)
    u32.PostMessageW(h, up, 0, lp)
    time.sleep(0.1)


def key(k):
    h = hwnd()
    activate(h)
    vk = VK[k]
    u32.PostMessageW(h, 0x100, vk, 1)
    time.sleep(0.06)
    u32.PostMessageW(h, 0x101, vk, 0xc0000001)
    time.sleep(0.1)


def typ(s):
    h = hwnd()
    activate(h)
    for c in s:
        u32.PostMessageW(h, 0x102, ord(c), 1)
        time.sleep(0.05)


def start(args):
    """試験版 DLL（build/test/ddraw.dll）をゲームのフォルダに置いて起動する。'en' を付けると DLL なしで起動。"""
    import shutil
    os.makedirs(os.path.dirname(PIDF), exist_ok=True)
    dst = os.path.join(GAME, 'ddraw.dll')
    if args[:1] == ['en']:
        args = args[1:]
        if os.path.exists(dst): os.remove(dst)
    else:
        shutil.copy(os.path.join(ROOT, 'build', 'test', 'ddraw.dll'), dst)
    env = dict(os.environ, RTCJP_LOG=os.path.join(ROOT, 'work', 'log.txt'), RTCJP_TEST='1', RTCJP_WINDOWED='1')
    if os.environ.get('DUMP'):
        d = os.path.join(ROOT, 'work', 'dump')
        os.makedirs(d, exist_ok=True)
        env['RTCJP_DUMP'] = d
    p = subprocess.Popen([os.path.join(GAME, 'RTC.exe')] + args, cwd=GAME, env=env)
    open(PIDF, 'w').write(str(p.pid))
    for _ in range(100):
        try:
            hwnd(); print('起動した pid', p.pid); return
        except SystemExit:
            time.sleep(0.2)
    print('窓がまだ出ない pid', p.pid)


def stop():
    p = pid()
    if p: subprocess.run(['taskkill', '/F', '/PID', str(p)], capture_output=True)
    print('止めた', p)


def info():
    h = hwnd()
    print('hwnd', h, 'client', client_size(h), 'pid', pid())


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    a = sys.argv[1:]
    if not a: sys.exit(__doc__)
    c = a[0]
    if c == 'start': start(a[1:])
    elif c == 'shot': shot(a[1])
    elif c == 'click': click(int(a[1]), int(a[2]), len(a) > 3 and a[3] == 'r')
    elif c == 'key':
        for k in a[1:]: key(k)
    elif c == 'type': typ(a[1])
    elif c == 'wait': time.sleep(int(a[1]) / 1000)
    elif c == 'go':
        # 起動して、最初のダンジョン（a[1] 番目、既定 0）の入口から中へ入る
        n = int(a[1]) if len(a) > 1 else 0
        stop(); time.sleep(1); start([])
        time.sleep(5); click(320, 240); time.sleep(3)
        click(200, 132 + 16 * n); time.sleep(0.5); click(320, 330); time.sleep(8)
        click(500, 146); time.sleep(6)
    elif c == 'stop': stop()
    elif c == 'info': info()
    else: sys.exit(__doc__)
