"""訳（work/out/NN.json）を集めて検査し、translation/ja.json（{英文: 訳文}）にまとめる。
  python -I merge.py          検査の結果は work/check.txt
  python -I merge.py --strict 問題のある訳は ja.json に入れない
translation/fix.json（{英文: 訳文}）があれば、それで上書きする（手直し用）。
"""
import os, re, json, glob, sys, collections

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
sys.path.insert(0, os.path.dirname(__file__))
from make_data import load_bdf, FONT

SPEC = re.compile(r'%[A-Z][A-Z0-9_\-]*%|%%|%\*?[0-9.]*[sidcu]|%[1-9]')


def specs(s):
    return [m.group() for m in SPEC.finditer(s)]


def norm_specs(en, ja):
    """英文の書式の並びと、訳文の書式（%1 などの番号指定を含む）が合うか。"""
    e = [x for x in specs(en) if x != '%%']
    j = [x for x in specs(ja) if x != '%%']
    if any(re.fullmatch(r'%[1-9]', x) for x in j):
        named = [x for x in j if not re.fullmatch(r'%[1-9]', x)]
        nums = sorted(int(x[1]) for x in j if re.fullmatch(r'%[1-9]', x))
        plain = [x for x in e if not x.startswith('%') or not x.endswith('%') or len(x) <= 2]
        tokens = [x for x in e if len(x) > 2 and x.endswith('%') and x[1].isalpha()]
        return sorted(named) == sorted(tokens) and nums == list(range(1, len(plain) + 1))
    return collections.Counter(e) == collections.Counter(j)


def runes(s):
    """大文字の文の中の小文字（ルーン記号）。大文字小文字まじりの普通の英文なら None。"""
    t = SPEC.sub('', s)
    words = re.findall(r'[A-Za-z]+', t)
    if any(re.search(r'[a-z]', w) and re.search(r'[A-Z]', w) for w in words):
        return None
    low = [w for w in words if w.islower()]
    if any(len(w) >= 3 and w not in ('dd',) for w in low):
        return None          # 普通の英文（小文字の語がある）
    return sorted(''.join(low))


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    strict = '--strict' in sys.argv
    glyphs = load_bdf(FONT)
    chunks = {}
    for f in sorted(glob.glob(os.path.join(ROOT, 'work', 'chunks', '*.json'))):
        for e in json.load(open(f, encoding='utf-8')):
            chunks[e['id']] = (os.path.basename(f), e)
    outs = {}
    for f in sorted(glob.glob(os.path.join(ROOT, 'work', 'out', '*.json'))):
        try:
            for e in json.load(open(f, encoding='utf-8')):
                outs[int(e['id'])] = e['ja']
        except Exception as ex:
            print('読めない:', f, ex)
    fix = {}
    fp = os.path.join(ROOT, 'translation', 'fix.json')
    if os.path.exists(fp):
        fix = json.load(open(fp, encoding='utf-8'))
    res, probs = {}, []
    missing = collections.Counter()
    for i, (cf, e) in sorted(chunks.items()):
        en = e['en']
        ja = fix.get(en, outs.get(i))
        if ja is None:
            missing[cf] += 1
            continue
        p = []
        for ln in ja.split('\\'):
            if len(ln) > max(e['w'], 1):
                p.append('長い(%d>%d)' % (len(ln), e['w']))
        if not norm_specs(en, ja):
            p.append('書式')
        r = runes(en)
        if r is not None and r != sorted(''.join(re.findall(r'[a-z]', SPEC.sub('', ja)))):
            p.append('小文字')
        bad = [c for c in ja if ord(c) >= 0x80 and c not in glyphs]
        if bad: p.append('字なし:' + ''.join(sorted(set(bad))))
        if re.search(r'[Ａ-Ｚａ-ｚ０-９｡-ﾟ]', ja): p.append('全角英数か半角カナ')
        if p:
            probs.append((cf, i, ' '.join(p), en, ja))
            if strict: continue
        res[en] = ja
    json.dump(res, open(os.path.join(ROOT, 'translation', 'ja.json'), 'w', encoding='utf-8'),
              ensure_ascii=False, indent=0, sort_keys=True)
    with open(os.path.join(ROOT, 'work', 'check.txt'), 'w', encoding='utf-8') as f:
        for cf, i, p, en, ja in probs:
            f.write('%s\t%d\t%s\n  EN: %s\n  JA: %s\n' % (cf, i, p, en, ja))
    print('訳あり', len(res), '件 / 問題', len(probs), '件 / 未訳', dict(missing))
    print('問題の内訳', collections.Counter(p.split('(')[0].split(':')[0] for _, _, ps, _, _ in probs for p in ps.split()))


if __name__ == '__main__':
    main()
