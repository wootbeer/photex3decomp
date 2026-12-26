Fury3
=====

The target
----------
`FURY3.EXE` from the CD, 645,120 bytes, SHA-1 `64c42dd37cedf97cb9f7434c0386896f8f437a93`, linked 14 August 1995. A
Win32 program for Windows 95, and Windows 3.1 with Win32s. Code at 401000 (383,050 bytes), entry 453081. No debug
information, but it still has its relocations, so every address in it is known.

The compiler
------------
**Microsoft Visual C++ 2.2**, by its linker (2.55, as in the header; 2.0 has 2.50) and its LIBC.LIB: 227 pieces of it,
45,366 bytes, are in FURY3.EXE, of 2.0's 213, 37,934 bytes. Its compiler is of 14 December 1994. 2.1 has not been
compared; its compiler may be the same one.

The options: **`/O2`**. Its `/Gf` keeps one copy of equal strings, and so it is here: none of the game's own 621 strings
is there twice, not even from different files, and 173 are used in more than one place (the run-time library does have
some twice). `playDemo` comes out the same only with it. `/Ox /Gy` gives about as many functions; `/Ob2` is out, as it puts
`playDemoKeys` into `playDemo`.

`python decomp/tools/matchwin.py -v` compiles `src/fury3` and compares the code and the addresses in it with FURY3.EXE:
549 functions are the same (99,707 bytes), 547 of them with all addresses, and in F!Zone's editor 331 (59,238 bytes),
328 with all. With the symbols' numbers of each file moved (below) 696 of the 794 come out the same with all addresses,
158,767 bytes, and 443 in the editor.

What is new for Windows is written too: `window.c` (the window, DISPDIB, WinG, start-up), `sound.c` (waveOut in its thread),
`dialogs.c`, `menu.c`, `joyapi.c`, `pod.c`, `palette.c`, `map.c`, `cockmdl.c`. `joystick.asm` is the same in both programs.
The 17 functions that do nothing are named by their place. Most of the functions that are not the same differ in
registers and order only.

`fixMul`, `fixDiv` and `mulDiv` are inline functions in assembler (`matrix.h`): the arguments go over the stack, then the same
instructions as in Terminal Velocity. They are in some 900 places. A function that is not found can still have the right
source: the compiler's choice between equal ways changes with what else is in the file.

What decides between equal ways (`cmp a,b` or `cmp b,a`, the order of a sum, which register) is a running number of the
symbols, modulo 32. Each variable, function and named parameter declared before counts one, `typedef struct { } T` two,
each new string one. So a function with the right source can come out the same or not by the number of declarations
above it. `matchwin.py --numbers` compiles everything 32 times, with 0 to 31 declarations more before each file, and
counts the functions that are right at one number or more: this says how much of the source is right, while the count at
the present number is partly chance until the original's headers are known. Some functions depend on two symbols of
different headers and need more than a shift. The order of some locals in `src/fury3` was found by trying.

Loops that fill or copy become `rep stos` and `rep movs` by themselves, so such code doesn't show a `memset`. The order of
the locals, and in which block they stand, changes the code; so do `a[i]` or a pointer that runs along, one variable used
twice or two, `x = 0; if (c) x = 1;` or `if (c) x = 1; else x = 0;`.

Seen in the code: equal calls at the ends of branches are joined from the call on; `case`s with equal `return`s are not;
`p++` stands as the last statement of the loop, not in the `for`; `char` is signed.

What the code shows:

- **Linked incrementally.** The code starts with a table of 792 jumps, one for each function that isn't `static` (two are), and calls go through
  it. Each function starts at 16 bytes and has about a quarter of its size free after it, filled with CC. So where
  each of the 792 begins and ends is certain. The match has to give this table and this room too.
- The functions are separate for the linker (`/Gy`), and optimised.
- From 450602 on it is the run-time library, not in the table of jumps.
- 402ef0-406fd7 is one block of assembly, the texture mappers: `src/fury3/texmap.asm`, assembled with **MASM 6.11** every byte is
  the same, and so it is in F!Zone's editor (401090). 12 of its 18 functions are Terminal Velocity's, not changed. Written anew:
  `lineShaded`, `lineFlat`, `lineDepthFlat`, and `drawSpan`, which C can call. `lineMasked` and `lineMixed` draw with
  the light 0 through `lineMaskedPerspective`; the lines with 32 pixels between two divisions are gone.
- Where the object files begin doesn't show in the code, but the data shows it; see below.

The files and the link
----------------------
`decomp/fury3/objects.txt` has the object files in their order, and for each border if it is proven or guessed. What
proves a border:

- `.data` has, file by file, the variables with a value in the order of their definition, then the strings in the order of
  the functions that use them.
- The variables without a value lie in `.bss` file by file in the reverse order of the link; inside a file in the order of
  a hash of the name (`h = h * 4 + (h >> 7) + c`, the last 10 bits). So a name can be tested by its place, a little.
  Those that are `static` come first.
- After each piece there is room for the next incremental link, about a fifth in the data and a quarter in the code. This
  gives the size of the arrays: 1,025 demo records, 2,048 vertices, 90 sections of a tunnel.

A file without data of its own has no such proof; there the division is Terminal Velocity's. The names are ours.

`python decomp/tools/linkwin.py` links `src/fury3` with LINK 2.55 (`/subsystem:windows /incremental:yes`, no debug
information; with `/map` or an object file in OMF it silently links without the room) and compares the sections and
the place of each function and variable: 235 of the 794 functions are at theirs. The table has 792 jumps too, and the same
functions of Windows are imported, from the same DLLs in the same order, but inside a DLL in another order. `.rdata` has
the same size, the code is 16 bytes shorter. Other sizes that are not the same yet: `.bss` is 27,744 bytes too short (arrays nothing shows the size of, and variables nothing
uses), and with it its order; `.data` 16 bytes, the import table 20; the resources aren't linked. Functions of another size move those
that follow by 16 to 112 bytes, until the room of a later file takes it up.

The same engine as Terminal Velocity
------------------------------------
More than 340 of its functions are also in Terminal Velocity, though not compiled by the same compiler:
`decomp/pairs.txt`. The level and enemy file formats are nearly the same too.

`readIni` passes each setting with its key in FURY3.INI, and most of the keys are the variables' names in Terminal
Velocity's VOX.INI. New here: DISPDIB and WinG (loaded when the game starts) for the picture, waveOut in a thread of
its own for the sound, MCI for the films.

Another project
---------------
[sp00nznet/fury3](https://github.com/sp00nznet/fury3) recompiles the same FURY3.EXE automatically. We take no code from
it. Its notes describe four functions; three pointed us to one we then read and named ourselves (443040, 444d10,
43bfb0). It takes 444d10's table for a palette translation; the code makes a fade to one colour.
