"""The variables of Terminal Velocity, object file by object file, as decomp/tv/data.txt divides them.

    python decomp/tools/data.py FILE...    each variable: address, size, type, value, who uses it; FILE as in data.txt
    python decomp/tools/data.py check      only where the program contradicts a declaration in src/tv, and what has no name
    python decomp/tools/data.py compare FILE.c...   compiles the files and compares the variables they define with the program's

The compiler itself (WATCOM_DIR, DOSBox: see match.py) says how big each variable is by its declarations.
"""
import bisect
import collections
import glob
import os
import re
import sys
import tempfile

import match
import photex

SEGMENTS = {'_DATA': (0x64cd0, 0x691e4), '_BSS': (0x691e4, None)}


def layout():
    """{segment: [(start, file)]}, in the order of the link"""
    out = {'CONST': [], '_DATA': [], '_BSS': []}
    for line in open(photex.here('data.txt'), encoding='utf-8'):
        p = line.split('#')[0].split()
        if p[:1] in (['order'], ['alias']):
            continue
        for segment, a in zip(out, p[1:]):
            if a != '-':
                out[segment].append((int(a, 16), p[0]))
    return out


def declared():
    """What data.txt says besides: {file: [name or number of unused bytes]} for _BSS; {file: [(name, variable, offset)]}"""
    orders, aliases = collections.defaultdict(list), collections.defaultdict(list)
    for line in open(photex.here('data.txt'), encoding='utf-8'):
        p = line.split('#')[0].split()
        if p[:1] == ['order']:
            orders[p[1]] += [int(x) if x[0] == '+' else x for x in p[2:]]
        elif p[:1] == ['alias']:
            aliases[p[1]].append((p[2], p[3], int(p[4], 16)))
    return orders, aliases


def order(name):
    """What 10.0a sorts the variables of _BSS by, within 25 of them: a hash of the name"""
    h = 0
    for n, c in enumerate(name.encode()):
        h = (h << 4) + c
        h = h & 0xfff if n < 2 else (h ^ h >> 12) & 0xfff
    return h % 241


def statements(text):
    """What stands outside of functions, without its values"""
    at, depth, start, value, out = 0, 0, 0, None, ''
    while at < len(text):
        c = text[at]
        if value is None and c == '=' and not depth:
            value = at
        elif c in '{([':
            if c == '{' and not depth and value is None and out.rstrip().endswith(')'):     # a function
                level = 0
                while True:
                    level += (text[at] == '{') - (text[at] == '}')
                    at += 1
                    if not level:
                        break
                out = ''
                continue
            depth += 1
        elif c in '])}':
            depth -= 1
        elif c in ',;' and not depth:
            value = None
        if value is None:
            if c == ';' and not depth:
                yield ' '.join(out.split())
                out = ''
            else:
                out += c
        at += 1


def declarations(text):
    """[(name, type as written, open array?)] of the variables that a file declares or defines outside of functions"""
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'^\s*#(?:[^\n]*\\\n)*[^\n]*', '', text, flags=re.M)
    text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
    text = re.sub(r"'(?:\\.|[^'\\])+'", '0', text)
    out = []
    for d in statements(text):
        d = re.sub(r'^(?:extern|static)\s+', '', d)
        if not d or d.startswith('typedef'):
            continue
        body = re.match(r'(?:struct|union)\s*\w*\s*\{(?:[^{}]|\{[^{}]*\})*\}', d)
        base = body[0] if body else re.match(r'(?:const\s+)?(?:(?:(?:unsigned|signed|short|long)\b\s*)+(?:(?:int|char)\b)?|(?:(?:struct|union)\s+)?\w+)', d)[0]
        rest, depth, parts = d[len(base):], 0, ['']
        for c in rest:
            depth += (c in '([') - (c in ')]')
            if c == ',' and not depth:
                parts.append('')
            else:
                parts[-1] += c
        for p in parts:
            n = re.search(r'\w+', p)
            if n and not re.match(r'[\s*\w]*\w\s*\(', p):
                out.append((n[0], (base if len(base) < 60 else 'struct') + ' ' + p.strip(), bool(re.match(r'[\s*(]*\w+\s*\[\s*\]', p))))
    return out


