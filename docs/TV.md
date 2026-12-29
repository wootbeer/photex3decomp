Terminal Velocity
=================

The target
----------
`GAME.EXE` 1.2 from the CD, 624,695 bytes, SHA-1 `69f51c805d2c80ae1d1fdc4c7a6b08dda879fa38`. The same CD has the
shareware 1.2 (`SHAREWAR/TV`, SHA-1 `8546c1e3b1b24def7e859e8c4729083f3b002014`): almost the same code, a second
check on the function map and on where the object files begin. `TV.EXE` (16-bit Watcom) is separate from it.

It is an LE program, module name `vox`, bound to DOS/4GW Professional. Code at 10000 (307,315 bytes), data at 60000
(37,347 bytes from the file, 754,848 in memory), entry 51648. No debug information.

The compiler
------------
**Watcom C/C++ 10.0a**, 32-bit, September 1994 (the libraries and the compiler agree):

- Of the 282 functions from 50000 on, 263 are in its CLIB3S, MATH387S, EMU387 and CSTRTX3S, byte for byte: 43,521
  bytes, start-up code and heap too. The pre-release, "10.0 Limited Availability", has 31,142. The other 19 are
  the game's own (`writePcx` and those before it) or a few bytes long.
- 10.0b has not been tried. Nothing seen so far asks for it.

The options: `/4s /oatx /oe=16 /fpi /fp3`, but `/oe=20` for `enemy.c`, `font.c`, `game.c` and `title.c`, `/oe=22` for `tunnel.c` and `/oe=17` for `sound.c` (their first line says so).

- Not `/on`: it turns every division by a constant into a multiplication; the game does so for powers of two only.
- `/oe`, the size of the functions copied into their callers: 16 is too little for `sound.c`, 18 too much for `net.c`; `game.c` and `title.c` need 18 and 20 at least, `tunnel.c` 21, and nothing in them tells 20 from 22.
- The names count: where the compiler puts variables on the stack can change with the name of a function or a variable, even
  with one from another function. The same source always gives the same code. So a function that differs only in the places
  on the stack may need nothing but other names of its variables, and a change of names has to be compared like any other.
- The order of the functions in a file: what a function calls last can lie right behind it, without a jump, wherever it was
  defined. A lone `ret` there is an empty function.
- Other processors (`/3s`, `/5s`) and `/fp5` clearly don't fit.

`/fpi`, the compiler's default, and `/fpi87` give the same code; the program has the library that goes with `/fpi` (`docs/LINK.md`).

What the code shows of the options:

- Arguments on the stack, the caller cleans up, ebx/esi/edi/ebp kept: the stack calling convention (`-4s`).
- Optimised: `strcpy`, `strlen` and `strchr` inline, variables kept in registers, loops turned round.
- Functions and some loops start at 16 bytes, filled with `lea eax, [eax+0]`, `mov edx, edx`.
- No stack checks.
- A call that is the last thing in a function becomes a jump, and no jump at all if the function called is the next one. So
  `updateWeaponStuff` runs on into `processSpark`, and `initLightTables`, `initStars` and `drawCompassOnly` into empty functions. Such functions can
  only match with their neighbours in the same file, in the same order.
- A loop over a table by `p[i]`, where `p` is a local that holds its address, compares with the table's end; `p++` keeps `i`.
- `while (i < n) { ...; i++; }` has the padding before the `i++`; a `for` does not.
- `top + i * 16` written in a loop loads its start after the loop's test; a variable of its own that runs along, before it.
- For a loop over a whole picture: the count in a local first (`n = screenWidth * screenHeight`), then `to[i] = t[to[i]]`.
- A fixed address read twice needs a local pointer to it.
- In `a != b` the order decides which one is loaded. So does a new variable (`x = x0 & 255`) in place of the parameter.
- Where the game has a copy of a function and ours calls it, `/oe` of that file is too small.
- Variables of an inner block get registers and stack places of their own in each block; one variable used by two loops keeps its place.
- A parameter copied to a local (`left = x`) can decide which one gets the register.
- `q = &to[i]; *q = colorMap[*q];` is other code than `to[i] = colorMap[to[i]]`.
- A 16-bit compare (`cmp ax, si`) is one of two `unsigned short` variables; a value used right in the comparison makes it 32 bits.
- A `static` function that is copied everywhere is still in the object file. Where the game has none, it was a block or a macro.
- An ebx that is saved and never used, or a global not kept in ebx over a call: the function called is in assembler and changes ebx.
  It needs `#pragma aux (clobbers)`. `getTime`, `readJoystick`, `setPalette` and the video modes are some.
