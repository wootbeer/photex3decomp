#!/usr/bin/env python3
"""Writes a function in other ways that mean the same, one change at a time, and says which come nearer to the program.

    python decomp/tools/textorder.py [fury3|furyedit|hellbender] [--kinds LETTERS] [-n N] [--more N] [--show TITLE] FILE.c:FUNCTION ...

The order of the text decides ties that the code does not show: which use of a variable stands first says whether its load is
lifted over a test (WindowProc in Hellbender's mainfrm.cpp: only the order of two cases of a switch). And a test of what is
known already is taken out so late that it still parts the statements on its two sides (OnActivateApp there). The kinds:
  w  the cases of a switch in other orders: all if there are at most 4, else 40 (neighbours, turned round, by chance)
  t  if and else the other way round with the condition turned
  f  a return early against nesting, else after a return or none
  s  statements side by side that have nothing to do with each other changed over, or moved to the front or the back
  c  the sides of a comparison and of && and || (plain variables only)
  a  the conditions that stand around a statement, or that a return before it leaves, asked again there
  m  the factors and terms of whole numbers in other orders
(all but m if --kinds is not given). Each is compiled at N triples of start numbers (6), and what is better at MORE others (32)
is shown: always lacking, logarithm, right (lacking.py says what they mean). --show TITLE prints the function of that title.
It reads C with regular expressions and does not know what a pointer points to: READ what it finds, and take it over only if it
means the same and somebody would write it so. It changes no file."""

import itertools
import os
import random
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import lacking  # noqa: E402
import matchwin  # noqa: E402
import startnumbers  # noqa: E402

KEY = 'if for while switch do else return break continue goto case default sizeof int char unsigned short long void struct BOOL DWORD'.split()


def close(s, i, a='(', b=')'):
    d = 0
    while True:
        if s[i] in '"\'':
            q = s[i]
            i += 1
            while s[i] != q:
                i += 2 if s[i] == '\\' else 1
        elif s[i] == a:
            d += 1
        elif s[i] == b:
            d -= 1
            if not d:
                return i
        i += 1


def ws(s, i):
    while i < len(s):
        if s[i].isspace():
            i += 1
        elif s.startswith('/*', i):
            i = s.index('*/', i) + 2
        else:
            break
    return i


def stmt(s, i):
    """end of the statement at i"""
    i = ws(s, i)
    if s[i] == '{':
        return close(s, i, '{', '}') + 1
    m = re.match(r'(if|for|while|switch)\s*\(', s[i:])
    if m:
        j = stmt(s, close(s, i + m.end() - 1) + 1)
        if m[1] == 'if':
            k = ws(s, j)
            if re.match(r'else\b', s[k:]):
                return stmt(s, k + 4)
        return j
    if re.match(r'do\b', s[i:]):
        j = stmt(s, i + 2)
        return s.index(';', j) + 1
    d = 0
    while s[i] != ';' or d:
        if s[i] in '"\'':
            q = s[i]
            i += 1
            while s[i] != q:
                i += 2 if s[i] == '\\' else 1
        d += (s[i] in '([{') - (s[i] in ')]}')
        i += 1
    return i + 1


def neg(c):
    if re.search(r'&&|\|\||\?|,', c):
        return '!(%s)' % c
    for a, b in (
        ('==', '!='),
        ('!=', '=='),
        ('>=', '<'),
        ('<=', '>'),
    ):
        if a in c:
            return c.replace(a, b)
    if re.search(r'(?<![<>-])[<>](?![<>])', c):
        return re.sub(r'(?<![<>-])([<>])(?![<>])', lambda m: {'<': '>=', '>': '<='}[m[1]], c)
    if re.match(r'!\w[\w.>\[\]-]*(\([^()]*\))?$', c):
        return c[1:]
    if re.search(r'[&|+*/=]| - ', c):
        return '!(%s)' % c
    return '!' + c


