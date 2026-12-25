Terminal Velocity: data and link
================================

How `GAME.EXE` was put together, and what is missing until ours comes out byte for byte. `docs/TV.md` has the code.

    python decomp/tools/link.py [FILE... | ready]    links with WLINK 10.0a and compares with GAME.EXE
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
`gameY1` 18, `gameY2` 21). Our invented names mostly don't: 394 names in `_BSS`, and 255 of them would need another if each
file had a single batch. More batches, that is the right declarations between, make it fewer.

A file with a `double` declared outside of functions, even `extern` within a `struct`, has its `_BSS` at a multiple of 16
(from 691e4). From `enemy` on nearly all files do, without a `double` there: a header had such an `extern`. `control`, `sky`,
`weapon` and `sound` don't, so they did not include it.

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

`link.py ready` puts in every file whose functions are all the program's: 40 of 55. Missing, for the sake of a function or
two each: `briefing`, `cockpit`, `demo`, `enemy`, `font`, `game`, `ground`, `menu`, `nav`, `net`, `ship`, `tunnel`, `tunnelnav`, `tvi`,
`weapon`. What our files don't define yet is `_BSS`, but for `sky.c` and `mouse.c`; a stand-in has it, and `link.py` says how many bytes.

What differs then, with the program's size, stub and header the same:

- 8 bytes of code, the low bytes of 8 addresses: `mouseWidth` and `mouseHeight` lie in each other's and in `mouseMoveX`'s and `mouseMoveY`'s places. Their
  hashes are 159 and 73, and above 185 is wanted. With `mouseLimitX` and `mouseLimitY` (222, 223) in `mouse.c` and `ship.c` all is right.
- 165 bytes of filling behind strings.
- The order of the fixups, on 9 of 86 pages.

The order of the fixups follows the pieces in which the compiler writes the code: one ends at the first instruction after 172
bytes. For files that are ours as a whole it is the program's, so it checks the borders between files too: when the functions
were moved to the right files, 8 pages more came out right.

What the link showed
--------------------
`match.py` compares the functions that we have. The link also misses those that we don't:

- `commit.c` was 656 bytes short: seven functions that nothing calls (`syncPlayers` and what it uses: how the players found
  each other before a game, and `addToChecksum`). `nextPacket`, `receiveMessage`, `drawCockpitPicture` and `waitIdle` were missing too.
- `addToChecksum` and `checksum` are a file of their own, `crc.c`: there are zeros before 501d0, not the compiler's `lea`.
- `divideError` in `timer.asm` loads `DGROUP`, not 0: the linker leaves a 0 there and a fixup.
- Two strings that nothing uses, "Select key to modify" and "Select button to modify": local variables that are never read.

To do
-----
The `_BSS` of the other files. A name must say first of all what the variable is; of names equally good, the one with the right hash.
`data.py check` lists the declarations that don't fit: what is left are gaps of 4 to 176 bytes behind variables, unused
ones or alignment, and `netGameKind`, a second name of `players[0].game` that `waitForPlayers` needs to match.