- `(float)dx * (float)dx` with an `int dx` takes no place on the stack, a `float` local always does.
- `y = 32; f(x, y); y = 48;` gives other registers than the constants in the calls, though the constants are still in the code.
- The terms of a sum are worked out in the order they are written.
- `float` variables that never leave the floating-point registers have places on the stack all the same. Unused places in the
  frame mean separate `float` variables.
- `v[i].x` in a loop keeps `v` in memory and loads a pointer of its own that runs along; `v->x; v++` does not.
- A product written out twice (`sinC * sinA * sinB`) gives `fst; fmul`, one in a variable `fstp; fld`.
- The order of a run of `a = 0; b = 0;` decides the registers of the constants.
- A `ret` alone at 16 bytes behind a function is an empty function of the source: `emptySoundWave`, `emptyDogfight` and
  `emptyBenchmark` are such, and nothing calls them. Their names are ours.
- A variable that is there already can serve for a passing value: in `typeText` `c` is the character and the time step.
- `*(table + (z << 8) + x)` and `table[(z << 8) + x]` give other registers, and so does the order in `fixMul(a, b)`.
- A call of `memcpy` where Watcom would copy in place: the file has `#pragma function(memcpy);`.
- `y = s->radiusY1;` through a variable that is there already and has another use later can put registers right.
- Of the variables on the stack the last one declared mostly lies lowest. The compiler sorts them by size with a shell sort that
  does not keep the order of equals (gaps g/2 + 1, g/2, by turns), so one more or fewer value on the stack moves the others.
  Variables that are never used, or only ever constants, do not count.
- Natural orders of the declarations are worth trying first: `sinP, cosP, sinB, cosB, sinH, cosH`, a matrix by rows or columns.
- `if (c) x = 1; else x = 0;` and `x = c != 0;` are the same `setne` with other registers.
- A value in a variable of its own just before it is passed or stored (`color = tintColors[n]; f(p, color);`) can put order,
  registers and stack right.
- Only registers differ, and nothing helps: look at what each one holds. In `volcanoLogic` it was a mistake of ours.
- The same lines again and again are mostly a small function of the same file, copied in place: call it. Eight blocks of
  `keepShipInTunnel` were `tunnelCollision`. The order of the small function's variables then decides the caller's stack.
