"""動いているゲームのメモリを読む（試験用）。
  python -I mem.py 番地16進 [バイト数]
"""
import sys, os, ctypes
from ctypes import wintypes as W

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
k32 = ctypes.WinDLL('kernel32', use_last_error=True)
k32.OpenProcess.restype = W.HANDLE
k32.ReadProcessMemory.argtypes = [W.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]


def read(addr, n):
    pid = int(open(os.path.join(ROOT, 'work', 'pid.txt')).read())
    h = k32.OpenProcess(0x0010, False, pid)
    buf = ctypes.create_string_buffer(n)
    got = ctypes.c_size_t()
    k32.ReadProcessMemory(h, addr, buf, n, ctypes.byref(got))
    k32.CloseHandle(h)
    return buf.raw[:got.value]


if __name__ == '__main__':
    a = int(sys.argv[1], 16)
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 16
    d = read(a, n)
    print(' '.join('%08x' % int.from_bytes(d[i:i + 4], 'little') for i in range(0, len(d) - 3, 4)))
