"""Says which of several wordings of a function is nearest to the original, for functions that are never quite the same.

    python decomp/tools/nearer.py GAME[,GAME...] FILE.c FUNCTION [--base COMMIT] [--try OLD NEW]... [--rules [ROUNDS]] [--orders N] [-n N] [--seed S] [-d] [-t]

A function that is not the same tells little by one compilation: its registers hang on the numbers of the compiler's
symbols, and those are chance (docs/FURY3.md). So every wording is compiled in its whole file at the same N start numbers,
drawn at random (24, or -n), and each time its instructions are compared with the original's: as many as are not in the
longest sequence that both have are the difference d; names, addresses and the targets of jumps do not count. The measure is
the mean of log(1 + d), so that 2 against 4 weighs as much as 20 against 40, added up over the games. Lower is nearer.

Compared are the source as it is, a control with one variable more that nothing uses, and
  --base COMMIT    the folder's files as they are in that commit, headers too: is what I have changed since nearer?
  --try OLD NEW    the function with one text in the place of another. OLD must be there in every game; may be repeated
  --rules [ROUNDS] what can be written by rule: a call, an argument, a bracket or half a sum in a variable, a statement in two,
                   the operands of a sum turned, neighbours exchanged, a declaration moved, a variable taken out. The four best are tried again with
                   other start numbers, the best is kept for the next round
  --orders N       the source as it is, at N random orders of the variables that its headers declare `extern` in lists, and of the
                   file's own that stand in lists, each at a start number of its own. Right at some of them means: the wording is right, and only the headers' order is not the
                   original's, or a filler. No wording is worth looking for then. Right at none says less;
                   then follows what differs at every order: instructions (registers and places on the stack left out) that
                   ours always lacks (+) or always has too many (-), and at how many orders there are none such at all; and which of the original's
                   instructions, now with their registers, are in their place at almost no order
-d shows where the best try of the source as it is differs from the original.
-t shows of each wording how many instructions are other *text*: with registers and places on the stack left out, at the middle
   and at the nearest number, and the original's code beside ours at the nearest. 0 there means that the wording has all of
   the original's instructions in its order, so what is left is a tie of registers.

GAME is fury3, furyedit or hellbender (C++ too; a method is Class::name). The two editions of one source are best judged
together: fury3,furyedit. Take only what is nearer in every game by clearly more than the control and than the error after
the +-, and what makes the file's other functions no worse (the last number: how many functions of the file are the same
on average). Terminal Velocity is the witness: write the same there and `match.py src/tv/FILE.c` must still find it the same.
Any wording that brings one variable more does what the control does: that is chance, not a find.
"""
import collections
import concurrent.futures
import difflib
import glob
import io
import math
import os
import random
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchwin  # noqa: E402
import photex  # noqa: E402
import startnumbers  # noqa: E402

DECODER = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
AT_ONCE = 32
program = None


# The measure

def instructions(code, places=()):
    """The code's instructions as texts without addresses. places: where the linker fills in"""
    code = bytearray(code)
    for at in places:
        code[at:at + 4] = b'\0\0\x45\0'
    out = []
    for i in DECODER.disasm(bytes(code), 0):
        if i.mnemonic[0] == 'j' or i.mnemonic == 'call' and i.op_str.startswith('0x'):
            out.append(i.mnemonic)
        else:
            out.append(i.mnemonic + ' ' + re.sub(r'0x[4-9a-f][0-9a-f]{5}\b', 'M', i.op_str))
    return out


def tables(code, relocs, section):
    """How many bytes at the end are a switch's tables of addresses"""
    own = {r[0] for r in relocs if r[2] == section and not r[5]}
    table = [at for at in own if at + 4 in own or at - 4 in own]
    return len(code) - min(table) if table else 0


