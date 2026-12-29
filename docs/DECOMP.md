Decomp
======

Needs Python 3 and `pip install capstone`. Copy the installed games to `gamefiles/tv` (the folder with GAME.EXE),
`gamefiles/fury3` (FURY3.EXE), `gamefiles/furyedit` (F!Zone, FURYEDIT.EXE) and `gamefiles/hellbender` (HELLBEND.EXE),
or set `TV_DIR`, `FURY3_DIR`, `FURYEDIT_DIR` and `HELLBENDER_DIR` to them.

```
python decomp/tools/photex.py tv check         # is it a version we know?
python decomp/tools/photex.py tv funcs         # every function -> decomp/tv/functions.txt
python decomp/tools/photex.py tv list          # annotated disassembly -> build/tv.lst
python decomp/tools/photex.py tv list 32d20    # one function
python decomp/tools/photex.py tv strings       # the strings and who uses them
python decomp/tools/photex.py pod FILE DIR     # unpack a .POD
```

The same with `fury3`, `hellbender` and `furyedit` (F!Zone's editor). For the Windows programs `res` prints the menus and dialogs.

Matching
--------
Needs DOSBox, and Watcom C/C++ 10.0a in `watcom` (the folder with BIN, BINB, H and LIB386), or `WATCOM_DIR` set to it.

```
python decomp/tools/match.py                    # compile src/tv, compare every function with GAME.EXE
python decomp/tools/match.py src/tv/weapon.c -v  # one file; -v shows where a function begins to differ
```

`python decomp/tools/matchwin.py [fury3|furyedit|hellbender] [-v]` compiles `src/fury3` (for Hellbender `src/hellbender`, then `src/fury3`, then
`src/tv`) with Visual C++ 2.2 (in `vc22`: BIN and INCLUDE
of its MSVC20; Wine outside Windows; for
Hellbender Visual C++ 4.1 in `vc41`) and compares the functions and the addresses in them with that program; `--names` adds the names that follow to its `symbols.txt`. `--numbers` counts the functions that are the
same at one or more of 32 starts of the symbols' numbers (docs/FURY3.md says why). `libnames.py` names the library's functions.

`python decomp/tools/linkwin.py` links Fury3 with Visual C++ 2.2's linker and compares the whole program with FURY3.EXE;
`linkwin.py furyedit` and `linkwin.py hellbender` do the same with the other two (docs/FURYEDIT.md, docs/HELLBENDER.md).
All of these and `link.py` stop if one name of ours stands for two variables of the program: two files that define it with different lengths or
where the program has different addresses, one name at two addresses in `symbols.txt`, a variable without room at its address. The linkers say nothing to that,
and the program then goes wrong only when it runs.
`classtables.py` compares the message maps and tables of virtual functions of Hellbender's classes.
`lacking.py` lists what of the program a function of ours lacks at every start number, so where its wording is wrong, and tries its declarations in other orders;
`textorder.py` writes a function in other ways that mean the same (cases, branches, statements, tests asked again) and says which come nearer;
`startnumbers.py` finds the start numbers of the files, `decomp/fury3/numbers.txt` (docs/FURY3.md says what they are);
`betweennumbers.py` finds fillers between the functions of a file too, `decomp/GAME/between.txt`, and runs the other tools with them (`--with`);
`nearer.py GAME[,GAME] FILE.c FUNCTION` says which of several wordings of a function is nearest to the original, for one that is never quite the same:
every wording in its whole file at the same random start numbers, measured by the mean of log(1 + differing instructions) over the games together, beside a control with
one unused variable. It compares with a commit (`--base`), with a text in the place of another (`--try OLD NEW`) and with wordings by rule (`--rules`). `-t` leaves registers and places on the stack out and shows the original's code beside ours.
`--orders N` tries N random orders of the headers' variables instead: a function that is right at some has the right wording. `decomp/GAME/orders.txt` can give a file such an order for all tools;
`twins.py` lists the functions of never.txt whose twin is right in another game; `hlp.py` prints the games' help files, for names;
`constants.py` tests the borders of the files by their floating point numbers;
`names.py` says how likely each of Fury3's function names is the original's, and tests others.
`varnames.py` does that for Hellbender's variables. `frames.py [hellbender|fury3|furyedit]` compares the frames of the functions, with the list in
HELLBEND.EXE or from the code of the other two, and `meaning.py [hellbender|fury3|furyedit]` looks for real errors in functions that are not
the same yet (docs/HELLBENDER.md).

`expressions.py [hellbender|fury3|furyedit] [-v] [-l] [-n N] [FILE ...] [FUNCTION ...]` compares what these functions do as expressions:
it follows registers, the stack and the floating point unit through the program's code and through ours, and says which stores, calls with their arguments,
comparisons, switches and results only one of them has. `decomp/GAME/expressions.txt` is its list (`-l`). It sees a wrong operand, a wrong constant or
border, `<` for `<=`, signed for unsigned, a store too many, arguments that are exchanged, a value read again instead of kept, and how a
sum of floating point numbers is grouped. It does not see in which order things happen or which way leads to them (`paths.py` follows
the ways one by one, `meaning.py` looks where jumps go), which variable on the stack a call gets the address of, whether a number is read
as float or double, nor what a loop does with a variable after its first round. A difference is a place to look at, not an error: of a value that
comes from one of several places it knows only the places. Only C files.

`python decomp/tools/matchasm.py` assembles `src/*/*.asm` with Microsoft's MASM 6.11 (in `masm`: ML.EXE, ML.ERR, DOSXNT.EXE and
DOSXNT.386, unpacked with the DECOMP.EXE of its disks) and compares every byte.

`python decomp/tools/link.py` links Terminal Velocity with WLINK, with stand-ins from your own GAME.EXE for the files that are not
ready, and compares the whole program; `docs/LINK.md` has how it was put together and what is missing.

"same" means the same bytes, and every address in them that of the right function, variable or constant. A name like
`sub_1e500` or `D_7cfe8` is a thing without a name yet, by its address.


| File | What |
|---|---|
| `decomp/GAME/symbols.txt` | Names by address, written by hand |
| `src/tv/*.asm` | What was written in assembler; `python decomp/tools/matchasm.py` checks it |
| `decomp/names.txt` | Why things have the names they have, and how sure that is |
| `decomp/GAME/functions.txt` | The function map, made by `funcs` |
| `decomp/tv/objects.txt`, `decomp/fury3/objects.txt` | The object files, written by hand |
| `decomp/pairs.txt` | The same function in the three games, made by `python decomp/tools/pair.py` |
| `decomp/furyedit/pairs.txt` | The same function in Fury3 and F!Zone's editor, made by it too |
| `decomp/tools/res.py` | Reader for menus and dialogs |
| `decomp/tools/le.py`, `pe.py` | Readers for the DOS and the Windows programs |
| `src/tv/` | The C, by object file |
| `decomp/tools/omf.py` | Reader for object files and libraries |
| `decomp/tools/codemap.py` | Finds functions, switch tables, object files |

How far to trust `pairs.txt`: with half of the shared strings hidden, of the functions those strings pair it found 57 of
81 between Fury3 and Terminal Velocity, none wrong; 26 of 80 between Fury3 and Hellbender, 2 wrong; and 19 of 52
between Terminal Velocity and Hellbender, 1 wrong. The rest it left out. (Measured before it
used names too; now two functions with the same name in symbols.txt are a pair, and with different ones never.) The three
comparisons contradict each other for two functions, which are left without their Hellbender one.
