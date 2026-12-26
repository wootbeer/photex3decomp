"""A linker that sorts as on Windows, for the use with Wine.

LINK.EXE 2.5 (and 3.10 with MSVCRT40.DLL) puts the imports in order with qsort() of MSVCRT20.DLL, by the name of the DLL alone. In which order equal elements come out
depends on the way the function works, and Wine's works another way than Microsoft's. So here a copy of LINK.EXE takes this one function
from a DLL made of qsort.c, and everything else from MSVCRT20.DLL as before.
"""
import os
import shutil
import struct

import pe

NAME = b'QSORTC20.dll'    # as long as MSVCRT20.dll and MSVCRT40.dll


def prepare(work, vc, tool, runtime=b'MSVCRT20', others=('DBI.DLL', 'LINK.ERR')):
    """Puts LINK.EXE and the DLL into the directory work. tool(work, name, arguments...) runs a program of Visual C++"""
    here = os.path.dirname(os.path.abspath(__file__))
    link = pe.PE(shutil.copy(os.path.join(vc, 'BIN', 'LINK.EXE'), work + '/LINK.EXE'))
    for name in others:
        shutil.copy(os.path.join(vc, 'BIN', name), work)
    shutil.copy(os.path.join(here, 'qsort.c'), work + '/QSORTC20.C')
    said = tool(work, 'CL', '/nologo', '/c', '/O2', 'QSORTC20.C')
    said += tool(work, 'LINK', '/nologo', '/dll', '/noentry', '/nodefaultlib', '/export:qsort', '/out:QSORTC20.DLL', 'QSORTC20.obj')
    path = work + '/QSORTC20.DLL'
    if not os.path.exists(path):
        raise SystemExit(said)
    data = open(path, 'rb').read()
    # all names that LINK.EXE takes from any DLL: more do no harm
    open(path, 'wb').write(forward(data, sorted(link.imports.values()), runtime))
    assert link.data.count(runtime + b'.dll') == 1
    open(work + '/LINK.EXE', 'wb').write(link.data.replace(runtime + b'.dll', NAME))


def forward(data, names, runtime):
    """The DLL with the function qsort, with the other names passed on to the runtime. The new table takes the place of .reloc"""
    d = bytearray(data)
    head, = struct.unpack_from('<I', d, 60)
    count, = struct.unpack_from('<H', d, head + 6)
    table = head + 248
    sections = [struct.unpack_from('<8s4I', d, table + 40 * i) for i in range(count)]
    assert sections[-1][0].startswith(b'.reloc')

    def u32(rva):
        return next(struct.unpack_from('<I', d, where + rva - at)[0] for _, n, at, raw, where in sections if at <= rva < at + max(n, raw))
    code, start = u32(u32(struct.unpack_from('<I', d, head + 120)[0] + 28)), sections[-1][2]
    n = len(names)
    text, at = b'', start + 40 + 10 * n
    called, places = [], []
    for name in names:
        name = name.encode()
        places.append(at + len(text))
        text += name + b'\0'
        called.append(code if name == b'qsort' else at + len(text))
        text += b'' if name == b'qsort' else runtime + b'.' + name + b'\0'
    new = struct.pack('<2I2H7I', 0, 0, 0, 0, at + len(text), 1, n, n, start + 40, start + 40 + 4 * n, start + 40 + 8 * n)
    new += struct.pack('<%dI%dI%dH' % (n, n, n), *called, *places, *range(n)) + text + NAME + b'\0'
    size = len(new)
    d += bytes(-len(d) % 512)
    struct.pack_into('<8s6I2HI', d, table + 40 * (count - 1), b'.names', size, start, (size + 511) // 512 * 512, len(d), 0, 0, 0, 0, 0x40000040)
    struct.pack_into('<2I', d, head + 120, start, size)
    struct.pack_into('<2I', d, head + 160, 0, 0)
    struct.pack_into('<I', d, head + 80, (start + size + 4095) // 4096 * 4096)
    return bytes(d) + new + bytes(-size % 512)
