"""What the table of jumps in FURY3.EXE says about the original names of its functions.

    python decomp/tools/names.py                      every function: how sure our name is the original's
    python decomp/tools/names.py FUNCTION [NAME...]   how well these names would fit in place of our FUNCTION

FURY3.EXE was linked with /INCREMENTAL, so its code begins with a jump to each of the 792 functions. They are in the order of
the linker's table of symbols: by a hash of the name, over 1041 places (linkwin.py, place()). So a function's place among the
jumps says to about 1 in 100 where its original name must have its hash. A wrong name fits only by chance.

The model: every function's hash is equally likely anywhere, and SHARE of our names are right. From the order of all the
functions together follow the chance that each name is the original's, and the places where it can be. SHARE is the one that
explains the order best (with the names shuffled, none is best). The chances were tested on made-up tables. 72 of our first
792 names were right. About 200 of today's were chosen because they fit, out of about 30 tries each, so for these the test here says too much:
decomp/names.new has the chances from the test that counts all tries. One in 100 names fits by chance.
"""
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import linkwin  # noqa: E402
import matchwin  # noqa: E402
import photex  # noqa: E402

PLACES, SHARE, RUNS = 1041, 0.33, 5


def bucket(symbol):
    h = linkwin.place(symbol)
    return h % 2048 if h % 1024 < PLACES - 1024 else h % 1024


def stdcall():
    """{function: the ending of its symbol} for the functions that Windows calls"""
    source = ''.join(open(f).read() for f in glob.glob(os.path.join(photex.ROOT, 'src', 'fury3', '*.c')))
    return {m[1]: '@%d' % (4 * len(m[2].split(','))) for m in re.finditer(
        r'(?m)^\w[\w \*]*\b(?:CALLBACK|WINAPI)\b[ \*]*(\w+)\(([^)]+)\)', source)}


def chances(ours, share=SHARE):
    """ours: the places of our names' hashes in the order of the jumps. For each jump the chance of each place"""
    miss = (1 - share) / PLACES

    def steps(seen):
        # state: place b, the r-th function there. n functions at a place count 1/n!
        rows, state = [], None
        for x in seen:
            new = [[0.0] * RUNS for _ in range(PLACES)]
            before = 1.0 if state is None else 0.0
            for b in range(PLACES):
                w = miss + (share if b == x else 0)
                new[b][0] = before * w
                if state is not None:
                    row = state[b]
                    for r in range(1, RUNS):
                        new[b][r] = row[r - 1] * w / (r + 1)
                    before += sum(row)
            total = sum(map(sum, new))
            state = [[v / total for v in row] for row in new]
            rows.append(state)
        return rows
    forward = steps(ours)
    back = [row[::-1] for row in steps([PLACES - 1 - x for x in reversed(ours)])][::-1]
    out = []
    for i, x in enumerate(ours):
        row = []
        for b in range(PLACES):
            w = miss + (share if b == x else 0)
            # r before and at this one, s after and at it, in the same place
            row.append(sum(f * g * _together(r, s) for r, f in enumerate(forward[i][b]) if f
                           for s, g in enumerate(back[i][b]) if g) / w)
        total = sum(row)
        out.append([v / total for v in row])
    return out


def right(chance, share=SHARE):
    """The chance that a name is the original's, from the chance that the original's hash is at its place"""
    return chance * share / (share + (1 - share) / PLACES)


FACTORIAL = [1, 1, 2, 6, 24, 120, 720, 5040, 40320, 362880, 3628800]


def _together(r, s):
    return FACTORIAL[r + 1] * FACTORIAL[s + 1] / FACTORIAL[r + s + 1]


def main():
    photex.game = 'fury3'
    program, ending = matchwin.Program(), stdcall()
    names = {a: n for n, a in program.at.items()}
    order = [names[t] for t in linkwin.thunks(program.exe).values()]
    places = [bucket('_' + n + ending.get(n, '')) for n in order]
    table = chances(places)
    if len(sys.argv) > 1:
        i = order.index(sys.argv[1])
        row = table[i]
        # the places that hold 95% of the chance
        best = sorted(range(PLACES), key=lambda b: -row[b])
        sure, k = 0, 0
        while sure < .95:
            sure, k = sure + row[best[k]], k + 1
        print('%s: its name must be at %d to %d (our name is at %d)' % (order[i], min(best[:k]), max(best[:k]), places[i]))
        for n in sys.argv[1:]:
            b = bucket('_' + n + ending.get(order[i], ''))
            print('  %-28s at %4d  %5.1f times as likely as by chance' % (n, b, row[b] * PLACES))
        return
    rows = []
    for i, n in enumerate(order):
        rows.append((right(table[i][places[i]]), n))
    said = collections.Counter()
    for chance, n in sorted(rows, reverse=True):
        said['over 90%' if chance > .9 else 'over 50%' if chance > .5 else 'over 5%' if chance > .05 else 'less'] += 1
        print('%3d%%  %s' % (100 * chance, n))
    print('of our %d names about %d are the original\'s; %s' % (
        len(rows), round(sum(c for c, n in rows)), ', '.join('%d %s' % (v, k) for k, v in said.items())))


if __name__ == '__main__':
    main()
