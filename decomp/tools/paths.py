"""Follows our code of a function and the program's at the same time, jump by jump. Used by meaning.py.

Both start at the first instruction. Up to the next branch each side gives a list of what it does that can be seen from outside:
calls with their arguments, stores to variables and through pointers. Then both have to ask the same question, and each answer is
followed on both sides. So it does not matter where a block lies, which registers are used, or whether the compiler has shared the
end of two paths or has written it twice.

A value is a sum: {thing: factor} and a number. A thing is a parameter, what lies in memory at a value, a result of a call, or an
operation on values. A loop is gone through once, with the values of the first time. What is not known is equal to everything, so
this finds errors, but does not prove that there are none.
"""
import collections
import functools
import re
import struct

import capstone
from capstone import x86

machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
machine.detail = True
MOST = 4000                             # pairs of places, then a function is left
FRAME = ('frame',)                      # the place of the stack pointer at the start
CODE = ('code',)                        # the start of the function
BIG = {}                                # register: (the whole one, size, is it the second byte?)
for _i, _n in enumerate('eax ecx edx ebx esp ebp esi edi'.split()):
    BIG[_n] = (_n, 4, 0)
    BIG[_n[1:]] = (_n, 2, 0)
    if _i < 4:
        BIG[_n[1] + 'l'], BIG[_n[1] + 'h'] = (_n, 1, 0), (_n, 1, 1)


# ---- values: (number, ((thing, factor), ...)), the things sorted

def number(n):
    n &= 0xffffffff
    return n - (1 << 32) if n >> 31 else n


def plain(n):
    return number(n), ()


def thing(*t):
    return 0, ((t, 1),)


UNKNOWN = thing('?')


@functools.lru_cache(None)
def weight(v):
    """How many things there are in a value, so that none grows without end; unknown ones count for a thousand"""
    if not isinstance(v, tuple):
        return 0
    if v and v[0] == '?':
        return 1000
    return (1 if v and isinstance(v[0], str) else 0) + sum(weight(x) for x in v)


def known(v):
    return weight(v) < 1000


def short(v):
    return v if weight(v) < 60 else UNKNOWN


def plus(a, b, k=1):
    d = dict(a[1])
    for t, f in b[1]:
        d[t] = number(d.get(t, 0) + f * k)
    return number(a[0] + b[0] * k), tuple(sorted(((t, f) for t, f in d.items() if f), key=repr))


def times(a, k):
    if k > 1 and k & k - 1 == 0 and a[0] == 0 and len(a[1]) == 1 and a[1][0][1] == 1 and a[1][0][0][0] == '|':
        return op('|', *(times(x, k) for x in a[1][0][0][1:]))
    return plus((0, ()), a, k)


