"""Finds for each file of Fury3's source how many symbols the original had before it that ours has not.

    python decomp/tools/startnumbers.py [fury3|furyedit] [-v] [FILE.c...]

Between equal ways the compiler chooses by an address in its table of symbols, and that address repeats after 256
symbols (docs/FURY3.md). So each file is compiled 256 times, with 0 to 255 declarations before it that nothing uses,
and decomp/GAME/numbers.txt gets the number at which most functions are the same as in the program with all addresses.
matchwin.py and linkwin.py put as many before the file. -v lists for every function the numbers at which it is the same:
where neighbours have none in common, something between them has more or fewer symbols than ours, or they are wrong.
"""
import collections
import glob
import os
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchwin  # noqa: E402
import photex  # noqa: E402

TURN, AT_ONCE = 256, 64


def same(program, o):
    """The functions of an object file that are the same as the program's, with all known addresses"""
    for name, code, relocs, section in o.functions():
        a, code = program.at.get(name), code.rstrip(b'\x90\xcc')
        if a is not None and program.base <= a < program.base + len(program.code) and program.ends(a, len(code)):
            there = program.compare(a, code, relocs, o, section)
            if there is not None and not any(wrong for _, _, wrong in there):
                yield name


def scan(program, path):
    """{function: [the numbers at which it is the same]}, in the order of the file"""
    with open(path) as f:
        text = f.read()
    out = collections.OrderedDict()
    for start in range(0, TURN, AT_ONCE):
        work = tempfile.mkdtemp()
        try:
            for h in glob.glob(os.path.join(os.path.dirname(path), '*.h')):
                shutil.copy(h, work)
            for k in range(start, start + AT_ONCE):
                with open(os.path.join(work, 'v%d.c' % k), 'w') as f:
                    f.write(matchwin.declarations(k) + text)
            said = matchwin.compile_all(work)[1]
            for k in range(start, start + AT_ONCE):
                obj = os.path.join(work, 'v%d.obj' % k)
                if not os.path.exists(obj):
                    sys.exit(said)
                with open(obj, 'rb') as f:
                    o = matchwin.Object(f.read())
                for name, *_ in o.functions():
                    out.setdefault(name, [])
                for name in same(program, o):
                    out[name].append(k)
        finally:
            shutil.rmtree(work)
    return out


def ranges(numbers):
    out = []
    for k in numbers:
        if out and k == out[-1][1] + 1:
            out[-1][1] = k
        else:
            out.append([k, k])
    return ' '.join('%d-%d' % (a, b) if a < b else str(a) for a, b in out)


def main():
    args = [a for a in sys.argv[1:] if a != '-v']
    photex.game = args.pop(0) if args and args[0] in ('fury3', 'furyedit') else 'fury3'
    program, path = matchwin.Program(), photex.here('numbers.txt')
    where = {}                          # a file that a later folder has too is taken from there, as in matchwin.py
    for folder in matchwin.FOLDERS[photex.game]:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.c')):
            where[os.path.basename(f)] = f
    files = [os.path.basename(f) for f in args] or sorted(where)
    lines = {}
    if args and os.path.exists(path):
        with open(path) as f:
            lines = {line.split()[0]: line.rstrip('\n') for line in f if line[0] != '#'}
    for file in files:
        found, name = scan(program, where[file]), file[:-2]
        count = [sum(k in numbers for numbers in found.values()) for k in range(TURN)]
        best = max(count)
        at = [k for k in range(TURN) if count[k] == best]
        lines[name] = '%-10s %3d  %3d of %3d, %3d at 0; the same at %s' % (
            name, at[0], best, len(found), count[0], ranges(at) if len(at) < TURN else 'all')
        print(lines[name], flush=True)
        if '-v' in sys.argv:
            for f, numbers in found.items():
                if len(numbers) < TURN:
                    print('    %-26s %s' % (f, ranges(numbers) or 'at none'))
    with open(path, 'w', newline='\n') as f:
        f.write('''# Made by startnumbers.py: fillers, not evidence. File, how many declarations that nothing uses go before it: the number at
# which most of its functions are the same. The original had other headers, so other symbols came before; which
# ones isn't known. Any of the numbers at the end of the line does as well.
''')
        f.writelines(lines[n] + '\n' for n in sorted(lines))


if __name__ == '__main__':
    main()
