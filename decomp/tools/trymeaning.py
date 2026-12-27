#!/usr/bin/env python3
"""Tries out whether our functions do the same as the program's, for those that are not the same.
                                                          trymeaning.py [GAME] [-v] [-s] [-f] [-t SECONDS] [-c] [FILE | NAME ...]

meaning.py compares the two codes without values, and has to leave a function where it doesn't know something. This goes the other
way: it goes through both codes with the same numbers in memory, and compares what they leave there and what they call. The numbers
are made up. Memory gets a value when it is read for the first time, and every address has one, so any function can start anywhere.
An interpreter (trymeaning.c, compiled with cc on the first run) does it with instructions taken apart by capstone. No code of the
program is run by the machine.

What is compared, in the order of the calls: every variable and place that was written to since the last call, which function is
called, its parameters (how many is known from what is taken off the stack afterwards) and what they point to in the frame, and the result. Places in the frame are not
compared, only that both are such.

Other functions are not entered: they give a made-up result, the same for both, and change some of the variables, so that a value
read before a call is not taken for one read after it. Entered are only functions that get a place in the frame, and those that one
side has in place and the other calls. fscanf, fread, fgets and sprintf do what they should, with made-up contents.

To get into every branch, the numbers that a comparison saw are looked for among the values that were read, and changed to what the
comparison asks for. A branch that was never gone both ways is listed: nothing is known about what is only behind it. So the result
is "the same in all that was tried, N of M branches both ways", which is much, but not a proof.

GAME: hellbender, fury3 or furyedit. Fury3's calls go through a table of jumps; they are led past it first.
A function that is the same (-c) must never differ here. -v: each function, -s: the branches that were not gone both ways.
-f: then goes on behind those: in both codes the same question of the run gets the other answer, whatever the numbers say, a switch
gets the same case, a loop ends early, and a pointer to nowhere gets a place. Only runs that came to the end on both sides count. What
differs then is a place to look at: a code may use what it knows after the question, and where the questions have another order in
ours the two go different ways.
"""
import bisect, collections, ctypes, functools, glob, os, random, re, shutil, struct, subprocess, sys, tempfile, time

import capstone
from capstone import x86

import linkhell, matchwin, meaning, photex

HERE = os.path.dirname(os.path.abspath(__file__))
OURS, CONSTANTS, HEAP = 0x60000000, 0x61000000, 0x20000000
REGS = {n: i for i, n in enumerate('eax ecx edx ebx esp ebp esi edi'.split())}
machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
machine.detail = True
MODELS = {'__ftol': 10, '__CIasin': 11, '__CIacos': 12, '__CIatan': 13, '__CIatan2': 14, '__CIpow': 15, '__CIfmod': 16,
          '_fscanf': 20, '_sscanf': 21, '_sprintf': 22, '_getc': 25, '_fgetc': 25, '_fread': 23, '_fgets': 24, '_toupper': 17, '_tolower': 18, '__EH_prolog': 19}
ENTERED = '_strcpy _strcat _strcmp _strlen _memset _memcpy _strchr _strrchr _strncpy _strncmp _memmove _memcmp _abs __allmul __alldiv'.split()
# Windows functions that fill in a record: which parameter points to it, and how many numbers it has
FILLED = {'joyGetPosEx': (1, 13), 'joyGetPos': (1, 4), 'joyGetDevCapsA': (1, 101), 'GetClientRect': (1, 4), 'GetWindowRect': (1, 4), 'GetCursorPos': (0, 2),
          'ClientToScreen': (1, 2), 'ScreenToClient': (1, 2), 'SetRect': (0, 4), 'IntersectRect': (0, 4), 'waveOutGetPosition': (1, 3), 'PeekMessageA': (0, 7),
          'GetMessageA': (0, 7), 'GetLocalTime': (0, 4), 'QueryPerformanceCounter': (0, 2), 'QueryPerformanceFrequency': (0, 2), 'GetVersionExA': (0, 5),
          'GetObjectA': (2, 6), 'GetDIBits': (4, 10), 'BeginPaint': (1, 16), 'GetTextMetricsA': (1, 14), 'GetTextExtentPoint32A': (3, 2),
          'mciSendCommandA': (3, 4), 'GetPaletteEntries': (3, 16), 'GetSystemPaletteEntries': (3, 16), 'CoCreateGuid': (0, 4)}
TAKES = {'DirectPlayEnumerate': 8, 'DirectPlayCreate': 12}     # bytes that are taken off the stack, where the code doesn't show it
NO_NUMBER = meaning.NO_NUMBER
LIBRARIES = os.environ.get('MSVC41_DIR', '/home/user/vc41')
STATUS = ['the end', 'more code', 'too long', 'a wild pointer', 'a division', 'too much', 'an odd instruction']
u32 = ctypes.c_uint32


class Operand(ctypes.Structure):
    _fields_ = [('kind', ctypes.c_uint8), ('size', ctypes.c_uint8), ('reg', ctypes.c_uint8), ('high', ctypes.c_uint8), ('base', ctypes.c_int8),
                ('index', ctypes.c_int8), ('scale', ctypes.c_uint8), ('segment', ctypes.c_uint8), ('number', ctypes.c_int32)]


class Code(ctypes.Structure):
    _fields_ = [('at', u32), ('next', u32), ('op', ctypes.c_uint16), ('count', ctypes.c_uint8), ('cond', ctypes.c_uint8), ('rep', ctypes.c_uint8),
                ('pops', ctypes.c_uint8), ('whole', ctypes.c_uint8), ('own', ctypes.c_uint8), ('args', ctypes.c_int32), ('o', Operand * 3)]


class Read(ctypes.Structure):
    _fields_ = [('key', u32), ('version', u32), ('value', u32), ('asks', u32), ('fl', ctypes.c_uint8)]


class Ask(ctypes.Structure):
    _fields_ = [('at', u32), ('a', ctypes.c_int32), ('b', ctypes.c_int32), ('x', ctypes.c_double), ('y', ctypes.c_double),
                ('kind', ctypes.c_uint8), ('taken', ctypes.c_uint8), ('number', u32)]


