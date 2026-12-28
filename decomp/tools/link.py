"""Links Terminal Velocity with WLINK 10.0a, as the game was, and compares the result with GAME.EXE.

    python decomp/tools/link.py                  every object file is a stand-in, made from the bytes of your GAME.EXE
    python decomp/tools/link.py sky.c mouse.c    these are what the compiler makes of src/tv
    python decomp/tools/link.py ready            so are all files whose functions are all the program's
    python decomp/tools/link.py ready --whole    and the complete file, with what isn't in our sources from your GAME.EXE

A stand-in has the code, the values and the fixups of its part of the program (objects.txt, data.txt), so the link
shows what is right about the borders, the options and the libraries, and our own files can take the places one by one.
Of a file that is ours, stand-ins still have the _BSS, if it doesn't define it, and the game's content (CONTENT).
Nothing of it is kept but build/tv/vox.exe and vox.map. WATCOM_DIR, MASM_DIR and DOSBox as in match.py and matchasm.py.
"""
import bisect
import collections
import glob
import os
import shutil
import struct
import subprocess
import sys
import tempfile

import data
import match
import matchasm
import omf
import photex

LIBRARY = 0x505a9               # from here on the code is the C library's
LINK = 'system dos4g\nname vox\noption map=vox.map\noption stack=16k\n'
SEGMENTS = ['_TEXT', 'CONST', 'CONST2', '_DATA', '_BSS']
LIBRARY_NAMES = {'_argv': '_argv', '_argc': '_argc'}      # variables of the library that our sources use


CONTENT = {'font': ['smallFont']}       # what isn't in our sources because it is the game's content: comes from your GAME.EXE


def record(kind, body):
    r = bytes([kind]) + struct.pack('<H', len(body) + 1) + body
    return r + bytes([-sum(r) & 255])


def name(s):
    return bytes([len(s)]) + s.encode()


def index(i):
    return bytes([i]) if i < 128 else bytes([0x80 | i >> 8, i & 255])


def pieces(raw):
    """Where the pieces of code (LEDATA records) of an object file end. The linker writes the fixups in their order"""
    i, out = 0, []
    while i < len(raw):
        kind, size = raw[i], struct.unpack_from('<H', raw, i + 1)[0]
        if kind in (0xa0, 0xa1) and raw[i + 3] == 1:
            wide = 4 if kind & 1 else 2
            out.append(int.from_bytes(raw[i + 4:i + 4 + wide], 'little') + size - 2 - wide)
        i += 3 + size
    return out


def number(b, i):
    """An index of the object file's lists, and where it ends"""
    return ((b[i] & 127) << 8 | b[i + 1], i + 2) if b[i] & 128 else (b[i], i + 1)


def arrange(module, names):
    """The object file with the variables of its _BSS in this order; a number is that many bytes that nothing uses"""
    bss = next(n for n, s in enumerate(module.segments) if s[0] == '_BSS')
    ours = sorted((o, n) for n, (s, o) in module.publics.items() if s == bss)
    starts = [o for o, _ in ours]
    sizes = {n: b - a for (a, n), b in zip(ours, starts[1:] + [len(module.segments[bss][2])])}
    if sorted(sizes) != sorted(n for n in names if isinstance(n, str)):
        raise SystemExit('data.txt: the order has not the variables of the file: %s' % sorted(set(sizes) ^ set(map(str, names))))
    places, end = {}, 0
    for n in names:
        if isinstance(n, str):
            places[n] = end
        end += sizes[n] if isinstance(n, str) else n

    def moved(at):
        o, n = ours[max(bisect.bisect_right(starts, at) - 1, 0)]
        return places[n] + at - o

    out, raw, i, at = [], module.raw, 0, 0
    while i < len(raw):
        kind, size = raw[i], struct.unpack_from('<H', raw, i + 1)[0]
        b, i = bytearray(raw[i + 3:i + 2 + size]), i + 3 + size
        if kind & 0xfe == 0x98:
            at += 1
            if at == bss + 1:
                struct.pack_into('<I' if kind & 1 else '<H', b, 1, end)
        elif kind & 0xfe == 0x90 and b[1] == bss + 1:
            j = 2
            while j < len(b):
                j += 1 + b[j]
                form = '<I' if kind & 1 else '<H'
                struct.pack_into(form, b, j, moved(struct.unpack_from(form, b, j)[0]))
                j = number(b, j + struct.calcsize(form))[1]
        elif kind & 0xfe == 0x9c:
            piece, j = bytearray(out[-1][1]), 0
            begin = 5 if out[-1][0] & 1 else 3
            while j < len(b):
                if not b[j] & 0x80 or b[j + 2] & 0x88 or not b[j + 2] & 4:
                    raise SystemExit('a fixup of a kind that isn\'t known here')
                where, how, j = (b[j] & 3) << 8 | b[j + 1], b[j + 2], j + 3
                if how >> 4 & 7 < 3:
                    j = number(b, j)[1]
                target, j = number(b, j)
                if how & 3 == 0 and target == bss + 1:
                    struct.pack_into('<I', piece, begin + where, moved(struct.unpack_from('<I', piece, begin + where)[0]))
            out[-1] = out[-1][0], piece
        out.append((kind, b))
    return b''.join(record(k, bytes(b)) for k, b in out)


