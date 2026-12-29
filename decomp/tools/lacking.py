#!/usr/bin/env python3
"""Shows what of the program's code a function of ours lacks whatever the start numbers are: there its wording is wrong.

    python decomp/tools/lacking.py [fury3|furyedit|hellbender] [-n N] [--seed S] [--weak SHARE] FILE.c ...
    python decomp/tools/lacking.py [GAME] [-n N] [--seed S] [--orders] [--side] [--headers] [--try TEXT]... FILE.c:FUNCTION ...

A file is compiled at N random triples of start numbers (24; startnumbers.py says what they are) and each function compared
with the program's. What differs at some of them only is a tie between equal ways, what differs at all of them is not:
another order of statements, a value that has a variable of its own or none, another type. So put the source right until
nothing is lacking "always", then declare the variables in the order in which they are set, which decides many ties.

FILE.c alone lists its functions that are right at less than SHARE per cent of the numbers (20). FILE.c:FUNCTION is one
function (CPicture::load in C++; of several under one name CPicture::draw#2 is the second one). For each it says: at how many numbers it is right, the average logarithm of the
instructions that differ (log2 of 1 + their number, 0 if right: the measure for a function that is never right), the least
and the middle number of them, the same without registers, places on the stack and the order ("bag"), what is always lacking
with its address in the program, and the kinds of instruction that are always too few or too many.
--orders tries the function's declarations in other orders as well: as the variables are used, as they are set, and with the
    groups of one type changed over. Only for a function that begins with plain declarations.
--side shows the program's code beside ours at the best number, around the differences.
--headers tries it with the headers put in and unused declarations strewn between theirs. The order of two loads or of the
    sides of a comparison with two globals can hang on how far apart they are declared, which the start numbers do not
    change. What is no longer always lacking here hangs on the order of our headers, not on the function's wording.
--try TEXT compares another version of the whole FILE.c, which can lie anywhere, at the same numbers. For more at once import
    this file: setup(GAME), then compare(FILE, FUNCTION, [(title, text of the file)]).
It changes no file. Compiled in a folder of its own, at most 64 at once.
"""
import collections
import difflib
import glob
import math
import os
import random
import re
import shutil
import struct
import sys
import tempfile

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchwin  # noqa: E402
import meaning  # noqa: E402
import photex  # noqa: E402
import startnumbers  # noqa: E402

AT_ONCE = 64
REGISTER = re.compile(r'\b(e?[abcd]x|e?[sd]i|ebp|[abcd][lh])\b')
JUMP = re.compile(rb'\xff\x24[\x85\x8d\x95\x9d\xb5\xbd\xad]')              # through a table, which stands behind the function's code
DECLARATION = re.compile(r'^    ((?:const |unsigned |struct |static |volatile )*[A-Za-z_]\w*) ([^;{}]*);\n$')
Code = collections.namedtuple('Code', 'whole plain at')            # an instruction with and without its registers, its address
machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
program, where = None, {}


def setup(game):
    """To be called first: reads the program and finds the game's source, as matchwin.py does"""
    global program
    photex.game = game
    program = matchwin.Program()
    where.clear()
    for folder in matchwin.FOLDERS[game]:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.c*')):
            if folder + '/' + os.path.basename(f) not in matchwin.NOT_TAKEN.get(game, ()):
                where[os.path.basename(f)] = f


def read(path):
    with open(path, encoding='latin1') as f:
        return f.read()


def code_of(code, at=0):
    out = []
    for i in machine.disasm(bytes(code), at):
        s = '' if i.mnemonic[0] == 'j' else 'F' if i.mnemonic == 'call' and '[' not in i.op_str else i.op_str
        s = re.sub(r'0x[4-8][0-9a-f]{5}\b', 'A', s)
        s = re.sub(r'fs:\[\w+\]', 'fs:[0]', s)            # the compiler has a symbol for it, __except_list
        plain = REGISTER.sub('r', re.sub(r'\[(esp|ebp)( [+-] [^\]]*)?\]', '[S]', s))
        out.append(Code(i.mnemonic + ' ' + s, i.mnemonic + ' ' + plain, i.address))
    return out


def theirs(name):
    a = program.at[name]
    code = program.code[a - program.base:meaning.end(program, a) - program.base]
    tables = [struct.unpack_from('<I', code, m.end())[0] - a for m in JUMP.finditer(code) if m.end() + 4 <= len(code)]
    return code_of(code[:min([t for t in tables if 0 < t < len(code)] or [len(code)])], a)


