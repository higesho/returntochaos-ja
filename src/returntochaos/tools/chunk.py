"""訳す文を束に分ける。
  python -I chunk.py        work/strings.json → work/chunks/NN.json（用語集にある文は除く）
束の形: [{"id": 番号, "en": 英文, "w": 1 行の上限の字数, "src": 出どころ}]
訳の形（work/out/NN.json）: [{"id": 番号, "ja": 訳文}]
"""
import os, json, glob

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
SKIP = {'NULL', 'MAY 2008', 'GEORGE GILBERT', 'dd'}
LIMIT_CH, LIMIT_N = 2500, 120


def main():
    d = json.load(open(os.path.join(ROOT, 'work', 'strings.json'), encoding='utf-8'))
    gl = json.load(open(os.path.join(ROOT, 'translation', 'glossary.json'), encoding='utf-8'))
    todo = []
    for i, e in enumerate(d):
        if e['en'] in gl or e['en'] in SKIP or not any(c.isalpha() for c in e['en']):
            continue
        todo.append({'id': i, 'en': e['en'], 'w': e['w'], 'src': e['src'][0]})
    out = os.path.join(ROOT, 'work', 'chunks')
    os.makedirs(out, exist_ok=True)
    for f in glob.glob(os.path.join(out, '*.json')): os.remove(f)
    chunks, cur, n = [], [], 0
    for e in todo:
        if cur and (n + len(e['en']) > LIMIT_CH or len(cur) >= LIMIT_N):
            chunks.append(cur); cur, n = [], 0
        cur.append(e); n += len(e['en'])
    if cur: chunks.append(cur)
    for k, c in enumerate(chunks):
        json.dump(c, open(os.path.join(out, '%02d.json' % k), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print(len(todo), '件を', len(chunks), '束に分けた')


if __name__ == '__main__':
    main()
