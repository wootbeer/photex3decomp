#!/usr/bin/env python3
"""Looks for real errors in the functions that are not the same yet.   meaning.py [hellbender|fury3|furyedit] [-s] [-c] [FILE ...]

Most of what differs in such a function is only the choice of registers. This leaves registers and order out and compares what
a function does: the functions that it calls, its constants, the borders of its comparisons and whether they are signed, the tests
of floating point numbers (a minimum for a maximum), multiplications, divisions, shifts, and the variables that it names.

It also says where a jump, or a case of a switch, goes to another place than ours: two checks one inside the other compile to the
same instructions as two checks one after the other, only the jump is longer.

And it follows both codes at the same time, from question to question (paths.py). "from ADDRESS" says what the program does between
that place and the next branch, and what ours does there: the calls with their arguments, what is stored where, what is asked. A
constant, an offset or a call on the wrong path shows there. A name with ? is a value that is not known.

What it prints is a place to look at, not a proof: the compiler may share the end of two calls, or put a small function in place.
A function without a line here may still be wrong, for example in the order of its operands.  -s: also the names of variables, and
of the functions that could not be followed on every path.
-c: also follows the functions that are the same, where nothing may be told apart.
"""
import bisect, collections, difflib, glob, os, re, shutil, struct, sys, tempfile

import capstone

import linkhell, linkwin, matchwin, paths, photex

GAMES = 'hellbender', 'fury3', 'furyedit'
UNSIGNED, SIGNED = {'jb', 'jae', 'ja', 'jbe'}, {'jl', 'jge', 'jg', 'jle'}
CLEANS_UP = re.compile(rb'\x8b[\x4d\x8d]|\x8d[\x4d\x8d]|\x8b\x45.\x50|\xb8....\xe9|\x8b\x65', re.S)
machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
NO_NUMBER = collections.namedtuple('Instruction', 'mnemonic op_str')('mov', '')


def end(p, a):
    """Where the function at this address ends, with the pieces that clean up after exceptions"""
    i = bisect.bisect(p.starts, a)
    while i < len(p.starts) - 1 and (p.starts[i] % 16 or CLEANS_UP.match(p.code, p.starts[i] - p.base)):
        i += 1
    b = p.starts[i]
    library = [v for v, n in photex.table('objects.txt').items() if n == 'library' and a < v < b]        # it is no function's rest
    b = library[0] if library else b
    return next((k for k in range(a + 1, b) if matchwin.FILLER.match(p.code, k - p.base).end() >= b - p.base), b)


def what_is(data, op):
    """A text or a floating point number, from the bytes at its place and the instruction that uses it"""
    if op.mnemonic[0] == 'f':
        size = 8 if 'qword' in op.op_str else 4 if 'dword' in op.op_str else 0
        return 'number %.9g' % struct.unpack('<d' if size == 8 else '<f', data[:size])[0] if size and len(data) >= size else None
    text = data.split(b'\0', 1)[0]
    return 'text %r' % text.decode('latin1')[:60] if text and all(32 <= c < 127 or c in (9, 10, 13) for c in text) else None


