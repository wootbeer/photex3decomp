"""Reader for PE executables (Win32) that still have their relocations. The same interface as le.LE."""
import struct


class PE:
    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        e = struct.unpack_from('<I', d, 0x3c)[0]
        if d[e:e + 4] != b'PE\0\0':
            raise ValueError('no PE header')
        count, self.time = struct.unpack_from('<HI', d, e + 6)
        opt = e + 24
        self.linker = '%d.%02d' % (d[opt + 2], d[opt + 3])
        entry, self.image = struct.unpack_from('<I', d, opt + 16)[0], struct.unpack_from('<I', d, opt + 28)[0]
        self.entry = self.image + entry
        dirs = [struct.unpack_from('<2I', d, opt + 96 + 8 * i) for i in range(16)]
        at = opt + struct.unpack_from('<H', d, e + 20)[0]
        self.sections, self.objects, self.fixups, self.imports = {}, [], {}, {}
        for i in range(count):
            name, size, va, raw, where = struct.unpack_from('<8s4I', d, at + 40 * i)
            raw = min(raw, size) if size else raw
            size = max(size, raw)
            m = bytearray(d[where:where + raw]) if where else bytearray()
            n = len(m)
            o = (self.image + va, m + bytearray(size - n), n)
            self.sections[name.rstrip(b'\0').decode()] = o
            self.objects.append(o)
        self.name = path.replace('\\', '/').rsplit('/', 1)[-1]
        self._relocs(*dirs[5])
        self._imports(dirs[1][0])

    def read(self, a, n):
        base, m, _ = self.object_at(a)
        return bytes(m[a - base:a - base + n])

    def u32(self, a):
        return struct.unpack('<I', self.read(a, 4))[0]

    def _relocs(self, rva, size):
        if not size:
            raise ValueError('no relocations')
        p, end = self.image + rva, self.image + rva + size
        while p < end:
            page, n = self.u32(p), self.u32(p + 4)
            if n < 8:
                break
            for r in struct.unpack('<%dH' % ((n - 8) // 2), self.read(p + 8, n - 8)):
                if r >> 12 == 3:
                    a = self.image + page + (r & 0xfff)
                    self.fixups[a] = self.u32(a)
            p += n

    def _imports(self, rva):
        text = lambda a: self.read(a, 100).split(b'\0')[0].decode('latin1')
        p = self.image + rva
        while self.u32(p + 12):
            names, dll, slots = self.u32(p), text(self.image + self.u32(p + 12)), self.image + self.u32(p + 16)
            k = self.image + names if names else slots
            while self.u32(k):
                v = self.u32(k)
                self.imports[slots] = '%s#%d' % (dll.split('.')[0], v & 0xffff) if v >> 31 else text(self.image + v + 2)
                k, slots = k + 4, slots + 4
            p += 20

    def object_at(self, a):
        for o in self.objects:
            if o[0] <= a < o[0] + len(o[1]):
                return o
        raise ValueError(hex(a))

    @property
    def code(self):
        return self.objects[0]
