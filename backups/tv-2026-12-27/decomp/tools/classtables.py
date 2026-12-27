#!/usr/bin/env python3
"""Compares the tables that a compiler makes for classes with the ones in the EXE: message maps and virtual functions.

usage: classtables.py [game] [-v]

matchwin.py compares code only, so a handler that a message map lacks, or a virtual function in another place of its
class, does not show there. A class's message map is found through its GetMessageMap, its table of virtual functions
through its name in symbols.txt.
"""
import glob
import os
import shutil
import struct
import sys
import tempfile

import matchwin
import photex


def symbol_data(o, symbol):
    """The section's data from the symbol on, up to the next symbol, and {place: name} of what is filled in"""
    name, value, section, _, _ = symbol
    data, relocs = o.sections[section]
    ends = [s[1] for s in o.symbols.values() if s[2] == section and s[1] > value] + [len(data)]
    return data[value:min(ends)], {at - value: o.symbols[k][0] for at, k, kind in relocs if value <= at < min(ends)}


def short(name):
    # a class without arrays of its objects has ??_E only as another name of ??_G
    return name[1:] if name[:1] == '_' else name.replace('??_E', '??_G')


def main():
    args = [a for a in sys.argv[1:] if a[0] != '-']
    photex.game = args[0] if args else 'hellbender'
    program = matchwin.Program()
    names, places = {}, {}
    for line in open(photex.here('symbols.txt')):
        w = line.split()
        if len(w) > 1 and line[0] != '#':
            names.setdefault(int(w[0], 16), set()).add(w[1])
            places[w[1]] = int(w[0], 16)
    work = tempfile.mkdtemp()
    source = os.path.join(photex.ROOT, 'src', photex.game)
    for f in glob.glob(source + '/*.cpp') + glob.glob(source + '/*.h'):
        shutil.copy(f, work)
    matchwin.compile_all(work)

    def word(at):
        return struct.unpack('<I', program.exe.read(at, 4))[0]
    same = other = 0
    for path in sorted(glob.glob(work + '/*.obj')):
        o, file = matchwin.Object(open(path, 'rb').read()), os.path.basename(path)[:-4]
        for symbol in list(o.symbols.values()):
            name, section = symbol[0], symbol[2]
            if section <= 0:
                continue
            entries = '_messageEntries@' in name
            if not entries and not name.startswith('??_7'):
                continue
            data, filled = symbol_data(o, symbol)
            said = []
            if entries:
                owner = name.split('@')[1]
                getter = next((a for n, a in places.items() if n.startswith('?GetMessageMap@%s@@' % owner)), None)
                if getter is None:
                    print('? %s %s: no GetMessageMap in symbols.txt' % (file, owner))
                    continue
                at = word(word(getter + 1) + 4)     # mov eax, map; the map's second word is the entries
                rows = [list(struct.unpack_from('<6I', data, k)) for k in range(0, len(data) - 23, 24)]
                theirs = []
                while True:
                    row = struct.unpack('<6I', program.exe.read(at + 24 * len(theirs), 24))
                    theirs.append(row)
                    if not row[4]:
                        break
                for k in range(max(len(rows), len(theirs))):
                    a = rows[k][:5] if k < len(rows) else None
                    b = list(theirs[k][:5]) if k < len(theirs) else None
                    if a and not a[4] and b and not b[4]:
                        break
                    na = short(filled.get(24 * k + 20, '')) if a else ''
                    nb = names.get(theirs[k][5], {'%x' % theirs[k][5]}) if b else set()
                    if a != b or na not in nb:
                        said.append('entry %d: ours %s %s, the EXE %s %s' % (k, a, na, b, ' '.join(sorted(nb))))
            else:
                at = places.get(name)
                if at is None:
                    continue
                for k in range(0, len(data) - 3, 4):
                    to = names.get(word(at + k), {'%x' % word(at + k)})
                    if short(filled.get(k, '')) not in to:
                        said.append('place %x: ours %s, the EXE %s' % (k, short(filled.get(k, '')), ' '.join(sorted(to))))
            if said:
                other += 1
                print('! %s %s' % (file, name))
                for s in said[:None if '-v' in sys.argv else 6]:
                    print('    ' + s)
            else:
                same += 1
    print('%d tables of classes are the same, %d are not' % (same, other))
    shutil.rmtree(work)


if __name__ == '__main__':
    main()
