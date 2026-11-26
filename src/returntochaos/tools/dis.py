"""RTC.exe を調べる道具。
  python -I dis.py xref <VA16進>        その番地を押す/参照する命令を探す
  python -I dis.py dis <VA16進> [命令数]  逆アセンブル
  python -I dis.py str <VA16進>         文字列を表示
"""
import sys, struct, pefile, capstone
EXE = r'L:\Games\RTC_V049\RTC.exe'
pe = pefile.PE(EXE, fast_load=True)
IB = pe.OPTIONAL_HEADER.ImageBase
img = pe.get_memory_mapped_image()
text = next(s for s in pe.sections if s.Name.startswith(b'.text'))
TS, TE = IB + text.VirtualAddress, IB + text.VirtualAddress + text.Misc_VirtualSize
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

def rd(va, n): return img[va - IB: va - IB + n]

def cstr(va):
    b = img[va - IB:]
    return b[:b.index(b'\0')].decode('latin1')

def dis(va, n=60):
    for i in md.disasm(rd(va, n * 16), va):
        print('%08x  %-24s %s %s' % (i.address, i.bytes.hex(), i.mnemonic, i.op_str))
        n -= 1
        if n <= 0: break

def xref(target):
    pat = struct.pack('<I', target)
    t = img[TS - IB:TE - IB]
    i = t.find(pat)
    while i >= 0:
        va = TS + i
        print('%08x  ctx: %s' % (va, rd(va - 3, 10).hex()))
        i = t.find(pat, i + 1)
    # call rel32
    for off in range(len(t) - 5):
        if t[off] == 0xe8 and (TS + off + 5 + struct.unpack_from('<i', t, off + 1)[0]) & 0xffffffff == target:
            print('%08x  call' % (TS + off))

if __name__ == '__main__':
    c = sys.argv[1]
    if c == 'dis': dis(int(sys.argv[2], 16), int(sys.argv[3]) if len(sys.argv) > 3 else 60)
    elif c == 'xref': xref(int(sys.argv[2], 16))
    elif c == 'str': print(cstr(int(sys.argv[2], 16)))
