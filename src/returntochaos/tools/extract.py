"""訳す英文を集める。
  python -I extract.py      → work/strings.json（[{"en", "kind", "src", "w"}]、en の重複は 1 つにまとめる）

  kind: ui（RTC.exe の表示文）、obj（Objects.dat の物・呪文・攻撃などの名前）、mod（ダンジョン定義 *.txt の文）
  w: 1 行の長さの目安（英文の最も長い行の字数）
Objects.dat の中身は、ゲームが解凍したものを試験版 DLL で書き出した work/dump/0004.bin から読む
（RTCJP_DUMP。tools/win.py start を DUMP=1 で起動すると書き出す）。
"""
import os, re, json, glob, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
GAME = os.path.abspath(os.path.join(ROOT, '..'))

# ダンジョン定義で、画面に出る文を持つ項目
MOD_KEYS = {'TEXT', 'TITLE', 'NAME', 'DESCRIPTION_TEXT', 'DISCOVERY_TEXT', 'BODY', 'CREDIT'}
TEXT_SECTION = 'Text Strings'

# RTC.exe の中で、画面に出ない語（設定・ダンジョン定義の命令語など）
EXE_SKIP = set('''
RTCSV RTCMV APPICON TRUEVISION-XFILE JFIF 8BPS FALSE TRUE NULL DATE TOTAL DIOLRH DIOLSH DIOLAN DIOLHST DIOLO DIOLH
DIOLP DIOLL DIOLM DIOLQ DIOLI DESTROY RELEASE TOGGLE DEACTIVATE ACTIVATE ACTION WEST SOUTH EAST NORTH OPBY DIOLPHF
DIOLPSN DIOLPP DIOLPDD THERON ENTRANCE AUTHOR RTCQ NAME CREDIT BODY TITLE TIME ENERGY LEVEL BUFFERS FILE REPLACE
SHADED TRANSPARENT SCALINGS BITMAPS FONT FLOOR ROOF WINDOW SHAPE METHODS STATS DAMAGEDBY PROPERTIES OPENS SOUNDS
ICONS CLONES SLEEP FOOTSTEP BACK NETA DAIN KATH HINT SCROLL MAIN ORACLE MAKENEW DESCRIPTION TABLET FOREGROUND
BACKGROUND TEXT RADIUS MONSTER OBJECT WALLSET BONES OTHER HIDDEN GENDER STATE LIFETIME CHARGE RUNES HOLDS SCOPE LOOP
SOUND SHOP VALUE SHOOTS COUNT DELAY CONDITION OPTIONS BUTTON TIMEOUT ATTRACTS NUMBER DAMAGE GENERATES CREATURES WALL
WTMP RFMP DOUBLE HALF HAND MOUSE SPELL PARTY WTMOC RFMO RFMOR RFMOC NAND MEMBERS CHARACTER MEMBER DIRECTION RIGHT
LEFT SINGLE TYPE INFO SYSTEM ESCAPE CENTRE SOUTHWEST SOUTHEAST NORTHWEST NORTHEAST HACKED CLOSED OPENED OPEN ACTIVE
VISIBLE INACTIVE INVISIBLE DESTINATION LOCATION TARGET CARRYING DELAYS FRAME NUMBERS POISON SIZE POSITION SHADE
OFFSET ATTRS BITMAP FADE QUARTERS LEFTANDRIGHT UPANDDOWN DOWN HMXB AMIGA POINTER CACHE NORMAL SCREENSHOTS FULLSCREEN
PLAYBACK COMPILE TEST NUMPAD0 NUMPAD1 NUMPAD2 NUMPAD3 NUMPAD4 NUMPAD5 NUMPAD6 NUMPAD7 NUMPAD8 NUMPAD9 SPACEBAR RETURN
BACKSPACE PAGEDOWN DELETE PAGEUP HOME INSERT END TAB YES NO ALL NONE ERROR MODULE SAVE LOAD MUSIC FIGHTER NINJA
PRIEST WIZARD DUNGEON RTC FILE ITEMS
STEPLIGHTING BOOTTEXT FRAMERATE TRANSPARENCY FOOTSTEPS DIFFICULTY SV? 0,0,0,SOUTH
'''.split())


def exe_strings():
    d = open(os.path.join(GAME, 'RTC.exe'), 'rb').read()
    out = []
    for m in re.finditer(rb'[\x20-\x7e]{2,}\x00', d[0xdd000:0xf6000]):
        s = m.group()[:-1].decode()
        t = re.sub(r'%[-*0-9.]*[sidcu%]', '', s)
        if re.search(r'[a-z]', t) or '_' in s or '=' in s or s.endswith(':') or s.startswith('%VALUE'):
            continue
        if not re.search(r'[A-Z]{2,}', t):
            continue
        if s in EXE_SKIP or re.fullmatch(r'RTC[SM]V\d+', s) or re.fullmatch(r'[A-Z]+:[A-Z0-9]*', s):
            continue
        if re.fullmatch(r'[A-Z0-9]{1,5}', s) and s not in ('QUIT', 'DONE', 'NEXT', 'LAST', 'EDIT', 'OK', 'SAVE', 'LOAD'):
            continue
        out.append(s)
    return out


def obj_strings():
    p = os.path.join(ROOT, 'work', 'dump', '0004.bin')
    d = open(p, 'rb').read()
    out = []
    for m in re.finditer(rb'[\x20-\x7e]{2,}\x00', d):
        s = m.group()[:-1].decode()
        if '_' in s or not re.search(r'[A-Z]{2,}', s) or s in ('cHRM',):
            continue
        out.append(s)
    return out


def mod_strings():
    out = []
    files = sorted(glob.glob(os.path.join(GAME, 'Modules', '*.txt')) + glob.glob(os.path.join(GAME, 'Modules', '*', '*.txt')))
    for f in files:
        name = os.path.relpath(f, os.path.join(GAME, 'Modules')).replace('\\', '/')
        t = open(f, encoding='latin1').read()
        t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
        section = ''
        for line in t.splitlines():
            m = re.match(r'\s*\[(.+)\]\s*$', line)
            if m:
                section = m.group(1)
                continue
            for m in re.finditer(r'(?:^|\t)\s*([A-Z_0-9]+)\.*=\(((?:[^()]|\([^()]*\))*)\)', line):
                k, v = m.group(1), m.group(2)
                if not v.strip() or not re.search(r'[A-Za-z]{2,}', v):
                    continue
                if section == TEXT_SECTION or k in MOD_KEYS:
                    if re.fullmatch(r'[A-Z0-9_]+', v) and '_' in v:
                        continue     # 識別子
                    out.append((v, '%s [%s] %s' % (name, section, k)))
    return out


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    ents = {}

    def add(s, kind, src):
        e = ents.get(s)
        if not e:
            e = ents[s] = {'en': s, 'kind': kind, 'src': [], 'w': max(len(x) for x in s.split('\\'))}
        if src not in e['src'] and len(e['src']) < 4:
            e['src'].append(src)
    for s in exe_strings(): add(s, 'ui', 'RTC.exe')
    for s in obj_strings(): add(s, 'obj', 'Objects.dat')
    for s, src in mod_strings(): add(s, 'mod', src)
    out = list(ents.values())
    json.dump(out, open(os.path.join(ROOT, 'work', 'strings.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    from collections import Counter
    print(len(out), '件', Counter(e['kind'] for e in out), sum(len(e['en']) for e in out), '字')


if __name__ == '__main__':
    main()
