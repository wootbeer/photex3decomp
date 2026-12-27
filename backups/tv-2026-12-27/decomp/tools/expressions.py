#!/usr/bin/env python3
"""Compares what the C functions that are not the same yet do, as expressions.   expressions.py [GAME] [-v] [-l] [-n N] [FILE ...] [FUNCTION ...]

It follows the registers, the places on the stack and the stack of the floating point unit through a function, in the program's code and
in ours, and writes down as text, in terms of variables, memory and results of calls: what is stored where, the calls with their
arguments, the comparisons (as "less" or "equal", so a < b is b > a and not a >= b), the switches and the result. Sums
are put into one form, x*4 + x is x*5. What only one of the two has is a difference. GAME is hellbender, fury3 or furyedit.

    P{a|b}      a or b, by the way that led there       L{a}   was a before a loop that changes it
    out(f.1)+8  what f wrote at 8 behind its argument 1 ret(f;x)  the result of f(x)     ARG4, the first argument
    #1a2b3c4d   a long expression, shortened; two are the same if these are

Each file is compiled with N (12) different numbers of symbols before it (docs/FURY3.md) and the nearest counts.
-v: with the long expressions, and all differences instead of the first 8 of each side.  -l: as a list, for decomp/GAME/expressions.txt.

What it doesn't see: the order in which things are done, on which side of a comparison something stands, WHICH variable on the stack a
call gets the address of (&stack), the size of a read (float or double), and what a loop makes of a variable after its first round, only that it is changed.
A difference can be none: the compiler joins the ends of two calls, or keeps a value where the other reads it again.
meaning.py counts, this one says what goes where.
"""
import collections, glob, hashlib, os, random, re, shutil, struct, sys, tempfile

import capstone

import matchwin, photex

GAMES = 'hellbender', 'fury3', 'furyedit'
machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
WHOLE = 'eax ebx ecx edx esi edi ebp esp'.split()
PART = dict(al='eax', bl='ebx', cl='ecx', dl='edx', ah='eax', bh='ebx', ch='ecx', dh='edx', ax='eax', bx='ebx', cx='ecx', dx='edx',
            si='esi', di='edi', bp='ebp')
MARK = 0x10000000       # an address in the code while it is disassembled: MARK + 16 * its place


# --- Expressions: a text, or a sum as {text: factor}, with the number under ''

def number(s):
    try:
        return int(s, 16) if re.match('-?0x', s) else int(s)
    except ValueError:
        return None


def add(a, b, times=1):
    a = dict(a) if isinstance(a, dict) else {a: 1}
    for t, k in (b if isinstance(b, dict) else {b: 1}).items():
        a[t] = a.get(t, 0) + times * k
        if not a[t]:
            del a[t]
    return a


def scale(a, k):
    return add({}, a, k)


def is_number(a):
    return isinstance(a, dict) and not set(a) - {''}


LONG = {}


def short(s):
    if len(s) < 220:
        return s
    name = '#' + hashlib.md5(s.encode()).hexdigest()[:8]
    LONG[name] = s
    return name


def text(a):
    if not isinstance(a, dict):
        return short(a)
    parts = [('' if k == 1 else '-' if k == -1 else '%d*' % k) + short(t) for t, k in sorted(a.items()) if t]
    n = a.get('', 0)
    if n or not parts:
        parts.append('%x' % (n & 0xffffffff) if abs(n) > 9 else str(n))
    return short('(%s)' % ' + '.join(parts)) if len(parts) > 1 else parts[0]


def on_stack(a):
    """How far from the return address, if the sum is a place on the stack"""
    return a.get('', 0) if isinstance(a, dict) and a.get('ESP') == 1 and not set(a) - {'', 'ESP'} else None


def value(a):
    return '&stack' if isinstance(a, dict) and 'ESP' in a else text(a)


def place(a):
    return 'stack + ' + text({t: k for t, k in a.items() if t not in ('', 'ESP')}) if isinstance(a, dict) and 'ESP' in a else text(a)


# --- What a function does

