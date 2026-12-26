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

The options are `/Ox /Ow /Ob2 /Gy /G5 /MT`, for all C files but one. What each rests on:

- `/Ox`, not `/O2`: the same text stands in the program many times over ('%d\n' 130 times), and `/O2` would keep one.
- `/Ow`: variables whose address is passed on are read again after calls, but not after other writes through pointers.
  quake.c has 26 of 30 functions right with it and 20 without, render3d.c 53 and 21, tunnel.c 44 and 24, clip.c 11 and 2.
  `/Oa` gives fewer.
- `/MT`: `getc` and `putc` are calls.
- `/G5` and `/Ob2` as before: without them far fewer are right. `/Oy-` and `/Op` give fewer.
- The C++ files use `/GX` too (frames on `fs:[0]`), and MFC's `/D_MBCS`.
- `direct3d.c` and `netplay.cpp` have `/Ob1` instead of `/Ob2`: their small functions are called, not put in place. In both many
  functions come out right that way that do not otherwise. `matchwin.py` has the two in `FILE_OPTIONS`.
- Whether `/Zi` or `/Z7` was given is open: it changes no code.

The source
----------
`src/hellbender` has the files of Hellbender's own, C and C++; what it lacks still comes from `src/fury3` and `src/tv`.
`python decomp/tools/matchwin.py hellbender -v` lists what is the same: 1,253 of 1,972 compiled functions
(169,973 bytes), 1,246 with all addresses. Of these 798 functions (77,065 bytes) are of the C++ files, Direct3D, the sparks and
the angles.
Between equal ways the compiler decides by the running numbers of the symbols, so a declaration more or less in `game.h`
moves some functions in or out: counted over 32 such numbers (before the C++ files), 589 functions
(133,301 bytes) are the same with all addresses at one or more, 313 at all (`--numbers`).

Without source are parts of these C files: drawing and reading the ground (412c30-41ab70, and 41c5d0, which lights the world), the
cockpit's models, the enemies' logic (4210d0, 492f20), the net game, briefing, text models (466200), weapons (476440), the game
itself (480b40), lights (48a620), weather and courses (49c7f0).

The C++ part
------------
All of the game's C++ is written. Seen through the program's own names (run-time classes, message maps) and its dialogs:

- `triview` CTRIView, the window the game draws in. `childwnd` CTRIWnd around it and CTRIStatusBar. `mainfrm` CMainFrame.
  `doc` CTRIDoc, a saved game. `doctempl` makes these. `app` the program, with the menu's commands. `hellapp` is the program again:
  what is Hellbender's alone, on top of what looks like a part made for more than one game (the CTRI classes).
- `ui` dialogs with a picture behind them and controls that draw themselves. `options` the pages of the options. `netdlg` the
  dialogs before a game, most for the net. `dplay` those for DirectPlay's kinds of connection. `netplay` DirectPlay itself.
- `direct3d.c` is DirectDraw and Direct3D with execute buffers. The first interfaces, so the headers of 4.1 do not have them:
  `direct3d.h` has the parts the game uses.

What is not the game's
----------------------
- `library.txt` (made by `libmap.py`): 1,766 pieces, 234,194 bytes, of LIBCMT.LIB and NAFXCW.LIB. All of it lies from 4aba10 on.
  What it does not cover there are the jumps to Windows' functions and small pieces that clean up after exceptions.
- 4a9640-4ab9c0, 9,088 bytes, looks like DirectPlay's own start-up code (IUnknown, its service DLLs), but it has the key
  `Software\Microsoft\Hellbender\Services` in it, so it was compiled for this game. It is not in the compiler's libraries and
  not written.
- Among the C++ files stand small functions, `sub_...` in `functions.txt`, that the compiler makes itself: they clean up after
  exceptions. They belong to the function before them.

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
- Mistakes of the original are kept: `moveSquareAlone` tests only x, `isInTriangle` compares with 0x1000 where 0x10000
  seems meant, `flyShip` passes `hitEnemiesWithShip` an argument too many.

What the code shows:

- Not linked incrementally, unlike Fury3. Functions start at 16 bytes, filled up with lea and mov.
- 401000 to about 4a9640 is the game, near 2,400 functions. After it come DirectPlay's start-up code, the C library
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
