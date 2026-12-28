#!/usr/bin/env python3
"""Finds fillers between the functions of a file, so that all of its functions that are right at any start number are right at once.

    python decomp/tools/betweennumbers.py GAME [--start] [--wide N] [--own N] [--lock FILE] [--out FILE] FILE.c...
    python decomp/tools/betweennumbers.py GAME --look N [--climb ROUNDS] FILE.c...
    python decomp/tools/betweennumbers.py GAME --totals FILE.c...
    python decomp/tools/betweennumbers.py GAME --fewest N FILE.c...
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
--look N: another way, quicker for whole files. Of N own numbers at random it looks at which functions are right at some of 32
numbers of declarations after the headers. For the four with the most it tries all 256, which says for each function at once which
fillers before it would do, and puts these in together. From there on it climbs.
--climb ROUNDS: from the fillers that are there, or those of --look: in each round 64 changes by chance near the functions that are
not right yet, and the best stays. A filler changes functions before it at times too, so one after the other is not enough.
It searches a lot, so what it finds says still less.
--totals: from the fillers that are there, without chance: what a function sees is the sum of the declarations before it, modulo 256. So for one
wrong function after the other all 256 sums are tried, and those behind it keep theirs. If that costs others, the same is done for
up to three of them, and it is kept only if in the end more are right. If no sum does, 384 more by chance, with variables.
--fewest N: the same functions with as few lines as possible, without chance. All 256 sums before the first function say at which each
is right. From the first function on one sum is kept as long as some sum suits all since the last filler; no other way needs fewer.
That is done at the file's own number that is there and at N others at random. It is kept if no fewer functions are right than now,
and then more right or fewer lines.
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


def there(program, names, heads):
    """{function: its name in the text} of those that the program has, in the text's order"""
    out, many = {}, {}
    for f in names:
        many[simple(f)] = many.get(simple(f), 0) + 1
        h = '%s/%d' % (simple(f), many[simple(f)]) if many[simple(f)] > 1 else simple(f)
        a = program.at.get(f)
        if h in heads and a is not None and program.base <= a < program.base + len(program.code):
            out[f] = h
    return dict(sorted(out.items(), key=lambda x: heads[x[1]]))


def look(program, path, count):
    """[(the own numbers, fillers)], the most promising first"""
    dice, out = random.Random(os.path.basename(path)), []
    with open(path) as f:
        heads = heads_of(f.read())
    for _ in range(count):
        k, m, first = dice.randrange(256), dice.randrange(32), dice.randrange(8)
        found = scan(program, path, [(k, m, b, ()) for b in range(first, 256, 8)], LOCK)[0]
        out.append((len(set().union(*found)), k, m))
    for _, k, m in sorted(out, reverse=True)[:4]:
        found, names = scan(program, path, [(k, m, b, ()) for b in range(256)], LOCK)
        head = there(program, names, heads)
        can = [(head[f], {b for b in range(256) if f in found[b]}) for f in head]
        can = [(h, some) for h, some in can if some]

        def row(b, i):
            n = 0
            while i + n < len(can) and b in can[i + n][1]:
                n += 1
            return n
        start = now = max(range(256), key=lambda b: (row(b, 0), -b))
        i, between = row(now, 0), []
        while i < len(can):
            new = max(range(256), key=lambda b: (row(b, i), -((b - now) % 256)))
            between.append((can[i][0], (new - now) % 256, 0))
            now, i = new, i + row(new, i)
        yield (k, m, start), between


def climb(program, path, start, between, rounds):
    """(own numbers, fillers, the right functions, all functions) after so many rounds"""
    dice, now = random.Random(os.path.basename(path)), {}
    with open(path) as f:
        heads = heads_of(f.read())
    for h, a, m in between:
        now[h] = now.get(h, (0, 0))[0] + a, now.get(h, (0, 0))[1] + m

    def line(some):
        return tuple((h, *some[h]) for h in sorted(some, key=heads.get) if some[h] != (0, 0))
    (good,), names = scan(program, path, [(*start, line(now))], LOCK)
    head = there(program, names, heads)
    order, best = list(head.values()), [(now, {head[f] for f in good if f in head})]
    for turn in range(rounds):
        if len(best[0][1]) == len(order):
            break
        tries = []
        for _ in range(startnumbers.AT_ONCE):
            some, right = dice.choice(best)
            some, i = dict(some), order.index(dice.choice([h for h in order if h not in right]))
            for _ in range(dice.choice((1, 1, 2, 3))):
                j = min(max(0, i + dice.choice((-2, -1, 0, 0, 0, 1, 1, 2))), len(order) - 1)
                a, m = some.get(order[j], (0, 0))
                x = dice.randrange(256)
                some[order[j]] = (a + x) % 256, m if dice.random() < .8 else dice.choice((0, 1, 2, 3, 5, 8, 13))
                if j + 1 < len(order) and dice.random() < .6:       # and as much less behind it
                    j = min(len(order) - 1, j + dice.choice((1, 1, 2, 3)))
                    a, m = some.get(order[j], (0, 0))
                    some[order[j]] = (a - x) % 256, m
            tries.append(some)
        found = [{head[f] for f in g if f in head} for g in scan(program, path, [(*start, line(t)) for t in tries], LOCK)[0]]
        top, old = max(map(len, found)), len(best[0][1])
        new = [(t, g) for t, g in zip(tries, found) if len(g) == top]
        if top > old:
            best = new[:8]
            print('    round %d: %d of %d' % (turn, top, len(order)), file=sys.stderr, flush=True)
        elif top == old:
            best = (new + best)[:12]
    return start, line(best[0][0]), best[0][1], order