def turns(o):
    out = []
    for m in re.finditer(r'\bif\s*\(', o):
        try:
            p = m.end() - 1
            q = close(o, p)
            a0 = ws(o, q + 1)
            a1 = stmt(o, a0)
            k = ws(o, a1)
            if not re.match(r'else\b', o[k:]):
                continue
            b0 = ws(o, k + 4)
            b1 = stmt(o, b0)
        except (IndexError, ValueError):
            continue
        A, B = o[a0:a1], o[b0:b1]
        c = o[p + 1 : q]
        w = lambda x: x if x[0] == '{' else '{ ' + x + ' }'
        out.append(('if ' + c[:34].replace('\n', ' '), o[: m.start()] + 'if (%s) %s else %s' % (neg(c), w(B), w(A)) + o[b1:]))
    return out


def split(o, a, b):
    """statements of the text between a and b: [(start,end)]"""
    L = []
    i = ws(o, a)
    while i < b:
        m = re.match(r'(case\b[^:]*(?:::[^:]*)*|default|\w+)\s*:(?!:)', o[i:b])
        if m and not m[0].startswith(('public', 'private')):
            j = i + m.end()
            L.append((i, j, 'label'))
            i = ws(o, j)
            continue
        if o[i] == ';':
            L.append((i, i + 1, 's'))
            i = ws(o, i + 1)
            continue
        j = stmt(o, i)
        L.append((i, j, 's'))
        i = j
        while i < b and (o[i].isspace() or o.startswith('/*', i) or o.startswith('//', i)):
            if o.startswith('/*', i):
                i = o.index('*/', i) + 2
            elif o.startswith('//', i):
                i = o.index('\n', i)
            else:
                i += 1
    return L


def ends(s):
    return bool(re.search(r'(?:\bbreak|\breturn\b[^;]*|\bcontinue|\bgoto \w+)\s*;\s*\}?\s*$', s)) and not re.match(r'(if|for|while|do|switch)\b', s)


def switches(o, most=40, seed=1):
    out = []
    for m in re.finditer(r'\bswitch\s*\(', o):
        q = close(o, m.end() - 1)
        a = ws(o, q + 1)
        if o[a] != '{':
            continue
        b = close(o, a, '{', '}')
        L = split(o, a + 1, b)
        G = []
        last = None
        for x in L:
            if x[2] == 'label' and (last is None or last != 'label'):
                G.append([])
            if not G:
                break
            G[-1].append(x)
            last = x[2]
        if len(G) < 2:
            continue
        T = []
        # text of each group from its first label to the next group's
        st = [g[0][0] for g in G] + [b]
        good = True
        for k, g in enumerate(G):
            s = o[st[k] : st[k + 1]].rstrip()
            lastst = o[g[-1][0] : g[-1][1]]
            if g[-1][2] == 'label':
                s += ' break;'
            elif not ends(lastst):
                if k < len(G) - 1:
                    good = False if good else good
                    T.append(None)
                    T[-1] = (s, False)
                    continue
                s += ' break;'
            T.append((s, True))
        # those that fall through are glued to the next
        U = []
        acc = ''
        for s, e in T:
            acc += s + '\n'
            if e:
                U.append(acc)
                acc = ''
        n = len(U)
        if n < 2:
            continue
        if n <= 4:
            P = list(itertools.permutations(range(n)))[1:]
        else:
            r = random.Random(seed)
            P = []
            for k in range(most):
                p = list(range(n))
                if k < n - 1:
                    p[k], p[k + 1] = p[k + 1], p[k]  # neighbours first
                elif k == n - 1:
                    p.reverse()
                else:
                    r.shuffle(p)
                P.append(tuple(p))
        for p in P:
            out.append(
                (
                    'switch%d %s' % (o[: m.start()].count('\n'), ''.join('%x' % i if n < 16 else '%d,' % i for i in p)),
                    o[: st[0]] + ''.join(U[i] for i in p) + o[b:],
                )
            )
    return out


def blocks(o):
    st = []
    out = []
    i = 0
    while i < len(o):
        if o[i] in '"\'':
            q = o[i]
            i += 1
            while o[i] != q:
                i += 2 if o[i] == '\\' else 1
        elif o.startswith('/*', i):
            i = o.index('*/', i) + 1
        elif o[i] == '{':
            st.append(i)
        elif o[i] == '}' and st:
            out.append((st.pop(), i))
        i += 1
    return out


