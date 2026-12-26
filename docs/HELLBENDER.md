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

The options are `/Ox /Ow /Ob2 /G5 /MT`, for all C files but one. What each rests on:

- `/Ox`, not `/O2`: the same text stands in the program many times over ('%d\n' 130 times), and `/O2` would keep one.
- `/Ow`: variables whose address is passed on are read again after calls, but not after other writes through pointers.
  quake.c has 26 of 30 functions right with it and 20 without, render3d.c 53 and 21, tunnel.c 44 and 24, clip.c 11 and 2.
  `/Oa` gives fewer.
- `/MT`: `getc` and `putc` are calls.
- **No `/Gy`** (each function by itself): the program still has functions that nothing calls, which the linker would leave
  out. And without it the compiler puts its own functions and the ones from headers at an object's end, as they stand here.
- `/G5` and `/Ob2` as before: without them far fewer are right. `/Oy-` and `/Op` give fewer.
- The C++ files use `/GX` too (frames on `fs:[0]`), and MFC's `/D_MBCS`.
- The C++ files had a **precompiled header** with the classes of all files, as Visual C++'s wizard makes it. Our `stdafx.h` does the
  same (`/Yustdafx.h`). With it and without `/Gy` the functions of every C++ file come in the order they have in the
  program. Three in `ui` are one or two places late.
- `direct3d.c`, `netplay.cpp` and `dplaydll.cpp` have `/Ob1` instead of `/Ob2`: their small functions are called, not put in place.
  In all three many functions come out right that way that do not otherwise. `matchwin.py` has them in `FILE_OPTIONS`.
- Whether `/Zi` or `/Z7` was given is open: it changes no code.

The source
----------
`src/hellbender` has the files of Hellbender's own, 60 in C and 14 in C++; what it lacks still comes from `src/fury3` and `src/tv`.
`python decomp/tools/matchwin.py hellbender -v` lists what is the same: 1,652 of 2,450 compiled functions
(238,375 bytes), 1,648 with all addresses. Before the last merge these were 786 in C (147 KB), and in C++, small ones that the compiler makes itself included,
781 (69 KB). About 348 KB more in C and 40 KB in C++ are written, but only nearly the same.

Between equal ways the compiler decides by the running numbers of the symbols, so a declaration more or less in `game.h`
moves some functions in or out; in C++ files every declaration in the precompiled header does. Counted over 32 such numbers (before `window.cpp`), 1,859 functions (330,417 bytes) are the same
at one or more, 1,239 at all of them. A single number gives between 1,514 and 1,553, and none is clearly the right one.
`numbers.txt` has a start number for some files (made by `startnumbers.py`): **fillers, not evidence.** No single number, 0 to 63, suits all C++ files.

Everything before the assembler (49ffb0) has a source now, except `copyTall` (49fc70) and `showFilmTall` (49fd88), which were
inline assembler for a screen of 320x400, and some empty functions. The other `sub_` pieces in `functions.txt` are parts of the C++
functions before them, cut off by the compiler's cleaning up after exceptions.

Written is not proven. What is a guess:

- Seven dead variables or calls are there only because the compiler then puts the same things in place: `hasBox` in
  `ceilingHeight`, `unknown` handed to `drawSquare` (three times, ground.c), the call of `emptySoundWave` (game.c), `d` in `netFireStraight` and
  `half` in `drawHealthBar` (weapon.c). Each has a comment.
- `model.c` may have been built with `/Ob1`: `loadModelTextures` is the same only that way, and nothing there gets lost. One function is
  not enough to say so; for all C files together `/Ob1` gives fewer (1,348 instead of 1,529).
- The angles (491af0-492940) stand at the front of `steering.c`: the enemies' logic has the small ones in place, so it was one file.
- Which of the Smacker library's numbers 9 and 10 is which function; the program has only the numbers.

`python decomp/tools/classtables.py hellbender` compares the message maps and the tables of virtual functions, which the code
does not show. All 134 of our classes are the same.

What made functions the same: colors as signed `char`; products written out rather than kept in helper variables; second
variables instead of using the first ones again; an index like `[z + 1 & 127]` in its place instead of worked out before; the class's
own member (`formColors->GetPaletteEntries`) instead of the Windows function.

The C++ part
------------
All of the game's C++ is written, though not all of it is the same. Seen through the program's own names (run-time classes, message maps) and its dialogs:

- `triview` CTRIView, the window the game draws in. `childwnd` CTRIWnd around it and CTRIStatusBar. `mainfrm` CMainFrame.
  `doc` CTRIDoc, a saved game. `doctempl` makes these. `app` the program, with the menu's commands. `hellapp` is the program again:
  what is Hellbender's alone, on top of what looks like a part made for more than one game (the CTRI classes).
- `ui` dialogs with a picture behind them and controls that draw themselves. `options` the pages of the options. `netdlg` the
  dialogs before a game, most for the net. `dplay` those for DirectPlay's kinds of connection. `netplay` DirectPlay itself.
- `window` is what the C files ask of the window: frame, colors, display, films, loading window. Much of it is called by nothing.
- `direct3d.c` is DirectDraw and Direct3D with execute buffers. The first interfaces, so the headers of 4.1 do not have them:
  `direct3d.h` has the parts the game uses.

What is not the game's
----------------------
- `library.txt` (made by `libmap.py`): 1,766 pieces, 234,194 bytes, of LIBCMT.LIB and NAFXCW.LIB. All of it lies from 4aba10 on.
  What it does not cover there are the jumps to Windows' functions and small pieces that clean up after exceptions.
