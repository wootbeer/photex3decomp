#!/usr/bin/env python3
"""Runs the original FURY3.EXE and ours one after the other in the same way, and compares them at every picture.

    python decomp/tools/betweennumbers.py --with linkwin fury3 OURS.EXE
    python decomp/tools/samerun.py OURS.EXE FOLDER [--pictures N] [--again] [WAY:LEVEL ...]

FOLDER is a new one outside the repository: a copy of your game goes there (gamefiles/fury3), and what the runs write.
--again runs the original twice, as a test of the test. Under Linux this needs Wine, a display (Xvfb will do) and best a
WINEPREFIX of its own; the environment has to be short, Wine can fail on a long one.

Two runs of the game are never the same by themselves: how far everything moves in a picture comes from timeGetTime, and how
often rand is called from the number of pictures. (The game never calls srand, so its numbers begin the same each time.)
samerun.c, a small debugger, therefore gives both a clock that counts one more at each call and some 25 to 85 more at each
picture. The menu starts a demo after a while; it puts the wanted level in the place of the demo's. The ways to play:

    d   the demo as it is; d:- the game's next one in its own level
    f   flown by keys from a list of random numbers that is the same each time; every 90 pictures before another enemy,
        every 350 into the next tunnel, and after 200 pictures there to its end. The shield is always full
    b   with briefing and stories before it, and at its end the level is won
    x   without the full shield, until the ship is lost
    m   f, and the lines of the menu, with its dialogs
    c   f, and the codes for cheating, and in the second half the keys that only the makers had
    s   a new game from the menu, f, with the game saved (one.fff) and loaded again
    r   one.fff, that s left, from the menu, then f
    v   a new game whose first level counts as the last of all, and is won
    k   f, with the dialogs that set the keys: each key another one, saved, and all put back; and the line Full Screen
    l   f, and every kind of enemy gets another of the ways to act every 100 pictures

Compared are: how often the clock was asked, the picture (64,000 bytes), all enemies, and .data and .bss in pieces of 512
bytes. A piece that differs is shown with the first picture where it does. Always different are the numbers of the sound
thread and at times of the window, its bitmaps and so on, which Windows gives, and the C library's addresses of its own
functions, which stand somewhere else in ours; three variables of the library stand 4 bytes further. With sound on, the sound's variables
differ in the original too: that thread runs beside the game. It is off here.
"""
import glob
import hashlib
import os
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402

SETTINGS = {'musicFlag': '0', 'soundFlag': '0', 'showQuickHelpFlag': '1', 'showColorWarningFlag': '1', 'CDROMPath': 'story',
            'startupPodName': 'system\\startup.pod', 'gamePodName': 'system\\fury3.pod'}
FIRST = ['flipFrame', 'playLevel', 'getKey', 'showHighScores', 'getWordsOfWisdom']      # as in samerun.c
LEVELS = ['%s%s.lvl' % (p, n) for p in 'terran atmos red egypt astmine borg city water'.split() for n in ('', 2, 3)]
UNIT = 512
WINE = [] if os.name == 'nt' else ['wine']


def environment():
    if os.name == 'nt':
        return dict(os.environ)
    env = {k: os.environ[k] for k in ('HOME', 'PATH', 'WINEPREFIX', 'DISPLAY', 'REALCLOCK') if k in os.environ}
    return dict(env, WINEDEBUG='-all', WINEDLLOVERRIDES='mscoree,mshtml=')


def jumps(exe):
    """[where each goes] of the table of jumps at the start of .text"""
    code, base, a = exe.code[1], exe.code[0], 0
    while code[a] == 0xcc:
        a += 1
    out = []
    while code[a] == 0xe9:
        out.append(base + a + 5 + struct.unpack_from('<i', code, a + 1)[0])
        a += 5
    return out


def write_list(path, exe, original, names, parts):
    """The functions' addresses in exe: the same place in the table of jumps is the same function"""
    functions = {names.get(a, 'at%x' % a): b for a, b in zip(jumps(original), jumps(exe))}
    order = FIRST + [n for n in functions if n not in FIRST]
    clock = next(a for a, n in original.imports.items() if n == 'timeGetTime')
    with open(path, 'w') as f:
        f.writelines('f %s %x\n' % (n, functions[n]) for n in order)
        f.writelines('v %s %x\n' % (n, a) for a, n in names.items() if len(n) < 40 and n not in functions)
        f.write('v timeGetTime %x\n' % clock)
        f.writelines('%s part %x %x\n' % (kind, *part) for kind, part in zip('bd', parts))


def compile_debugger(folder, *more):
    here = os.path.dirname(os.path.abspath(__file__))
    for f in ('samerun.c', 'editplay.h'):
        shutil.copy(os.path.join(here, f), folder)
    vc = os.path.realpath(os.environ.get('VC_DIR', os.path.join(photex.ROOT, 'vc22')))
    there = vc if os.name == 'nt' else 'Z:' + vc.replace('/', '\\')
    # with the display already here: without one Wine's desktop would start without it, and stay so for the game
    env = dict(environment(), INCLUDE=there + '\\INCLUDE', LIB=there + '\\LIB')
    env['PATH' if os.name == 'nt' else 'WINEPATH'] = there + '\\BIN' + (';' + env['PATH'] if os.name == 'nt' else '')
    subprocess.run(WINE + [os.path.join(vc, 'BIN', 'CL.EXE'), '/nologo', '/O2', '/W3', '/Fesamerun.exe', *more, 'samerun.c', 'user32.lib'],
                   cwd=folder, env=env, check=True)


