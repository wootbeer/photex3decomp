"""Finds the functions, the switch tables and the borders between object files in a program."""
import collections
import re
import struct

from capstone import CS_ARCH_X86, CS_GRP_CALL, CS_GRP_JUMP, CS_MODE_32, Cs
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

MD = Cs(CS_ARCH_X86, CS_MODE_32)
MD.detail = True
# What the compiler fills up to the next 4 or 16 bytes with.
FILL = re.compile(rb'(?:\x8d\x80\0\0\0\0|\x8d\x92\0\0\0\0|\x8d\x44\x20\0|\x8d\x54\x22\0|\x8d\x40\0|\x8d\x52\0'
                  rb'|\x8b\xc0|\x8b\xd2|\x8b\xdb|\x89\xc0|\x89\xd2|\x89\xdb|\x8b\xc9|\x89\xc9|\x90|\xcc|\x05\0\0\0\0)+')

# The same for Microsoft's compiler; CC is its linker's.
FILL_MS = re.compile(rb'(?:\x8b\xff|\x8d\x49\0|\x8d\x64\x24\0|\x05\0\0\0\0|\x8d\x9b\0\0\0\0|\x8d\xa4\x24\0\0\0\0|\x90|\xcc)+')
STARTS = (0x53, 0x56, 0x57, 0x55, 0x8b, 0x31, 0x83, 0xa1, 0x68)
STARTS_MS = STARTS + (0x33, 0x51, 0x64, 0x6a, 0x81, 0xa0, 0xb8, 0xc3, 0xc2, 0xc7, 0xd9, 0xdb, 0xdd, 0xe8, 0xe9, 0xff, 0x66)


