"""Links Fury3 from src/fury3 with the linker of Visual C++ 2.2 and compares the program with FURY3.EXE.

    MASM_DIR=... python decomp/tools/linkwin.py [furyedit|hellbender] [-v] [KEEP]

furyedit does it for F!Zone's editor, which isn't linked incrementally: see link_editor. hellbender does it for Hellbender,
with Visual C++ 4.1 and MFC: see linkhell.py.

-v lists every function and variable that isn't at its place; KEEP is a folder to leave the program in. Needs what
matchwin.py and matchasm.py need. The object files are linked in the order of decomp/fury3/objects.txt. The small font
is a picture and not in the source: it is taken from your own FURY3.EXE, only for the time of the link; and so are the
resources.
"""
import bisect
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
import winsort  # noqa: E402

# comdlg32 before winmm: that is the order in the program's import table
LIBRARIES = 'kernel32 user32 gdi32 winspool comdlg32 advapi32 shell32 winmm'.split()
# The hints of the programs' imports are those of Visual C++ 2.0's libraries for these, though compiler and linker are 2.2's
OLDER = {'fury3': 'kernel32 user32 gdi32', 'furyedit': 'kernel32 user32 gdi32 comdlg32 winmm'}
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
    path = os.path.join(vc_dir, 'BIN', name + '.EXE')
    if os.path.exists(os.path.join(work, name + '.EXE')):
        path = './%s.EXE' % name
    r = subprocess.run(run + [path, *args], cwd=work, env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300)
    return r.stdout.decode('latin1')


def older_libraries(work):
    """Copies into work, where the linker looks first"""
    folder = os.path.join(os.path.realpath(os.environ.get('VC20_DIR', os.path.join(photex.ROOT, 'vc20'))), 'LIB')
    if not os.path.isdir(folder):
        print('without Visual C++ 2.0 (vc20/ or VC20_DIR) .idata cannot be the same')
        return
    for name in OLDER[photex.game].split():
        shutil.copy(os.path.join(folder, name.upper() + '.LIB'), work)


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
    slots, static, starts, i = [], {}, set(), 0
    while i < count:
        s = d[start + 18 * i:][:18]
        n = name(i) if s[:4] == bytes(4) else ''             # a C++ name in full, else without what the compiler adds
        n = '?' + n if '?' + n in at else re.split(r'[@$]', name(i).lstrip('?'))[0]
        if n in at and s[12:14] == bytes(2) and s[8:12] != bytes(4) and s[16] == 2:
            slots.append(i)
        if n in at and int.from_bytes(s[12:14], 'little') in bss:
            static[i] = at[n]
        if int.from_bytes(s[12:14], 'little') in bss:         # also those that have no name in the program
            starts.add(int.from_bytes(s[8:12], 'little'))
        i += 1 + s[17]
    moved = False
    if static:                                                # how long each is now, up to the next
        first = {i: int.from_bytes(d[start + 18 * i + 8:][:4], 'little') for i in static}
        section = header + 40 * (int.from_bytes(d[start + 18 * min(static) + 12:][:2], 'little') - 1)
        after = sorted(starts) + [int.from_bytes(d[section + 16:][:4], 'little')]
        sizes = {i: after[bisect.bisect(after, v)] - v if v < after[-1] else 4 for i, v in first.items()}
    if static and not os.path.exists(path[:-4] + '.c'):       # C++: all variables of the file lie there
        base = min(static.values())
        for i, a in static.items():
            value = (a - base).to_bytes(4, 'little')
            moved |= d[start + 18 * i + 8:][:4] != value
            d[start + 18 * i + 8:start + 18 * i + 12] = value
    elif static:
        source = open(path[:-4] + '.c').read()
        words = {w for m in re.finditer(r'\bstatic ([^;(]*);', source) for w in re.findall(r'\w+', m[1])}
        base = min(at[w] for w in words if w in at and at[w] <= min(static.values()) + 256 and at[w] >= min(static.values()) - 256)
        for i, a in static.items():
            value = (a - base).to_bytes(4, 'little')
            moved |= d[start + 18 * i + 8:][:4] != value
            d[start + 18 * i + 8:start + 18 * i + 12] = value
    if moved:                                                 # the program has gaps between them: the section must be as long
        end = max(int.from_bytes(d[start + 18 * i + 8:][:4], 'little') + size for i, size in sizes.items())
        end = min([end] + [v - base for v in at.values() if v > max(static.values())])      # not into the program's next one
        if end > after[-1]:
            d[section + 16:section + 20] = end.to_bytes(4, 'little')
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


