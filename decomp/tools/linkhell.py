"""Links Hellbender with the linker of Visual C++ 4.1 and compares the program with HELLBEND.EXE. Called by linkwin.py.

    MASM_DIR=... python decomp/tools/linkwin.py hellbender [-v] [--all] [KEEP]

The object files go in the order of decomp/hellbender/objects.txt. A file whose source is there takes part itself. For the
others a stand-in does: an object file without code that only has their size, their names at the places that symbols.txt
gives them, and what they call. So it needs no source, and proves nothing about that file. The program does not run then.
--all takes every file that compiles, whole or not. MFC and the C library are linked from your Visual C++.

What the layout tells: a variable that lies in another file's part does not belong to the file that defines it; one with
an address below the commons has a value in the source, be it 0; a gap or a shift inside a file is a wrong size, a wrong
order or something missing.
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
import linkwin  # noqa: E402
import matchwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402
import res  # noqa: E402

# In the order of the program's import table. The first and the third are not in Visual C++: made from the names
MADE = {'ddraw': 'DDRAW.dll', 'smackw32': 'smackw32.dll'}
LIBRARIES = 'ddraw winmm smackw32 kernel32 user32 gdi32 comdlg32 winspool advapi32 shell32 comctl32 uuid'.split()
WHOLE = 0.95        # so much of a file's code must have a source


def tool(work, name, *args):
    vc_dir = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc41')))
    if os.name == 'nt':
        env, run, vc = dict(os.environ), [], vc_dir
        env['PATH'] = vc_dir + '\\BIN;' + env['PATH']
    else:
        vc = 'Z:' + vc_dir.replace('/', '\\')
        env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX') if k in os.environ}
        env.update(WINEDEBUG='-all', WINEPATH=vc + '\\BIN')
        run = ['wine']
    env.update(LIB=vc + '\\LIB;' + vc + '\\MFC\\LIB')
    r = subprocess.run(run + [os.path.join(vc_dir, 'BIN', name + '.EXE'), *args], cwd=work, env=env,
                       stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300)
    return r.stdout.decode('latin1')


def symbols(path):
    """[(name, value, section, storage, type)] of an object file, with the names as the linker has them"""
    d = open(path, 'rb').read()
    start, count = struct.unpack_from('<II', d, 8)
    text, i, out = start + 18 * count, 0, []
    while i < count:
        r = d[start + 18 * i:start + 18 * i + 18]
        name = r[:8].rstrip(b'\0') if r[:4] != bytes(4) else d[text + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
        value, section, kind, storage, more = struct.unpack('<IhHBB', r[8:])
        out.append((name.decode('latin1'), value, section, storage, kind))
        i += 1 + more
    return out


def section_names(path):
    d = open(path, 'rb').read()
    n, at = struct.unpack_from('<H', d, 2)[0], 20 + struct.unpack_from('<H', d, 16)[0]
    return [d[at + 40 * i:at + 40 * i + 8].rstrip(b'\0').decode() for i in range(n)]


def plain(name):
    """The name as symbols.txt has it"""
    name = re.sub(r'^(_\w+)(@\d+|\$S\d+)$', r'\1', name)
    return name[1:] if name[0] == '_' else name


def stand_in(path, sizes, names, calls):
    """An object file: sizes = {section: bytes}, names = {section: [(symbol, place)]}, calls = symbols that its code refers to"""
    kinds = {'.text': 0x60500020, '.data': 0xC0400040, '.bss': 0xC0400080}
    order = [s for s in kinds if sizes.get(s)]
    table, strings, places = b'', b'', {}

    def add(name, value, section):
        nonlocal table, strings
        n = name.encode('latin1')
        if len(n) > 8:
            at = 4 + len(strings)
            strings += n + b'\0'
            n = struct.pack('<II', 0, at)
        places[name] = len(table) // 18
        table += struct.pack('<8sIhHBB', n, value, section, 0x20 if section == 1 and '.text' in order else 0, 2, 0)
    for k, s in enumerate(order):
        for name, at in names.get(s, ()):
            add(name, at, k + 1)
    calls = [c for c in calls][:sizes.get('.text', 0) // 4]
    for c in calls:
        if c not in places:
            add(c, 0, 0)
    head, body = b'', b''
    at = 20 + 40 * len(order)
    for s in order:
        inside = b'' if s == '.bss' else bytes(sizes[s])
        relocs = b''.join(struct.pack('<IIH', 4 * i, places[c], 6) for i, c in enumerate(calls)) if s == '.text' else b''
        head += struct.pack('<8s6I2HI', s.encode(), 0, 0, sizes[s], at if inside else 0, at + len(inside) if relocs else 0, 0,
                            len(relocs) // 10, 0, kinds[s])
        body += inside + relocs
        at += len(inside) + len(relocs)
    with open(path, 'wb') as f:
        f.write(struct.pack('<2H3I2H', 0x14c, len(order), 0, at, len(table) // 18, 0, 0) + head + body + table +
                struct.pack('<I', 4 + len(strings)) + strings)


def library_symbols():
    """{name without its ending: symbol} of the import libraries"""
    out = {}
    vc_dir = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc41')))
    for n in LIBRARIES:
        if n in MADE:
            continue
        path = next(f for f in glob.glob(os.path.join(vc_dir, 'LIB', '*')) if os.path.basename(f).lower() == n + '.lib')
        d = open(path, 'rb').read()
        size, count = int(d[56:66]), struct.unpack_from('>I', d, 68)[0]
        for s in d[72 + 4 * count:68 + size].split(b'\0'):
            s = s.decode('latin1')
            if s.startswith('__imp__'):
                out.setdefault(re.sub(r'@\d+$', '', s[7:]), s)
    return out


def compile_files(work, program):
    """{name: path of its object file}"""
    later, out = set(), {}
    for folder in reversed(matchwin.FOLDERS['hellbender']):
        here = os.path.join(work, folder)
        os.mkdir(here)
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.*')):
            b = os.path.basename(f)
            if b.endswith('.h') or b.endswith(('.c', '.cpp')) and b not in later and folder + '/' + b not in matchwin.NOT_TAKEN['hellbender']:
                shutil.copy(f, here)
            elif b == 'texmap.asm' and folder == 'hellbender':
                shutil.copy(f, here)
        for f, n in matchwin.start_numbers().items():
            if n and os.path.exists(os.path.join(here, f)):
                text = open(os.path.join(here, f)).read()
                open(os.path.join(here, f), 'w').write(matchwin.with_declarations(text, n))
        later |= {os.path.basename(f) for f in glob.glob(here + '/*.c*')}
        if glob.glob(here + '/*.asm'):
            linkwin.assemble(here)
        matchwin.compile_all(here)
        for f in glob.glob(here + '/*.obj'):
            out.setdefault(os.path.basename(f)[:-4], f)
    return out


def link(verbose, keep, everything):
    photex.game = 'hellbender'
    program, work = matchwin.Program(), tempfile.mkdtemp()
    exe, at = program.exe, program.at
    lines = [x.split() for x in open(photex.here('objects.txt')) if x.strip() and x[0] != '#']
    order = [re.sub(r'\W', '', x[1]) for x in lines]
    text = [int(x[0], 16) for x in lines]
    library = [(int(x[0], 16), x[-1]) for x in (y.split() for y in open(photex.here('library.txt'))) if x[0] != '#']
    text.append(min(a for a, _ in library))
    data_start = {n: int(x[2], 16) for n, x in zip(order, lines) if x[2] != '-'}
    try:
        objects = compile_files(work, program)
        if 'DirectPlay' in order and 'dplaydll' in objects:
            order[order.index('DirectPlay')] = 'dplaydll'
        # which files take part themselves
        real, part = [], {}
        for i, n in enumerate(order):
            if n not in objects:
                continue
            have = {plain(s[0]) for s in symbols(objects[n]) if s[4] == 0x20 and s[2] > 0}
            starts = [a for a in program.starts if text[i] <= a < text[i + 1]] + [text[i + 1]]
            spans = sorted(at[x] for x in have if x in at and text[i] <= at[x] < text[i + 1])
            size = 0
            for a, b in zip(starts, starts[1:]):
                k = bisect.bisect(spans, a) - 1
                size += b - a if a in spans or k >= 0 and (a % 16 or not named(program, a)) else 0
            part[n] = size / max(1, text[i + 1] - text[i])
            if everything or part[n] >= WHOLE or n == 'texmap' or os.path.exists(objects[n][:-4] + '.cpp'):
                real.append(n)
        # where the real ones' variables are in the program
        spots = {n: collections.defaultdict(list) for n in real}
        defined, strays = {}, []
        for n in real:
            sections = section_names(objects[n])
            for s, value, section, storage, kind in symbols(objects[n]):
                if section > 0 and storage == 2 or section == 0 and value:
                    defined[s] = n
                inside = '.bss' if section == 0 and value else sections[section - 1] if section > 0 else ''
                if plain(s) in at and inside in ('.data', '.bss') and s[0] != '.':
                    spots[n][inside].append((at[plain(s)], s))
        values_end = min([a for n in real for a, s in spots[n]['.bss']] + [exe.sections['.data'][0] + exe.sections['.data'][2]])
        bss = [(min(spots[n]['.bss'])[0], max(spots[n]['.bss'])[0], n) for n in real if spots[n]['.bss']]
        # the names that nobody defines
        wanted = collections.Counter()
        for n in real:
            wanted.update({s[0] for s in symbols(objects[n]) if s[2] == 0 and not s[1] and s[3] == 2} - set(defined))
        lib_names = dict((n, a) for a, n in library)
        imported = library_symbols()
        stands = [n for n in order if n not in real]
        names = {n: collections.defaultdict(list) for n in stands}
        ranges = {n: (text[i], text[i + 1]) for i, n in enumerate(order)}
        starts = sorted((a, n) for n, a in data_start.items())
        lost = []
        for s in sorted(wanted):
            a = at.get(plain(s))
            m = re.match('_(?:sub|D)_([0-9a-f]+)$', s)
            if a is None and m:
                a = int(m[1], 16)
            if s in lib_names or s.startswith('__imp_') or a is None or a >= text[-1] and a < exe.sections['.text'][0] + exe.sections['.text'][1].__len__():
                continue
            i = bisect.bisect(text, a) - 1
            if a < text[-1]:
                owner, inside, start = order[i], '.text', text[i]
            elif a < exe.sections['.data'][0]:
                continue
            elif a < values_end:
                k = bisect.bisect(starts, (a, '~')) - 1
                owner, inside, start = starts[k][1], '.data', starts[k][0]
            else:
                owner, inside, start = None, '.bss', 0
            if owner in stands:
                names[owner][inside].append((s, a - start))
            else:
                lost.append((s, a, owner))
        # everything without a value that is no real file's goes to the first stand-in after the real file before it
        placed = collections.defaultdict(list)
        for s, a, owner in lost:
            if owner:
                strays.append((s, a, owner))
            before = [n for lo, hi, n in bss if hi < a]
            k = max([order.index(n) for n in before], default=-1)
            free = [n for n in order[k + 1:] if n in stands]
            placed[free[0] if free else stands[-1]].append((s, a))
        ends = {}
        for n, some in placed.items():
            lo = min(a for _, a in some)
            names[n]['.bss'] = [(s, a - lo) for s, a in some]
            nexts = [b for b, _, _ in bss if b > lo]
            ends[n] = lo, min(nexts) if nexts else max(a for _, a in some) + 4
        exact = {plain(s): s for s in defined}
        exact.update({plain(s): s for s in lib_names})
        by_address = {}
        for n, a in at.items():
            if n in exact:
                by_address[a] = exact[n]
        for a, s in library:
            by_address.setdefault(a, s)
        for a, s in exe.imports.items():
            if s in imported:
                by_address[a] = imported[s]
        for n in stands:
            lo, hi = ranges[n]
            sizes = {'.text': hi - lo}
            k = [i for i, x in enumerate(starts) if x[1] == n]
            if k:
                sizes['.data'] = (starts[k[0] + 1][0] if k[0] + 1 < len(starts) else starts[k[0]][0] + 4) - starts[k[0]][0]
            if n in ends:
                sizes['.bss'] = ends[n][1] - ends[n][0]
            calls, code = [], bytes(program.code)
            for p in range(lo, hi):
                t = exe.fixups.get(p)
                if t is None and code[p - program.base] == 0xe8 and p - 0 < hi:
                    t = p + 5 + struct.unpack_from('<i', code, p + 1 - program.base)[0]
                s = by_address.get(t)
                if s and s not in calls and not any(s == x for q in names[n].values() for x, _ in q):
                    calls.append(s)
            stand_in(os.path.join(work, n + '.obj'), sizes, names[n], calls)
        for n in real:
            shutil.copy(objects[n], work)
            if os.path.exists(objects[n][:-4] + '.c'):
                shutil.copy(objects[n][:-4] + '.c', work)
                linkwin.in_order(os.path.join(work, n + '.obj'), at)
        for n, dll in MADE.items():
            made_library(work, n, dll, wanted)
        # the linker leaves out what nothing calls: here a stand-in or a function without a source can be what calls it
        kept = ['/include:' + s for n in real for s, value, section, storage, kind in symbols(objects[n])
                if section > 0 and storage == 2 and kind == 0x20 and plain(s) in at]
        with open(work + '/HELL.RES', 'wb') as f:
            f.write(res.as_file(exe))
        with open(work + '/LINK.RSP', 'w') as f:
            f.write('\n'.join([n + '.obj' for n in order] + ['HELL.RES', '/nologo', '/subsystem:windows', '/incremental:no', '/force', *os.environ.get('LINK_FLAGS', '').split(),
                                                             '/map:OURS.MAP', '/out:OURS.EXE'] + kept + [n + '.lib' for n in LIBRARIES]) + '\n')
        said = tool(work, 'LINK', '@LINK.RSP')
        if not os.path.exists(work + '/OURS.EXE'):
            sys.exit(said)
        report(work, program, order, real, part, text, strays, said, verbose)
        if keep:
            shutil.copy(work + '/OURS.EXE', keep[0])
            shutil.copy(work + '/OURS.MAP', keep[0] + '.map')
    finally:
        shutil.rmtree(work)


def named(program, a):
    if not hasattr(program, 'names'):
        program.names = set(program.at.values())
    return a in program.names


def made_library(work, name, dll, wanted):
    """An import library with the names that our files ask for and that no library of Visual C++ has"""
    some = []
    for s in wanted:
        m = re.match(r'__imp__(\w+)(@\d+)?$', s)
        if m and (name == 'smackw32') == m[1].startswith('Smack') and (name == 'smackw32' or m[1].startswith('DirectDraw')):
            some.append(m[1] + (m[2] or ''))
    with open(work + '/%s.def' % name, 'w') as f:
        f.write('LIBRARY %s\nEXPORTS\n' % dll + ''.join('  %s @%d\n' % (s, i + 1) for i, s in enumerate(sorted(some))))
    tool(work, 'LIB', '/nologo', '/machine:ix86', '/def:%s.def' % name, '/out:%s.lib' % name)


def report(work, program, order, real, part, text, strays, said, verbose):
    exe = program.exe
    print('of %d files %d take part themselves, %d as stand-ins: %s' % (
        len(order), len(real), len(order) - len(real), ' '.join('%s (%d%%)' % (n, 100 * part[n]) if n in part else n for n in order if n not in real)))
    a, b = ({s[0]: s[1:3] for s in linkwin.sections(x)} for x in (work + '/OURS.EXE', photex.exe_path()))
    print('section        ours              HELLBEND.EXE')
    for n in b:
        print('%-8s %s   %6x at %6x%s' % (n, '%6x at %6x' % a[n] if n in a else 'not linked      ', *b[n],
                                          '   the same' if a.get(n) == b[n] else ''))
    lacking = sorted(set(re.findall(r'unresolved external symbol ("[^"]*" \(\S+\)|\S+)', said)))
    print('names that nothing has: %d%s' % (len(lacking), ': ' + ' '.join(re.sub(r'^"[^"]*" \((\S+)\)$', r'\1', x) for x in lacking) if lacking else ''))
    twice = sorted(set(re.findall(r'(?:LNK2005: |LNK4006: )("[^"]*" \(\S+\)|\S+) already defined in (\S+)', said)))
    print('names that two files have: %d%s' % (len(twice), ': ' + ' '.join('%s (%s)' % (re.sub(r'^"[^"]*" \((\S+)\)$', r'\1', x), y) for x, y in twice) if twice else ''))
    print('in a real file\'s part, but not defined there: %d' % len(strays))
    for s, at_, owner in strays:
        print('   %x %s: %s' % (at_, s, owner))
    ours = linkwin.read_map(work + '/OURS.MAP')
    files = map_files(work + '/OURS.MAP')
    for title in ('.text', '.data', '.bss'):
        lo, hi = linkwin.b_range(photex.exe_path(), '.data' if title == '.bss' else title)
        middle = lo + exe.sections['.data'][2]
        lo, hi = {'.text': (lo, text[-1]), '.data': (lo, middle), '.bss': (middle, hi)}[title]
        per = collections.defaultdict(list)
        for place, s in ours:
            f = files.get(s, '')
            t = program.at.get(plain(s), 0)
            if f in real and lo <= t < hi:
                per[f].append((t, place, s))
        there = sum(t == p for v in per.values() for t, p, _ in v)
        inside = 0
        rows = []
        for n in order:
            if n not in per:
                continue
            v = sorted(per[n])
            shifts = collections.Counter(p - t for t, p, _ in v)
            shift, count = shifts.most_common(1)[0]
            inside += count
            rows.append((n, count, len(v), shift, v))
        print('%s: %d of %d names of the real files are at their place, %d have the right distance in their file' % (
            title, there, sum(len(v) for v in per.values()), inside))
        for n, count, total, shift, v in rows:
            print('   %-10s %3d of %3d at %+d' % (n, count, total, shift))
            last = None
            for t, p, s in v:
                if verbose and p - t != last:
                    print('        %x %s: %+d' % (t, s, p - t))
                last = p - t


def map_files(path):
    out = {}
    for line in open(path, encoding='latin1'):
        m = re.match(r' [0-9a-f]{4}:[0-9a-f]{8} +(\S+) +[0-9a-f]{8} .*?(\S+)\.obj\s*$', line)
        if m and ':' not in m[2]:
            out[m[1]] = m[2]
    return out
