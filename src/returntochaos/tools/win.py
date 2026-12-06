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
# -e を付けるとエディタ（RTCEditor.exe、タイトル「Return To Chaos Editor V0.49」）を相手にする
ED = len(sys.argv) > 1 and sys.argv[1] == '-e'
if ED:
    del sys.argv[1]
    PIDF = os.path.join(ROOT, 'work', 'edpid.txt')
    TITLE = 'Return To Chaos Editor V0.49'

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
    if ED:
        return ed_main(want)
    while True:
        h = u32.FindWindowExW(None, h, None, TITLE)
        if not h: break
        p = W.DWORD()
        u32.GetWindowThreadProcessId(h, ctypes.byref(p))
        if want is None or p.value == want:
            if ED:
                # エディタでは、いま前に出ている子の窓（ダイアログなど）を相手にする
                u32.GetLastActivePopup.restype = W.HWND
                u32.GetLastActivePopup.argtypes = [W.HWND]
                return u32.GetLastActivePopup(h) or h
            return h
    raise SystemExit('ゲームの窓（%s）が見つからない' % TITLE)


def ed_main(want, popup=True):
    """エディタの窓（タイトルが「… - Return To Chaos Editor V0.49」でもよい）。popup なら前に出ている子の窓"""
    found = []
    @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(h, l):
        p = W.DWORD(); u32.GetWindowThreadProcessId(h, ctypes.byref(p))
        b = ctypes.create_unicode_buffer(256); u32.GetWindowTextW(h, b, 256)
        if (want is None or p.value == want) and TITLE in b.value and u32.IsWindowVisible(h):
            found.append(h)
        return True
    u32.EnumWindows(cb, 0)
    if not found: raise SystemExit('エディタの窓（%s）が見つからない' % TITLE)
    h = found[0]
    if popup:
        # 同じプロセスの見えているダイアログ（#32770）。いくつもあれば最後に出たもの（Z 順の一番上）
        p0 = W.DWORD(); u32.GetWindowThreadProcessId(h, ctypes.byref(p0))
        dlg = []
        @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
        def cb2(w, l):
            p = W.DWORD(); u32.GetWindowThreadProcessId(w, ctypes.byref(p))
            c = ctypes.create_unicode_buffer(64); u32.GetClassNameW(w, c, 64)
            if p.value == p0.value and c.value == '#32770' and u32.IsWindowVisible(w):
                dlg.append(w)
            return True
        u32.EnumWindows(cb2, 0)
        return dlg[0] if dlg else h
    return h


def client_size(h):
    r = W.RECT(); u32.GetClientRect(h, ctypes.byref(r)); return r.right, r.bottom


