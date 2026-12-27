"""Checks your files, maps a game's program, writes an annotated listing. GAME is tv, fury3, hellbender or furyedit.

    python decomp/tools/photex.py GAME check           is it a version we know?
    python decomp/tools/photex.py GAME funcs           the functions -> decomp/GAME/functions.txt
    python decomp/tools/photex.py GAME list [address]  annotated disassembly -> build/GAME.lst, or one function
    python decomp/tools/photex.py GAME strings         the strings, with who uses them
    python decomp/tools/photex.py GAME res             menus, dialogs and key tables, with their command numbers
    python decomp/tools/photex.py pod FILE [DIR]       list a .POD, or unpack it

The programs are looked for in gamefiles/GAME, or in TV_DIR, FURY3_DIR, HELLBENDER_DIR and FURYEDIT_DIR.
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
GAMES = {
    'tv': ('GAME.EXE', {'69f51c805d2c80ae1d1fdc4c7a6b08dda879fa38': 'v1.2, CD-ROM (the one we match)',
                        '8546c1e3b1b24def7e859e8c4729083f3b002014': 'v1.2, shareware'}),
    'hellbender': ('HELLBEND.EXE', {'cf4b2e345b7d363e4564434a41593c17e7abdc7d': 'CD-ROM, 4 September 1996 (the one we match)'}),
    'fury3': ('FURY3.EXE', {'64c42dd37cedf97cb9f7434c0386896f8f437a93': 'CD-ROM, 14 August 1995 (the one we match)'}),
    'furyedit': ('FURYEDIT.EXE', {'c1897de62cfb82bf43769f1f1e8e0434f31f858f': 'the level editor of F!Zone, 18 April 1996 (the one we match)'}),
}
game = None


def exe_path():
    return os.path.join(os.environ.get(game.upper() + '_DIR', os.path.join(ROOT, 'gamefiles', game)), GAMES[game][0])


def here(name):
    return os.path.join(ROOT, 'decomp', game, name)


def load():
    from codemap import Map
    from le import LE
    from pe import PE
    exe = (LE if game == 'tv' else PE)(exe_path())
    m = Map(exe)
    # A function that is only reached by running on into it: the call to it was the last thing in the one before, and the
    # compiler left the jump out. Only symbols.txt can say so.
    for a in table('symbols.txt'):
        m._function(a)
    m._run()
    return exe, m


def table(name):
    """'address name [comment]' lines."""
    out = {}
    path = here(name)
    if os.path.exists(path):
        for line in open(path, encoding='utf-8'):
            p = line.split('#')[0].split()
            if len(p) >= 2:
                out[int(p[0], 16)] = p[1]
    return out


def all_names(exe, m):
    """symbols.txt, and the jumps to an import under the import's name."""
    out = {}
    for a in m.functions:
        i = m.ins.get(a)
        if i and i.mnemonic == 'jmp' and exe.fixups.get(a + 2) in getattr(exe, 'imports', {}):
            out[a] = exe.imports[exe.fixups[a + 2]].replace('#', '_')
    out.update(table('symbols.txt'))
    return out


def string_at(exe, a):
    for base, data, initial in exe.objects[1:]:
        if base <= a < base + initial:
            break
    else:
        return None
    s = bytes(data[a - base:a - base + 200]).split(b'\0')[0]
    if len(s) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in s):
        return s.decode()
    return None


def cmd_check():
    h = hashlib.sha1(open(exe_path(), 'rb').read()).hexdigest()
    print(h, GAMES[game][1].get(h, 'UNKNOWN: not a version we know'))
    return h not in GAMES[game][1]