def described(code, base, names, calls, data):
    """What a piece of code does, counted. names: {offset of an address: what is there}, calls: the same for calls,
    data(offset, instruction): the bytes at that address if it is a constant"""
    out, last = collections.Counter(), None
    tables = sorted(k for k, n in names.items() if n is None and (k + 4 in names or k - 4 in names))
    for i in machine.disasm(code[:tables[0]] if tables else code, base):
        m, at = i.mnemonic, i.address - base
        there = [k for k in range(at, at + i.size) if k in names]
        number = re.search(r'(?:^|, )(-?(?:0x[0-9a-f]+|\d+))$', i.op_str)
        number = int(number[1], 0) if number and not (there and there[-1] == at + i.size - 4) else None
        for k in there:
            some = data(k, i) and what_is(data(k, i), i)
            if some:
                out[some] += 1
            elif names[k]:
                out['variable ' + names[k]] = 1
        if m == 'call':
            who = next((calls[k] for k in range(at, at + i.size) if k in calls), None)
            slot = re.search(r'\[e.. \+ (\w+)\]', i.op_str)
            if (who or slot) and who != 'itself':
                out['call ' + (who.replace('_imp_', '').strip('_').split('@')[0] if who else 'virtual ' + slot[1])] += 1
        elif m == 'test' and i.op_str.startswith('ah, '):
            out['float test ' + i.op_str[4:]] += 1
        elif m in ('imul', 'mul', 'idiv', 'div', 'movsx'):
            out[m] += 1
        elif m in ('sar', 'shr'):
            out['%s %s' % (m, 'n' if number is None else number)] += 1
        elif re.match('f(add|sub|mul|div|sqrt|sin|cos|patan)', m):
            out[re.sub('(r?p|r)$', '', m)] += 1
        if m == 'cmp':
            last = 'other' if number is None else number
        elif m[0] == 'j' and m != 'jmp' and last is not None:
            kind = 'unsigned' if m in UNSIGNED else 'signed' if m in SIGNED else 'equal'
            # "Above 4" and "at least 5" have the same border
            out['compare %s %s' % (kind, last if last == 'other' else last + (m in ('jg', 'jle', 'ja', 'jbe')))] += 1
        elif m in ('test', 'add', 'sub', 'and', 'or', 'xor', 'neg', 'inc', 'dec'):
            last = None
        if number is not None and (m == 'push' or m in ('mov', 'and', 'or', 'xor') and abs(number) > 2):
            out['%s %d' % ('push' if m == 'push' else 'constant', number)] += 1
    return out


def ours(p, o, code, relocs):
    names, calls = {}, {}
    for at, n, section, value, add, relative in relocs:
        if section < 0:
            continue
        name = re.sub('^sub_', '', linkhell.plain(n))
        if relative:
            calls[at] = name
        elif name in p.at:
            names[at] = '%x' % (p.at[name] + add)
            calls[at] = name
        else:
            names[at] = None if n.startswith(('$L', '$S')) and not n.startswith('$SG') else ''
            calls[at] = name
    return names, calls


def theirs(p, a, b, called):
    names, calls = {}, {}
    for at, v in p.exe.fixups.items():
        if a <= at < b:
            names[at - a] = None if a <= v < b else '%x' % v
            calls[at - a] = p.exe.imports.get(v, called.get(v, '%x' % v))
    code = p.code[a - p.base:b - p.base]
    for i in machine.disasm(code, a):
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            v = int(i.op_str, 16)
            v = p.jumps.get(v, v)
            # A piece of its own that cleans up is called too
            calls[i.address - a + 1] = 'itself' if a < v < b else called.get(v, '%x' % v)
    return code, names, calls


def shape(code, base, names):
    """[(address, the instruction without registers, addresses and places in the frame, where it jumps to)], and the switches' tables"""
    tables = sorted(k for k, n in names.items() if n is None and (k + 4 in names or k - 4 in names))
    out = []
    for i in machine.disasm(code[:tables[0]] if tables else code, base):
        to = int(i.op_str, 16) - base if i.mnemonic[0] == 'j' and i.op_str.startswith('0x') else None
        text = re.sub(r'\be?[abcd][xlh]\b|\be?(?:si|di|bp)\b', 'r', re.sub(r'\[esp[^]]*\]', '[s]', '' if to is not None else i.op_str))
        if any(k in names for k in range(i.address - base, i.address - base + i.size)):
            text = re.sub(r'0x[0-9a-f]+', 'a', text)
        out.append((i.address - base, i.mnemonic + ' ' + text, to))
    return out, tables