class Event(ctypes.Structure):
    _fields_ = [('target', u32), ('args', u32 * 12), ('self', u32), ('count', ctypes.c_int32), ('kind', ctypes.c_int32), ('first', u32), ('size', ctypes.c_int32),
                ('sizes', ctypes.c_int32 * 4), ('there', ctypes.c_uint8 * 4), ('inside', ctypes.c_uint8 * 160 * 4)]


class Run(ctypes.Structure):
    _fields_ = [('reads', Read * (1 << 14)), ('nreads', ctypes.c_int), ('asks', Ask * (1 << 14)), ('nasks', ctypes.c_int),
                ('events', Event * (1 << 12)), ('nevents', ctypes.c_int), ('stores', ctypes.c_void_p), ('nstores', ctypes.c_int),
                ('eax', u32), ('edx', u32), ('need', u32), ('wild_base', u32), ('wild_index', u32), ('wild_at', u32), ('wild_ea', u32),
                ('steps', u32), ('unset', u32), ('unset_at', u32), ('last', u32), ('result', ctypes.c_double), ('status', ctypes.c_int),
                ('rounded', ctypes.c_int), ('left', ctypes.c_int)]


class Found(ctypes.Structure):
    _fields_ = [('kind', ctypes.c_int), ('event', ctypes.c_int), ('n', ctypes.c_int), ('key', u32), ('a', u32), ('b', u32)]


def library():
    source = os.path.join(HERE, 'trymeaning.c')
    path = os.path.join(tempfile.gettempdir(), 'trymeaning-%d-%d.so' % (os.getuid(), os.stat(source).st_mtime_ns))
    if not os.path.exists(path):
        subprocess.check_call([os.environ.get('CC', 'cc'), '-O2', '-w', '-shared', '-fPIC', '-o', path + '.%d' % os.getpid(), source, '-lm'])
        os.replace(path + '.%d' % os.getpid(), path)
    c = ctypes.CDLL(path)
    c.op_names.restype, c.run_of.restype = ctypes.c_char_p, ctypes.POINTER(Run)
    assert c.run_size() == ctypes.sizeof(Run)
    return c


CONDITIONS = {n: i for i, names in enumerate('o no b/c/nae ae/nb/nc e/z ne/nz be/na a/nbe s ns p/pe np/po l/nge ge/nl le/ng g/nle'.split())
              for n in names.split('/')}
SAME = {'sal': 'SHL', 'ret': 'RET', 'retf': 'RET', 'pushal': 'BAD', 'wait': 'NOP', 'fst': 'FST', 'fstp': 'FST', 'fist': 'FIST', 'fistp': 'FIST',
        'fldz': 'FLDC', 'fld1': 'FLDC', 'fldpi': 'FLDC', 'fldln2': 'FLDC', 'fldl2e': 'FLDC', 'fldl2t': 'FLDC', 'fldlg2': 'FLDC', 'fprem1': 'FPREM'}
FLDC = 'fldz fld1 fldpi fldln2 fldl2e fldl2t fldlg2'.split()


# Loops over the whole picture of 320 x 200 dots are made shorter in both codes, or there would be time for little else
SHORTER = {64000: 64, 16000: 16}


class Tester:
    def __init__(self):
        self.c = library()
        self.ops = {n: i for i, n in enumerate(self.c.op_names().decode().split())}

    def decode(self, i, own, args, outside):
        """One instruction in the form that trymeaning.c wants"""
        c = Code(at=i.address, next=i.address + i.size, own=own, args=-1)
        m = i.mnemonic
        if m.startswith(('rep ', 'repe ', 'repne ')):
            c.rep = 2 if m.startswith('repne') else 1
            m = m.split()[1]
        ops = list(i.operands)
        string = re.fullmatch('(movs|stos|scas|cmps|lods)([bwd])', m)
        if string:
            c.op, c.count = self.ops[string[1].upper()], 1
            c.o[0].size = {'b': 1, 'w': 2, 'd': 4}[string[2]]
            return c
        name = SAME.get(m, m.upper())
        if m[0] == 'j' and m != 'jmp':
            name = 'JCC' if m[1:] in CONDITIONS else 'BAD'
            c.cond = CONDITIONS.get(m[1:], 0)
        elif m.startswith('set'):
            name, c.cond = 'SET', CONDITIONS[m[3:]]
        elif m == 'imul' and len(ops) == 1:
            name = 'IMUL1'
        elif m[0] == 'f' and m not in SAME:
            q = re.fullmatch(r'f(i?)(add|subr?|mul|divr?)(p?)', m)
            if q:
                name, c.whole, c.pops = 'F' + q[2].upper(), bool(q[1]), bool(q[3])
                if len(ops) == 1 and ops[0].type == x86.X86_OP_REG and c.pops:
                    ops = [ops[0], None]
                elif not ops:
                    ops = ['one', None]
            elif re.fullmatch('fi?u?comp{0,2}', m):
                name, c.whole, c.pops = 'FCOM', m[1] == 'i', len(m) - len(m.rstrip('p'))
        elif m in ('fstp', 'fistp'):
            c.pops = 1
        if m in FLDC:
            c.op, c.o[0].number = self.ops['FLDC'], FLDC.index(m)
            return c
        c.op = self.ops.get(name, self.ops['BAD'])
        if len(ops) > 3:
            c.op = self.ops['BAD']
            return c
        c.count = len(ops)
        for k, o in enumerate(ops):
            t = c.o[k]
            if o is None or o == 'one':
                t.kind, t.reg = 4, o == 'one'
            elif o.type == x86.X86_OP_REG:
                n = i.reg_name(o.reg)
                if n.startswith('st'):
                    t.kind, t.reg = 4, int(n[3:-1]) if '(' in n else 0
                    continue
                t.kind, t.size = 1, o.size
                if n in REGS:
                    t.reg = REGS[n]
                elif 'e' + n in REGS:
                    t.reg = REGS['e' + n]
                elif len(n) == 2 and n[1] in 'lh' and n[0] in 'acdb':
                    t.reg, t.high = REGS['e%sx' % n[0]], n[1] == 'h'
                else:
                    c.op = self.ops['BAD']
            elif o.type == x86.X86_OP_IMM:
                t.kind, t.size, v = 2, o.size, o.imm & 0xffffffff
                if own and v in SHORTER and (m == 'cmp' or m == 'mov' and ops[0].type == x86.X86_OP_REG):
                    v = SHORTER[v]
                t.number = v - (1 << 32) if v >> 31 else v
            else:
                t.kind, t.size = 3, o.size
                t.base = REGS[i.reg_name(o.mem.base)] if o.mem.base else -1
                t.index = REGS[i.reg_name(o.mem.index)] if o.mem.index else -1
                t.scale, t.segment, v = o.mem.scale, i.reg_name(o.mem.segment) == 'fs' if o.mem.segment else 0, o.mem.disp & 0xffffffff
                t.number = v - (1 << 32) if v >> 31 else v
        if m == 'call':
            c.args, c.pops, c.whole = args
        if m == 'jmp' and outside:
            c.rep, c.args = 1, -1
        return c