def second_names(module, aliases):
    """The object file with more names for places in its variables"""
    out = b''
    for n, variable, offset in aliases:
        s, at = module.publics[variable]
        out += record(0x91, b'\x02' + index(s + 1) + name(n) + struct.pack('<I', at + offset) + b'\0')
    i = 0
    while module.raw[i] & 0xfe not in (0x90, 0xa0):
        i += 3 + struct.unpack_from('<H', module.raw, i + 1)[0]
    return module.raw[:i] + out + module.raw[i:]


class Program:
    def __init__(self, modules, assembled):
        self.exe, self.map, self.symbols = match.load()
        self.modules, self.assembled = modules, assembled
        self.code_base, self.code, _ = self.exe.code
        self.data_base, self.data, _ = self.exe.objects[1]
        starts = sorted((a, f) for a, f in photex.table('objects.txt').items() if 0x10010 <= a < LIBRARY)
        self.files = [f for _, f in starts]
        self.starts = [a for a, _ in starts]
        self.parts = {'_TEXT': {f: (a, b) for (a, f), b in zip(starts, self.starts[1:] + [LIBRARY])}}
        for segment, places in data.layout().items():
            self.parts[segment] = {f: (a, b) for (a, f), (b, _) in zip(places, places[1:])}
        self.where = sorted((a, b, f, s) for s in self.parts for f, (a, b) in self.parts[s].items())
        self.publics = collections.defaultdict(list)
        self.place_library()
        for n, a in self.symbols.items():
            w = self.find(a)
            if w and n not in LIBRARY_NAMES:
                self.publics[w[2], w[3]].append((a, n))
        for v in self.publics.values():
            v.sort()

    def find(self, a):
        i = bisect.bisect_right(self.where, (a, 1 << 40)) - 1
        return self.where[i] if i >= 0 and a < self.where[i][1] else None

    def place_library(self):
        """What our object files call of the library: {address: name}, and by file, in the order of the code"""
        ours = {n for m in self.modules.values() for n in m.publics}
        ours |= {n for n, a in self.symbols.items() if self.find(a)}
        self.library, self.sources, calls = {}, collections.defaultdict(set), []
        ends = self.map.ends()
        for source, m in self.modules.items():
            for f, s, start, end in match.functions(m):
                if f not in self.symbols or self.symbols[f] >= LIBRARY:
                    continue
                at = self.symbols[f]
                file = self.files[bisect.bisect_right(self.starts, at) - 1]
                self.sources[file].add(source)
                same = not match.compare(m, f, s, start, end, self.exe, self.symbols, ends)
                for s2, o, _, relative, target in m.fixups:
                    if s2 != s or not start <= o < end or not isinstance(target, str) or target in ('DGROUP', 'FLAT'):
                        continue
                    calls.append((at + o - start, file, target))
                    if same and target not in ours:
                        p = at + o - start - self.code_base
                        to = int.from_bytes(self.code[p:p + 4], 'little', signed=True)
                        to += at + o - start + 4 if relative else -int.from_bytes(m.segments[s][2][o:o + 4], 'little', signed=True)
                        if to >= LIBRARY and not self.find(to):
                            self.library.setdefault(to, target)
        for n, real in LIBRARY_NAMES.items():
            self.library[self.symbols[n]] = real
        self.wanted = collections.defaultdict(list)
        for _, file, target in sorted(calls):
            self.wanted[file].append(target)
        for file, sources in self.sources.items():
            for source in sorted(sources):
                self.wanted[file] += [n for n in self.modules[source].externs[1:] if n[0] == '_']
        for file, names in self.wanted.items():
            known = [LIBRARY_NAMES.get(n, n) for n in names if n in LIBRARY_NAMES or n not in ours and n[:2] != 'D_']
            self.wanted[file] = list(dict.fromkeys(known))

    def cuts(self, file, start, end):
        """Ends of the pieces of a file's code. The compiler begins a new one after 172 bytes, at the next instruction"""
        for source in self.sources[file]:
            m = self.modules[source]
            if len(self.sources[file]) == 1 and abs(len(m.segments[0][2]) - (end - start)) < 16:
                out = [start + e for e in pieces(m.raw)]
                if not any(e - k in self.exe.fixups or e - k in self.map.ins and self.map.ins[e - k].size > k
                           for e in out[:-1] for k in range(1, 12) if k < 4 or e - k in self.map.ins):
                    return out
        out, a, last = [], start, start
        while a < end:
            i = self.map.ins.get(a)
            if i:
                a += i.size
            elif a in self.exe.fixups:
                a += 4
            else:
                a += 1
                while a < end and a not in self.map.ins and a not in self.exe.fixups:
                    a += 1
            if a - last >= 172:
                out.append(a)
                last = a
        return out

    def stand_in(self, file, only=None):
        """An object file with this file's part of the program, or with the parts {segment: (from, to)} of it"""
        libraries = {b for s in self.sources[file] for c, b in self.modules[s].comments if c == 0x9f and only is None}
        out = [record(0x80, name(file + '.c'))]
        out += [record(0x88, b'\x80\x9f' + b) for b in (b'clib3s', b'math387s', b'emu387') if b in libraries]
        out.append(record(0x96, b''.join(map(name, ['', 'CODE', 'DATA', 'BSS', 'FLAT', 'DGROUP'] + SEGMENTS))))
        size, externs = {}, [] if only else list(self.wanted[file])
        for n, s in enumerate(SEGMENTS):
            a, b = only.get(s, (0, 0)) if only else self.parts.get(s, {}).get(file, (0, 0))
            if s == '_TEXT':            # without the zeros that the linker puts between two files
                fixed = max((q + 4 for q in self.exe.fixups if a <= q < b), default=a)
                while b > fixed and not self.code[b - 1 - self.code_base]:
                    b -= 1
            size[s] = a, b
            out.append(record(0x99, bytes([0x69 if s == '_TEXT' or s == '_BSS' and not (a - data.SEGMENTS['_BSS'][0]) % 16 else 0xa9]) + struct.pack('<I', b - a) + index(7 + n)
                              + index({'_TEXT': 2, '_BSS': 4}.get(s, 3)) + index(1)))
        out += [record(0x9a, b'\x06' + b''.join(b'\xff' + bytes([i]) for i in (2, 3, 4, 5))), record(0x9a, b'\x05')]

        def extern(n):
            if n not in externs:
                externs.append(n)
            return b'\x16\x02' + index(externs.index(n) + 1)

        def target(t, relative):
            w = None if relative and t >= LIBRARY else self.find(t)
            if w and w[2] == file:
                return b'\x14\x02' + index(SEGMENTS.index(w[3]) + 1), t - w[0]
            if w:
                named = self.publics[w[2], w[3]]
                i = max(bisect.bisect_right(named, (t, '~')) - 1, 0)
                return (extern(named[i][1]), t - named[i][0]) if named else (extern(w[2] + w[3]), t - w[0])
            known = max((a for a in self.library if a <= t), default=0)
            if t - known > (0 if relative else 0x1f):
                raise SystemExit('%s: %x is in the library, but none of our files names it' % (file, t))
            return extern(self.library[known]), t - known

        body = []
        for number, s in enumerate(SEGMENTS):
            a, b = size[s]
            if s in ('CONST2', '_BSS') or a == b:
                continue
            image, base = (self.code, self.code_base) if s == '_TEXT' else (self.data, self.data_base)
            fixups = [(q, 'to', t) for q, t in self.exe.fixups.items() if a <= q < b]
            cuts = []
            if s == '_TEXT':
                cuts = self.cuts(file, a, b)
                fixups += [(q, 'group', 0) for q, kind, _, _ in self.exe.other_fixups if a <= q < b and kind == 2]
                for q in range(a, b):
                    i = self.map.ins.get(q)
                    if i and i.size >= 5 and i.mnemonic in ('call', 'jmp') and i.operands[0].type == 2 and i.operands[0].imm >= LIBRARY:
                        fixups.append((q + i.size - 4, 'call', i.operands[0].imm))
            fixups.sort()
            k = 0
            while a < b:
                c = bisect.bisect_right(cuts, a)
                end = min([a + 1000 + 20 * (s == '_TEXT'), b] + cuts[c:c + 1])
                part = [f for f in fixups[k:k + 1100] if f[0] < end]
                if part and part[-1][0] + 4 > end and part[-1][1] != 'group':
                    end = part.pop()[0]
                k += len(part)
                piece, fix = bytearray(image[a - base:end - base]), b''
                for q, kind, t in part:
                    o = q - a
                    if kind == 'group':
                        fix += bytes([0xc8 | o >> 8, o & 255, 0x15, 1, 1])
                        piece[o:o + 2] = b'\0\0'
                        continue
                    to, add = target(t, kind == 'call')
                    piece[o:o + 4] = struct.pack('<I', add & 0xffffffff)
                    fix += bytes([(0xa4 if kind == 'call' else 0xe4) | o >> 8, o & 255]) + to
                body.append(record(0xa1, bytes([number + 1]) + struct.pack('<I', a - size[s][0]) + bytes(piece)))
                if fix:
                    body.append(record(0x9d, fix))
                a = end
        for i in range(0, len(externs), 20):
            out.append(record(0x8c, b''.join(name(e) + b'\0' for e in externs[i:i + 20])))
        for number, s in enumerate(SEGMENTS):
            if size[s][0] == size[s][1]:
                continue
            here = [x for x in self.publics[file, s] if size[s][0] <= x[0] < size[s][1]]
            if not only:
                here.insert(0, (size[s][0], file + s))
            for i in range(0, len(here), 25):
                out.append(record(0x91, b'\x02' + bytes([number + 1])
                                  + b''.join(name(n) + struct.pack('<I', a - size[s][0]) + b'\0' for a, n in here[i:i + 25])))
        return b''.join(out + body + [record(0x8a, b'\0')])

    def differ(self, file):
        """Is something of our file's code not the program's?"""
        if file in self.assembled:
            start = self.parts['_TEXT'][file][0]
            k, wrong = matchasm.differ(self.modules[file], start, start + len(self.modules[file].segment('_TEXT')[2]), self.map, self.symbols)
            return k is not None or wrong
        ends = self.map.ends()
        return [f[0] for f in match.functions(self.modules[file]) if match.compare(self.modules[file], *f, self.exe, self.symbols, ends)]

    def ours(self, file, module):
        """Our object file, and stand-ins for what it leaves to the program: a segment that it has nothing in, or its CONTENT"""
        size = {s: 0 for s in SEGMENTS}
        for s, _, content in module.segments:
            size[s] = size.get(s, 0) + len(content)
        before = {}
        for n in CONTENT.get(file, ()):
            a = self.symbols[n]
            before['_DATA'] = a, min(b for b in self.symbols.values() if b > a)
        after = {s: self.parts[s][file] for s in SEGMENTS if file in self.parts.get(s, {}) and not size[s] and s != '_TEXT'}
        after = {s: x for s, x in after.items() if x[0] < x[1]}
        left = ['%d bytes of %s' % (b - a, s) for s, (a, b) in list(before.items()) + list(after.items())]
        orders, aliases = data.declared()
        raw, said = module.raw, []
        if file in orders:
            raw = arrange(module, orders[file])
            said.append('the order of its _BSS is declared in data.txt and doesn\'t come from the source')
        if file in aliases:
            raw = second_names(module, aliases[file])
            said += ['%s is declared in data.txt as a second name in %s' % (n, v) for n, v, _ in aliases[file]]
        print('%s is ours%s' % (file, ', but for ' + ' and '.join(left) if left else '') + ''.join('; ' + x for x in said))
        return [self.stand_in(file, x) for x in [before] if x] + [raw] + [self.stand_in(file, x) for x in [after] if x]


