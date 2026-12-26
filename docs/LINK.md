Terminal Velocity: data and link
================================

How `GAME.EXE` was put together, and what is missing until ours comes out byte for byte. `docs/TV.md` has the code.

    python decomp/tools/link.py [FILE... | ready]    links with WLINK 10.0a and compares with GAME.EXE
    python decomp/tools/link.py ready --whole        and the complete file, with what isn't in the sources from your GAME.EXE
    python decomp/tools/data.py FILE... | check      the variables of each object file; what our declarations get wrong
    python decomp/tools/data.py compare FILE.c...    are the variables that a source file defines the program's?

`link.py` makes a stand-in for every object file from your own `GAME.EXE` and puts our compiled files, those named, in
their places. With stand-ins alone the result has the program's size, stub, header, code, data and fixups, and the
library that WLINK takes from Watcom's own files is the game's. Only the order of the fixups differs, on 18 of 86 pages.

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
with `/fpi87`. The code is the same with either.

The first object file, at 10010, is `globals.c` here: a single function that returns 0, and most of the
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
`gameY1` 18, `gameY2` 21). For our invented ones there is a freedom that the original had too: where among a file's
declarations a variable is defined decides its batch. All files but two define their `_BSS` that way, every variable in its
place (`data.py compare`). 20 variables got another name, as good as the one before, because no batch was free for the old one.

What this needed, and what it says about the original:

- Where a file's declarations alone gave too few batches, it now declares its own functions at the head (`enemy`, `font`, `game`,
  `ground`, `mod`, `nav`, `sound`, `tunnel` and others). The original surely had them in headers.
- `rows`, `lightTable`, `voices`, `objectCount` and the matrices' stacks are declared in the files that use them, not in
  `game.h` and `matrix.h`: they come after other names in the files that define them.
- Variables that nothing uses take their places here too: `unusedShip3`, `unusedLetters`, `unusedWeapon1`, `unusedMission`,
  `unusedMenu`, `unusedClip`, `unusedAnim`, `unusedDemo2`, `unusedAnswer`. Their sizes are certain only to the next multiple of 4 or 16.
- `objectSquares` belongs to `ground`, not to `clip`, and has 256 elements; `weapons` has 24, not 23.
- What we called `levelPowerUps`, `levelLightX`, `bossLightX`, `fogColor`, `missionFilm` and so on are fields of `currentLevel`.
- The number of names also decides registers now and then: `turnToTunnelAxes` and `drawGroundWithCeiling` match only with
  certain numbers of names before them.

A file with a `typedef` of a struct that has a `double` in it has its `_BSS` at a multiple of 16 (from 691e4). 18 files must have had
one; `control`, `sky`, `weapon`, `sound` and `ground` cannot have. In the others it can't be told. What the struct was is not known:
`double.h` has one, and the 18 include it.

Two files have no names that would give their order, so it is declared, in `data.txt` (`order`): `link.py` compiles them and then
puts their variables in that order, and says so.

- `matrix.c`. The 15 stacks of the matrices lie in the order 21 22, A B C, X, 11 12, Y, 20, Z, 00 01 02 10 (after `s21`, `sViewA`,
  `sViewX` ...). Our names need 9 batches, and there are only two or three before `pushTurnedMatrix`. Regular names, a prefix and a
  suffix around the same 15 endings, were tried by the ten thousand: the best that read well still need 4.
- `globals.c`. 105 variables whose names are used everywhere, in 51 runs; four or five batches would be natural. The original had at
  least two object files here: arrays whose size is a multiple of 8 come first in a file, and here `currentPalette` and `keys` come
  after `shipForwardZ`.

What cannot come from the source
--------------------------------
Strings are filled up to a multiple of 4 with whatever was in the compiler's memory. That includes what the program before it left
there: `sky.c` compiled alone, after itself or after `path.c` gives three different fillings. Of 1,041 such bytes
behind the 770 strings compared, 701 differ. Nothing reads them. (Some hold `*/` and a line end: the original's comments.)

Which files are in
------------------
All C files with a `_DATA` define it, 28 with `sky.c` and `mouse.c`, and so do the four in assembly: every variable in the
program's order and with its value (`data.py compare`). Everywhere else they are `extern`. Two things to know:

- A variable that nothing uses still takes its place: `unusedShip1`, `powerUpNames`, `podNames`.
- `smallFont` (65f70, 6,144 bytes, the first of `font.c`'s) is a picture of the game's and not in our source. `link.py` takes it from your
  `GAME.EXE` and says so; more of the kind goes into `CONTENT` there.

`link.py ready` puts in every file whose functions are all the program's: 54 of 55. Only `menu` is missing, for `testSamples`.

What differs then: 353 bytes of filling behind strings, and the order of the fixups on one page of 86 (68000), which is the stand-in's for
`menu`. Size, stub, header, every byte of code and all fixups are the same. With `--whole` the filling, DOS/4GW Professional and
`smallFont` come from your `GAME.EXE`, each with its number of bytes; `build/tv/GAME.EXE` is the result, and 376 bytes still differ.

With `menu` too, by naming all the files, `.c` and `.asm`, 55 of 55 are ours: then the fixups of all 86 pages are in the program's order, and 77
bytes of code differ, all in `testSamples`. So when that one matches, nothing else is known to be in the way.

The order of the fixups follows the pieces in which the compiler writes the code: one ends at the first instruction after 172
bytes. For files that are ours as a whole it is the program's, so it checks the borders between files too: when the functions
were moved to the right files, 8 pages more came out right.

The compiler ends a piece when the next instruction could make it longer than 187 bytes, **or when the names of other files'
functions and variables that are used for the first time in it come to 192 bytes** (each its length and 2), or its fixup records
do. So the cuts say how long the original names were, and two of our files had other cuts for that reason alone:

- `voxini`: up to `rollLeftKey` 192 bytes at least, with our names 187. Every one of them is written in VOX.INI itself, but only
  `throtUp` and `throtDown` aren't like the others: the variables are `throttleUpKey` and `throttleDownKey` now.
- `main`: from `svgaFlag` to `initMouse` 191 at most, with our names 204; from `strcmp` to `showTitlePicture` 191 at most, with ours
  224. So what `main` starts had short names. Now they are pairs with those that `endProgram` calls: `initWeapons` and `freeWeapons`,
  `initMatrix`, `initNav`, `initTunnels`, `initPowerUps`, `initShip`, `initCompass`, `initVideo`; also `resetSfx`, `showTitle`,
  `videoStarted`, and `initQuakes` for the one that gets the `.qke` file. They are guesses; only the sums are certain.

- `render3d`: the rule holds for tables in `_DATA` too. In `modelCommands` the first piece ends behind 25 entries, so the first 23 names
  in it have 144 or 145 letters together. That is about 6 each, so the original's were short, and ours are now (`setUV`, `litFace`).
- `game`: from `groundKills` to `playMissionFilms` the names had 10 to 27 letters more than ours, from `levelRunning` to `addPlayers` 8 to 19. Now
  `typeMissionStory`, `showMissionBriefing` and `recordOrPlayDemo`. One cut too late moved the seven behind it.

When a file is new in the link and its page has another order, look for a name of another length, up to several pieces before the place.

To do
-----
The function that isn't the program's yet, `testSamples` (docs/TV.md). `netGameKind` is a second name of `players[0].game` that `waitForPlayers`
needs to match; `data.txt` has it as an `alias`, which `link.py` puts into `net`'s object file when that is ours.