def original(name, length, tail):
    """The original's instructions, for ours of this length with so many bytes of tables at the end"""
    a = program.at[name]
    end = min([s for s in program.starts if s > a] + [s for s in program.at.values() if s > a] or [a + length])
    code = program.code[a - program.base:end - program.base]
    if len(code) > length + 64:             # the next one is not known, or nothing calls it
        code = code[:length + 64]
        for m in re.finditer(rb'\xc3|\xc2..', code, re.S):
            k = m.end()
            if k > length - 64 and (a + k) % 16 and matchwin.FILLER.fullmatch(code, k, k + -(a + k) % 16):
                code = code[:k]
                break
    # without what fills the room up to the next function
    code = code.rstrip(b'\xcc\x90')
    k = next((k for k in range(max(0, len(code) - 15), len(code)) if matchwin.FILLER.fullmatch(code, k)), len(code))
    return instructions(code[:k - tail])


def compared(name, code, relocs, section, good):
    """(difference, our instructions, the original's)"""
    code = code.rstrip(b'\xcc\x90')
    tail = tables(code, relocs, section)
    ours = instructions(code[:len(code) - tail], [r[0] for r in relocs if r[0] < len(code) - tail])
    theirs = original(name, len(code), tail)
    return 0 if name in good else difference(ours, theirs), ours, theirs


def difference(ours, theirs):
    same = difflib.SequenceMatcher(None, ours, theirs, False).get_matching_blocks()
    return max(len(ours), len(theirs)) - sum(m.size for m in same)


def one_folder(job):
    """[(difference, our instructions, the original's, how many functions of the file are the same, is this one?)] for each start"""
    folder, file, text, starts, symbol = job
    work, out, end = tempfile.mkdtemp(), [], os.path.splitext(file)[1]
    try:
        for h in glob.glob(os.path.join(folder, '*.h')):
            shutil.copy(h, work)
        if end == '.cpp' and '#include "stdafx.h"' in text:
            shutil.copy(os.path.join(folder, 'stdafx.cpp'), work)
        for i, start in enumerate(starts):
            with open(os.path.join(work, 'v%d%s' % (i, end)), 'w', encoding='latin1') as f:
                f.write(matchwin.filled(text, *start))
        said = matchwin.compile_all(work, file)[1]
        for i in range(len(starts)):
            obj = os.path.join(work, 'v%d.obj' % i)
            if not os.path.exists(obj):
                return said
            with open(obj, 'rb') as f:
                o = matchwin.Object(f.read())
            good = set(startnumbers.same(program, o))
            for name, code, relocs, section in o.functions():
                if name == symbol:
                    out.append((*compared(name, code, relocs, section, good), len(good), name in good))
                    break
        return out
    finally:
        shutil.rmtree(work)


class Measure:
    """Of one wording in one game"""
    def __init__(self, tries):
        self.tries = tries
        logs = [math.log1p(t[0]) for t in tries]
        n = len(logs)
        self.mean = sum(logs) / n
        self.error = sum((x - self.mean) ** 2 for x in logs) / max(1, n - 1) / n       # squared
        self.right, self.least = sum(t[4] for t in tries), min(t[0] for t in tries)
        self.file = sum(t[3] for t in tries) / n

    def __str__(self):
        return '%.2f (%d of %d the same, least %d, file %.2f)' % (self.mean, self.right, len(self.tries), self.least, self.file)