def check_twice(objects, program):
    """Stops if one name of ours stands for two variables of the program

    Two files may both define a variable without a value, and the linker says nothing: it makes one of them, as long as the
    longer. So a name given to two variables by mistake shows only when the program runs. Here it is an error if the lengths
    differ, if functions that are the same as the program's have different addresses there, or if symbols.txt has the name at two
    addresses. Where none is so, because nothing the same uses the variable, that cannot be seen. It is an error, too, if a variable is longer than the room to the next that ours define.
    objects: the paths of the object files that are linked.
    """
    made, seen = collections.defaultdict(list), collections.defaultdict(dict)
    for path in objects:
        o, file = matchwin.Object(open(path, 'rb').read()), os.path.splitext(os.path.basename(path))[0]
        ends = collections.defaultdict(set)
        for _, value, section, _, _ in o.symbols.values():
            if section > 0:
                ends[section].add(value)
        for name, value, section, kind, storage in o.symbols.values():
            if storage != 2 or kind == 0x20 or name.startswith(('??', '__real', '__imp_')):
                continue
            if section == 0 and value:
                made[name].append((file, value, False))
            elif 0 < section < matchwin.OTHER:        # with a value: as long as there is room to the next
                made[name].append((file, min([v for v in ends[section] if v > value] + [len(o.sections[section][0])]) - value, True))
        for name, code, relocs, section in o.functions():
            at = program.at.get(name, program.at.get(name[1:]))
            for symbol, there, _ in at is not None and program.compare(at, code, relocs, o, section) or ():
                seen[symbol].setdefault(there, set()).add(file)
    where = collections.defaultdict(set)
    for a, name in photex.table('symbols.txt').items():
        where[name].add(a)
    wrong, twice, places = [], 0, sorted({program.at.get(n, program.at.get(n[1:], 0)) for n in made})
    for name, some in sorted(made.items()):
        at = program.at.get(name, program.at.get(name[1:]))
        room = min(places[bisect.bisect(places, at):][:1] or [1 << 32]) - at if at else 1 << 32
        wrong += ['%s: %d bytes in %s, but %d bytes after its address is the next' % (name, n, f, room) for f, n, v in some if not v and n > room]
        listed = where[name] | where[name[1:]]
        if len(listed) > 1:
            wrong.append('%s: in symbols.txt at %s' % (name, ', '.join('%x' % a for a in sorted(listed))))
        if len(some) < 2:
            continue
        twice += 1
        plain, valued = {n for _, n, v in some if not v}, [n for _, n, v in some if v]
        if len(plain) > 1 or valued and plain and max(plain) > max(valued):
            wrong.append('%s: %s' % (name, ', '.join('%d bytes%s in %s' % (n, ' at most' if v else '', f) for f, n, v in some)))
        found = seen.get(name) or seen.get(name[1:]) or {}
        if len(found) > 1:
            wrong.append('%s: %s' % (name, ', '.join('%x in %s' % (a, ' '.join(sorted(f))) for a, f in sorted(found.items()))))
    if wrong:
        sys.exit('One name for two variables of the program?\n   ' + '\n   '.join(wrong))
    print('variables that two files define: %d, none of them two in the program as far as can be seen' % twice)


