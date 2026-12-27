"""Finds the same function in the three games -> decomp/pairs.txt, and in Fury3 and F!Zone's editor -> decomp/furyedit/pairs.txt.

    python decomp/tools/pair.py [--names]     --names writes the names the games lack, but another has, to symbols.txt

Two functions are the same if they share enough that is rare: strings, constants, variables with a name, and calls from
and to functions already paired. Each round pairs only the clear winners, and the next one builds on them.
"""
import bisect
import collections
import multiprocessing
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import photex  # noqa: E402
from capstone.x86 import X86_OP_IMM, X86_OP_MEM  # noqa: E402

GAMES = ('tv', 'fury3', 'hellbender', 'furyedit')
LIBRARY = {'tv': 0x506b0, 'fury3': 0x450602, 'hellbender': 0x4a9640,
           'furyedit': 0x43f7a2}  # where the run-time library begins
COMMON = (0x80, 0xff, 0x100, 0x8000, 0xffff, 0x10000)


def features(game):
    """{function: size, calls in order, {variable: uses}, set of what identifies it}"""
    photex.game = game
    exe, m = photex.load()
    names, starts = photex.all_names(exe, m), sorted(m.functions)
    imports = getattr(exe, 'imports', {})
    out = {a: (collections.Counter(), [], collections.Counter(), set()) for a in starts}
    for a in sorted(m.ins):
        i = m.ins[a]
        n, calls, variables, has = out[starts[bisect.bisect_right(starts, a) - 1]]
        n['size'] += 1
        if i.mnemonic == 'call' and i.operands[0].type == X86_OP_IMM:
            calls.append(m.thunks.get(i.operands[0].imm, i.operands[0].imm))
            continue
        if i.mnemonic[0] == 'j':
            continue
        fixed = [m.thunks.get(exe.fixups[x], exe.fixups[x]) for x in range(a, a + i.size) if x in exe.fixups]
        for t in fixed:
            if t in m.functions:
                calls.append(t)
            elif t in imports:
                has.add(('string', 'import ' + imports[t]))
            elif t in names:
                has.add(('variable', names[t]))
            else:
                s = photex.string_at(exe, t)
                if s and len(s) > 2:
                    has.add(('string', s))
                variables[t] += 1
        for o in i.operands:
            memory = o.type == X86_OP_MEM
            v = (o.mem.disp if memory else o.imm if o.type == X86_OP_IMM else 0) & 0xffffffff
            if v in fixed or not 0x40 <= v < 0xffffff00 or v in COMMON:
                continue
            if not (memory and v < 0x400 and i.reg_name(o.mem.base) in ('esp', 'ebp')):
                has.add(('constant', v))
    return {a: (f[0]['size'],) + f[1:] for a, f in out.items() if a < LIBRARY[game]}, names


def known(functions, callers, number, variables):
    """What identifies each function, with what is paired so far; number gives a pair the same number in both games."""
    out = {}
    for a, (_, calls, used, has) in functions.items():
        s = out[a] = set(has)
        for t in set(calls):
            if t in number:
                s |= {('calls', number[t]), ('calls', number[t], min(calls.count(t), 3))}
        s |= {('called by', number[t]) for t in callers[a] if t in number}
        s |= {('shares', variables[t]) for t in used if t in variables}
    for a, (_, calls, _, _) in functions.items():
        if a not in number:
            continue
        for i in range(1, len(calls)):
            p, q = calls[i - 1], calls[i]
            if p in number and q in out:
                out[q].add(('after', number[a], number[p], calls[:i].count(p)))
            if q in number and p in out:
                out[p].add(('before', number[a], number[q], calls[i + 1:].count(q)))
    return out


def best(scores, least, margin):
    """{(a, b): score} -> {a: b}, for those that beat every other pairing of a and of b by the margin."""
    rows, columns, out = collections.defaultdict(list), collections.defaultdict(list), {}
    for (a, b), v in scores.items():
        rows[a].append((v, b))
        columns[b].append((v, a))
    for r in columns.values():
        r.sort(reverse=True)
    for a, r in rows.items():
        r.sort(reverse=True)
        v, b = r[0]
        c = columns[b]
        second = max(r[1][0] if len(r) > 1 else 0, c[1][0] if len(c) > 1 else 0)
        if c[0][1] == a and v >= least and v >= margin * second:
            out[a] = b
    return out


def compiled(game):
    """{function of tv: function of the game}, from matchwin.py: the same source compiles to both"""
    path = os.path.join(photex.ROOT, 'decomp', game, 'compiled.txt')
    if game == 'tv' or not os.path.exists(path):
        return {}
    return {int(p[0], 16): int(p[1], 16) for p in (x.split() for x in open(path)) if p and p[0] != '#'}


def anchors(a, b):
    """{function of a: function of b} by way of the source, and from same.txt"""
    x, y = compiled(a), compiled(b)
    out = y if a == 'tv' else {v: y[t] for t, v in x.items() if t in y}
    if b != 'furyedit':
        for line in open(os.path.join(photex.ROOT, 'decomp', 'same.txt')):
            p = line.split()
            if p and p[0] != '#' and '-' not in (p[GAMES.index(a)], p[GAMES.index(b)]):
                out[int(p[GAMES.index(a)], 16)] = int(p[GAMES.index(b)], 16)
    return out


