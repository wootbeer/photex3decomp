"""Finds for each file of Fury3's source how many symbols the original had before it that ours has not.

    python decomp/tools/startnumbers.py [fury3|furyedit|hellbender] [-v] [--turn N] [--between] [FILE.c...]

Between equal ways the compiler chooses by an address in its table of symbols, and that address repeats after 256
symbols (docs/FURY3.md). So each file is compiled 256 times, with 0 to 255 declarations before it that nothing uses,
and decomp/GAME/numbers.txt gets the number at which most functions are the same as in the program with all addresses.
matchwin.py and linkwin.py put as many before the file.

The variables of the functions have a table of their own, which goes on from function to function and repeats after 32.
So a second number, after a +, is how many variables stand before the file's first function, in one that nothing calls:
the original's functions had others than ours, or its headers had functions. It is tried only with a number of
declarations where the first alone leaves functions different, and only taken if more functions are the same.
A third one, after another +, is how many declarations go between the headers' and the file's own: the original may have
had other headers after game.h, or globals that ours has elsewhere. It nearly repeats after 256 too. It is tried only
with --between, where the first two leave functions different, and also only taken if more are the same.
-v lists for every function the numbers at which it is the same: where neighbours have none in common, something
between them has more or fewer symbols than ours, or they are wrong.
--turn N tries only 0 to N-1 declarations.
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

TURN, INNER, AT_ONCE = 256, 32, 64


def same(program, o):
    """The functions of an object file that are the same as the program's, with all known addresses"""
    for name, code, relocs, section in o.functions():
        a, code = program.at.get(name), code.rstrip(b'\x90\xcc')
        if a is not None and program.base <= a < program.base + len(program.code) and program.ends(a, len(code)):
            there = program.compare(a, code, relocs, o, section)
            if there is not None and not any(wrong for _, _, wrong in there):
                yield name


class DoesNotCompile(Exception):
    pass


def scan(program, path, tries):
    """{function: [those of the tries at which it is the same]}, in the file's order. A try is what matchwin.filled takes:
    (declarations, inner variables, declarations after the headers), the last may be missing"""
    with open(path) as f:
        text = f.read()
    out, end = collections.OrderedDict(), os.path.splitext(path)[1]
    for start in range(0, len(tries), AT_ONCE):
        some, work = tries[start:start + AT_ONCE], tempfile.mkdtemp()
        try:
            for h in glob.glob(os.path.join(os.path.dirname(path), '*.h')):
                shutil.copy(h, work)
            if end == '.cpp' and '#include "stdafx.h"' in text:
                shutil.copy(os.path.join(os.path.dirname(path), 'stdafx.cpp'), work)
            for i, t in enumerate(some):
                with open(os.path.join(work, 'v%d%s' % (i, end)), 'w') as f:
                    f.write(matchwin.filled(text, *t))
            said = matchwin.compile_all(work, os.path.basename(path))[1]
            for i, t in enumerate(some):
                obj = os.path.join(work, 'v%d.obj' % i)
                if not os.path.exists(obj):
                    raise DoesNotCompile(said)
                with open(obj, 'rb') as f:
                    o = matchwin.Object(f.read())
                for name, *_ in o.functions():
                    out.setdefault(name, [])
                for name in same(program, o):
                    out[name].append(t)
        finally:
            shutil.rmtree(work)
    return out


def counts(found, tries):
    return {t: sum(t in numbers for numbers in found.values()) for t in tries}


def second(program, path):
    """The best try with inner variables too: a coarse net, then its best four rows in full. And all counts"""
    net = [(k, m) for m in range(2, INNER, 2) for k in range(0, TURN, 7)]
    count = counts(scan(program, path, net), net)
    rows = sorted(range(2, INNER, 2), key=lambda m: -max(count[t] for t in net if t[1] == m))[:4]
    full = [(k, m) for m in rows for k in range(TURN) if (k, m) not in count]
    count.update(counts(scan(program, path, full), full))
    return first_best(count), count


def first_best(count):
    best = max(count.values())
    return min((t for t in count if count[t] == best), key=lambda t: (t[2:], t[1], t[0]))


