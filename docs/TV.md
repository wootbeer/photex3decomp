Terminal Velocity
=================

The target
----------
`GAME.EXE` 1.2 from the CD, 624,695 bytes, SHA-1 `69f51c805d2c80ae1d1fdc4c7a6b08dda879fa38`. The same CD has the
shareware 1.2 (`SHAREWAR/TV`, SHA-1 `8546c1e3b1b24def7e859e8c4729083f3b002014`): almost the same code, a second
check on the function map and on where the object files begin. `TV.EXE` (16-bit Watcom) is separate from it.

It is an LE program, module name `vox`, bound to DOS/4GW Professional. Code at 10000 (307,315 bytes), data at 60000
(37,347 bytes from the file, 754,848 in memory), entry 51648. No debug information.

The compiler
------------
**Watcom C/C++ 10.0 or a patch level of it (10.0a, 10.0b)**, 32-bit: the run-time says "1988-1994", and 10.5 is
later. Which one exactly is to be settled by comparing its CLIB3S.LIB with the run-time in the program.

What the code shows of the options:

- Arguments on the stack, the caller cleans up, ebx/esi/edi/ebp kept: the stack calling convention (`-3s`, `-4s` or
  `-5s`).
- Optimised: `strcpy`, `strlen` and `strchr` inline, variables kept in registers, loops turned round.
- Functions and some loops start at 16 bytes, filled with `lea eax, [eax+0]`, `mov edx, edx`.
- No stack checks.

Object files
------------
WLINK fills up to the next object file with zeros, the compiler with `lea` and `mov`. That shows 54 borders, so 55
object files; the CD and shareware versions agree on the first 53 borders, all of the game itself. One that happens to
end at 16 bytes is not seen, so a "file" in `objects.txt` can still be two. The strings of each lie in the data
segment in the same order as the code.

The gaps between strings hold left-overs of other strings ("p", "Mexp1.raw"): whatever was in the compiler's
buffer. A byte match has to give those too; the same compiler with the same source should.

Assembly
--------
Some of it isn't C: `texmap` (42fa0-49870, the texture mappers), and parts of `timer`, `video`, `tunnel_draw`,
`mouse` and others that use ports and interrupts. Some of the code changes itself.

Names
-----
`writeVoxIni` writes each setting to VOX.INI under a line with its variables' names, so 57 globals have their
original names. The level files have comments of the kind too (`;NewHit`, `!NewAtakRet`, `#New2ndweapon`,
`;New story stuff`).

Files
-----
A `.POD` is a count, an 80-byte title, then for each file 32 bytes of name, the size and the offset.

A level (`LEVELS\*.LVL`) is text: a number, then the names of its files, in order: briefing text, ground heights
(`.raw`), ground textures (`.clr`), palette (`.act`), texture list (`.tex`), `.qke`, power-ups (`.pup`), animated
textures (`.ani`), tunnels (`.tdf`), sky, sky palette, enemies (`.def`), navigation (`.nav`), music (`.mod`),
fog table (`.fog`), light table (`.lte`); then light directions and the story's cinematics.