def measure(games, file, function, wordings, n, seed):
    """{wording: {game: Measure}} for {wording: {game: (folder, text)}}; those that do not compile are missing"""
    global program
    out = collections.OrderedDict((w, {}) for w in wordings)
    for game in games:
        photex.game = game
        program = matchwin.Program()
        symbol = symbol_of(function)
        dice = random.Random(seed)
        starts = [(dice.randrange(256), dice.randrange(32), dice.randrange(256)) for _ in range(n)]
        parts = [starts[i:i + AT_ONCE] for i in range(0, n, AT_ONCE)]
        jobs = [(w, (*wordings[w][game], part)) for w in wordings if game in wordings[w] for part in parts]
        found = collections.defaultdict(list)
        # the children inherit the program and the game
        with concurrent.futures.ProcessPoolExecutor(int(os.environ.get('W', os.cpu_count() or 1))) as pool:
            work = [(folder, file, text, part, symbol) for _, (folder, text, part) in jobs]
            for (w, _), r in zip(jobs, pool.map(one_folder, work)):
                if isinstance(r, str):
                    if w in ('as it is', 'base'):
                        sys.exit('%s does not compile:\n%s' % (w, r))
                    found[w] = None
                elif found[w] is not None:
                    found[w] += r
        for w, tries in found.items():
            if tries:
                out[w][game] = Measure(tries)
    return collections.OrderedDict((w, m) for w, m in out.items() if len(m) == len(games))


LIST = re.compile(r'(?ms)^extern ((?:unsigned |volatile )*\w+) ([^;()]*,[^;()]*);\n')


def another_order(text, dice, lists=LIST, form='extern %s %s;\n'):
    """A header's text with the variables of each `extern` list in an order by chance"""
    def one(m):
        names = commas(m[2])
        dice.shuffle(names)
        return form % (m[1], ', '.join(names))
    return lists.sub(one, text)


OWN = re.compile(r'(?ms)^((?:static |unsigned )*(?:int|char|short|float|double|[A-Z][A-Z0-9]+)) ([^;()"\']*,[^;()"\']*);\n')
MIRROR = {'jl': 'jg', 'jle': 'jge', 'jb': 'ja', 'jbe': 'jae'}


def bare(instructions):
    """How often each instruction is there, without registers, places on the stack and the side of a comparison"""
    out = collections.Counter()
    for i in instructions:
        name, _, rest = i.partition(' ')
        rest = re.sub(r'\b(e?[abcd]x|e?[sd]i|e?bp|[abcd][lh])\b', 'r', re.sub(r'\[esp[^\]]*\]', '[stack]', rest))
        if name in ('cmp', 'test'):
            rest = ', '.join(sorted(rest.split(', ')))
        out[(MIRROR.get(name, name) + ' ' + rest).strip()] += 1
    return out


def one_order(job):
    """[(difference, is it the same?, what is missing, what is too much, the original's instructions that ours has in their
    place, all of the original's)] with an order and a start number for each of the seeds"""
    folder, file, text, seeds, symbol = job
    work, out, end = tempfile.mkdtemp(), [], os.path.splitext(file)[1]
    try:
        if end == '.cpp' and '#include "stdafx.h"' in text:
            sys.exit('--orders is not for files with a precompiled header')
        headers = {}
        for h in glob.glob(os.path.join(folder, '*.h')):
            with open(h, encoding='latin1') as f:
                headers[os.path.basename(h)] = f.read()
        # those that have a list, or include one that has
        some = {h for h, x in headers.items() if LIST.search(x)}
        while True:
            more = {h for h, x in headers.items() if h not in some and any('"%s"' % s in x for s in some)}
            if not more:
                break
            some |= more
        for h in headers.keys() - some:
            shutil.copy(os.path.join(folder, h), work)
        for i, seed in enumerate(seeds):
            dice = random.Random(seed)

            def own(x):
                return re.sub(r'#include "(\w+\.h)"', lambda m: '#include "h%d%s"' % (i, m[1]) if m[1] in some else m[0], x)

            for h in sorted(some):
                with open(os.path.join(work, 'h%d%s' % (i, h)), 'w', encoding='latin1') as f:
                    f.write(own(another_order(headers[h], dice)))
            mixed = another_order(text, dice, OWN, '%s %s;\n')
            with open(os.path.join(work, 'v%d%s' % (i, end)), 'w', encoding='latin1') as f:
                f.write(own(matchwin.filled(mixed, dice.randrange(256), dice.randrange(32), dice.randrange(256))))
        said = matchwin.compile_all(work, file)[1]
        for i in range(len(seeds)):
            obj = os.path.join(work, 'v%d.obj' % i)
            if not os.path.exists(obj):
                return said
            with open(obj, 'rb') as f:
                o = matchwin.Object(f.read())
            good = set(startnumbers.same(program, o))
            for name, code, relocs, section in o.functions():
                if name == symbol:
                    d, ours, theirs = compared(name, code, relocs, section, good)
                    there = {b.b + k for b in difflib.SequenceMatcher(None, ours, theirs, False).get_matching_blocks()
                             for k in range(b.size)}
                    out.append((d, name in good, bare(theirs) - bare(ours), bare(ours) - bare(theirs), there, theirs))
                    break
        return out
    finally:
        shutil.rmtree(work)


