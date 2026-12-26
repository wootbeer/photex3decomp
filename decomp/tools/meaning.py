#!/usr/bin/env python3
"""Looks for real errors in Hellbender's functions that are not the same yet.   meaning.py [-s] [FILE ...]

Most of what differs in such a function is only the choice of registers. This leaves registers and order out and compares what
a function does: the functions that it calls, its constants, the borders of its comparisons and whether they are signed, the tests
of floating point numbers (a minimum for a maximum), multiplications, divisions, shifts, and the variables that it names.

What it prints is a place to look at, not a proof: the compiler may share the end of two calls, or put a small function in place.
A function without a line here may still be wrong, for example in the order of its operands.  -s: also the names of variables.
"""
import bisect, collections, os, re, shutil, sys, tempfile

import capstone

import linkhell, matchwin, photex

UNSIGNED, SIGNED = {'jb', 'jae', 'ja', 'jbe'}, {'jl', 'jge', 'jg', 'jle'}
CLEANS_UP = re.compile(rb'\x8b[\x4d\x8d]|\x8d[\x4d\x8d]|\x8b\x45.\x50|\xb8....\xe9|\x8b\x65', re.S)
machine = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def end(p, a):
    """Where the function at this address ends, with the pieces that clean up after exceptions"""
    i = bisect.bisect(p.starts, a)
    while i < len(p.starts) - 1 and (p.starts[i] % 16 or CLEANS_UP.match(p.code, p.starts[i] - p.base)):
        i += 1
    b = p.starts[i]
    return next((k for k in range(a + 1, b) if matchwin.FILLER.match(p.code, k - p.base).end() >= b - p.base), b)


def described(code, base, names, calls):
    """What a piece of code does, counted. names: {offset of an address: what is there}, calls: the same for calls"""
    out, last = collections.Counter(), None
    tables = sorted(k for k, n in names.items() if n is None and (k + 4 in names or k - 4 in names))
    for i in machine.disasm(code[:tables[0]] if tables else code, base):
        m, at = i.mnemonic, i.address - base
        there = [k for k in range(at, at + i.size) if k in names]
        number = re.search(r'(?:^|, )(-?(?:0x[0-9a-f]+|\d+))$', i.op_str)
        number = int(number[1], 0) if number and not (there and there[-1] == at + i.size - 4) else None
        for k in there:
            if names[k]:
                out['variable ' + names[k]] = 1
        if m == 'call':
            who = next((calls[k] for k in range(at, at + i.size) if k in calls), None)
            slot = re.search(r'\[e.. \+ (\w+)\]', i.op_str)
            if (who or slot) and who != 'itself':
                out['call ' + (who.replace('_imp_', '').strip('_').split('@')[0] if who else 'virtual ' + slot[1])] += 1
        elif m == 'test' and i.op_str.startswith('ah, '):
            out['float test ' + i.op_str[4:]] += 1
        elif m in ('imul', 'mul', 'idiv', 'div', 'movsx'):
            out[m] += 1
        elif m in ('sar', 'shr'):
            out['%s %s' % (m, 'n' if number is None else number)] += 1
        elif re.match('f(add|sub|mul|div|sqrt|sin|cos|patan)', m):
            out[re.sub('(r?p|r)$', '', m)] += 1
        if m == 'cmp':
            last = 'other' if number is None else number
        elif m[0] == 'j' and m != 'jmp' and last is not None:
            kind = 'unsigned' if m in UNSIGNED else 'signed' if m in SIGNED else 'equal'
            # "Above 4" and "at least 5" have the same border
            out['compare %s %s' % (kind, last if last == 'other' else last + (m in ('jg', 'jle', 'ja', 'jbe')))] += 1
        elif m in ('test', 'add', 'sub', 'and', 'or', 'xor', 'neg', 'inc', 'dec'):
            last = None
        if number is not None and (m == 'push' or m in ('mov', 'and', 'or', 'xor') and abs(number) > 2):
            out['%s %d' % ('push' if m == 'push' else 'constant', number)] += 1
    return out


def ours(p, o, code, relocs):
    names, calls = {}, {}
    for at, n, section, value, add, relative in relocs:
        if section < 0:
            continue
        name = re.sub('^sub_', '', linkhell.plain(n))
        if relative:
            calls[at] = name
        elif name in p.at:
            names[at] = '%x' % (p.at[name] + add)
            calls[at] = name
        else:
            names[at] = None if n.startswith(('$L', '$S')) and not n.startswith('$SG') else ''
            calls[at] = name
    return names, calls


def theirs(p, a, b, called):
    names, calls = {}, {}
    for at, v in p.exe.fixups.items():
        if a <= at < b:
            names[at - a] = None if a <= v < b else '%x' % v
            calls[at - a] = p.exe.imports.get(v, called.get(v, '%x' % v))
    code = p.code[a - p.base:b - p.base]
    for i in machine.disasm(code, a):
        if i.mnemonic == 'call' and i.op_str.startswith('0x'):
            v = int(i.op_str, 16)
            # A piece of its own that cleans up is called too
            calls[i.address - a + 1] = 'itself' if a < v < b else called.get(v, '%x' % v)
    return code, names, calls


def main():
    args = [a for a in sys.argv[1:] if a[0] != '-']
    photex.game = 'hellbender'
    p, work = matchwin.Program(), tempfile.mkdtemp()
    called = {a: n for n, a in p.at.items()}
    mine = {line.split()[1] for line in open(photex.here('objects.txt')) if line[0] not in '# \n'}
    looked = found = 0
    try:
        for n, path in linkhell.compile_files(work, p).items():
            if args and n not in args or n not in mine or n in ('video', 'joystick', 'texmap'):
                continue
            o = matchwin.Object(open(path, 'rb').read())
            for name, code, relocs, section in o.functions():
                a = p.at.get(name)
                if a is None:
                    continue
                code, b = code.rstrip(b'\x90\xcc'), end(p, a)
                if len(code) == b - a and p.compare(a, code, relocs, o, section) is not None:
                    continue
                looked += 1
                have = described(code, 0, *ours(p, o, code, relocs))
                there = described(theirs(p, a, b, called)[0], a, *theirs(p, a, b, called)[1:])
                lines = []
                for x, y in ((have, there), (there, have)):
                    more = {k: v for k, v in (x - y).items() if '-s' in sys.argv or not k.startswith('variable')}
                    lines.append('; '.join('%s%s' % (k, ' x%d' % v if v > 1 else '') for k, v in sorted(more.items())))
                if any(lines):
                    found += 1
                    print('%x %-10s %s\n    only ours:          %s\n    only the program\'s: %s' % (a, n, name, *lines))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print('%d functions are not the same; %d of them differ in more than registers and order' % (looked, found))


if __name__ == '__main__':
    main()
