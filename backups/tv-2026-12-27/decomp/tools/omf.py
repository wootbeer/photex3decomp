"""Reads Intel object files (.obj) and libraries (.lib) as Watcom writes them."""
import struct


def _index(b, i):
    return ((b[i] & 0x7f) << 8 | b[i + 1], i + 2) if b[i] & 0x80 else (b[i], i + 1)


class Module:
    """name; segments [(name, class, bytearray)]; publics {name: (segment, offset)}; externs [name]
    fixups [(segment, offset, size, relative, target name or (segment, offset))]"""

    def __init__(self):
        self.name, self.segments, self.publics, self.externs, self.fixups = '', [], {}, [None], []
        self.names, self.groups, self.comments, self.threads = [None], [None], [], {}
        self.comdats = {}

    def segment(self, name):
        return next((s for s in self.segments if s[0] == name), None)


def _lidata(b, i, wide):
    """One iterated block -> bytes, next"""
    n = struct.unpack_from('<I' if wide else '<H', b, i)[0]
    i += 4 if wide else 2
    count, = struct.unpack_from('<H', b, i)
    i += 2
    if count == 0:
        k = b[i]
        return bytes(b[i + 1:i + 1 + k]) * n, i + 1 + k
    out = b''
    for _ in range(count):
        x, i = _lidata(b, i, wide)
        out += x
    return out * n, i


def modules(data):
    """Every module of a library, or the one of an object file."""
    i, page, m = 0, 0, None
    if data[0] == 0xf0:
        page = struct.unpack_from('<H', data, 1)[0] + 3
        i = page
    last = None
    while i + 3 <= len(data):
        kind, size = data[i], struct.unpack_from('<H', data, i + 1)[0]
        b = data[i + 3:i + 2 + size]
        i += 3 + size
        wide = kind & 1
        k = kind & 0xfe
        if kind == 0xf1:
            return
        if k == 0x80:
            m = Module()
            m.name = b[1:1 + b[0]].decode('latin1')
        elif k == 0x8a:
            yield m
            m = None
            if page:
                i = (i + page - 1) // page * page
        elif m is None:
            return
        elif k == 0x88:
            m.comments.append((b[1], bytes(b[2:])))
        elif k == 0x96:
            j = 0
            while j < len(b):
                m.names.append(b[j + 1:j + 1 + b[j]].decode('latin1'))
                j += 1 + b[j]
        elif k == 0x98:
            j = 1 if b[0] >> 5 else 4
            n = struct.unpack_from('<I' if wide else '<H', b, j)[0]
            j += 4 if wide else 2
            name, j = _index(b, j)
            cls, j = _index(b, j)
            m.segments.append((m.names[name], m.names[cls], bytearray(n)))
        elif k == 0x9a:
            m.groups.append(m.names[_index(b, 0)[0]])
        elif k == 0x90:
            g, j = _index(b, 0)
            s, j = _index(b, j)
            if s == 0:
                j += 2
            while j < len(b) and b[j]:
                name = b[j + 1:j + 1 + b[j]].decode('latin1')
                j += 1 + b[j]
                at = struct.unpack_from('<I' if wide else '<H', b, j)[0]
                j += 4 if wide else 2
                _, j = _index(b, j)
                m.publics[name] = (s - 1, at)
        elif k in (0x8c, 0xb4):
            j = 0
            while j < len(b):
                m.externs.append(b[j + 1:j + 1 + b[j]].decode('latin1'))
                _, j = _index(b, j + 1 + b[j])
        elif k == 0xb0:
            j = 0
            while j < len(b):
                m.externs.append(b[j + 1:j + 1 + b[j]].decode('latin1'))
                _, j = _index(b, j + 1 + b[j])
                t = b[j]
                j += 1
                for _ in range(2 if t == 0x61 else 1):
                    j += {0x81: 3, 0x84: 4, 0x88: 5}.get(b[j], 1)
        elif k in (0xa0, 0xa2):
            s, j = _index(b, 0)
            at = struct.unpack_from('<I' if wide else '<H', b, j)[0]
            j += 4 if wide else 2
            if k == 0xa0:
                x = b[j:]
            else:
                x = b''
                while j < len(b):
                    y, j = _lidata(b, j, wide)
                    x += y
            m.segments[s - 1][2][at:at + len(x)] = x
            last = (s - 1, at)
        elif k == 0xc2:  # a COMDAT: kept as a segment of its own, or added to the one it continues
            j = 3
            at = struct.unpack_from('<I' if wide else '<H', b, j)[0]
            j += 4 if wide else 2
            _, j = _index(b, j)
            s = None
            if not b[1] & 15:
                _, j = _index(b, j)
                s, j = _index(b, j)
            name, j = _index(b, j)
            name = m.names[name]
            if not b[0] & 1:
                m.comdats[name] = len(m.segments)
                m.segments.append((name, m.segments[s - 1][1] if s else 'CODE', bytearray()))
                m.publics[name] = (m.comdats[name], 0)
            data_ = m.segments[m.comdats[name]][2]
            data_.extend(bytes(at + len(b) - j - len(data_)))
            data_[at:at + len(b) - j] = b[j:]
            last = (m.comdats[name], at)
        elif k == 0x9c:
            j = 0
            while j < len(b):
                if not b[j] & 0x80:  # a thread
                    c = b[j]
                    j += 1
                    way = c >> 2 & 7
                    v = None
                    if way < 4 or not c & 0x40:
                        v, j = _index(b, j)
                    m.threads[bool(c & 0x40), c & 3] = (way, v)
                    continue
                loc = b[j] << 8 | b[j + 1]
                j += 2
                f = b[j]
                j += 1
                if f & 0x80:
                    frame = m.threads.get((True, f >> 4 & 3))
                elif (f >> 4 & 7) < 3:
                    _, j = _index(b, j)
                if f & 8:
                    way, v = m.threads[False, f & 3]
                    way &= 3
                else:
                    way = f & 3
                    v, j = _index(b, j)
                add = 0
                if not f & 4:
                    add = struct.unpack_from('<I' if wide else '<H', b, j)[0]
                    j += 4 if wide else 2
                target = m.externs[v] if way == 2 else (v - 1, add) if way == 0 else m.groups[v]
                size = {0: 1, 1: 2, 2: 2, 3: 4, 4: 1, 5: 2, 9: 4, 11: 6, 13: 4}[loc >> 10 & 15]
                m.fixups.append((last[0], last[1] + (loc & 0x3ff), size, not loc & 0x4000, target))


def read(path):
    data = open(path, 'rb').read()
    out = list(modules(data))
    for m in out:
        m.raw = data
    return out