def cmd_funcs():
    exe, m = load()
    names, files = all_names(exe, m), table('objects.txt')
    ends, borders = m.ends(), sorted(files or [m.base] + m.objects(), reverse=True)
    with open(here('functions.txt'), 'w', newline='\n') as f:
        f.write('# Made by photex.py funcs. start end size callers name; - = nothing refers to it\n')
        for a in sorted(m.functions):
            while borders and borders[-1] <= a:
                b = borders.pop()
                f.write('\n# %05x %s\n' % (b, files.get(b, '')))
            f.write('%05x %05x %5d %3s %s\n' % (a, ends[a], ends[a] - a, '-' if a in m.uncalled else len(m.calls[a]),
                                              names.get(a, 'sub_%05x' % a)))
        f.write('\n# Not reached as code: tables, constants, or assembly still to look at\n')
        for a, b in m.holes():
            f.write('# %05x %05x %5d\n' % (a, b, b - a))
    print(len(m.functions), 'functions')


def listing(exe, m, names, start, end, out):
    labels = {t for a, i in m.ins.items() if start <= a < end and i.mnemonic[0] in 'jl'
              for t in [i.operands[0].imm if i.operands and i.operands[0].type == 2 else 0]}
    cover, a, imports = m.covered(), start, getattr(exe, 'imports', {})
    while a < end:
        if a in m.functions:
            out.append('\n%s:' % names.get(a, 'sub_%05x' % a))
        elif a in labels:
            out.append('L%05x:' % a)
        i = m.ins.get(a)
        if i is None:
            if a in m.thunks:
                a += 5
                continue
            if a in m.tables:
                out.append('%05x  dd L%05x' % (a, exe.fixups[a]))
                a += 4
                continue
            b = a
            while b < end and not (b in m.ins or b in m.tables or b in m.functions or b in m.thunks) or b == a:
                b += 1
            raw = m.code[a - m.base:b - m.base]
            if cover[a - m.base] == 0 and raw.strip(b'\xcc'):
                out.append('%05x  db %s%s' % (a, raw[:24].hex(' '), ' ... (%d)' % len(raw) if len(raw) > 24 else ''))
            a = b
            continue
        text, notes = '%s %s' % (i.mnemonic, i.op_str), []
        for x in range(a, a + i.size):
            t = exe.fixups.get(x)
            if t is not None:
                t = m.thunks.get(t, t)
                s = string_at(exe, t)
                if t in imports:
                    text = '%s [%s]' % (i.mnemonic, imports[t]) if len(i.operands) == 1 else text + ' = ' + imports[t]
                elif t in names:
                    text = text.replace('0x%x' % t, names[t])
                elif s:
                    notes.append(repr(s))
        if i.operands and i.operands[0].type == 2 and i.mnemonic[0] in 'cj' and i.mnemonic != 'cmp':
            t = m.thunks.get(i.operands[0].imm, i.operands[0].imm)
            text = '%s %s' % (i.mnemonic, names.get(t, ('sub_%05x' if t in m.functions else 'L%05x') % t))
        out.append('%05x  %s%s' % (a, text, '  ; ' + ' '.join(notes) if notes else ''))
        a += i.size


def cmd_list(where=None):
    exe, m = load()
    names, out = all_names(exe, m), []
    if where:
        f = sorted(m.functions)
        a = f[bisect.bisect_right(f, int(where, 16)) - 1]
        listing(exe, m, names, a, m.ends()[a], out)
        print('\n'.join(out))
        return
    listing(exe, m, names, m.base, m.end, out)
    os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', game + '.lst'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    print('build/%s.lst' % game)


def cmd_strings():
    exe, m = load()
    names, f, use = all_names(exe, m), sorted(m.functions), collections.defaultdict(set)
    for a, t in exe.fixups.items():
        if a < m.end and string_at(exe, t):
            use[t].add(f[bisect.bisect_right(f, a) - 1])
    for t in sorted(use):
        print('%05x %-60r %s' % (t, string_at(exe, t), ' '.join(names.get(a, '%05x' % a) for a in sorted(use[t]))))


def cmd_res():
    from pe import PE
    from res import describe
    print('\n'.join(describe(PE(exe_path()))))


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
    args = sys.argv[1:]
    if args and args[0] in GAMES:
        game = args.pop(0)
    command = globals().get('cmd_' + args[0]) if args else None
    if not command or (game is None) != (args[0] == 'pod'):
        sys.exit(__doc__)
    sys.exit(command(*args[1:]))
