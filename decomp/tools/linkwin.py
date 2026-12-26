"""Links Fury3 from src/fury3 with the linker of Visual C++ 2.2 and compares the program with FURY3.EXE.

    MASM_DIR=... python decomp/tools/linkwin.py [-v] [KEEP]

-v lists every function and variable that isn't at its place; KEEP is a folder to leave the program in. Needs what
matchwin.py and matchasm.py need. The object files are linked in the order of decomp/fury3/objects.txt. The small font
is a picture and not in the source: it is taken from your own FURY3.EXE, only for the time of the link; and so are the
resources.
"""
import collections
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchasm  # noqa: E402
import matchwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402
import res  # noqa: E402

# comdlg32 before winmm: that is the order in the program's import table
LIBRARIES = 'kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 winmm'.split()
FONT = 'extern unsigned char smallFont[][72];'


def tool(work, name, *args):
    vc_dir = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22')))
    if os.name == 'nt':
        env, run, vc = dict(os.environ), [], vc_dir
        env['PATH'] = vc_dir + '\\BIN;' + env['PATH']
    else:
        vc = 'Z:' + vc_dir.replace('/', '\\')
        env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX') if k in os.environ}
        env.update(WINEDEBUG='-all', WINEPATH=vc + '\\BIN')
        run = ['wine']
    env.update(INCLUDE=vc + '\\INCLUDE', LIB=vc + '\\LIB')
    r = subprocess.run(run + [os.path.join(vc_dir, 'BIN', name + '.EXE'), *args], cwd=work, env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300)
    return r.stdout.decode('latin1')


def assemble(work):
    """The files in assembler as COFF: with OMF files the linker leaves no free room (/INCREMENTAL is ignored)"""
    paths, read = sorted(glob.glob(work + '/*.asm')), matchasm.omf.read
    names = iter(paths)

    def keep(path):
        shutil.copy(path, next(names)[:-4] + '.obj')
        return read(path)
    matchasm.omf.read = keep
    try:
        for path, module, text in matchasm.assemble(paths):
            if module is None:
                sys.exit('%s: %s' % (os.path.basename(path), text))
    finally:
        matchasm.omf.read = read
    for p in paths:
        tool(work, 'EDITBIN', '/nologo', os.path.basename(p)[:-4] + '.obj')
        # in the original their code begins at a multiple of 16, EDITBIN leaves it at 4
        d = bytearray(open(p[:-4] + '.obj', 'rb').read())
        for i in range(int.from_bytes(d[2:4], 'little')):
            h = 20 + int.from_bytes(d[16:18], 'little') + 40 * i
            if d[h + 36] & 0x20:
                d[h + 38] = d[h + 38] & 0x0f | 0x50
        open(p[:-4] + '.obj', 'wb').write(d)


def in_order(path, at):
    """Puts the variables without a value of an object file in the program's order; False if they were in it already

    The linker gives them their places from the last to the first, and the compiler writes them by a hash of their names.
    """
    d = bytearray(open(path, 'rb').read())
    sections, start, count = (int.from_bytes(d[a:b], 'little') for a, b in ((2, 4), (8, 12), (12, 16)))
    text = start + 18 * count

    def name(i):
        s = bytes(d[start + 18 * i:][:8])
        if s[:4] == bytes(4):
            a = text + int.from_bytes(s[4:], 'little')
            s = bytes(d[a:d.index(0, a)])
        return s.rstrip(b'\0').decode()[1:]
    header = 20 + int.from_bytes(d[16:18], 'little')
    bss = [i + 1 for i in range(sections) if d[header + 40 * i:][:5] == b'.bss\0']
    slots, static, i = [], {}, 0
    while i < count:
        s = d[start + 18 * i:][:18]
        n = re.split(r'[@$]', name(i).lstrip('?'))[0]
        if n in at and s[12:14] == bytes(2) and s[8:12] != bytes(4) and s[16] == 2:
            slots.append(i)
        if n in at and int.from_bytes(s[12:14], 'little') in bss:
            static[i] = at[n]
        i += 1 + s[17]
    moved = False
    if static:
        source = open(path[:-4] + '.c').read()
        words = {w for m in re.finditer(r'\bstatic ([^;(]*);', source) for w in re.findall(r'\w+', m[1])}
        base = min(at[w] for w in words if w in at and at[w] <= min(static.values()) + 256 and at[w] >= min(static.values()) - 256)
        for i, a in static.items():
            value = (a - base).to_bytes(4, 'little')
            moved |= d[start + 18 * i + 8:][:4] != value
            d[start + 18 * i + 8:start + 18 * i + 12] = value
    places = slots
    wanted = sorted(places, key=lambda i: -at[name(i)])
    if wanted == places and not moved:
        return False
    old = {i: bytes(d[start + 18 * i:][:18]) for i in places}
    to = dict(zip(wanted, places))
    for i in places:
        d[start + 18 * to[i]:start + 18 * to[i] + 18] = old[i]
    for i in range(sections):
        h = d[header + 40 * i:][:40]
        for r in range(int.from_bytes(h[32:34], 'little')):
            a = int.from_bytes(h[24:28], 'little') + 10 * r + 4
            j = int.from_bytes(d[a:a + 4], 'little')
            d[a:a + 4] = to.get(j, j).to_bytes(4, 'little')
    open(path, 'wb').write(d)
    return True