def orders(games, file, function, wordings, n, seed):
    global program
    for game in games:
        photex.game = game
        program = matchwin.Program()
        folder, text = wordings[game]
        seeds = [seed * 1000000 + i for i in range(n)]
        jobs = [(folder, file, text, seeds[i:i + AT_ONCE], symbol_of(function)) for i in range(0, n, AT_ONCE)]
        found = []
        with concurrent.futures.ProcessPoolExecutor(int(os.environ.get('W', os.cpu_count() or 1))) as pool:
            for r in pool.map(one_order, jobs):
                if isinstance(r, str):
                    sys.exit('does not compile:\n' + r)
                found += r
        near = sorted(collections.Counter(f[0] for f in found).items())[:6]
        print('%s %s: the same at %d of %d orders; differences: %s' % (
            game, function, sum(f[1] for f in found), len(found), ', '.join('%d at %d' % x for x in near)), flush=True)
        if not any(f[1] for f in found):
            lack, much = found[0][2:4]
            for f in found:
                lack, much = lack & f[2], much & f[3]
            print('    at %d orders nothing is missing or too much; at every order: %s' % (
                sum(not f[2] and not f[3] for f in found),
                '; '.join(['+ %s (%d)' % x for x in lack.items()] + ['- %s (%d)' % x for x in much.items()]) or 'nothing'), flush=True)
            # where the original's end is not known it is guessed from ours, so the texts differ in length, but not in their start
            theirs = sorted((f[5] for f in found), key=len)[len(found) // 2]
            count = collections.Counter(k for f in found for k in f[4])
            seldom = sorted((k for k in range(len(theirs)) if count[k] * 100 < len(found)), key=lambda k: (count[k], k))
            print('    of its %d instructions, in place and with the original\'s registers at under 1%% of the orders: %s' % (
                len(theirs), '; '.join('%d %s (%d)' % (k, theirs[k], count[k]) for k in sorted(seldom[:30])) or 'none'), flush=True)


def symbol_of(function):
    if '::' in function:
        cls, name = function.split('::')
        some = [n for n in program.at if n.startswith('?%s@%s@@' % ('?0' + cls if name == cls else name, cls) if name != cls else '??0%s@@' % cls)]
    else:
        some = [n for n in program.at if n == function or n.startswith('?%s@@' % function)]
    if not some:
        sys.exit('%s has no address in decomp/%s/symbols.txt' % (function, photex.game))
    return some[0]


def total(m):
    return sum(x.mean for x in m.values())


def show(name, m, own):
    by = total(m) - total(own)
    error = math.sqrt(sum(x.error for d in (m, own) for x in d.values()))
    print('%6.2f  %-12s %s   %s' % (total(m), '' if m is own else '%+.2f +-%.2f' % (by, error),
                                    ' | '.join('%s %s' % x for x in m.items()), name), flush=True)


# The wordings by rule

DECLARATION = re.compile(r'    (?!return\b|goto\b)((?:static |unsigned |const |struct |register )*[A-Za-z_]\w*) (\**\w[^()]*);$')
SUM = re.compile(r'(\s*)([\w.>\[\]-]+) = (.*);$')


def place(text, function):
    """Where the function's body is in its file's text"""
    m = re.search(r'^[A-Za-z_][^\n;{}#]*\b%s\([^;{}]*\)[^;{}]*\n\{\n' % re.escape(function), text, re.M)
    return (m.end(), text.index('\n}\n', m.end()) + 1) if m else None


def commas(s):
    out, depth = [''], 0
    for c in s:
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            out.append('')
        else:
            out[-1] += c
    return [x.strip() for x in out]


def plus(e):
    """The place of the last + or - outside all brackets"""
    depth, at = 0, None
    for i in range(1, len(e) - 2):
        depth += (e[i] in '([') - (e[i] in ')]')
        if not depth and e[i - 1:i + 2] in (' + ', ' - '):
            at = i
    return at


def calls(line):
    """(start, end, [(start, end) of the arguments]) of the calls in it"""
    for m in re.finditer(r'\b([A-Za-z_]\w*)\(', line):
        if m[1] in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
            continue
        k, depth, quote, borders = m.end(), 1, '', [m.end()]
        while k < len(line) and depth:
            c = line[k]
            if quote:
                k += c == '\\'
                quote = '' if c == quote else quote
            elif c in '"\'':
                quote = c
            else:
                depth += (c in '([') - (c in ')]')
                if c == ',' and depth == 1:
                    borders.append(k + 1)
            k += 1
        if not depth:
            yield m.start(), k, list(zip(borders, [b - 1 for b in borders[1:]] + [k - 1]))


def without(v, lines):
    """The lines with what the variable is set to in the places where it is read; None if it is not set just once, by `v = e;` or
    `v = place = e;`, or if something in e is set again before the last of them"""
    word = re.compile(r'(?<![\w.>])%s\b' % v)
    uses = [i for i, x in enumerate(lines) if word.search(x)]
    m = re.match(r'\s*%s = (?:([\w.>\[\]-]+) = )?([^=]*);$' % v, lines[uses[0]]) if uses else None
    if not m or len(uses) < 2 or re.match(r'(}?\s*else|if|for|while)\b.*[^{;]$|else$', lines[uses[0] - 1].strip()):
        return None
    at, e, reads = uses[0], m[1] or m[2], '\n'.join(lines[uses[0] + 1:uses[-1] + 1])
    if re.search(r'&%s\b|(?<![\w.>])%s( [-+*/|&^]?= | <<= | >>= |\+\+|--)' % (v, v), reads):
        return None
    if '"' in e or re.search(r'\w\(', e) and len(uses) + len(word.findall(reads)) > 3:
        return None
    for name in re.findall(r'[A-Za-z_][\w.>\[\]-]*', e):
        if re.search(r'(?<![\w.>])%s( [-+*/|&^]?= | <<= | >>= |\+\+|--)' % re.escape(name), reads):
            return None
    simple = re.fullmatch(r'[\w.>\[\]-]+', e)
    out = [word.sub(lambda _: e if simple else '(%s)' % e, x) if i > at else x for i, x in enumerate(lines)]
    out[at] = lines[at].replace('%s = ' % v, '', 1)
    return out if m[1] else out[:at] + out[at + 1:]


def by_rule(body, integers, new):
    """{name: body}. integers: the functions with an int as result; new: the name for a new variable"""
    lines, top = body.split('\n'), 0
    while top < len(lines) and DECLARATION.match(lines[top]):
        top += 1
    head, rest, out = lines[:top], lines[top:], collections.OrderedDict()
    if not head:
        rest = [''] + rest
    out['one variable more'] = '\n'.join(head + ['    int %s;' % new] + rest)

    def under(i):
        """Is this line all that an if, else or loop without { has?"""
        return i and re.match(r'(}?\s*else|if|for|while)\b.*[^{;]$|else$', rest[i - 1].strip())

    def put(name, i, before, line, variable=True):
        space = re.match(' *', rest[i])[0]
        block = [space + b for b in before] + [line]
        if under(i):
            block = [space[4:] + '{'] + block + [space[4:] + '}']
        end = i + 1
        while line.strip().startswith('if') and not line.endswith(';') and under(i):
            return                          # its own body would have to go inside too
        text = rest[:i] + block + rest[end:]
        extra = ['    int %s;' % new] if variable else []
        out['%s: %s' % (name, rest[i].strip())] = '\n'.join(head + extra + text)
        if variable and head:
            out['%s, declared first: %s' % (name, rest[i].strip())] = '\n'.join(extra + head + text)

    for i, line in enumerate(rest):
        s = line.strip()
        if not s or re.match(r'case\b|default\b|[}{#]|/\*|for\b|while\b|do\b|else\b|return;', s) or not s.endswith((';', '{', ')')):
            continue
        if '"' in s or '?' in s or '&&' in s or '||' in s or re.search(r'\d\.\d|\(float|\(double', s):
            continue
        for start, end, arguments in calls(line):
            before = line[:start]
            whole = re.fullmatch(r'\s*([\w.>\[\]-]+ [-+*/|&]?= )?', before) and line[end:].strip() == ';'
            if re.match(r'\w+', line[start:])[0] in integers and not whole:
                put('call %s' % line[start:end], i, ['%s = %s;' % (new, line[start:end])], before + new + line[end:])
            for x, y in arguments:
                e = line[x:y].strip()
                if re.search(r'[-+*/>.\[]', e) and not re.fullmatch(r'-?[\w.]+', e) and e[0] not in '&(\'':
                    put('argument %s' % e, i, ['%s = %s;' % (new, e)], line[:x] + line[x:y].replace(e, new) + line[y:])
        for m in re.finditer(r'(?<!\w)\(([^()]*[-+*/] [^()]*)\)', line):
            if not (s.startswith('if') and m.start() == line.index('(')):
                put('bracket %s' % m[1], i, ['%s = %s;' % (new, m[1])], line[:m.start()] + new + line[m.end():])
        m = SUM.match(line)
        at = plus(m[3]) if m else None
        if at:
            a, sign, b = m[3][:at - 1], m[3][at], m[3][at + 2:]
            if re.search(r'<<|>>|&|\|', re.sub(r'\([^()]*\)', '', a + b)):
                continue
            if not re.search(r'(?<![\w.>])%s\b' % re.escape(m[2]), b):
                put('in two', i, ['%s = %s;' % (m[2], a)], '%s%s %s= %s;' % (m[1], m[2], sign, b), False)
            for e, line2 in ((a, '%s %s %s' % (new, sign, b)), (b, '%s %s %s' % (a, sign, new))):
                if not re.fullmatch(r'[\w.]+', e):
                    put('half %s' % e, i, ['%s = %s;' % (new, e)], '%s%s = %s;' % (m[1], m[2], line2))
            if sign == '+':
                put('turned', i, [], '%s%s = %s + %s;' % (m[1], m[2], b, a), False)
    for i in range(len(rest) - 1):
        p, q = SUM.match(rest[i]), SUM.match(rest[i + 1])
        if p and q and p[1] == q[1] and not under(i) and '(' not in p[3] + q[3] and p[2] not in q[3] and q[2] not in p[3] and p[2] != q[2]:
            out['exchanged: ' + rest[i].strip()] = '\n'.join(head + rest[:i] + [rest[i + 1], rest[i]] + rest[i + 2:])
    names = [(DECLARATION.match(d)[1], v) for d in head for v in commas(DECLARATION.match(d)[2])]
    for t, v in names:
        body = without(v, rest) if re.fullmatch(r'\w+', v) else None
        if body:
            joined = []
            for d in head:
                m = DECLARATION.match(d)
                left = [x for x in commas(m[2]) if x != v]
                joined += ['    %s %s;' % (m[1], ', '.join(left))] if left else []
            out['without %s' % v] = '\n'.join(joined + body)
    dice = random.Random(new)
    if len(names) > 1 and not any('=' in v for _, v in names):
        for _ in range(25):
            some = names[:]
            some.insert(dice.randrange(len(some)), some.pop(dice.randrange(len(some))))
            if some != names:
                joined = []
                for t, v in some:
                    if joined and joined[-1][0] == t:
                        joined[-1][1].append(v)
                    else:
                        joined.append((t, [v]))
                out['order ' + ' '.join(v for _, v in some)] = '\n'.join(['    %s %s;' % (t, ', '.join(v)) for t, v in joined] + rest)
    return out


def plain(line):
    """An instruction without its registers and its places on the stack; the two sides of a comparison in one order."""
    line = re.sub(r'\[esp( \+ [^\]]*)?\]', '[esp]', line)
    line = re.sub(r'\be(ax|bx|cx|dx|si|di|bp)\b', 'R', line)
    line = re.sub(r'\b[abcd][lh]\b', 'B', re.sub(r'\b(ax|bx|cx|dx|si|di|bp)\b', 'H', line))
    line = re.sub(r'\bj([gl])(e?)\b', r'jG\2', re.sub(r'\bj([ab])(e?)\b', r'jA\2', line))
    if re.match(r'cmp|test', line):
        name, sides = line.split(' ', 1)
        line = name + ' ' + ' , '.join(sorted(sides.split(', ')))
    return line


def text_apart(ours, theirs):
    parts = difflib.SequenceMatcher(None, [plain(x) for x in theirs], [plain(x) for x in ours], False).get_opcodes()
    return sum(max(b - a, d - c) for kind, a, b, c, d in parts if kind != 'equal'), parts


def beside(name, tries):
    """Prints how much of a wording is other text than the original's, and where."""
    found = sorted((text_apart(t[1], t[2]) + (t[1], t[2]) for t in tries), key=lambda x: x[0])
    apart, parts, ours, theirs = found[0]
    print('%s: other text %d at the middle, %d at the nearest number; there the original and ours:' % (name, found[len(found) // 2][0], apart))
    for kind, a, b, c, d in parts:
        if kind == 'equal' and b - a > 6:
            print('    ... %d alike' % (b - a - 3))
            a, c = b - 3, d - 3
        for i in range(max(b - a, d - c)):
            left, right = theirs[a + i] if a + i < b else '', ours[c + i] if c + i < d else ''
            print('  %s %-48s %s' % (' ' if kind == 'equal' else '*', left, right))


def source(game, file):
    for folder in reversed(matchwin.FOLDERS[game]):
        path = os.path.join(photex.ROOT, 'src', folder, file)
        if os.path.exists(path) and folder + '/' + file not in matchwin.NOT_TAKEN.get(game, ()):
            return folder, path
    sys.exit('%s has no %s' % (game, file))


def main():
    args, tries, base, rounds, n, seed, detail, texts_too, chance = sys.argv[1:], [], None, 0, 24, 1, False, False, 0
    names = []
    while args:
        a = args.pop(0)
        if a == '--try':
            tries.append((args.pop(0), args.pop(0)))
        elif a == '--base':
            base = args.pop(0)
        elif a == '--rules':
            rounds = int(args.pop(0)) if args and args[0].isdigit() else 1
        elif a == '--orders':
            chance = int(args.pop(0))
        elif a == '-n':
            n = int(args.pop(0))
        elif a == '--seed':
            seed = int(args.pop(0))
        elif a == '-d':
            detail = True
        elif a == '-t':
            texts_too = True
        else:
            names.append(a)
    if len(names) != 3:
        sys.exit(__doc__)
    games, file, function = names[0].split(','), names[1], names[2]
    old = tempfile.mkdtemp()
    try:
        folders, texts, bodies, wordings = {}, {}, {}, collections.OrderedDict([('as it is', {}), ('one variable more', {})])
        if base:
            data = subprocess.run(['git', 'archive', base, 'src'], cwd=photex.ROOT, stdout=subprocess.PIPE, check=True).stdout
            with tarfile.open(fileobj=io.BytesIO(data)) as tar:
                tar.extractall(old)
            wordings[base] = {}
        for g in games:
            folder, path = source(g, file)
            folders[g] = os.path.dirname(path)
            with open(path, encoding='latin1') as f:
                texts[g] = f.read()
            at = place(texts[g], function)
            if not at:
                sys.exit('%s has no %s' % (path, function))
            bodies[g] = texts[g][at[0]:at[1]]
            if base:
                there = os.path.join(old, 'src', folder)
                with open(os.path.join(there, file), encoding='latin1') as f:
                    wordings[base][g] = there, f.read()

        def whole(g, body):
            start, end = place(texts[g], function)
            return folders[g], texts[g][:start] + body + texts[g][end:]

        integers = set()
        for f in glob.glob(folders[games[0]] + '/*.[ch]'):
            with open(f, encoding='latin1') as text:
                integers |= set(re.findall(r'(?m)^int (\w+)\([^;{}]*\)\s*[;{]', text.read()))
        for g in games:
            wordings['as it is'][g] = whole(g, bodies[g])
            if chance:
                continue
            wordings['one variable more'][g] = whole(g, by_rule(bodies[g], integers, 'more0')['one variable more'])
            for a, b in tries:
                if a not in bodies[g]:
                    sys.exit('%s in %s has no %r' % (function, g, a))
                wordings.setdefault('%s -> %s' % (a, b), {})[g] = whole(g, bodies[g].replace(a, b))
        if chance:
            return orders(games, file, function, wordings['as it is'], chance, seed)
        found = measure(games, file, function, wordings, n, seed)
        own = found['as it is']
        for w in sorted(found, key=lambda w: (w not in ('as it is', 'one variable more'), total(found[w]))):
            show(w, found[w], own)
        for w in wordings:
            if w not in found:
                print('does not compile: ' + w)
        if texts_too:
            for w in found:
                for g in games:
                    beside('%s, %s' % (g, w), found[w][g].tries)
        for r in range(rounds):
            made = collections.defaultdict(dict)
            for g in games:
                for w, body in by_rule(bodies[g], integers, 'more%d' % (r + 1)).items():
                    made[w][g] = body
            made = {w: b for w, b in made.items() if len(b) == len(games)}
            print('round %d: %d wordings' % (r + 1, len(made)), flush=True)
            some = {w: {g: whole(g, x) for g, x in b.items()} for w, b in made.items()}
            first = measure(games, file, function, some, 6, seed + 2 * r + 1)
            best = [w for w in sorted(first, key=lambda w: total(first[w])) if w != 'one variable more'][:4]
            again = {'as it is': {g: whole(g, bodies[g]) for g in games}}
            again.update((w, some[w]) for w in ['one variable more'] + best)
            again = measure(games, file, function, again, n, seed + 2 * r + 2)
            for w in sorted(again, key=lambda w: (w != 'as it is', total(again[w]))):
                show(w, again[w], again['as it is'])
            best = min(again, key=lambda w: total(again[w]))
            if best == 'as it is' or total(again[best]) > total(again['one variable more']) - .1:
                break
            bodies = made[best]
        if detail:
            global program
            for g in games:
                photex.game = g
                program = matchwin.Program()
                best = min(own[g].tries, key=lambda t: t[0])
                print('\n'.join(difflib.unified_diff(best[1], best[2], 'ours', g, lineterm='', n=3)))
    finally:
        shutil.rmtree(old)


if __name__ == '__main__':
    main()