def flow(o):
    """early return against nesting"""
    out = []
    B = blocks(o)
    a0 = min(a for a, b in B)
    void = re.match(r'[^{(]*\bvoid\b', o)
    for a, b in B:
        try:
            L = split(o, a + 1, b)
        except Exception:
            continue
        if any(x[2] == 'label' for x in L):
            continue
        for k, (i, j, _) in enumerate(L):
            s = o[i:j]
            m = re.match(r'if\s*\(', s)
            if not m:
                continue
            q = close(s, m.end() - 1)
            c = s[m.end() : q]
            body = s[q + 1 :].strip()
            if re.search(r'\belse\b', body) and stmt(s, 0) == len(s) and re.match(r'else\b', s[ws(s, stmt(s, q + 1)) :]):
                # if A {..return} else rest  <->  without else
                e = stmt(s, q + 1)
                A = s[ws(s, q + 1) : e]
                k2 = ws(s, e) + 4
                R = s[k2:].strip()
                if ends(A):
                    out.append(
                        (
                            'no else ' + c[:24],
                            o[:i]
                            + 'if (%s) %s\n%s'
                            % (c, A, R[1:-1] if R[0] == '{' and not re.search(r'(?m)^\s*(int|char|CString|CRect|unsigned) ', R) else R)
                            + o[j:],
                        )
                    )
                continue
            rest = o[L[k + 1][0] : b] if k + 1 < len(L) else ''
            inner = body[1:-1] if body[0] == '{' else body
            if rest and ends(body) and not re.search(r'(?m)^\s*(CString|CRect|CDC)\b', rest):
                w = body if body[0] == '{' else '{ ' + body + ' }'
                out.append(('else ' + c[:24], o[:i] + 'if (%s) %s else { %s }\n' % (c, w, rest) + o[b:]))
                out.append(('else turned ' + c[:24], o[:i] + 'if (%s) { %s } else %s\n' % (neg(c), rest, w) + o[b:]))
                if a == a0 and void and re.match(r'\{?\s*return\s*;\s*\}?$', body):
                    out.append(('nest ' + c[:24], o[:i] + 'if (%s) { %s }\n' % (neg(c), rest) + o[b:]))
                mr = re.match(r'\{?\s*(return\b[^;]*;)\s*\}?$', body)
                er = re.search(r'\breturn\b[^;]*;\s*$', rest)
                if mr and er and re.sub(r'\s', '', mr[1]) == re.sub(r'\s', '', er[0]):
                    out.append(('nest ' + c[:24], o[:i] + 'if (%s) { %s }\n%s\n' % (neg(c), rest[: er.start()], er[0]) + o[b:]))
            if a == a0 and void and k == len(L) - 1 and not ends(body):
                out.append(('early ' + c[:24], o[:i] + 'if (%s)\n return;\n%s\n' % (neg(c), inner) + o[b:]))
            if a == a0 and k == len(L) - 2 and re.match(r'return\b', o[L[-1][0] :]) and not ends(body):
                r = o[L[-1][0] : L[-1][1]]
                if (
                    re.match(r'return\s*(\d+|\w+)?\s*;', r)
                    and not re.search(r'\b%s\b' % re.escape(re.sub(r'return|;|\s', '', r) or '@@'), inner)
                    or re.match(r'return\s*\d*\s*;', r)
                ):
                    out.append(('early ' + c[:24], o[:i] + 'if (%s)\n %s\n%s\n%s\n' % (neg(c), r, inner, r) + o[b:]))
            # a last if with a return at its end, taken out: if (c) {A; return x;} return x;
    return out


