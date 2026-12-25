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

`python decomp/tools/matchwin.py -v` compiles `src/fury3`, and `src/tv` for the files that are not in `src/fury3`, and
compares the code and the addresses in it with FURY3.EXE: 554 functions are the same (110,146 bytes),
549 of them with all addresses, and in F!Zone's editor 343 (65,353 bytes), 339 with all. Terminal Velocity's source, not changed at
all, gave 181 and 142.

What is new for Windows is written too: `window.c` (the window, DISPDIB, WinG, start-up), `sound.c` (waveOut in its thread),
`dialogs.c`, `menu.c`, `joyapi.c`, `pod.c`, `palette.c`, `map.c`, `cockmdl.c`. `joystick.asm` is the same in both programs.
Without source are only 24 functions that do nothing, as nothing says what they were. Most of the others that are not the same differ in
registers and order only. The files' division is ours, not the original's.

`fixMul`, `fixDiv` and `mulDiv` are inline functions in assembler (`matrix.h`): the arguments go over the stack, then the same
instructions as in Terminal Velocity. They are in some 900 places. A function that is not found can still have the right
source: the compiler's choice between equal ways changes with what else is in the file.

What decides between equal ways (`cmp a,b` or `cmp b,a`, the order of a sum, which register) is a running number of the
symbols, modulo 32. Each variable, function and named parameter declared before counts one, `typedef struct { } T` two,
each new string one. So a function with the right source can come out the same or not by the number of declarations
above it. In `src/fury3` their order was partly found by trying; it says nothing about the original's.

Seen in the code: equal calls at the ends of branches are joined from the call on; `case`s with equal `return`s are not;
`p++` stands as the last statement of the loop, not in the `for`; `char` is signed.

What the code shows:

- **Linked incrementally.** The code starts with a table of 792 jumps, one for each function, and calls go through
  it. Each function starts at 16 bytes and has about a quarter of its size free after it, filled with CC. So where
  each of the 792 begins and ends is certain. The match has to give this table and this room too.
- The functions are separate for the linker (`/Gy`), and optimised.
- From 450602 on it is the run-time library, not in the table of jumps.
- 402ef0-406fd7 is one block of assembly, the texture mappers: `src/fury3/texmap.asm`, assembled with **MASM 6.11** every byte is
  the same, and so it is in F!Zone's editor (401090). 12 of its 18 functions are Terminal Velocity's, not changed. Written anew:
  `lineShaded`, `lineFlat`, `lineDepthFlat`, and `drawSpan`, which C can call. `lineMasked` and `lineMixed` draw with
  the light 0 through `lineMaskedPerspective`; the lines with 32 pixels between two divisions are gone.
- Where the object files begin doesn't show in the code. The strings lie file by file in the data segment, which
  does show it.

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
