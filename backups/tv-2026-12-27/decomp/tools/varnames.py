#!/usr/bin/env python3
"""What the places of Hellbender's variables say about their original names.

    varnames.py [FILE]                    how sure our names are, for each file with enough variables without a value
    varnames.py FILE VARIABLE [NAME ...]  how well these names would fit in place of our VARIABLE

Visual C++ 4.1 writes the variables of a file that have no value in the order of a hash of their symbols: h = h * 4 + (h >> 4) + c,
then h ^ h >> 16, of that the last 10 bits. A C++ file's lie in .bss in this order, a C file's among the commons, in the same
order. So the place of a variable among its file's says roughly where its original name must have
its hash. The model is the one of names.py. A test with our names shuffled inside each file tells how often it is wrong.
"""
import collections
import os
import random
import shutil
import sys
import tempfile

import linkhell
import matchwin
import names
import photex

names.PLACES = 1024
LOW, HIGH, COMMONS, ENOUGH = 0x516b10, 0x877300, 0x59c800, 5


def place(symbol):
    h = 0
    for c in symbol.encode('latin1'):
        h = (h * 4 + (h >> 4) + c) & 0xffffffff
    return (h ^ h >> 16) & 1023


def groups(program):
    """{file: its symbols in the order of the hashes that the original's had}"""
    work, out = tempfile.mkdtemp(), {}
    try:
        for n, path in linkhell.compile_files(work, program).items():
            o = matchwin.Object(open(path, 'rb').read())
            bss, commons = [], []
            for s, value, section, _, storage in o.symbols.values():
                a = program.at.get(linkhell.plain(s), 0)
                if storage == 2 and section > 0 and LOW <= a < COMMONS:
                    bss.append((a, s))
                elif storage == 2 and section == 0 and value and COMMONS <= a < HIGH:
                    commons.append((a, s))
            some = [s for _, s in sorted(bss or commons)]
            if len(some) >= ENOUGH:
                out[n] = some
    finally:
        shutil.rmtree(work)
    return out


def share(places):
    """How many of the names are right, as far as the order can tell: the share that explains it best"""
    part = .3
    for _ in range(6):
        table = names.chances(places, part)
        part = min(.95, max(.01, sum(names.right(row[p], part) for row, p in zip(table, places)) / len(places)))
    return part, table


def sure(places):
    part, table = share(places)
    return part, [names.right(row[p], part) for row, p in zip(table, places)], table


def main():
    args = sys.argv[1:]
    photex.game = 'hellbender'
    found = groups(matchwin.Program())
    if args and len(args) > 1:
        some = found[args[0]]
        i = [linkhell.plain(s) for s in some].index(args[1])
        part, _, table = sure([place(s) for s in some])
        row = table[i]
        best, total, k = sorted(range(1024), key=lambda b: -row[b]), 0, 0
        while total < .95:
            total, k = total + row[best[k]], k + 1
        print('%s: its name must be at %d to %d, %d places in all (ours is at %d); about %d%% of the names are right' % (
            some[i], min(best[:k]), max(best[:k]), k, place(some[i]), 100 * part))
        for n in args[2:]:
            b = place('_' + n if n[0] != '?' else n)
            print('  %-28s at %4d  %5.1f times as likely as by chance' % (n, b, row[b] * 1024))
        return
    random.seed(1)
    count, control = collections.Counter(), collections.Counter()
    for n, some in sorted(found.items(), key=lambda x: -len(x[1])):
        if args and n != args[0]:
            continue
        places = [place(s) for s in some]
        part, chances, _ = sure(places)
        print('%s: %d variables, about %d names are right' % (n, len(some), round(sum(chances))))
        print('  ' + ' '.join('%s %d%%' % (linkhell.plain(s), 100 * c) for s, c in zip(some, chances) if c > .3))
        count.update(int(c * 10) // 2 for c in chances)
        count['all'] += len(some)
        random.shuffle(places)
        control.update(int(c * 10) // 2 for c in sure(places)[1])
    print('of %d names over 80%%: %d, 60-80%%: %d, 40-60%%: %d; shuffled %d, %d, %d' % (
        count['all'], count[4], count[3], count[2], control[4], control[3], control[2]))


if __name__ == '__main__':
    main()