class Function:
    """code: [(place, instruction)]"""
    def __init__(self, code, result=False):
        self.code, self.result, self.effects = code, result, []
        at, heads, self.to = {x[0]: i for i, x in enumerate(code)}, {0}, {}
        for i, (_, t) in enumerate(code):
            m = re.match('j\\w+ L([0-9a-f]+)$', t)
            if m and int(m[1], 16) in at:
                self.to[i] = at[int(m[1], 16)]
                heads.add(self.to[i])
            if t[0] == 'j' or t.startswith('ret'):
                heads.add(i + 1)
        self.heads = sorted(h for h in heads if h < len(code))

    def run(self):
        heads = self.heads
        ends, block = heads[1:] + [len(self.code)], {h: i for i, h in enumerate(heads)}
        before = [[] for _ in heads]
        for i in range(len(heads)):
            last = ends[i] - 1
            if last in self.to:
                before[block[self.to[last]]].append(i)
            if not re.match('jmp|ret', self.code[last][1]) and i + 1 < len(heads):
                before[i + 1].append(i)
        changed = [set() for _ in heads]
        for _ in range(2):              # the first time only for what each loop changes
            after, switch, self.effects = {}, None, []
            for i, h in enumerate(heads):
                self.state = {'esp': {'ESP': 1}, 'fpu': [], 'pushed': (), 'written': {}}
                if i:
                    # nothing jumps to a case of a switch but the table
                    ways = [p for p in before[i] if p < i] or [switch if switch is not None and not before[i] else i - 1]
                    self.state = self.join([after[p] for p in ways])
                    back = [p for p in before[i] if p >= i]
                    for v in set().union(*changed[i:max(back) + 1]) if back else ():
                        if v in self.state and v != 'esp':
                            self.state[v] = 'L{%s}' % text(self.state[v])
                self.changed, self.flags = changed[i], ('?', '?')
                for self.now in range(h, ends[i]):
                    self.step(*self.code[self.now][1].partition(' ')[::2])
                if re.match('jmp dword', self.code[ends[i] - 1][1]):
                    switch = i
                after[i] = self.state
        return self.effects

    def join(self, states):
        out = {}
        for v in set().union(*states):
            have = [s[v] for s in states if v in s]
            if v == 'fpu':
                n = min(map(len, have))
                out[v] = [self.either([f[len(f) - n + k] for f in have]) for k in range(n)]
            elif v == 'written':
                out[v] = {k: x for h in have for k, x in h.items()}
            else:
                out[v] = have[0] if v == 'esp' else () if v == 'pushed' else self.either(have)
        return out

    @staticmethod
    def either(some):
        all_ = {text(x) for x in some}
        if len(all_) == 1:
            return some[0]
        for x in [x for x in all_ if x.startswith('P{')]:       # one of several, joined before
            deep, start, parts = 0, 2, []
            for i, c in enumerate(x):
                deep += (c in '{([') - (c in '})]')
                if deep == 1 and c == '|' or deep == 0 and i == len(x) - 1:
                    parts.append(x[start:i])
                    start = i + 1
            if deep == 0 and start == len(x):
                all_ = all_ - {x} | set(parts)
        return 'P{%s}' % '|'.join(sorted(all_))

    def effect(self, what):
        self.effects.append((what, self.code[self.now][0]))

    def register(self, r):
        return self.state.setdefault(r, 'in_' + r)

    def change(self, v, new):
        self.state[v] = new
        self.changed.add(v)

    def address(self, inside):
        a = {}
        for t in re.split(' (?=[+-] )', inside):
            sign, t = (-1 if t.startswith('- ') else 1), re.sub('^[+-] ', '', t).strip()
            m = re.match(r'(e\w\w)(?:\*(\d))?$', t)
            a = add(a, scale(self.register(m[1]), int(m[2] or 1)) if m else '@' + t if number(t) is None else {'': number(t)}, sign)
        return a

    def get(self, x):
        if x in WHOLE:
            return self.register(x)
        if x in PART:
            v = self.register(PART[x])
            return {'': v.get('', 0) & 0xff} if is_number(v) else text(v)
        m = re.match(r'(?:\w+ ptr )?(?:fs:)?\[(.*)\]$', x)
        if not m:
            return '@' + x if number(x) is None else {'': number(x)}
        a = self.address(m[1])
        k = on_stack(a)
        if k is None:
            return re.sub(r'^\[@(number .*)\]$', r'\1', '[%s]' % place(a))
        if k in self.state:
            return self.state[k]
        if k >= 0:
            return 'ARG%d' % k
        start = max((j for j in self.state['written'] if j <= k), default=k - 256)
        return '%s+%d' % (self.state['written'][start], k - start) if k - start < 256 else 'STACK'

    def put(self, x, new):
        if x in WHOLE:
            return self.change(x, new)
        if x in PART:
            return self.change(PART[x], new if is_number(self.register(PART[x])) else text(new))
        if 'fs:' in x:          # what is on the stack now is for the exceptions
            self.state['pushed'] = ()
            return None
        a = self.address(re.search(r'\[(.*)\]$', x)[1])
        if on_stack(a) is not None:
            return self.change(on_stack(a), new)
        self.effect('%s := %s' % (place(a), value(new)))

    def step(self, op, rest):
        a, state = rest.split(', ') if rest else [], self.state
        if op.startswith('rep'):
            uses = [r for r in WHOLE if r in ('ecx', 'edi') or r == ('esi' if rest[:4] in ('movs', 'cmps') else 'eax')]
            self.effect('%s %s %s' % (op, rest.split(' ')[0], ' '.join('%s=%s' % (r, value(self.register(r))) for r in uses)))
            for r in set(uses) - {'eax'}:
                self.change(r, op + r)
        elif op == 'mov':
            self.put(a[0], self.get(a[1]))
        elif op in ('movsx', 'movzx'):
            self.put(a[0], '%s(%s)' % (op, text(self.get(a[1]))))
        elif op == 'lea':
            self.put(a[0], self.address(re.search(r'\[(.*)\]', a[1])[1]))
        elif op == 'push':
            v, state['esp'] = self.get(a[0]), add(state['esp'], {'': -4})
            self.change(on_stack(state['esp']), v)
            if not (isinstance(v, str) and v.startswith('in_')):        # else a register that is only kept
                state['pushed'] += ((on_stack(state['esp']), value(v), on_stack(v)),)
        elif op == 'pop':
            v = state.get(on_stack(state['esp']), 'POP')
            state['esp'] = add(state['esp'], {'': 4})
            self.put(a[0], v)
        elif op == 'call':
            self.call(text(self.get(rest)) if '[' in rest or rest in WHOLE else rest)
        elif op == 'xor' and a[0] == a[1] or op == 'sub' and a[0] == a[1]:
            self.put(a[0], {})
        elif op in ('add', 'sub'):
            self.result_is(a[0], add(self.get(a[0]), self.get(a[1]), 1 if op == 'add' else -1))
        elif op in ('inc', 'dec'):
            self.result_is(a[0], add(self.get(a[0]), {'': 1 if op == 'inc' else -1}))
        elif op == 'neg':
            self.result_is(a[0], scale(self.get(a[0]), -1))
        elif op == 'shl' and number(a[1]) is not None:
            self.result_is(a[0], scale(self.get(a[0]), 1 << number(a[1])))
        elif op == 'imul' and len(a) > 1:
            x, y = self.get(a[-2]), self.get(a[-1])
            self.put(a[0], scale(x, y.get('', 0)) if is_number(y) else scale(y, x.get('', 0)) if is_number(x) else
                     'mul(%s)' % ', '.join(sorted((text(x), text(y)))))
        elif op in ('imul', 'mul'):
            both = '%s(%s)' % (op, ', '.join(sorted((text(self.get('eax')), text(self.get(a[0]))))))
            self.change('eax', 'low ' + both)
            self.change('edx', 'high ' + both)
        elif op in ('idiv', 'div'):
            both = '%s(%s, %s)' % (op, text(self.get('eax')), text(self.get(a[0])))
            self.change('eax', both)
            self.change('edx', 'rest ' + both)
        elif op == 'cdq':
            self.change('edx', 'sign(%s)' % text(self.get('eax')))
        elif op in ('xor', 'and', 'or', 'sar', 'shr', 'shl', 'sbb', 'adc', 'not', 'shld', 'shrd', 'rol', 'ror'):
            x = [text(self.get(y)) for y in a]
            if op == 'sbb' and a[0] == a[1]:
                x = [self.relation('b')]
            self.result_is(a[0], '%s(%s)' % (op, ', '.join(sorted(x) if op in ('xor', 'and', 'or') else x)))
        elif op == 'xchg':
            x, y = self.get(a[0]), self.get(a[1])
            self.put(a[0], y)
            self.put(a[1], x)
        elif op == 'cmp':
            self.flags = self.get(a[0]), self.get(a[1])
        elif op == 'test':
            x, y = self.get(a[0]), self.get(a[1])
            if a[0] == 'ah' and self.flags[0] == 'fpu':
                self.flags = 'fpu', self.flags[1], number(a[1])
            else:
                self.flags = x if a[0] == a[1] else 'and(%s)' % ', '.join(sorted((text(x), text(y)))), {}
        elif op == 'jmp':
            if '[' in rest:
                self.effect('switch ' + text({t: k for t, k in self.address(re.search(r'\[(.*)\]', rest)[1]).items() if t != '@TABLE'}))
        elif op[0] == 'j':
            self.effect('if ' + self.relation(op[1:]))
        elif op.startswith('set'):
            self.put(a[0], 'is ' + self.relation(op[3:]))
        elif op == 'ret':
            if self.result:
                self.effect('return ' + value(self.register('eax')))
        elif op[0] == 'f':
            self.floating(op, a)
        elif op not in ('nop', 'wait', 'leave', 'cld', 'sahf', 'int3'):
            self.effect('? %s %s' % (op, rest))

    def result_is(self, x, new):
        self.put(x, new)
        self.flags = new, {}

    def call(self, who):
        state, top = self.state, on_stack(self.state['esp'])
        given = [x for x in state['pushed'][::-1] if x[0] >= (top or 0)]
        said = ', '.join(x[1] for x in given)
        self.effect('call %s(%s)' % (who, said))
        state['pushed'], state['written'] = (), dict(state['written'])
        for i, x in enumerate(given):
            if x[2] is not None:
                state['written'][x[2]] = 'out(%s.%d)' % (who, i)
                state.pop(x[2], None)
                self.changed.add(x[2])
        self.change('ecx', 'junk')
        self.change('edx', 'junk')
        self.change('eax', 'ret(%s;%s)' % (who, said))
        takes = re.search(r'@(\d+)', who)       # a function of Windows takes its arguments off
        if takes:
            state['esp'] = add(state['esp'], {'': int(takes[1])})
        for _, t in self.code[self.now + 1:self.now + 8]:       # has it a floating point result?
            if re.match('call|fild|fld|j|ret', t):
                break
            if re.match('fstp|fmul|fadd|fsub|fdiv|fcom', t) and not state['fpu']:
                state['fpu'] = ['ret(%s;%s)' % (who, said)]
                break

    def relation(self, how):
        """What a jump asks, the same for its opposite"""
        x, y = self.flags[:2]
        if x == 'fpu':
            if len(self.flags) < 3:
                return 'floats ' + ' ~ '.join(y)
            mask = self.flags[2] & 0x41
            one, two = y if mask == 1 else y[::-1] if mask == 0x41 else sorted(y)
            return '%s %s %s' % (one, '==' if mask == 0x40 else '<', two)
        if how in ('e', 'ne'):
            z = add(x, y, -1)
            return '0 == ' + min(text(z), text(scale(z, -1)))
        if how in ('s', 'ns'):
            return text(x) + ' < 0'
        if how not in ('l', 'ge', 'b', 'ae'):
            x, y = y, x
        if is_number(x) and not is_number(y):           # 4 < b is not b < 5
            x, y = y, add(x, {'': 1})
        return '%s %s %s' % (text(x), '<' if how in ('l', 'ge', 'g', 'le') else '<unsigned', text(y))

    def floating(self, op, a):
        f = self.state['fpu']

        def index(x):
            return int(x[3]) if '(' in x else 0

        def have(x):
            if x.startswith('st'):
                return f[index(x)] if index(x) < len(f) else 'st?'
            return ('(float) ' if op.startswith('fi') else '') + text(self.get(x))
        arithmetic = re.match('fi?(add|mul|sub|div)(r?)(p?)$', op)
        deep = index(a[0]) if a and a[0].startswith('st') else 1 if op in ('fxch', 'faddp', 'fmulp', 'fsubp', 'fsubrp', 'fdivp', 'fdivrp') else 0
        if op not in ('fld', 'fild', 'fld1', 'fldz'):
            f += ['st?'] * (deep + 1 - len(f))
        if op in ('fld', 'fild'):
            f.insert(0, have(a[0]))
        elif op in ('fld1', 'fldz', 'fldpi'):
            f.insert(0, op)
        elif op in ('fst', 'fstp', 'fist', 'fistp'):
            if a[0].startswith('st'):
                f[deep] = f[0]
            else:
                self.put(a[0], ('(int) ' if 'i' in op else '') + f[0])
            if op[-1] == 'p':
                f.pop(0)
        elif op == 'fxch':
            f[0], f[deep] = f[deep], f[0]
        elif arithmetic:
            what, back, pops = arithmetic.groups()
            to = deep if pops or len(a) == 2 else 0
            x, y = (f[to], f[0]) if pops or len(a) == 2 else (f[0], have(a[0]))
            x, y = map(text, (y, x) if back else (x, y))
            if what in ('add', 'mul'):
                x, y = sorted((x, y))
            f[to] = '{%s %s %s}' % (x, dict(add='+', sub='-', mul='*', div='/')[what], y)
            if pops:
                f.pop(0)
        elif re.match('fu?com|ficom', op):
            f += ['st?'] * (2 - len(f)) if not a else []
            self.flags = 'fpu', (text(f[0]), text(have(a[0]) if a else f[1]))
            del f[:2 if op.endswith('pp') else 1 if op.endswith('p') else 0]
        elif op == 'ftst':
            self.flags = 'fpu', (text(f[0]), 'fldz')
        elif op == 'fpatan':
            f += ['st?'] * (2 - len(f))
            f[:2] = ['atan(%s, %s)' % (text(f[1]), text(f[0]))]
        elif op in ('fchs', 'fabs', 'fsqrt', 'fsin', 'fcos', 'frndint'):
            f[0] = '%s(%s)' % (op[1:], text(f[0]))
        elif op not in ('fnstsw', 'fstsw', 'fnstcw', 'fldcw', 'fwait'):
            self.effect('? ' + op)


