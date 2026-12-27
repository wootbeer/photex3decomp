#!/usr/bin/env python3
"""Finds fillers between the functions of a file, so that all of its functions that are right at any start number are right at once.

    python decomp/tools/betweennumbers.py GAME [--start] [--wide N] [--own N] [--lock FILE] [--out FILE] FILE.c...
    python decomp/tools/betweennumbers.py --with matchwin|linkwin|meaning ARGUMENTS OF THAT TOOL

One start number (startnumbers.py) is often not enough for a whole file: some function of ours has more or fewer symbols
than the original's, or the original had one that nothing calls and that the linker left out. Then the functions behind it need
another number. This begins with the file's number in decomp/GAME/numbers.txt, goes to the first function that is not the same,
and tries fillers before it: 0 to 255 declarations, then also an uncalled function with some variables. It takes the one behind which
the most functions in a row are the same, and goes on with the next that is not. The fillers are written into decomp/GAME/between.txt:

    fractal:smoothGround 0+2      before smoothGround: 0 declarations and an uncalled function with 2 variables
    ui.cpp:readNumbers/3 31       before the third function with that name

    ui.cpp 27                     the file's own number, in place of the one in numbers.txt (--start looks for it first);
                                  like there with a second and third part, 27+4+30

Each belongs to the file's number. The other tools do not know them; --with runs one of them with these fillers.
They are fillers and no evidence: many others would do as well. What they show is that nothing in those functions' own wording
is wrong, and between which functions the original may have had other symbols than ours. A function that no filler makes right is
passed over; some need the names of the headers at another place in the table too, and those move only with the file's own number.
A match that took such a search says less about the wording than one at the file's own number: docs/FURY3.md has a test of how much.
--wide N: for a function that none of these makes right N more tries, with up to 1,023 declarations and 31 variables.
--own N: when functions were passed over, N own numbers at random, and the search again from up to two at which some of those
are right.
--out: where the fillers are written instead of between.txt, one file for each process that runs.
--lock: a file to hold while the compiler runs.
"""
import collections
import fcntl
import glob
import importlib
import os
import random
import re
import shutil
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchwin  # noqa: E402
import photex  # noqa: E402
import startnumbers  # noqa: E402

plain_filled, plain_compile, plain_numbers = matchwin.filled, matchwin.compile_all, matchwin.start_numbers

INNER = [(0,), (1, 4, 9, 18)]                # one round of tries after the other
HEAD = r'(?m)^(?!extern|typedef|struct|else)(?:\w[\w *&]*?[ *&])?([\w:~]+)\([^;{]*\)[^;{]*\n\{'


def read():
    """{file: [(function, declarations, variables)]} from between.txt, and the files' own numbers"""
    out, path, own = collections.defaultdict(list), photex.here('between.txt'), {}
    for line in open(path) if os.path.exists(path) else ():
        if line.strip() and line[0] != '#':
            name, k = line.split()[:2]
            file, _, function = name.partition(':')
            file = file if file.endswith('.cpp') else file + '.c'
            if not function:
                own[file] = tuple(map(int, (k + '+0+0').split('+')[:3]))
                continue
            out[file].append((function, *map(int, (k + '+0').split('+')[:2])))
    return out, own


def start_numbers():
    return {**plain_numbers(), **read()[1]}


def put(text, between):
    """The text with the fillers before those functions"""
    for k, (function, n, m) in enumerate(between):
        function, _, turn = function.partition('/')
        at = [x.start() for x in re.finditer(HEAD, text) if x[1] == function][int(turn or 1) - 1]
        more = ''.join('extern int before%d_%d;\n' % (k, i) for i in range(n))
        if m:
            more += 'static void before%d(void)\n{\n    int %s;\n}\n' % (k, ', '.join('inner%d' % i for i in range(m)))
        text = text[:at] + more + text[at:]
    return text


def filled(text, names, inner=0, *more):
    """matchwin.filled, and for the tries of search a tuple of fillers as the last"""
    if more and isinstance(more[-1], tuple):
        return put(plain_filled(text, names, inner, *more[:-1]), more[-1])
    return plain_filled(text, names, inner, *more)


