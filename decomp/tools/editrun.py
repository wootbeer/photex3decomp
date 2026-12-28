#!/usr/bin/env python3
"""Runs F!Zone's FURYEDIT.EXE and ours one after the other in the same way, and compares every picture and every file they write.

    python decomp/tools/betweennumbers.py --with linkwin furyedit OURS.EXE
    python decomp/tools/editrun.py OURS.EXE FOLDER [--pictures N] [--again] [WAY:NAME ...]

As samerun.py, which says more: the same clock, and at every picture (flipFrame) the 64,000 bytes of the picture, the enemies
with the ground's heights and squares, and .data and .bss in pieces of 512 bytes. FOLDER is a new one outside the repository;
each run starts there from the same files. OURS.EXE.map, which linkwin.py writes beside it, says where our functions stand.
What the ways do, one after the other from the title screen:

    e:LEVEL   opens the level, starts every tool of the editor that this level has for N pictures (150 if not said) with keys,
              letters, mouse clicks and answers by chance, the same each time, then saves the tool's work, and at the end
              closes and saves the level. Terrain levels have nine tools, tunnels (such as egypt2t.lvl) six
    n:LEVEL   makes a new level: by turns with a fractal ground, a copy of another's, or flat; and then as e
    p:1-7     a line of the file manager: puts levels in a .POD, extracts and lists one, describes a mission
    b:-       builds a .POD of one's own
    g:1, g:3  starts Fury3, which is not in the folder; only its lists are written
    m:NUMBER  any other line of the menu, by its number

At the end it closes the window, so the .ini is written too. The dialogs that ask for a file, a model, a text or whether to save
are not shown: the answer is given at once. All others are, and OK is pressed in them.

Not compared are the words of .data that differ in the two programs before they start: addresses of strings and of the C
library's functions, which stand somewhere else in ours.
"""
import os
import re
import shutil
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkwin  # noqa: E402
import pe  # noqa: E402
import photex  # noqa: E402
import samerun  # noqa: E402

# in the order of editplay.h
FIRST = ['flipFrame', 'getKey', 'keyPressed', 'createTunnel', 'askOpenLevel', 'askNewLevel', 'askSaveChanges', 'askUser', 'selectModel']


def write_list(path, at, both, names, code, clock, parts, masks):
    functions = {n: at[n] for a, n in names.items() if n in both and code[0] <= a < code[1]}
    lacking = [n for n in FIRST if n not in functions]
    if lacking:
        sys.exit('not in the program: ' + ' '.join(lacking))
    with open(path, 'w') as f:
        f.writelines('f %s %x\n' % (n, functions[n]) for n in FIRST + [n for n in functions if n not in FIRST])
        f.writelines('v %s %x\n' % (n, a) for a, n in names.items() if len(n) < 40 and n not in functions)
        f.write('v timeGetTime %x\n' % clock)
        f.writelines('%s part %x %x\n' % (kind, *part) for kind, part in zip('bd', parts))
        f.writelines('m mask %x 4\n' % a for a in masks)


def fill(folder, source):
    """The files that the editor needs, and nothing that a run left"""
    if os.path.isdir(folder):
        shutil.rmtree(folder)
    for d in ('system', 'furyse', 'art'):
        os.makedirs(os.path.join(folder, d))
    here = {f.lower(): f for f in os.listdir(source)}
    for d in ('system', 'furyse', 'art'):
        for f in os.listdir(os.path.join(source, here[d])):
            place = os.path.join(source, here[d], f)
            if f.lower().endswith('.pod'):
                os.symlink(place, '%s/%s/%s' % (folder, d, f.lower())) if os.name != 'nt' else shutil.copy(place, folder + '/' + d)
            else:
                shutil.copy(place, '%s/%s/%s' % (folder, d, f.lower()))
    shutil.copy(os.path.join(source, here['furyse.vox']), folder + '/furyse.vox')
    with open(folder + '/editpod.ini', 'w', newline='\r\n') as f:
        f.write('3\nsystem\\startup.pod\nsystem\\fury3.pod\nfuryse\\furyse.pod\n')