# --- The two sides: [(place, instruction with names for the addresses)]

def disassemble(code, names):
    code = bytearray(code)
    for at in names:
        struct.pack_into('<I', code, at, MARK + 16 * at)
    out, at = [], 0
    while at < len(code):
        for i in machine.disasm(bytes(code[at:]), at):
            t = ('%s %s' % (i.mnemonic, i.op_str)).strip()
            for k in range(i.address, i.address + i.size):
                if k in names:
                    if i.op_str.startswith('0x') and i.mnemonic[0] in 'cj':
                        t = '%s %s' % (i.mnemonic, names[k])
                    t = t.replace('0x%x' % (MARK + 16 * k), names[k])
            t = re.sub('^(j\\w+) (?:0x)?([0-9a-f]+)$', r'\1 L\2', t) if i.address + i.size - 4 not in names else t
            out.append((i.address, t))
            at = i.address + i.size
        if at < len(code):
            out.append((at, 'db %02x' % code[at]))
            at += 1
    while out and out[-1][1] in ('nop', 'int3', 'mov edi, edi') or out and re.match(r'lea (e..), \[\1( \+ .*)?\]$', out[-1][1]):
        out.pop()
    return out


def constant(data, code, at):
    """The number for an instruction of the floating point unit"""
    double = code[at - 2] in (0xdc, 0xdd)
    return 'number %r' % struct.unpack('<d' if double else '<f', data[:8 if double else 4])


