"""Compiles src/tv with Watcom in DOSBox and compares each function with GAME.EXE.

    python decomp/tools/match.py [file.c ...] [-v]     -v shows the first difference of each function

Watcom C/C++ goes in watcom/ (with its BIN, BINB, H and LIB386), or set WATCOM_DIR. Each function has to have the same
bytes, and each address in it has to be that of the same function or variable, by decomp/tv/symbols.txt.
"""
import glob
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import omf  # noqa: E402
import photex  # noqa: E402
from le import LE  # noqa: E402

FLAGS = os.environ.get('TV_FLAGS', '/4s /oatx /oe=16 /fpi /fp3 /zq')
WATCOM = os.environ.get('WATCOM_DIR', os.path.join(photex.ROOT, 'watcom'))


def flags(path):
    """A file's own options, if its first line has them: /* wcc386 ... */"""
    line = open(path, encoding='latin1').readline()
    return line.split('wcc386', 1)[1].split('*/')[0].strip() if 'wcc386' in line else FLAGS


# The compiler decides something in two functions, drawGroundWithCeiling and turnToTunnelAxes, by what earlier programs left in
# memory (docs/TV.md). So their files are compiled each in a DOS of its own with nothing before them, whatever else is asked for.
# Both matches rest on that: behind some other files the same source gives other code. The lists name files to compile first.
OWN = {'ground.c': [], 'tunnelnav.c': []}


def compile_all(paths, options=None):
    """[(path, object file's modules or None, the compiler's messages)]"""
    paths = list(paths)
    alone = [p for p in paths if os.path.basename(p) in OWN]
    rest = [p for p in paths if p not in alone]
    done = {r[0]: r for r in _compile(rest, options)} if rest else {}
    for p in alone:
        before = [os.path.join(photex.ROOT, 'src', 'tv', b) for b in OWN[os.path.basename(p)]]
        done[p] = _compile(before + [p], options)[-1]
    return [done[p] for p in paths]