def sizes():
    """{name: {source file: (size of it, or of one element if the array is open, type, open?)}}"""
    folder = os.path.join(photex.ROOT, 'src', 'tv')
    headers = {os.path.basename(h): open(h, encoding='latin1').read() for h in glob.glob(os.path.join(folder, '*.h'))}
    jobs, out = [], collections.defaultdict(dict)
    with tempfile.TemporaryDirectory() as work:
        for p in sorted(glob.glob(os.path.join(folder, '*.c'))):
            text = open(p, encoding='latin1').read()
            seen, todo = text, [text]
            while todo:
                for h in re.findall(r'#include "(\w+\.h)"', todo.pop()):
                    if h in headers and headers[h] not in seen:
                        seen += '\n' + headers[h]
                        todo.append(headers[h])
            found = list({d[0]: d for d in declarations(seen)}.values())
            q = os.path.join(work, os.path.basename(p))
            with open(q, 'w', encoding='latin1') as f:
                f.write(text)
                f.write('\nint data_sizes[] = {%s 0};\n' % '\n'.join('sizeof(%s),' % (n + '[0]' * o) for n, _, o in found))
            jobs.append((q, found))
        for (q, found), (_, modules, said) in zip(jobs, match.compile_all([q for q, _ in jobs], '/4s /od /zq')):
            if not modules:
                print('%s: %s' % (os.path.basename(q), said.strip()[:300]))
                continue
            data = (modules[0] if isinstance(modules, list) else modules).segment('_DATA')[2]
            values = data[-4 * len(found) - 4:]
            for n, (name, kind, is_open) in enumerate(found):
                out[name][os.path.basename(q)] = int.from_bytes(values[4 * n:4 * n + 4], 'little'), kind, is_open
    for p in glob.glob(os.path.join(folder, '*.asm')):
        name = None
        for line in open(p, encoding='latin1'):
            m = re.match(r'(\w*)\s+(d[bwd])\s+(?:(\d+) dup)?', line)
            if m and (m[1] or name):
                name = m[1] or name
                size = {'db': 1, 'dw': 2, 'dd': 4}[m[2]] * int(m[3] or 1) + out[name].get(os.path.basename(p), (0,))[0]
                out[name][os.path.basename(p)] = size, m[2], False
            elif line.startswith('_DATA   ends'):
                break
    return out


class Data:
    def __init__(self):
        self.exe, self.map, self.symbols = match.load()
        self.base, self.bytes, self.filled = self.exe.objects[1]
        self.layout = layout()
        self.names = collections.defaultdict(list)
        for n, a in self.symbols.items():
            self.names[a].append(n)
        files = sorted(photex.table('objects.txt').items())
        starts = [a for a, _ in files]
        self.used = collections.defaultdict(collections.Counter)
        for a, t in self.exe.fixups.items():
            if t >= self.base:
                self.used[t][files[bisect.bisect_right(starts, a) - 1][1] if a < self.map.end else 'data'] += 1
        self.sizes = sizes()

    def part(self, segment, file):
        places = self.layout[segment]
        for n, (a, f) in enumerate(places):
            if f == file:
                return a, places[n + 1][0]

    def variables(self, segment, file):
        """[(address, name or None, bytes to the next one, bytes by its declaration or None, type, [what is wrong])]"""
        start, end = self.part(segment, file)
        named = sorted(a for a in self.names if start <= a < end)
        places = sorted({start} | set(named) | {a for a in self.used if start <= a < end})
        out, inside = [], start
        for n, a in enumerate(places):
            wrong, size, kind = [], None, ''
            name = self.names[a][0] if a in self.names else None
            if name is None and a < inside:
                continue        # a part of the variable before
            following = next((b for b in places[n + 1:] if b in self.names), end)
            if name is not None:
                if a < inside:
                    wrong.append('begins inside %s' % out[-1][1])
                kinds = self.sizes.get(name, {})
                whole = {f: s for f, (s, _, o) in kinds.items() if not o}
                if kinds:
                    kind = next((k for _, k, o in kinds.values() if not o), next(iter(kinds.values()))[1])
                if len(set(whole.values())) > 1:
                    wrong.append('its size is ' + ', '.join('%d in %s' % (s, f) for f, s in sorted(whole.items())))
                if whole:
                    size = max(whole.values())
                    if a + size > following:
                        wrong.append('declared as %d bytes, but there are %d to %s' % (
                            size, following - a, self.names[following][0] if following in self.names else 'the end'))
                elif kinds:     # as many elements as there is room for
                    one = max(s for s, _, _ in kinds.values())
                    room = following - a
                    size = room // one * one if one else None
                    if one and room - size > 3:
                        wrong.append('%d bytes are not a number of elements of %d' % (room, one))
                inside = following if kinds and not whole else a + (size or 1)
            elif end - a <= 16 and file not in self.used[a]:
                continue        # the next file's array, by an index that begins above 0
            out.append([a, name, 0, size, kind, wrong])
        for v, w in zip(out, out[1:] + [[end]]):
            v[2] = w[0] - v[0]
        return out

    def value(self, a, size):
        if a >= self.base + self.filled:
            return ''
        b = bytes(self.bytes[a - self.base:a - self.base + size])
        if not any(b):
            return '0'
        words = [int.from_bytes(b[i:i + 4], 'little', signed=True) for i in range(0, len(b) - 3, 4)]
        return ' '.join('%x' % w if self.base < w < self.base + len(self.bytes) else '%d' % w for w in words[:8]) if words else b.hex()

    def runs(self, variables):
        """The names of _BSS, cut where the hash goes down: each run was another 25 of the compiler's names"""
        out = []
        for v in variables:
            if v[1]:
                h = order(v[1])
                if not out or h < out[-1][-1][1]:
                    out.append([])
                out[-1].append((v[1], h))
        return out