def ours(p, o, code, relocs, section):
    names, known = {}, set()          # known: our texts, and the addresses that have no text of ours
    for at, name, sec, v, more, relative in relocs:
        if sec < 0 or name == '__except_list':
            continue
        plain = name[1:] if name[0] == '_' else name
        a = next((p.at[x] for x in (name, plain) if x in p.at), None)
        m = re.match('(?:sub|D)_([0-9a-f]+)$', plain)
        a = int(m[1], 16) if m else a
        if sec == section and not relative:
            names[at] = 'TABLE'
        elif name.startswith(('$SG', '??_C@')):
            s = o.sections[sec][0][v + more:].split(b'\0')[0]
            known.add(s)
            names[at] = repr(s)[1:].replace(', ', ',')
        elif sec in o.sections and re.match(r'\$T|_*real', name) and code[at - 2] & 0xf8 == 0xd8:
            names[at] = constant(o.sections[sec][0][v + more:], code, at)
        elif plain.startswith('_imp_'):
            names[at] = plain[6:]
        else:
            names[at] = plain if a is None else '%x' % (a + (0 if relative else more))
            known.add(names[at])
    tables = [x[3] + x[4] for x in relocs if x[2] == section and not x[5] and x[3] + x[4] in names]
    return cut(code, names, tables), known