- A loop that runs once (`for (j = 0; j < 1; j++)`, in `processFireBall`) leaves nothing but other registers. Visual C++ keeps it.
- The order of assignments that do not depend on each other counts as much as that of the declarations.
- `return a < b;` and `if (a < b) return 1; return 0;` use other places on the stack.
- An index that several branches use is worked out before the `if` by the compiler itself: write it inside each branch.
- How a small function copied in place is worded counts for its callers, even where it makes no difference by itself (`squareNumber`).
- `drawGroundWithCeiling` and `turnToTunnelAxes` come out in two ways, by what earlier programs left in memory: the compiler reads
  something there it never wrote. Names count too: with `mouth` for `opening` in `checkTunnelMouths` `turnToTunnelAxes` comes out the other way. Of 741 functions these are the only two (every file compiled 24 times, with other values in all
  of the compiler's memory). So `match.py` compiles `ground.c` and `tunnelnav.c` each in a DOS of its own, with nothing before them.
  The match of `drawGroundWithCeiling` rests on that choice: behind `nav.c` it is the same too, behind `game.c`, `menu.c`, `tunnel.c`
  and `weapon.c` it differs. Which files do that changes with any other line of `ground.c` or of the file before it, so it has been turned
  over twice by changes elsewhere. With the compiler's memory filled in 20 ways, zeros among them, the source gives the game's
  code in 18. More names in front of the function don't cure that.
- **A value by way of a variable of its own** (`x = ship.x; shot.at.x = x;`) leaves the instructions as they are, but it is one more
  thing for the compiler to give a register, and that moves the others, even far from it. It settled `setWindowSize`, `respawnEnemy`,
  `playDemo`, `fireStraight`, `newPlayerLaser` and `flyShip`. Which values had one can't be told: mostly several choices give the same code.
- A constant by way of a variable (`height = 24; y -= height; f(y + 9);`) isn't folded into the next expression: `sub esi, 24`
  and `[esi + 9]` instead of `[esi - 15]`.
- The order of the declarations is worth a real search, by the ten thousand, with one variable to a line: `moveShipOutOfTunnel` came out
  with a natural one, `drawTunnelExit` only with some where `oldX`, `oldY` and `oldZ` stand between the matrix's. That order says
  nothing about the original.
- `do { ... } while (0)` keeps its statements together, like a function copied in place, and leaves no function behind
  (`DIVIDE` in `title.c`).
- `n = z << 8; n += x;` is other code than `n = (z << 8) + x`.
- Code for leaving a loop that lies around the code for going on is a `break`, with the rest behind the loop.
- An address worked out alike in several cases of a switch is worked out once, before it: write it in each case.
- One variable more or fewer is what most often settles stack places: `e = edge - d;` for `edge -= d;`, a pointer of its own for
  the last use, a second `d2` in another branch.
- Globals set first and then clamped (`mouseX = mouseEventX; if (mouseX > ...)`), without locals.
- A global through a local (`n = goalBearing; f(n);`) gives `mov eax, [x]; push eax`.

Wordings found by trying
------------------------
These match, are correct C and do the same as the game's, but the wording was found by trying and is odd in places (a copy that
does nothing, an address in an `int`, a variable that serves for several things). It says nothing about the original. Each has a comment.

| Function | File | What is odd |
|---|---|---|
| `newFireBall` | `weapon` | one value handed through four variables, twice |
| `briefEnemy` | `briefing` | an address kept in an `int` |
| `drawMessage` | `game` | a height by way of a variable, a copy that does nothing |
| `playLevel` | `game` | `before = last; last = before;` |
| `showPlayerRankings` | `net` | one value handed through up to nine variables; it settles `swapInts` behind it as well |
| `readTunnel` | `tunnel` | nothing but which variables stand in the inner block |
| `loadNav` | `nav` | the address of an enemy worked out in steps |
| `processNav` | `nav` | the same, and `i`, `k` and `d` serve for several things |
| `logicAttackRetreat` | `enemy` | `ahead = shipForwardZ; ahead *= 8;` for one of the three sums only |

`loadTunnelList`, `drawNavCode`, `groundHeight` and `drawFilmPicture` were open for as long and came out with a natural wording. What
helped was not more tries but other shapes: variables in the inner block, an address written out instead of a pointer, a variable of its
own for what is worked out (`oddX`, `fromRight`, `red` and `green`), and the wording that Fury3's source has.

The last one
------------
`testSamples` (`menu`) was the last, after some 55,000 wordings, and the wording was never the trouble. The game's loop has the constants 0
written out where our code kept a 0 in `ebx`. Tracing the compiler itself (gdb on WCC386.EXE, stopped where it hands out the registers) showed
why: a constant of an inner loop whose value is already in a register for the outer loop counts as worth any price, so it takes whatever
register is free, and `ebx` was free. So in the original something in that loop had to change `ebx`: `initKeyBuffer`, the only call in it. It
is in assembler, and saves `esi` and `edi` but not `ebx`, just as `getKey` and the others with `#pragma aux (clobbers)` do. With that line
in `menu.c` it matches with many wordings. `sound.c` didn't have the line (its `songMenu` needs that), nor does it use any other of those functions.

