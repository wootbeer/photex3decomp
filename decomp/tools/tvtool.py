"""Terminal Velocity: checks and unpacks your files, maps GAME.EXE, writes an annotated listing.

    python decomp/tools/tvtool.py check           check GAME.EXE
    python decomp/tools/tvtool.py funcs           the functions -> decomp/tv/functions.txt
    python decomp/tools/tvtool.py list [address]  annotated disassembly -> build/tv.lst, or one function
    python decomp/tools/tvtool.py strings         the strings, with who uses them
    python decomp/tools/tvtool.py pod FILE [DIR]  list a .POD, or unpack it

GAME.EXE is looked for in gamefiles/tv, or in TV_DIR.
"""
import bisect
import collections
import hashlib
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TV = os.path.join(ROOT, 'decomp', 'tv')
SHA1 = {'69f51c805d2c80ae1d1fdc4c7a6b08dda879fa38': 'v1.2, CD-ROM (the one we match)',
        '8546c1e3b1b24def7e859e8c4729083f3b002014': 'v1.2, shareware'}


def exe_path():
    return os.path.join(os.environ.get('TV_DIR', os.path.join(ROOT, 'gamefiles', 'tv')), 'GAME.EXE')


def load():
    from codemap import Map
    from le import LE
    exe = LE(exe_path())
    return exe, Map(exe)


def table(name):
    """'address name [comment]' lines."""
    out = {}
    path = os.path.join(TV, name)
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            p = line.split('#')[0].split()
            if len(p) >= 2:
                out[int(p[0], 16)] = p[1]
    return out


def string_at(exe, a):
    base, data, initial = exe.objects[1]
    if not base <= a < base + initial:
        return None
    s = bytes(data[a - base:a - base + 200]).split(b'\0')[0]
    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return s.decode()
    return None


def cmd_check():
    h = hashlib.sha1(open(exe_path(), 'rb').read()).hexdigest()
    print(h, SHA1.get(h, 'UNKNOWN: not a version we know'))
    return h not in SHA1


def cmd_funcs():
    exe, m = load()
    names, files = table('symbols.txt'), table('objects.txt')
    ends, borders = m.ends(), [m.base] + m.objects()
    with open(os.path.join(TV, 'functions.txt'), 'w', newline='\n') as f:
        f.write('# Made by tvtool.py funcs. start end size callers name; - = nothing refers to it\n')
        for a in sorted(m.functions):
            if a in borders:
                f.write('\n# %05x %s\n' % (a, files.get(a, '')))
            f.write('%05x %05x %5d %3s %s\n' % (a, ends[a], ends[a] - a, '-' if a in m.uncalled else len(m.calls[a]),
                                              names.get(a, 'sub_%05x' % a)))
        f.write('\n# Not reached as code: tables, constants, or assembly still to look at\n')
        for a, b in m.holes():
            f.write('# %05x %05x %5d\n' % (a, b, b - a))
    print(len(m.functions), 'functions,', len(borders), 'object files')


def listing(exe, m, names, start, end, out):
    labels = {t for a, i in m.ins.items() if start <= a < end and i.mnemonic[0] in 'jl'
              for t in [i.operands[0].imm if i.operands and i.operands[0].type == 2 else 0]}
    cover, a = m.covered(), start
    while a < end:
        if a in m.functions:
            out.append('\n%s:' % names.get(a, 'sub_%05x' % a))
        elif a in labels:
            out.append('L%05x:' % a)
        i = m.ins.get(a)
        if i is None:
            if a in m.tables:
                out.append('%05x  dd L%05x' % (a, exe.fixups[a]))
                a += 4
                continue
            b = a
            while b < end and b not in m.ins and b not in m.tables and b not in m.functions or b == a:
                b += 1
            raw = m.code[a - m.base:b - m.base]
            if cover[a - m.base] == 0:
                out.append('%05x  db %s%s' % (a, raw[:24].hex(' '), ' ... (%d)' % len(raw) if len(raw) > 24 else ''))
            a = b
            continue
        text, notes = '%s %s' % (i.mnemonic, i.op_str), []
        for x in range(a, a + i.size):
            t = exe.fixups.get(x)
            if t is not None:
                s = string_at(exe, t)
                if t in names:
                    text = text.replace('0x%x' % t, names[t])
                elif s:
                    notes.append(repr(s))
        if i.operands and i.operands[0].type == 2 and i.mnemonic[0] in 'cj' and i.mnemonic != 'cmp':
            t = i.operands[0].imm
            text = '%s %s' % (i.mnemonic, names.get(t, ('sub_%05x' if t in m.functions else 'L%05x') % t))
        out.append('%05x  %s%s' % (a, text, '  ; ' + ' '.join(notes) if notes else ''))
        a += i.size


def cmd_list(where=None):
    exe, m = load()
    names, out = table('symbols.txt'), []
    if where:
        f = sorted(m.functions)
        a = f[bisect.bisect_right(f, int(where, 16)) - 1]
        listing(exe, m, names, a, m.ends()[a], out)
        print('\n'.join(out))
        return
    listing(exe, m, names, m.base, m.end, out)
    os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', 'tv.lst'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    print('build/tv.lst')


def cmd_strings():
    exe, m = load()
    names, f, use = table('symbols.txt'), sorted(m.functions), collections.defaultdict(set)
    for a, t in exe.fixups.items():
        if a < m.end and string_at(exe, t):
            use[t].add(f[bisect.bisect_right(f, a) - 1])
    for t in sorted(use):
        print('%05x %-60r %s' % (t, string_at(exe, t), ' '.join(names.get(a, '%05x' % a) for a in sorted(use[t]))))


def cmd_pod(path, target=None):
    d = open(path, 'rb').read()
    n, title = struct.unpack_from('<I80s', d)
    print(n, 'files:', title.split(b'\0')[0].decode('latin1'))
    for i in range(n):
        name, size, at = struct.unpack_from('<32s2I', d, 84 + 40 * i)
        name = name.split(b'\0')[0].decode('latin1')
        if not target:
            print('%9d %s' % (size, name))
            continue
        parts = name.upper().split('\\')
        if not all(re.fullmatch(r"[\w!#$%&'()@^`{}~ -]+(\.[\w!#$%&'()@^`{}~ -]*)?", p) for p in parts):
            raise ValueError('odd file name: %r' % name)
        out = os.path.join(target, *parts)
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, 'wb') as f:
            f.write(d[at:at + size])


if __name__ == '__main__':
    command = globals().get('cmd_' + sys.argv[1]) if len(sys.argv) > 1 else None
    if not command:
        sys.exit(__doc__)
    sys.exit(command(*sys.argv[2:]))
