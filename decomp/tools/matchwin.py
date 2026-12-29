"""Compiles the source with Visual C++ and compares each function with FURY3.EXE, the editor or HELLBEND.EXE.

    python decomp/tools/matchwin.py [fury3|furyedit|hellbender] [-v] [--names] [--numbers] [FILE.c...]

-v lists the functions; --names puts the new names into symbols.txt. --numbers compiles everything 32 times, with 0 to
31 declarations more before each file, and counts the functions that are the same at least once: between equal ways the
compiler decides by the running numbers of the symbols (docs/FURY3.md), and those the original's headers decided.

A file is taken from src/fury3 if there is one of that name, otherwise from src/tv; so are the headers. For Hellbender
src/hellbender comes before both. Visual C++ 2.2 goes in vc22/ (MSVC20 from its CD, with BIN and INCLUDE), 4.1 for Hellbender in vc41/
(VC41/MSDEV from its CD), or set VC_DIR. Outside Windows it needs Wine.

A function is compared where symbols.txt has its name; without an address there it is looked for in the whole program.
"The same" means its code and also every address in it: calls and variables must be what symbols.txt has under that name,
texts and numbers must have the same bytes, and jumps in tables must go to the same places. A name without an address in
symbols.txt gets it from the functions that are the same; all of them must agree.
The pieces that clean up after an exception stand behind their function in one section, so they are compared with it; so are the
tables that say which piece belongs to which state (.xdata). The last line counts all pieces of code in functions.txt: how many
lie in a function that is the same, how many in one that has a source.
A file is "completely right" if every function of it that the program has is the same with all addresses; with -v the
others are listed with what they lack.
A file that decomp/GAME/orders.txt names is compiled with the lists of its headers in an order of its own (orders below); linkwin.py and
betweennumbers.py and all others that compile do the same. There is no such file yet.
The list goes to decomp/GAME/compiled.txt, for pair.py: Terminal Velocity's address, the program's, the name. Files that
need DOS do not compile here.
"""
import bisect
import collections
import glob
import os
import random
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photex  # noqa: E402

OPTIONS = {'fury3': '/O2', 'furyedit': '/O2', 'hellbender': '/Ox /Ow /Ob2 /G5 /MT'}
# Hellbender's files that the options of the others do not fit: in these no function stands inside another one
FILE_OPTIONS = {'direct3d.cpp': ['/Ob1'], 'netplay.cpp': ['/Ob1'], 'dplaydll.cpp': ['/Ob1'], 'dplayobj.cpp': ['/Ob1']}
# For the files in C++: with exceptions, and MFC linked in
OTHER = 0x7fff          # as a section's number: another function of the file, in the same section
CPLUSPLUS = ['/GX', '/DWIN32', '/D_WINDOWS', '/D_MBCS', '/DNDEBUG']
# What the linker of Visual C++ 4.1 puts between two functions: nop, mov, lea and add that change nothing
FILLER = re.compile(rb'(?:[\x90\xcc]|\x8b\xff|\x8d\x49\x00|\x8d\x64\x24\x00|\x8d\xa4\x24\0{4}|\x8d\x9b\0{4}|\x05\0{4})*')
# Where the source is; a file in a later folder is taken before one in an earlier folder
# Fury3 and its editor have a file of their own for everything; Hellbender's source still leans on both games
FOLDERS = {'fury3': ('fury3',), 'furyedit': ('fury3', 'furyedit'), 'hellbender': ('tv', 'fury3', 'hellbender')}
# Fury3 has no network game, Hellbender has the one of Terminal Velocity
NOT_TAKEN = {'hellbender': ('fury3/net.c', 'fury3/window.c', 'fury3/menu.c', 'fury3/video.c', 'fury3/voxini.c', 'fury3/initlev.c', 'fury3/initpow.c',
                            'fury3/globals.c', 'fury3/tunnelnav.c', 'tv/tunnelnav.c', 'tv/menu.c', 'tv/vesa.c', 'tv/tvi.c', 'tv/voxini.c',
                            'tv/initlev.c', 'tv/initpow.c', 'tv/lines.c', 'tv/globals.c', 'tv/commit.c', 'tv/dosmem.c')}


