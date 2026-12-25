"""Assembles src/tv/*.asm with Microsoft's MASM 6.11 and compares every byte with the program's.

    python decomp/tools/matchasm.py [src/tv/FILE.asm ...]

The first line of a file says which part of the program it is: ; 42fa0-4986d
Needs DOSBox, and MASM 6.11 in masm/ (ML.EXE, ML.ERR, DOSXNT.EXE and DOSXNT.386, unpacked), or MASM_DIR set to it.
"""
import glob
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402
import omf  # noqa: E402
import photex  # noqa: E402

MASM = os.path.realpath(os.environ.get('MASM_DIR', os.path.join(photex.ROOT, 'masm')))


def assemble(paths):
    """[(path, object file or None, messages)]"""
    work = tempfile.mkdtemp()
    try:
        for f in ('ML.EXE', 'ML.ERR', 'DOSXNT.EXE', 'DOSXNT.386'):
            shutil.copy(os.path.join(MASM, f), work)
        lines = ['@echo off', 'c:', 'set PATH=c:\\']
        for n, p in enumerate(paths):
            with open(os.path.join(work, 'A%d.ASM' % n), 'w', newline='\r\n') as f:
                f.write(open(p).read())
            lines.append('ml /c /Cp /nologo A%d.ASM > A%d.TXT' % (n, n))
        with open(os.path.join(work, 'RUN.BAT'), 'w', newline='\r\n') as f:
            f.write('\n'.join(lines) + '\n')
        env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
        subprocess.run(['dosbox', '-conf', os.devnull, '-noconsole', '-c', 'mount c "%s"' % work,
                        '-c', 'cycles max', '-c', 'call c:\\run.bat', '-c', 'exit'],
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