def rw(s):
    """names written, names read, whether it calls or leaves"""
    x = re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', ' ', s, flags=re.S)
    call = bool(re.search(r'\b(?!(?:if|for|while|switch|return|sizeof)\b)[A-Za-z_]\w*\s*\(', x)) or 'delete' in x or 'new ' in x
    leave = bool(re.search(r'\b(return|break|continue|goto|case|default)\b', x))
    W = set()
    for m in re.finditer(r'([\w.\[\]>()+* -]*?)\s*(?:[-+*/|&^]|<<|>>)?=(?!=)', x):
        if x[m.end() - 2 : m.end() - 1] in '<>!=' and x[m.end() - 3 : m.end() - 2] != x[m.end() - 2 : m.end() - 1]:
            continue
        t = m[1]
        W |= set(re.findall(r'[A-Za-z_]\w*', re.sub(r'\[[^\]]*\]', '', t)))
    for m in re.finditer(r'(?:\+\+|--)\s*([\w.>\[\]-]+)|([\w.>\[\]-]+?)\s*(?:\+\+|--)', x):
        W |= set(re.findall(r'[A-Za-z_]\w*', m[1] or m[2]))
    ptr = bool(re.search(r'(?:^|[;{(,])\s*\*', x))
    R = set(re.findall(r'[A-Za-z_]\w*', x)) - set(KEY)
    return W, R, call, leave, ptr


def swaps(o):
    out = []
    D = set()
    for a, b in blocks(o):
        try:
            L = split(o, a + 1, b)
        except Exception:
            continue
        S = []
        for i, j, k in L:
            s = o[i:j]
            decl = (
                re.match(r'(?:extern |static |const |unsigned |struct )*[A-Za-z_]\w*[ *]+[A-Za-z_][\w \[\]*,.+=-]*;$', s)
                and not re.match(r'(return|goto|delete|else)\b', s)
                or re.match(r'(CString|CRect|RECT|char|int|unsigned|HDC|DWORD|CDC|struct|static|extern)\b', s)
            )
            S.append((i, j, s, None if k == 'label' or decl or s == ';' else rw(s)))

        def free(x, y):
            if not x[3] or not y[3]:
                return False
            (w1, r1, c1, l1, p1), (w2, r2, c2, l2, p2) = x[3], y[3]
            if l1 or l2 or c1 or c2 or p1 or p2:
                return False
            return not (w1 & (r2 | w2) or w2 & (r1 | w1))

        for k in range(len(S) - 1):
            if free(S[k], S[k + 1]):
                x, y = S[k], S[k + 1]
                out.append(
                    ('swap %d %s' % (o[: x[0]].count('\n'), x[2][:18].replace('\n', ' ')), o[: x[0]] + y[2] + o[x[1] : y[0]] + x[2] + o[y[1] :])
                )
            # a statement to the front of all that it may pass
            f = k + 1
            while f > 0 and free(S[f - 1], S[k + 1]):
                f -= 1
            if f < k:
                y = S[k + 1]
                x = S[f]
                out.append(
                    ('front %d %s' % (o[: y[0]].count('\n'), y[2][:18].replace('\n', ' ')), o[: x[0]] + y[2] + '\n' + o[x[0] : y[0]] + o[y[1] :])
                )
            f = k
            while f + 1 < len(S) and free(S[k], S[f + 1]):
                f += 1
            if f > k + 1:
                x = S[k]
                y = S[f]
                out.append(
                    ('back %d %s' % (o[: x[0]].count('\n'), x[2][:18].replace('\n', ' ')), o[: x[0]] + o[x[1] : y[1]] + '\n' + x[2] + o[y[1] :])
                )
    return out


def sides(o):
    out = []
    at = r"(?:[\w.]|->|\[[^\[\]()]*\])+"
    for m in re.finditer(r'(?:(?<=[(&|] )|(?<=\())(%s) (==|!=|<=|>=|<|>) (-?%s)(?= [&|]|\))' % (at, at), o):
        if re.match(r'(-?\d|[A-Z][A-Z_0-9]+$|0x)', m[3]) or re.match(r'\d', m[1]):
            continue
        out.append(
            (
                'side %d %s' % (o[: m.start()].count('\n'), m[0][:26]),
                o[: m.start()] + '%s %s %s' % (m[3], {'<': '>', '>': '<', '<=': '>=', '>=': '<='}.get(m[2], m[2]), m[1]) + o[m.end() :],
            )
        )
    pure = r'(?:!?[A-Za-z_]\w*|[A-Za-z_]\w* (?:==|!=|<=|>=|<|>) -?\w+)'
    for m in re.finditer(r'(?:(?<=[(&|] )|(?<=\())(%s) (&&|\|\|) (%s)(?= (?:&&|\|\|)|\))' % (pure, pure), o):
        aft = o[m.end() : m.end() + 4].strip()[:2]
        bef = o[m.start() - 3 : m.start() - 1]
        if m[2] == '||' and (aft == '&&' or bef == '&&'):
            continue
        out.append(('&& %d %s' % (o[: m.start()].count('\n'), m[0][:30]), o[: m.start()] + m[3] + ' ' + m[2] + ' ' + m[1] + o[m.end() :]))
    return out