def start_numbers():
    """{file: (declarations to put before it, variables of a function to put before its first, declarations to put
    after its headers)} from decomp/GAME/numbers.txt, made by startnumbers.py: 7, 7+4 or 7+4+30"""
    path = photex.here('numbers.txt')
    lines = open(path).read().splitlines() if os.path.exists(path) else []
    numbers = (line.split()[:2] for line in lines if line and line[0] != '#')
    return {n if n.endswith('.cpp') else n + '.c': tuple(map(int, (k + '+0+0').split('+')[:3])) for n, k in numbers}


def filled(text, names, inner=0, between=0):
    """A file's text with fillers. names: declarations at its start that nothing uses, each counts one symbol
    (docs/FURY3.md). inner: so many variables in a function that nothing calls, before the first; it leaves no code.
    between: declarations like the first, but after the file's last #include, so between the headers' symbols and its own"""
    if inner:
        first = re.search(r'(?m)^(?!extern|typedef|struct|else)\w[\w *]*?\b\w+\([^;{]*\)\n\{', text)
        at = first.start() if first else len(text)
        text = '%sstatic void more(void)\n{\n    int %s;\n}\n%s' % (
            text[:at], ', '.join('inner%d' % i for i in range(inner)), text[at:])
    if between:
        at = max([m.end() for m in re.finditer(r'(?m)^#include.*\n', text)] or [0])
        text = '%sextern int %s;\n%s' % (text[:at], ', '.join('between%d' % i for i in range(between)), text[at:])
    # what stands before the precompiled header would not count
    head = '#include "stdafx.h"\n'
    at = text.index(head) + len(head) if head in text else 0
    return text[:at] + ('extern int %s;\n' % ', '.join('more%d' % i for i in range(names)) if names else '') + text[at:]


LIST = re.compile(r'(?ms)^extern ((?:unsigned |volatile )*\w+) ([^;()]*,[^;()]*);\n')
# Lists with a value in them stay as they are: their order is the order of the data
OWN = re.compile(r'(?m)^((?:static |unsigned )*(?:int|char|short|float|double|[A-Z][A-Z0-9]+)) ([^;()"\'=]*,[^;()"\'=]*);\n')


def orders():
    """{file: number for the dice} from decomp/GAME/orders.txt: `sound 4711`, `ui.cpp 12`. A file that is there gets the variables
    of each `extern` list in its headers, and of its own lists, in another order by chance: ordered. nearer.py --orders tries them"""
    path = photex.here('orders.txt')
    lines = open(path).read().splitlines() if os.path.exists(path) else []
    pairs = (line.split()[:2] for line in lines if line and line[0] != '#')
    return {n if n.endswith('.cpp') else n + '.c': int(k) for n, k in pairs}


def commas(s):
    """The parts of a list, taken apart at the commas outside all brackets"""
    out, depth = [''], 0
    for c in s:
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            out.append('')
        else:
            out[-1] += c
    return [x.strip() for x in out]


def ordered(text, headers, dice, before):
    """(the file's text, {name: text of a header}) with the variables of the lists in an order by chance. headers: {name: text},
    those of its folder. Only the ones that have a list, or include one that has, are given back; their names begin with before"""
    some = {h for h, x in headers.items() if LIST.search(x)}
    while True:
        more = {h for h, x in headers.items() if h not in some and any('"%s"' % s in x for s in some)}
        if not more:
            break
        some |= more

    def mixed(x, lists, form):
        def one(m):
            names = commas(m[2])
            dice.shuffle(names)
            return form % (m[1], ', '.join(names))
        return lists.sub(one, x)

    def renamed(x):
        return re.sub(r'#include "(\w+\.h)"', lambda m: '#include "%s%s"' % (before, m[1]) if m[1] in some else m[0], x)

    out = {before + h: renamed(mixed(headers[h], LIST, 'extern %s %s;\n')) for h in sorted(some)}
    return renamed(mixed(text, OWN, '%s %s;\n')), out


