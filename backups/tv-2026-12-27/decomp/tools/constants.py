#!/usr/bin/env python3
"""Tests which functions were in one source file by their floating point constants.   constants.py [fury3|furyedit|hellbender]

The compiler puts a constant only once into an object file, and the linker doesn't put those of two files together. So two
functions that use the same constant at one address were in one file, and two that use the same number at two addresses were in two.
A number of 4 bytes and the same one of 8 bytes are two constants. The files are those of our source. At the end: neighbours in
link order that are proven to be two files, since both use a number and each has its own.
"""
import bisect, collections, glob, os, re, struct, sys

import matchwin, meaning, photex


def files():
    """{function: file} from the source, a later folder before an earlier one"""
    out, seen = {}, set()
    for folder in reversed(matchwin.FOLDERS[photex.game]):
        here = set()
        for path in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.c')) + glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.cpp')):
            b = os.path.basename(path)
            if b in seen or folder + '/' + b in matchwin.NOT_TAKEN.get(photex.game, ()):
                continue
            here.add(b)
            with open(path) as f:
                for name in re.findall(r'^[A-Za-z][^\n;=]*?([\w:~]+)\([^;{]*\)[^;{]*\n\{', f.read(), re.M):
                    out.setdefault(name, b)
        seen |= here
    return out


def main():
    photex.game = sys.argv[1] if len(sys.argv) > 1 else 'fury3'
    p, of = matchwin.Program(), files()
    base, data = p.exe.sections['.rdata'][:2]
    starts = sorted((a, n) for n, a in p.at.items() if p.base <= a < p.base + len(p.code))
    used = collections.defaultdict(lambda: collections.defaultdict(set))         # number and size -> address -> functions
    for at, to in p.exe.fixups.items():
        if not (p.base <= at < p.base + len(p.code) and base <= to < base + len(data)):
            continue
        for back in (2, 3):
            i = next(meaning.machine.disasm(p.code[at - back - p.base:at + 8 - p.base], at - back), None)
            if i and i.mnemonic[0] == 'f' and i.address + i.size >= at + 4 and ('qword' in i.op_str or 'dword' in i.op_str):
                size = 8 if 'qword' in i.op_str else 4
                name = starts[bisect.bisect(starts, (at, '~')) - 1][1]
                m = re.match(r'\?(\w+)@(\w+)@@', name)
                name = m[2] + '::' + m[1] if m else re.sub(r'^\?(\w+)@@.*', r'\1', name)
                used[p.exe.read(to, size)][to].add(name)
                break
    has = collections.defaultdict(dict)                # file -> number -> address
    for raw, places in sorted(used.items(), key=lambda x: min(x[1])):
        number = '%.9g (%d bytes)' % (struct.unpack('<d' if len(raw) == 8 else '<f', raw)[0], len(raw))
        by = collections.defaultdict(set)
        for a, names in sorted(places.items()):
            got = collections.defaultdict(list)
            for n in sorted(names):
                if n in of:
                    got[of[n]].append(n)
                    by[of[n]].add(a)
                    has[of[n]][raw] = a
            if len(got) > 1:
                print('one file:  %x %s: %s' % (a, number, '; '.join('%s in %s' % (', '.join(v[:4]), f) for f, v in sorted(got.items()))))
        for f, at in by.items():
            if len(at) > 1:
                print('two files: %s in %s: %s' % (number, f, '; '.join('%x %s' % (a, ', '.join(sorted(n for n in places[a] if of.get(n) == f)[:4]))
                                                                        for a in sorted(at))))

    first = {}
    for a, n in starts:
        if n in of:
            first.setdefault(of[n], a)
    order = [f for f in sorted(first, key=first.get) if f in has]
    apart = [(f, g) for f, g in zip(order, order[1:]) if any(has[f][r] != has[g].get(r, has[f][r]) for r in has[f])]
    print('%d constants, %d files that use some; of %d pairs of neighbours among them %d are proven to be two files: %s' % (
        sum(map(len, used.values())), len(order), len(order) - 1, len(apart), ', '.join('%s/%s' % x for x in apart)))


if __name__ == '__main__':
    main()
