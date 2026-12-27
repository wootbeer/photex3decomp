"""Assembles src/*/*.asm with Microsoft's MASM 6.11 and compares every byte with the programs'.

    python decomp/tools/matchasm.py [src/tv/FILE.asm ...]

The first line of a file says which part of which program it is; see places().
Needs DOSBox, and MASM 6.11 in masm/ (ML.EXE, ML.ERR, DOSXNT.EXE and DOSXNT.386, unpacked), or MASM_DIR set to it.
"""
import argparse
import collections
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


def linked(module, start, symbols, bases):
    """The code with its addresses, as it would lie at start"""
    s = next(k for k, segment in enumerate(module.segments) if segment[0] == '_TEXT')
    code = bytearray(module.segments[s][2])
    for segment, o, n, relative, target in module.fixups:
        if segment != s:
            continue
        if n == 2:                          # DGROUP: DOS/4GW puts the number in
            code[o:o + 2] = bytes(2)
            continue
        there = bases[target[0]] + target[1] if isinstance(target, tuple) else symbols[target]
        value = int.from_bytes(code[o:o + n], 'little') + there - (start + o + 4 if relative else 0)
        code[o:o + n] = (value & (1 << 8 * n) - 1).to_bytes(n, 'little')
    return bytes(code)


def places(path):
    """The first line: [(game, start, end)]. ; 42fa0-4986d is of tv, else ; fury3 402ef0-406fd7, furyedit 401090-405177"""
    out = []
    for part in open(path).readline().strip('; \n').split(', '):
        game, where = part.split() if ' ' in part else ('tv', part)
        out.append((game, *(int(x, 16) for x in where.split('-'))))
    return out


def program(game):
    """(something with its code and base, {name: address})"""
    if game == 'tv':
        return match.load()[1:]
    from pe import PE
    photex.game = game
    m = argparse.Namespace()
    m.base, m.code, _ = PE(photex.exe_path()).code
    return m, {'_' + n: a for a, n in photex.table('symbols.txt').items()}


def differ(module, start, end, m, symbols):
    """Where the code differs first, or None, and the names that are not in their places"""
    bases = {s: symbols[p] - o for p, (s, o) in module.publics.items()}        # where its segments begin
    ours, theirs = linked(module, start, symbols, bases), bytes(m.code[start - m.base:end - m.base])
    return (next((i for i in range(max(len(ours), len(theirs))) if ours[i:i + 1] != theirs[i:i + 1]), None),
            [p for p, (s, o) in module.publics.items() if symbols[p] != bases[s] + o])


def main():
    paths = sys.argv[1:] or sorted(glob.glob(os.path.join(photex.ROOT, 'src', '*', '*.asm')))
    size, bad, programs = collections.Counter(), 0, {}
    for path, module, text in assemble(paths):
        if module is None:
            print(os.path.basename(path), text)
            bad += 1
            continue
        for game, start, end in places(path):
            if game not in programs:
                programs[game] = program(game)
            m, symbols = programs[game]
            title = '%-9s %-14s' % (game, os.path.basename(path))
            lost = sorted({t for *_, t in module.fixups if isinstance(t, str) and t != 'DGROUP' and t not in symbols}
                          | {n for n in module.publics if n not in symbols})
            if lost:
                bad += 1
                print('DIFFERS  %s not in symbols.txt: %s' % (title, ' '.join(lost)))
                continue
            k, wrong = differ(module, start, end, m, symbols)
            if k is None and not wrong:
                size[game] += end - start
                code = sum(module.segments[s][0] == '_TEXT' for s, _ in module.publics.values())
                print('same     %s %2d functions, %5d bytes' % (title, code, end - start))
            else:
                bad += 1
                print('DIFFERS  %s %s' % (title, 'at %x' % (start + k) if k is not None else wrong))
    for game, n in size.items():
        print('%d bytes of %s the same' % (n, game))
    return bad


if __name__ == '__main__':
    sys.exit(main())
