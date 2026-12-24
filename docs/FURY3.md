Fury3
=====

The target
----------
`FURY3.EXE` from the CD, 645,120 bytes, SHA-1 `64c42dd37cedf97cb9f7434c0386896f8f437a93`, linked 14 August 1995. A
Win32 program for Windows 95, and Windows 3.1 with Win32s. Code at 401000 (383,050 bytes), entry 453081. No debug
information, but it still has its relocations, so every address in it is known.

The compiler
------------
**Microsoft Visual C++ 2.x**: the linker's version in the header is 2.55. We think that is Visual C++ 2.1 (2.0 had
2.50); to be settled with the compiler itself, from its LIBC.LIB.

What the code shows:

- **Linked incrementally.** The code starts with a table of 792 jumps, one for each function, and calls go through
  it. Each function starts at 16 bytes and has about a quarter of its size free after it, filled with CC. So where
  each of the 792 begins and ends is certain. The match has to give this table and this room too.
- The functions are separate for the linker (`/Gy`), and optimised.
- From 450602 on it is the run-time library, not in the table of jumps.
- 402ef0-406fd7 is one block of assembly, the texture mappers.
- Where the object files begin doesn't show in the code. The strings lie file by file in the data segment, which
  does show it.

The same engine as Terminal Velocity
------------------------------------
106 functions pair up by the strings they use, most of the level and enemy file format too, though not compiled by
the same compiler. 81 of them have the same name in both `symbols.txt`; `pairs.txt` has the rest.

`readIni` passes each setting with its key in FURY3.INI, and most of the keys are the variables' names in Terminal
Velocity's VOX.INI. New here: DISPDIB and WinG (loaded when the game starts) for the picture, waveOut in a thread of
its own for the sound, MCI for the films.

Another project
---------------
[sp00nznet/fury3](https://github.com/sp00nznet/fury3) recompiles the same FURY3.EXE automatically. We take no code from
it. Its notes describe four functions; three pointed us to one we then read and named ourselves (443040, 444d10,
43bfb0). It takes 444d10's table for a palette translation; the code makes a fade to one colour.