- 4a9640-4ab9c0, 9,088 bytes, is DirectPlay's own code, compiled into the game; `dplaydll.cpp` has it, written from the program.
  See below.
- Among the C++ files stand small functions, `sub_...` in `functions.txt`, that the compiler makes itself: they clean up after
  exceptions. They belong to the function before them, and `matchwin.py` counts them so.

DirectPlay's own code
---------------------
`dplaydll` (4a9640-4ab9c0) is, as far as the program shows, the code of Microsoft's DPLAY.DLL of 1995/96, not a
sample of the SDK. What speaks for it:

- It has the class behind IDirectPlay itself (its table of functions is at 4efd50), with the interface's
  IID 5454e9a0-db65-11ce-921c-00aa006c4972. A program that uses DirectPlay only calls these.
- It has `DirectPlayCreate` and `DirectPlayEnumerate` themselves: they look up a service by its GUID in the registry, load its DLL
  and take the function `CreateNewDirectPlay` from it.
- It returns DirectPlay's errors, 0x8877...., and marks its objects with 'Kyra' (0x4b797261), a name unlike any of the game.
- It is changed for the game: the services are under `Software\Microsoft\Hellbender\Services`.

We have no source of Microsoft's to compare with, so names in it other than the interface's are ours. A mistake of the
original is kept: `SetPlayerName` can return without leaving its critical section.

The link
--------
`MASM_DIR=... python decomp/tools/linkwin.py hellbender [-v]` links with LINK 3.10 of Visual C++ 4.1, in the order of `objects.txt`.
A file that is not whole yet is replaced by a stand-in: an object without code, of the file's size, with its names. The
program does not run then. At the moment 57 of 79 files take part themselves. Of the 1,682 names in their
code 1,238 have the right distance from the start of their file; so do 163 of 180 in `.data`, and all of those in the C++ files' `.data`
but `keysChanged`.

What the layout proved:

- `childwnd` was two files: CTRIStatusBar has its own, before CTRIWnd.
- The keys that the options page changes (578f48 on) are common variables, so a C file defines them. `keysChanged` (50d75c),
  `listedPlayers`, `shipTaken` and `shipNames` (503bc8-504234) have values in C files, window's and the net game's.
- `netLevelName` lies between two variables of `netdlg` and has 33 to 40 bytes, so it is defined there.
- In `.bss` the compiler orders a C++ file's variables by their names alone. So the order there can test guessed names:
  at least three of the seven in `netdlg` are not the original ones.
- 512cd8 is CMainFrame's run-time class, so `mainfrm` begins at 49df60.
- The game's `messageText` and the one of `direct3d` are two variables, 0x50 and 0x200 bytes.

The files
---------
The variables and texts in `.data` have the same order as the code, from 500210 to 512550. In each file's part the
variables come first and the texts after them, so a variable after a text shows where a file begins. `objects.txt` has the
files in their order, and for each border whether it is proven that way or taken from the other games.

What the source showed
----------------------
- The ship has three stores: energy, one that fills the afterburner, one that makes hits weaker. Two keys move energy.
- The cheat codes are stored enciphered; each letter is moved on by its place plus the number of the code. STEROID,
  MAXMEUP, IMSTUCK, FRAMEIT, IMPUMPD, AUNTEM1 to 8, URDEAD1 to 0, URAGONR and TOTLPWR do something; STPNSHP, SSMOKIN,
  SCOPEIT, URDUSTD, WORMIT9 and FREDJL5 are taken and ignored. Typing PICANTE turns on the developers' keys.
- Level files have parts Fury3's lack; the program writes their titles itself: "!New ground additions" (height of the
  sky, courses, lamps), "@Redbook Audio Track", "=New Cinematic Info", "{ Weather" (1 snow, 2 rain, 4 lightning).
- Mistakes of the original are kept: `readNetPacket` gives Windows the address of its event where the event is meant,
  `moveSquareAlone` tests only x, `isInTriangle` compares with 0x1000 where 0x10000
  seems meant, `flyShip` passes `hitEnemiesWithShip` an argument too many, `isInPart` compares y and z with x,
  `matrixAngles` takes 16383 for radians when something stands upright, `loadSample` reads a sample's bits two bytes too far on, `flySimply` calls
  `distance` with its arguments in the wrong order, `displayDibProc` answers with whatever stands on the stack.

What the code shows:

- Not linked incrementally, unlike Fury3. Functions start at 16 bytes, filled up with lea and mov.
- 401000 to about 4a9640 is the game, near 2,400 functions. After it come DirectPlay's code, the C library
  and MFC (see above).
- Of the 7,375 functions in `functions.txt` many are not anyone's code: the small ones that clean up after C++
  exceptions, and the jumps to Windows' functions.
- Where the object files begin shows in the data, not in the code. CC as filling marks C++ and library functions.

The assembler
-------------
49ffb0-4a95c7, 38,423 bytes, is one file in assembler: `src/hellbender/texmap.asm`. With **MASM 6.11** every byte is the same. It is
Terminal Velocity's, 32-pixel lines included, taken further:

- A table of reciprocals takes the place of most divisions (`reciprocals`, 0xffffffff / n).
- New lines: with a light that changes along the line (`...Shaded...`), such a light and fog together, `lineDepthFog` (a model with
  one fog for all of it), `lineDepthOnly`. Their names are ours.
- The screen and the depth buffer are cleared 8 bytes at a time through the floating point unit.
- With Direct3D on, `clearFrame` and `clearWindow` hand over to it.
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