def elsewhere(have, there, base):
    """Jumps that go to another place than ours, as text. have and there: (shape, {offset of a table's entry: where it goes})"""
    (a, cases), (b, others) = have, there
    pairs = {}
    for i, j, n in difflib.SequenceMatcher(None, [x[1] for x in a], [x[1] for x in b], autojunk=False).get_matching_blocks():
        pairs.update((i + k, j + k) for k in range(n))
    if len(pairs) < 0.8 * max(len(a), len(b)):
        return []
    at_a, at_b, out = {x[0]: i for i, x in enumerate(a)}, {x[0]: i for i, x in enumerate(b)}, []

    def other(u, v):
        return at_a.get(u) in pairs and v in at_b and pairs[at_a[u]] != at_b[v]
    for i, j in pairs.items():
        if a[i][2] is not None and b[j][2] is not None and other(a[i][2], b[j][2]):
            out.append('jump at %x to %x, ours to %x' % (base + b[j][0], base + b[j][2], base + b[pairs[at_a[a[i][2]]]][0]))
    if len(cases) != len(others):
        out.append('%d places in tables of cases, ours %d' % (len(others), len(cases)))
    else:
        for k, (u, v) in enumerate(zip([cases[x] for x in sorted(cases)], [others[x] for x in sorted(others)])):
            if other(u, v):
                out.append('case %d of the tables to %x, ours to %x' % (k, base + v, base + b[pairs[at_a[u]]][0]))
    return out


def takes_away(p, a, known={}):
    """How many bytes of parameters a function of the program takes from the stack itself, None if it doesn't end here"""
    if a not in known:
        known[a] = None
        for i in machine.disasm(p.code[a - p.base:a - p.base + 20000], a):
            if i.mnemonic == 'ret':
                known[a] = int(i.op_str or '0', 0)
                break
    return known[a]


def without_result(known={}):
    """The names of the functions that the source says are void"""
    if photex.game not in known:
        known[photex.game] = {n for folder in (photex.game, *matchwin.FOLDERS.get(photex.game, ()))
                              for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.[ch]*'))
                              for n in re.findall(r'\bvoid\s+(?:__\w+\s+)?((?:\w+::)?\w+)\(', open(f, encoding='latin1').read())}
    return known[photex.game]


def follow(p, o, code, relocs, section, a, b, imports):
    """What is different on the way through our function and the program's at a, see paths.py: [(address, program's, ours)],
    and whether all paths could be followed to their ends and are the same"""
    slots = {n: v for v, n in p.exe.imports.items()}
    names, _ = ours(p, o, code, relocs)

    def import_of(at):
        n = p.exe.imports.get(at)
        return n and (n, imports.get(n))

    def constant(at, size):
        if at[1]:
            return at[1][0][0][1] if len(at[1]) == 1 and at[1][0][0][0] == 'constant' else None
        start, data = p.exe.sections['.rdata'][:2]
        k = at[0] - start
        return data[k:k + size] if 0 <= k <= len(data) - size and at[0] not in p.name else None

    def known_as(name):
        return p.name.get(int(name, 16)) if re.match('[0-9a-f]{6}$', name or '') else None

    # ours
    places, entries, who = {}, {}, {}
    for k, n, sec, value, add, relative in relocs:
        name = re.sub('^sub_', '', linkhell.plain(n))
        if relative:
            v = p.at.get(name) or p.at.get(n)               # the C library's have their _ in symbols.txt
            who[k] = ('%x' % v if v else None, takes_away(p, v) if v else None)
            continue
        if sec < 0:
            continue
        if n.startswith('__imp_'):
            bare = n[len('__imp__'):].split('@')[0]
            v = slots.get(bare)
            places[k] = paths.plain(v + add) if v else paths.UNKNOWN
        elif sec == section and names.get(k, '') is None:
            places[k], entries[k] = (value + add, ((paths.CODE, 1),)), value + add
        elif name in p.at or n in p.at:
            places[k] = paths.plain((p.at.get(name) or p.at[n]) + add)
        elif sec in o.sections and re.match(r'\$SG|\$T|_*real|\?\?_C@', n):
            some = o.sections[sec][0][value + add:][:200]
            words = what_is(some, NO_NUMBER) if n[:3] in ('$SG', '??_') else None
            # An empty text may be any place that has a 0
            places[k] = paths.thing('constant', words or some[:8]) if words or n[:3] not in ('$SG', '??_') else paths.UNKNOWN
        else:
            places[k] = paths.UNKNOWN
        if not places[k][1] and places[k][0] in p.exe.imports:
            who[k] = import_of(places[k][0])
    # the same table as shape's
    tables = sorted(k for k, n in names.items() if n is None and (k + 4 in names or k - 4 in names))
    one = paths.Side(code, places, {k: v for k, v in entries.items() if tables and k >= tables[0]}, tables,
                     lambda k: (import_of(k[1]) if isinstance(k, tuple) else who.get(k)) or (None, None),
                     who.__contains__, constant, known_as)
    # the program's
    part, others, _ = theirs(p, a, b, {})
    there, its = {}, {}
    for k, n in others.items():
        v = p.exe.fixups[k + a]
        v = p.jumps.get(v, v)
        there[k] = (v - a, ((paths.CODE, 1),)) if n is None else paths.plain(v)
        if n is not None and v not in p.exe.imports and v not in p.name:
            try:
                words = what_is(p.exe.read(v, 200), NO_NUMBER) if p.exe.sections['.data'][0] <= v else None
            except (KeyError, ValueError, StopIteration, IndexError):
                words = None
            if words and len(words) > 7:
                there[k] = paths.thing('constant', words, v)
    for i in machine.disasm(part, a):
        if i.mnemonic in ('call', 'jmp') and i.op_str.startswith('0x'):
            v = int(i.op_str, 16)
            v = p.jumps.get(v, v)
            its[i.address - a + 1] = ('itself', None) if a < v < b else ('%x' % v if v in p.name else None, takes_away(p, v))
    more = sorted(k for k, n in others.items() if n is None and (k + 4 in others or k - 4 in others))
    two = paths.Side(part, there, {k: p.exe.fixups[k + a] - a for k in more}, more,
                     lambda k: (import_of(k[1]) if isinstance(k, tuple) else its.get(k)
                                or k in there and not there[k][1] and import_of(there[k][0])) or (None, None),
                     lambda k: its.get(k, ('itself',))[0] != 'itself', constant, known_as)
    # blocks that look the same
    x, y = shape(code, 0, names)[0], shape(part, a, others)[0]
    starts = [{i[2] for i in z if i[2] is not None} | {k[0] for j, k in zip(z, z[1:]) if j[2] is not None} for z in (x, y)]
    seeds = [(x[i + k][0], y[j + k][0]) for i, j, n in difflib.SequenceMatcher(
        None, [z[1] for z in x], [z[1] for z in y], autojunk=False).get_matching_blocks() if n > 3 for k in range(n)
        if x[i + k][0] in starts[0] and y[j + k][0] in starts[1]]

    def shown(v):
        if isinstance(v, str):
            v = int(v, 16) if re.match('[0-9a-f]{6}$', v) else v
        return v if isinstance(v, str) else p.exe.imports.get(v) or p.name.get(v)
    out, whole = paths.compare(one, two, shown, seeds, p.name.get(a) not in without_result())
    return [(a + y, its, own) for y, its, own in out], whole