def theirs(p, a, known):
    b = p.until.get(a, a + 16)
    code, names, tables = p.code[a - p.base:b - p.base], {}, []
    numbers, start = p.exe.sections['.rdata'][:2][::-1]
    for at in range(b - a):
        v = p.exe.fixups.get(a + at)
        if v is None:
            continue
        s = p.bytes(v, 400) or b''
        s = s.split(b'\0')[0]
        if a <= v < b or p.base <= v < p.base + len(p.code) and v not in p.map.functions and v not in p.map.thunks:
            names[at] = 'TABLE'
            tables += [v - a] if a <= v < b and v in p.exe.fixups else []
        elif v in p.exe.imports:
            names[at] = p.exe.imports[v]
        elif v not in p.called and s in known and '%x' % v not in known:
            names[at] = repr(s)[1:].replace(', ', ',')
        elif v not in p.called and start <= v < start + len(numbers) and code[at - 2] & 0xf8 == 0xd8:
            names[at] = constant(p.bytes(v, 8), code, at)
        else:
            names[at] = '%x' % v
    for i in machine.disasm(code, a):
        if i.mnemonic in ('call', 'jmp') and i.size == 5 and i.op_str.startswith('0x'):
            v = int(i.op_str, 16)
            if not a < v < b and (v != a or i.mnemonic == 'call'):
                names[i.address - a + 1] = '%x' % p.map.thunks.get(v, v)
    return cut(code, names, tables)