def start(folder, program, functions, name, count):
    """The pictures' numbers, and what the run says of itself"""
    subprocess.run(WINE + [os.path.join(folder, 'samerun.exe'), program, functions, 'LEVELS.TXT', name, str(count)],
                   cwd=folder, env=environment(), stderr=subprocess.DEVNULL, check=True)
    with open(os.path.join(folder, name + '.bin'), 'rb') as f, open(os.path.join(folder, name + '.txt')) as g:
        return f.read(), g.read().splitlines()


def run(folder, name, exe, count):
    shutil.copy(exe, folder + '/FURY3.EXE')
    ini = os.path.join(folder, 'SYSTEM', 'FURY3.INI')
    with open(os.path.join(os.path.dirname(photex.exe_path()), 'SYSTEM', 'FURY3.INI'), newline='') as f:
        lines = f.read().splitlines()
    with open(ini, 'w', newline='\r\n') as f:
        for line in lines:
            key = line.partition('=')[0]
            f.write((key + '=' + SETTINGS[key] if key in SETTINGS else line) + '\n')
    return start(folder, 'FURY3.EXE', name + '.lst', name, count)


def files(folder):
    out = {}
    for path in glob.glob(folder + '/**', recursive=True):
        if os.path.isfile(path) and not os.path.islink(path):
            with open(path, 'rb') as f:
                data = f.read()
            out[os.path.relpath(path, folder).lower()] = len(data), hashlib.sha1(data).hexdigest()
    return out


def compare(a, b, parts, names):
    """{what: (first picture where it differs, its level, in how many)}"""
    pieces = [start + i for start, size in parts for i in range(0, size, UNIT)]
    heads = ['the clock', 'levelRunning', 'the level', 'the picture in the level', 'the picture', 'the enemies', 'frameTime']
    size, out = 4 * (8 + len(pieces)), {}
    if len(a) != len(b):
        out['the number of pictures'] = len(a) // size, 0, abs(len(a) - len(b)) // size
    for at in range(0, min(len(a), len(b)) - size + 1, size):
        if a[at:at + size] == b[at:at + size]:
            continue
        x, y = (struct.unpack_from('<%di' % (size // 4), d, at) for d in (a, b))
        for i in range(size // 4):
            if x[i] != y[i]:
                p = pieces[i - 8] if i >= 8 else None
                here = [n for q, n in sorted(names.items()) if p is not None and p <= q < p + UNIT]
                what = heads[i - 1] if i < 8 else '%x %s' % (p, ' '.join(here[:8]))
                first, level, count = out.get(what, (at // size, x[3], 0))
                out[what] = first, level, count + 1
    return out


def main():
    args, given, again = sys.argv[1:], 700, '--again' in sys.argv
    if '--pictures' in args:
        k = args.index('--pictures')
        given = int(args[k + 1])
        del args[k:k + 2]
    args = [a for a in args if a != '--again']
    ours, folder = args[0], os.path.abspath(args[1])
    levels = args[2:] or ['d:-'] * 3 + ['f:' + n for n in LEVELS]
    photex.game = 'fury3'
    source = os.path.dirname(photex.exe_path())
    if not os.path.isdir(folder + '/SYSTEM'):
        shutil.copytree(os.path.join(source, 'SYSTEM'), folder + '/SYSTEM')
    compile_debugger(folder)
    with open(folder + '/LEVELS.TXT', 'w') as f:
        f.writelines(level.replace(':', ' ') + '\n' for level in levels)
    original, other = pe.PE(photex.exe_path()), pe.PE(ours)
    names = photex.table('symbols.txt')
    sections = {s[0]: s[1:3] for s in linkwin.sections(photex.exe_path())}
    parts = [(0x400000 + sections[n][1], sections[n][0]) for n in ('.bss', '.data')]
    runs = [('original', photex.exe_path(), original)] + ([('again', photex.exe_path(), original)] if again else []) + [('ours', ours, other)]
    first, mine = None, ('samerun.', 'editplay.', 'levels.txt', 'original.', 'again.', 'ours.', 'fury3.exe')
    before = {f for f in files(folder) if not f.startswith(mine)}
    for name, path, exe in runs:
        write_list(os.path.join(folder, name + '.lst'), exe, original, names, parts)
        numbers, report = run(folder, name, path, given)
        wrote = {f: h for f, h in files(folder).items() if not f.startswith(mine)}
        for path in glob.glob(folder + '/**', recursive=True):      # so that the next one begins as this one did
            f = os.path.relpath(path, folder).lower()
            if f in wrote and f not in before:
                os.makedirs(folder + '/' + name + '.files', exist_ok=True)
                shutil.move(path, folder + '/' + name + '.files/' + f.replace('/', '_'))
        print('%s: %d pictures, %d functions called; %s' % (
            name, len(numbers) // (4 * (8 + sum((size + UNIT - 1) // UNIT for _, size in parts))), sum(r.startswith('first') for r in report),
            '; '.join(r for r in report if r.startswith(('end', 'error', 'it stands')))))
        if first is None:
            first, theirs = numbers, wrote
            continue
        for what, (at, level, count) in compare(first, numbers, parts, names).items():
            print('   differs from picture %d (level %s) on, in %d: %s' % (at, levels[level] if 0 <= level < len(levels) else '-', count, what))
        for f in sorted(set(theirs) | set(wrote)):
            print('   file %s: %s' % (f, 'the same' if theirs.get(f) == wrote.get(f) else 'differs')) if f not in before or theirs.get(f) != wrote.get(f) else None


if __name__ == '__main__':
    main()
