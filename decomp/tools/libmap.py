"""Finds which part of a Windows program is a compiler's library, member by member, and writes decomp/GAME/library.txt.

    python decomp/tools/libmap.py hellbender vc41/LIB/LIBCMT.LIB vc41/MFC/LIB/NAFXCW.LIB [--names]

A piece of code is recognised by its bytes; where the same bytes stand at several places, or are few, by whom it calls and who
calls it. Every piece found gives the addresses of what it uses, functions and variables: --names puts those that have
no name yet into symbols.txt, as the linker writes them. libnames.py is simpler and gives only what is unique.
"""
import bisect
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photex  # noqa: E402

CALL = 0x14


def members(b):
    """(name, bytes) of each object file in a library"""
    long, i = b'', 8
    while i + 60 <= len(b):
        name, size = b[i:i + 16].strip(), int(b[i + 48:i + 58])
        d = b[i + 60:i + 60 + size]
        if name == b'//':
            long = d
        elif name != b'/':
            if name[:1] == b'/':
                k = int(name[1:])
                name = long[k:long.index(b'\0', k)]
            yield name.rstrip(b'/').decode('latin1'), d
        i += 60 + size + (size & 1)


def pieces(d):
    """([(place, name)], code, {place: (symbol, kind of address)}) of each section with code"""
    if d[:2] != b'\x4c\x01':
        return
    sections, = struct.unpack_from('<H', d, 2)
    table, count = struct.unpack_from('<II', d, 8)
    text, i, symbols, here = table + 18 * count, 0, {}, {}
    while i < count:
        r = d[table + 18 * i:table + 18 * i + 18]
        name = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else d[text + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
        value, section, kind, scope, more = struct.unpack('<IhHBB', r[8:])
        symbols[i] = name.decode('latin1')
        if section > 0 and (kind == 0x20 or scope == 2) and scope in (2, 3) and name[:1] != b'.':
            here.setdefault(section, []).append((value, symbols[i]))
        i += 1 + more
    start = 20 + struct.unpack_from('<H', d, 16)[0]
    for s in range(sections):
        size, at, relocs = struct.unpack_from('<III', d, start + 40 * s + 16)
        n, = struct.unpack_from('<H', d, start + 40 * s + 32)
        if struct.unpack_from('<I', d, start + 40 * s + 36)[0] & 0x20 and at and size:
            fixed = [struct.unpack_from('<IIH', d, relocs + 10 * k) for k in range(n)]
            yield sorted(here.get(s + 1, [])), d[at:at + size].rstrip(b'\xcc\x90'), {a: (symbols[k], t) for a, k, t in fixed if k in symbols}


def find(base, code, paths):
    """[(library, member, names, length, known bytes, fixed, places in the program)]"""
    out = []
    for path in paths:
        for member, d in members(open(path, 'rb').read()):
            for names, c, fixed in pieces(d):
                p, i, known = b'', 0, 0
                while i < len(c):
                    if i in fixed:
                        p, i = p + b'.{%d}' % min(4, len(c) - i), i + 4
                    else:
                        p, i, known = p + re.escape(c[i:i + 1]), i + 1, known + 1
                if known >= 6:
                    at = [m.start() + base for m in re.finditer(b'(?=%s)' % p, code, re.S)]
                    if at:
                        out.append((os.path.basename(path), member, names, len(c), known, fixed, at))
    return out


def settle(base, code, found):
    """({name: address}, {address: piece})"""
    at, placed, left = {}, {}, list(found)

    def uses(piece, a):
        for k, (name, kind) in piece[5].items():
            if k + 4 <= piece[3] and kind in (6, CALL) and name[:1] not in '$.':
                v, = struct.unpack_from('<i', code, a - base + k)
                yield name, kind, (v + a + k + 4 if kind == CALL else v) & 0xffffffff

    def accept(piece, a):
        left.remove(piece)
        if a not in placed or placed[a][3] < piece[3]:
            placed[a] = piece
            for place, name in piece[2]:
                at.setdefault(name, a + place)
            for name, kind, t in uses(piece, a):
                at.setdefault(name, t)
    for piece in found:
        if len(piece[6]) == 1 and piece[4] >= 16:
            accept(piece, piece[6][0])
    before = None
    while before != len(left):
        before = len(left)
        for piece in list(left):
            called = [a for a in piece[6] if any(at.get(n) == a + place for place, n in piece[2])]
            fits = [a for a in piece[6] if [t for n, k, t in uses(piece, a) if k == CALL and n in at] and all(
                at.get(n, t) == t for n, k, t in uses(piece, a) if k == CALL)]
            if called:
                accept(piece, called[0])
            elif len(piece[6]) == 1 and fits:
                accept(piece, fits[0])
    return at, placed


def main():
    args = [a for a in sys.argv[1:] if a != '--names']
    photex.game = args[0]
    exe, program = photex.load()
    base, code = exe.code[0], bytes(exe.code[1])
    at, placed = settle(base, code, find(base, code, args[1:]))
    with open(photex.here('library.txt'), 'w', newline='\n') as out:
        out.write('# Made by libmap.py: the code that is of the compiler\'s libraries. start end library member name\n')
        for a, (library, member, names, n, _, _, _) in sorted(placed.items()):
            out.write('%x %x %s %s %s\n' % (a, a + n, library, member.replace('\\', '/').rsplit('/', 1)[-1], names[0][1] if names else '-'))
    starts, inside = sorted(placed), 0
    functions = [a for a in program.functions if a >= starts[0]]
    for a in functions:
        k = starts[bisect.bisect(starts, a) - 1]
        inside += a < k + placed[k][3]
    print('%d pieces, %d bytes, from %x on; %d of the %d functions there' % (
        len(placed), sum(p[3] for p in placed.values()), starts[0], inside, len(functions)))
    if '--names' in sys.argv:
        have = photex.table('symbols.txt')
        names, new = set(have.values()), {}
        for n, a in sorted(at.items()):
            n = re.sub(r'\$S\d+$', '', n)                  # a static variable
            if a >= base and n != '_' and not n.startswith('_$S') and a not in have and n not in names and not n.startswith('__imp_'):
                new.setdefault(a, n)
        with open(photex.here('symbols.txt'), 'a', newline='\n') as out:
            out.write('\n# The libraries\' functions and variables, by what their code uses: libmap.py --names\n')
            out.writelines('%x %s\n' % x for x in sorted(new.items()))
        print('%d names' % len(new))


if __name__ == '__main__':
    main()
