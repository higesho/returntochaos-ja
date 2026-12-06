"""DLL に埋め込むデータ（訳の表とフォント）を作る。
  python -I make_data.py [訳の表.json ...]   → build/rtcjp.dat
訳の表は {"英語": "日本語", ...} の JSON（translation/ の中のもの全部を既定で読む）。
フォントは東雲フォント 12 ドットの太字（font/shnmk12b.bdf）から、訳に使う字だけを取り出す。

rtcjp.dat の形（すべて little endian）:
  "RTJ1" u32 版
  u32 表の数 n, u32 字の数 g
  n 個: u32 英語の位置, u32 日本語の位置（文字列の領域の先頭から。どちらも UTF-8、0 終端）
  g 個: u16 文字（UTF-16）を昇順
  g 個: 24 バイト（12 行 × 2 バイト、上位ビットが左）
  u32 文字列の領域の長さ, 文字列の領域
"""
import sys, os, re, json, glob, struct

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
FONT = os.path.join(ROOT, 'font', os.environ.get('RTCJP_FONT', 'shnmk12b.bdf'))
BASE = ''.join(chr(c) for c in range(0x3041, 0x3094)) + ''.join(chr(c) for c in range(0x30a1, 0x30f7)) + \
       '、。・ー「」『』（）！？：；…―～＝＋－×÷％＆＊＠＃＄／＼｜〈〉《》【】０１２３４５６７８９'


def load_bdf(path):
    """JIS 0208 の BDF を {文字: 24 バイト} にする。"""
    glyphs = {}
    lines = open(path, encoding='latin1').read().splitlines()
    i = 0
    while i < len(lines):
        if lines[i].startswith('ENCODING'):
            jis = int(lines[i].split()[1])
            j = i
            while not lines[j].startswith('BITMAP'): j += 1
            rows = [int(x, 16) for x in lines[j + 1:j + 13]]
            hi, lo = jis >> 8, jis & 0xff
            # JIS → Shift_JIS → 文字
            s1 = (hi + 1) // 2 + (0x70 if hi <= 0x5e else 0xb0)
            s2 = lo + (0x1f if hi & 1 else 0x7e)
            if hi & 1 and s2 >= 0x7f: s2 += 1
            try:
                ch = bytes([s1, s2]).decode('cp932')
            except UnicodeDecodeError:
                ch = None
            if ch and len(ch) == 1:
                glyphs[ch] = b''.join(struct.pack('>H', r) for r in rows)
            i = j + 13
        else:
            i += 1
    return glyphs


def load_tables(paths):
    tab = {}
    for p in paths:
        for k, v in json.load(open(p, encoding='utf-8')).items():
            if v and not k.startswith('_'): tab[k] = v
    return tab


def default_tables():
    """用語集（抜き出した文にあるものだけ）＋ ja.json。複数行の文は、行の数が同じなら 1 行ずつの予備も入れる。"""
    tr = os.path.join(ROOT, 'translation')
    known = set()
    sp = os.path.join(ROOT, 'work', 'strings.json')
    if os.path.exists(sp):
        known = {e['en'] for e in json.load(open(sp, encoding='utf-8'))}
    gl = load_tables([os.path.join(tr, 'glossary.json')])
    tab = {k: v for k, v in gl.items() if k in known or not known}
    jp = os.path.join(tr, 'ja.json')
    if os.path.exists(jp):
        tab.update(load_tables([jp]))
    ex = os.path.join(tr, 'extra.json')       # 遊んで見つけた、抜き出しで漏れた文
    if os.path.exists(ex):
        tab.update(load_tables([ex]))
    lines = {}
    for k, v in list(tab.items()):
        ke, ve = k.split('\\'), v.split('\\')
        if len(ke) > 1 and len(ke) == len(ve):
            for a, b in zip(ke, ve):
                if re.search(r'[A-Z]{2,}', re.sub(r'%[A-Z_0-9\-]*%|%[-*0-9.]*[sidcu]', '', a)) and b.strip() and a not in tab:
                    lines.setdefault(a, b)
    for a, b in lines.items():
        tab.setdefault(a, b)
    return tab


def build(tab, out):
    glyphs = load_bdf(FONT)
    chars = set(BASE)
    for v in tab.values():
        chars.update(c for c in v if ord(c) >= 0x80)
    missing = sorted(c for c in chars if c not in glyphs)
    if missing:
        print('フォントに無い字:', ''.join(missing))
    chars = sorted(c for c in chars if c in glyphs and ord(c) < 0x10000)
    pool = bytearray()
    ents = []

    def put(s):
        o = len(pool)
        pool.extend(s.encode('utf-8') + b'\0')
        return o
    for k in sorted(tab):
        ents.append((put(k), put(tab[k])))
    b = bytearray(b'RTJ1')
    b += struct.pack('<III', 1, len(ents), len(chars))
    for a, c in ents: b += struct.pack('<II', a, c)
    for c in chars: b += struct.pack('<H', ord(c))
    for c in chars: b += glyphs[c]
    b += struct.pack('<I', len(pool)) + pool
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(b)
    print(out, len(b), 'bytes', len(ents), '件', len(chars), '字')


def build_editor(out):
    """エディタ用（build/rtced.dat）。translation/editor.json と editor_extra.json。字の形は入れない（Windows のフォントで描く）"""
    tr = os.path.join(ROOT, 'translation')
    tab = load_tables([p for p in (os.path.join(tr, 'editor.json'), os.path.join(tr, 'editor_extra.json')) if os.path.exists(p)])
    pool = bytearray()
    ents = []

    def put(s):
        o = len(pool)
        pool.extend(s.encode('utf-8') + b'\0')
        return o
    bad = [v for v in tab.values() if not can_acp(v)]
    if bad:
        print('Shift_JIS にできない訳:', bad[:5])
    for k in sorted(tab):
        ents.append((put(k), put(tab[k])))
    b = bytearray(b'RTJ1') + struct.pack('<III', 1, len(ents), 0)
    for a, c in ents: b += struct.pack('<II', a, c)
    b += struct.pack('<I', len(pool)) + pool
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(b)
    print(out, len(b), 'bytes', len(ents), '件')


def can_acp(s):
    try:
        s.encode('cp932')
        return True
    except UnicodeEncodeError:
        return False


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    if sys.argv[1:] == ['--editor']:
        build_editor(os.path.join(ROOT, 'build', 'rtced.dat'))
        sys.exit()
    tab = load_tables(sys.argv[1:]) if sys.argv[1:] else default_tables()
    build(tab, os.path.join(ROOT, 'build', 'rtcjp.dat'))
