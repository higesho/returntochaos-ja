"""RTC のデータ（Init.dat・Objects.dat・*.RTC など）の暗号を解く。
  python -I rtcdat.py dec 入力 出力      解いた中身を書き出す（検査値も確かめる）
"""
import sys, struct


def decrypt(raw):
    check, key = struct.unpack_from('<Ii', raw, 0)
    data = bytearray(raw[8:])
    k = key & 0xffffffff
    for i in range(len(data)):
        m = i & 3
        if m == 0:
            b = k & 0xff
            k = (k + 1) & 0xffffffff
        elif m == 1:
            b = (k >> 8) & 0xff
            k = (k * 13) & 0xffffffff
        elif m == 2:
            b = (k >> 16) & 0xff
            k ^= b * 0x01010101
        else:
            b = (k >> 24) & 0xff
            k = (k - 1) & 0xffffffff
        data[i] ^= b
    s = 0x47102
    for i, c in enumerate(data):
        if c >= 0x80: c -= 0x100
        s = (s + (c << (i & 31))) & 0xffffffff
    return bytes(data), s == check


if __name__ == '__main__':
    if len(sys.argv) == 4 and sys.argv[1] == 'dec':
        d, ok = decrypt(open(sys.argv[2], 'rb').read())
        open(sys.argv[3], 'wb').write(d)
        print(sys.argv[2], len(d), 'bytes', 'check OK' if ok else 'check NG')
    else:
        sys.exit(__doc__)
