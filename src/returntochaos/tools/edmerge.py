"""エディタの訳（work/editor/out/NN.json）を集めて検査し、translation/editor.json（{英文: 訳文}）にまとめる。
  python -I edmerge.py      検査の結果は work/editor/check.txt
translation/editor_fix.json（{英文: 訳文}）があれば、それで上書きする（手直し用）。訳文が null の文は訳さない（英語のまま残す）。
問題のある訳も editor.json には入れる（check.txt を見て editor_fix.json で直す）。ただし書式が合わない訳は入れない。
"""
import os, re, json, glob, sys, collections

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
ED = os.path.join(ROOT, 'work', 'editor')
sys.path.insert(0, os.path.dirname(__file__))
from merge import norm_specs


def width(s):
    """全角を 1、半角を 0.5 と数えた幅（& は数えない）"""
    t = s.replace('&&', '&').replace('&', '')
    return sum(0.5 if ord(c) < 0x80 or 0xff61 <= ord(c) <= 0xff9f else 1 for c in t)


def accel(s):
    m = re.search(r'&([^&])', s.replace('&&', ''))
    return m.group(1).upper() if m else None


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    items = {e['id']: e for e in json.load(open(os.path.join(ED, 'strings.json'), encoding='utf-8'))}
    outs = {}
    for f in sorted(glob.glob(os.path.join(ED, 'out', '*.json'))):
        try:
            for e in json.load(open(f, encoding='utf-8')):
                outs[int(e['id'])] = e['ja']
        except Exception as ex:
            print('読めない:', f, ex)
    fp = os.path.join(ROOT, 'translation', 'editor_fix.json')
    fix = json.load(open(fp, encoding='utf-8')) if os.path.exists(fp) else {}
    res, probs, missing = {}, [], 0
    for i, e in sorted(items.items()):
        en = e['en']
        if en in fix and fix[en] is None:
            continue
        ja = fix.get(en, outs.get(i))
        if ja is None:
            missing += 1
            continue
        ja = re.sub(r'\(&([a-z])\)', lambda m: '(&' + m.group(1).upper() + ')', ja)   # (&x) → (&X)
        p = []
        if not norm_specs(en, ja):
            p.append('書式')
        for c, name in (('\n', '改行'), ('\t', 'タブ')):
            if en.count(c) != ja.count(c):
                p.append(name)
        if accel(en) != accel(ja):
            p.append('&印')
        if e['max'] and width(ja.split('\t')[0]) > e['max']:
            p.append('長い(%.1f>%d)' % (width(ja), e['max']))
        try:
            ja.encode('cp932')
        except UnicodeEncodeError:
            p.append('字')
        if (en[:1] == ' ') != (ja[:1] == ' ') or (en[-1:] == ' ') != (ja[-1:] == ' '):
            p.append('空白')
        if p:
            probs.append((i, ' '.join(p), en, ja))
        if '書式' in p or '字' in p:
            continue
        res[en] = ja
    json.dump(res, open(os.path.join(ROOT, 'translation', 'editor.json'), 'w', encoding='utf-8'),
              ensure_ascii=False, indent=0, sort_keys=True)
    with open(os.path.join(ED, 'check.txt'), 'w', encoding='utf-8') as f:
        for i, p, en, ja in probs:
            f.write('%d\t%s\n  EN: %r\n  JA: %r\n' % (i, p, en, ja))
    print('訳あり', len(res), '件 / 問題', len(probs), '件 / 未訳', missing)
    print('問題の内訳', collections.Counter(x.split('(')[0] for _, p, _, _ in probs for x in p.split()))


if __name__ == '__main__':
    main()