def third(program, path, count, functions):
    """The best try with declarations after the headers too. From each of the best four pairs on, one number after the
    other is tried in full, as long as that gives more. With its count"""
    count = {(t + (0,))[:3]: n for t, n in count.items()}
    starts = sorted(count, key=lambda t: (-count[t], t[1], t[0]))[:4]
    for at in starts:
        still = 0
        for step in [2, 0, 1] * 4:
            line = [at[:step] + (i,) + at[step + 1:] for i in range(INNER if step == 1 else TURN)]
            new = [t for t in line if t not in count]
            count.update(counts(scan(program, path, new), new))
            best = max(line, key=lambda t: (count[t], t == at))
            still = still + 1 if count[best] == count[at] else 0
            at = best
            if still == 3 or count[at] == functions:
                break
        if count[at] == functions:
            break
    return first_best(count), max(count.values())


def ranges(numbers):
    out = []
    for k in numbers:
        if out and k == out[-1][1] + 1:
            out[-1][1] = k
        else:
            out.append([k, k])
    return ' '.join('%d-%d' % (a, b) if a < b else str(a) for a, b in out)


def main():
    args, turn = [a for a in sys.argv[1:] if a not in ('-v', '--between')], TURN
    if '--turn' in args:
        k = args.index('--turn')
        turn = int(args[k + 1])
        del args[k:k + 2]
    photex.game = args.pop(0) if args and args[0] in matchwin.FOLDERS else 'fury3'
    program, path = matchwin.Program(), photex.here('numbers.txt')
    where = {}                          # a file that a later folder has too is taken from there, as in matchwin.py
    for folder in matchwin.FOLDERS[photex.game]:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.c')) + glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.cpp')):
            b = os.path.basename(f)
            if b != 'stdafx.cpp' and folder + '/' + b not in matchwin.NOT_TAKEN.get(photex.game, ()):
                where[b] = f
    files = [os.path.basename(f) for f in args] or sorted(where)
    lines = {}
    if args and os.path.exists(path):
        with open(path) as f:
            lines = {line.split()[0]: line.rstrip('\n') for line in f if line[0] != '#'}
    for file in files:
        tries, name = [(k, 0) for k in range(turn)], file[:-2] if file.endswith('.c') else file
        try:
            found = scan(program, where[file], tries)
        except DoesNotCompile as said:
            if args:
                sys.exit(str(said))
            print('%-10s does not compile' % name)
            continue
        count = counts(found, tries)
        found = {f: [k for k, _ in numbers] for f, numbers in found.items()}
        best = max(count.values())
        at = [k for k in range(turn) if count[k, 0] == best]
        number, first = str(at[0]), best
        if best < len(found):
            t, pairs = second(program, where[file])
            if pairs[t] > best:
                number, best = '%d+%d' % t, pairs[t]
            if best < len(found) and '--between' in sys.argv:
                t, more = third(program, where[file], {**count, **pairs}, len(found))
                if more > best:
                    number, best = '%d+%d+%d' % t, more
        lines[name] = '%-10s %6s  %3d of %3d, %3d at 0; %s at %s' % (
            name, number, best, len(found), count[0, 0], 'the same' if best == first else '%d' % first,
            ranges(at) if len(at) < turn else 'all')
        print(lines[name], flush=True)
        if '-v' in sys.argv:
            for f, numbers in found.items():
                if len(numbers) < turn:
                    print('    %-26s %s' % (f, ranges(numbers) or 'at none'))
    with open(path, 'w', newline='\n') as f:
        f.write('''# Made by startnumbers.py: fillers, not evidence. File, how many declarations that nothing uses go before it: the number at
# which most of its functions are the same. The original had other headers, so other symbols came before; which
# ones isn't known. Any of the numbers at the end of the line does as well. The number after a + is one of variables in
# a function that nothing calls, before the file's first: a filler too, for variables that ours has not. The one after a
# second + is one of declarations between the headers and the file's own symbols: a filler as well.
''')
        f.writelines(lines[n] + '\n' for n in sorted(lines))


if __name__ == '__main__':
    main()