def op(name, *values):
    """An operation that the sum doesn't know"""
    if name in '&|^':
        # A list too: all that isn't a number, and one number at the end
        parts, some = [], {'&': -1}.get(name, 0)
        for v in values:
            t = v[1][0][0] if v[0] == 0 and len(v[1]) == 1 and v[1][0][1] == 1 else ()
            for x in t[1:] if t[:1] == (name,) else [v]:
                if x[1]:
                    parts.append(x)
                else:
                    some = some & x[0] if name == '&' else some | x[0] if name == '|' else some ^ x[0]
        if not parts:
            return plain(some)
        if any(not known(v) for v in parts):
            return UNKNOWN
        if name == '&':
            some &= 0xffffffff
            if some == 0:
                return plain(0)
            if some & some + 1 == 0 and some < 0xffffffff:
                bits = some.bit_length()
                v = parts[0]
                for x in parts[1:]:
                    v = op('&', v, x)
                v = lowest(v, bits)
                if not v[1]:
                    return v
                t = v[1][0][0]
                if v[0] == 0 and len(v[1]) == 1 and v[1][0][1] == 1:
                    if t[0] == 'm' and bits in (8, 16, 32) and bits <= 8 * t[2]:
                        return memory(t[1], bits // 8)
                    if t[0] == 'm' and bits >= 8 * t[2]:
                        return v
                    if t[0] == '&':
                        return short((0, (((*t[:-1], plain(t[-1][0] & some)) if not t[-1][1] else (*t, plain(some)), 1),)))
                return short(thing('&', v, plain(some)))
        some = number(some)
        parts = sorted(set(parts), key=repr) if name != '^' else \
            sorted((x for x, n in collections.Counter(parts).items() if n % 2), key=repr)
        if name == '|' and some == -1:
            return plain(-1)
        if name == '^' and some == -1 and len(parts) == 1:
            return plus(plain(-1), parts[0], -1)
        if some != (-1 if name == '&' else 0):
            parts.append(plain(some))
        if len(parts) < 2:
            return parts[0] if parts else plain(some)
        values = parts
    elif name == '*':
        a, b = values
        if not a[1] or not b[1]:
            return times(b, a[0]) if not a[1] else times(a, b[0])
        values = sorted(values, key=repr)
    elif name in ('sar', 'shr') and not values[1][1]:
        a, n = values[0], values[1][0] & 31
        if not a[1]:
            return plain(a[0] >> n if name == 'sar' else (a[0] & 0xffffffff) >> n)
        # A sum of which all parts are multiples: (x * 4) >> 2 stays, as it may have run over
        values = a, plain(n)
    if any(not known(v) for v in values):
        return UNKNOWN
    return short(thing(name, *values))


def of_floats(kind, a, b):
    """Sums and products as lists, so that the order doesn't count: ('fadd', parts) and ('fmul', parts)"""
    if kind == 'sub':
        kind, b = 'add', negative(b)
    if kind == 'div':
        return short(thing('fdiv', a, b))
    parts = []
    for v in (a, b):
        t = v[1][0][0] if v[0] == 0 and len(v[1]) == 1 and v[1][0][1] == 1 else ()
        parts += t[1:] if t[:1] == ('f' + kind,) else [v]
    return short(thing('f' + kind, *sorted(parts, key=repr)))


def negative(v):
    t = v[1][0][0] if v[0] == 0 and len(v[1]) == 1 and v[1][0][1] == 1 else ()
    if t[:1] == ('fchs',):
        return t[1]
    if t[:1] == ('fadd',):
        return thing('fadd', *sorted((negative(x) for x in t[1:]), key=repr))
    return thing('fchs', v)


def memory(at, size):
    if not known(at):
        return UNKNOWN
    return short(thing('m', at, size))


@functools.lru_cache(None)
def lowest(v, bits):
    """A value of which only the lowest bits count, made as simple as it can be"""
    out = plain(v[0] & (1 << bits) - 1)
    for t, f in v[1]:
        if f % (1 << bits) == 0:
            continue
        x = 0, ((t, 1),)
        if t[0] == '&' and not t[-1][1]:
            most = t[-1][0] & (1 << bits) - 1
            if most == 0:
                continue
            if most == (1 << bits) - 1:
                x = op('&', *(lowest(v, bits) for v in t[1:-1])) if len(t) > 3 else lowest(t[1], bits)
        elif t[0] in ('|', '^', '&'):
            x = op(t[0], *(lowest(v, bits) for v in t[1:]))
        elif t[0] in ('signed1', 'signed2') and bits <= 8 * int(t[0][-1]):
            x = lowest(t[1], bits)
        out = plus(out, x, f)
    return number(out[0] & (1 << bits) - 1), out[1]


def low(v, size):
    """The lowest bytes of a value, as a number of its own"""
    if size == 4:
        return v
    if known(v):
        v = lowest(v, 8 * size)
    if not v[1]:
        return plain(v[0] & ((1 << 8 * size) - 1))
    return op('&', v, plain((1 << 8 * size) - 1))


def signed(v, size):
    if not v[1]:
        k = 8 * size
        return plain((v[0] & (1 << k) - 1) - ((v[0] >> k - 1 & 1) << k))
    v = low(v, size)
    return op('signed%d' % size, v)


@functools.lru_cache(None)
def reads(v):
    """Does it have something from memory, which may change?"""
    return isinstance(v, tuple) and (v[:1] == ('m',) or any(reads(x) for x in v))


def in_frame(v):
    return any(t == FRAME for t, _ in v[1])


def is_sum(v):
    return isinstance(v, tuple) and len(v) == 2 and isinstance(v[0], int) and isinstance(v[1], tuple)


@functools.lru_cache(None)
def equal(a, b):
    """Is our value a the program's value b, as far as is known?"""
    if a == b:
        return True
    if not isinstance(a, tuple) or not isinstance(b, tuple):
        return False
    if not known(a) or not known(b):
        return True
    if is_sum(a) and is_sum(b):
        # The frame may be laid out in another way, and the code too
        if any(t in (FRAME, CODE) for t, _ in a[1]) and any(t in (FRAME, CODE) for t, _ in b[1]):
            return True
        # A text of the program may be a part of a variable: ('constant', text, address)
        number = plain(b[0])
        for t, f in b[1]:
            number = plus(number, plain(t[2]) if t[0] == 'constant' and len(t) == 3 else (0, ((t, 1),)), f)
        return any(a[0] == x[0] and len(a[1]) == len(x[1]) and all_found(a[1], x[1]) for x in dict.fromkeys((b, number)))
    if a[:1] == b[:1] == ('constant',):
        return a[1] == b[1]
    if a[:1] == b[:1] == ('result',) and 'many' in (a[3], b[3]):
        return a[1:3] == b[1:3]
    if len(a) != len(b):
        return False
    if a[:1] == b[:1] and a[:1] in (('fadd',), ('fmul',), ('*',), ('&',), ('|',), ('^',)):
        return all_found([(x, 1) for x in a[1:]], [(x, 1) for x in b[1:]])
    return all(equal(x, y) for x, y in zip(a, b))


def all_found(some, others):
    left = list(others)
    for t, f in some:
        k = next((k for k, (u, g) in enumerate(left) if f == g and equal(t, u)), None)
        if k is None:
            return False
        left.pop(k)
    return True


# ---- the state of one side

class State:
    __slots__ = 'regs', 'stack', 'float', 'flags', 'escaped', 'pending', 'carry', 'results', 'stored', 'set', 'facts'

    def copy(self):
        s = State()
        s.regs, s.stack, s.float = dict(self.regs), dict(self.stack), list(self.float)
        s.results, s.stored, s.set = collections.Counter(self.results), dict(self.stored), self.set
        s.facts = dict(self.facts)
        s.flags, s.escaped, s.pending, s.carry = self.flags, set(self.escaped), self.pending, self.carry
        return s


def first():
    s = State()
    s.regs = {r: thing('at start', r) for r in 'eax ecx edx ebx ebp esi edi'.split()}
    s.regs['esp'] = (0, ((FRAME, 1),))
    s.stack, s.float, s.flags, s.escaped, s.pending, s.carry = {}, [], None, set(), 0, None
    s.results, s.stored, s.set = collections.Counter(), {}, False
    s.facts = {}                            # what was asked on the way here: {question: answer}
    return s


def nothing():
    """In the middle of a function: nothing is known, the frame's place neither"""
    s = first()
    s.regs = dict.fromkeys(s.regs, UNKNOWN)
    s.regs['esp'] = (-0x100000, ((FRAME, 1),))
    s.float = [UNKNOWN] * 8
    return s


class Side:
    """One of the two codes.

    code: its bytes, without tables. places: {offset of an address in the code: its value, see above}.
    entries: {offset of an address in a table: the offset where it goes}. data: the bytes with the tables of cases.
    call(offset) -> (name or None, how many bytes of parameters it takes away itself or None). leaves(offset): does a
    jump go to another function? constant(value, size) -> bytes.
    known_as(name): its name in the C library
    """
    def __init__(self, code, places, entries, tables, call, leaves, constant, known_as):
        self.data, self.places, self.entries = code, places, entries
        self.call, self.leaves, self.constant = call, leaves, constant
        self.known_as = known_as
        self.code, self.been = {}, set()
        for i in machine.disasm(code[:tables[0]] if tables else code, 0):
            self.code[i.address] = i

    def address(self, i, value, size_at):
        """A number in an instruction: with a relocation it is an address"""
        for k in range(size_at, size_at + 4):
            if k in self.places and k == size_at:
                return self.places[k]
        return plain(value)

    def where(self, s, i, o):
        """The address of an operand in memory"""
        m = o.mem
        if m.segment == x86.X86_REG_FS:
            return None
        at = plain(m.disp)
        if i.disp_offset and i.disp_size == 4:
            at = self.address(i, m.disp, i.address + i.disp_offset)
        if m.base:
            at = plus(at, s.regs[i.reg_name(m.base)])
        if m.index:
            at = plus(at, times(s.regs[i.reg_name(m.index)], m.scale))
        return at

    def read(self, s, at, size):
        if at is None:
            return UNKNOWN
        if in_frame(at):
            if len(at[1]) > 1:
                return UNKNOWN
            if (at[0], size) in s.stack:
                return s.stack[at[0], size]
            for (p, n), v in s.stack.items():
                if p <= at[0] < p + n:
                    return low(v, size) if p == at[0] and size < n else UNKNOWN
            if at[0] > 0 and at[0] not in s.escaped:
                return thing('parameter', at[0] // 4) if size == 4 and at[0] % 4 == 0 else \
                    low(thing('parameter', at[0] // 4), size) if at[0] % 4 == 0 else UNKNOWN
            return UNKNOWN
        return s.stored.get((at, size)) or memory(at, size)

    def write(self, s, at, size, v, seen):
        if at is None:
            return
        if in_frame(at):
            if len(at[1]) > 1:
                s.stack = {k: v for k, v in s.stack.items() if k[0] > 0}    # an array of ours, not the parameters
                return
            for p, n in list(s.stack):
                if p < at[0] + size and at[0] < p + n:
                    del s.stack[p, n]
            s.stack[at[0], size] = v
            return
        for x, n in list(s.stored):
            if x[1] == at[1] and x[0] < at[0] + size and at[0] < x[0] + n:
                del s.stored[x, n]
        s.stored[at, size] = v
        s.facts = {q: a for q, a in s.facts.items() if not reads(q)}
        seen.append(('store', at, size, v))

    def get(self, s, i, o):
        if o.type == x86.X86_OP_REG:
            r, size, high = BIG[i.reg_name(o.reg)]
            v = s.regs[r]
            return low(op('shr', v, plain(8)), 1) if high else low(v, size)
        if o.type == x86.X86_OP_IMM:
            if i.imm_offset and i.imm_size == 4:
                return self.address(i, o.imm, i.address + i.imm_offset)
            return plain(o.imm) if o.size == 4 else low(plain(o.imm), o.size)
        return self.read(s, self.where(s, i, o), o.size)

    def put(self, s, i, o, v, seen):
        if o.type == x86.X86_OP_MEM:
            return self.write(s, self.where(s, i, o), o.size, v, seen)
        r, size, high = BIG[i.reg_name(o.reg)]
        if r == 'eax':                                # set on purpose, not left from a loop
            s.set = i.mnemonic == 'mov' or i.mnemonic in ('xor', 'sub', 'or', 'sbb') and not v[1]
        if size == 4:
            s.regs[r] = v
        else:
            shift, mask = (8, 0xff00) if high else (0, (1 << 8 * size) - 1)
            s.regs[r] = op('|', op('&', s.regs[r], plain(~mask)), times(low(v, size), 1 << shift))

    def floats(self, s, i, seen):
        m, f, ops = i.mnemonic, s.float, i.operands

        def top(k):
            while len(f) <= k:
                f.append(UNKNOWN)
            return f[k]

        def given(o, whole=False):
            if o.type == x86.X86_OP_REG:
                return top(int(i.reg_name(o.reg)[3:-1]) if '(' in i.reg_name(o.reg) else 0)
            at = self.where(s, i, o)
            some = None if whole or at is None or in_frame(at) else self.constant(at, o.size)
            if some:
                return thing('number', '%.9g' % struct.unpack({4: '<f', 8: '<d'}.get(o.size, '<f'), some[:o.size])[0])
            v = self.read(s, at, o.size)
            return op('float of', v) if whole and known(v) else v
        if m in ('fld', 'fild'):
            f.insert(0, given(ops[0], m == 'fild'))
        elif m in ('fld1', 'fldz', 'fldpi', 'fldl2e', 'fldln2', 'fldlg2'):
            f.insert(0, thing('number', {'fld1': '1', 'fldz': '0'}.get(m, m)))
        elif m == 'fxch':
            k = int(i.reg_name(ops[-1].reg)[3:-1]) if ops and '(' in i.reg_name(ops[-1].reg) else 1
            top(k)
            f[0], f[k] = f[k], f[0]
        elif m in ('fst', 'fstp', 'fist', 'fistp'):
            v = top(0)
            if ops[0].type == x86.X86_OP_MEM:
                v = op('whole', v) if m[1] == 'i' and known(v) else v
                self.write(s, self.where(s, i, ops[0]), ops[0].size, v, seen)
            else:
                k = int(i.reg_name(ops[0].reg)[3:-1]) if '(' in i.reg_name(ops[0].reg) else 0
                top(k)
                f[k] = v
            if m[-1] == 'p':
                f.pop(0)
        elif re.match('fi?(add|sub|mul|div)r?p?$', m):
            kind, back, pop = re.match('fi?(add|sub|mul|div)(r?)(p?)$', m).groups()
            whole = m[1] == 'i'
            k = 0
            if ops and ops[0].type == x86.X86_OP_MEM:
                a, b = top(0), given(ops[0], whole)
            else:
                regs = [int(i.reg_name(o.reg)[3:-1]) if '(' in i.reg_name(o.reg) else 0 for o in ops]
                if len(regs) == 2:
                    k, other = regs
                elif pop:
                    k, other = regs[0] if regs else 1, 0
                else:
                    k, other = 0, regs[0] if regs else 1
                a, b = top(k), top(other)
            if back:
                a, b = b, a
            top(k)
            f[k] = of_floats(kind, a, b) if known(a) and known(b) else UNKNOWN
            if pop:
                f.pop(0)
        elif m == 'fchs':
            f[0] = negative(top(0)) if known(top(0)) else UNKNOWN
        elif m in ('fabs', 'fsqrt', 'fsin', 'fcos', 'frndint', 'f2xm1'):
            f[0] = op(m, top(0)) if known(top(0)) else UNKNOWN
        elif m == 'fsincos':
            v = top(0)
            f[0] = op('fsin', v)
            f.insert(0, op('fcos', v))
        elif m in ('fptan', 'fpatan', 'fyl2x', 'fscale', 'fprem', 'fprem1'):
            a, b = top(0), top(1)
            if m in ('fpatan', 'fyl2x'):
                f.pop(0)
            f[0] = op(m, a, b)
            if m == 'fptan':
                f.insert(0, thing('number', '1'))
        elif re.match('fi?u?com', m):
            whole = m[1] == 'i'
            if m[-2:] == 'pp':
                a, b = top(0), top(1)
            elif ops:
                a, b = top(0), given(ops[-1], whole)
            else:
                a, b = top(0), top(1)
            s.flags = 'float', a, b
            for _ in range(2 if m[-2:] == 'pp' else m[-1] == 'p'):
                f.pop(0)
        elif m == 'ftst':
            s.flags = 'float', top(0), thing('number', '0')
        elif m == 'fnstsw':
            s.regs['eax'] = UNKNOWN
            s.carry = s.flags
        elif m == 'ffree':
            pass
        elif m == 'fnstcw' and in_frame(self.where(s, i, ops[0])):
            self.write(s, self.where(s, i, ops[0]), 2, thing('control'), seen)

    def run(self, at, s):
        """From here to the next branch. -> (what is seen, how it ends)

        The end is ('return', value) or ('ask', question, place if so, place if not) or ('cases', value, [places]) or ('end',)
        """
        seen, steps, asked = [], 0, set()
        while True:
            i, steps = self.code.get(at), steps + 1
            if i is None or steps > 3000:
                return seen, ('end',)
            self.been.add(at)
            m, ops, at = i.mnemonic, i.operands, i.address + i.size
            if m == 'jmp':
                if ops[0].type == x86.X86_OP_IMM:
                    at = ops[0].imm
                    if at not in self.code or self.leaves(i.address + 1):       # to another function: its end
                        seen.append(('call', self.call(i.address + 1)[0], None, ()))
                        return seen, ('return', UNKNOWN, False)
                    continue
                if ops[0].type == x86.X86_OP_MEM and ops[0].mem.index:
                    return seen, self.cases(s, i, ops[0])
                seen.append(('call', self.call(i.address + i.disp_offset)[0] if i.disp_offset else None, None, ()))
                return seen, ('return', UNKNOWN, False)
            if m[0] == 'j':
                q, yes, no = self.question(s, m, ops[0].imm, at)
                if q in s.facts and i.address not in asked:         # answered before: the compiler may leave the second out
                    asked.add(i.address)
                    at = yes if s.facts[q] else no
                    continue
                return seen, ('ask', q, yes, no)
            if m.startswith('ret'):
                return seen, ('return', s.regs['eax'], s.set)
            self.step(s, i, m, ops, seen)

    def cases(self, s, i, o):
        v, table = s.regs[i.reg_name(o.mem.index)], self.address(i, o.mem.disp, i.address + i.disp_offset)[0]
        through = None
        if v[0] == 0 and len(v[1]) == 1 and v[1][0][0][0] == 'm' and any(t == CODE for t, _ in v[1][0][0][1][1]):
            # A table of bytes first. Its place and what the value has as a number are one sum: it is the table that lies next
            inner = v[1][0][0][1]
            through = min((p[0] for p in self.places.values() if p[1] == ((CODE, 1),) and p[0] > i.address
                           and p[0] not in self.entries and p[0] not in self.code), key=lambda p: abs(p - inner[0]), default=len(self.data))
            v = inner[0] - through, tuple((t, f) for t, f in inner[1] if t != CODE)
        places = []
        if through is not None:
            k = through
            while k < len(self.data) and k not in self.entries:
                to = self.entries.get(table + 4 * self.data[k])
                if to is None:
                    break
                places.append(to)
                k += 1
        else:
            while table + 4 * len(places) in self.entries:
                places.append(self.entries[table + 4 * len(places)])
        if s.pending:                                  # the comparison before says how many there are
            places = places[:s.pending]
        return 'cases', v, places

    def question(self, s, m, yes, no):
        """The question of a conditional jump in one form: (question, place if so, place if not)"""
        f = s.flags
        turned = m in ('jne', 'jge', 'jle', 'jae', 'jbe', 'jns', 'jnp', 'jno')
        if f is None or f[0] == 'float':
            return ((None, None), no, yes) if turned else ((None, None), yes, no)
        if f[0] == 'word':                            # fnstsw ax; test ah, mask
            _, a, b, mask = f
            q = {1: ('float below', a, b), 0x41: ('float below', b, a), 0x40: ('float equal', *sorted((a, b), key=repr)),
                 0x44: ('float equal', *sorted((a, b), key=repr))}.get(mask, ('float', a, b, mask))
            turned = (m in ('je', 'jp')) != (mask == 0x41)
            return (q, no, yes) if turned else (q, yes, no)
        _, a, b = f
        if all(t[0] == 'constant' and len(t) == 3 for t, _ in a[1] + b[1]):        # the end of a list, taken for a text
            a, b = (plain(v[0] + sum(t[2] * n for t, n in v[1])) for v in (a, b))
        s.pending = 0
        if m in ('ja', 'jbe') and not b[1]:
            s.pending = b[0] + 1
        elif m in ('jae', 'jb') and not b[1]:
            s.pending = b[0]
        if m in ('je', 'jne'):
            q = 'equal'
        elif m in ('js', 'jns'):
            q, a, b = 'below', plus(a, b, -1), plain(0)
        elif m in ('jl', 'jge'):
            q = 'below'
        elif m in ('jg', 'jle'):
            q, a, b = 'below', b, a
        elif m in ('jb', 'jae'):
            q = 'below unsigned'
        elif m in ('ja', 'jbe'):
            q, a, b = 'below unsigned', b, a
        else:
            return ((None, None), no, yes) if turned else ((None, None), yes, no)
        d = plus(a, b, -1)
        if not known(d):
            return ((None, q, a, b), no, yes) if turned else ((None, q, a, b), yes, no)
        # "0 < x" without a sign is "x is not 0"
        if q == 'below unsigned' and (a == plain(0) or b == plain(1)):
            q, turned, d = 'equal', turned != (a == plain(0)), b if a == plain(0) else a
        if d[1] and d[1][0][1] < 0:
            d = times(d, -1)
            if q != 'equal':                          # -d < 0, so not d < 1
                turned, d = not turned, plus(d, plain(-1))
        if not d[1]:                                  # two numbers, the first time of a loop: the way it goes, then the other
            so = {'equal': d[0] == 0, 'below': d[0] < 0, 'below unsigned': (a[0] & 0xffffffff) < (b[0] & 0xffffffff)}[q]
            return ((None, 'known'), yes, no) if so != turned else ((None, 'known'), no, yes)
        return ((q, d), no, yes) if turned else ((q, d), yes, no)

    def step(self, s, i, m, ops, seen):
        r = s.regs
        if m[0] == 'f':
            return self.floats(s, i, seen)
        if m == 'push':
            v = self.get(s, i, ops[0]) if ops[0].type != x86.X86_OP_REG or i.reg_name(ops[0].reg) in BIG else UNKNOWN
            r['esp'] = plus(r['esp'], plain(-4))
            s.stack[r['esp'][0], 4] = v
        elif m == 'pop':
            v = self.read(s, r['esp'], 4)
            r['esp'] = plus(r['esp'], plain(4))
            if ops[0].type != x86.X86_OP_REG or i.reg_name(ops[0].reg) in BIG:
                self.put(s, i, ops[0], v, seen)
        elif m == 'mov':
            self.put(s, i, ops[0], self.get(s, i, ops[1]), seen)
        elif m in ('movzx', 'movsx'):
            v = self.get(s, i, ops[1])
            self.put(s, i, ops[0], v if m == 'movzx' else signed(v, ops[1].size), seen)
        elif m == 'lea':
            self.put(s, i, ops[0], self.where(s, i, ops[1]), seen)
        elif m == 'xchg':
            a, b = self.get(s, i, ops[0]), self.get(s, i, ops[1])
            self.put(s, i, ops[0], b, seen)
            self.put(s, i, ops[1], a, seen)
        elif m in ('cmp', 'sub', 'add', 'and', 'or', 'xor', 'test', 'inc', 'dec', 'neg', 'not', 'sbb', 'adc'):
            self.count(s, i, m, ops, seen)
        elif m in ('shl', 'sal', 'sar', 'shr'):
            a, n = self.get(s, i, ops[0]), self.get(s, i, ops[1]) if len(ops) > 1 else plain(1)
            if m in ('shl', 'sal'):
                v = times(a, 1 << (n[0] & 31)) if not n[1] else op('shl', a, n)
            else:
                v = op(m, signed(a, ops[0].size) if m == 'sar' and ops[0].size < 4 else a, n)
            self.put(s, i, ops[0], v, seen)
            s.flags = 'compare', v, plain(0)
        elif m == 'imul' and len(ops) > 1:
            self.put(s, i, ops[0], op('*', self.get(s, i, ops[-2]), self.get(s, i, ops[-1])), seen)
            s.flags = None
        elif m in ('mul', 'imul', 'div', 'idiv'):
            a, b = r['eax'], self.get(s, i, ops[0])
            if m in ('mul', 'imul'):
                r['eax'], r['edx'] = op('*', a, b), op('high' + m, *sorted((a, b), key=repr))
            else:
                r['eax'], r['edx'] = op(m, a, r['edx'], b), op(m + ' rest', a, r['edx'], b)
            s.flags = None
        elif m == 'cdq':
            r['edx'] = op('sign', r['eax'])
        elif m == 'cwde':
            r['eax'] = signed(r['eax'], 2)
        elif m in ('shrd', 'shld'):
            self.put(s, i, ops[0], op(m, *(self.get(s, i, o) for o in ops)), seen)
            s.flags = None
        elif m == 'call':
            self.calls(s, i, ops, seen)
        elif m.startswith('rep') or re.match('(movs|stos|scas|cmps|lods)', m):
            self.strings(s, i, m, seen)
        elif m.startswith('set'):
            q, yes, no = self.question(s, 'j' + m[3:], True, False)
            v = op('is', (0, ((q, 1),))) if q[0] else UNKNOWN
            self.put(s, i, ops[0], v if yes is True else plus(plain(1), v, -1), seen)
        elif m == 'leave':
            r['esp'] = plus(r['ebp'], plain(4))
            r['ebp'] = self.read(s, r['ebp'], 4)
        elif m == 'pushfd':
            r['esp'] = plus(r['esp'], plain(-4))
        elif m == 'popfd':
            r['esp'], s.flags = plus(r['esp'], plain(4)), None
        elif m in ('nop', 'cld', 'std', 'wait'):
            pass
        elif m == 'sahf':
            if s.carry and s.carry[0] == 'float':
                s.flags = None
        else:
            _, written = i.regs_access()
            for w in written:
                if i.reg_name(w) in BIG:
                    r[BIG[i.reg_name(w)][0]] = UNKNOWN
            s.flags = None

    def count(self, s, i, m, ops, seen):
        size = ops[0].size
        if m == 'test' and ops[0].type == x86.X86_OP_REG and i.reg_name(ops[0].reg) == 'ah' and s.carry and s.carry[0] == 'float' \
                and ops[1].type == x86.X86_OP_IMM:
            s.flags = 'word', s.carry[1], s.carry[2], ops[1].imm
            return
        a = self.get(s, i, ops[0])
        b = self.get(s, i, ops[1]) if len(ops) > 1 else plain(1)
        if m == 'cmp':
            s.flags = 'compare', a, b
            return
        if m == 'test':
            s.flags = 'compare', op('&', a, b), plain(0)
            return
        if m in ('sbb', 'adc'):
            q = self.question(s, 'jb', 1, 0) if s.flags and s.flags[0] == 'compare' else ((None, None), 1, 0)
            c = op('is', (0, ((q[0], 1),))) if q[0][0] else UNKNOWN
            c = c if q[1] else plus(plain(1), c, -1)
            v = plus(plus(a, b, 1 if m == 'adc' else -1), c, 1 if m == 'adc' else -1)
            self.put(s, i, ops[0], v, seen)
            s.flags = 'compare', v, plain(0)
            return
        if m in ('add', 'inc'):
            v = plus(a, b)
        elif m in ('sub', 'dec'):
            v = plus(a, b, -1)
        elif m == 'neg':
            v = times(a, -1)
        elif m == 'not':
            v = plus(plain(-1), a, -1)
        else:
            v = op({'and': '&', 'or': '|', 'xor': '^'}[m], a, b)
        self.put(s, i, ops[0], v, seen)
        if m == 'neg':
            s.flags = 'compare', plain(0), a            # the carry says whether it was not 0
        elif m != 'not':
            s.flags = 'compare', v if size == 4 else low(v, size), plain(0)

    def arithmetic(self, name, s):
        """The C library's functions that take floats from the floating point unit and leave them there. False if it is none"""
        r, f = s.regs, s.float
        m = re.match(r'__adj_fdiv(r?)_m(\d+)(i?)$', name)
        if not (name == '__ftol' or name.startswith('__adj_f') or name.startswith('__CI')):
            return False
        while len(f) < 2:
            f.append(UNKNOWN)
        a = f.pop(0)
        if name == '__ftol':
            r['eax'], r['edx'] = op('whole', a) if known(a) else UNKNOWN, UNKNOWN
        elif m:                                       # the other one was pushed
            back, bits, whole = m.groups()
            b = self.read(s, r['esp'], 4) if int(bits) <= 32 else UNKNOWN
            b = op('float of', b) if whole and known(b) else b
            f.insert(0, UNKNOWN if not known(a) or not known(b) else of_floats('div', b, a) if back else of_floats('div', a, b))
            r['esp'] = plus(r['esp'], plain(8 if bits == '64' else 4))
        elif name in ('__adj_fpatan', '__CIatan2', '__CIpow', '__CIfmod'):
            f[0] = op('fpatan' if name == '__adj_fpatan' else name, a, f[0]) if known(a) and known(f[0]) else UNKNOWN
        elif name.startswith('__CI'):
            f.insert(0, op(name, a) if known(a) else UNKNOWN)
        else:
            f.insert(0, UNKNOWN)
        return True

    def calls(self, s, i, ops, seen):
        r = s.regs
        name, takes, target = None, None, None
        if ops[0].type == x86.X86_OP_IMM:
            name, takes = self.call(i.address + 1)
            if name == 'itself':                        # a piece that cleans up after exceptions
                name = 'a piece of its own'
            if self.arithmetic(self.known_as(name) or '', s):
                s.flags = None
                return
        else:
            if ops[0].type == x86.X86_OP_MEM and i.disp_offset and not ops[0].mem.base and not ops[0].mem.index:
                name, takes = self.call(i.address + i.disp_offset)
            if name is None:
                target = self.get(s, i, ops[0])
                if len(target[1]) == 1 and target[1][0][0][0] == 'm' and not target[1][0][0][1][1]:
                    name, takes = self.call(('at', target[1][0][0][1][0]))
                elif len(target[1]) == 1 and target[1][0][0][0] == 'import':
                    name, takes = target[1][0][0][1:3]
                if name:
                    target = None
        following, k, removed = i.address + i.size, 0, None
        while k < 12 and following in self.code:
            j = self.code[following]
            if j.mnemonic == 'add' and j.op_str.startswith('esp, '):
                removed = j.operands[1].imm
                break
            if j.mnemonic[0] == 'j' or j.mnemonic in ('call', 'ret', 'push', 'pop'):
                break
            following, k = j.address + j.size, k + 1
        depth, args = r['esp'][0], []
        if in_frame(r['esp']):
            while (depth, 4) in s.stack and len(args) < 12:
                v = s.stack[depth, 4]
                if len(v[1]) == 1 and v[1][0][0][0] == 'at start' and v[0] == 0:
                    break
                args.append(v)
                depth += 4
        if takes is None and removed is None:
            takes = None if name else 4 * len(args)
        many = (takes or removed or 0) // 4
        args = args[:many]
        if ops[0].type == x86.X86_OP_IMM or target is not None:
            own = r['ecx'] if name is None or (name or '').startswith('?') else None        # "this"
        else:
            own = None
        seen.append(('call', name, target, tuple(args) + ((own,) if own is not None and known(own) else ())))
        if takes:
            r['esp'] = plus(r['esp'], plain(takes))
        for v in args + ([own] if own else []):
            if in_frame(v):
                s.escaped.add(v[0])
        for p, n in list(s.stack):
            if p < r['esp'][0] or any(e <= p < e + 0x400 and e < 0 for e in s.escaped if p < 0):
                del s.stack[p, n]
            elif p > 0 and any(0 < e <= p for e in s.escaped):
                s.stack[p, n] = UNKNOWN             # a parameter that had been written: not what it was at the start
        r['eax'], r['ecx'], r['edx'] = thing('result', name or '?', s.results[name], tuple(args)), UNKNOWN, UNKNOWN
        s.results[name] += 1
        s.stored.clear()
        s.facts = {q: a for q, a in s.facts.items() if not reads(q)}
        if weight(r['eax']) >= 60:
            r['eax'] = thing('result', name, s.results[name] - 1, 'many') if name else UNKNOWN
        s.float.insert(0, thing('float result', name) if name else UNKNOWN)
        s.flags = None

    def strings(self, s, i, m, seen):
        r, what = s.regs, m.split()[-1]
        size = {'b': 1, 'w': 2, 'd': 4}[what[-1]]
        many = r['ecx'] if m.startswith('rep') else plain(1)
        if what[:4] in ('movs', 'stos'):
            if in_frame(r['edi']):
                s.stack = {k: v for k, v in s.stack.items() if k[0] < r['edi'][0]}
            else:
                seen.append(('fill' if what[:4] == 'stos' else 'copy', r['edi'], size, op('tuple', many, low(r['eax'], size) if what[:4] == 'stos' else r['esi'])))
        moved = times(many, size)
        if what[:4] in ('movs', 'stos'):
            r['edi'] = plus(r['edi'], moved)
            if what[:4] == 'movs':
                r['esi'] = plus(r['esi'], moved)
        elif what[:4] == 'scas' and many == plain(-1) and known(r['edi']):
            length = thing('length', r['edi'])
            r['edi'], s.flags = plus(plus(r['edi'], length), plain(1)), None
            r['ecx'] = plus(plain(-2), length, -1)
            return
        else:
            r['edi'], r['esi'], s.flags = UNKNOWN, UNKNOWN, ('compare', UNKNOWN, UNKNOWN)
        if m.startswith('rep'):
            r['ecx'] = plain(0) if what[:4] in ('movs', 'stos') else UNKNOWN


# ---- both sides

def text(v, names, deep=0):
    """A value for people"""
    if v is None or not isinstance(v, tuple):
        return str(v)
    if len(v) == 2 and isinstance(v[0], int):
        if not v[1]:
            return names(v[0]) or (hex(v[0]) if abs(v[0]) > 9999 else str(v[0]))
        out = []
        for t, f in v[1]:
            x = text(t, names, deep + 1)
            out.append(('-' if f < 0 else '+') + (x if abs(f) == 1 else '%d*%s' % (abs(f), x)))
        if v[0]:
            some = names(v[0])
            out.append('+' + some if some else '%+d' % v[0])
        out = ' '.join(out).lstrip('+')
        return '(%s)' % out if deep and ' ' in out else out
    if v[0] == 'm':
        at = v[1]
        if not at[1] and names(at[0]):
            return names(at[0])
        return '[%s]%s' % (text(at, names), {1: ' byte', 2: ' word', 8: ' double'}.get(v[2], ''))
    if v[0] == 'parameter':
        return 'parameter %d' % v[1]
    if v[0] in ('at start', 'number'):
        return str(v[1])
    if v[0] == 'constant':
        return str(v[1])
    if v[0] == '?':
        return '?'
    if v[0] in ('frame', 'code'):
        return v[0]
    if v[0] == 'result':
        return 'result of %s' % (names(v[1]) or v[1])
    if v[0] in ('&', '|', '^', '*'):
        return '(%s)' % (' %s ' % v[0]).join(text(x, names, 1) for x in v[1:])
    return '%s(%s)' % (v[0], ', '.join(text(x, names) for x in v[1:]))


def said(e, names):
    if e[0] == 'call':
        who = names(e[1]) or e[1] if e[1] else 'what is at ' + text(e[2], names) if e[2] else 'something'
        return '%s(%s)' % (who, ', '.join(text(x, names) for x in e[3]))
    return '%s = %s' % (text((0, ((('m', e[1], e[2]), 1),)), names), text(e[3], names)) if e[0] == 'store' else \
        '%s to %s: %s' % (e[0], text(e[1], names), text(e[3], names))


def same_event(a, b):
    if a[0] != b[0]:
        return False
    if a[0] == 'call':
        if a[1] and b[1]:
            if a[1] != b[1]:
                return False
        elif a[2] and b[2] and not equal(a[2], b[2]):
            return False
        return a[1] is None or len(a[3]) == len(b[3]) and all(equal(x, y) for x, y in zip(a[3], b[3])) or len(a[3]) != len(b[3])
    return a[2] == b[2] and equal(a[1], b[1]) and equal(a[3], b[3])


def differ(one, two):
    """What one has done and the other has not: [(place, what)] of each"""
    out, left = [], list(two)
    for e in one:
        k = next((k for k, f in enumerate(left) if same_event(e[1], f[1])), None)
        if k is None:
            out.append(e)
        else:
            left.pop(k)
    return out, left


def alike(q, r):
    """Two questions with values that aren't known: is the answer yes to one a yes to the other?"""
    if q[1] != r[1]:
        return False
    return q[1] in (None, 'known', 'equal') or any(known(x) and known(y) and equal(x, y) for x, y in zip(q[2:], r[2:]))


def compare(ours, theirs, names, pairs=(), returns=True):
    """[(place in theirs, what the program does, what ours does)], and whether every path could be followed. pairs: places that lie in blocks that are the same, to go on
    from after two paths have parted. returns: does the function have a result?

    A store may come before a branch on one side and after it on the other: it is owed until the next call or the end."""
    out, been, reported, whole = [], set(), set(), True
    todo = collections.deque([(0, 0, first(), first(), (), ())])
    seeds = collections.deque(pairs)

    def report(at, there, here):
        if at not in reported:
            reported.add(at)
            out.append((at, there, here))

    def tell(missing, only):
        places = collections.defaultdict(lambda: ([], []))
        for k, some in enumerate((missing, only)):
            for at, e in some:
                places[at][k].append(said(e, names))
        for at, (a, b) in places.items():
            report(at, '; '.join(a) or 'nothing', '; '.join(b) or 'nothing')

    while todo or seeds:
        if not todo:
            x, y = seeds.popleft()
            if y in theirs.been:
                continue
            whole = False
            todo.append((x, y, nothing(), nothing(), (), ()))
        x, y, s, t, here, there = todo.popleft()
        if (x, y, here, there) in been:
            continue
        been.add((x, y, here, there))
        if len(been) > MOST:
            out.append((y, 'too many paths', ''))
            break
        (did, end), (they, last) = ours.run(x, s), theirs.run(y, t)
        only, missing = differ([*here, *((y, e) for e in did)], [*there, *((y, e) for e in they)])
        if only or missing:
            closed = 'ask' not in (end[0], last[0]) or any(e[0] == 'call' for e in did + they) or len(only) + len(missing) > 8 \
                or any(e[0] == 'call' for _, e in only + missing)
            if closed:
                tell(missing, only)
                only, missing = [], []
        here, there = tuple(only), tuple(missing)
        if end[0] != last[0]:
            tell(there, here)
            whole = whole and 'end' not in (end[0], last[0])
            if any(e[0] == 'ask' and e[1][0] is None for e in (end, last)):
                whole = False                         # perhaps a question that was answered before
            elif 'end' not in (end[0], last[0]):
                report(y, asks(last, names), asks(end, names))
            continue
        if end[0] == 'return':
            if returns and known(end[1]) and known(last[1]) and not equal(end[1], last[1]) and \
                    (end[2] and not end[1][1] or last[2] and not last[1][1]):
                report(y, asks(last, names), asks(end, names))
        elif end[0] == 'ask':
            q, r = end[1], last[1]
            if q[0] and r[0] and not (q[0] == r[0] and all(equal(a, b) for a, b in zip(q[1:], r[1:]))):
                tell(there, here)
                report(y, asks(last, names), asks(end, names))
                continue
            if (q[0] is None) != (r[0] is None) or q[0] is None and not alike(q, r):
                tell(there, here)
                whole = False
                continue                              # which answer is which can't be told
            for a, b, s, t, answer in (end[2], last[2], s.copy(), t.copy(), True), (end[3], last[3], s, t, False):
                for state, asked in (s, q), (t, r):
                    if asked[0]:
                        state.facts[asked] = answer
                if (here or there) and (a <= x or b <= y):
                    tell(there, here)                 # a loop
                    todo.append((a, b, s, t, (), ()))
                else:
                    todo.append((a, b, s, t, here, there))
        elif end[0] == 'cases':
            if len(end[2]) != len(last[2]):
                report(y, '%d cases' % len(last[2]), '%d cases' % len(end[2]))
            whole = whole and len(end[2]) > 0
            for a, b in dict.fromkeys(zip(end[2], last[2])):
                todo.append((a, b, s.copy(), t.copy(), (), ()))
    return out, whole and not out


def asks(end, names):
    if end[0] == 'return':
        return 'returns ' + text(end[1], names)
    if end[0] == 'ask':
        q = end[1]
        if q[0] is None:
            return 'asks something'
        return 'asks whether %s is %s' % (text(q[1], names), {'equal': '0', 'below': 'below 0', 'below unsigned': 'below 0 (unsigned)'}[q[0]]) \
            if len(q) == 2 else 'asks %s(%s)' % (q[0], ', '.join(text(x, names) for x in q[1:]))
    return {'cases': 'a table of cases', 'end': 'leaves the function'}[end[0]]