def cut(code, names, tables):
    n = min(tables) if tables else len(code)
    return disassemble(code[:n], {k: v for k, v in names.items() if k + 4 <= n})


def calls_named(p, effects):
    """The addresses that have names, with them"""
    def name(m):
        v = int(m[0], 16)
        return p.called.get(v, m[0])
    return [(re.sub(r'(?<=@)[0-9a-f]{5,6}\b|(?<=call )[0-9a-f]{5,6}\b|(?<=ret\()[0-9a-f]{5,6}\b|(?<=out\()[0-9a-f]{5,6}\b', name, t), at) for t, at in effects]


# --- All files

def sources():
    """{name of a C file: its path}, the program's own folder before the others"""
    out = {}
    for folder in matchwin.FOLDERS[photex.game]:
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.c')):
            if '%s/%s' % (folder, os.path.basename(f)) not in matchwin.NOT_TAKEN.get(photex.game, ()):
                out[os.path.basename(f)] = f
    return out


def look(p, name, path, n, wanted):
    """[(address, function, effects of the program, only its, effects of ours, only ours)], and how many are not the same"""
    source = open(path, encoding='latin1').read()
    dice, work = random.Random(9), tempfile.mkdtemp()
    fillers = [matchwin.start_numbers().get(name, (0, 0, 0)), (0, 0, 0)]
    while len(fillers) < n:
        fillers.append((dice.randrange(256), dice.choice((0, dice.randrange(32))), dice.randrange(256)))
    best, same = {}, set()
    try:
        for h in glob.glob(os.path.dirname(path) + '/*.h'):
            shutil.copy(h, work)
        for i, some in enumerate(fillers):
            open('%s/v%d.c' % (work, i), 'w', encoding='latin1').write(matchwin.filled(source, *some))
        matchwin.compile_all(work, name)
        for i in range(len(fillers)):
            if not os.path.exists('%s/v%d.obj' % (work, i)):
                continue
            o = matchwin.Object(open('%s/v%d.obj' % (work, i), 'rb').read())
            for f, code, relocs, section in o.functions():
                a, code = p.at.get(f), code.rstrip(b'\x90\xcc')
                if a is None or f in same or wanted and f not in wanted:
                    continue
                if p.compare(a, code, relocs, o, section) is not None and p.ends(a, len(code)):
                    same.add(f)
                    continue
                result = not re.search(r'(?m)^(?:static |__inline )*void (?:\w+ )*%s\(' % f, source)
                mine, known = ours(p, o, code, relocs, section)
                try:
                    have = calls_named(p, Function(mine, result).run())
                    want = calls_named(p, Function(theirs(p, a, known), result).run())
                except (IndexError, TypeError, KeyError, ValueError) as e:
                    best.setdefault(f, (9999, a, f, [('cannot be followed: %r' % e, 0)], [], [], []))
                    continue
                x, y = collections.Counter(t for t, _ in want), collections.Counter(t for t, _ in have)
                left, right = x - y, y - x
                n = sum(left.values()) + sum(right.values())
                if f not in best or n < best[f][0]:
                    best[f] = n, a, f, want, left, have, right
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return sorted(best[f][1:] for f in best if f not in same)