def _compile(paths, options):
    work = tempfile.mkdtemp()
    try:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', 'tv', '*.h')):
            shutil.copy(f, work)
        lines = ['@echo off', 'set INCLUDE=d:\\h', 'path d:\\bin;d:\\binb', 'c:']
        for n, p in enumerate(paths):
            shutil.copy(p, os.path.join(work, 'F%d.C' % n))
            lines.append('wcc386 F%d.C %s > F%d.TXT' % (n, options or flags(p), n))
        with open(os.path.join(work, 'RUN.BAT'), 'w', newline='\r\n') as f:
            f.write('\n'.join(lines) + '\n')
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        subprocess.run(['dosbox', '-conf', os.devnull, '-noconsole', '-c', 'mount c "%s"' % work,
                        '-c', 'mount d "%s"' % WATCOM, '-c', 'cycles max', '-c', 'call c:\\run.bat', '-c', 'exit'],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        out = []
        for n, p in enumerate(paths):
            obj, text = (os.path.join(work, 'F%d.%s' % (n, x)) for x in ('OBJ', 'TXT'))
            out.append((p, omf.read(obj)[0] if os.path.exists(obj) else None,
                        open(text, encoding='latin1').read() if os.path.exists(text) else 'it did not run'))
        return out
    finally:
        shutil.rmtree(work)


def functions(module):
    """[(name, segment, start, end)]"""
    out = []
    for s, (_, cls, data) in enumerate(module.segments):
        if cls == 'CODE':
            at = sorted((o, n) for n, (t, o) in module.publics.items() if t == s)
            out += [(n, s, o, e) for (o, n), e in zip(at, [o for o, _ in at[1:]] + [len(data)])]
    return out


def filler(code):
    """Only what the compiler puts between functions: lea eax, [eax] and mov edx, edx, or zeros"""
    from codemap import MD
    code = code.rstrip(b'\0')
    size = 0
    for i in MD.disasm(code, 0):
        a, _, b = i.op_str.partition(', ')
        if not (i.mnemonic == 'nop' or i.mnemonic in ('lea', 'mov') and b.replace('dword ptr ', '').strip('[]') == a):
            return False
        size += i.size
    return len(code) - size < 7     # the zeros of a last lea may be cut off


def in_code(module, target):
    """A place in the code, or a function of this file"""
    return module.segments[(target if isinstance(target, tuple) else module.publics.get(target, (0,)))[0]][1] == 'CODE'


def switch_table(module, segment, start, end):
    """Where the table of addresses begins that ends start..end, but for the filling after it. No table: end"""
    at = {o for s, o, n, relative, target in module.fixups
          if s == segment and start <= o < end and n == 4 and not relative and in_code(module, target)}
    if not at or not filler(bytes(module.segments[segment][2][max(at) + 4:end])):
        return end
    first = max(at)
    while first - 4 in at:
        first -= 4
    return first


TEXT = (0x68, *range(0xb8, 0xc0))         # push and mov to a register: of a string, so compare up to its end


def reads_four(op, last):
    """Is it mov eax,[x], or mov r,[x] or one of a float (not double) with the plain address of x?"""
    return last == 0xa1 or op in (0x8b, 0xd8, 0xd9) and last & 0xc7 == 5


def compare(module, name, segment, start, end, exe, symbols, ends):
    """None if the function is the same, or (offset, what is different)"""
    if name not in symbols:
        return 0, 'not in symbols.txt'
    base, code, _ = exe.code
    at = symbols[name]
    size = ends[at] - at
    ours, theirs = bytearray(module.segments[segment][2][start:end]), bytearray(code[at - base:at - base + end - start])
    wrong = []
    table = switch_table(module, segment, start + size, end)
    if table < end:                     # of the next function, which is compared with it below
        ours, theirs, end = ours[:table - start], theirs[:table - start], table
    for s, o, n, relative, target in module.fixups:
        if s != segment or not start <= o < end:
            continue
        o -= start
        add = int.from_bytes(ours[o:o + 4], 'little', signed=True)
        there = int.from_bytes(theirs[o:o + 4], 'little', signed=True)
        if relative:
            there += at + o + 4
        ours[o:o + n] = theirs[o:o + n] = bytes(n)
        if isinstance(target, tuple):       # a string or a number of its own: compare what is there
            data = module.segments[target[0]][2][target[1] + add:]
            if module.segments[target[0]][1] == 'CODE':
                if target[1] + add < start:     # its switch table: how far before it depends on the function before
                    if not same_table(module, segment, target[1] + add, start, exe, there, at, symbols):
                        wrong.append((o, 'the switch table'))
                elif there - at + start != target[1] + add:
                    wrong.append((o, 'another place in the code'))
                continue
            for b, d, initial in exe.objects[1:]:
                if b <= there < b + initial:
                    k = bytes(data).find(b'\0') + 1 if n == 4 and code[at - base + o - 1] in TEXT else 8
                    if reads_four(code[at - base + o - 2], code[at - base + o - 1]):
                        k = 4               # what follows is another constant, or filler with anything in it
                    if bytes(data[:k]) != bytes(d[there - b:there - b + k]):
                        wrong.append((o, 'another constant, at %x' % there))
                    break
            else:
                wrong.append((o, 'not data: %x' % there))
        elif symbols.get(target) is None:
            wrong.append((o, '%s is %x' % (target, there - add)))
        elif symbols[target] + add != there:
            wrong.append((o, '%s+%x is %x' % (target, add, there)))
    for o, goes in outside(module, segment, start, start + min(len(ours), size)):
        there = at + o + 4 + int.from_bytes(theirs[o:o + 4], 'little', signed=True)
        for name, s, first, last in functions(module):
            if s == segment and first <= goes < last and name in symbols and symbols[name] + goes - first == there:
                ours[o:o + 4] = theirs[o:o + 4] = bytes(4)
    for i in range(min(len(ours), size)):
        if ours[i] != theirs[i]:
            wrong.append((i, 'code'))
            break
    if not wrong and len(ours) < size:
        wrong.append((len(ours), 'ours is shorter'))
    if not wrong and not filler(bytes(ours[size:])):
        wrong.append((size, 'ours is longer'))
    return min(wrong) if wrong else None


def outside(module, segment, start, end):
    """[(offset, where it goes)] of the calls and jumps to other functions of this file that need no fixup: how far
    they go depends on what lies between, so the place they reach is what has to be the same"""
    from codemap import MD
    fixed = {o for s, o, *_ in module.fixups if s == segment}
    out = []
    for i in MD.disasm(bytes(module.segments[segment][2][start:end]), start):
        if i.size >= 5 and (i.mnemonic == 'call' or i.mnemonic[0] == 'j') and i.op_str.startswith('0x'):
            goes = int(i.op_str, 16)
            if not start <= goes < end and i.address + i.size - 4 not in fixed:
                out.append((i.address + i.size - 4 - start, goes))
    return out


def same_table(module, segment, table, start, exe, there, at, symbols):
    """Does every entry lead to the same place in the function, or to the same other function?"""
    code = module.segments[segment][2]
    ours = {o: target[1] - start + at + int.from_bytes(code[o:o + 4], 'little') if isinstance(target, tuple)
            else symbols.get(target) for s, o, n, relative, target in module.fixups if s == segment and table <= o < start}
    if table not in ours:                   # a constant, with what is between it and the function
        gone = exe.code[0]
        between, theirs = bytearray(code[table:start]), bytearray(exe.code[1][there - gone:at - gone])
        for s, o, size, _, _ in module.fixups:  # another function's, compared with it
            if s == segment and table <= o < start:
                between[o - table:o - table + size] = theirs[o - table:o - table + size] = bytes(size)
        return bytes(between) == bytes(theirs)
    n = 0
    while table + 4 * n in ours:
        if exe.fixups.get(there + 4 * n) != ours[table + 4 * n]:
            return False
        n += 1
    return n > 0


def reordered(module, name, segment, start, end, exe, symbols, ends):
    """Are the instructions the same, but not their order? That is the compiler's scheduler at work, not the C.
    Functions with strings or tables of their own are not judged."""
    from codemap import MD
    base, code, _ = exe.code
    at = symbols[name]
    ours = bytearray(module.segments[segment][2][start:end])
    for s, o, n, relative, target in module.fixups:
        if s != segment or not start <= o < end:
            continue
        if isinstance(target, tuple) or symbols.get(target) is None or n != 4:
            return False
        o -= start
        value = int.from_bytes(ours[o:o + 4], 'little') + symbols[target] - (at + o + 4 if relative else 0)
        ours[o:o + 4] = (value & 0xffffffff).to_bytes(4, 'little')

    def text(b):
        lines = [(i.mnemonic, i.op_str) for i in MD.disasm(bytes(b), at)]
        while lines and (lines[-1][0] in ('nop', 'lea', 'mov')):
            lines.pop()
        return sorted(lines)
    return text(ours) == text(code[at - base:ends[at] - base])


class Symbols(dict):
    """Names from symbols.txt, and those that are only an address: sub_1e500, D_7cfe8"""
    def get(self, name, default=None):
        try:
            return self[name]
        except KeyError:
            return default

    def __missing__(self, name):
        if name + '_' in self.keys():       # the library's functions are listed with Watcom's underscore
            return self[name + '_']
        if name.startswith(('sub_', 'D_')):
            return int(name.split('_')[1], 16)
        raise KeyError(name)

    def __contains__(self, name):
        return self.get(name) is not None


def load():
    photex.game = 'tv'
    exe, m = photex.load()
    symbols = Symbols((n, a) for a, n in photex.table('symbols.txt').items())
    return exe, m, symbols


def main():
    args = [a for a in sys.argv[1:] if a != '-v']
    paths = args or sorted(glob.glob(os.path.join(photex.ROOT, 'src', 'tv', '*.c')))
    exe, m, symbols = load()
    ends = m.ends()
    good = total = size = order = 0
    for path, module, text in compile_all(paths):
        print(os.path.basename(path))
        if module is None or 'Error!' in text:
            print(text)
        if module is None:
            total += 1
            continue
        for f in functions(module):
            total += 1
            bad = compare(module, *f, exe, symbols, ends)
            if not bad:
                good += 1
                size += ends[symbols[f[0]]] - symbols[f[0]]
            swapped = bad and f[0] in symbols and reordered(module, *f, exe, symbols, ends)
            order += bool(swapped)
            print('  %-7s %s%s' % ('same' if not bad else 'ORDER' if swapped else 'DIFFERS', f[0], ', at %x: %s' % bad if bad else ''))
            if bad and '-v' in sys.argv and bad[1] == 'code':
                show(module, f, exe, symbols[f[0]], bad[0])
    print('%d of %d functions the same, %d bytes of %d' % (good, total, size, sum(e - a for a, e in ends.items())))
    if order:
        print('%d more have the same instructions in another order' % order)
    return good != total


def show(module, f, exe, at, where, before=4, after=10):
    """Ours and theirs side by side, around the first difference."""
    from codemap import MD
    _, s, start, end = f
    ours = [(i.address, i.mnemonic + ' ' + i.op_str) for i in MD.disasm(bytes(module.segments[s][2][start:end]), 0)]
    base, code, _ = exe.code
    theirs = [(i.address, i.mnemonic + ' ' + i.op_str)
              for i in MD.disasm(bytes(code[at - base:at - base + end - start + 64]), 0)]
    k = max([n for n, (a, _) in enumerate(ours) if a <= where] or [0])
    for n in range(max(0, k - before), k + after):
        a, b = (x[n] if n < len(x) else (0, '') for x in (ours, theirs))
        print('    %4x %-42s %4x %s' % (*a, *b))


if __name__ == '__main__':
    sys.exit(main())