CALL = re.compile(r'\b(?!if\b|while\b|for\b|switch\b|return\b|sizeof\b)[A-Za-z_]\w*\s*\(')
ASG = (
    lambda s: set(re.findall(r'([A-Za-z_]\w*)(?:\s*\[[^\]]*\])*\s*(?:[-+*/|&^]|<<|>>)?=(?!=)', s))
    | set(re.findall(r'([A-Za-z_]\w*)(?:\[[^\]]*\])*\s*(?:\+\+|--)', s))
    | set(re.findall(r'(?:\+\+|--)\s*([A-Za-z_]\w*)', s))
)


def impure(c):
    return bool(CALL.search(c) or ASG(c) or '{' in c)


def conj(c, op='&&'):
    out = []
    d = 0
    k = 0
    i = 0
    while i < len(c):
        if c[i] in '([':
            d += 1
        elif c[i] in ')]':
            d -= 1
        elif d == 0 and c.startswith(op, i):
            out.append(c[k:i].strip())
            i += 2
            k = i
            continue
        elif d == 0 and op == '&&' and c.startswith('||', i):
            return [c.strip()]
        elif d == 0 and c[i] == '?':
            return [c.strip()]
        i += 1
    out.append(c[k:].strip())
    return out


def pures(L):
    k = max([i for i, c in enumerate(L) if impure(c)] + [-1])
    return [c for c in L[k + 1 :]]


def facts_of(c, yes):
    c = ' '.join(c.split())
    if yes:
        return pures(conj(c))
    if '||' in c and '&&' not in c:
        return [neg(x) for x in pures(conj(c, '||'))]
    return [] if impure(c) else [neg(c)] if '&&' not in c or '||' not in c else []