def ours(code, relocs):
    code, end = bytearray(code.rstrip(b'\x90\xcc')), len(code)
    for at, _, _, value, more, relative in relocs:
        if not relative and at + 4 <= len(code):
            if JUMP.fullmatch(code[at - 3:at]):
                end = min(end, value + more)
            code[at:at + 4] = struct.pack('<I', 0x500000)
    return code_of(code[:end])


def blocks(x, y, k):
    return difflib.SequenceMatcher(None, [c[k] for c in x], [c[k] for c in y], False).get_matching_blocks()


def compiled(file, texts):
    """The object files of these versions of a file (None: does not compile), and what the compiler said"""
    out, said, end = [], '', os.path.splitext(file)[1]
    for start in range(0, len(texts), AT_ONCE):
        some, work = texts[start:start + AT_ONCE], tempfile.mkdtemp()
        try:
            folder = os.path.dirname(where[file])
            for h in glob.glob(os.path.join(folder, '*.h')):
                shutil.copy(h, work)
            if '#include "stdafx.h"' in some[0]:
                shutil.copy(os.path.join(folder, 'stdafx.cpp'), work)
            for i, text in enumerate(some):
                with open(os.path.join(work, 'v%d%s' % (i, end)), 'w', encoding='latin1') as f:
                    f.write(text)
            said += matchwin.compile_all(work, file)[1]
            for i in range(len(some)):
                obj = os.path.join(work, 'v%d.obj' % i)
                if os.path.exists(obj):
                    with open(obj, 'rb') as f:
                        out.append(matchwin.Object(f.read()))
                else:
                    out.append(None)
        finally:
            shutil.rmtree(work)
    return out, said


def is_it(name, function):
    """Whether a name of the compiler's is this function's. NAME#2 is the second of several under one name, in the file's order"""
    function, _, which = function.partition('#')
    if '::' in function:
        kind, own = function.split('::')
        own = {kind: '?0' + kind, '~' + kind: '?1' + kind}.get(own, own + '@' + kind)
        it = name.startswith('?' + own + '@')
    else:
        it = name == function or name.startswith('?' + function + '@@Y')
    if it and which:
        same = sorted((a, n) for n, a in program.at.items() if n.split('@@')[0] == name.split('@@')[0])
        return (program.at.get(name), name) == same[int(which) - 1]
    return it