def compile_files(work, p):
    """{name: path of its object file}"""
    if photex.game == 'hellbender':
        linkhell.complete = lambda here, program: None        # what only the link needs moves some functions
        return linkhell.compile_files(work, p)
    later, out = set(), {}
    for folder in reversed(matchwin.FOLDERS[photex.game]):
        here = os.path.join(work, folder)
        os.mkdir(here)
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.[ch]')):
            if os.path.basename(f) not in later or f.endswith('.h'):
                shutil.copy(f, here)
        for f, n in matchwin.start_numbers().items():
            if any(n) and os.path.exists(os.path.join(here, f)):
                text = open(os.path.join(here, f)).read()
                open(os.path.join(here, f), 'w').write(matchwin.filled(text, *n))
        later |= {os.path.basename(f) for f in glob.glob(here + '/*.c')}
        matchwin.compile_all(here)
        for f in glob.glob(here + '/*.obj'):
            out.setdefault(os.path.basename(f)[:-4], f)
    return out


def constant(p, k, op):
    """The bytes that the address in the code at k refers to, if they are a text or a number that has no name: numbers are
    in .rdata, texts in .data"""
    v = p.exe.fixups[k]
    start, data = p.exe.sections['.rdata'][:2] if op.mnemonic[0] == 'f' else p.exe.sections['.data'][:2]
    if v in p.exe.imports or v in p.named or not start <= v < start + len(data):
        return None
    if op.mnemonic[0] != 'f' and any(o.type == capstone.x86.X86_OP_MEM and o.mem.index for o in op.operands):   # an array less some places
        return None
    try:
        return p.exe.read(v, 200)
    except (KeyError, ValueError, StopIteration, IndexError):
        return None