def main():
    args = sys.argv[1:]
    if 'hellbender' in args:
        import linkhell
        args = [a for a in args if a != 'hellbender']
        return linkhell.link('-v' in args, [a for a in args if a[0] != '-'], '--all' in args)
    if 'furyedit' in args:
        args.remove('furyedit')
        return link_editor('-v' in args, [a for a in args if a != '-v'])
    args = [a for a in args if a != 'fury3']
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
        for f, more in matchwin.start_numbers().items():
            text = open(os.path.join(work, f)).read()
            open(os.path.join(work, f), 'w').write(matchwin.filled(text, *more))
        assemble(work)
        files, said = matchwin.compile_all(work)
        objects = [os.path.join(work, n + '.obj') for n in order]
        missing = [os.path.basename(f) for f in objects if not os.path.exists(f)]
        if missing:
            sys.exit('not compiled: %s\n%s' % (' '.join(missing), said))
        check_twice(objects, program)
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
        older_libraries(work)
        if os.name != 'nt':
            winsort.prepare(work, os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22'))), tool)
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


def read_map(path):
    """[(address, symbol)] of a linker's map"""
    out = []
    for line in open(path, encoding='latin1'):
        m = re.match(r' [0-9a-f]{4}:[0-9a-f]{8} +(\S+) +([0-9a-f]{8}) ', line)
        if m:
            out.append((int(m[2], 16), m[1]))
    return out


def link_editor(verbose, keep):
    """Without a table of jumps and without free room, and functions that nothing calls are left out"""
    photex.game = 'furyedit'
    program, work = matchwin.Program(), tempfile.mkdtemp()
    # a file that no function is left of stands there with a # instead of an address
    order = [l.split()[1] for l in open(photex.here('objects.txt')) if re.match(r'([0-9a-f]{6}|#) \w+ +(-|[0-9a-f]{6}) ', l)]
    order = [n for n in order if n != 'library']
    try:
        later, said = set(), ''
        for folder in reversed(matchwin.FOLDERS[photex.game]):
            here = os.path.join(work, folder)
            shutil.copytree(os.path.join(photex.ROOT, 'src', folder), here)
            for f in later & set(os.listdir(here)):
                if not f.endswith('.h'):
                    os.remove(os.path.join(here, f))
            for n in [n for n in os.listdir(here) if n.endswith('.c') and n[:-2] not in order]:
                os.remove(os.path.join(here, n))
            later |= set(os.listdir(here))
            for f, more in matchwin.start_numbers().items():
                if os.path.exists(os.path.join(here, f)):
                    text = open(os.path.join(here, f)).read()
                    open(os.path.join(here, f), 'w').write(matchwin.filled(text, *more))
            if 'font.c' in os.listdir(here):
                start, end = program.at['smallFont'], program.at['plainPalette']
                text, line = open(here + '/font.c').read(), 'extern unsigned char smallFont[][48];'
                assert line in text
                open(here + '/font.c', 'w').write(text.replace(line, 'unsigned char smallFont[%d][48] = { %s };' % (
                    (end - start) // 48, ','.join(map(str, program.exe.read(start, end - start))))))
            if glob.glob(here + '/*.asm'):
                assemble(here)
            said += matchwin.compile_all(here)[1]
            for f in glob.glob(here + '/*.*'):
                shutil.copy(f, work)
        missing = [n for n in order if not os.path.exists(os.path.join(work, n + '.obj'))]
        if missing:
            sys.exit('not compiled: %s\n%s' % (' '.join(missing), said))
        check_twice([os.path.join(work, n + '.obj') for n in order], program)
        turned = [n for n in order if in_order(os.path.join(work, n + '.obj'), program.at)]
        with open(work + '/EDITOR.RES', 'wb') as f:
            f.write(res.as_file(program.exe))
        with open(work + '/LINK.RSP', 'w') as f:
            f.write('\n'.join([n + '.obj' for n in order] + ['EDITOR.RES', '/nologo', '/subsystem:windows', '/incremental:no',
                                                             '/map:OURS.MAP', '/out:OURS.EXE'] + [n + '.lib' for n in LIBRARIES]) + '\n')
        older_libraries(work)
        if os.name != 'nt':
            winsort.prepare(work, os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22'))), tool)
        said = tool(work, 'LINK', '@LINK.RSP')
        # what Fury3's functions call that the editor lacks: only for functions that the linker leaves out itself
        lacking = sorted(set(re.findall(r'unresolved external symbol "_(\w+)"', said)))
        if lacking:
            os.mkdir(work + '/lacking')
            with open(work + '/lacking/lacking.c', 'w') as f:
                f.write(''.join('int %s() { return 0; }\n' % n for n in lacking))
            matchwin.compile_all(work + '/lacking')
            shutil.copy(work + '/lacking/lacking.obj', work)
            with open(work + '/LINK.RSP', 'a') as f:
                f.write('lacking.obj\n')
            said = tool(work, 'LINK', '@LINK.RSP')
        if not os.path.exists(work + '/OURS.EXE'):
            sys.exit(said)
        ours = pe.PE(work + '/OURS.EXE')
        print('section        ours              FURYEDIT.EXE')
        a, b = ({s[0]: s[1:3] for s in sections(x)} for x in (work + '/OURS.EXE', photex.exe_path()))
        for n in b:
            print('%-8s %s   %6x at %6x%s' % (n, '%6x at %6x' % a[n] if n in a else 'not linked      ', *b[n],
                                              '   the same' if a.get(n) == b[n] else ''))
        print('variables put in the program\'s order: %d files (%s)' % (len(turned), ' '.join(turned)))
        at = {re.sub(r'(@\d+|\$S\d+)$', '', n[1:]): a for a, n in read_map(work + '/OURS.MAP')}
        used = [n for n in lacking if n in at]
        print('lacking in the source: %s; in the program: %s' % (' '.join(lacking) or 'nothing', ' '.join(used) or 'none'))
        for title in ('.text', '.bss', '.data'):
            lo, hi = b_range(photex.exe_path(), title)
            v = sorted((program.at[n], a, n) for n, a in at.items() if lo <= program.at.get(n, 0) < hi)
            print('%s: %d of %d names are at their place' % (title, sum(x == y for x, y, _ in v), len(v)))
            shift = 0
            for x, y, n in v:
                if y - x != shift and verbose:
                    print('   %-24s %x here, %x there: %+d' % (n, y, x, y - x - shift))
                shift = y - x
        check_imports(ours, program.exe)
        check_bytes(ours, program.exe)
        if keep:
            shutil.copy(work + '/OURS.EXE', keep[0])
            shutil.copy(work + '/OURS.MAP', keep[0] + '.map')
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
    print('imports: %d, %d in %s; %s; %d are at the same place in the list' % (
        len(a), len(b), os.path.basename(photex.exe_path()).upper(), 'the same functions' if sorted(a) == sorted(b) else 'not the same: ' + ' '.join(
            sorted((collections.Counter(a) - collections.Counter(b)) + (collections.Counter(b) - collections.Counter(a)))), order))


def check_bytes(ours, theirs):
    """What is in the sections without code; addresses in .data that point to code are left out"""
    print('contents:')
    for n in ('.rdata', '.data', '.idata', '.rsrc'):
        (at, a, _), (_, b, _) = ours.sections[n], theirs.sections[n]
        places = {p - at + i for e in (ours, theirs) for p, t in e.fixups.items() if t < at for i in range(4)} if n == '.data' else ()
        different = [i for i, (x, y) in enumerate(zip(a, b)) if x != y and i not in places]
        stamps = [i for i in different if n == '.rsrc' and in_directory(theirs, i)]
        print('  %-7s %6d bytes, %d different%s' % (n, len(b), len(different) - len(stamps),
                                                    '; not counted: %d in the directories\' times' % len(stamps) if stamps else ''))
    print('  %d bytes of these are the resources, taken from your %s and not made from the source' % (
        len(theirs.sections['.rsrc'][1]), os.path.basename(photex.exe_path()).upper()))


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
