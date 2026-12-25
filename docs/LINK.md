Terminal Velocity: data and link
================================

How `GAME.EXE` was put together, and what is missing until ours comes out byte for byte. `docs/TV.md` has the code.

    python decomp/tools/link.py [FILE.c...]          links with WLINK 10.0a and compares with GAME.EXE
    python decomp/tools/data.py FILE... | check      the variables of each object file; what our declarations get wrong
    python decomp/tools/data.py compare FILE.c...    are the variables that a source file defines the program's?

`link.py` makes a stand-in for every object file from your own `GAME.EXE` and puts our compiled files, those named, in
their places. With stand-ins alone the result has the program's size, stub, header, code, data and fixups, and the
library that WLINK takes from Watcom's own files is the game's. Only the order of the fixups differs, on 24 of 86 pages.

The file
--------
| From | What |
|---|---|
| 0 | DOS/4GW Professional, 157,268 bytes. Not part of Watcom 10.0a: a bound extender put in front of the finished program |
| 26654 | the program as WLINK wrote it, 467,427 bytes: Watcom's `WSTUB.EXE`, the LE header at 2a50, fixups, pages |

    system dos4g
    name vox
    option stack=16k

Then the object files, in the order of `decomp/tv/objects.txt`. Nothing else is needed; the libraries follow from the object
files: CLIB3S, MATH387S, **EMU387**. The game has the emulator, so it was compiled with `/fpi`, the compiler's default, not
with `/fpi87` as `match.py` has it. The code is the same: 702 of 729 functions with either.

Before `texture`, at 10010, lies one more object file, `globals` here: a single function that returns 0, and most of the
variables that several files share, the settings of VOX.INI among them.

The segments
------------
| | Address | Order within a file |
|---|---|---|
| `_TEXT` | 10010 | a file begins at a multiple of 16 |
| `CONST` | 60004 | strings and `double`s; first those of the initialised variables, then those of the functions, as they come |
| `CONST2` | 64974 | the library's only |
| `_DATA` | 64cd0 | variables with a value, `= 0` too, as they are defined; each begins at a multiple of 4 |
| `_BSS` | 691e4 | variables without a value, see below |
| `STACK` | the last 16K | |

`decomp/tv/data.txt` has where each file's part begins. The borders come from who uses what, and where that leaves a choice
from the alignment. An address just below a border is mostly the next file's array, used from an index above 0
(`voices[i - 1]` at b46a4 made it look as if `mod.c` began there). Sure: the borders of `CONST`, and nearly all of the others.
Less sure: whether `modelVertices` (9e274) is `render3d`'s or `sky`'s; `bigMemory` (64e70) may be `globals`'.

The order in _BSS
-----------------
Tested with the compiler:

1. By alignment: 8, 4, 2, 1.
2. In batches of 25 names, the last batch first. All the names count that the compiler has seen, from the first
   declaration on: functions, `typedef`s, `extern`, and locals. 20 are its own. Not: `struct` tags, `enum`s, parameters
   of prototypes.
3. In a batch by a hash of the name (`order` in `data.py`), 0 to 240, upwards; equals: the last declared first.

So the program says something about the original names. Where an original name is known it fits (`gameX1` 2, `gameX2` 5,
`gameY1` 18, `gameY2` 21). Our invented names mostly don't: 394 names in `_BSS`, and 255 of them would need another if each
file had a single batch. More batches, that is the right declarations between, make it fewer.

A file with a `double` declared outside of functions, even `extern` within a `struct`, has its `_BSS` at a multiple of 16
(from 691e4). From `enemy` on nearly all files do, without a `double` there: a header had such an `extern`. `cheat`, `sky`,
`weapon` and `sound_init` don't, so they did not include it.

What cannot come from the source
--------------------------------
Strings are filled up to a multiple of 4 with whatever was in the compiler's memory. That includes what the program before it left
there: `sky.c` compiled alone, after itself or after `path.c` gives three different fillings. Of 1,041 such bytes
behind the 770 strings compared, 701 differ. Nothing reads them. (Some hold `*/` and a line end: the original's comments.)

Trials
------
`sky.c` and `mouse.c` define their variables now. `sky.c`: `_DATA` and `_BSS` are the program's, and linked in its place
only the filling differs (1 or 2 bytes). `mouse.c`: the same, but `mouseWidth` and `mouseHeight` lie in the wrong places: their
hashes are 159 and 73, and above 185 is wanted. With `mouseLimitX` and `mouseLimitY` (222, 223) in `mouse.c` and `ship.c` all is right.

The order of the fixups follows the pieces in which the compiler writes the code: one ends at the first instruction after 172
bytes. For files that are ours as a whole it is the program's. It is a last check on the borders between files.

To do
-----
Functions that are in another file of ours than in the program (`data.txt`'s names):

| Object file | Ours |
|---|---|
| `texture` | `texture.c`, `corner.c` |
| `ship` | `ship.c`, `resetControls` from `control.c`, whose others are `cheat` |
| `main` | `main.c`, `file.c` |
| `input` | `input.c`, `editLine` and `emptyTool` from `title.c` |
| `game` | `game.c`, `writeSave` from `state.c` |
| `menu` | `menu.c`, `soundDebugMenu` from `sound.c` |
| `empty_32d10`, `level` | `level.c`; `initLevels` is a file of its own |
| `tunnel_draw` | `clip.c`, `tunneldraw.c`, `clipFace` from `ground.c` |
| `nav` | `nav.c`, `initPowerUps` from `powerup.c` |
| `model`, `keyframe` | `model.c`; `setFaceNormal`, `setFaceNormalUV` and `drawKeyframes` are the second |
| `briefing` | `briefing.c`, `matchPalette`, `typeText` and `playMissionFilms` from `tvi.c` |
| `net`, `lib_50230` | `net.c`, `commit.c`; `allocDosMemory` is the second |

`argCount` and `gameArgv` are the library's `__argc` and `__argv`. `data.py check` lists the declarations that don't fit.