def put_in_order(work, like=None):
    """Gives the folder's files that orders.txt names, or all if it names the one they are variants of, their own headers"""
    numbers = orders()
    if not numbers:
        return
    headers, here = {}, sorted(os.listdir(work))
    for h in here:
        if h.endswith('.h') and not h.startswith('order_'):
            with open(os.path.join(work, h), encoding='latin1') as f:
                headers[h] = f.read()
    for f in here:
        number = numbers.get(f, numbers.get(like))
        if number is None or not f.endswith(('.c', '.cpp')) or f == 'stdafx.cpp':
            continue
        with open(os.path.join(work, f), encoding='latin1') as x:
            text = x.read()
        if '#include "stdafx.h"' in text:
            sys.exit('orders.txt: %s has a precompiled header, that can have no order of its own' % f)
        if '"order_' in text:                           # done already
            continue
        text, own = ordered(text, headers, random.Random(number), 'order_%s_' % os.path.splitext(f)[0])
        for name, x in [(f, text), *own.items()]:
            with open(os.path.join(work, name), 'w', encoding='latin1') as out:
                out.write(x)


def compile_all(work, like=None, orders_too=True):
    """Compiles the folder's files. like: the name of the one that all are variants of, for its options.
    orders_too: with the orders of orders.txt"""
    if orders_too:
        put_in_order(work, like)
    flags = os.environ.get('VC_FLAGS', OPTIONS[photex.game]).split() + ['/W0']
    vc_dir = os.path.realpath(os.environ.get('VC_DIR', os.path.join(
        photex.ROOT, 'vc41' if photex.game == 'hellbender' else 'vc22')))
    files = [os.path.basename(f) for f in sorted(glob.glob(work + '/*.c'))]
    plus = [os.path.basename(f) for f in sorted(glob.glob(work + '/*.cpp'))]
    if os.name == 'nt':
        env, run, vc = dict(os.environ), [], vc_dir
        env['PATH'] = vc_dir + '\\BIN;' + env['PATH']
    else:                       # a short environment: Wine can fail on a long one
        vc = 'Z:' + vc_dir.replace('/', '\\')
        env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX') if k in os.environ}
        env.update(WINEDEBUG='-all', WINEPATH=vc + '\\BIN')
        run = ['wine']
    env.update(INCLUDE=vc + '\\INCLUDE;' + vc + '\\MFC\\INCLUDE')
    said = ''
    own = FILE_OPTIONS if photex.game == 'hellbender' else {}
    if like in own:
        own = dict.fromkeys(files + plus, own[like])
    groups = collections.defaultdict(list)
    for f in files:
        groups[tuple(own.get(f, ()))].append(f)
    head = 'stdafx.cpp' in plus
    if head:
        groups[(*CPLUSPLUS, '/Ycstdafx.h')] = ['stdafx.cpp']
    for f in plus:
        if f != 'stdafx.cpp':
            uses = head and '#include "stdafx.h"' in open(os.path.join(work, f)).read()
            groups[(*CPLUSPLUS, *own.get(f, ()), *(('/Yustdafx.h',) if uses else ()))].append(f)
    for more, some in groups.items():
        if some:
            said += subprocess.run(run + [os.path.join(vc_dir, 'BIN', 'CL.EXE'), '/nologo', '/c'] + flags + list(more) + some, cwd=work, env=env,
                                   stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300).stdout.decode('latin1')
    return files + plus, said


class Part(int):
    """A section's number, and where in it the function starts"""
    def __new__(cls, section, start):
        self = int.__new__(cls, section)
        self.start = start
        return self