def place(name):
    """Where the linker's table has a symbol: the jumps are in the order of (place % 1024) here. From LINK.EXE's behaviour"""
    h = 0
    for c in name.encode('latin1'):
        h = c + h * 4 & 0xffffffff
        g = h & 0xc000
        h ^= g >> 11 ^ g
        h ^= (h >> 3) + (h << 5) & 0xffffffff
    return h % 0x100007


# The table grows with the number of symbols: 3 to a place. The original's had about 1040 places, ours would have 886
MORE_SYMBOLS = 520


def link_names(program, stdcall):
    """{symbol of a function: the same with an ending that brings its jump to where it is in the original}

    The table of jumps is sorted by a hash of the functions' names. Where the original's are not known, ours don't give
    its order. WinMain has its real name.
    """
    names = {a: n for n, a in program.at.items()}
    order = [names[t] for t in thunks(program.exe).values()]
    symbols = ['_' + n + stdcall.get(n, '') for n in order]
    fixed = order.index('WinMain')
    middle, count, out = place(symbols[fixed]) % 1024, len(order), {}
    letters = 'abcdefghijklmnopqrstuvwxyz'
    endings = ['$' + x + y + z for x in letters for y in letters for z in letters]
    for i, s in enumerate(symbols):
        if i == fixed:
            continue
        want = i * middle // fixed if i < fixed else middle + 1 + (i - fixed - 1) * (1023 - middle) // (count - fixed)
        out[s] = next(s + e for e in endings if place(s + e) % 2048 == want)
    return out


def rename(path, names):
    d = bytearray(open(path, 'rb').read())
    start, count = (int.from_bytes(d[a:a + 4], 'little') for a in (8, 12))
    text, i = start + 18 * count, 0
    while i < count:
        a = start + 18 * i
        s = bytes(d[a:a + 8])
        if s[:4] == bytes(4):
            at = text + int.from_bytes(s[4:], 'little')
            s = bytes(d[at:d.index(0, at)])
        new = names.get(s.rstrip(b'\0').decode('latin1'))
        if new and d[a + 16] == 2:
            d[a:a + 8] = bytes(4) + (len(d) - text).to_bytes(4, 'little')
            d += new.encode() + b'\0'
        i += 1 + d[a + 17]
    d[text:text + 4] = (len(d) - text).to_bytes(4, 'little')
    open(path, 'wb').write(d)


def more_symbols(path):
    """An object file with nothing in it but symbols"""
    with open(path, 'wb') as f:
        f.write(struct.pack('<2H3I2H', 0x14c, 0, 0, 20, MORE_SYMBOLS, 0, 0))
        for i in range(MORE_SYMBOLS):
            f.write(struct.pack('<8sIhHBB', b'_more%03d' % i, 0, -1, 0, 2, 0))
        f.write((4).to_bytes(4, 'little'))


def thunks(p):
    """{place in the jump table: function}"""
    base, code = p.code[0], bytes(p.code[1])
    out, i = {}, code.index(b'\xe9')
    while code[i] == 0xe9:
        out[base + i] = base + i + 5 + int.from_bytes(code[i + 1:i + 5], 'little', signed=True)
        i += 5
    return out


