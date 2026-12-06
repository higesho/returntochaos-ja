"""エディタの訳す文を束に分ける。
  python -I edchunk.py     work/editor/res.json と code2.json → work/editor/chunks/NN.json、まとめ work/editor/strings.json
束の形: [{"id": 番号, "en": 英文, "max": 全角に直した字数の上限（0 は上限なし）, "kind": 出どころ}]
訳の形（work/editor/out/NN.json）: [{"id": 番号, "ja": 訳文}]
"""
import os, re, json

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
ED = os.path.join(ROOT, 'work', 'editor')
JUNK = {'Centre', 'Populate', 'Constructor', 'Destructor', 'Dlls', 'Modules', 'Layout'}
LIMIT_CH = 3500


def main():
    res = json.load(open(os.path.join(ED, 'res.json'), encoding='utf-8'))
    code = json.load(open(os.path.join(ED, 'code2.json'), encoding='utf-8'))
    items, seen = [], set()
    for e in res:
        mx = 0
        if e['kind'] == 'dlg' and e['w']:
            mx = max(2, e['w'] // 8)          # MS UI Gothic 9 で全角 1 字はおよそ 8 ダイアログ単位
        items.append({'en': e['en'], 'max': mx, 'kind': e['kind']})
        seen.add(e['en'])
    for e in code:
        t = e['en']
        if t in seen or t.strip() in JUNK:
            continue
        if re.fullmatch(r'\[[^\]]*\]', t) or '/*' in t or '*/' in t:
            continue                           # ダンジョン定義ファイルに書く文
        seen.add(t)
        items.append({'en': t, 'max': 0, 'kind': 'code'})
    for i, e in enumerate(items):
        e['id'] = i
    json.dump(items, open(os.path.join(ED, 'strings.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
    cd = os.path.join(ED, 'chunks')
    os.makedirs(cd, exist_ok=True)
    for f in os.listdir(cd):
        os.remove(os.path.join(cd, f))
    cur, size, n = [], 0, 0
    for e in items:
        cur.append({'id': e['id'], 'en': e['en'], 'max': e['max'], 'kind': e['kind']})
        size += len(e['en'])
        if size >= LIMIT_CH:
            json.dump(cur, open(os.path.join(cd, '%02d.json' % n), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
            cur, size, n = [], 0, n + 1
    if cur:
        json.dump(cur, open(os.path.join(cd, '%02d.json' % n), 'w', encoding='utf-8'), ensure_ascii=False, indent=0)
        n += 1
    print(len(items), '件', sum(len(e['en']) for e in items), '字', n, '束')


if __name__ == '__main__':
    main()