def main():
    args, most = sys.argv[1:], 12
    if '-n' in args:
        most = int(args.pop(args.index('-n') + 1))
        args.remove('-n')
    full, flat = '-v' in args, '-l' in args
    args = [a for a in args if a[0] != '-']
    photex.game = args.pop(0) if args and args[0] in GAMES else 'hellbender'
    p = matchwin.Program()
    p.called, p.until = {a: n for n, a in p.at.items()}, p.map.ends()
    files = sources()
    wanted = {a for a in args if a not in files and a + '.c' not in files}
    names = [a if a in files else a + '.c' for a in args if a not in wanted] or sorted(files)
    looked = found = 0
    if flat:
        print('# Made by expressions.py %s -l: address, function, file, how many of its expressions only the program and only ours has.' % photex.game)
        print('# A place to look at, not always an error: some of these are the same at a number that was not tried.')
    for name in names:
        if wanted and not any(re.search(r'\b%s\(' % w, open(files[name], encoding='latin1').read()) for w in wanted):
            continue
        for a, f, want, left, have, right in look(p, name, files[name], most, wanted):
            looked += 1
            found += bool(left or right)
            if not (left or right) and not wanted:
                continue
            if flat:
                print('%x %s, %s: %d and %d of %d' % (a, f, name, sum(left.values()), sum(right.values()), len(want)))
            else:
                print('%x %-10s %s: %d of %d only the program\'s, %d of %d only ours' % (
                    a, name, f, sum(left.values()), len(want), sum(right.values()), len(have)))
            for who, effects, more in ('program', want, +left), ('ours', have, +right):
                shown = 0
                for t, at in effects:
                    if more.get(t, 0) > 0 and (full or shown < 8):
                        more[t] -= 1
                        shown += 1
                        print('    %-8s%x  %s' % (who, at + (a if who == 'program' else 0), t))
                        if full:
                            print(''.join('            %s = %s\n' % (x, LONG[x]) for x in sorted(set(re.findall('#[0-9a-f]{8}', t)))), end='')
                if sum(more.values()):
                    print('    %-8sand %d more' % (who, sum(more.values())))
            sys.stdout.flush()
    print('%s%d functions are not the same at any of %d numbers; %d of them differ in what they do or how they get there' % (
        '# ' if flat else '', looked, most, found))


if __name__ == '__main__':
    main()