def compile_all(work, *more, **how):
    """matchwin.compile_all, with the fillers of between.txt for the files that have their own names there"""
    between = read()[0]
    for file in os.listdir(work):
        if between.get(file):
            path = os.path.join(work, file)
            with open(path) as f:
                text = f.read()
            if not re.search(r'\bbefore0(_0)?\b', text):
                with open(path, 'w') as f:
                    f.write(put(text, between[file]))
    return plain_compile(work, *more, **how)


def simple(name):
    """The name as the source has it before the parentheses"""
    m = re.match(r'\?(\?[01])?(\w+)@(?:(\w+)@)?@', name)
    if not m:
        return name
    if m[1]:
        return '%s::%s%s' % (m[2], '~' if m[1] == '?1' else '', m[2])
    return '%s::%s' % (m[3], m[2]) if m[3] else m[2]


def scan(program, path, tries, lock):
    """[the functions that are the same] for each of the tries"""
    with open(lock or os.devnull, 'w') as hold:
        if lock:
            fcntl.flock(hold, fcntl.LOCK_EX)
        found = startnumbers.scan(program, path, tries)
    out = [set() for _ in tries]
    at = {t: k for k, t in enumerate(tries)}
    for f, good in found.items():
        for t in good:
            out[at[t]].add(f)
    return out, list(found)


def emptied(text, heads, order):
    """The text with nothing in the functions of order, so that it compiles faster"""
    for start in sorted((heads[h] for h in order), reverse=True):
        a = text.index('\n{', start) + 2
        text = text[:a] + text[text.index('\n}', a):]
    return text


def heads_of(text):
    """{name, or name/2 for the second with it: its place}"""
    heads, many = {}, {}
    for m in re.finditer(HEAD, text):
        many[m[1]] = many.get(m[1], 0) + 1
        heads['%s/%d' % (m[1], many[m[1]]) if many[m[1]] > 1 else m[1]] = m.start()
    return heads


def search(program, path, start, first, wide):
    if first:                                               # the file's own number: the lowest of the best
        tries = [(k, 0, 0, ()) for k in range(256)]
        found = scan(program, path, tries, LOCK)[0]
        start = max(zip(map(len, found), range(0, -256, -1), tries))[2][:3]
    with open(path) as f:
        text = f.read()
    heads = heads_of(text)
    (good,), names = scan(program, path, [(*start, ())], LOCK)
    head, many = {}, {}                                     # the object file has them in the source's order
    for f in names:
        many[simple(f)] = many.get(simple(f), 0) + 1
        h = '%s/%d' % (simple(f), many[simple(f)]) if many[simple(f)] > 1 else simple(f)
        a = program.at.get(f)                               # what the program does not have can't be the same
        if h in heads and a is not None and program.base <= a < program.base + len(program.code):
            head[f] = h
    order = sorted(head, key=lambda f: heads[head[f]])
    first, between, passed, turns = len(good & set(order)), [], [], {}
    while True:
        wrong = [f for f in order if f not in good and f not in passed]
        if not wrong:
            return start, between, order, good, [f for f in passed if f not in good], first
        f, best = wrong[0], None
        k = order.index(f)
        rounds = [[(*start, (*between, (head[f], a, b))) for b in some for a in range(0, 256, 1 if len(some) == 1 else 3)] for some in INNER]
        for tries in rounds:
            for t, now in zip(tries, scan(program, path, tries, LOCK)[0]):
                if f not in now:
                    continue
                row = 0
                for g in order[k:]:
                    if g not in now and g not in passed:
                        break
                    row += 1
                key = -len(good & set(order[:k]) - now), row, len(now), -t[3][-1][1] - t[3][-1][2]
                if best is None or key > best[0]:
                    best = key, t, now
            if best:
                break
        if not best and wide:                               # only this function counts, so without the ones behind it
            dice, short = random.Random(head[f]), os.path.join(tempfile.mkdtemp(), os.path.basename(path))
            for h in glob.glob(os.path.join(os.path.dirname(path), '*.h')):
                shutil.copy(h, os.path.dirname(short))
            with open(short, 'w') as out:
                out.write(emptied(text, heads, [head[g] for g in order[k + 1:]]))
            for _ in range(0, wide, startnumbers.AT_ONCE):
                tries = [(*start, (*between, (head[f], dice.randrange(1024), dice.randrange(32)))) for _ in range(startnumbers.AT_ONCE)]
                hits = [t for t, now in zip(tries, scan(program, short, tries, LOCK)[0]) if f in now]
                for t, now in zip(hits, scan(program, path, hits, LOCK)[0] if hits else ()):
                    key = -len(good & set(order[:k]) - now), 1, len(now)
                    if f in now and (best is None or key > best[0]):
                        best = key, t, now
                if best:
                    break
            shutil.rmtree(os.path.dirname(short))
        turns[f] = turns.get(f, 0) + 1
        if best and (turns[f] > 3 or best[0][0] and len(best[2] & set(order)) <= len(good & set(order))):
            best = None                                     # it would only take the place of an earlier one
        print('   ', head[f], '%d+%d, %d in a row' % (*best[1][3][-1][1:], best[0][1]) if best else 'passed over', file=sys.stderr, flush=True)
        if best:
            between, good = list(best[1][3]), best[2]
        else:
            passed.append(f)