class Object:
    """A COFF object file"""
    def __init__(self, d):
        self.d, count = d, struct.unpack_from('<H', d, 2)[0]
        table, n = struct.unpack_from('<II', d, 8)
        text, i, self.symbols, self.sections, self.tables = table + 18 * n, 0, {}, {}, set()
        for s in range(count):
            size, at, relocs = struct.unpack_from('<III', d, 20 + 40 * s + 16)
            k, = struct.unpack_from('<H', d, 20 + 40 * s + 32)
            if d[20 + 40 * s:20 + 40 * s + 6] == b'.xdata':
                self.tables.add(s + 1)
            self.sections[s + 1] = d[at:at + size] if at else bytes(size), \
                [struct.unpack_from('<IIH', d, relocs + 10 * j) for j in range(k)]
        while i < n:
            r = d[table + 18 * i:table + 18 * i + 18]
            name = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else \
                d[text + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
            value, section, kind, storage, more = struct.unpack('<IhHBB', r[8:])
            # WinMain is _WinMain@16 for the linker, a static variable name$S123
            self.symbols[i] = re.sub(r'^(_\w+)(@\d+|\$S\d+)$', r'\1', name.decode('latin1')), value, section, kind, storage
            i += 1 + more

    def functions(self):
        """(name, code, [(place, symbol name, section, value, what the code adds, relative?)])

        Without /Gy all functions of a file are in one section; then a call from one to the other has its distance
        already. It is given as a place to fill in here too. A value in the function's own section is from its start.
        """
        inside = collections.defaultdict(list)
        for name, value, section, kind, storage in self.symbols.values():
            if section > 0 and kind == 0x20:
                inside[section].append((value, name))
        for section, starts in sorted(inside.items()):
            code, relocs = self.sections[section]
            starts.sort()
            own = {v: n for v, n in starts}
            for (start, name), (end, _) in zip(starts, starts[1:] + [(len(code), '')]):
                part, some = code[start:end], []
                if len(starts) > 1:
                    # what the compiler fills up with to the next multiple of 16
                    part = next((part[:k] for k in range(max(0, len(part) - 15), len(part)) if FILLER.fullmatch(part, k)), part)
                for at, k, kind in relocs:
                    if start <= at < end:
                        symbol, value, sec = self.symbols[k][:3]
                        v, = struct.unpack_from('<i', code, at)
                        other = sec == section and value + (0 if kind == 0x14 else v) in own and value + v != start
                        if other:
                            symbol, value, sec, v = own[value + (0 if kind == 0x14 else v)], 0, OTHER, 0
                        some.append((at - start, symbol, sec, value - start if sec == section else value, v, kind == 0x14))
                if len(starts) > 1:
                    known = {x[0] for x in some}
                    for m in re.finditer(rb'[\xe8\xe9]', part):
                        at = m.start() + 1
                        if at + 4 <= len(part) and at not in known:
                            to = start + at + 4 + struct.unpack_from('<i', part, at)[0]
                            if to in own and to != start:
                                some.append((at, own[to], OTHER, 0, 0, True))
                yield name[1:] if name[0] == '_' else name, part, sorted(some), Part(section, start)


def pattern(code, fixed):
    out, i = b'', 0
    while i < len(code):
        out, i = (out + b'.{4}', i + 4) if i in fixed else (out + re.escape(code[i:i + 1]), i + 1)
    return re.compile(out, re.S)


class Program:
    def __init__(self):
        self.exe, self.map = photex.load()
        self.base, self.code = self.exe.code[0], bytes(self.exe.code[1])
        self.starts = sorted(self.map.functions) + [self.base + len(self.code)]
        self.at = {}
        for a, n in photex.table('symbols.txt').items():
            self.at[n] = a
        self.c = min(a for n, a in self.at.items() if n.startswith('_'))

    def bytes(self, a, n):
        try:
            return self.exe.read(a, n)
        except ValueError:
            return None

    def library(self, a):
        """The C library stands last."""
        return self.c <= a < self.base + len(self.code)

    def ends(self, a, n):
        """Is there only what fills the room from n bytes after a on to the next function?"""
        b = self.starts[bisect.bisect(self.starts, a + n - 1)]     # an exception filter begins inside
        if self.map.thunks:
            return not self.code[a + n - self.base:b - self.base].strip(b'\x90\xcc')
        end = self.base + FILLER.match(self.code, a + n - self.base).end()
        return end >= b or end % 16 == 0

    def compare_table(self, at, start, code_at, o, section, code_section):
        """The table for the exceptions at this address, ours begins at start: what in it is not as ours, as in compare

        A file has all its tables in one section. This one goes to the next symbol, and on with those that it points to.
        """
        data, relocs = o.sections[section]
        borders = sorted({v for _, v, s, _, _ in o.symbols.values() if s == section} | {len(data)})
        out, todo, seen = [], [(at, start)], set()
        while todo:
            there, start = todo.pop()
            if start in seen:
                continue
            seen.add(start)
            end = borders[bisect.bisect(borders, start)]
            have, some = data[start:end], [(p - start, k) for p, k, _ in relocs if start <= p < end]
            here = self.bytes(there, len(have))
            if here is None or not pattern(have, {p for p, _ in some}).match(here):
                out.append(('table for the exceptions', there, True))
                continue
            for place, k in some:
                name, value, sec = o.symbols[k][:3]
                v, = struct.unpack_from('<i', here, place)
                add, = struct.unpack_from('<i', have, place)
                if sec == section:
                    todo.append((v, value + add))
                elif sec == code_section:
                    out += [] if v == code_at + value + add else [('piece for the exceptions', v, True)]
                elif sec <= 0:
                    known = self.at.get(name, self.at.get(name[1:]))
                    out.append((name, v - add, known is not None and known != v - add))
        return out

    def compare(self, a, code, relocs, o, section):
        """None if the code differs, else [(symbol, its address here, wrong?)]"""
        if not pattern(code, {r[0] for r in relocs}).match(self.code, a - self.base):
            return None
        out = []
        for at, name, sec, value, add, relative in relocs:
            if sec < 0 or name == '__except_list':         # a number: fs:[0], where the exception handlers hang
                continue
            v, = struct.unpack_from('<i', self.code, a - self.base + at)
            t = (v + a + at + 4 if relative else v - add) & 0xffffffff
            t = self.map.thunks.get(t, t)
            if sec in o.tables:
                out += self.compare_table(v, value + add, a - getattr(section, 'start', 0), o, sec, section)
            elif sec == section and relative:               # a function that calls itself
                out += [] if t == a + value + add else [(name, t, True)]
            elif sec == section:                            # a place in the function itself
                out += [] if v == a + value + add else [(name, v, True)]
            elif 0 < sec < OTHER and (name[0] not in '_?' or name.startswith(('__real', '??_C@'))):  # a text or a number of the file
                have, inner = o.sections[sec]
                want = have[value + add:]
                if name.startswith('__real') or sec and name.startswith(('$SG', '??_C@')):
                    n = len(want) if name.startswith('__real') else want.find(b'\0') + 1
                    out += [] if self.bytes(v, n) == want[:n] else [(repr(want[:n]), v, True)]
                else:
                    out.append((name + '?', t, False))
            else:
                if name[0] == '_' and name not in self.at and (name[1:] in self.at or not (name.startswith('__') or self.library(t))):
                    name = name[1:]                         # the C library's names are there as the linker sees them
                there = self.exe.imports.get(t) if name.startswith('__imp__') else None
                if there and '#' not in there:
                    out.append((name, t, name[7:].split('@')[0] != there))
                    continue
                known = self.at.get(name)
                out.append((name, t, known is not None and known != t and self.at.get('_' + name) != t))
        return out


def numbers(args):
    """The functions that are the same with all addresses for at least one start of the symbols' numbers"""
    good, total = {}, 0
    for k in range(32):
        r = subprocess.run([sys.executable, __file__] + args + ['-v'], env=dict(os.environ, MORE_SYMBOLS=str(k)),
                           stdout=subprocess.PIPE).stdout.decode()
        for name, n in re.findall(r'(?m)^  [0-9a-f]+ \S+ (\S+), (\d+) bytes$', r):
            good.setdefault(name, (int(n), []))[1].append(k)
        total = max([total] + [int(n) for n in re.findall(r'of their (\d+) functions', r)])
    if '-v' in sys.argv:
        for name, (n, at) in sorted(good.items()):
            print('  %s: %s' % (name, 'always' if len(at) == 32 else ' '.join(map(str, at))))
    print('of %d functions %d are the same with all addresses at one or more of 32 symbol numbers (%d bytes), %d at all 32' % (
        total, len(good), sum(n for n, _ in good.values()), sum(len(at) == 32 for _, at in good.values())))


def main():
    args = [a for a in sys.argv[1:] if a not in ('-v', '--names', '--numbers')]
    if '--numbers' in sys.argv:
        return numbers(args)
    more = int(os.environ.get('MORE_SYMBOLS', 0))
    photex.game = args.pop(0) if args and args[0] in OPTIONS else 'fury3'
    p, work, only = Program(), tempfile.mkdtemp(), args
    before = start_numbers()
    spans, sources, lacking = [], [], []
    good, found, bad, total, size, where = {}, {}, {}, 0, 0, collections.defaultdict(lambda: collections.defaultdict(list))
    twins, once, whole = set(), set(), collections.defaultdict(set)
    try:
        # Every folder has its own headers. A file that a later folder has too is taken from there
        files, said, objects, later = [], '', [], set()
        for folder in reversed(FOLDERS[photex.game]):
            here = os.path.join(work, folder)
            os.mkdir(here)
            taken = set()
            for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.*')):
                b = os.path.basename(f)
                if not b.endswith(('.c', '.h', '.cpp')) or b in later or folder + '/' + b in NOT_TAKEN.get(photex.game, ()):
                    continue
                if b.endswith('.h') or not only or b in only:
                    shutil.copy(f, here)
                    names, inner, between = before.get(b, (0, 0, 0))
                    if b.endswith(('.c', '.cpp')) and more + names + inner + between:
                        with open(f) as text, open(os.path.join(here, b), 'w') as out:
                            out.write(filled(text.read(), more + names, inner, between))
                if b.endswith(('.c', '.cpp')):
                    taken.add(b)
            later |= taken
            if glob.glob(here + '/*.c') or glob.glob(here + '/*.cpp'):
                f, t = compile_all(here)
                files, said = files + f, said + t
            objects += sorted(glob.glob(here + '/*.obj'))
        for f in objects:
            o, file = Object(open(f, 'rb').read()), os.path.basename(f)[:-4]
            for name, c, relocs, section in o.functions():
                c = c.rstrip(b'\x90\xcc')
                if name[0] == '?' and name in once:     # a function of a class's header: the linker keeps one
                    continue
                once.add(name)
                whole[file].add(name)
                total += 1
                a, there = p.at.get(name), None
                if a is not None and p.base <= a < p.base + len(p.code):
                    sources.append((a, a + len(c)))
                    if p.ends(a, len(c)):
                        there = p.compare(a, c, relocs, o, section)
                if there is None and len(c) - 4 * len(relocs) >= 20:    # shorter: not to be told from another
                    at = [m.start() + p.base for m in pattern(c, {r[0] for r in relocs}).finditer(p.code)]
                    if len(at) == 1:
                        there = p.compare(at[0], c, relocs, o, section)
                        if a is not None:
                            bad[name] = file, at[0], ['has the name at %x, the code at %x' % (a, at[0])]
                            continue
                        if at[0] in found:          # two of ours give the same code: which one is it?
                            twins.add(at[0])
                            lacking.append('%s %s' % (file, name))
                            continue
                        a = at[0]
                        other = [n for n, v in p.at.items() if v == a]
                        if other:
                            bad[name] = file, a, ['has the name ' + other[0]]
                            continue
                if there is None:
                    if a is None or not p.base <= a < p.base + len(p.code):
                        lacking.append('%s %s' % (file, name))
                    continue
                found[a] = name
                spans.append((a, a + len(c)))
                size += len(c)
                wrong = ['%s is %x here%s' % (n, t, ', not %x' % p.at[n] if n in p.at else ' (%r)' % photex.string_at(p.exe, t))
                         for n, t, w in there if w]
                if wrong:
                    bad[name] = file, a, wrong
                else:
                    good[name] = file, a, len(c)
                for n, t, w in there:
                    if not w and n not in p.at and not n.endswith('?'):
                        where[n][t].append(name)
    finally:
        shutil.rmtree(work)
    for n, t in where.items():
        for f in {f for k in t.values() if len(t) > 1 for f in k} & set(good):
            file, a, _ = good.pop(f)
            bad[f] = file, a, ['see %s below' % n]
    if '-v' in sys.argv:
        for name, (file, a, n) in sorted(good.items(), key=lambda x: x[1][1]):
            print('  %x %s %s, %d bytes' % (a, file, name, n))
    for name, (file, a, wrong) in sorted(bad.items(), key=lambda x: x[1][1]):
        print('! %x %s %s: %s' % (a, file, name, '; '.join(sorted(set(wrong)))))
    new = {}
    for n, t in sorted(where.items()):
        if len(t) > 1:
            print('! %s: %s' % (n, '; '.join('%x in %s' % (a, ', '.join(sorted(set(f)))) for a, f in sorted(t.items()))))
        else:
            a, f = next(iter(t.items()))
            taken = [k for k, v in p.at.items() if v == a and k != '_' + n]
            if not taken and not re.match('(D|sub)_[0-9a-f]+$', n):
                new[a] = n
            print('%s %x %s # %s%s' % ('!' if taken else '+', a, n, 'has the name %s; ' % taken[0] if taken else '',
                                       ', '.join(sorted(set(f))[:4])))
    if '--names' in sys.argv and new:
        with open(photex.here('symbols.txt'), 'a', newline='\n') as out:
            out.write('\n# The same place in functions that come out of the same source, by matchwin.py --names\n')
            out.writelines('%x %s\n' % x for x in sorted(new.items()))
    if not only and 'MORE_SYMBOLS' not in os.environ:
        tv, names, game = {}, {}, photex.game
        photex.game = 'tv'
        for a, n in photex.table('symbols.txt').items():
            names[n.rstrip('_')] = a
        for a, n in found.items():
            t = int(n[4:], 16) if re.fullmatch('sub_[0-9a-f]+', n) else names.get(n.rstrip('_'))
            if t and a not in twins:
                tv[t] = a, n
        photex.game = game
        with open(photex.here('compiled.txt'), 'w', newline='\n') as out:
            out.write('# Made by matchwin.py. The same code from the same source: in tv, here, its name\n')
            out.writelines('%x %x %s\n' % (t, a, n) for t, (a, n) in sorted(tv.items()))
    if only or '-v' in sys.argv:
        for line in said.splitlines():
            if 'rror' in line:
                print(line)
    print('%d of %d files compile; of their %d functions %d have the same code as in %s (%d bytes), %d with all addresses' % (
        len(objects), len(files), total, len(found), p.exe.name, size, len(good)))
    print('%d of %d functions that the program has; %d more in the source are not in it%s' % (
        len(found), total - len(lacking), len(lacking), ', or not known there: ' + '; '.join(sorted(lacking)) if '-v' in sys.argv and lacking else ''))
    gone = set(lacking)
    left = {f: sorted(n for n in names if n not in good and '%s %s' % (f, n) not in gone) for f, names in whole.items()
            if any('%s %s' % (f, n) not in gone for n in names)}
    print('%d of %d files completely right%s' % (sum(not n for n in left.values()), len(left), (
        ': ' + ' '.join(sorted(f for f, n in left.items() if not n)) + ''.join(
            '\n  %s lacks %s' % (f, ', '.join(n)) for f, n in sorted(left.items()) if n)) if '-v' in sys.argv else ''))
    if photex.game == 'hellbender' and not only:
        covered(p, spans, sources)


def covered(p, spans, sources):
    """How much of the game's code, up to the first piece of the libraries, has a source and how much is the same"""
    with open(photex.here('library.txt')) as f:
        end = min(int(line.split()[0], 16) for line in f if line[0] != '#')
    with open(os.path.join(photex.ROOT, 'decomp', 'hellbender', 'objects.txt')) as f:
        files = [line.split() for line in f if line.strip() and line[0] != '#']
    asm = [(int(x[0], 16), int(y[0], 16)) for x, y in zip(files, files[1:]) if x[1] in ('video', 'joystick', 'texmap')]
    count, size = collections.Counter(), collections.Counter()
    spans, sources = sorted(spans), sorted(sources)
    for a, b in zip(p.starts, p.starts[1:]):
        if a >= end:
            break
        for kind, some in (('asm', asm), ('same', spans), ('source', sources)):
            k = bisect.bisect(some, (a, 1 << 40)) - 1
            # ours can be a little shorter than the program's; a piece that begins where no function begins belongs to the one before
            if k >= 0 and (a < some[k][1] or kind == 'source' and a % 16 and a < some[k][1] + 64):
                break
        else:
            kind = 'none'
        count[kind] += 1
        size[kind] += b - a
    print("of the game's %d pieces of code (%d bytes) %d (%d) are in functions that are the same, %d (%d) in the assembler file, "
          '%d (%d) in functions that have a source, %d (%d) have none' % (
              sum(count.values()), sum(size.values()), count['same'], size['same'], count['asm'], size['asm'],
              count['source'], size['source'], count['none'], size['none']))


if __name__ == '__main__':
    main()