def addresses(exe, objects):
    """{name: address} of the program that was linked from these object files, and [(file, function, address)]"""
    base, code = exe.code[0], bytes(exe.code[1])
    jumps, at, functions, cursor, clash = thunks(exe), {}, [], 0, []
    cursor = max(jumps) + 5 - base
    for path in objects:
        o = matchwin.Object(open(path, 'rb').read())
        for name, c, relocs, section in o.functions():
            m = matchwin.pattern(c, {r[0] for r in relocs}).search(code, cursor)
            if len(c) < 5:
                # too short to be found by its code alone: with the filling behind it, and at a multiple of 16
                m = re.compile(re.escape(c) + b'(?=\xcc{4})').search(code, cursor)
                while m and m.start() % 16:
                    m = re.compile(re.escape(c) + b'(?=\xcc{4})').search(code, m.end())
            if not m:
                clash.append(name)
                continue
            a, cursor = m.start() + base, m.end()
            functions.append((os.path.basename(path)[:-4], name, a))
            at[name] = a
            for place, symbol, sec, value, add, relative in relocs:
                if sec < 0 or symbol.startswith(('$', '??_', '__real')) or not symbol.startswith('_'):
                    continue
                v = int.from_bytes(code[a - base + place:a - base + place + 4], 'little', signed=True)
                t = (v + a + place + 4 if relative else v - add) & 0xffffffff
                at.setdefault(symbol[1:], jumps.get(t, t))
    return at, functions, clash