def others(program, path, passed, count):
    """The own numbers among so many at random at which the most of the passed-over functions are right, best first, each
    with that set; of those with the same set only the first"""
    dice, out = random.Random(os.path.basename(path)), {}
    for _ in range(0, count, startnumbers.AT_ONCE):
        tries = [(dice.randrange(512), dice.randrange(32), dice.randrange(256), ()) for _ in range(startnumbers.AT_ONCE)]
        for t, now in zip(tries, scan(program, path, tries, LOCK)[0]):
            if now & set(passed):
                out.setdefault(frozenset(now & set(passed)), t[:3])
    return sorted(out.items(), key=lambda x: -len(x[0]))


def plus(numbers):
    """7, 7+4 or 7+4+30"""
    numbers = list(numbers)
    while len(numbers) > 1 and not numbers[-1]:
        numbers.pop()
    return '+'.join(map(str, numbers))


def main():
    global LOCK
    matchwin.filled, matchwin.compile_all, matchwin.start_numbers = filled, compile_all, start_numbers
    if sys.argv[1:2] == ['--with']:
        tool = importlib.import_module(sys.argv[2])
        sys.argv[:3] = [tool.__file__]
        return tool.main()
    matchwin.compile_all = plain_compile                    # the search puts its fillers in itself
    args, given = sys.argv[1:], {'--lock': None, '--wide': 0, '--own': 0, '--out': None}
    for name in given:
        if name in args:
            k = args.index(name)
            given[name] = args[k + 1]
            del args[k:k + 2]
    LOCK = given['--lock']
    own = '--start' in args
    args = [a for a in args if a != '--start']
    photex.game = args.pop(0)
    program, path = matchwin.Program(), given['--out'] or photex.here('between.txt')
    for file in args:
        source = [p for p in (os.path.join(photex.ROOT, 'src', g, file) for g in reversed(matchwin.FOLDERS[photex.game])) if os.path.exists(p)][0]
        start, between, order, good, passed, first = search(program, source, matchwin.start_numbers().get(file, (0, 0, 0)), own, int(given['--wide']))
        if passed and int(given['--own']):                  # other own numbers, at which those are right
            for can, t in others(program, source, passed, int(given['--own']))[:2]:
                now = search(program, source, t, False, int(given['--wide']))
                if len(now[3] & set(now[2])) > len(good & set(order)):
                    start, between, order, good, passed, _ = now
                if not passed:
                    break
        name = file[:-2] if file.endswith('.c') else file
        lines = ['# Fillers, not evidence, by betweennumbers.py, which explains them; they belong to the numbers of numbers.txt\n']
        if os.path.exists(path):
            with open(path) as f:
                lines = [line for line in f if line.split()[0].partition(':')[0] != name]
        if start != plain_numbers().get(file, (0, 0, 0)):
            lines.append('%s %s\n' % (name, plus(start)))
        lines += ['%s:%s %s\n' % (name, f, plus((a, b))) for f, a, b in between]
        with open(path, 'w', newline='\n') as f:
            f.writelines(lines)
        print('%s: %d of %d, %d without these fillers%s' % (
            name, len(good & set(order)), len(order), first, '; not: ' + ' '.join(map(simple, passed)) if passed else ''), flush=True)


if __name__ == '__main__':
    main()
