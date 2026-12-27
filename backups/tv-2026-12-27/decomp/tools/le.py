"""Reader for LE executables (32-bit DOS/4GW, linked by WLINK)."""
import struct


class LE:
    """Loads the image, applies the relocations and keeps their list.

    objects: [(base, bytearray, bytes that come from the file)]
    fixups:  {address: target} for the 32-bit offsets
    """

    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        self.header = o = self._find(d)
        u32 = lambda a: struct.unpack_from('<I', d, a)[0]
        h = lambda x: u32(o + x)
        self.pages, self.page_size, self.last_page = h(0x14), h(0x28), h(0x2c)
        self.table = [struct.unpack_from('<6I', d, o + h(0x40) + 24 * i) for i in range(h(0x44))]
        self.entry = self.table[h(0x18) - 1][1] + h(0x1c)
        self.stack = self.table[h(0x20) - 1][1] + h(0x24)
        n = o + h(0x58)
        self.name = d[n + 1:n + 1 + d[n]].decode('latin1')
        # The offset of the pages counts from the MZ header that points to this LE header.
        self.page_base = self.mz + h(0x80)
        self.page_fixups, self.records = o + h(0x68), o + h(0x6c)
        self.objects, self.fixups, self.other_fixups = [], {}, []
        self._load()

    def _find(self, d):
        """The LE header that an MZ header points to: the DOS extender comes first in the file."""
        at = d.find(b'LE\0\0')
        while at >= 0:
            mz = d.rfind(b'MZ', 0, at)
            while mz >= 0:
                if mz + 0x40 <= at and mz + struct.unpack_from('<I', d, mz + 0x3c)[0] == at:
                    self.mz = mz
                    return at
                mz = d.rfind(b'MZ', 0, mz)
            at = d.find(b'LE\0\0', at + 1)
        raise ValueError('no LE header')

    def _load(self):
        d = self.data
        for size, base, _, first, count, _ in self.table:
            m = bytearray()
            for p in range(first - 1, first - 1 + count):
                n = self.last_page if p == self.pages - 1 else self.page_size
                at = self.page_base + p * self.page_size
                m += d[at:at + n]
            m = m[:size]
            self.objects.append((base, m + bytearray(size - len(m)), len(m)))
        for size, base, _, first, count, _ in self.table:
            for k in range(count):
                a, b = struct.unpack_from('<2I', d, self.page_fixups + 4 * (first - 1 + k))
                self._page(self.records + a, self.records + b, base + k * self.page_size)
        for a, target in self.fixups.items():
            base, m, _ = self.object_at(a)
            i = a - base
            # One that crosses a page is listed for both pages; it is complete here in either case.
            if i >= 0 and i + 4 <= len(m):
                struct.pack_into('<I', m, i, target)

    def _page(self, q, end, base):
        d = self.data
        while q < end:
            src, flags = d[q], d[q + 1]
            q += 2
            if flags & 3:
                raise ValueError('import fixups are not supported')
            if src & 0x20:
                n, where = d[q], None
                q += 1
            else:
                where = [struct.unpack_from('<h', d, q)[0]]
                q += 2
            obj = struct.unpack_from('<H', d, q)[0] if flags & 0x40 else d[q]
            q += 2 if flags & 0x40 else 1
            target = 0
            if src & 15 != 2:
                wide = flags & 0x10
                target = struct.unpack_from('<I' if wide else '<H', d, q)[0]
                q += 4 if wide else 2
            if src & 0x20:
                where = struct.unpack_from('<%dh' % n, d, q)
                q += 2 * n
            for w in where:
                if src & 15 == 7:
                    self.fixups[base + w] = self.table[obj - 1][1] + target
                else:
                    self.other_fixups.append((base + w, src & 15, obj, target))

    def object_at(self, a):
        for o in reversed(self.objects):
            if a >= o[0] - 4 and a < o[0] + len(o[1]):
                return o
        raise ValueError(hex(a))

    @property
    def code(self):
        return self.objects[0]