def compare(paths):
    """Are the variables that each source file defines the program's, in place and value? And its strings?"""
    exe, _, symbols = match.load()
    base, image, filled = exe.objects[1]
    for path, modules, said in match.compile_all(paths):
        if said.strip():
            print(said.strip())
        if modules is None:
            continue
        module = modules
        print(os.path.basename(path))
        for number, (segment, _, ours) in enumerate(module.segments):
            mine = sorted((at, n) for n, (s, at) in module.publics.items() if s == number)
            if segment == 'CONST':      # placed by the functions and pointers that use it
                places = collections.Counter()
                for f, s, start, end in match.functions(module):
                    for s2, at, _, _, target in module.fixups:
                        if s2 == s and start <= at < end and f in symbols and isinstance(target, tuple) and target[0] == number:
                            there = symbols[f] + at - start - exe.code[0]
                            places[int.from_bytes(exe.code[1][there:there + 4], 'little') - target[1]
                                   - int.from_bytes(module.segments[s][2][at:at + 4], 'little')] += 1
                if not places:
                    continue
                begin = places.most_common(1)[0][0]
            elif segment in ('_DATA', '_BSS') and mine:
                begin = symbols.get(mine[0][1], 0) - mine[0][0]
            else:
                continue
            wrong = ['%s is at %x, there at %x' % (n, begin + at, symbols.get(n, 0)) for at, n in mine if symbols.get(n) != begin + at]
            if segment == '_BSS' and os.path.basename(path)[:-2] in declared()[0]:
                print('  _BSS   %d variables; their order is declared in data.txt and doesn\'t come from the source' % len(mine))
                continue
            print('  %-6s %x-%x, %d variables%s' % (segment, begin, begin + len(ours), len(mine), ''.join('\n    ' + w for w in wrong)))
            if segment == '_BSS':
                continue
            pointers = {at + k for s, at, size, _, _ in module.fixups if s == number for k in range(size)}
            for s, at, size, _, target in module.fixups:
                if s == number and isinstance(target, str) and target in symbols:
                    there = int.from_bytes(image[begin + at - base:begin + at - base + 4], 'little')
                    if there != symbols[target] + int.from_bytes(ours[at:at + 4], 'little'):
                        print('    %x points to %s, there to %x' % (begin + at, target, there))
            other = [k for k in range(len(ours)) if k not in pointers and ours[k] != image[begin - base + k]]
            if segment == 'CONST':      # behind the 0 of a string, up to a multiple of 4, lies what was in the compiler's memory
                filling = [k for k in other if 0 in ours[k & ~3:k]]
                other = [k for k in other if k not in filling]
                if filling:
                    print('    %d bytes of filling behind strings differ' % len(filling))
            if other:
                print('    %d bytes differ, the first at %x' % (len(other), begin + other[0]))


def main():
    if sys.argv[1:2] == ['compare']:
        return compare(sys.argv[2:])
    data = Data()
    files = list(dict.fromkeys(f for s in data.layout for _, f in data.layout[s] if f != 'library'))
    check = sys.argv[1:] == ['check']
    wanted = files if check or not sys.argv[1:] else sys.argv[1:]
    total = collections.Counter()
    for f in wanted:
        for segment in ('_DATA', '_BSS'):
            if not data.part(segment, f):
                continue
            start, end = data.part(segment, f)
            variables = data.variables(segment, f)
            if not check:
                print('\n%s %s %x-%x, %d bytes, %d variables' % (f, segment, start, end, end - start, len(variables)))
            for a, name, room, size, kind, wrong in variables:
                wrong = list(wrong)
                if name is None:
                    wrong.append('no name')
                    total['no name'] += 1
                elif size is None:
                    wrong.append('not declared')
                elif a + room == end and segment == '_BSS' and room - size < 16 and end % 16 == data.layout['_BSS'][0][0] % 16:
                    pass        # up to the next file, which begins at a multiple of 16
                elif room - size > 3:
                    rest = data.bytes[a + size - data.base:a + room - data.base] if segment == '_DATA' else b''
                    wrong.append('%d bytes left over%s' % (room - size, ', not all zero' if any(rest) else ''))
                total['variables'] += 1
                total['wrong'] += bool(wrong)
                if wrong or not check:
                    print('%-10s %x %6d  %-28s %s  %s%s' % (f if check else '', a, room, name or '?', kind,
                          '' if check else data.value(a, room) + '  ', '; '.join(wrong) and '<- ' + '; '.join(wrong)),
                          '' if name and not check else ' used by ' + ' '.join('%s:%d' % x for x in data.used[a].most_common(4)))
            if segment == '_BSS':
                runs = data.runs(variables)
                total['runs'] += len(runs)
                if not check:
                    print('  runs of names in the order of the hash: ' + ' | '.join(' '.join('%s:%d' % x for x in r) for r in runs))
    print('\n' + ', '.join('%s %d' % x for x in total.items()))


if __name__ == '__main__':
    main()