class Result:
    """One function in one version of its file at all the numbers"""
    def __init__(self, name):
        self.name, self.codes, self.right, self.tries = name, [], 0, []

    def add(self, number, code, right):
        self.codes.append(code)
        self.tries.append(number)
        self.right += right

    def judge(self):
        x, always, few, many, self.apart, self.bags = theirs(self.name), None, None, None, [], []
        kinds = collections.Counter(c.plain for c in x)
        for y in self.codes:
            self.apart.append(max(len(x), len(y)) - sum(b.size for b in blocks(x, y, 0)))
            there = {i for a, _, n in blocks(x, y, 1) for i in range(a, a + n)}
            missing = set(range(len(x))) - there
            always = missing if always is None else always & missing
            other = collections.Counter(c.plain for c in y)
            a, b = kinds - other, other - kinds
            few, many = a if few is None else few & a, b if many is None else many & b
            self.bags.append(sum(a.values()) + sum(b.values()))
        self.always, self.few, self.many = [x[i] for i in sorted(always)], few, many
        n = len(self.codes)
        self.logarithm = sum(math.log2(1 + d) for d in self.apart) / n
        return self

    def line(self, title):
        n = len(self.codes)
        always = ' | '.join('%x %s' % (c.at, c.whole) for c in self.always[:8]) + (' ... %d' % len(self.always) if len(self.always) > 8 else '')
        kinds = ''.join('  %s: %s' % (t, ', '.join('%s%s' % (k, ' x%d' % v if v > 1 else '') for k, v in c.items()))
                        for t, c in (('too few', self.few), ('too many', self.many)) if c)
        return '%-26s right %3d of %d  log %.2f  apart %d, %d  bag %d, %d  always lacking: %s%s' % (
            title, self.right, n, self.logarithm, min(self.apart), sorted(self.apart)[n // 2],
            min(self.bags), sorted(self.bags)[n // 2], always or 'nothing', kinds)


def results(file, text, tries, wanted):
    """{name: Result} of the functions that wanted(name) takes, and the average number of the file's functions that are right"""
    out, right, (objects, said) = collections.OrderedDict(), 0, compiled(file, [matchwin.filled(text, *t) for t in tries])
    if None in objects:
        raise startnumbers.DoesNotCompile('\n'.join(s for s in said.split('\n') if 'error' in s)[:600])
    for t, o in zip(tries, objects):
        same = set(startnumbers.same(program, o))
        right += len(same)
        for name, code, relocs, _ in o.functions():
            if program.at.get(name) and wanted(name):
                out.setdefault(name, Result(name)).add(t, ours(code, relocs), name in same)
    return out, right / len(tries)


def numbers(count, seed):
    r = random.Random(seed)
    return [(r.randrange(256), r.randrange(32), r.randrange(256)) for _ in range(count)]


def compare(file, function, versions, count=24, seed=31, side=False):
    """Prints a line for each (title, text of the whole file); returns [(title, {name: Result})]"""
    tries, out = numbers(count, seed), []
    for title, text in versions:
        try:
            found, right = results(file, text, tries, lambda n: is_it(n, function))
        except startnumbers.DoesNotCompile as said:
            print('%-26s does not compile: %s' % (title, said), flush=True)
            continue
        for name, r in found.items():
            print(r.judge().line(title if len(found) == 1 else '%s %x' % (title, program.at[name])), ' file %.1f' % right, flush=True)
            if side:
                show(r)
        out.append((title, found))
    return out


def other_headers(file, text, seed):
    """The text with the headers of its own put in and unused declarations strewn between and into theirs: other distances between globals"""
    folder, seen = os.path.dirname(where[file]), set()

    def header(m):
        path = os.path.join(folder, m[1])
        if m[1] == 'stdafx.h' or not os.path.exists(path):
            return m[0]
        if m[1] in seen:
            return ''
        seen.add(m[1])
        return put(read(path)) + '\n'

    def put(t):
        return re.sub(r'(?m)^#include "([^"]+)"', header, t)
    r, lines = random.Random(seed), put(text).split('\n')
    places = [i for i, l in enumerate(lines) if re.match(r'extern (?!"C").*[;,]$', l)]
    for i in places:
        if r.random() < .2:
            lines[i] = ''.join('extern int headerFiller%d_%d; ' % (i, k) for k in range(r.randrange(1, 16))) + lines[i]
        elif '(' not in lines[i] and '/*' not in lines[i]:
            names = lines[i].split(', ')
            for j in range(1, len(names)):
                if r.random() < .1:
                    names[j] = ''.join('headerFiller%d_%d_%d, ' % (i, j, k) for k in range(r.randrange(1, 16))) + names[j]
            lines[i] = ', '.join(names)
    return '\n'.join(lines)


def with_other_headers(file, function, text, count, seed):
    """What is still always lacking when the globals are at other distances from each other in the headers"""
    merged = collections.OrderedDict()
    for k in range(12):
        found, _ = results(file, other_headers(file, text, seed + k), numbers(max(1, count // 12), seed + k), lambda n: is_it(n, function))
        for name, r in found.items():
            m = merged.setdefault(name, Result(name))
            m.codes += r.codes
            m.right += r.right
    for r in merged.values():
        print(r.judge().line('with other headers'), flush=True)


def show(result, around=4):
    k = result.apart.index(min(result.apart))
    x, y, rows = theirs(result.name), result.codes[k], []
    print('    at %d+%d+%d, %d apart' % (*result.tries[k], result.apart[k]))
    for kind, a, b, c, d in difflib.SequenceMatcher(None, [i.plain for i in x], [i.plain for i in y], False).get_opcodes():
        for i in range(max(b - a, d - c)):
            p, q = x[a + i] if a + i < b else None, y[c + i] if c + i < d else None
            rows.append((p, q, kind != 'equal' or p.whole != q.whole))
    last = -1
    for i, (p, q, differs) in enumerate(rows):
        if any(r[2] for r in rows[max(0, i - around):i + around + 1]):
            if i != last + 1:
                print('       ...')
            print('    %s %-52s%s' % ('*' if differs else ' ', '%x %s' % (p.at, p.whole) if p else '', q.whole if q else ''))
            last = i


def function_text(text, function):
    """The text of a function's definition, up to its closing brace. NAME#2 is the second of several under one name"""
    function, _, which = function.partition('#')
    found = re.findall(r'(?ms)^(?:[A-Za-z][^\n;{}]*\b)?' + re.escape(function) + r'\([^;{}]*\)[^;{}\n]*\n\{\n.*?^\}\n', text)
    if which and 0 < int(which) <= len(found):
        return found[int(which) - 1]
    if len(found) != 1:
        raise ValueError('%s is defined %d times' % (function, len(found)))
    return found[0]


def parted(declarators):
    out, depth, one = [], 0, ''
    for c in declarators:
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            out.append(one.strip())
            one = ''
        else:
            one += c
    return out + [one.strip()]


def orders(text):
    """[(title, text)] of a function with its first declarations in other orders. None if one of them sets a value"""
    lines = text.splitlines(True)
    top = lines.index('{\n') + 1
    end, items = top, []
    while DECLARATION.match(lines[end]):
        kind, names = DECLARATION.match(lines[end]).groups()
        if kind != 'return':
            for d in parted(names):
                name = re.match(r'[\s*(]*(\w+)', d)
                if not name:
                    return []
                items.append((kind, d, name[1]))
        end += 1
    if not items or any('=' in d or '(' in d or kind.startswith('static') for kind, d, _ in items):
        return []
    body = re.sub(r'(?s)"(?:\\.|[^"\\])*"|/\*.*?\*/', '', ''.join(lines[end:]))

    def used(name):
        m = re.search(r'\b%s\b' % name, body)
        return m.start() if m else len(body)

    def is_set(name):
        m = re.search(r'\b%s\s*(?:=[^=]|\[)|&%s\b' % (name, name), body)
        return m.start() if m else used(name)

    def made(some, together):
        s, now = '', None
        if together:
            kinds = list(dict.fromkeys(kind for kind, _, _ in (items if together == 'kept' else some)))
            some = sorted(some, key=lambda i: kinds.index(i[0]))
        for kind, d, _ in some:
            s += ', ' + d if kind == now else (';\n' if now else '') + '    %s %s' % (kind, d)
            now = kind
        return ''.join(lines[:top]) + s + ';\n' + ''.join(lines[end:])

    out = collections.OrderedDict()
    for title, key in ('as used', used), ('as set', is_set):
        some = sorted(items, key=lambda i: key(i[2]))
        out.setdefault(made(some, 'kept'), title + ', in types')
        out.setdefault(made(some, 'sorted'), title + ', types too')
        out.setdefault(made(some, ''), title)
    group = lines[top:end]
    out.setdefault(''.join(lines[:top] + group[::-1] + lines[end:]), 'groups turned round')
    for k in range(1, min(len(group), 4)):
        out.setdefault(''.join(lines[:top] + group[k:] + group[:k] + lines[end:]), 'from group %d on' % (k + 1))
    out.pop(text, None)
    return [(title, t) for t, title in out.items()]


def main():
    args, options, tried = sys.argv[1:], {'-n': 24, '--seed': 31, '--weak': 20}, []
    game = args.pop(0) if args and args[0] in matchwin.FOLDERS else 'fury3'
    for o in list(options) + ['--try']:
        while o in args:
            k = args.index(o)
            if o == '--try':
                tried.append((os.path.basename(args[k + 1]), read(args[k + 1])))
            else:
                options[o] = int(args[k + 1])
            del args[k:k + 2]
    flags = {o for o in args if o in ('--orders', '--side', '--headers')}
    files = [a for a in args if a not in flags]
    if not files or any(f[0] == '-' for f in files):
        sys.exit(__doc__)
    setup(game)
    for f in files:
        file, _, function = os.path.basename(f).partition(':')
        text = read(where[file])
        if function:
            versions = [('as it is', text)] + tried
            if '--orders' in flags:
                own = function_text(text, function)
                versions += [(title, text.replace(own, t)) for title, t in orders(own)]
            print('%s %s' % (file, function))
            compare(file, function, versions, options['-n'], options['--seed'], '--side' in flags)
            if '--headers' in flags:
                with_other_headers(file, function, text, options['-n'], options['--seed'])
            continue
        found, right = results(file, text, numbers(options['-n'], options['--seed']), lambda n: True)
        print('%s: %d functions with an address, %.1f right on average' % (file, len(found), right))
        for name, r in found.items():
            if 100 * r.right < options['--weak'] * len(r.codes):
                print('  %x ' % program.at[name] + r.judge().line(name), flush=True)


if __name__ == '__main__':
    main()