def main():
    args, given, again = sys.argv[1:], 150, '--again' in sys.argv
    if '--pictures' in args:
        k = args.index('--pictures')
        given = int(args[k + 1])
        del args[k:k + 2]
    args = [a for a in args if a != '--again']
    ours, folder = args[0], os.path.abspath(args[1])
    levels = args[2:] or ['e:terran.lvl', 'n:made.lvl']
    photex.game = 'furyedit'
    source = os.path.dirname(photex.exe_path())
    os.makedirs(folder, exist_ok=True)
    samerun.compile_debugger(folder, '/DEDITOR')
    original, other = pe.PE(photex.exe_path()), pe.PE(ours)
    names = photex.table('symbols.txt')
    sections = {s[0]: s[1:3] for s in linkwin.sections(photex.exe_path())}
    parts = [(0x400000 + sections[n][1], sections[n][0]) for n in ('.bss', '.data')]
    start, size = parts[1]
    a, b = original.read(start, size), other.read(start, size)
    masks = [start + i for i in range(0, min(len(a), len(b)) - 3, 4) if a[i:i + 4] != b[i:i + 4]]
    code = 0x400000 + sections['.text'][1], 0x400000 + sum(sections['.text'][:2])
    at = {re.sub(r'(@\d+|\$S\d+)$', '', n[1:]): a for a, n in linkwin.read_map(ours + '.map')}
    runs = [('original', photex.exe_path(), original, {n: a for a, n in names.items()})]
    runs += [('again', *runs[0][1:])] if again else []
    runs += [('ours', ours, other, at)]
    first = None
    for name, path, exe, where in runs:
        place = os.path.join(folder, 'run')         # the same for all: the programs keep its name
        fill(place, source)
        shutil.copy(folder + '/samerun.exe', place + '/samerun.exe')
        shutil.copy(path, place + '/FURYEDIT.EXE')
        clock = next(a for a, n in exe.imports.items() if n == 'timeGetTime')
        write_list(place + '/run.lst', where, at, names, code, clock, parts, masks)
        with open(place + '/LEVELS.TXT', 'w') as f:
            f.writelines(level.replace(':', ' ') + '\n' for level in levels)
        with open(place + '/system/fury3.ini', newline='') as f:
            lines = f.read().splitlines()
        with open(place + '/system/fury3.ini', 'w', newline='\r\n') as f:
            for line in lines:
                key = line.partition('=')[0]
                f.write((key + '=' + samerun.SETTINGS[key] if key in samerun.SETTINGS else line) + '\n')
        numbers, report = samerun.start(place, 'FURYEDIT.EXE', 'run.lst', 'run', given)
        wrote = {f: h for f, h in samerun.files(place).items() if not f.startswith(('run.', 'samerun.', 'furyedit.exe'))}
        size = 4 * (8 + sum((s + samerun.UNIT - 1) // samerun.UNIT for _, s in parts))
        print('%s: %d pictures, %d functions called, %d files; %s' % (
            name, len(numbers) // size, sum(r.startswith('first') for r in report), len(wrote),
            '; '.join(r for r in report if r.startswith(('end', 'error', 'it stands')))))
        report = [r for r in report if r.startswith('asked')] + sorted(r.split()[1] for r in report if r.startswith('first'))
        shutil.rmtree(os.path.join(folder, name), ignore_errors=True)
        os.rename(place, os.path.join(folder, name))
        if first is None:
            first = numbers, report, wrote
            continue
        for what, (k, level, count) in samerun.compare(first[0], numbers, parts, names).items():
            print('   differs from picture %d (%s) on, in %d: %s' % (k, levels[level] if 0 <= level < len(levels) else '-', count, what))
        if first[1] != report:
            print('   what was called and asked differs: ' + next((
                '%s / %s' % x for x in zip(first[1], report) if x[0] != x[1]), 'one is longer'))
        for f in sorted(set(first[2]) | set(wrote)):
            if first[2].get(f) != wrote.get(f):
                print('   file %s: %s / %s' % (f, first[2].get(f), wrote.get(f)))


if __name__ == '__main__':
    main()
