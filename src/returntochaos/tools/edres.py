"""RTCEditor.exe のリソース（ダイアログ・メニュー・文字列表）の文を抜き出す。
  python -I edres.py      → work/editor/res.json（[{"en", "kind", "id", "w"}]）と、ダイアログの一覧 work/editor/dialogs.txt
kind: dlg（ダイアログの題と部品の文）、menu（メニュー）、str（文字列表）
w: 目安の幅（ダイアログ単位。部品の幅、無ければ 0）
"""
import os, sys, json, struct
import pefile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
EXE = os.path.join(ROOT, '..', 'RTCEditor.exe')


def wstr(d, o):
    """0 終わりの UTF-16 を読む。返り値は (文字列, 次の位置)"""
    e = o
    while d[e:e + 2] != b'\0\0':
        e += 2
    return d[o:e].decode('utf-16-le'), e + 2


def sz_or_ord(d, o):
    """名前か番号（0xFFFF の後に番号）"""
    if d[o:o + 2] == b'\xff\xff':
        return struct.unpack_from('<H', d, o + 2)[0], o + 4
    return wstr(d, o)


def align4(o):
    return (o + 3) & ~3


def parse_dialog(d):
    """DLGTEMPLATE / DLGTEMPLATEEX を読む。{caption, font, items:[{id, cls, text, x, y, cx, cy}]}"""
    ex = struct.unpack_from('<HH', d, 0) == (1, 0xffff)
    if ex:
        _, _, helpid, exstyle, style, n, x, y, cx, cy = struct.unpack_from('<HHIIIHhhhh', d, 0)
        o = 26
    else:
        style, exstyle, n, x, y, cx, cy = struct.unpack_from('<IIHhhhh', d, 0)
        o = 18
    menu, o = sz_or_ord(d, o)
    cls, o = sz_or_ord(d, o)
    cap, o = wstr(d, o)
    font = None
    if style & 0x40 or style & 0x48:   # DS_SETFONT
        if ex:
            pt, wt, it, cs = struct.unpack_from('<HHBB', d, o)
            o += 6
        else:
            pt = struct.unpack_from('<H', d, o)[0]
            o += 2
        face, o = wstr(d, o)
        font = (pt, face)
    items = []
    for _ in range(n):
        o = align4(o)
        if ex:
            hid, iex, ist, ix, iy, icx, icy, iid = struct.unpack_from('<IIIhhhhI', d, o)
            o += 24
        else:
            ist, iex, ix, iy, icx, icy, iid = struct.unpack_from('<IIhhhhH', d, o)
            o += 18
        icls, o = sz_or_ord(d, o)
        itxt, o = sz_or_ord(d, o)
        extra = struct.unpack_from('<H', d, o)[0]
        o += 2 + extra
        items.append({'id': iid, 'cls': icls, 'text': itxt, 'x': ix, 'y': iy, 'cx': icx, 'cy': icy, 'style': ist})
    return {'ex': ex, 'caption': cap, 'font': font, 'cx': cx, 'cy': cy, 'items': items}


def parse_menu(d):
    """MENUTEMPLATE（普通の形）の文を集める"""
    ver, hs = struct.unpack_from('<HH', d, 0)
    out = []
    if ver != 0:
        return out
    o = 4 + hs
    depth = 1
    while o < len(d) and depth > 0:
        fl = struct.unpack_from('<H', d, o)[0]
        o += 2
        if not fl & 0x10:      # MF_POPUP でなければ番号がある
            o += 2
        t, o = wstr(d, o)
        if t:
            out.append(t)
        if fl & 0x10:
            depth += 1
        if fl & 0x80:          # MF_END
            depth -= 1
            if fl & 0x10:
                pass
    return out


def resources():
    pe = pefile.PE(EXE)
    img = pe.get_memory_mapped_image()
    for t in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        for n in t.directory.entries:
            for l in n.directory.entries:
                e = l.data.struct
                yield t.id, n.id if n.id is not None else str(n.name), l.id, img[e.OffsetToData:e.OffsetToData + e.Size]


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    out, seen = [], {}
    lines = []

    def add(en, kind, rid, w=0):
        if not en or not any(c.isalpha() for c in en):
            return
        if en in seen:
            seen[en]['w'] = max(seen[en]['w'], w)
            return
        seen[en] = {'en': en, 'kind': kind, 'id': rid, 'w': w}
        out.append(seen[en])

    for typ, rid, lang, d in resources():
        if typ == 5:
            dl = parse_dialog(d)
            lines.append('== DIALOG %s lang=%x %dx%d font=%s caption=%r' % (rid, lang, dl['cx'], dl['cy'], dl['font'], dl['caption']))
            add(dl['caption'], 'dlg', rid, dl['cx'])
            for it in dl['items']:
                lines.append('  %5s %-14s %4d,%4d %4dx%3d %r' % (it['id'], it['cls'], it['x'], it['y'], it['cx'], it['cy'], it['text']))
                if isinstance(it['text'], str) and it['cls'] in (0x80, 0x82, 'Button', 'Static', 'button', 'static'):
                    add(it['text'], 'dlg', rid, it['cx'])
        elif typ == 4:
            for t in parse_menu(d):
                add(t, 'menu', rid)
        elif typ == 6:
            o = 0
            for k in range(16):
                n = struct.unpack_from('<H', d, o)[0]
                s = d[o + 2:o + 2 + n * 2].decode('utf-16-le')
                o += 2 + n * 2
                if s:
                    add(s, 'str', (rid - 1) * 16 + k)
    os.makedirs(os.path.join(ROOT, 'work', 'editor'), exist_ok=True)
    json.dump(out, open(os.path.join(ROOT, 'work', 'editor', 'res.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
    open(os.path.join(ROOT, 'work', 'editor', 'dialogs.txt'), 'w', encoding='utf-8').write('\n'.join(lines))
    from collections import Counter
    print(len(out), '件', Counter(e['kind'] for e in out), sum(len(e['en']) for e in out), '字')


if __name__ == '__main__':
    main()
