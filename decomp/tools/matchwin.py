"""Compiles src/tv with Visual C++ and looks for each function in FURY3.EXE, the editor or HELLBEND.EXE.

    python decomp/tools/matchwin.py [fury3|furyedit|hellbender] [-v]     -v lists the functions

Visual C++ 2.2 goes in vc22/ (MSVC20 from its CD, with BIN and INCLUDE), 4.1 for Hellbender in vc41/ (VC41/MSDEV from its
CD), or set VC_DIR. Outside Windows it needs Wine.
The list goes to decomp/GAME/compiled.txt, for pair.py: Terminal Velocity's address, the program's, the name.
"found" means the same code; the addresses in it are not compared yet. Files that need DOS do not compile here.
"""
import glob
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photex  # noqa: E402

OPTIONS = {'fury3': '/Ox /Gy', 'furyedit': '/Ox /Gy', 'hellbender': '/O2 /Ob2 /Gy /G5'}


def compile_all(work):
    flags = os.environ.get('VC_FLAGS', OPTIONS[photex.game]).split() + ['/W0']
    vc_dir = os.path.realpath(os.environ.get('VC_DIR', os.path.join(
        photex.ROOT, 'vc41' if photex.game == 'hellbender' else 'vc22')))
    files = [os.path.basename(f) for f in sorted(glob.glob(work + '/*.c'))]
    if os.name == 'nt':
        env, run, vc = dict(os.environ), [], vc_dir
        env['PATH'] = vc_dir + '\\BIN;' + env['PATH']
    else:                       # a short environment: Wine can fail on a long one
        vc = 'Z:' + vc_dir.replace('/', '\\')
        env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX') if k in os.environ}
        env.update(WINEDEBUG='-all', WINEPATH=vc + '\\BIN')
        run = ['wine']
    env.update(INCLUDE=vc + '\\INCLUDE')
    subprocess.run(run + [os.path.join(vc_dir, 'BIN', 'CL.EXE'), '/nologo', '/c'] + flags + files, cwd=work, env=env,
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
    return len(files)


def functions(d):
    """(name, code, places the linker fills in) of each function in a COFF object file"""
    sections, = struct.unpack_from('<H', d, 2)
    table, count = struct.unpack_from('<II', d, 8)
    text, names, i = table + 18 * count, {}, 0
    while i < count:
        r = d[table + 18 * i:table + 18 * i + 18]
        name = r[:8].rstrip(b'\0') if r[:4] != b'\0' * 4 else \
            d[text + struct.unpack_from('<I', r, 4)[0]:].split(b'\0', 1)[0]
        _, section, kind, _, more = struct.unpack('<IhHBB', r[8:])
        if section > 0 and kind == 0x20:
            names[section] = name.decode()[1:]
        i += 1 + more
    for s, name in names.items():
        size, at, relocs = struct.unpack_from('<III', d, 20 + 40 * (s - 1) + 16)
        n, = struct.unpack_from('<H', d, 20 + 40 * (s - 1) + 32)
        yield name, d[at:at + size], {struct.unpack_from('<I', d, relocs + 10 * k)[0] for k in range(n)}


def pattern(code, fixed):
    out, i = b'', 0
    while i < len(code):
        out, i = (out + b'.{4}', i + 4) if i in fixed else (out + re.escape(code[i:i + 1]), i + 1)
    return re.compile(out, re.S)


def main():
    args = [a for a in sys.argv[1:] if a != '-v']
    photex.game = args[0] if args else 'fury3'
    exe, _ = photex.load()
    base, code = exe.code[0], bytes(exe.code[1])
    work = tempfile.mkdtemp()
    try:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', 'tv', '*.[ch]')):
            shutil.copy(f, work)
        files, objects, total, size, seen, twins = (
            compile_all(work), glob.glob(work + '/*.obj'), 0, 0, {}, set())
        for f in sorted(objects):
            for name, c, fixed in functions(open(f, 'rb').read()):
                c = c.rstrip(b'\x90\xcc')
                total += 1
                if len(c) - 4 * len(fixed) < 20:        # too short to tell one from another
                    continue
                at = [m.start() + base for m in pattern(c, fixed).finditer(code)]
                if len(at) == 1 and at[0] in seen:  # two of ours give the same code: which one is it?
                    twins.add(at[0])
                elif len(at) == 1:
                    seen[at[0]] = name
                    size += len(c)
                    if '-v' in sys.argv:
                        print('  %x %s %s, %d bytes' % (at[0], os.path.basename(f)[:-4], name, len(c)))
    finally:
        shutil.rmtree(work)
    tv, names = {}, {}
    photex.game, game = 'tv', photex.game
    for a, n in photex.table('symbols.txt').items():
        names[n.rstrip('_')] = a
    for a, n in seen.items():
        t = int(n[4:], 16) if re.fullmatch('sub_[0-9a-f]+', n) else names.get(n.rstrip('_'))
        if t and a not in twins:
            tv[t] = a, n
    photex.game = game
    with open(photex.here('compiled.txt'), 'w', newline='\n') as out:
        out.write('# Made by matchwin.py. The same code from the same source: in tv, here, its name\n')
        out.writelines('%x %x %s\n' % (t, a, n) for t, (a, n) in sorted(tv.items()))
    print('%d of %d files compile; %d of their %d functions found in %s, %d bytes' % (
        len(objects), files, len(seen), total, exe.name, size))


if __name__ == '__main__':
    main()