def past_jumps(p):
    """The same program with calls and pointers that go to the functions themselves instead of the table of jumps"""
    q, jumps = matchwin.Program(), p.map.thunks
    base, code, size = q.exe.sections['.text']
    for a, b in zip(q.starts, q.starts[1:]):
        if a in jumps or a >= p.c:
            continue
        for i in machine.disasm(bytes(code[a - base:b - base]), a):
            if i.bytes[0] in (0xe8, 0xe9) and i.operands[0].imm in jumps:
                struct.pack_into('<i', code, i.address - base + 1, jumps[i.operands[0].imm] - i.address - 5)
    for k, v in q.exe.fixups.items():
        if v in jumps:
            low, data = q.exe.object_at(k)[:2]
            struct.pack_into('<I', data, k - low, jumps[v])
            q.exe.fixups[k] = jumps[v]
    q.code = bytes(q.exe.code[1])
    q.starts = [a for a in q.starts if a not in jumps]
    return q


def low_data(p, v):
    low, data = p.exe.sections['.data'][:2]
    return low <= v < low + len(data) - 64 and v not in p.name


class Pair:
    """A function of ours and the program's, ready to go through"""
    def __init__(self, t, p, o, name, code, relocs, section, a, b, imports, shared):
        self.t, self.p, self.name, self.a, self.b, self.shared = t, p, name, a, b, shared
        c = t.c
        c.forget()
        self.keep = []
        self.slots = shared['slots']
        for low, high, data, kind in shared['regions']:
            c.add_region(u32(low), u32(high), data, kind)
        # ours: the code, and the constants of the file
        code = bytearray(code)
        used = {}
        for at, n, sec, value, add, relative in relocs:
            plain = re.sub('^sub_', '', linkhell.plain(n))
            if sec < 0:
                continue
            if n == '__except_list':
                v = 0
            elif n.startswith('__imp_'):
                v = self.slots.get(n[len('__imp__'):].split('@')[0], 0x7f000000 + 64 * len(used)) + add
            elif plain in p.at or n in p.at:
                v = p.at.get(plain, p.at.get(n)) + (0 if relative else add)
            elif sec == section and not relative:
                v = OURS + value + add
            elif sec in o.sections:
                v = CONSTANTS + sec * 0x100000 + value + add
                used[sec] = 1
            else:
                v = 0x70000000 + 0x1000 * shared['strange'].setdefault(n, len(shared['strange'])) + add
            if relative:
                v -= OURS + at + 4
            code[at:at + 4] = struct.pack('<I', v & 0xffffffff)
        for sec in used:
            data = bytearray(o.sections[sec][0])
            for at, k, kind in o.sections[sec][1]:
                n, value, s = o.symbols[k][:3]
                v = p.at.get(linkhell.plain(n), p.at.get(n))
                if v is None:
                    v = CONSTANTS + s * 0x100000 + value if s in o.sections else 0x70000000
                if at + 4 <= len(data):
                    data[at:at + 4] = struct.pack('<I', v + struct.unpack_from('<I', data, at)[0] & 0xffffffff)
            data = bytes(data) + bytes(8)
            self.keep.append(data)
            c.add_region(u32(CONSTANTS + sec * 0x100000), u32(CONSTANTS + sec * 0x100000 + len(data)), data, 0)
        code = bytes(code)
        self.keep.append(code)
        c.add_region(u32(OURS), u32(OURS + len(code)), code, 3)
        self.code = code
        tables = lambda some, names: min((k for k, n in names.items() if n is None and (k + 4 in names or k - 4 in names)), default=len(some))
        names, _ = meaning.ours(p, o, code, relocs)
        part, others, _ = meaning.theirs(p, a, b, {})
        self.saved = set()
        self.sides = [(OURS, code[:tables(code, names)]), (a, part[:tables(part, others)])]
        calls = []
        for low, part in self.sides:
            calls.append(self.own(low, part, low + len(code) if low == OURS else b))
        for v in calls[0] ^ calls[1]:
            if not p.library(v):                       # in place on one side
                shared['how'].setdefault(v, 1)
        for v, (how, takes) in shared['known'].items():
            c.know(u32(v), how, takes)
        for v, k, size in shared['places in the frame']:
            c.know_size(u32(v), k, size)
        c.know(u32(a), 0, shared['known'].get(a, (0, -1))[1])
        texts = [w for w in (meaning.what_is(p.exe.read(v, 60), NO_NUMBER) for v in sorted({v for k, v in p.exe.fixups.items() if a <= k < b and low_data(p, v)})) if w]
        words = b''.join(eval(w[5:]).encode('latin1')[:60].ljust(64, b'\0') for w in texts[:256])
        c.set_own(u32(a), u32(b))
        c.set_stops(u32(p.at.get('error', 0)))
        c.set_words(words, len(words) // 64)
        for v in calls[0] ^ calls[1]:
            if p.base <= v < p.base + len(p.code) and v not in shared['models'] and not p.library(v):
                c.know(u32(v), 1, shared['known'].get(v, (0, -1))[1])

    def own(self, low, part, end):
        """Takes the function's own instructions apart. -> which functions of the program it calls"""
        code, out = list(machine.disasm(part, low)), set()
        self.saves(code)
        for k, i in enumerate(code):
            args, outside = (-1, 0, 0), False
            if i.mnemonic == 'jmp' and i.operands[0].type == x86.X86_OP_IMM:
                outside = not low <= i.operands[0].imm < end
                if outside:
                    out.add(i.operands[0].imm)
            if i.mnemonic == 'call':
                args = self.args(code, k)
                if i.operands[0].type == x86.X86_OP_IMM and not low <= i.operands[0].imm < end:
                    out.add(i.operands[0].imm)
            self.t.c.add_code(ctypes.byref(self.t.decode(i, 1, args, outside)))
        return {v for v in out if v < 0x5fffffff}

    def saves(self, code):
        """The registers that a function saves at the start are no parameters of what it calls"""
        written = set()
        for i in code[:60]:
            if i.mnemonic == 'push' and i.op_str in ('ebx', 'esi', 'edi', 'ebp') and i.op_str not in written:
                self.saved.add(i.address)
                written.add(i.op_str)
            elif i.operands and i.operands[0].type == x86.X86_OP_REG and i.mnemonic not in ('push', 'cmp', 'test'):
                written.add(i.op_str.split(',')[0])

    def args(self, code, k):
        """(how many parameters, are they taken off by the function itself?, may it have a "this"?)"""
        i, pushed = code[k], 0
        for j in code[k + 1:k + 12]:
            if j.mnemonic == 'add' and j.op_str.startswith('esp, '):
                return j.operands[1].imm // 4, 0, 0
            if j.mnemonic[0] == 'j' or j.mnemonic in ('call', 'ret', 'push', 'pop'):
                break
        this = table = False
        for j in reversed(code[max(0, k - 40):k]):
            if j.mnemonic[0] == 'j' or j.mnemonic in ('call', 'ret'):
                break
            pushed += j.mnemonic == 'push' and j.address not in self.saved
            this = this or j.op_str.startswith('ecx, ') and j.mnemonic in ('mov', 'lea')
            table = table or j.op_str.endswith('[ecx]') and j.mnemonic == 'mov'
        if i.operands[0].type == x86.X86_OP_IMM:
            known = self.shared['known'].get(i.operands[0].imm, (0, -1))
            v = i.operands[0].imm
            if known[1] < 0 and v in self.shared['usual']:
                return self.shared['usual'][v], 0, 0
            return -1 if known[1] < 0 else known[1] // 4, 0, this and self.p.name.get(v, '').startswith('?')
        return pushed, 1, this and table                  # a virtual function

    def more(self, at):
        """Takes apart what is missing, from here to the end of the block"""
        p = self.p
        low = p.base if p.base <= at < p.base + len(p.code) else OURS
        data = p.code[at - p.base:at - p.base + 4000] if low == p.base else self.code[at - OURS:at - OURS + 4000]
        if not data or low == OURS and not 0 <= at - OURS < len(self.code):
            return False
        code = []
        for i in machine.disasm(data, at):
            code.append(i)
            if i.mnemonic in ('ret', 'jmp'):
                break
        if at in p.name:
            self.saves(code)
        for k, i in enumerate(code):
            args = self.args(code, k) if i.mnemonic == 'call' else (-1, 0, 0)
            self.t.c.add_code(ctypes.byref(self.t.decode(i, 0, args, False)))
        return bool(code)

    def run(self, side, seed, every, limit, this):
        c, entry = self.t.c, self.sides[side][0]
        floats = self.shared['floats']
        while True:
            s = c.run(side, u32(entry), u32(seed), every, u32(limit), u32(this), floats, len(floats))
            if s != 1:
                return s
            if not self.more(c.run_of(side).contents.need):
                return 6

    def give(self, values):
        n = min(len(values), 4096)
        flat = (u32 * (3 * n + 3))()
        for k, ((key, version), v) in enumerate(list(values.items())[:n]):
            flat[3 * k:3 * k + 3] = [key, version, v & 0xffffffff]
        self.t.c.give(flat, n)

    def both(self, seed, values, every, limit):
        """Both sides; puts right what no game would have, a pointer to nowhere or a float without sense. -> their states, what differs"""
        c, this = self.t.c, HEAP + 0x7000000
        values = dict(values)
        for turn in range(40):
            self.give(values)
            change = {}
            states = []
            for side in 0, 1:
                s = self.run(side, seed, every, limit, this)
                states.append(s)
                r = c.run_of(side).contents
                if s == 3:
                    for bad in r.wild_base, r.wild_index:
                        z = next((z for z in reversed(r.reads[:r.nreads]) if z.value == bad and (z.key, z.version) not in change
                                  and (bad or z.asks >= r.nasks - 40)), None)
                        if z is None or bad == r.wild_index and bad < 0x10000:
                            continue
                        change[z.key, z.version] = HEAP + (hash((z.key, z.version, seed)) & 0xffff) * 0x1000 if bad == r.wild_base \
                            else hash((z.key, seed)) % 8
                        break
                for z in r.reads[:min(r.nreads, 3000)]:
                    if z.fl == 1 and (z.key, z.version) not in values and (z.value >> 23 & 255 < 90 and z.value or z.value >> 23 & 255 > 160):
                        change[z.key, z.version] = struct.unpack('<I', struct.pack('<f', (hash((z.key, seed)) % 20001 - 10000) / 64))[0]
                    elif z.fl == 3 and (z.key, z.version) not in values and (z.value >> 20 & 0x7ff < 900 and z.value or z.value >> 20 & 0x7ff > 1100):
                        change[z.key, z.version] = struct.unpack('<II', struct.pack('<d', (hash((z.key, seed)) % 20001 - 10000) / 64))[1]
            new = {k: v for k, v in change.items() if values.get(k) != v}
            if not new:
                break
            values.update(new)
        found, rough = (Found * 8)(), ctypes.c_int()
        n = c.compare(found, 8, self.shared['result'](self.name), ctypes.byref(rough))
        return states, [(f.kind, f.event, f.n, f.key, f.a, f.b) for f in found[:min(n, 8)]], values, rough.value

    def branches(self, compared=False):
        """{(side, address): which ways it went}; compared: only in runs that came to the end on both sides, so that all was compared"""
        at = self.t.c.compared_at if compared else self.t.c.went_at
        out = {}
        for side, (low, part) in enumerate(self.sides):
            for i in self.jumps(side):
                out[side, i] = at(u32(i))
        return out

    @functools.lru_cache(None)
    def jumps(self, side):
        low, part = self.sides[side]
        return [i.address for i in machine.disasm(part, low) if i.mnemonic[0] == 'j' and i.mnemonic != 'jmp']

    def test(self, seconds, rng, force=False):
        c, start = self.t.c, time.time()
        self.found, self.rough, self.unset = collections.OrderedDict(), 0, 0
        self.stops = collections.Counter()
        self.states, tried, queue, seen, met = collections.Counter(), 0, collections.deque(), set(), set()
        limit = 60000

        def one(seed, values, every):
            nonlocal tried, limit
            tried += 1
            states, found, values, rough = self.both(seed, values, every, limit)
            self.states[max(states)] += 1
            if max(states) not in (0, 5):
                self.stops[max(states), max('%x' % c.run_of(k).contents.last for k in (0, 1) if states[k] == max(states))] += 1
            if limit < 100000 and tried > 20 and self.states[2] > tried * .3:
                limit = 3000000                             # it has large loops
            self.rough += bool(rough)
            if found and max(states) != 5:
                key = found[0][0], found[0][3] if found[0][0] != 2 else (found[0][4], found[0][5]), found[0][2]
                close = any(c.run_of(s).contents.rounded for s in (0, 1))
                self.found.setdefault((key, close), []).append((seed, values, every, found, tuple(states)))
            now = {k: v for k, v in self.branches().items() if v}
            new = any(v & ~old.get(k, 0) for k, v in now.items())
            old.update(now)
            if new or len(corpus) < 6:
                corpus.append((seed, values, every))
            return new
        old, corpus = {}, []
        for seed in range(60):
            one(seed, {}, (0, 9, 3)[seed % 3])
            if time.time() - start > seconds / 3:
                break
        done = collections.Counter()
        while time.time() - start < seconds:
            open_ = [k for k, v in self.branches().items() if v in (1, 2)]
            if not open_ and tried > 1500 and time.time() - start > seconds / 6:
                break
            # one that reaches a branch of which only one way is known
            seed, values, every = corpus[rng.randrange(len(corpus))] if rng.random() < .5 or not corpus else corpus[-1 - rng.randrange(min(8, len(corpus)))]
            if rng.random() < .1:
                values, seed = {}, rng.randrange(1 << 30)
            _, _, values, _ = self.both(seed, values, every, limit)
            tried += 1
            side = rng.randrange(2)
            r = c.run_of(side).contents
            reads, asks = r.reads[:min(r.nreads, 4000)], r.asks[:min(r.nasks, 6000)]
            some = [(k, q) for k, q in enumerate(asks) if q.kind == 3 or (side, q.at) in old and old[side, q.at] in (1, 2)]
            if some:
                least = min(done[side, q.at] for _, q in some)
                some = [x for x in some if done[side, x[1].at] <= least + 2]
                k, q = rng.choice(some)
                done[side, q.at] += 1
                before = [z for z in reads if z.asks <= k]
                tries = self.ideas(q, before, rng, seed, values, every, side, limit)
                for change in tries[:24]:
                    one(seed, {**values, **change}, every)
                    if time.time() - start > seconds:
                        break
            elif reads:
                change = {}
                for z in rng.sample(reads, min(len(reads), rng.choice((1, 1, 2, 4)))):
                    change[z.key, z.version] = rng.choice((0, 1, 2, z.value + 1, z.value - 1, z.value ^ 0x8000, rng.randrange(256), rng.randrange(1 << 24), -rng.randrange(1 << 24)))
                one(seed, {**values, **change}, every)
        self.tried = tried
        ways = self.branches()
        self.open = [k for k, v in ways.items() if v != 3]
        self.all = len(ways)
        self.ways, self.forced = ways, collections.OrderedDict()
        self.never = [k for k, v in self.branches(True).items() if v != 3]
        if force and self.never:
            self.turn_round(seconds, rng, corpus, limit)

    def turn_round(self, seconds, rng, corpus, limit):
        """Goes on behind the branches that no numbers led to: the same question of the run gets the other answer in both codes"""
        c, start = self.t.c, time.time()
        runs, better, done, self.cases = [(*x, ()) for x in corpus], [], collections.Counter(), {}
        runs += [(*x, (-n,)) for x in corpus for n in (1, 2, 4)]        # < 0: each jump back of a loop is made so many times at most
        while time.time() - start < seconds:
            open_ = {k for k, v in self.branches(True).items() if v != 3}
            if not open_ and all(all(x) for x in self.cases.values()) and time.time() - start > 1:
                break
            seed, values, every, turned = runs[rng.randrange(len(runs))] if rng.random() < .4 or not better else better[-1 - rng.randrange(min(12, len(better)))]
            self.set_turned(turned)
            _, _, values, _ = self.both(seed, values, every, limit)
            side, last = rng.randrange(2), max((k & 0xffffff for k in turned if k >= 0), default=-1)
            r, first = c.run_of(side).contents, {}
            for q in r.asks[:min(r.nasks, 6000)]:
                if q.kind == 3 or q.number <= last:
                    continue
                if c.before_table_at(u32(q.at)):
                    if q.kind == 0 and 0 < q.b < 126 and q.number < 1 << 24:
                        tried = self.cases.setdefault((side, q.at), [0] * (q.b + 1))
                        n = tried.index(0) if 0 in tried else rng.randrange(q.b + 1)
                        if not tried[n] or rng.random() < .3:
                            first.setdefault((q.at, n + 2), []).append(q.number | n + 1 << 24)
                elif (side, q.at) in open_:
                    first.setdefault((q.at, q.taken), []).append(q.number)
            if not first or len(turned) >= 64:
                if len(runs) < 400:
                    runs.append((rng.randrange(1 << 30), {}, every, rng.choice(((), (-1,), (-2,), (-3,), (-8,)))))
                continue
            least = min(done[side, k] for k in first)
            k = rng.choice([k for k in first if done[side, k] <= least + 1])
            done[side, k] += 1
            turned += first[k][0] if rng.random() < .7 else rng.choice(first[k]),
            if k[1] > 1:
                self.cases[side, k[0]][k[1] - 2] = 1
            before = self.branches(), self.branches(True)
            self.set_turned(turned)
            states, found, values, rough = self.both(seed, values, every, limit)
            if found and max(states) != 5:
                key = found[0][0], found[0][3] if found[0][0] != 2 else (found[0][4], found[0][5]), found[0][2]
                self.forced.setdefault(key, []).append((seed, values, every, found, turned, '%x' % (k[0] if side else k[0] - OURS)))
            if any(v & ~old[k] for old, now in zip(before, (self.branches(), self.branches(True))) for k, v in now.items()):
                runs.append((seed, values, every, turned))
                better.append(runs[-1])
        self.set_turned(())
        self.never = [k for k, v in self.branches(True).items() if v != 3]

    def set_turned(self, turned):
        at = [k for k in turned if k >= 0]                                  # the number of the question, and the case
        self.t.c.set_turned((u32 * 64)(*at), len(at), -min(turned, default=0) if len(at) < len(turned) else 0)

    def ideas(self, q, before, rng, seed, values, every, side, limit):
        """What to change so that a comparison comes out the other way"""
        out = []
        if q.kind == 2:
            for x, y in (q.x, q.y), (q.y, q.x):
                for z in reversed(before[-400:]):
                    f = struct.unpack('<f', struct.pack('<I', z.value))[0]
                    if f == x:
                        for v in (y, y + abs(y) / 100 + .01, y - abs(y) / 100 - .01):
                            if abs(v) < 1e38:
                                out.append({(z.key, z.version): struct.unpack('<I', struct.pack('<f', v))[0]})
                        break
        else:
            a, b = q.a & 0xffffffff, q.b & 0xffffffff
            wants = [(a, x) for x in (b, b + 1, b - 1)] + [(b, x) for x in (a, a + 1, a - 1)] if q.kind == 0 else \
                [(a, a ^ b), (a, a | b), (a, a & ~b)] + [(a, a ^ 1 << k) for k in range(32) if b >> k & 1][:6] if q.kind == 1 else [(a, x) for x in range(24)]
            if q.kind == 3:
                rng.shuffle(wants)
            for have, want in wants:
                for size in 4, 2, 1:
                    mask = (1 << 8 * size) - 1
                    if have & 0xffffffff not in (have & mask, (have & mask) - (1 << 8 * size) & 0xffffffff if have >> 8 * size - 1 & 1 else -1):
                        continue
                    hits = 0
                    for z in reversed(before[-600:]):
                        for sh in range(0, 32, 8 * size):
                            if z.value >> sh & mask == have & mask:
                                out.append({(z.key, z.version): z.value & ~(mask << sh) | (want & mask) << sh})
                                hits += 1
                                break
                        if hits >= 3:
                            break
        rng.shuffle(out)
        # which of the values read goes into it, and how much
        last = before[-60:]
        for z in rng.sample(last, min(len(last), 5)):
            key = z.key, z.version
            step = rng.choice((1, 256, 65536))
            self.give({**values, key: z.value + step})
            self.run(side, seed, every, limit, HEAP + 0x7000000)
            r = self.t.c.run_of(side).contents
            w = next((w for w in r.asks[:min(r.nasks, 6000)] if w.at == q.at), None)
            first = q
            if w is None or w.kind != q.kind:
                continue
            if q.kind == 2:
                d = (w.x - w.y) - (first.x - first.y)
                want = -(first.x - first.y)
            else:
                d = (w.a - w.b) - (first.a - first.b) if q.kind == 0 else w.a - first.a
                want = -(first.a - first.b) if q.kind == 0 else rng.randrange(12) - first.a
            if d and abs(want / d * step) < 1 << 31:
                n = z.value + int(round(want / d * step))
                out[:0] = [{key: n + x} for x in (0, step, -step, 1, -1)]
        for z in rng.sample(before, min(len(before), 3)):
            out.append({(z.key, z.version): rng.choice((0, 1, -1, 2, 3, HEAP + 0x5000 * rng.randrange(1000), rng.randrange(1 << 16), rng.randrange(1 << 25) - (1 << 24)))})
        return out


def record_sizes():
    """{type: size} for the records of the source, from their definitions"""
    size = {'int': 4, 'float': 4, 'unsigned': 4, 'DWORD': 4, 'BOOL': 4, 'long': 4, 'char': 1, 'BYTE': 1, 'short': 2, 'WORD': 2, 'double': 8, 'RECT': 16, 'POINT': 8}
    align = dict(size, RECT=4, POINT=4)
    text = ''
    for folder in (photex.game, *matchwin.FOLDERS.get(photex.game, ())):
        for f in sorted(glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.[ch]*'))):
            text += re.sub(r'/\*.*?\*/|//[^\n]*', '', open(f, encoding='latin1').read(), flags=re.S)
    numbers = {n: int(v, 0) for n, v in re.findall(r'^\s*#define (\w+)\s+(\d\w*)\s*$', text, re.M)}
    for turn in range(6):
        for body, name in re.findall(r'typedef struct\s*\w*\s*\{([^{}]*)\}\s*(\w+)\s*;', text):
            at = most = 0
            for line in body.split(';'):
                m = re.match(r'\s*(?:unsigned |signed |struct |const )*(\w+)\s*(.*)', line, re.S)
                if not m:
                    continue
                for one in re.sub(r'\([^()]*\)$', '', m[2]).split(','):
                    pointer = '*' in one
                    if not pointer and m[1] not in size:
                        at = None
                        break
                    big, al = (4, 4) if pointer else (size[m[1]], align[m[1]])
                    n = 1
                    for k in re.findall(r'\[\s*(\w+)\s*\]', one):
                        n *= numbers.get(k) or (int(k, 0) if k[0].isdigit() else 0)
                    at, most = (at + al - 1) // al * al + big * n, max(most, al)
                if at is None:
                    break
            if at and name not in size:
                size[name], align[name] = (at + most - 1) // most * most, most
    return size


def shared_things(p, objects, paths_of):
    exe = p.exe
    slots = {n: v for v, n in exe.imports.items()}
    out = {'slots': slots, 'strange': {}, 'how': {}, 'regions': []}
    for n, (low, data) in ((n, x[:2]) for n, x in exe.sections.items()):
        if n == '.text':
            out['regions'].append((low, low + len(p.code), p.code, 3))
        elif n == '.rdata':
            data = bytes(data)
            out['regions'].append((low, low + len(data), data, 0))
        elif n == '.data':
            data = bytes(data)
            size = len(data.rstrip(b'\0')) + 4 & ~3
            out['regions'].append((low, low + size, data[:size], 1))
            out['data'] = low, size
        elif n == '.idata':
            out['regions'].append((low, low + len(data), bytes(data), 2))
    # what the functions take off the stack, and how many parameters they usually get
    takes = {m[1]: int(m[2]) for path in paths_of.values() for s in linkhell.symbols(path) for m in [re.match(r'__imp__(\w+)@(\d+)$', s[0])] if m}
    for lib in 'USER32 KERNEL32 GDI32 ADVAPI32 SHELL32 COMDLG32 WINMM'.split():      # those that only the libraries call
        for folder in glob.glob(os.path.join(LIBRARIES, '[Ll][Ii][Bb]', lib + '.[Ll][Ii][Bb]')):
            for n, k in re.findall(rb'__imp__(\w+)@(\d+)\0', open(folder, 'rb').read()):
                takes.setdefault(n.decode(), int(k))
    known, models = {}, {p.at[n]: k for n, k in MODELS.items() if n in p.at}
    for a in p.starts[:-1]:
        t = meaning.takes_away(p, a) or TAKES.get(p.name.get(a), 0)
        known[a] = models.get(a, 0), t if t else -1
    for n in ENTERED:
        if n in p.at:
            known[p.at[n]] = 1, -1
    # functions that only look at a text or a place: what they get is compared, they are not entered
    size, places = record_sizes(), []
    out['places in the frame'] = places
    prototype = re.compile(r'^(?:static )?\w+ \**(\w+)\(([^)]*)\)\s*\n\{', re.M)
    for f in glob.glob(os.path.join(photex.ROOT, 'src', photex.game, '*.c')):
        for n, params in prototype.findall(open(f, encoding='latin1').read()):
            if n in p.at:
                for k, one in enumerate(params.split(',')[:12]):
                    m = re.match(r'\s*(?:const )?(\w+) \*\w+$', one)
                    if m and m[1] not in ('char', 'BYTE', 'void', 'FILE'):
                        places.append((p.at[n], k, size.get(m[1], 0)))
            if n in p.at and re.match('draw|text|error|openFile|play|say|load|show|display|set|find|add|new', n) and re.search(r'\bchar \*|\bVEC \*', params) and \
                    not re.search('Matrix|Inside$|^addObjectToWorld$', n):
                known[p.at[n]] = 2, known.get(p.at[n], (0, -1))[1]
    for n in '_fopen _fprintf _printf _remove _fwrite _fclose _fseek _fputs'.split():
        if n in p.at:
            known[p.at[n]] = 2, -1
    for v, n in exe.imports.items():
        known[v] = 1000 + 100 * FILLED[n][0] + min(FILLED[n][1], 99) if n in FILLED else 0, takes.get(n, -1)
    usual = collections.defaultdict(collections.Counter)
    last = []
    code = []
    for i in machine.disasm(p.code[:p.c - p.base], p.base):
        code.append(i)
    k = 0
    # disasm stops at bytes that are no code: begin again at each function
    seen = set()
    for a, b in zip(p.starts, p.starts[1:]):
        if a >= p.c:
            break
        code = list(machine.disasm(p.code[a - p.base:b - p.base], a))
        for k, i in enumerate(code):
            if i.mnemonic == 'call' and i.op_str.startswith('0x'):
                for j in code[k + 1:k + 8]:
                    if j.mnemonic == 'add' and j.op_str.startswith('esp, '):
                        usual[i.operands[0].imm][j.operands[1].imm // 4] += 1
                        break
                    if j.mnemonic[0] == 'j' or j.mnemonic in ('call', 'ret', 'push', 'pop'):
                        break
    out['usual'] = {a: min(c, key=lambda n: (-c[n], n)) for a, c in usual.items()}
    out['known'], out['models'] = known, models
    # results
    void, floats, small = meaning.without_result(), set(), {}
    for folder in (photex.game, *matchwin.FOLDERS.get(photex.game, ())):
        for f in glob.glob(os.path.join(photex.ROOT, 'src', folder, '*.[ch]*')):
            for kind, n in re.findall(r'^(?:static )?((?:unsigned |signed )?(?:float|double|char|short|BYTE|WORD))\s+((?:\w+::)?\w+)\(', open(f, encoding='latin1').read(), re.M):
                if kind in ('float', 'double'):
                    floats.add(n)
                else:
                    small[n] = 3 if 'char' in kind or kind == 'BYTE' else 4

    def result(name):
        m = re.match(r'\?(\w+)@(\w+)@@', name)
        name = '%s::%s' % (m[2], m[1]) if m else re.sub(r'^\?(\w+)@@.*', r'\1', name)
        return 0 if name in void or '?' in name else 2 if name in floats else small.get(name, 1)
    out['result'] = result
    libm = '_sqrt _sin _cos _tan _atan _atan2 _fabs _floor _ceil _pow _exp _log _atof _asin _acos'.split()
    some = [p.at[n] for n in floats if n in p.at] + [p.at[n] for n in libm if n in p.at]
    out['floats'] = (u32 * len(some))(*some)
    # variables with a value that are read or written by their address alone: they may have another value
    low, size = out['data']
    changes = bytearray(size)
    for a, b in zip(p.starts, p.starts[1:]):
        if a < p.c:
            for i in machine.disasm(p.code[a - p.base:b - p.base], a):
                for o in i.operands:
                    if o.type == x86.X86_OP_MEM and not o.mem.base and not o.mem.index and low <= o.mem.disp & 0xffffffff < low + size and i.mnemonic != 'lea':
                        v = o.mem.disp & 0xffffffff
                        if v in p.name or not any(meaning.what_is(p.exe.read(v - k, 40), NO_NUMBER) for k in (0, 4) if v - k >= low):  # a text that is copied is no variable
                            changes[v - low & ~3] = 1
    out['changes'] = (ctypes.c_uint8 * size).from_buffer(changes)
    return out


def shown(p, pair, f):
    kind, event, n, key, a, b = f
    name = lambda v: p.exe.imports.get(v) or p.name.get(v) or '%x' % v

    def place(v):
        k = bisect.bisect(places, v) - 1
        return '%s+%x' % (p.name[places[k]], v - places[k]) if k >= 0 and v - places[k] < 0x40000 and p.exe.sections['.data'][0] <= v < 0x900000 else '%x' % v
    places = pair.shared.setdefault('places', sorted(p.name))
    return {1: lambda: 'after %d calls %s is %x, ours %x' % (event, place(key * 4 & 0xffffffff), b, a), 2: lambda: 'call %d is %s, ours %s' % (event, name(b), name(a)),
            3: lambda: 'call %d, %s, parameter %d is %x, ours %x' % (event, name(key), n, b, a), 4: lambda: '%d calls, ours %d' % (b, a),
            7: lambda: 'call %d, %s, what parameter %d points to has %x at %d, ours %x' % (event, name(key), n // 1000, b, n % 1000, a),
            5: lambda: 'the result is %x, ours %x' % (b, a), 6: lambda: 'ends with %s, ours with %s' % (STATUS[b], STATUS[a])}[kind]()


def main():
    args, seconds = sys.argv[1:], 20.0
    if '-t' in args:
        k = args.index('-t')
        seconds = float(args[k + 1])
        del args[k:k + 2]
    flags = {a for a in args if a[0] == '-'}
    args = [a for a in args if a[0] != '-']
    photex.game = args.pop(0) if args and args[0] in meaning.GAMES else 'hellbender'
    os.environ.setdefault('PYTHONHASHSEED', '0')
    p, t = matchwin.Program(), Tester()
    program, p = p, past_jumps(p) if p.map.thunks else p
    p.name = {a: n for n, a in p.at.items()}
    p.named, p.jumps = set(p.name), {}
    work = os.environ.get('OBJECTS') or tempfile.mkdtemp()
    try:
        have = {f[:-4]: os.path.join(work, f) for f in os.listdir(work) if f.endswith('.obj')}
        paths_of = have or meaning.compile_files(work, p)
        objects = {n: matchwin.Object(open(path, 'rb').read()) for n, path in paths_of.items()}
        shared = shared_things(p, objects, paths_of)
        t.c.set_changes(shared['changes'], u32(shared['data'][0]), u32(shared['data'][1]))
        same = differ = 0
        for n, o in objects.items():
            if n in ('video', 'joystick', 'texmap'):
                continue
            for name, code, relocs, section in o.functions():
                a = p.at.get(name)
                if a is None or args and n not in args and name not in args and re.sub(r'^\?(\w+)@(\w+)@@.*', r'\2::\1', name) not in args:
                    continue
                code, b = code.rstrip(b'\x90\xcc'), meaning.end(p, a)
                equal = program.compare(a, code, relocs, o, section) is not None        # as long as ours: an exception handler is a start of its own
                if equal != ('-c' in flags):
                    continue
                pair = Pair(t, p, o, name, code, relocs, section, a, b, None, shared)
                pair.test(seconds, random.Random(name), '-f' in flags)
                real = [(k, v) for k, v in pair.found.items() if not k[1]]
                close = [(k, v) for k, v in pair.found.items() if k[1]]
                states = ', '.join('%s %d' % (STATUS[k], v) for k, v in sorted(pair.states.items()))
                print('%x %-10s %-24s %s; %d of %d branches both ways; %d tries (%s)%s' % (
                    a, n, name, 'DIFFERS' if real else 'near' if close else 'the same', pair.all - len(pair.open), pair.all, pair.tried, states,
                    '; %d by rounding' % pair.rough if pair.rough else ''), flush=True)
                for (k, c), v in (real + close)[:6]:
                    print('    %s%dx: %s' % ('(near a border) ' if c else '', len(v), '; '.join(shown(p, pair, f) for f in v[0][3][:3])), flush=True)
                    if '-v' in flags:
                        print('        seed %d every %d %s' % (v[0][0], v[0][2], {'%x.%d' % (q[0] * 4 & 0xffffffff, q[1]): '%x' % (w & 0xffffffff) for q, w in v[0][1].items()}))
                if '-s' in flags and pair.open:
                    print('    stops: ' + ', '.join('%s %s %d' % (STATUS[k], at, v) for (k, at), v in pair.stops.most_common(5)))
                    ways = pair.ways
                    print('    not both ways: ' + ' '.join('%x%s' % (at if side else at - OURS + 0, ' (ours)' if not side else '') + {0: ' never', 1: ' not taken', 2: ' taken'}.get(ways[side, at], '')
                          for side, at in pair.open if side)[:900], flush=True)
                if '-f' in flags:
                    print('    questions turned round: %d of %d branches both ways and compared to the end, %s; not: %s' % (pair.all - len(pair.never), pair.all,
                          'DIFFERS' if pair.forced else 'the same', ' '.join('%x' % at for side, at in pair.never if side) or '-'), flush=True)
                    for k, v in list(pair.forced.items())[:6]:
                        print('        %dx: %s; the last at %s' % (len(v), '; '.join(shown(p, pair, f) for f in v[0][3][:3]), v[0][5]), flush=True)
                same, differ = same + (not real), differ + bool(real)
        print('%d functions did the same in all that was tried, %d did not' % (same, differ))
    finally:
        if not os.environ.get('OBJECTS'):
            shutil.rmtree(work, ignore_errors=True)


if __name__ == '__main__':
    main()