def pair(A, B, rounds=14, na={}, nb={}, sure={}):
    """{function of A: function of B}, {variable of A: variable of B}; na and nb: names, two different ones are no pair"""
    pairs, variables, callers = {}, {}, []
    na, nb = ({a: 'gameMain' if n == 'main' else n for a, n in x.items()} for x in (na, nb))
    nb_at = {n: b for b, n in nb.items()}
    for g in (A, B):
        c = collections.defaultdict(set)
        for a, f in g.items():
            for t in f[1]:
                c[t].add(a)
        callers.append(c)
    for _ in range(rounds):
        ka = known(A, callers[0], {a: a for a in pairs}, {a: a for a in variables})
        kb = known(B, callers[1], {b: a for a, b in pairs.items()}, {b: a for a, b in variables.items()})
        often = collections.Counter(k for s in list(ka.values()) + list(kb.values()) for k in s)
        where = collections.defaultdict(list)
        for b, s in kb.items():
            for k in s:
                where[k].append(b)
        scores = collections.Counter()
        for a, s in ka.items():
            for k in s:
                if often[k] <= 40:
                    for b in where.get(k, ()):
                        scores[a, b] += 1 / max(1, often[k] - 1)
        for a in A:
            if a in na and nb_at.get(na[a]) in B:
                scores[a, nb_at[na[a]]] += 100
        for a, b in sure.items():
            if a in A and b in B:
                scores[a, b] += 1000
        for a, b in list(scores):
            if sure.get(a) != b and na.get(a, nb.get(b)) != nb.get(b, na.get(a)):
                del scores[a, b]
                continue
            x, y = A[a][0], B[b][0]
            scores[a, b] *= .35 + .65 * min(x, y) / max(x, y)
        pairs = best(scores, 1, 1.6)

        votes = collections.Counter()
        for a, b in pairs.items():
            x, y = A[a][2], B[b][2]
            nx, ny = collections.Counter(x.values()), collections.Counter(y.values())
            for t, c in x.items():
                for u, d in y.items():
                    if c == d:
                        votes[t, u] += 1 / (nx[c] * ny[c])
        variables = best(votes, 1, 1.8)
    return pairs, variables


def invert(p):
    return tuple({b: a for a, b in x.items()} for x in p)


def carry(names, links):
    """Gives each function and variable the name its twin has in another game, in symbols.txt"""
    new = [{} for _ in GAMES]
    found = [dict(n) for n in names]
    for _ in range(4):
        for a, b, link in links:
            for x, y in [p for part in link for p in part.items()]:
                for g, u, h, v in ((a, x, b, y), (b, y, a, x)):
                    n = found[g].get(u)
                    if n and v not in found[h] and n not in found[h].values() and n not in ('main', 'gameMain'):
                        found[h][v] = new[h][v] = n
                    elif n and found[h].get(v, n) not in (n, 'gameMain') and g < h:
                        print('two names: %s %x %s, %s %x %s' % (GAMES[g], u, n, GAMES[h], v, found[h][v]))
    for g, x in zip(GAMES, new):
        print(g, len(x), 'new names')
        if x:
            with open(os.path.join(photex.ROOT, 'decomp', g, 'symbols.txt'), 'a', newline='\n') as out:
                out.write('\n# From the other games, by pair.py --names\n')
                out.writelines('%x %s\n' % i for i in sorted(x.items()))


def main():
    with multiprocessing.Pool(4) as pool:
        loaded = pool.map(features, GAMES)
        f = [x[0] for x in loaded]
        n = [x[1] for x in loaded]
        ft, fh, th, fe = pool.starmap(pair, [(f[a], f[b], 14, n[a], n[b], anchors(GAMES[a], GAMES[b])) for a, b in (
            (0, 1), (1, 2), (0, 2), (1, 3))])
    ft = tuple({b: a for a, b in x.items()} for x in ft)
    rows, bad = {}, 0
    for a, t in ft[0].items():
        h, h2 = fh[0].get(a), th[0].get(t)
        if h and h2 and h != h2:
            bad += 1
            print('conflict: tv %x, fury3 %x; hellbender %x or %x' % (t, a, h2, h))
        rows[t, a] = (h if h == h2 or not h2 else h2 if not h else None)
    seen = {h for h in rows.values() if h}
    in_f, in_t = {a for _, a in rows}, {t for t, _ in rows}
    rest = [(None, a, h) for a, h in fh[0].items() if a not in in_f and h not in seen]
    seen |= {h for _, _, h in rest}
    rest += [(t, None, h) for t, h in th[0].items() if t not in in_t and h not in seen]
    rows = sorted([(t, a, h) for (t, a), h in rows.items()], key=lambda r: (r[0] or 1 << 30, r[1] or 0)) + rest
    names = [x[1] for x in loaded]
    with open(os.path.join(photex.ROOT, 'decomp', 'pairs.txt'), 'w', newline='\n') as out:
        out.write('# Made by pair.py. The same function in tv, fury3, hellbender; then its name\n')
        for r in rows:
            n = {names[k][a] for k, a in enumerate(r) if a in names[k]}
            out.write(' '.join('%6s' % ('%x' % a if a else '-') for a in r) + (' ' + '/'.join(sorted(n)) if n else '') + '\n')
    with open(os.path.join(photex.ROOT, 'decomp', 'furyedit', 'pairs.txt'), 'w', newline='\n') as out:
        out.write('# Made by pair.py. The same function in fury3 and furyedit, their instructions, then its name\n')
        for a, b in sorted(fe[0].items(), key=lambda p: p[1]):
            out.write(('%x %x %4d %4d %s' % (a, b, f[1][a][0], f[3][b][0], names[1].get(a) or names[3].get(b) or '')).rstrip() + '\n')
    if '--names' in sys.argv:
        carry(names, [(0, 1, invert(ft)), (1, 2, fh), (0, 2, th), (1, 3, fe)])
    print(len(fe[0]), 'in Fury3 and the editor')
    print(len(rows), 'pairs,', sum(None not in r for r in rows), 'in all three;', bad, 'conflicts')
    print(len(ft[1]), len(fh[1]), len(th[1]), 'variables')


if __name__ == '__main__':
    main()