def main():
    args = sys.argv[1:]
    verbose, args = '-v' in args, [a for a in args if a != '-v']
    photex.game = 'fury3'
    program, work = matchwin.Program(), tempfile.mkdtemp()
    theirs = program.exe
    order = [l.split()[1] for l in open(os.path.join(photex.ROOT, 'decomp', 'fury3', 'objects.txt')) if l[0] != '#']
    order = [n for n in order if n != 'library']
    try:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', 'fury3', '*.*')):
            shutil.copy(f, work)
        font, (start, end) = open(work + '/font.c').read(), (program.at['smallFont'], program.at['plainPalette'])
        assert FONT in font
        values = ','.join(map(str, bytes(theirs.read(start, end - start))))
        open(work + '/font.c', 'w').write(font.replace(FONT, 'unsigned char smallFont[%d][72] = { %s };' % ((end - start) // 72, values)))
        for f, n in matchwin.start_numbers().items():
            text = open(os.path.join(work, f)).read()
            open(os.path.join(work, f), 'w').write(matchwin.declarations(n) + text)
        assemble(work)
        files, said = matchwin.compile_all(work)
        objects = [os.path.join(work, n + '.obj') for n in order]
        missing = [os.path.basename(f) for f in objects if not os.path.exists(f)]
        if missing:
            sys.exit('not compiled: %s\n%s' % (' '.join(missing), said))
        turned = [n for n, f in zip(order, objects) if in_order(f, program.at)]
        # the linker gets copies with other names
        os.mkdir(work + '/plain')
        plain = [shutil.copy(f, work + '/plain') for f in objects]
        source = ''.join(open(f).read() for f in glob.glob(work + '/*.c'))
        stdcall = {m[1]: '@%d' % (4 * len(m[2].split(','))) for m in re.finditer(
            r'(?m)^\w[\w \*]*\b(?:CALLBACK|WINAPI)\b[ \*]*(\w+)\(([^)]+)\)', source)}
        names = link_names(program, stdcall)
        for f in objects:
            rename(f, names)
        more_symbols(work + '/MORE.OBJ')
        with open(work + '/FURY3.RES', 'wb') as f:
            f.write(res.as_file(theirs))
        with open(work + '/LINK.RSP', 'w') as f:
            f.write('\n'.join([n + '.obj' for n in order] + ['MORE.OBJ', 'FURY3.RES'] + ['/nologo', '/subsystem:windows', '/incremental:yes',
                                                              '/out:OURS.EXE'] + [n + '.lib' for n in LIBRARIES]) + '\n')
        said = tool(work, 'LINK', '@LINK.RSP')
        if not os.path.exists(work + '/OURS.EXE'):
            sys.exit(said)
        ours = pe.PE(work + '/OURS.EXE')
        print('section        ours              FURY3.EXE')
        a, b = ({s[0]: s[1:3] for s in sections(x)} for x in (work + '/OURS.EXE', photex.exe_path()))
        for n in b:
            print('%-8s %s   %6x at %6x%s' % (n, '%6x at %6x' % a[n] if n in a else 'not linked      ', *b[n],
                                              '   the same' if a.get(n) == b[n] else ''))
        print('variables put in the program\'s order, because our names don\'t give it: %d files (%s)' % (
            len(turned), ' '.join(turned)))
        at, functions, clash = addresses(ours, plain)
        if clash:
            print('not found in our program:', ' '.join(clash))
        count, first = collections.Counter(), {}
        for f, name, a in functions:
            first.setdefault(f, (name, a, program.at.get(name)))
            count[f, a == program.at.get(name)] += 1
        print('\nfile        first function         ours   FURY3   functions at their place')
        for n in order:
            if n in first:
                name, a, b = first[n]
                print('%-10s  %-20s %6x  %6s   %d of %d' % (n, name, a, '%x' % b if b else '-', count[n, True],
                                                             count[n, True] + count[n, False]))
        named = {f[1] for f in functions}
        for title, inside in (('.bss', '.bss'), ('.data', '.data')):
            lo, hi = b_range(photex.exe_path(), inside)
            v = [(n, a) for n, a in at.items() if n not in named and lo <= program.at.get(n, 0) < hi]
            print('%s: %d of the %d variables that the code names are at their place' % (
                title, sum(program.at[n] == a for n, a in v), len(v)))
            if verbose:
                for n, a in sorted(v, key=lambda x: program.at[x[0]]):
                    if program.at[n] != a:
                        print('   %-24s %x here, %x there' % (n, a, program.at[n]))
        check_jumps(ours, theirs, {a: n for f, n, a in functions}, {a: n for n, a in program.at.items()})
        check_imports(ours, theirs)
        check_bytes(ours, theirs)
        if args:
            shutil.copy(work + '/OURS.EXE', args[0])
    finally:
        shutil.rmtree(work)


def check_jumps(ours, theirs, our_names, their_names):
    """The table of jumps at the start of the code: as many, and each to the same function?"""
    a, b = (list(thunks(p).values()) for p in (ours, theirs))
    library = sum(x not in our_names for x in a)
    same = sum(our_names.get(x, x) == their_names.get(y, y) if x in our_names else x == y for x, y in zip(a, b))
    print('jump table (ordered by endings to the names): %d jumps, %d in FURY3.EXE; %d go to the same function (%d of ours go into the library)' % (
        len(a), len(b), same, library))


def check_imports(ours, theirs):
    a, b = (list(p.imports.values()) for p in (ours, theirs))
    order = sum(x == y for x, y in zip(a, b))
    print('imports: %d, %d in FURY3.EXE; %s; %d are at the same place in the list' % (
        len(a), len(b), 'the same functions' if sorted(a) == sorted(b) else 'not the same: ' + ' '.join(
            sorted((collections.Counter(a) - collections.Counter(b)) + (collections.Counter(b) - collections.Counter(a)))), order))


def check_bytes(ours, theirs):
    """What is in the sections without code; addresses in .data that point to code are left out"""
    print('contents:')
    for n in ('.rdata', '.data', '.rsrc'):
        (at, a, _), (_, b, _) = ours.sections[n], theirs.sections[n]
        places = {p - at + i for e in (ours, theirs) for p, t in e.fixups.items() if t < at for i in range(4)} if n == '.data' else ()
        different = [i for i, (x, y) in enumerate(zip(a, b)) if x != y and i not in places]
        stamps = [i for i in different if n == '.rsrc' and in_directory(theirs, i)]
        print('  %-7s %6d bytes, %d different%s' % (n, len(b), len(different) - len(stamps),
                                                    '; not counted: %d in the directories\' times' % len(stamps) if stamps else ''))
    print('  %d bytes of these are the resources, taken from your FURY3.EXE and not made from the source' % len(
        theirs.sections['.rsrc'][1]))


def in_directory(exe, place):
    """Is this byte of the resources in the time of a directory?"""
    d = exe.sections['.rsrc'][1]
    if not hasattr(exe, 'directories'):
        exe.directories, todo = set(), [0]
        while todo:
            at = todo.pop()
            exe.directories |= set(range(at + 4, at + 8))
            for i in range(sum(int.from_bytes(d[at + k:at + k + 2], 'little') for k in (12, 14))):
                to = int.from_bytes(d[at + 20 + 8 * i:at + 24 + 8 * i], 'little')
                if to >> 31:
                    todo.append(to & 0x7fffffff)
    return place in exe.directories


def sections(path):
    d = open(path, 'rb').read()
    pe = int.from_bytes(d[60:64], 'little')
    n, size = int.from_bytes(d[pe + 6:pe + 8], 'little'), int.from_bytes(d[pe + 20:pe + 22], 'little')
    for i in range(n):
        h = d[pe + 24 + size + 40 * i:][:40]
        yield h[:8].rstrip(b'\0').decode(), int.from_bytes(h[8:12], 'little'), int.from_bytes(h[12:16], 'little')


def b_range(path, name):
    for n, size, a in sections(path):
        if n == name:
            return 0x400000 + a, 0x400000 + a + size
    return 0, 0


if __name__ == '__main__':
    main()