def totals(program, path, start, between):
    """What climb gives, from all sums of the fillers before each wrong function"""
    with open(path) as f:
        heads = heads_of(f.read())
    todo, more, sums, have = sorted(heads, key=heads.get), collections.defaultdict(lambda: (0, 0)), {}, (0, 0)
    for h, a, m in between:
        more[h] = more[h][0] + a, more[h][1] + m
    whole = {h: a // 256 * 256 for h, (a, _) in more.items()}         # more than 256 in one place: they stay
    for h in todo:
        have = sums[h] = (have[0] + more[h][0]) % 256, have[1] + more[h][1]

    def line(some):
        out, now = [], (0, 0)
        for h in todo:
            a, m = (some[h][0] - now[0]) % 256 + whole.get(h, 0), max(0, some[h][1] - now[1])
            if a or m:
                out.append((h, a, m))
            now = some[h]
        return tuple(out)

    def right(some):
        found, names = scan(program, path, [(*start, line(t)) for t in some], LOCK)
        head = there(program, names, heads)
        order[:] = sorted(head.values(), key=heads.get)
        return [{head[f] for f in g if f in head} for g in found]

    def tries(some, h, keep):
        """(how many are right, sums, the right ones), the most first, of those at which h and keep are"""
        ways = [{**some, h: (a, some[h][1])} for a in range(256)]
        found = [(len(g), t, g) for t, g in zip(ways, right(ways)) if h in g and keep in g]
        if not found:
            dice, ways = random.Random(h), []
            for _ in range(384):                    # the variables cannot be taken back: all behind have as many more
                a, m = dice.randrange(256), dice.randrange(1, 33)
                ways.append({**some, **{x: (some[x][0], some[x][1] + m) for x in todo[todo.index(h):]}})
                ways[-1][h] = a, some[h][1] + m
            found = [(len(g), t, g) for t, g in zip(ways, right(ways)) if h in g and keep in g]
        return sorted(found, key=lambda x: -x[0])

    order = []
    good, = right([sums])
    for h in list(order):
        found = tries(sums, h, h) if h not in good else []
        if not found:
            continue
        (n, some, now), seen = found[0], {h}
        for _ in range(3):
            lost = [x for x in order if x in good and x not in now and x not in seen]
            if n > len(good) or not lost:
                break
            seen.add(lost[0])
            found = tries(some, lost[0], h)
            if found and found[0][0] > n:
                n, some, now = found[0]
        if n > len(good):
            sums, good = some, now
            print('    %s: %d of %d' % (h, n, len(order)), file=sys.stderr, flush=True)
    return start, line(sums), good, order


def fewest(program, path, start, between, count):
    """(own number, fillers, the right functions, the order): no fewer right than now, with the fewest fillers"""
    with open(path) as f:
        heads = heads_of(f.read())
    first, dice = min(heads, key=heads.get), random.Random(count)

    def right(tries):
        found, names = scan(program, path, tries, LOCK)
        head = there(program, names, heads)
        return [{head[f] for f in g if f in head} for g in found], sorted(head.values(), key=heads.get)

    plain = (*plain_numbers().get(os.path.basename(path), ()), 0, 0, 0)[:3]
    (now,), order = right([(*start, tuple(between))])
    best = len(now), -len(between) - (start != plain), start, tuple(between), now
    print('    now %d of %d, %d lines' % (best[0], len(order), -best[1]), file=sys.stderr, flush=True)
    for own in [start] + [plain] * (start != plain and count > 0) + [(dice.randrange(256), dice.randrange(32), dice.randrange(256)) for _ in range(count)]:
        found, order = right([(*own, ((first, t, 0),)) for t in range(256)])
        sums = {h: {t for t in range(256) if h in found[t]} for h in order}
        pieces = [(first, {0})]
        for h in order:
            if sums[h]:
                both = pieces[-1][1] & sums[h]
                pieces[-1:] = [(pieces[-1][0], both)] if both else [pieces[-1], (h, sums[h])]
        tries = []
        for _ in range(64):                                 # what is right behind all of them is so as a rule behind one of them too
            line, last = [], 0
            for h, some in pieces:
                t = dice.choice(sorted(some))
                if t != last:
                    line.append((h, (t - last) % 256, 0))
                last = t
            tries.append((*own, tuple(line)))
        can = [(len(good), -len(t[3]), own, t[3], good) for good, t in zip(right(tries)[0], tries)]
        most = max(can, key=lambda x: x[:2])
        if most[0] < sum(map(bool, sums.values())):         # here and there the place of a filler counts too
            _, _, _, line, good = most
            for h in [h for h in order if sums[h] and h not in good][:4]:
                sums_, at, total = [], heads[h], 0
                for f, t, _ in line:                        # the sums as they are, for all but this one
                    total += t
                    sums_.append((f, total))
                behind = [x for x in order if heads[x] > at][:1]
                old = next((t for f, t in reversed(sums_) if heads[f] <= at), 0)
                ways = []
                for t in range(256):
                    all_ = dict(sums_)
                    all_[h] = t
                    if behind:
                        all_.setdefault(behind[0], old)
                    new, last = [], 0
                    for f in sorted(all_, key=heads.get):
                        if (all_[f] - last) % 256:
                            new.append((f, (all_[f] - last) % 256, 0))
                        last = all_[f]
                    ways.append((*own, tuple(new)))
                can += [(len(g), -len(t[3]), own, t[3], g) for g, t in zip(right(ways)[0], ways)]
                _, _, _, line, good = max(can, key=lambda x: x[:2])
        for new in can:
            new = new[0], new[1] - (own != plain), *new[2:]
            if new[0] >= len(now) and new[:2] > best[:2]:
                best = new
        print('    %s: %d somewhere, %d pieces; best %d, %d lines' % (
            plus(own), sum(map(bool, sums.values())), len(pieces), best[0], -best[1]), file=sys.stderr, flush=True)
    return best[2], best[3], best[4], order


def plus(numbers):
    """7, 7+4 or 7+4+30"""
    numbers = list(numbers)
    while len(numbers) > 1 and not numbers[-1]:
        numbers.pop()
    return '+'.join(map(str, numbers))


def write(path, file, start, between):
    """The file's lines in between.txt anew"""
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
    return name


def main():
    global LOCK
    matchwin.filled, matchwin.compile_all, matchwin.start_numbers = filled, compile_all, start_numbers
    if sys.argv[1:2] == ['--with']:
        tool = importlib.import_module(sys.argv[2])
        sys.argv[:3] = [tool.__file__]
        return tool.main()
    matchwin.compile_all = plain_compile                    # the search puts its fillers in itself
    args, given = sys.argv[1:], {'--lock': None, '--wide': 0, '--own': 0, '--out': None, '--look': 0, '--climb': None, '--fewest': None}
    for name in given:
        if name in args:
            k = args.index(name)
            given[name] = args[k + 1]
            del args[k:k + 2]
    LOCK = given['--lock']
    own, sums = '--start' in args, '--totals' in args
    args = [a for a in args if a not in ('--start', '--totals')]
    photex.game = args.pop(0)
    program, path = matchwin.Program(), given['--out'] or photex.here('between.txt')
    for file in args:
        source = [p for p in (os.path.join(photex.ROOT, 'src', g, file) for g in reversed(matchwin.FOLDERS[photex.game])) if os.path.exists(p)][0]
        if given['--fewest']:
            start, between, good, order = fewest(
                program, source, (*start_numbers().get(file, ()), 0, 0, 0)[:3], read()[0].get(file, []), int(given['--fewest']))
            write(path, file, start, between)
            print('%s: %d of %d, %d fillers; not: %s' % (
                file, len(good), len(order), len(between), ' '.join(h for h in order if h not in good)), flush=True)
            continue
        if sums or int(given['--look']) or given['--climb']:
            starts = look(program, source, int(given['--look'])) if int(given['--look']) else [
                ((*{**plain_numbers(), **read()[1]}.get(file, ()), 0, 0, 0)[:3], read()[0].get(file, []))]
            best = None
            for start, between in starts:
                now = totals(program, source, start, between) if sums else climb(program, source, start, between, int(given['--climb'] or 20))
                best = now if best is None or len(now[2]) > len(best[2]) else best
                if len(best[2]) == len(best[3]):
                    break
            start, between, good, order = best
            write(path, file, start, between)
            print('%s: %d of %d; not: %s' % (file, len(good), len(order), ' '.join(h for h in order if h not in good)), flush=True)
            continue
        start, between, order, good, passed, first = search(program, source, matchwin.start_numbers().get(file, (0, 0, 0)), own, int(given['--wide']))
        if passed and int(given['--own']):                  # other own numbers, at which those are right
            for can, t in others(program, source, passed, int(given['--own']))[:2]:
                now = search(program, source, t, False, int(given['--wide']))
                if len(now[3] & set(now[2])) > len(good & set(order)):
                    start, between, order, good, passed, _ = now
                if not passed:
                    break
        name = write(path, file, start, between)
        print('%s: %d of %d, %d without these fillers%s' % (
            name, len(good & set(order)), len(order), first, '; not: ' + ' '.join(map(simple, passed)) if passed else ''), flush=True)


if __name__ == '__main__':
    main()
