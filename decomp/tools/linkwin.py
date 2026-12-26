"""Links Fury3 from src/fury3 with the linker of Visual C++ 2.2 and compares the program with FURY3.EXE.

    MASM_DIR=... python decomp/tools/linkwin.py [-v] [KEEP]

-v lists every function and variable that isn't at its place; KEEP is a folder to leave the program in. Needs what
matchwin.py and matchasm.py need. The object files are linked in the order of decomp/fury3/objects.txt. The small font
is a picture and not in the source: it is taken from your own FURY3.EXE, only for the time of the link. The resources
aren't linked.
"""
import collections
import glob
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchasm  # noqa: E402
import matchwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402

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
        assemble(work)
        files, said = matchwin.compile_all(work)
        objects = [os.path.join(work, n + '.obj') for n in order]
        missing = [os.path.basename(f) for f in objects if not os.path.exists(f)]
        if missing:
            sys.exit('not compiled: %s\n%s' % (' '.join(missing), said))
        with open(work + '/LINK.RSP', 'w') as f:
            f.write('\n'.join([n + '.obj' for n in order] + ['/nologo', '/subsystem:windows', '/incremental:yes',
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
        at, functions, clash = addresses(ours, objects)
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
        if args:
            shutil.copy(work + '/OURS.EXE', args[0])
    finally:
        shutil.rmtree(work)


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
