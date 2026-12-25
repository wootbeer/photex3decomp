Hellbender
==========

The target
----------
`HELLBEND.EXE` as installed from the CD, 1,685,504 bytes, SHA-1 `cf4b2e345b7d363e4564434a41593c17e7abdc7d`, linked 4
September 1996. Code at 401000 (958,057 bytes), entry 4add30. It has its relocations, and the name of its debug file,
`C:\max\MAX\test\hellbend.pdb`, but not the file. The CD's own copy is identical.

The compiler
------------
**Microsoft Visual C++ 4.1**, February 1996: its linker is 3.10, as in the header, and its libraries are in the program byte
for byte: 386 pieces of LIBCMT.LIB (the multithreaded C library) and 1,568 of NAFXCW.LIB (MFC 4.1, linked in). The
functions found that way have their names in `symbols.txt` (`decomp/tools/libnames.py`).

The options: `/O2 /Ob2 /Gy /G5` fits best so far. Without `/G5` (for the Pentium) only 29 functions of Terminal
Velocity's source come out as they are here, with it 69 (11,146 bytes); with the short ones and the addresses compared,
and from Fury3's source where there is one, 123 (14,703 bytes), 117 with all addresses: `python decomp/tools/matchwin.py hellbender -v`. Of an earlier state, `/Ox` (71) and `/MT` (70) are too near to tell apart; `/Ob1` (65) and `/Gr` (10) give fewer.

What the code shows:

- Not linked incrementally, unlike Fury3. Functions start at 16 bytes, filled up with lea and mov.
- 401000 to about 4a9640 is the game, near 2,400 functions. After it come DirectPlay's start-up code, the C library
  and MFC, which match by themselves once the compiler is right.
- Of the 7,375 functions in `functions.txt` many are not anyone's code: the small ones that clean up after C++
  exceptions, and the jumps to Windows' functions.
- Where the object files begin doesn't show in the code. CC as filling marks C++ and library functions.

The assembler
-------------
49ffb0-4a95c7, 38,423 bytes, is one file in assembler: `src/hellbender/texmap.asm`. With **MASM 6.11** every byte is the same. It is
Terminal Velocity's, 32-pixel lines included, taken further:

- A table of reciprocals takes the place of most divisions (`reciprocals`, 0xffffffff / n).
- New lines: with a light that changes along the line (`...Shaded...`), such a light and fog together, `lineDepthFog` (a model with
  one fog for all of it), `lineDepthOnly`. Their names are ours.
- The screen and the depth buffer are cleared 8 bytes at a time through the floating point unit.
- With Direct3D on, `clearFrame` and `fillWindow` hand over to it.
- `lineLitMaskedFine`, `lineDepth`, `linePerspective32`, `lineFog32`, `lineSky32` and `lineDepthShaded` are used by nothing.

Names
-----
- 126 variables have their original names, from the keys `readIni` (42cc10) uses. `writeIni` agrees on the 80 we could
  check.
- 18 functions have their original names, from their own error messages: `logicFollowPath`, `heightAtGrid`,
  `enemyPtrToIndex` and so on. Some of those messages were copied from another function without changing the name;
  where a function gives two, we took the one before "unknown logic phase".
- Error messages also name the MFC classes `CTRIView`, `CTRIDoc`, `CUIDialog` and `CUIFormView`.
- `pairs.txt` has the functions it shares with the other games.
- The developers left text dumps of 18 models in GAME.POD (`MODELS\*.TXT`), and labels in the level files. These are
  their names for the fields: see [NAMES.md](NAMES.md).