def again(o, most=200, wrap=True):
    out = []
    b0 = min(a for a, b in blocks(o))
    loc = set(re.findall(r'[A-Za-z_]\w*', o[:b0])) | {
        x for d in re.findall(r'^\s+(?:unsigned |const |struct )?[A-Za-z_]\w* [*\w, \[\]=]*;', o[b0:], re.M) for x in re.findall(r'\w+', d)
    }
    taken = set(re.findall(r'(?<!&)&\s*([A-Za-z_]\w*)\b(?!\s*(?:->|\[))', o))
    ids = lambda f: set(re.findall(r'[A-Za-z_]\w*', f))

    def keep(F, s):
        c = CALL.search(s)
        a = ASG(s)
        st = bool(re.search(r'(?:->|\*|\])[^;=]*[^=!<>]=(?!=)', s))
        return [
            f
            for f in F
            if not (ids(f) & a)
            and not (c and not (ids(f) <= loc - taken and not re.search(r'->|\*|\[', f)))
            and not (st and re.search(r'->|\*|\[', f))
        ]

    def par(c):
        return '(' + c + ')' if re.search(r'&&|\|\||\?|=(?!=)', c) else c

    def one(i, j, F):
        """statement o[i:j]; returns the facts behind it"""
        s = o[i:j]
        ln = o[:i].count('\n')
        m = re.match(r'if\s*\(', s)
        for f in F:
            if m:
                q = close(s, m.end() - 1)
                c = s[m.end() : q]
                if f in conj(' '.join(c.split())):
                    pass
                else:
                    out.append(('again %d %s && ..' % (ln, f), o[:i] + 'if (%s && %s)' % (par(f), par(c)) + s[q + 1 :] + o[j:]))
                    (
                        out.append(('again %d .. && %s' % (ln, f), o[:i] + 'if (%s && %s)' % (par(c), par(f)) + s[q + 1 :] + o[j:]))
                        if not impure(c)
                        else None
                    )
            elif (
                wrap
                and not re.match(r'(?:case|default|break|continue|return|goto|else)\b|[{;}]', s)
                and not re.match(r'(?:const |unsigned |struct )*[A-Za-z_]\w*\s*[ *]+[A-Za-z_]\w*\s*(?:[=;,\[]|\()[^;]*;', s)
            ):
                out.append(('again %d if (%s)' % (ln, f), o[:i] + 'if (%s) { %s }' % (f, s) + o[j:]))
        if m:
            q = close(s, m.end() - 1)
            c = s[m.end() : q]
            G = keep(F, c) if impure(c) else F
            x = ws(o, i + q + 1)
            y = stmt(o, x) if o[x] != '{' else close(o, x, '{', '}') + 1
            body(x, y, G + facts_of(c, True))
            z = ws(o, y)
            ee = ''
            if o.startswith('else', z) and z < j:
                w = ws(o, z + 4)
                ee = o[w:j]
                body(w, j, G + facts_of(c, False))
            R = keep(F, s)
            if not ee and ends(o[x:y].strip('{} \n')) or not ee and re.search(r'(?:return[^;]*|break|continue);\s*\}?\s*$', o[x:y]):
                R = G + facts_of(c, False)
            return R
        m = re.match(r'(while|for|switch)\s*\(', s)
        if m:
            q = close(s, m.end() - 1)
            x = ws(o, i + q + 1)
            G = keep(F, s)
            if m[1] == 'while':
                G = G + facts_of(s[m.end() : q], True)
            body(x, j, G)
            return keep(F, s)
        if s[:1] == '{':
            return body(i, j, F)
        if re.match(r'(do|try|catch)\b', s):
            return keep(F, s)
        return keep(F, s)

    def body(x, y, F):
        if o[x] != '{':
            return one(x, y, F)
        for f in F:
            if o[x + 1 : y - 1].strip():
                out.append(('again body %d if (%s)' % (o[:x].count('\n'), f), o[:x] + '{ if (%s) ' % f + o[x:y] + ' }' + o[y:]))
        try:
            L = split(o, x + 1, y - 1)
        except Exception:
            return []
        for a, b, k in L:
            if k == 'label':
                F = []
                continue
            F = one(a, b, F)
        return F

    body(b0, len(o.rstrip()), [])
    seen = set()
    res = []
    for a, x in out:
        z = re.sub(r'\s+', '', x)
        if z not in seen:
            seen.add(z)
            res.append((a, x))
    if len(res) > most:
        random.Random(1).shuffle(res)
        res = res[:most]
    return res


P = r'(?:[A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*|\d+)'


def muls(o):
    out = []
    for m in re.finditer(r'(?<![\w.>/*%%)])(%s(?: \* %s)+)(?![\w.(\[/*%%])(?! [*/%%])' % (P, P), o):
        pre = o[: m.start()].rstrip()
        if pre.endswith(('/', '%')) or re.search(r'\b(?:char|int|short|long|void|float|double|[A-Z_]{3,}) \* ', m[1] + ' '):
            continue
        fs = m[1].split(' * ')
        if len(fs) > 4:
            continue
        for p in list(itertools.permutations(fs))[1:]:
            out.append(('mul %d %s' % (o[: m.start()].count('\n'), ' * '.join(p)), o[: m.start()] + ' * '.join(p) + o[m.end() :]))
        if len(fs) == 3:
            for p in itertools.permutations(fs):
                out.append(('mul( %d %s' % (o[: m.start()].count('\n'), ' * '.join(p)), o[: m.start()] + '%s * (%s * %s)' % p + o[m.end() :]))
    # sums: statement  x = a + b + c;
    for m in re.finditer(r' = ([^;=?<>&|]+\+[^;=?<>&|]+);', o):
        e = m[1]
        d = 0
        k = 0
        L = []
        ok = True
        for i, c in enumerate(e):
            if c in '([':
                d += 1
            elif c in ')]':
                d -= 1
            elif d == 0 and c == '+' and e[i + 1 : i + 2] == ' ':
                L.append(e[k:i].strip())
                k = i + 1
            elif d == 0 and c == '-' and e[i + 1 : i + 2] == ' ':
                ok = False
        L.append(e[k:].strip())
        if not ok or not 2 <= len(L) <= 4 or any(CALL.search(x) for x in L) or '"' in e:
            continue
        for p in list(itertools.permutations(L))[1:]:
            out.append(('sum %d %s' % (o[: m.start()].count('\n'), ' + '.join(p)), o[: m.start()] + ' = ' + ' + '.join(p) + o[m.end() - 1 :]))
    return out


