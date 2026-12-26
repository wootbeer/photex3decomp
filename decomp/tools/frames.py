#!/usr/bin/env python3
"""Compares the frames of Hellbender's functions with ours.   frames.py [-v] [FILE ...]

HELLBEND.EXE still has the records that the compiler writes for a debugger, one for each function without a frame pointer of the
usual kind (FPO): its size, the bytes of its own variables and of its parameters, the registers that it saves. The compiler
writes the same records into our object files. So this tells for a function that is not the same yet whether variables are
missing or too many, and for each function whether its parameters are as many as ours.
"""
import collections, os, shutil, struct, sys, tempfile

import linkhell, matchwin, photex

Frame = collections.namedtuple('Frame', 'size locals params prolog saved exceptions base')


def frame(record):
    _, size, own, params, prolog, flags = struct.unpack('<3IH2B', record)
    return Frame(size, 4 * own, 4 * params, prolog, flags & 7, flags >> 3 & 1, flags >> 4 & 1)


def theirs(path):
    """{address: Frame} from the program's own list"""
    d = open(path, 'rb').read()
    pe, = struct.unpack_from('<I', d, 60)
    place, size = struct.unpack_from('<2I', d, pe + 24 + 96 + 8 * 6)
    image, = struct.unpack_from('<I', d, pe + 24 + 28)
    sections = [struct.unpack_from('<4I', d, pe + 24 + struct.unpack_from('<H', d, pe + 20)[0] + 40 * i + 8)
                for i in range(struct.unpack_from('<H', d, pe + 6)[0])]
    at = next(place - a + raw for _, a, n, raw in sections if a <= place < a + n)
    out = {}
    for i in range(size // 28):
        kind, n, _, raw = struct.unpack_from('<4I', d, at + 28 * i + 12)
        if kind == 3:
            for k in range(raw, raw + n, 16):
                out[image + struct.unpack_from('<I', d, k)[0]] = frame(d[k:k + 16])
    return out


def ours(path):
    """{name: Frame} from an object file"""
    d, out = open(path, 'rb').read(), {}
    o = matchwin.Object(d)
    for s, (data, relocs) in o.sections.items():
        if d[20 + 40 * (s - 1):][:8] == b'.debug$F':
            for place, symbol, _ in relocs:
                out[o.symbols[symbol][0]] = frame(data[place:place + 16])
    return out


def main():
    args = [a for a in sys.argv[1:] if a[0] != '-']
    photex.game = 'hellbender'
    program, work = matchwin.Program(), tempfile.mkdtemp()
    want = theirs(photex.exe_path())
    count = collections.Counter()
    mine = {line.split()[1] for line in open(photex.here('objects.txt')) if line[0] not in '# \n'}
    try:
        for n, path in linkhell.compile_files(work, program).items():
            if args and n not in args or n not in mine or n in ('video', 'joystick', 'texmap'):
                continue
            for name, have in sorted(ours(path).items(), key=lambda x: program.at.get(linkhell.plain(x[0]), 0)):
                a = program.at.get(linkhell.plain(name), program.at.get(name))
                if a not in want:
                    count['without a record there'] += 1
                    continue
                there = want[a]
                count['compared'] += 1
                other = [k for k in ('locals', 'params', 'saved', 'exceptions', 'base') if getattr(have, k) != getattr(there, k)]
                count['the same'] += not other
                for k in other:
                    count['other ' + k] += 1
                if other and ('-v' in sys.argv or 'params' in other):
                    print('%x %-10s %-40s %5d bytes (ours %d): %s' % (a, n, linkhell.plain(name), there.size, have.size, ', '.join(
                        '%s %d (ours %d)' % (k, getattr(there, k), getattr(have, k)) for k in other)))
    finally:
        shutil.rmtree(work)
    print('; '.join('%s: %d' % x for x in count.items()))


if __name__ == '__main__':
    main()
