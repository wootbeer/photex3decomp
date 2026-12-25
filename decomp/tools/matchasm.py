"""Assembles src/tv/*.asm with Watcom's WASM and compares every byte with the program's.

    python decomp/tools/matchasm.py [src/tv/FILE.asm ...]

The first line of a file says which part of the program it is: ; 42fa0-4986d
The original was not assembled with WASM, by two choices that are made up for here: an instruction with two registers can be
written in two ways, 'xor al, al' as 30 c0 (WASM) or 32 c0 (the original, always); and the original has a 66h before
'mov ds, ax', which WASM leaves out. It was not Borland's Turbo Assembler either: see docs/TV.md. Microsoft's MASM 6 fits.
"""
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402
import omf  # noqa: E402
import photex  # noqa: E402
from codemap import MD  # noqa: E402


def assemble(paths):
    """[(path, object file or None, messages)]"""
    work = tempfile.mkdtemp()
    try:
        lines = ['@echo off', 'path d:\\binb;d:\\bin', 'c:']
        for n, p in enumerate(paths):
            source = re.sub(r'^( +mov +[defgs]s, [a-d]x\b)', r'        db      66h\n\1', open(p).read(), flags=re.M)
            with open(os.path.join(work, 'A%d.ASM' % n), 'w', newline='\r\n') as f:
                f.write(source)
            lines.append('wasm A%d.ASM > A%d.TXT' % (n, n))
        with open(os.path.join(work, 'RUN.BAT'), 'w', newline='\r\n') as f:
            f.write('\n'.join(lines) + '\n')
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        subprocess.run(['dosbox', '-conf', os.devnull, '-noconsole', '-c', 'mount c "%s"' % work,
                        '-c', 'mount d "%s"' % match.WATCOM, '-c', 'cycles max', '-c', 'call c:\\run.bat', '-c', 'exit'],
                       env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=600)
        out = []
        for n, p in enumerate(paths):
            obj, text = (os.path.join(work, 'A%d.%s' % (n, x)) for x in ('OBJ', 'TXT'))
            out.append((p, omf.read(obj)[0] if os.path.exists(obj) else None,
                        open(text, encoding='latin1').read() if os.path.exists(text) else 'it did not run'))
        return out
    finally:
        shutil.rmtree(work)


def linked(module, start, symbols):
    """The code with its addresses, as it would lie at start"""
    s = max(range(len(module.segments)), key=lambda k: len(module.segments[k][2]))
    code = bytearray(module.segments[s][2])
    for segment, o, n, relative, target in module.fixups:
        if segment != s:
            continue
        if n == 2:                          # DGROUP: DOS/4GW puts the number in
            code[o:o + 2] = bytes(2)
            continue
        there = start + target[1] if isinstance(target, tuple) else symbols[target]
        value = int.from_bytes(code[o:o + n], 'little') + there - (start + o + 4 if relative else 0)
        code[o:o + n] = (value & (1 << 8 * n) - 1).to_bytes(n, 'little')
    x = 0
    while x < len(code):
        i = next(MD.disasm(bytes(code[x:x + 16]), x), None)
        if not i:
            x += 1
            continue
        y = x + (code[x] == 0x66)
        if (code[y] & 0xc6 == 0 or code[y] in (0x88, 0x89)) and code[y + 1] >= 0xc0:
            code[y] |= 2
            r = code[y + 1]
            code[y + 1] = 0xc0 | (r & 7) << 3 | r >> 3 & 7
        x += i.size
    return bytes(code)


def main():
    paths = sys.argv[1:] or sorted(glob.glob(os.path.join(photex.ROOT, 'src', 'tv', '*.asm')))
    exe, m, symbols = match.load()
    size = bad = 0
    for path, module, text in assemble(paths):
        start, end = (int(x, 16) for x in open(path).readline().strip('; \n').split('-'))
        if module is None:
            print(os.path.basename(path), text)
            bad += 1
            continue
        ours, theirs = linked(module, start, symbols), bytes(m.code[start - m.base:end - m.base])
        k = next((i for i in range(max(len(ours), len(theirs))) if ours[i:i + 1] != theirs[i:i + 1]), None)
        n = sum(start <= symbols[p] < end for p in module.publics)
        wrong = [p for p, (s, o) in module.publics.items() if symbols[p] != start + o]
        if k is None and not wrong:
            size += end - start
            print('same     %-14s %2d functions, %5d bytes' % (os.path.basename(path), n, end - start))
        else:
            bad += 1
            print('DIFFERS  %-14s %s' % (os.path.basename(path), 'at %x' % (start + k) if k is not None else wrong))
    print('%d bytes the same' % size)
    return bad


if __name__ == '__main__':
    sys.exit(main())