KINDS = (('w', switches), ('t', turns), ('f', flow), ('s', swaps), ('c', sides), ('a', again), ('m', muls))


def forms(o, kinds):
    """[(title, text of the function)] of one change each"""
    seen, out = {re.sub(r'\s+', '', o)}, []
    for k, g in KINDS:
        if k in kinds:
            for title, text in g(o):
                z = re.sub(r'\s+', '', text)
                if z not in seen:
                    seen.add(z)
                    out.append((title, text))
    return out


def judged(file, function, texts, tries):
    """[(always lacking, logarithm, right) or None if it does not compile] of these versions of the file"""
    out = []
    for start in range(0, len(texts), 8):
        some = texts[start : start + 8]
        objects, _ = lacking.compiled(file, [matchwin.filled(x, *t) for x in some for t in tries])
        for i in range(len(some)):
            r = None
            for t, o in zip(tries, objects[i * len(tries) : (i + 1) * len(tries)]):
                if o is None:
                    r = None
                    break
                same = set(startnumbers.same(lacking.program, o))
                for name, code, relocs, _ in o.functions():
                    if lacking.program.at.get(name) and lacking.is_it(name, function):
                        r = r or lacking.Result(name)
                        r.add(t, lacking.ours(code, relocs), name in same)
            if r:
                r.judge()
            out.append(r and (len(r.always), r.logarithm, r.right))
    return out


def sweep(file, function, kinds='wtfsca', n=6, more=32, show=None):
    text = lacking.read(lacking.where[file])
    o = lacking.function_text(text, function)
    all_ = forms(o, kinds)
    for title, x in all_:
        if title == show:
            print(x)
    if show or not all_:
        return
    now, *others = judged(file, function, [text] + [text.replace(o, x) for _, x in all_], lacking.numbers(n, 31))
    if now is None:
        print('%s:%s does not compile, or the program has no such function' % (file, function))
        return
    better = [
        (v[1] - (v[2] > now[2]) / 2, title, x)
        for (title, x), v in zip(all_, others)
        if v and (v[0] < now[0] or v[1] < now[1] - 0.12 or v[2] > now[2] + 1)
    ]
    better = sorted(better, key=lambda b: b[0])[:6]
    print(
        '%s:%s %d forms, %d do not compile; now %d lacking, log %.2f, right %d of %d'
        % ((file, function, len(all_), others.count(None)) + now + (n,)),
        flush=True,
    )
    if better:
        now, *others = judged(file, function, [text] + [text.replace(o, x) for _, _, x in better], lacking.numbers(more, 77))
        print('  at %d others: now %d lacking, log %.2f, right %d' % ((more,) + now))
        for (_, title, _), v in zip(better, others):
            if v and (v[0] < now[0] or v[1] < now[1] - 0.1 or v[2] > now[2] + 2):
                print('  %-40s %d lacking, log %.2f, right %d' % ((title,) + v), flush=True)


def main():
    args, game, options, wanted = sys.argv[1:], 'hellbender', {}, []
    names = {'--kinds': 'kinds', '-n': 'n', '--more': 'more', '--show': 'show'}
    while args:
        a = args.pop(0)
        if a in ('fury3', 'furyedit', 'hellbender'):
            game = a
        elif a in names and args:
            options[names[a]] = int(args.pop(0)) if a in ('-n', '--more') else args.pop(0)
        elif re.match(r'[\w.]+\.c(?:pp)?:.', a):
            wanted.append(a.split(':', 1))
        else:
            sys.exit(__doc__)
    if not wanted:
        sys.exit(__doc__)
    lacking.setup(game)
    for file, function in wanted:
        sweep(file, function, **options)


if __name__ == '__main__':
    main()