def shot(name):
    from PIL import Image
    h = hwnd()
    w, ht = client_size(h)
    flag = 3                                     # PW_CLIENTONLY | PW_RENDERFULLCONTENT
    if ED:                                       # エディタはメニューや題も入れて窓全体を撮る
        r = W.RECT(); u32.GetWindowRect.argtypes = [W.HWND, ctypes.POINTER(W.RECT)]
        u32.GetWindowRect(h, ctypes.byref(r)); w, ht = r.right - r.left, r.bottom - r.top
        flag = 2
    hdc = u32.GetDC(h)
    mdc = g32.CreateCompatibleDC(hdc)
    bmp = g32.CreateCompatibleBitmap(hdc, w, ht)
    old = g32.SelectObject(mdc, bmp)
    if not u32.PrintWindow(h, mdc, flag):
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
    """試験版 DLL をゲームのフォルダに置いて起動する（ゲームは build/test/ddraw.dll、-e のエディタは
    build/test/winspool.drv）。'en' を付けると DLL なしで起動。"""
    import shutil
    os.makedirs(os.path.dirname(PIDF), exist_ok=True)
    en = args[:1] == ['en']
    if en: args = args[1:]
    name = 'winspool.drv' if ED else 'ddraw.dll'
    dst = os.path.join(GAME, name)
    if en:
        if os.path.exists(dst): os.remove(dst)
    else:
        shutil.copy(os.path.join(ROOT, 'build', 'test', name), dst)
    env = dict(os.environ, RTCJP_LOG=os.path.join(ROOT, 'work', 'log.txt'), RTCJP_TEST='1', RTCJP_WINDOWED='1')
    if os.environ.get('DUMP'):
        d = os.path.join(ROOT, 'work', 'dump')
        os.makedirs(d, exist_ok=True)
        env['RTCJP_DUMP'] = d
    p = subprocess.Popen([os.path.join(GAME, 'RTCEditor.exe' if ED else 'RTC.exe')] + args, cwd=GAME, env=env)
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
    elif c == 'cmd':
        # メニューの命令（番号）をメインの窓に送る（エディタ用）
        global_ed = ED
        h = ed_main(pid(), False) if ED else u32.FindWindowExW(None, None, None, TITLE)
        u32.PostMessageW(h, 0x111, int(a[1], 0), 0); time.sleep(1)
    elif c == 'open':
        # エディタの「開く」を出して、ファイル名を入れて開く（-e で使う）
        d = hwnd()
        if d == ed_main(pid(), False):
            u32.PostMessageW(d, 0x111, 32813, 0); time.sleep(2)   # エディタ独自の「開く」
            d = hwnd()
        u32.GetDlgItem.restype = W.HWND
        u32.GetDlgItem.argtypes = [W.HWND, ctypes.c_int]
        e = u32.GetDlgItem(d, 1152) or u32.GetDlgItem(d, 1148)    # ファイル名の欄（古い形・新しい形）
        u32.SendMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPCWSTR]
        u32.SendMessageW(e, 0x0C, 0, os.path.join(GAME, a[1]))
        u32.SendMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
        u32.PostMessageW(d, 0x111, 1, 0); time.sleep(3)
    elif c == 'saveas':
        # エディタの「名前を付けて保存」で、a[1]（絶対パス）に保存する（-e で使う）
        u32.PostMessageW(ed_main(pid(), False), 0x111, 32815, 0); time.sleep(2)
        d = hwnd()
        u32.GetDlgItem.restype = W.HWND
        u32.GetDlgItem.argtypes = [W.HWND, ctypes.c_int]
        e = u32.GetDlgItem(d, 1152) or u32.GetDlgItem(d, 1148)
        if not e:
            # 新しい形の保存ダイアログ: ファイル名の欄は奥にある ID 1001 の Edit
            found = []
            @ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
            def cb3(w, l):
                n = ctypes.create_unicode_buffer(32); u32.GetClassNameW(w, n, 32)
                if n.value == 'Edit' and u32.GetDlgCtrlID(w) == 1001: found.append(w)
                return True
            u32.EnumChildWindows(d, cb3, 0)
            e = found[0] if found else None
        u32.SendMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPCWSTR]
        u32.SendMessageW(e, 0x0C, 0, a[1])
        u32.SendMessageW.argtypes = [W.HWND, W.UINT, W.WPARAM, W.LPARAM]
        u32.PostMessageW(d, 0x111, 1, 0); time.sleep(4)
    elif c == 'ok':
        # 前に出ているダイアログを OK で閉じる
        d = hwnd()
        if d != ed_main(pid(), False):
            u32.PostMessageW(d, 0x111, 1, 0); time.sleep(1)
    elif c == 'close':
        # エディタの前に出ているダイアログを「キャンセル」で閉じる（-e で使う）
        d = hwnd()
        if d != ed_main(pid(), False):
            # ID 2 が「キャンセル」でないダイアログ（タイルの内容の「編集」など）は OK で閉じる
            u32.GetDlgItem.restype = W.HWND
            u32.GetDlgItem.argtypes = [W.HWND, ctypes.c_int]
            b = ctypes.create_unicode_buffer(64)
            c = u32.GetDlgItem(d, 2)
            if c: u32.GetWindowTextW(c, b, 64)
            u32.PostMessageW(d, 0x111, 2 if not c or b.value in ('キャンセル', 'Cancel') else 1, 0); time.sleep(1)
    elif c == 'stop': stop()
    elif c == 'info': info()
    else: sys.exit(__doc__)