class Map:
    def __init__(self, exe):
        self.exe = exe
        self.ms = hasattr(exe, 'imports')
        self.fill = FILL_MS if self.ms else FILL
        self.base, code, _ = exe.code
        self.code = bytes(code)
        self.end = self.base + len(code)
        self.ins, self.tables, self.indexes = {}, set(), {}
        self.functions, self.calls, self.uncalled = set(), collections.defaultdict(set), set()
        self.todo = []
        self.thunks, self.thunk_end = self._thunks()
        self._function(exe.entry)
        for t in self.thunks.values():
            self._function(t)
        for a, t in exe.fixups.items():
            if a >= self.end and self._inside(t):
                self._function(t)
        self._run()
        self._gaps()

    def _thunks(self):
        """The table of jumps an incremental link starts the code with, one for each function: {jump: function}."""
        i, out = len(self.code) - len(self.code.lstrip(b'\xcc')), {}
        while self.code[i] == 0xe9:
            out[self.base + i] = self.base + i + 5 + struct.unpack_from('<i', self.code, i + 1)[0]
            i += 5
        return (out, self.base + i) if len(out) > 16 else ({}, self.base)

    def _inside(self, a):
        return self.base <= a < self.end

    def _function(self, a):
        a = self.thunks.get(a, a)
        if self._inside(a) and a not in self.functions:
            self.functions.add(a)
            self.todo.append(a)

    def _run(self):
        while self.todo:
            self._walk(self.todo.pop())

    def decode(self, a):
        return next(MD.disasm(self.code[a - self.base:a - self.base + 16], a), None)

    def _walk(self, start):
        work = [start]
        fix = self.exe.fixups
        while work:
            a = work.pop()
            while self._inside(a) and a not in self.ins:
                i = self.decode(a)
                if i is None:
                    break
                self.ins[a] = i
                direct = i.operands and i.operands[0].type == X86_OP_IMM
                if CS_GRP_CALL in i.groups and direct:
                    self.calls[self.thunks.get(i.operands[0].imm, i.operands[0].imm)].add(a)
                    self._function(i.operands[0].imm)
                elif CS_GRP_JUMP in i.groups and direct:
                    work.append(i.operands[0].imm)
                for x in range(a, a + i.size):
                    t = fix.get(x)
                    if t is None or not self._inside(t):
                        continue
                    if i.mnemonic == 'jmp':
                        while t in fix and self._inside(fix[t]) and t not in self.tables:
                            self.tables.add(t)
                            work.append(fix[t])
                            t += 4
                    elif i.mnemonic == 'mov' and i.operands[1].type == X86_OP_MEM and i.operands[1].size == 1:
                        self.indexes[t] = 0  # which case, for the jump table just before it
                    elif any(o.type == X86_OP_IMM and o.imm & 0xffffffff == t for o in i.operands):
                        # push offset f, mov reg, offset f. In the assembly this can also be a table.
                        if i.mnemonic in ('push', 'mov') and self._looks_like_code(t):
                            self._function(t)
                if i.mnemonic in ('jmp', 'ret', 'retf', 'iretd'):
                    break
                a += i.size

    def _looks_like_code(self, a, limit=4000):
        """Straight on from a, does it get to a return without anything a compiler wouldn't write?"""
        n = 0
        while n < limit and self._inside(a):
            i = self.decode(a)
            if i is None or i.bytes[:2] == b'\0\0' or i.mnemonic in (
                    'arpl', 'bound', 'insb', 'insd', 'outsb', 'outsd', 'aaa', 'aas', 'daa', 'das', 'salc', 'hlt',
                    'into', 'les', 'lds', 'retf', 'in', 'out', 'enter'):
                return False
            if i.mnemonic == 'ret':
                return True
            a += i.size
            n += 1
        return False

    def covered(self):
        c = bytearray(len(self.code))
        for a, i in self.ins.items():
            c[a - self.base:a - self.base + i.size] = b'\1' * i.size
        for a in self.thunks:
            c[a - self.base:a - self.base + 5] = b'\3' * 5
        for a in self.tables:
            c[a - self.base:a - self.base + 4] = b'\2' * 4
        for a in self.indexes:
            n, t = 0, a
            while t - 4 in self.tables:
                t -= 4
                n += 1
            i = a - self.base
            while i < len(c) and c[i] == 0 and self.code[i] < n:
                c[i] = 2
                i += 1
        return c

    def holes(self):
        """(start, end) of what is neither code, nor a table, nor filling."""
        c, out = self.covered(), []
        for m in re.finditer(rb'\0+', bytes(c)):
            s, e = m.span()
            f = self.fill.match(self.code, s, e)
            s = f.end() if f else s
            while s < e and self.code[s] in (0, 0xcc):
                s += 1
            while s < e and self.code[e - 1] == 0xcc:
                e -= 1
            if s < e:
                out.append((self.base + s, self.base + e))
        return out

    def _gaps(self):
        """Functions nothing refers to: with a compiler's beginning, and aligned, except in Microsoft's libraries."""
        starts = STARTS_MS if self.ms else STARTS
        again = True
        while again:
            again = False
            for s, e in self.holes():
                if s in self.exe.fixups:  # its switch table may come before it
                    while s in self.exe.fixups:
                        s += 4
                    f = self.fill.match(self.code, s - self.base)
                    s = f.end() + self.base if f else s
                while s < e and s not in self.ins and (self.ms or s % 4 == 0) \
                        and self.code[s - self.base] in starts and self._looks_like_code(s) \
                        and (s % 16 == 0 or self.code[s - self.base] not in (0xc2, 0xc3)):
                    self.uncalled.add(s)
                    self._function(s)
                    self._run()
                    again = True
                    while s in self.ins:  # on to what follows it
                        s += self.ins[s].size
                    f = self.fill.match(self.code, s - self.base)
                    s = f.end() + self.base if f else s

    def ends(self):
        """{function: end}, the end being where the next one starts, less the filling."""
        f, c, out = sorted(self.functions), self.covered(), {}
        for a, b in zip(f, f[1:] + [self.end]):
            i = b - self.base
            while i > a - self.base and c[i - 1] != 1:
                i -= 1
            out[a] = self.base + i
        return out

    def objects(self):
        """Where an object file begins: WLINK fills up to 16 with zeros, the compiler with lea and mov."""
        if self.ms:
            return []  # Microsoft's compiler fills an object file up itself, so its end doesn't show
        out, ends, f = [], self.ends(), sorted(self.functions)
        for a, b in zip(f, f[1:]):
            gap = self.code[ends[a] - self.base:b - self.base]
            if b % 16 == 0 and 0 < len(gap) < 16 and not any(gap):
                out.append(b)
        return out