def main():
    args = [a for a in sys.argv[1:] if a[0] != '-']
    photex.game = args.pop(0) if args and args[0] in GAMES else 'hellbender'
    p, work = matchwin.Program(), tempfile.mkdtemp()
    called = {a: n for n, a in p.at.items()}
    p.name, p.named = called, set(called)
    p.jumps = linkwin.thunks(p.exe) if photex.game == 'fury3' else {}        # linked incrementally: calls go to a table of jumps
    mine = {line.split()[1] for line in open(photex.here('objects.txt')) if line[0] not in '# \n'} | {'globals'}
    looked = found = wrong = 0
    partly = []
    try:
        paths_of = compile_files(work, p)
        objects = {n: matchwin.Object(open(path, 'rb').read()) for n, path in paths_of.items()}
        takes = {m[1]: int(m[2]) for path in paths_of.values() for s in linkhell.symbols(path)
                 for m in [re.match(r'__imp__(\w+)@(\d+)$', s[0])] if m}             # what the functions of Windows take away
        for n, o in objects.items():
            if args and n not in args or n not in mine:
                continue
            for name, code, relocs, section in o.functions():
                a = p.at.get(name)
                if a is None:
                    continue
                code, b = code.rstrip(b'\x90\xcc'), end(p, a)
                words = p.compare(a, code, relocs, o, section) if p.ends(a, len(code)) else None
                b = a + len(code) if words is not None else b
                if words is not None:
                    if '-c' in sys.argv and not any(w[2] for w in words) and follow(p, o, code, relocs, section, a, b, takes)[0]:
                        wrong += 1
                        print('%x %-10s %s is the same, but not on the way through' % (a, n, name))
                    continue
                looked += 1
                values = {x[0]: o.sections[x[2]][0][x[3] + x[4]:][:200] for x in relocs
                          if x[2] in o.sections and not x[5] and re.match(r'\$SG|\$T|_*real|\?\?_C@', x[1])}
                names, calls = ours(p, o, code, relocs)
                have = described(code, 0, names, calls, lambda k, op: values.get(k))
                part, others, who = theirs(p, a, b, called)
                there = described(part, a, others, who, lambda k, op: constant(p, k + a, op))
                lines = []
                for x, y in ((have, there), (there, have)):
                    more = {k: v for k, v in (x - y).items() if '-s' in sys.argv or not k.startswith('variable')}
                    lines.append('; '.join('%s%s' % (k, ' x%d' % v if v > 1 else '') for k, v in sorted(more.items())))
                cases = {x[0]: x[3] + x[4] for x in relocs if names.get(x[0], '') is None and x[2] == section}
                (one, tables), (two, more) = shape(code, 0, names), shape(part, a, others)
                jumps = elsewhere((one, {k: v for k, v in cases.items() if tables and k >= tables[0]}),
                                  (two, {k: p.exe.fixups[k + a] - a for k in more}), a)
                way, whole = follow(p, o, code, relocs, section, a, b, takes)
                if not whole and not way:
                    partly.append(name)
                jumps = [] if whole else jumps                                  # only another order of the blocks
                if any(lines) or jumps or way:
                    found += 1
                    print('%x %-10s %s\n    only ours:          %s\n    only the program\'s: %s' % (a, n, name, *lines))
                    if jumps:
                        print('    ' + '; '.join(jumps[:12]) + (' and %d more' % (len(jumps) - 12) if len(jumps) > 12 else ''))
                    for at, its, own in way[:8]:
                        print('    from %x the program: %s\n                    ours: %s' % (at, its[:300], own[:300]))
                    if len(way) > 8:
                        print('    and %d more places' % (len(way) - 8))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('%d functions are not the same; %d of them differ in more than registers and order' % (looked, found))
    print('%d of them could not be followed on every path%s' % (len(partly), ': ' + ' '.join(sorted(partly)) if '-s' in sys.argv else ''))
    if '-c' in sys.argv:
        print('%d functions that are the same are told apart: each is an error of paths.py' % wrong)


if __name__ == '__main__':
    main()
