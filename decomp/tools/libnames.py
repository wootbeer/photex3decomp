"""Finds a Visual C++ library's functions in a Windows program, and prints "address name" for symbols.txt.

    python decomp/tools/libnames.py fury3 vc22/LIB/LIBC.LIB [more.LIB ...]

Only functions whose code occurs once in the program and once in the libraries are given.
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photex  # noqa: E402


def members(b):
    i = 8
    while i + 60 <= len(b):
        name, size = b[i:i + 16].strip(), int(b[i + 48:i + 58])
        if name not in (b'/', b'//'):
            yield b[i + 60:i + 60 + size]
        i += 60 + size + (size & 1)


def functions(d):
    """(name, code, places the linker fills in) of each function, in sections of their own or shared ones"""
    if d[:2] != b'\x4c\x01':
        return
    sections, = struct.unpack_from('<H', d, 2)
    table, count = struct.unpack_from('<II', d, 8)
    text, i, found = table + 18 * count, 0, {}
    while i < count:
        r = d[table + 18 * i:table + 18 * i + 18]
        name = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else \
            d[text + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
        value, section, _, scope, more = struct.unpack('<IhHBB', r[8:])
        if section > 0 and scope == 2:
            found.setdefault(section, []).append((value, name.decode('latin1')))
        i += 1 + more
    start = 20 + struct.unpack_from('<H', d, 16)[0]
    for s in range(sections):
        size, at, relocs = struct.unpack_from('<III', d, start + 40 * s + 16)
        n, = struct.unpack_from('<H', d, start + 40 * s + 32)
        if not struct.unpack_from('<I', d, start + 40 * s + 36)[0] & 0x20 or not at or s + 1 not in found:
            continue
        fixed = {struct.unpack_from('<I', d, relocs + 10 * k)[0] for k in range(n)}
        yield found[s + 1], d[at:at + size].rstrip(b'\xcc\x90'), fixed


def main():
    photex.game = sys.argv[1]
    exe, _ = photex.load()
    base, code = exe.code[0], bytes(exe.code[1])
    named, size = {}, 0
    for path in sys.argv[2:]:
        for d in members(open(path, 'rb').read()):
            for names, c, fixed in functions(d):
                known, i, p = 0, 0, b''
                while i < len(c):
                    if i in fixed:
                        p, i = p + b'.{%d}' % min(4, len(c) - i), i + 4
                    else:
                        p, i, known = p + re.escape(c[i:i + 1]), i + 1, known + 1
                if known < 20:
                    continue
                at = [m.start() + base for m in re.finditer(p, code, re.S)]
                if len(at) == 1:
                    size += len(c)
                    for offset, name in names:
                        named.setdefault(at[0] + offset, set()).add(name)
    have = photex.table('symbols.txt')
    out = [(a, min(n)) for a, n in sorted(named.items()) if len(n) == 1 and a not in have]
    print('\n'.join('%x %s' % x for x in out))
    print('%d names, %d bytes' % (len(out), size), file=sys.stderr)


if __name__ == '__main__':
    main()
