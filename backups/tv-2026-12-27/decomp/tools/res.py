"""Menus, dialogs, key tables and strings in the resources of a Windows program, as text.

They tell what each command number of the program's window and dialog functions is for.
"""
import struct

KINDS = {1: 'cursor', 2: 'bitmap', 3: 'icon', 4: 'menu', 5: 'dialog', 6: 'strings', 9: 'keys', 10: 'data', 12: 'cursors',
         14: 'icons', 16: 'version'}
CONTROLS = {0x80: 'button', 0x81: 'edit', 0x82: 'text', 0x83: 'list', 0x84: 'scroll', 0x85: 'combo'}


class Reader:
    def __init__(self, data, at=0):
        self.d, self.at = data, at

    def get(self, form):
        v = struct.unpack_from('<' + form, self.d, self.at)
        self.at += struct.calcsize('<' + form)
        return v if len(v) > 1 else v[0]

    def text(self):
        s = []
        while True:
            c = self.get('H')
            if not c:
                return ''.join(map(chr, s))
            s.append(c)

    def name(self):
        """A string, or a number after FFFF."""
        if self.d[self.at:self.at + 2] == b'\xff\xff':
            return self.get('2H')[1]
        return self.text()

    def align(self):
        self.at = (self.at + 3) & ~3


def resources(exe):
    """(kind, name, data) of each; names are numbers or strings."""
    base, d, _ = exe.sections['.rsrc']

    def walk(at, path):
        named, numbered = struct.unpack_from('<2H', d, at + 12)
        for i in range(named + numbered):
            n, to = struct.unpack_from('<2I', d, at + 16 + 8 * i)
            if n >> 31:
                n &= 0x7fffffff
                n = d[n + 2:n + 2 + 2 * struct.unpack_from('<H', d, n)[0]].decode('utf-16le')
            if to >> 31:
                yield from walk(to & 0x7fffffff, path + [n])
            else:
                rva, size = struct.unpack_from('<2I', d, to)
                yield path[0], (path + [n])[1], exe.read(exe.image + rva, size)
    yield from walk(0, [])


def as_file(exe):
    """The resources as RC writes them into a .res file, for the linker; in the order of their data"""
    base, d, _ = exe.sections['.rsrc']
    out = {0: struct.pack('<2I4HI2H2I', 0, 32, 0xffff, 0, 0xffff, 0, 0, 0, 0, 0, 0)}

    def word(n):
        return struct.pack('<2H', 0xffff, n) if isinstance(n, int) else (n + '\0').encode('utf-16le')

    def walk(at, path):
        characteristics, _, major, minor, named, numbered = struct.unpack_from('<2I4H', d, at)
        for i in range(named + numbered):
            n, to = struct.unpack_from('<2I', d, at + 16 + 8 * i)
            if n >> 31:
                n &= 0x7fffffff
                n = d[n + 2:n + 2 + 2 * struct.unpack_from('<H', d, n)[0]].decode('utf-16le')
            if to >> 31:
                walk(to & 0x7fffffff, path + [n])
                continue
            rva, size = struct.unpack_from('<2I', d, to)
            names = word(path[0]) + word(path[1])
            names += bytes(-len(names) % 4)
            head = struct.pack('<2I', size, 24 + len(names)) + names
            head += struct.pack('<I2H2I', 0, 0x1030, n, minor << 16 | major, characteristics)
            out[rva] = head + bytes(exe.read(exe.image + rva, size)) + bytes(-size % 4)
    walk(0, [])
    return b''.join(out[k] for k in sorted(out))


def menu(r, out, depth=1):
    while True:
        flags = r.get('H')
        number = None if flags & 0x10 else r.get('H')
        s = r.text().replace('\t', '  ')
        out.append('%s%s%s' % ('  ' * depth, '%5d ' % number if number is not None else '', s or '-'))
        if flags & 0x10:
            menu(r, out, depth + 1)
        if flags & 0x80:
            return


def dialog(r, out):
    style, _, count, x, y, w, h = r.get('2IH4h')
    r.name(), r.name()
    out[-1] += ' %r %dx%d' % (r.text(), w, h)
    if style & 0x40:
        r.get('H'), r.text()
    for _ in range(count):
        r.align()
        style, _, x, y, w, h, number = r.get('2I4hH')
        kind, text = r.name(), r.name()
        extra = r.get('H')
        r.at += extra
        kind = CONTROLS.get(kind, kind)
        if kind == 'button':
            kind = {0: 'button', 1: 'button', 2: 'check', 3: 'check', 4: 'radio', 7: 'group', 9: 'radio'}.get(style & 15, kind)
        out.append('  %5d %-6s %r' % (number, kind, text))


def describe(exe):
    out = []
    for kind, name, data in resources(exe):
        out.append('%s %s' % (KINDS.get(kind, kind), name))
        r = Reader(data)
        if kind == 4:
            r.get('2H')
            menu(r, out)
        elif kind == 5:
            dialog(r, out)
        elif kind == 6:
            for i in range(16):
                n = r.get('H')
                if n:
                    out.append('  %5d %r' % ((name - 1) * 16 + i, data[r.at:r.at + 2 * n].decode('utf-16le')))
                    r.at += 2 * n
        elif kind == 9:
            for i in range(len(data) // 8):
                flags, key, number, _ = r.get('4H')
                how = ''.join(t for b, t in ((8, 'Ctrl+'), (4, 'Shift+'), (16, 'Alt+')) if flags & b)
                out.append('  %5d %s%s' % (number, how, 'key %02x' % key if flags & 1 else repr(chr(key))))
        else:
            out[-1] += ' (%d bytes)' % len(data)
    return out
