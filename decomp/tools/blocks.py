#!/usr/bin/env python3
"""Tries the variables of the functions in the blocks that use them, instead of at the function's top.

    python decomp/tools/blocks.py fury3|furyedit|hellbender [-n N] [--each FUNCTION] FILE.c...
    python decomp/tools/blocks.py GAME --write FILE.c FUNCTION[=inner|outer|each][:NAME,NAME...]...

Where a variable is declared does not change what a function does, but Visual C++ 2.2 and 4.1 then choose other registers
and another room on the stack: variables in blocks that are never alive together can share it. A function that no filler
brings to the program's code may lack only that. For every function with variables that only one block uses, the file is
compiled four ways, each with the same N lots of fillers by chance (96 if -n does not say it), and the list shows with
how many of them the function is the program's in every byte:

    now     as the source is
    each    variables that several blocks use, but nothing outside of them, in each of those blocks by itself
    inner   each such variable in the smallest block around all its uses
    outer   in the largest one below the function's top

Only functions are listed where this makes a difference of more than a twelfth. "!!" is one that never was right and now
is. --each tries every single variable of a function by itself, for when all together are too many. --write puts what
was found into the source; without :NAMES all of them. Compile and count afterwards as always (matchwin.py): the fillers
of numbers.txt may no longer be the best, startnumbers.py finds them.

A variable is taken only if its first use in the text gives it its value or if it is an array, and never one of a block
that is a switch, or used outside of a single block. It is no proof that a loop does not need the value from the time
before: look at each before --write.
"""
import collections
import glob
import os
import random
import re
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchwin  # noqa: E402
import photex  # noqa: E402

FUNCTION = re.compile(r'^(?!typedef|struct|extern)[A-Za-z_][^\n;={}]*\([^;{}]*\)\n\{\n.*?^\}[^\n]*\n', re.M | re.S)
AT_ONCE = 48


def path_of(name):
    """The file that the game takes: of a later folder before one of an earlier"""
    for folder in reversed(matchwin.FOLDERS[photex.game]):
        path = os.path.join(photex.ROOT, 'src', folder, name)
        if os.path.exists(path) and folder + '/' + name not in matchwin.NOT_TAKEN.get(photex.game, ()):
            return path
    sys.exit('no file ' + name)


def name_of(function):
    return re.search(r'(\w+)\(', function)[1]


def blank(text):
    """The same length without comments and texts"""
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', lambda m: re.sub(r'[^\n]', ' ', m[0]), text, flags=re.S)


def split(text):
    """At the commas that stand in no brackets"""
    out, depth, one = [], 0, ''
    for c in text:
        depth += (c in '([{') - (c in ')]}')
        if c == ',' and not depth:
            out.append(one.strip())
            one = ''
        else:
            one += c
    return out + [one.strip()]


def plain(declared):
    return re.match(r'\**(\w+)', declared)[1]


def read_macros(text):
    MACROS.clear()
    for m in re.finditer(r'^#define (\w+)((?:[^\n]*\\\n)*[^\n]*)', text, re.M):
        MACROS[m[1]] = m[2]


def declarations(function):
    """[(where the line starts and ends, type, [declared])] at the function's top, and where they end"""
    out, at, text = [], function.index('\n{\n') + 3, blank(function)
    while True:
        m = re.compile(r'    (?! )((?:unsigned |signed |const |struct )*[A-Za-z_]\w*(?: (?=\w+ [*\w]))?) ?([*\w][^;={}]*);\n').match(text, at)
        if not m or '(' in m[2] or m[1].split()[0] in ('return', 'static', 'extern', 'goto', 'break', 'case', 'volatile', 'register'):
            return out, at
        out.append((m.start(), m.end(), m[1], split(m[2])))
        at = m.end()


MACROS = {}                 # of the file: what each stands for


def movable(function, several=False):
    """{variable: ([smallest], [largest block around all its uses])}, a block is where its brackets stand. several: those
    that lie in more than one block, with the largest that keep these apart"""
    lines, top = declarations(function)
    text, open_, blocks, out = blank(function), [], [], {}
    for i in range(top, len(text)):
        if text[i] == '{':
            open_.append(i)
        elif text[i] == '}' and open_:
            blocks.append((open_.pop(), i))
    for declared in (d for line in lines for d in line[3]):
        name = plain(declared)
        hidden = [m for m, body in MACROS.items() if re.search(r'\b%s\b' % name, body)]
        uses = [m.start() for m in re.compile(r'(?<![\w.])(?<!->)(?:%s)\b' % '|'.join([name] + hidden)).finditer(text, top)]
        if not uses:
            continue
        fit = [b for b in blocks if not re.search(r'switch \([^\n]*\)\s*$|=\s*$', text[:b[0]])]
        begins = lambda at: '[' in declared or re.compile(r'%s\s*=(?!=)' % name).match(text, at)
        around = [b for b in fit if b[0] < uses[0] and uses[-1] < b[1]]
        if not several:
            if around and begins(uses[0]):
                out[name] = [max(around)], [min(around)]
            continue
        inside = max(around, default=(0, len(text)))
        own = {}
        for at in uses:
            own.setdefault(min((b for b in fit if inside[0] < b[0] < at < b[1]), default=None), at)
        if None not in own and len(own) > 1 and all(map(begins, own.values())):
            out[name] = list(own), list(own)
    return out