def wlink(objects):
    """The object files (bytes), in order -> what WLINK said, and vox.exe, or None"""
    work, keep = tempfile.mkdtemp(), os.path.join(photex.ROOT, 'build', 'tv')
    os.makedirs(keep, exist_ok=True)
    try:
        for n, b in enumerate(objects):
            with open(os.path.join(work, 'O%d.OBJ' % n), 'wb') as f:
                f.write(b)
        with open(os.path.join(work, 'L.LNK'), 'w', newline='\r\n') as f:
            f.write(LINK + ''.join('file o%d\n' % n for n in range(len(objects))))
        with open(os.path.join(work, 'RUN.BAT'), 'w', newline='\r\n') as f:
            f.write('@echo off\nset WATCOM=d:\npath d:\\bin;d:\\binb\nc:\nwlink @l.lnk > out.txt\n')
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        subprocess.run(['dosbox', '-conf', os.devnull, '-noconsole', '-c', 'mount c "%s"' % work, '-c', 'mount d "%s"' % match.WATCOM,
                        '-c', 'cycles max', '-c', 'call c:\\run.bat', '-c', 'exit'],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        for n in ('VOX.EXE', 'VOX.MAP'):
            if os.path.exists(os.path.join(work, n)):
                shutil.copy(os.path.join(work, n), os.path.join(keep, n.lower()))
        out = os.path.join(work, 'OUT.TXT')
        said = open(out, encoding='latin1').read() if os.path.exists(out) else 'it did not run'
        done = os.path.join(work, 'VOX.EXE')
        return said, open(done, 'rb').read() if os.path.exists(done) else None
    finally:
        shutil.rmtree(work)


def pages(exe):
    """[(address, [fixup records])] of an LE file"""
    out = []
    for _, base, _, first, count, _ in exe.table:
        for k in range(count):
            i, end = (exe.records + x for x in struct.unpack_from('<2I', exe.data, exe.page_fixups + 4 * (first - 1 + k)))
            here = []
            while i < end:
                n = 5 + (0 if exe.data[i] & 15 == 2 else 4 if exe.data[i + 1] & 16 else 2)
                here.append(exe.data[i:i + n])
                i += n
            out.append((base + 0x1000 * k, here))
    return out


def gaps(program, image, base):
    """The bytes of CONST that nothing uses: behind a string or a double, up to a multiple of 4"""
    start, end = data.layout()['CONST'][0][0], data.layout()['_DATA'][0][0]
    out = {x for x in range(start, end) if 0 in image[x - base & ~3:x - base]}
    for q, t in program.exe.fixups.items():
        i = next((program.map.ins[k] for k in range(q - 3, q) if k in program.map.ins), None)
        if start <= t < end and i and i.mnemonic[0] == 'f' and 'qword' in i.op_str:
            out -= set(range(t, t + 8))
            out |= set(range(t + 8, t + 11 & ~3))
    return out - {q + k for q in program.exe.fixups for k in range(4)}


def whole(program, ours, names):
    """The complete file: our program, and from the user's GAME.EXE what isn't in the sources"""
    from le import LE
    exe, path = program.exe, os.path.join(photex.ROOT, 'build', 'tv', 'GAME.EXE')
    mine, out = LE(os.path.join(photex.ROOT, 'build', 'tv', 'vox.exe')), bytearray(ours)
    code = -(-mine.objects[0][2] // mine.page_size)
    base, image, _ = mine.objects[1]
    fill = [x for x in gaps(program, image, base) if image[x - base] != exe.objects[1][1][x - base]]
    for x in fill:
        out[mine.page_base + code * mine.page_size + x - base] = exe.objects[1][1][x - base]
    extender = exe.data[:len(exe.data) - len(ours)]
    others = {f: sum(b - a for s in ('_TEXT', 'CONST', '_DATA') for a, b in [program.parts[s].get(f, (0, 0))])
              for f in program.files if f not in names}
    print('\nWith what is not in the sources, from your GAME.EXE: build/tv/GAME.EXE')
    print('  %7d bytes of DOS/4GW Professional, in front of the program' % len(extender))
    print('  %7d bytes behind strings, which nothing reads' % len(fill))
    for f in names:
        for n in CONTENT.get(f, ()):
            a = program.symbols[n]
            print('  %7d bytes of %s' % (min(b for b in program.symbols.values() if b > a) - a, n))
    if others:
        print('  %7d bytes of the %d object files that are not ours: %s' % (sum(others.values()), len(others), ' '.join(others)))
    with open(path, 'wb') as f:
        f.write(extender + bytes(out))
    wrong = sum(x != y for x, y in zip(extender + bytes(out), exe.data)) + abs(len(extender) + len(out) - len(exe.data))
    print('THE SAME as your GAME.EXE, byte for byte' if not wrong else '%d bytes of the file differ from your GAME.EXE' % wrong)


def compare(ours, program):
    from le import LE
    exe = program.exe
    begin = len(exe.data) - len(ours)
    whole = exe.data[begin:] if begin >= 0 else b''
    path = os.path.join(photex.ROOT, 'build', 'tv', 'vox.exe')
    mine = LE(path)
    header = struct.unpack_from('<I', ours, 0x3c)[0]
    print('size %d, the game has %d behind the %d of DOS/4GW Professional' % (len(ours), len(whole) or len(exe.data), begin))
    print('stub and header: %s' % ('the same' if ours[:header + 0xc4] == whole[:header + 0xc4] else 'different'))
    places = [sorted((a, f) for a, f in photex.table('objects.txt').items())] + [[]]
    for s, starts in data.layout().items():
        places[1] += [(a, f) for a, f in starts]
    places[1].sort()
    for (base, a, size), (_, b, size2), where in zip(mine.objects, exe.objects, places):
        wrong = [base + i for i, (x, y) in enumerate(zip(a, b)) if x != y]
        filling = set(wrong) & gaps(program, a, base) if where is places[1] else set()
        print('object at %x: %d bytes, the game has %d; %d differ%s' % (
            base, size, size2, len(wrong), ', %d of them filling behind strings' % len(filling) if filling else ''))
        pointers = {q + k: q for q in exe.fixups for k in range(4)} if len(wrong) > len(filling) else {}
        seen = set()
        for x in sorted(set(wrong) - set(filling)):
            q = pointers.get(x, x)
            if q in seen or len(seen) > 40:
                continue
            seen.add(q)
            i = bisect.bisect_right(where, (q, '~')) - 1
            print('  %x in %s: %s' % (q, where[i][1], 'points to %x, there to %x' % (mine.fixups.get(q, 0), exe.fixups[q])
                                      if q in exe.fixups else '%02x, there %02x' % (a[q - base], b[q - base])))
    a, b = pages(mine), pages(exe)
    print('fixups: %d of %d pages have the same ones, %d in the same order' % (
        sum(sorted(x[1]) == sorted(y[1]) for x, y in zip(a, b)), len(b), sum(x == y for x, y in zip(a, b))))
    print('  other order: ' + ' '.join('%x' % x[0] for x, y in zip(a, b) if x != y))
    if ours == whole:
        print('THE SAME, byte for byte')


def check_twice(modules):
    """Stops if two files define one name: Watcom gives each variable of a file its own place, so the program has two of it"""
    made = collections.defaultdict(list)
    for file, m in sorted(modules.items()):
        for name in m.publics:
            made[name].append(file)
    twice = ['%s in %s' % (n, ' '.join(f)) for n, f in sorted(made.items()) if len(f) > 1]
    if twice:
        raise SystemExit('One name for two variables or functions:\n   ' + '\n   '.join(twice))


def main():
    folder = os.path.join(photex.ROOT, 'src', 'tv')
    sources = sorted(glob.glob(os.path.join(folder, '*.c')))
    modules = {}
    for p in sources:
        modules.setdefault(match.flags(p), []).append(p)
    groups, modules = modules, {}
    for options, paths in groups.items():
        for p, m, said in match.compile_all(paths, options):
            if m is None:
                raise SystemExit('%s: %s' % (p, said))
            modules[os.path.basename(p)[:-2]] = m
    assembled = set()
    for p, m, said in matchasm.assemble(sorted(glob.glob(os.path.join(folder, '*.asm')))):
        if m is None:
            raise SystemExit('%s: %s' % (p, said))
        modules[os.path.basename(p)[:-4]] = m
        assembled.add(os.path.basename(p)[:-4])
    check_twice(modules)
    program = Program(modules, assembled)
    objects = {f: [program.stand_in(f)] for f in program.files}
    names = [os.path.splitext(os.path.basename(p))[0] for p in sys.argv[1:] if p != '--whole']
    if names == ['ready']:
        names = [f for f in program.files if f in modules and program.sources[f] == {f} and not program.differ(f)]
    for n in names:
        if n not in program.files or program.sources[n] != {n}:
            raise SystemExit('%s: its functions are not those of one object file' % n)
        objects[n] = program.ours(n, modules[n])
    print('%d of %d object files are ours' % (len(names), len(program.files)))
    said, exe = wlink([o for f in program.files for o in objects[f]])
    bad = [line for line in said.splitlines() if 'undefined' in line or 'rror' in line or 'arning' in line]
    if bad or exe is None:
        raise SystemExit('\n'.join(bad[:30] or [said[-1000:]]))
    compare(exe, program)
    if '--whole' in sys.argv:
        whole(program, exe, names)


if __name__ == '__main__':
    main()