What it teaches: when a register is free in our code and not in the game's, look first at what the called functions are said to change.

Object files
------------
`main` and `mod` meet without a gap: the constant at 1fb70 is where the code of a file begins, so `mod.c` is a file too.

WLINK fills up to the next object file with zeros, the compiler with `lea` and `mov`. That shows where the object files of the
program begin; `objects.txt` has them, 55 before the library, by the names of our source files. The CD and shareware versions agree.
A border at which nothing had to be filled is not seen, but the code can show it: `createJumpPointModel` ends with a `ret`, which the
compiler would have left out before the lone `ret` of `processEarthQuake`. So that is in the next file, `initpow.c`. In a file
the functions stand in the program's order, but for a few that the compiler puts elsewhere (`playMission`, `drawSkyTexture`). A file
can begin with a constant or a switch table (`commit.c`), and `sound.c` goes up to `endOfStartMusic`. The strings of each lie in
the data segment in the same order as the code.

The gaps between strings hold left-overs of other strings ("p", "Mexp1.raw"): whatever was in the compiler's
buffer. A byte match has to give those too; the same compiler with the same source should.

Assembly
--------
Some of it isn't C: `texmap` (42fa0-49870, the texture mappers), and parts of `timer`, `video`, `tunnel_draw`,
`mouse` and others that use ports and interrupts. Some of the code changes itself.

Names
-----
`writeVoxIni` writes each setting to VOX.INI under a line with its variables' names, so 57 globals have their
original names. The level files have comments of the kind too (`;NewHit`, `!NewAtakRet`, `#New2ndweapon`,
`;New story stuff`).

Files
-----
A `.POD` is a count, an 80-byte title, then for each file 32 bytes of name, the size and the offset.

A level (`LEVELS\*.LVL`) is text: a number, then the names of its files, in order: briefing text, ground heights
(`.raw`), ground textures (`.clr`), palette (`.act`), texture list (`.tex`), `.qke`, power-ups (`.pup`), animated
textures (`.ani`), tunnels (`.tdf`), sky, sky palette, enemies (`.def`), navigation (`.nav`), music (`.mod`),
fog table (`.fog`), light table (`.lte`); then light directions and the story's cinematics.

## The assembler files

`timer.asm`, `video.asm`, `joystick.asm` and `texmap.asm` were written in assembler: 55 functions and 3 interrupt handlers, 29,513
bytes. The assembler was **Microsoft's MASM 6.11** (`ml /c /Cp`): `python decomp/tools/matchasm.py` assembles the files with it and
every byte is the program's. Two others write some instructions otherwise:

| | The game, MASM 6.11 | Turbo Assembler 4.1 | Watcom's WASM 10.0a |
|---|---|---|---|
| `xor al, al` | `32 c0` | `32 c0` | `30 c0` |
| `mov ds, ax` | `66 8e d8` | `8e d8` | `8e d8` |
| `pushf` | `66 9c` | `9c` | |
| `cmp ax, 4fh` | `66 83 f8 4f` | `66 3d 4f 00` | |

- `divideError` catches the overflow of an `idiv`: it steps over the instruction and returns the largest number instead.
- `timerInterrupt` runs the sound (`soundTick`) on a stack of its own; every 16th tick goes to the BIOS.
- The `line...` functions of `texmap.asm` draw one line of a polygon each. The perspective is right at every 16th pixel (32nd in
  those with 32 in the name) and straight between. `render3d.c` puts the right one in `lineFunction`; `drawSpan` jumps to it.
- `lineDepthShaded` is used by nothing.