def moved(function, how, names=None):
    """The function with its variables (or those of names) in their blocks; None if there are none"""
    where, (lines, _), outer = movable(function, how == 'each'), declarations(function), how == 'outer'
    into, edits = collections.defaultdict(lambda: collections.defaultdict(list)), []
    for start, end, kind, declared in lines:
        go = [d for d in declared if plain(d) in where and (names is None or plain(d) in names)]
        for d in go:
            for block in where[plain(d)][outer]:
                into[block[0]][kind].append(d)
        if go:
            stay = [d for d in declared if d not in go]
            edits.append((start, end, '    %s %s;\n' % (kind, ', '.join(stay)) if stay else ''))
    if not edits:
        return None
    for block, kinds in into.items():
        at = function.index('\n', block) + 1
        space = re.compile(' *').match(function, at)[0]
        edits.append((at, at, ''.join('%s%s %s;\n' % (space, kind, ', '.join(some)) for kind, some in kinds.items())))
    for start, end, text in sorted(edits, reverse=True):
        function = function[:start] + text + function[end:]
    return function


def lots(count):
    """What startnumbers.py would try: (declarations before the file, after the headers, variables of a first function)"""
    r = random.Random(9)
    return [(0, 0, 0)] + [(r.randrange(256), r.randrange(256), r.randrange(32) if r.random() < .6 else 0) for _ in range(count - 1)]


def rates(program, path, texts, count):
    """For each text {function: with how many lots of fillers it is the program's}; None if it does not compile"""
    out = []
    for text in texts:
        right, fine = collections.Counter(), True
        for first in range(0, count, AT_ONCE):
            work = tempfile.mkdtemp()
            try:
                for h in glob.glob(os.path.join(os.path.dirname(path), '*.h')):
                    shutil.copy(h, work)
                for k, (before, between, inner) in enumerate(lots(count)[first:first + AT_ONCE]):
                    with open('%s/v%d.c' % (work, k), 'w') as f:
                        f.write(matchwin.filled(text, before, inner, between))
                said = matchwin.compile_all(work, os.path.basename(path))[1]
                objects = glob.glob(work + '/*.obj')
                for name in objects:
                    with open(name, 'rb') as f:
                        o = matchwin.Object(f.read())
                    for function, code, relocs, section in o.functions():
                        a = program.at.get(function)
                        there = program.compare(a, code, relocs, o, section) if a is not None else None
                        if there is not None and not any(wrong for _, _, wrong in there):
                            right[function] += 1
            finally:
                shutil.rmtree(work)
            if not objects:
                print('   does not compile:', *re.findall(r'(?:error|fatal).*', said)[:2])
                fine = False
                break
        out.append(right if fine else None)
    return out


def write(path, wanted):
    with open(path) as f:
        text = f.read()
    read_macros(text)
    for one in wanted:
        one, _, names = one.partition(':')
        name, _, how = one.partition('=')
        old = [m[0] for m in FUNCTION.finditer(text) if name_of(m[0]) == name]
        new = moved(old[0], how or 'inner', names.split(',') if names else None) if len(old) == 1 else None
        if new is None:
            sys.exit('nothing to move in ' + name)
        text = text.replace(old[0], new)
    with open(path, 'w') as f:
        f.write(text)


def main():
    args, count, each = sys.argv[1:], 96, None
    photex.game = args.pop(0)
    if '--write' in args:
        return write(path_of(args[1]), args[2:])
    for option in ('-n', '--each'):
        if option in args:
            k = args.index(option)
            value = args[k + 1]
            del args[k:k + 2]
            count, each = (int(value), each) if option == '-n' else (count, value)
    program = matchwin.Program()
    for name in args:
        path = path_of(name)
        with open(path) as f:
            text = f.read()
        read_macros(text)
        functions = [m[0] for m in FUNCTION.finditer(text) if name_of(m[0]) in program.at]
        if each:
            b = next(b for b in functions if name_of(b) == each)
            texts, what = [text], ['now']
            for v, (inner, outer) in movable(b).items():
                for how in ('inner', 'outer')[:1 + (inner != outer)]:
                    texts.append(text.replace(b, moved(b, how, [v])))
                    what.append(v + ' ' + how)
            for v in movable(b, True):
                texts.append(text.replace(b, moved(b, 'each', [v])))
                what.append(v + ' each')
            for w, r in zip(what, rates(program, path, texts, count)):
                print('  %-28s %s of %d' % (w, r and r[each], count))
            continue
        ways = 'inner', 'outer', 'each'
        texts, some = [text] * 4, set()
        for b in functions:
            for k, how in enumerate(ways, 1):
                new = moved(b, how)
                if new:
                    some.add(name_of(b))
                    texts[k] = texts[k].replace(b, new)
        print('%s: %d functions with such variables' % (name, len(some)), flush=True)
        if some:
            out = rates(program, path, texts, count)
            for n in map(name_of, functions):
                r = [c and c[n] for c in out]
                far = max((abs(x - r[0]) for x in r[1:] if x is not None), default=0)
                if far > count / 12 or not r[0] and far:
                    print('  %s %-28s now %d, inner %s, outer %s, each %s%s' % (
                        '  ' if r[0] else '!!', n, *r, '' if n in some else '   (moves nothing itself)'), flush=True)


if __name__ == '__main__':
    main()
