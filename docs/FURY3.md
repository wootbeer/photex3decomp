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

`python decomp/tools/matchwin.py -v` compiles `src/fury3` and compares the code and the addresses in it with FURY3.EXE:
697 of 794 functions are the same with all addresses, 164,497 bytes. That is with start numbers for each file (below), fillers;
without them it is 568. With more fillers, between the functions (`between.txt`), it is 774, 217,081 bytes: see below; there 36 of the 51 files with C are completely right.
(It was 695 and 775 before `resetEnemy` and `drawTunnel` got a variable more, which moves the numbers of what stands behind them. The fillers were only shifted by it, and will be looked for anew at the end.) 788 are the same at
one point of the three numbers or more, though not all of a file at the same one (`drawNavCode` only alone, with the file's other functions declared).
The other six:

- `steerShip` (right with the fillers since its order was changed), `joystickCalibrate`, `finishMission` and `closeSoundBuffers` are right with another order of `game.h`: some of its variables declared
  before the others. For `steerShip` it is enough that `lowestThrottle` comes before `throttle`. The order in `game.h` is a guess of ours, and the compiler
  decides some ties by it.
- `pushTurnedMatrix` has the terms of its 18 sums in the same order in both programs and in our source, read from the originals. What differs, between one sum and the next and between the two
  programs, is only which two of the three products are added first and which registers they are in, and that hangs on the numbers. At 480 numbers the best here has 6 instructions different, in the editor
  4 at 300, each time in other sums. In Hellbender, at 24 numbers, 25 of 709 differ at best and the products are the same too. So nothing speaks against the wording, but it was never right as a whole.
- `keyFrame` calculates what the program does, with the formula of a Catmull-Rom curve as one writes it, the statements in TV's order, and a variable for the second part's address when the size is added
  up. With `next` declared behind `i` and `m`, and `v` behind `p`, it is right for the first time, in both programs from the one source, at a few numbers only: here at 237+10+246 (none of 288 at random), in the
  editor at 2 of 288. The order was searched for at the numbers where it was nearest, so it is a trial. The signs in the formula are the compiler's: twelve ways to write the first and the last line gave the same code.

Three that were here are right now, with trial wordings: `processNav` with a variable of its own for the last enemy that lives, `worldToView` and `drawSkyStars`
with their variables declared in groups.

The editor's counts are in
FURYEDIT.md.

Run beside the original
-----------------------
Ours, linked with the fillers of `between.txt`, was run beside the original under Wine 9.0 with a virtual screen, without a network. Both
get to the menu, and from there into the demo's level by themselves. `decomp/tools/samerun.py` then runs both the same way and
compares them at every picture (`flipFrame`): the 64,000 bytes of the picture, all enemies, and .data and .bss, which stand at the same
addresses in both. It explains the ways to play. What was run, with the original and with ours:

| Run | Pictures compared |
|---|---|
| the game's three demos and a flight in terran.lvl | 2,773 |
| each of the 24 levels outside, 2,200 pictures flown by the same keys, before some 20 enemies and into up to 6 tunnels each | 54,340 |
| 9 levels with briefing and stories and won; one lost; two with the menu's lines and dialogs | 14,919 |
| three levels in which every kind of enemy gets 41 of the 43 ways to act in turn; two with the codes for cheating | 22,394 |

**No difference** in any picture, any enemy, or how often the clock was asked. In .data and .bss there are three, and none is the
game's: the number of the sound thread, which Windows gives; the C library's addresses of its own functions, which stand 32 bytes further in
ours; and three variables of the C library, 4 bytes further in ours (45FAF4 in the original, 45FAF8 in ours; what makes it so is not found).

- By themselves two runs of the original differ after a moment: a picture moves everything by the time since the last one
  (`timeGetTime`), and `rand` is called for each picture. The game never calls `srand`. With a clock that only counts, the original is the same as
  itself in everything but the thread's number and Windows' handles, and at times, for the first 50 pictures, a piece of .bss with the
  window's state (`active`, `windowChanged` and their neighbours).
- That the test sees something was tried with one number in `steerShip`, C31 instead of C30: the turning speed differs 38 pictures
  after the level's start, the picture 5 later.
  Done a second time from a build of its own: C31 in both places where the turn is set shows in the picture after 58 pictures of `city.lvl`, in
  the enemies after 60. But a limit that is off by one is not seen when nothing comes to stand just there: three comparisons (C31 for
  C30, and -3FFF for -4000 twice, one of them perhaps in code that did not run) went unnoticed. So the test says much for what was played, not for each branch.
- With sound (into a device that plays nothing) the original differs from itself in the sound's variables, as they belong to another
  thread. In ours the same variables differ and no others. So of the sound only the rest of the game was compared, not what it mixes.
- The runs of the table are with the fillers for 756 functions. With those for 770 five levels were run again, 3,549 pictures: no difference. With the 774 only `city.lvl`, 851 pictures: no difference in pictures, enemies and files. Since the wordings of `keyFrame`, `translateMixTable`,
  `displayMapBackground` and `drawPlanetMap` were changed all levels were run again, 20,258 pictures: no difference in them, the enemies and the files (in that build
  `drawSomeStars` had its variables in another order, which was put back). In .bss a piece of the C library
  at 45fa00 differs from picture 121 on, though the original against itself has it the same. The build of the 770 has it too. It is the C library's own: the last result of `atan`, `atan2`, `asin` or `acos` (8 bytes, 45faf8) and a flag (45fb00).
  Ours has the same values 4 bytes further on. By the code only the library's own functions read them (`__cintrindisp1`, `__cintrindisp2`, `__ctrandisp2`), nothing of the game.
  With `keyFrame`, `resetEnemy`, `drawTunnel` and `enemyCorner` as they are now all 27 levels were run again, 20,258 pictures: no difference in pictures, enemies and files, and in the memory only what stands here.
  The same with `lightUp` as it is now. In that run the original's sound thread started first, so it got its memory at other addresses than in ours and in its own run before, and 49 pieces more differed; against the original's run before only the usual ones do. With `drawMapDot` as it is now all 27 levels once more: no difference but the usual.
- 564 of the 792 functions were called. Of the 38 that were still wrong in that build, only `joystickCalibrate` and `randomTunnel`
  were not, and nothing in the game calls these two.
- Run later, with the 770: a new game from the menu, saved with F2 and loaded with F3 while it runs, and the same file loaded from the menu;
  the dialogs of the keys, each key another one, saved, and all put back to the defaults; the line Full Screen and back; and the end of the last level with
  the text of victory and the list of high scores. 4,541 pictures, the original twice and ours: no difference, and the saved game, `ENEMY.SAV`, `ENEMY2.SAV`,
  `SCORE.DAT` and FURY3.INI are the same byte for byte. Seven other ways to play again, 8,462 pictures: no difference.
  Four things were helped along. The file names of the saved game are written into the game's variables, so Windows' dialogs for files were not opened. For the end the first level is
  given the number of the last. The score is set to one that comes into the list. For full screen the game is told that it
  is on Windows 95, as it does nothing on NT, for which it takes Wine; there is no DISPDIB window under Wine, so its switches were run, but nothing was seen of it.
- In these runs one more piece of .bss differs at times, with the original against itself too: probably Windows' numbers of open files, in the C library.
- Not run: films, the network, joysticks.

The compiler is 2.2's, and not the 2.0 that the three libraries below come from: with the second pass of 2.0 (`C2.EXE`) 534 are the same
without start numbers, and none of those that 2.2 leaves different.

What is new for Windows is written too: `window.c` (the window, DISPDIB, WinG, start-up), `sound.c` (waveOut in its thread),
`dialogs.c`, `menu.c`, `joyapi.c`, `pod.c`, `palette.c`, `map.c`, `cockmdl.c`. `joystick.asm` is the same in both programs.
The 17 functions that do nothing are named by their place. Most of the functions that are not the same differ in
registers and order only.

`fixMul`, `fixDiv` and `mulDiv` are inline functions in assembler (`matrix.h`): the arguments go over the stack, then the same
instructions as in Terminal Velocity. They are in some 900 places. A function that is not found can still have the right
source: the compiler's choice between equal ways changes with what else is in the file.

What decides between equal ways (`cmp a,b` or `cmp b,a`, the order of a sum, which register) is where the compiler's records
of the symbols lie in its memory, so how many symbols came before. Tested with small files, and the model fits without an error:

- A symbol takes 60 bytes, but only at its first declaration: a name declared a second time takes none. Between equal ways the order is that of `(address >> 6) & 15`, equals: the later symbol first.
  So it nearly repeats after 17 symbols, and really only after **256**. (Before, 32 was taken for the period, and a function that
  is right at none of 32 numbers for wrong: 18 more are right at one of 256.) The records come in blocks of 256; at each
  new block it moves back by one record. About 151 symbols are the compiler's own.
- What counts: a variable, `extern`, array or `static` 1; a prototype 1, and 1 for each parameter that has a name; a `struct` tag 1,
  its members 0; a `typedef` 1, so `typedef struct { } T` 2; an `enum` 1, and 1 for each constant; a string 1 the first time, a macro 0.
  A function 1, and 1 more without a prototype before it, and 1 for each parameter and local, in whatever block; a `static` in a function 2; an `if` 1, an `else` 1, `||` 1,
  `for`, `while` and `do` 3 each, a label 1, a `switch` with one group of cases 5 and 1 for each further group. `&&`, `?:`, `break`, `return`, a second use of a string 0. A call of a function not declared 1, the first time. Lengths of names and types don't matter.

So a function with the right source can come out the same or not by the number of declarations above it.
`matchwin.py --numbers` compiles everything 32 times, with 0 to 31 declarations more before each file, and counts the functions
that are right at one number or more. `startnumbers.py` tries all 256 for each file and writes the best to `decomp/fury3/numbers.txt`;
`matchwin.py` and `linkwin.py` put that many declarations before the file. **These numbers are fillers, not evidence.** They stand for
what the original's headers had and ours don't, and no single number for all files, nor one for those with the same headers,
explains them better than chance does.

The variables of the functions have a table of their own, which goes on from one function to the next and repeats after 32. So a function
can also hang on how many variables the functions before it have: `groundNormal` was the same at no declaration number, but is at
many with some 7 to 13 more variables before it, in whichever function. `startnumbers.py` tries this as a second number (`47+2` in `numbers.txt`: 47
declarations, and 2 variables in a function that nothing calls and that leaves no code). It is as much a filler as the first. It stands for
variables that the original's functions have and ours don't. With one number for each file, the first
alone gave 668 functions, with the second and the third 692 (693 since `logicAttackRetreat` has variables in its blocks, 694 since three moves in the headers, below).

A third number, after a second `+`, is one of declarations between the last `#include` and the file's own symbols: they part the
symbols of the headers from those of the file, which the first number moves together. It is a filler like the others, and stands for
headers that came after `game.h`, or for globals that the original defined elsewhere. The three act apart from each other. With `startnumbers.py --between` it is tried
where the first two leave functions different. The 256 is only nearly the period for the first and the third: 257 is more like 0,
and some functions are right at a first number between 256 and 1,024 only.

Fillers between the functions of a file, `decomp/fury3/between.txt`, made by `betweennumbers.py`, bring 774 functions right in one build.
Of these 14 came by its `--look` and `--climb`, which search far more: thousands of fillers for a file, and whole sets of them at once. So these 14 say
less than the others that their source is right. What a function sees is the sum of all declarations before it, modulo 256, so `--totals` tries all 256 sums for each wrong
function while those behind keep theirs. That needs no chance, and it says for sure that no sum does (with the variables before it as they are). With it and the new order of the headers `respawnEnemy`, `fireSecondaryWeapon`, `logicFactoryNome`,
`drawMapModels`, `clearMapWindow`, `drawCompassArrow` and `steerShip` became right, and `loadEnemyModels`, `displayMapBackground` and `drawMapDot` wrong.
The 21 that are wrong now: `finishMission`, `copyCockpit`, `loadEnemyModels`, `resetEnemy`, `logicFactory`, `drawBigLetter`, `setWindowSize`, `drawMessage`,
`groundHeight`, `joystickCalibrate`, `keyFrame`, `pushTurnedMatrix`, `drawMapDot`, `drawLine3D`, `closeSoundBuffers`, `addTunnel`, `drawTunnel`, `randomTunnel`,
`drawTunnelExit`, `setCamera` and `createBitmap`. Some of them are right with other fillers, which make others wrong; `drawTunnel` and `addTunnel` were right with the fillers for its old wording.
Only `pushTurnedMatrix` was right at no number and with no order of `game.h`, in the editor neither. The other 20 have been right at some number,
or with another order. In nearly all of the 21 the instructions are the same as the original's but for registers, order and places on the stack.
`finishMission` shows which order it asks for: with `hasSky`, `skyHeight`, `ceilingFlag` and `eyeY` declared so before the others it is right at 6 of 8 numbers, with each of the 23 other orders of the four at none.
Where the four could stand in `game.h` was tried in both programs over all files, at the same random start numbers. Together they were put at 11 places, with `eyeX` and `eyeZ` at 6, and around where `hasSky` stands in five more ways.
`finishMission` is right then at 2 to 8 of 8 numbers, `playLevel` at 6 to 8 (before 1) and `sinkToPlayer` at 5 to 8 (before 2). But `drawObject` falls in both programs from 6 to 2 at most,
`dialogHighScore` from 5 to none and `bounceFlyingPart` from 3 to 1. In the sum over both programs no place is better than today's order (1,003.9 to 1,007.1 functions; today 1,006.2), so the order stayed.
All of these but `dialogHighScore` ask only which of `eyeY` and `skyHeight` counts as first: `briefing.c` and `game.c` want `skyHeight`, `object.c`, `weapon.c` and `sky.c` want `eyeY`.
On which side of a comparison they are written changes nothing. So the two stand some way apart, and the start of the file decides, or the files declare `skyHeight` at different places.

**Wordings that both programs ask for.** The editor's code often decides what Fury3's leaves open, as the two were made from nearly the same source. Tried at the same random
start numbers in both, with the file's other functions only declared:

| | Fury3 before | after | editor before | after |
|---|---|---|---|---|
| `displayMapBackground`: the order of the variables that keep the view, derived from which are in registers | 0 of 192 | 94 | 0 of 192 | 84 |
| `translateMixTable`: the colour in a variable, no pointer | 65 of 192 | 49 | 0 of 192 | 33 |
| `drawPlanetMap`: `z = z + 1 & 255`, and `x` before `p` | 5 of 32 | 5 | 0 of 32 | 4 |
| `resetEnemy`: the kind of the enemy in a variable before the `switch` | 12 of 48 | 12 | 0 of 192 | 143 |
| `drawTunnel`: `tunnelLength - 1` in a variable, and one order of the variables for both (Fury3 has another order since: below) | 6 of 192 | 9 | 0 of 192 | 74 |
| `enemyCorner`: `r` before `v` | 0 of 192 | 9 | 6 of 192 | 16 |
| `lightUp`: the light in a variable, as in Hellbender | 63 of 192 | 87 | 71 of 192 | 89 |

The first two rows and the last four are with the whole file. `drawPlanetMap` in the whole file is right in the editor at 18 of 192, before at none.

What was tried for the rest and gave nothing: for 16 functions of `enemy.c` 84 orders of the variables each, at the same numbers in both programs (none better in both but `enemyCorner`), `logicFlyingDumb` among them, whose common order is still
open; and for some 50 weak functions wordings made by rule: a value in a variable, a counter of its own for each loop, one variable for two or two for one, a variable less, neighbours exchanged. Often any variable
more helps, whatever is in it. That is the count and not the wording, so it was not taken. A function alone, with the others only declared, can mislead: `drawTunnel` is right so at no number.

Hellbender's wordings with a value or an answer in a variable of its own, tried here in the whole file: only that of `lightUp` helps (above; an unused variable helps as much there, so it rests on Hellbender's). `processFlyingPart` with the model in a variable is right at 2 of 48 numbers, without at 46,
so the two games differ there. The unused `turn` of `tunnelAttack` changes nothing for sure (14 and 4 of 192 before, 25 and 2 after) and was not taken. The first lines that most of the enemies' logics have (speed, turn, time between shots), put as
unused values into those that lack one of them, change nothing either, and in `logicFactory` they make it worse. `moveFreely` with the ship's place in `x` and `z`: 7 and 0 of 192 before, 4 and 5 after, and the same with two unused variables.
By rule, the answers of calls, their arguments, conditions and returned values were put into variables in some 110 of the weak functions: what helped, helped with whatever variable.
The text of Hellbender's or Terminal Velocity's function in place of ours was tried for the 135 weak functions where it is another: none is right clearly more often.

A variable of its own for each purpose, or one variable for two, was tried by rule in 265 functions (147 names, both programs), then in the whole file at random orders of the headers. Taken, with how often each is right before and after:

| Function | Change | Before | After |
|---|---|---|---|
| `buildCustomPod` (editor) | the ends of three texts in three variables, not one | 7 of 48 | 21 of 48 |
| `drawJawsLeftRight` (editor) | `z` holds the phase too, as `x` holds the radius | 0 of 32 | 30 of 32 |
| `loadGround` (editor) | `pageY` not in a variable | 4 of 48 | 10 of 48 |
| `processMissile` (Fury3) | a counter of its own for the second loop | 3 of 48 | 8 of 48 |
| `setFaceNormalUV` (both) | `z` declared after `bx` | 5 and 3 of 64 | 25 and 6 of 64 |
| `enemyGunShoots` (Fury3) | `sinA, cosA, sinB, ...` in the order of their use | 4 of 48 | 7 of 48; all instructions there 41 times, not 24 |

What helps in the first four is the number of the variables: two that nothing uses do the same for `buildCustomPod`, one for `processMissile`. So these are natural wordings with the right count, and no more is sure.
In Fury3 `drawJawsLeftRight` and `loadGround` want the variable (26 and 3 of 32 with it, none without): there the two programs differ. `setFaceNormal`, with the same variables, wants the old order (19 of 64, none with the other).
Not taken: a condition asked again that is known already (it helps in Hellbender's compiler; here it made no function right), `playDemo` with Hellbender's three variables (4 of 48, 10 without), and one order for both programs of `enemyGunShoots` or
`computeTunnelSectionPoints` (what helps Fury3 hurts the editor, and the other way round).

Orders of all variables by chance, with a climb from the best, were tried for 113 function and program pairs, and other wordings of the text by rule for 192; the latter gave nothing.
Seven orders were taken, each only for the program it helps. Right of 64 orders of the headers, whole file:

| Function | Program | Before | After | The new order in the other program |
|---|---|---|---|---|
| `drawTunnel` | Fury3 | 7 | 21 | 25 to 0 |
| `logicTargeting` | Fury3 | 1 | 17 | 22 to 0 |
| `aimSecondGun` | Fury3 | 3 | 24 | 35 to 10 |
| `logicLavaMan` | Fury3 | 2 | 12 | 34 to 8 |
| `tunnelAttack` | Fury3 | 3 | 14 | 2 to 0 |
| `coreBoss` | editor | 7 | 18 | 5 to 0 |
| `logicFlying` | editor | 5 | 18 | 27 to 20 |

One order for both was looked for too and not found. The two programs most likely had the same source here, so these orders are weak evidence for the original's: something else that we don't know differs between the two.

`drawCompassArrow`: with the order `oldZ oldX oldZoom oldY oldScaleX oldScaleY oldCenterY oldCenterX at` it is right at one chosen number in the editor, but at none of 192 random ones in either program, so the order was not taken.

`fireSecondaryWeapon`: `cosB` before `sinC` and `sinB` behind it makes Fury3's right at 150 of 192 numbers (4 before), and the editor's at 3 (155 before). Of all 720 orders of the six none is better in the sum, so the order stayed: the two programs want other numbers there, not another wording.

**What is left in those that the fillers do not make right.** The 21 of Fury3 and the 38 of the editor, 46 functions in all, and `fireSecondaryWeapon`, each at the same 192 random sets of the
three numbers, with the whole file: how often it is right, and what differs where it is nearest without being right.

| | Fury3, of 192 | editor, of 192 | what differs |
|---|---|---|---|
| `finishMission` | 0 | - | registers, side of a comparison |
| `copyCockpit` | 2 | - | order of two operands |
| `loadEnemyModels` | 65 | 75 | side of a comparison |
| `logicFactory` | 0 | 29 | side of a comparison |
| `resetEnemy` | 48 | 144 | registers |
| `dropToLegs` | 77 | 94 | side of a comparison |
| `enemyGunShoots` | 4 | 0 | Fury3: registers and order; editor: registers; so one value more goes to the stack (an instruction more, 4 bytes) |
| `enemyShoots` | 10 | 0 | Fury3: registers and order; editor: registers |
| `loadEnemy` | 1 | 0 | Fury3: side of a comparison; editor: sides of two comparisons |
| `logicFlyingDumb` | 71 | 7 | Fury3: registers and order; editor: side of a comparison |
| `respawnEnemy` | 6 | 29 | side of a comparison |
| `fireSecondaryWeapon` | 7 | 140 | Fury3: registers; editor: side of a comparison |
| `drawBigLetter` | 16 | 39 | Fury3: registers, places on the stack; editor: registers and order |
| `setWindowSize` | 23 | 0 | order of two operands |
| `translateMixTable` | 51 | 21 | order of two operands |
| `drawMessage` | 31 | 68 | side of a comparison |
| `groundHeight` | 3 | 0 | Fury3: side of a comparison; editor: registers, side of a comparison, places on the stack |
| `drawFloorSquare` | 3 | 8 | registers |
| `joystickCalibrate` | 0 | - | side of a comparison |
| `keyFrame` | 0 | 0 | Fury3: registers, side of a comparison; editor: registers and order |
| `pushTurnedMatrix` | 0 | 0 | registers, order of the additions |
| `drawMapDot` | 4 | 14 | side of a comparison |
| `displayMapBackground` | 85 | 78 | registers and order |
| `drawCompassArrow` | 1 | 0 | registers |
| `drawPlanetMap` | 35 | 24 | Fury3: registers and order; editor: order of two operands |
| `drawLine3D` | 120 | 13 | registers |
| `subModel` | 0 | 0 | registers and order |
| `wipe` | 0 | 0 | side of a comparison |
| `closeSoundBuffers` | 0 | 0 | registers, side of a comparison |
| `fillBuffer` | 10 | 5 | order of two operands |
| `addTunnel` | 102 | 102 | side of a comparison |
| `drawTunnel` | 10 | 92 | side of a comparison |
| `randomTunnel` | 14 | 5 | side of a comparison |
| `computeTunnelSectionPoints` | 11 | 0 | Fury3: registers and order; editor: registers |
| `drawTunnelObjects` | 2 | 1 | side of a comparison |
| `findTunnelTexture` | 7 | 10 | side of a comparison |
| `hitObstacle` | 9 | 0 | Fury3: side of a comparison; editor: registers; so one value is read again (an instruction more) |
| `drawTunnelExit` | 0 | 0 | Fury3: order of the subtractions; editor: registers, order of the subtractions |
| `setCamera` | 0 | 2 | registers |
| `createBitmap` | 5 | 61 | registers and order |
| `drawCurrentTexture` | - | 36 | registers |
| `makeCityBlock` | - | 0 | order of two operands; solved since, see below |
| `textureGround` | - | 0 | registers, side of a comparison |
| `playModRow` | 1 | 0 | Fury3: side of a comparison; editor: registers |
| `computeModelSize` | 11 | 0 | Fury3: registers and order; editor: registers, side of a comparison, places on the stack |
| `loadSample` | 6 | 0 | Fury3: side of a comparison; editor: registers and order |
| `drawSomeStars` | 4 | 0 | registers and order |

In none of them an instruction is missing at every number, but for two in the editor, `enemyGunShoots` and `hitObstacle`. There another choice of registers makes one value more go to the stack, or be read twice.
Both are right in Fury3 from the same text. So nothing here says that a function does something else than ours. In this test ten are never right in either program that has them: `finishMission`, `joystickCalibrate`, `keyFrame`,
`pushTurnedMatrix`, `subModel`, `wipe`, `closeSoundBuffers`, `drawTunnelExit`, and of the editor's own `makeCityBlock` and `textureGround`; `drawCompassArrow` is at 1.

**Six of these ten can be right with other headers, so their wording can stand.** Nothing in the function was changed for these, only the order of declarations before it:

| | what makes it right |
|---|---|
| `finishMission` | random orders of `game.h`: 4 of 512. Or `skyHeight` further from `eyeY` and `hasSky` from `ceilingFlag`: with 4 to 10 or 21 to 25 declarations more in the first place and 5 to 7 or 15 to 25 in the second; with none in the second never |
| `joystickCalibrate` | the stick's variables together as in Terminal Velocity, `joystickX, joystickY, joystickThrottle, joystickButtons, xStickMin, xStickMax, yStickMin, yStickMax`: 15 of 256 start numbers. At random orders 0 of 384 |
| `keyFrame` | random orders: 4 of 640 in the editor, 0 of 640 in Fury3 (nearest 6 instructions) |
| `wipe` | random orders: 2 of 512 and 0 of 640 in Fury3, 0 of 640 in the editor (nearest 1) |
| `drawTunnelExit` | random orders: 1 of 512 and 1 of 640 in Fury3, 0 of 640 in the editor (nearest 3) |
| `closeSoundBuffers` | a few declarations less between `GlobalFree` and `MessageBox` in Windows' headers: with `NOWINMESSAGES`, `NOMETAFILE`, `NOSCROLL` or `NOTEXTMETRIC` and `STRICT` the registers are right at 1 to 5 of 26 numbers. Tried on the file's first two functions only |

Still right at none: `pushTurnedMatrix` (nearest 6 and 2 instructions, the order of the additions), `subModel` (4 and 11) and `textureGround` (6), `pushTurnedMatrix` and `subModel` at 4,100 random orders in each program, `textureGround` at 2,600. Each of the original's instructions is in its place, with its registers, at more than one order in a hundred,
and at many orders nothing is missing or too much. So no single instruction speaks against their wording; only all of them together were never right.
But the nearest is the same in every 1,500 orders and comes about as often (`pushTurnedMatrix` 6 at 23 and 24 of them, `subModel` 4 at 5 and 6 in Fury3), so more orders of this kind will hardly find anything. The next thing to look at is which instructions are left at these nearest orders.

**`makeCityBlock` was a question of wording.** Two of its 182 instructions were in place at none of 500 orders: `mov bl, [esi+ecx+M]` and `lea edx, [esi+ecx]`, where ours had `ecx` before `esi`. The order of the two follows which counter was declared first.
With the loop at the end over `dz` and `dx`, which are free by then, in place of `i` and `j`, the function is right at 33 of 1,500 orders, against none of 2,600 before. `dx, dz` or `i, dx` do as well, new variables of their own don't. Taken: `dz` and `dx`, a guess among three.
So `nearer.py --orders` now lists the original's instructions that are in place at under 1% of the orders: such a list asks for another wording, an empty one for another order.
48 random orders of each C file in both programs, too few to prove anything, give such a list for 16 more functions. All of them are right in one of the programs at some number, from the same text, so none of the lists says that a wording is wrong.

**`volatile` is none.** The sound's thread runs `feedWaveOut` and what it calls, beside the game. Each variable of `sound.c`, `mod.c` and `sfx.c`, and `quitFlag`, `soundFlag`, `musicFlag`, `soundVolume`, `musicVolume`, `stereoFlag`, `soundThreadHandle` and `programActive`, was made `volatile`,
one at a time, in every file that names it, in both programs, against the same declaration without it (8 numbers each). None makes any function right that was not. 20 make functions wrong that are right without: `voices` the three mixers, `playSFX`, `playSFXPan` and `fadeMusic`,
`quitFlag` `musicThread` itself, `musicFlag` `filmMenu`, `modSamples` and `modPatterns` `killMod`, the buffers' sizes `readSoundSettings`. For those the program shows that they were not `volatile`; for the others both come out the same.
Random orders also give `copyCockpit` 13 of 512, `setCamera` in Fury3 6 of 384 and the editor's `setWindowSize` 1 of 384, which had 2, 0 and 0 of 192. The others that are at 0 of 192 in one program stay at 0 of 384.
What is left at the nearest orders of `pushTurnedMatrix` and `subModel` was looked at one by one (1,200 orders in each program). Each sum is a tie of its own: which of two registers takes the first product, and with that the order of the additions. Seven to thirteen such ties
are open in each function, each right at 5 to 25 in 100 orders, and none of them excludes another. Together that is less than one in 10,000, so that no order was found says nothing against the wording. In Terminal Velocity `pushTurnedMatrix` is the same with its variables in a plain order too, `r00, r10, r20, r01, ...`; here that order changes nothing.

`enemyGunShoots` in the editor always had `sinB` and `cosB` in each other's registers: right at 0 of 160 orders. With the two bodies and the two places first and then `cosA, cosB, cosC, sinA, sinB, sinC` it is right at 2 of 160, and in Fury3 at 13 instead of 5. Taken in both.

A trial with the file's other functions left empty is quicker, but only a sieve. `enemyGunShoots` was right at 25 of 240 orders so and at 3 of 160 in the whole file. Of five functions for which other declarations looked better so at 24 tries, it held in the whole file for one, the editor's `createTunnelShape`.

Such a random order is no finding about the original's header. `nearer.py --orders N` makes this test.

What it does not give is a better header. Judged over all files that name these variables: `ceilingFlag` further back brings 0.3 functions in both programs together, too little to say anything. `skyHeight` before the weapons
makes `sinkToPlayer` and `playLevel` right at 16 and 14 of 16 numbers (2 and 3 before), but `drawObject`, `bounceFlyingPart` and `drawSkyAt` at none (14, 5, 5): 477.8 against 479.0. The stick's variables together take `dialogHighScore`
from 22 of 32 to none: 278 to 279 against 281. All variables of `globals.c` in Terminal Velocity's groups, with those that nothing uses, 562 to 563 functions on average against 566, and 651 at each file's best number against 655;
one order by chance has 560 and 652. Windows' headers with `STRICT`, `NOSCROLL`, `NOMETAFILE`, `NOWH`, `NOLANGUAGE` or `NODRAWTEXT`: 286 to 289 against 289.1. So nothing of this was taken.

`eyeY` and `skyHeight` are the ring. `finishMission` reads `hasSky`, `skyHeight`, `ceilingFlag`, `eyeY` in this order; ours reads the same circle from another place: 32 to 33 declarations before the file go once round it, and at 2 of 32 numbers
it begins with `hasSky`. The registers follow a second count, which has the variables of the functions in it, so both have to fit at once, and with today's distances they never do.
Turned so far that the circle begins between the two, one file wants `eyeY` first and another `skyHeight`, from one header. This is why no place for `skyHeight` suits all.

A share says nothing for a function that is never right, and long ones seldom are. So wordings were judged by the average number of instructions that differ (its logarithm), in both programs together. What that gave:

- `drawMapDot`: the first product of the second sum in a variable, `t = fixMul(dx, sinH)`. On average about 25 instructions differ without it and 10 with it, in both programs, and it is right at 4 and 14 of 192, before at none.
  An unused variable changes nothing. Terminal Velocity's function stays the same with it. Taken.
- `moveFreely` with `ship.heading + 0x4000` in a variable is right at 2 and 10 of 72, before at 2 and none. But Terminal Velocity's is then no longer the same, so it was not taken.
- For the sums in `pushTurnedMatrix`, `drawTunnelExit`, `keyFrame` and `groundHeight` single products in variables, `+=`, one sum for all: all worse than as they are, most of them much. That speaks for these sums.
- 27 more of the weakest functions were tried in the same way by rule: calls, brackets and halves of sums in variables, a sum in two statements, neighbours exchanged, other orders. Nothing clearly better but by the order of variables or by any
  variable more: `computeModelSize`, `sortObjects`, `drawMapModels`. So these too look like the numbers and not the wording.
- Types: in 28 weak functions of the files for Windows, sound, joystick, `.pod` and pictures each `int` once as `unsigned`, `long`, `unsigned long` and `short`, at 8 numbers. None is better. So what helped in Hellbender's switch, a width kept as `LONG`, gives nothing here.
- Windows' headers: with `STRICT`, with and without `windowsx.h`, and with those of Visual C++ 4.1 (those of 2.0 lack things the source uses): 150 to 152 functions of the files for Windows in Fury3, 135 to 137 in the editor. No difference that says anything.
  `closeSoundBuffers` needs the counter before `GlobalFree` and that before `MessageBox`. In some 4,900 tries with these headers, and with `game.h` as it is, that never came; what stands between the two functions in the headers decides it.
- Hellbender's and Terminal Velocity's text for the rest of `tunnel.c`, for `tunnelnav.c`, `view.c` and `weapon.c`: none better.

**Why one source is right in one program and weak in the other.** The records of a function's variables lie behind each other, and their places count modulo 16. Where that begins anew inside a function, another variable comes first.
`fireSecondaryWeapon` has the plain order `sinA, cosA, sinB, cosB, sinC, cosC`. Turned in a ring, the same order gives Fury3's code at 1, 1, 2, 36, 0 and 0 of 48 numbers, and the editor's at 34, 34, 36, 7, 4 and 33.
So the two programs show two states of one source, and the editor's is the frequent one. Nothing between the headers needs to differ but how much was declared before. The two orders of `game.h` say the same: Fury3's globals in the editor's order, and the editor's in Fury3's,
give 563.0 instead of 563.6 functions and 442.0 instead of 442.2. `eyeY` and `skyHeight` are such a case too (above).

- By the same rules 30 more, among them the ten that were never right: nothing but orders of variables, any variable more (`missionBriefing`, 7 of 24 with it, before none), and one single product out of three like sums
  (`drawSomeStars` `fixMul(x, m00)`, `drawTunnelExit` `fixMul(a.y, m7)`: a third to a half fewer instructions that differ in each program). For these two nobody would write only the one so, and it was tried at 24 numbers only, so they were not taken. With `volatile` the sound's variables were not tried: the difference in `closeSoundBuffers` is in Windows' headers.

The final search, not run yet
-----------------------------
It comes last, when the wording is final, as every change of a file makes its fillers void. It finds fillers and no evidence. The aim is that each file has all its functions right in one build.

- **Files.** Fury3 16 of 51: `briefing`, `cockpit`, `game`, `ground`, `joyconf`, `keyframe`, `matrix`, `navtarg`, `sound`, `tunnelnav`, `view`, `window` with one or two wrong functions, `enemy`, `font`, `render3d`, `tunnel` with two or more that are hard.
  The editor 17 of 49: `editor`, `enemy`, `font`, `ground`, `keyframe`, `matrix`, `mod`, `model`, `navtarg`, `render3d`, `sfx`, `sky`, `sound`, `tunnel`, `tunnelnav`, `view`, `window`.
- **What is new against the searches before.** Fillers before and between the functions are not enough: of the functions above some are right only with other distances inside `game.h`. So each file also gets an order of its own for the lists of `game.h`
  (a number for the dice, in the file `decomp/GAME/orders.txt`, empty so far). `matchwin.py` puts the file's lists in that order before it compiles, and so do all tools that compile with it, `linkwin.py` and `betweennumbers.py` too. `nearer.py --orders` tells the number of each hit, with the start numbers for `numbers.txt`. `sound.c` needs one of the macros above, or declarations left out of Windows' headers.
- **Step 1, for each wrong function:** random orders with a random start each, as `nearer.py --orders` does. Keep those at which it is right. The rates above are 0.2 to 3 in 100, so 100 to 1,000 tries for one hit.
- **Step 2, for each order kept:** all 256 numbers before the file's first function. That says which functions are right at any number. Go on only if all are; if the best order lacks one or two, go back to step 1 with these.
- **Step 3:** `betweennumbers.py --fewest`, then `--totals` and `--climb`, at that order.
- **Success** is a file with all functions the same in one build, all addresses included; for the program `linkwin.py` with the same `.text`. A file that gets no further than now keeps what it has.
- **Pieces.** One piece is one file with 512 orders from one number for the dice, or 10 orders through step 2: 1 to 10 minutes. Each writes its hits to a list, and the next begins with the next number, so it can stop at any time, and files can go to several helpers.
- **Time.** Measured with 4 processes while other work ran (load 10): 256 whole files compiled and compared take 20 s for `joyconf`, 23 `briefing`, 27 `tunnel`, 31 `render3d`, 35 `enemy`, 38 `window`, 63 the editor's `editor`. So a hit costs half a minute to
  four minutes in step 1 and half a minute to one in step 2. For the files with one wrong function, if one order in three to ten suits the others too, that is 5 to 45 minutes each. For the ten or so with several, one to three hours each. This part is a guess, as is the total: about a day for both programs.
- **Not to be expected:** `matrix` (`pushTurnedMatrix`), `render3d` in both, and `editor`, as long as one of their functions is right at no order at all. 6,000 orders more for each of the four functions take 10 to 25 minutes and should come first.

What stands between the functions
---------------------------------
Several functions of one file ask for numbers that contradict each other, so ours has other symbols between them than the original. This was looked for in the wording, and not found:

- For each function the 256 sums at which it is right were counted in 24 files. No weights for the kinds of symbols (-6 to 6 each) bring the functions of a file together better than numbers at random between them do.
- Functions that TV or Hellbender has at a place and Fury3 lacks (the linker may have left them out): 144, each with its count of symbols put in at its place. They save no fillers; the same count elsewhere, or another count there, does as well.
- One or two symbols more or fewer where a wording with the same code would give them (nested `if`s for `&&`, an `else`): no better than at places where none does.
- Trial wordings, not taken: an `else` before the block in `outsideWalls`; nested `if`s in `drawBrightText`; one order of the declarations for `drawSkyStars`, `drawSomeStars` and `drawAllStars`, which are copies.
  With one order all three are right at one sum for 17 of 35 orders, with an order of its own for each in 40 of 100 cases, so that is no evidence. One order for eleven functions of `enemy.c` brings no more together either.

`betweennumbers.py --fewest` finds the fewest fillers for the same functions, without chance: 129 lines in place of 145 for the 774 (it was run for 7 files here).
How much such a match says was tested on functions that are the same, each changed in one place and put through the same search:

| Changed | The same at once | Only with fillers | Never |
|---|---|---|---|
| what it does (a comparison, a number) | 0 | 0 | 15 |
| the order of two statements | 2 | 0 | 14 |
| the order of the operands | 15 | 1 | 0 |
| the order of the declarations | 11 | 3 | 2 |

So such a match speaks for the statements and their order, but hardly for the order of declarations and operands.

With all three taken at random, a function that is the same at none of some hundred points and always has the same difference is written
wrongly; one whose difference changes and is small now and then is a matter of these numbers. That showed what was wrong in:

- `AppInit`: its parameters are `(self, previous, show, command)`, and in `__try` it reads the screen's address into a variable. A read
  of memory inside `__try` keeps the compiler from holding globals in registers.
- `playSFX`: `voice = 11` and then `voices[voice]`, and the order of the assignments. The numbers go through the variable, or the compiler
  would sort the stores.
- `drawGroundTile`: `x &= 255` and `z &= 255` come before the scale, as in its sisters. `showStatus`: `if (levelNumber < levelCount - 1)`
  with both texts in branches. `readJoystick`: `x = y = throttle = 0`. `playMission`: `missionCount > missionNumber`.
- `drawMapModels`: a counter for each of its three loops.

The order of `game.h` counts too. Of the globals that a function names, the places relative to each other decide, and ours is a guess:
the variables' order in the program is that of a hash, not of a header. See "What the functions ask of the order" below. Tested by moving one variable alone: the code changes and
repeats after 32 places. Most pairs of variables have no effect in either order: of 2,103 pairs tried, 32 make a function right more often and 75
less often. Those that help are taken over where no other function lost by it: `viewRight` after `viewBottom` (`drawFrame` is right only so), `levelCount`
before `levelNumber` (`playMission`), `joystickActive` before the joystick's place. It is still a guess. With other orders `finishMission` and `closeSoundBuffers` come out the same,
so their source is right though they count as different here. `dialogControlOptions` shows one piece of the order: the
least value of the joystick's axes is declared before the greatest. Whether this is also behind each `cmp [enemyCount],reg` against its
mirror is open in general, but it needs no other type, `volatile` or macro: `findMissileTarget` is the same with a plain `int enemyCount`,
once its variables are declared and set as in Hellbender, and `drawFloorSquare`, with the same difference at `tunnelSquareCount`, once its
variables stand in another order. A header's order that suits all functions isn't found. Whole orders, each at 12 numbers alike for all
files: ours has 556 functions the same on average, with the order of Terminal Velocity's names 555, Hellbender's 558, by file and first use
555 to 557, by the alphabet 550 to 552. One order differs from number to number by more than that, so none is better. Swapping names until more
fit would only be another filler.

**What the functions ask of the order.** Which of two globals comes first between equal ways is `(address >> 6) & 15` of their records, so it hangs on the
distance between their declarations and on the file's start, and nearly repeats after 17. An order asked for by one file is therefore
only one up to a turn of the circle, and two files, or the two programs, can't contradict each other by asking for opposite pairs. Only two functions of one file can.

Each file was compiled with 192 random orders of all variables, alike for all its functions. Of the functions that are right at 12 or more of them none (683 in Fury3, 563 in the editor) has a pair
that always stands one way round: they say nothing about the order. Only functions that are seldom right do. For these, right orders were looked for, and in each the two variables of a pair were exchanged and nothing else;
as a control, two others that the function does not need:

| Function | Pairs that have to stand so, right after the exchange | Control |
|---|---|---|
| `steerShip`, Fury3 | `lowestThrottle` before `throttle` 0 of 190, `joystickY` before `throttle` 6, before `ycenter` 3 of 192 | 71 to 74 |
| `steerShip`, editor | the same three: 2, 4 of 174, 0 | 88 |
| `setWindowSize`, Fury3 | `centerX` before `scaleX` 0, `centerY` before `scaleY` 0 | 106 |
| `setWindowSize`, editor | the same two: 3 of 10, 0 | 103 |
| `respawnEnemy`, Fury3 | `enemyCount` and `spawnType` before `enemyTypeCount` 0, `levelEnemyCount` before `enemyCount` 0 | 115 |
| `logicFactoryNome`, Fury3 | `enemyCount` before `enemyTypeCount` 0, before `enemies` 4 | 61 |
| `logicFactory`, Fury3 | `levelEnemyCount` before `enemyCount` 0 | 35 |
| `drawMapModels`, Fury3 | `enemyCount` before `enemyTypes` 1, before `powerUpCount` 0; `tunnelCount` before `powerUpCount` 0 | 62 |

The two programs ask for the same in `steerShip` and `setWindowSize`. In the editor's `respawnEnemy` the pair is mostly the other way round, which is another turn of the circle.
Three moves in the headers follow, judged by the mean of 24 random start numbers alike for all files, without fillers: `centerX` and `centerY` before `scaleX` (in `matrix.h`, which `game.h` includes first, so moving
their second declaration in `game.h` does nothing), `lowestThrottle` before `shield`, and `enemyCount` in the place of `showQuickHelpFlag`, 564.00 to 564.62.
(There it is declared behind `enemyTypeCount`, but far enough that it counts as before it, by the turn.) The gain is that of `setWindowSize` (0 to 4 of 24) and
`fireSmartBomb` (8 to 15). It is small, and other places do as well, so the places are no finding, only the pairs. At number 0 the count stays at 560. With these, the start numbers bring 694 (693), and the fillers between functions 774 (770).
In the editor the first two change nothing in the mean (444.46), and `enemyCount` moved loses five functions with the fillers, so there it stays where it was.
The places that help Hellbender (`gameTime`, `lookPitch` and `lookHeading`; docs/HELLBENDER.md) do not help here: 563.88 and 563.79, and in the editor 444.46 and 444.33.

No order suits everything, as some functions of one file are right only at starts that have none in common, whatever else is before them (starts modulo 17, 48 or 64 fillers each):

- `font.c`: `initGraphics` 0 to 7, `drawLetterEdge` 0 to 2 and 11 to 16, `drawBigLetter` 3, `setWindowSize` 5 to 11. Starts 1, 3, 5 and 7 give 40 of 42, none more.
- `enemy.c` with the old order: `resetEnemy` 3 to 6, `logicFactoryNome` 6 and 7, `logicFactory` 11, `respawnEnemy` 13 to 16, 0 and 1.
- `tunnel.c`: `randomTunnel` 4 to 13, `drawTunnel` 0, 1 and 14 to 16. `game.c`: `drawMessage` 11 to 15, `playLevel` 2 to 6.

So either the order of these variables is still wrong too, or something between the functions is missing, or they are worded differently. Which one, this does not tell. `keyFrame` and `groundHeight` name one global each, so no order can
help them. `keyFrame`, `createBitmap`, `pushTurnedMatrix`, `closeSoundBuffers` and `joystickCalibrate` came right at none of up to 1,600 orders tried this time, each with the file's other functions left empty,
though the last two did before with other orders (above). That way is not the same as in the whole file. In `logicFactory` the pair is not sure: in one right order found another way the records lay otherwise. The orders of the prototypes and of the structs were not looked into.

A header for each module instead of one `game.h` does no better. Each at 17 start numbers alike for all files, functions the same on average: `game.h` as it is
561; one header in the order of the definitions 558; the variables in the program's order 556; a header for each module, every file with all of them 565, with only those it needs 563 or 560,
by the alphabet 561, its own first 561 or last 557; each file with `extern`s of its own 562. Random orders give 555 to 559. The best is 4 functions of 794 better,
which is less than one start number differs from the next, so `game.h` stays, and the order of headers says nothing about names either.

**The share of the numbers at which a function is right** says more than whether there is one. With a variable that is missing it is 0 or
1 in 100; with it, often 1 in 3. But variables that nothing uses can raise it too, even in `drawObstruction`, which has none, so what counts
is a variable with a use. Found this way:

- Loops have counters of their own, and blocks variables of their own: `logicAttackRetreat` (2 of 192 before, 22 now; in the editor 32 and 41), `createWindowsPalette`, `loadEnemy`, `dialogCustomizeKeyboard`,
  `dialogCustomizeJoystick`, `drawSectionWalls`.
- A value has a name: `tmp` in `wallNormal` and `computeTunnelSectionPoints`, as in Hellbender (27 of 120 numbers with it, 0 without),
  `z` in `drawTunnelObjects`, `p = name` in `openPodFile`.
- Or it has none: `computeModelSize` had a second name for its parameter too many. In `logicFactory` the kind and the number are one variable.
- The variables' order alone: `drawSkyStars`, `drawFloorSquare`, `drawTunnelExit`. It decides much where they go to the stack, and little elsewhere.
  These orders were found by search; others may do as well.

Six functions have variables that nothing uses, marked `a guess` in the source: there the code only shows that there were more.

Inside a file the numbers do say something: where two neighbours are right at different numbers, something between them is missing.
In `clip.c` that was where its ten variables are defined: before the first function that uses them, not at the top, and all of its 14
functions are right at one number. A variable that holds what we had written into a call does the same for `showLoadingBar`.

Loops that fill or copy become `rep stos` and `rep movs` by themselves, so such code doesn't show a `memset`. The order of
the locals, and in which block they stand, changes the code; so do `a[i]` or a pointer that runs along, one variable used
twice or two, `x = 0; if (c) x = 1;` or `if (c) x = 1; else x = 0;`.

All functions that are not the same with one number for each file, 102 here and 115 in the editor, were tried with their variables in the blocks that use them.
Most do not change, or are right less often: `copyCockpitDouble` and `loadMission` at none instead of 24 of 96. Others are better in one of the
two programs and worse in the other (`logicFlying`, `drawMapSquares`), and were left. Only `logicAttackRetreat` here and `insertNavPoint` and `catalogPod` in the
editor were changed. None of the functions that are wrong with all fillers comes out right so.

A difference in registers alone can still be a wrong source. Three functions of the maps lacked `case 26`, which only the table after the
code shows, and `selectSaveGameSlot` had its list 16 lines too high, which looked like `sub edi` for `lea ebx`. So first compare
what is computed, then try the order of the locals.

Seen in the code: equal calls at the ends of branches are joined from the call on; `case`s with equal `return`s are not;
`p++` stands as the last statement of the loop, not in the `for`; `char` is signed.

What the code shows:

- **Linked incrementally.** The code starts with a table of 792 jumps, one for each function that isn't `static` (two are), and calls go through
  it. Each function starts at 16 bytes and has about a quarter of its size free after it, filled with CC. So where
  each of the 792 begins and ends is certain. The match has to give this table and this room too.
- The functions are separate for the linker (`/Gy`), and optimised.
- From 450602 on it is the run-time library, not in the table of jumps.
- 402ef0-406fd7 is one block of assembly, the texture mappers: `src/fury3/texmap.asm`, assembled with **MASM 6.11** every byte is
  the same, and so it is in F!Zone's editor (401090). 12 of its 18 functions are Terminal Velocity's, not changed. Written anew:
  `lineShaded`, `lineFlat`, `lineDepthFlat`, and `drawSpan`, which C can call. `lineMasked` and `lineMixed` draw with
  the light 0 through `lineMaskedPerspective`; the lines with 32 pixels between two divisions are gone.
- Where the object files begin doesn't show in the code, but the data shows it; see below.

**Orders of declarations.** For the functions that were right too rarely, a fixed set of natural orders was tried (by first use, by name, by type, counters first or last, like
names together), in Fury3 and in the editor, and one was taken where it is right more often in both together: in `coreBoss`, `respawnEnemy`, `logicCNome`, `logicAttackRetreat`, `tunnelAttack`,
`enemyGunShoots`, `turnGunTo`, `logicTargeting`, `loadModel`, `drawLetterEdge`, `initGraphics`, `loadLevelMixTable`, `placeObjects`, `sinkToPlayer` and `levelDebriefing`. They are wordings
found by trying. Without fillers one function less is right then, with a number for each file one more.

The files and the link
----------------------
`decomp/fury3/objects.txt` has the object files in their order, and for each border if it is proven or guessed. What
proves a border:

- `.data` has, file by file, the variables with a value in the order of their definition, then the strings in the order of
  the functions that use them.
- The variables without a value lie in `.bss` file by file in the reverse order of the link; inside a file in the order of
  a hash of the name (`h = h * 4 + (h >> 7) + c`, the last 10 bits). So a name can be tested by its place, a little.
  Those that are `static` come first, by the same hash (for those inside a function a serial number is part of the name); an unused
  one keeps its room. A variable of 5 to 8 bytes begins at a multiple of 8, a longer one at 16.
- After each piece there is room for the next incremental link, about a fifth in the data and a quarter in the code. This
  gives the size of the arrays: 1,025 demo records, 2,500 vertices, 90 sections of a tunnel.

A file without data of its own has no such proof; there the division is Terminal Velocity's. The names are ours.

`python decomp/tools/linkwin.py` links `src/fury3` with LINK 2.55 (`/subsystem:windows /incremental:yes`, no debug
information; with `/map` or an object file in OMF it silently links without the room) and compares the program with FURY3.EXE:

With `python decomp/tools/betweennumbers.py --with linkwin fury3` `.text` has the same length, and all functions are at their place. All 267 variables of `.data` and all 382 of `.bss` are at their place, and the imports, too.
The table is of the link with one number for each file. Since it was made these numbers have changed, and `.text` is 112 bytes shorter with them, by other functions:

| | Ours | |
|---|---|---|
| The file | 644,608 bytes | 512 shorter, by `.text` |
| `.text` | 80 bytes shorter | 11 functions have another room than in the program and move what follows: `hitObstacle` 64 less, `loadEnemy`, `placeObjects`, `groundHeight`, `processNav`, `fillCombo`, `AppCommand` 16 less, `logicFactory`, `drawCeilingSquare`, `drawLetterEdge` 16 more, `pushMatrixToward` 32 more. But for `processNav` all have the right size at another number. The table of jumps has the same 792, in the same order |
| `.data` | the same | every one of the 40,736 bytes, addresses included |
| `.bss` | the same | all 382 variables that the code names are at their place |
| `.rdata` | the same size | 4 of 865 bytes differ, addresses in code that has moved, in two tables of `__try`. Each object file has its floating point numbers there, each once, in the order in which the source first has them (HELLBENDER.md), so all of these have the right size, value and order |
| `.rsrc` | the same, but for the times in it | 179,950 bytes, **taken from your own FURY3.EXE** for the time of the link, not made from the source |
| `.idata` | the same | every one of the 4,228 bytes |
| `.reloc` | 11 bytes longer | follows the code |

What the tool does itself, because our names are not the original's, and says so when it runs:

- It puts the variables of 24 files in the program's order after compiling.
- The table of jumps is in the order of the linker's hash of the functions' names. The tool gives each function's symbol an ending that
  brings it to its place, and adds 520 symbols that mean nothing: the original's table had grown to 1,041 places, probably by being linked
  again and again, ours would have 886.

- It gives LINK.EXE Microsoft's `qsort` (`winsort.py`, `qsort.c`), where it doesn't run on Windows. The linker sorts the imports by the name of
  the DLL alone, so the order inside a DLL is what `qsort` makes of equals, and Wine's makes something else. With Microsoft's way
  to divide, all 160 are in the program's order.

The small font is taken from FURY3.EXE too.

**The import libraries are of two ages.** An import carries a hint, the function's number in the DLL that the library was made from. The
program's hints are those of Visual C++ **2.0** for all 141 functions of KERNEL32, USER32 and GDI32, and those of 2.2 for all 19 of WINMM and
comdlg32. `linkwin.py` takes the three libraries from 2.0 (`vc20/`, or `VC20_DIR`). Each age brings its own empty entry for the end of the
list, so there are two of them, and `.idata` is the same byte for byte. In F!Zone's editor all five are 2.0's.

What the exact places showed:

- 24 variables that nothing uses, `unused...`, and two in `.data`. Their number is certain only where nothing else fits; their sizes to the next multiple of 4 or 16.
- `vertices` has 2,500 elements, `powerUpModels` 100, `partModels` 5, as in Terminal Velocity; its `mouseQueue` is still there, unused.
- Eight variables of `menu.c` are `static`. `planetNames` begins with the first planet: `planetNames[planet - 1]`.
- `explosionPictures` is an array of two structs of 32 bytes, with the name at 8, as in `GROUNDTEXTURE`. The editor's variables show it, and that
  `faceClippedTop` has 32 vertices, not 64; the 1,024 bytes after it here must be another variable.

The original's names
--------------------
The table of jumps is sorted by a hash of the functions' original names, over 1,041 places. So where a function's jump stands says to
about 1 in 100 where its name must have its hash. `python decomp/tools/names.py` computes for each of our names how likely it is the
original's; `names.py FUNCTION NAME...` tests other names. Of our first 792 names about 72 were right.

One in 100 names fits by chance, so a hit in a long list of tries proves nothing. Whole groups do. We tried 24,219 names for 767 functions, and
one computation over all of them learned how many are right and which words the authors used. It finds 178 names with over 90% and 282
with over 70%; with the table shuffled, three times, 0 and 0 to 1. `decomp/names.new` lists the 208 that we took and 54 that fit
but say less than ours. What the authors did:

- a small first letter, and the direction last, `Bot` for bottom: `drawBeamTop`, `drawCrystalLeft`, `drawTwistedBeamBot`
- no `logic` before the bosses, `coreBoss`, `cityBoss`, `canyonBoss`, nor before `tunnelAttack`, and `leftClip`, `rightClip`: from a second pass with the settled names as
  fixed points. Of 5,730 tries for 528 names 26 fit with over 50%; with the places exchanged, three times, none with over 30%
- `dialogX` for the procedure of a dialog: `dialogAbout`, `dialogGraphicsOptions`, `dialogCalibrateThrotMin`
- the names of Microsoft's samples for the window: `AppInit`, `AppWndProc`, `AppPaint`, `AppCommand`, `AppExit`
- `init` and `kill`, `load` and `save`, `new` and `process`: `initTunnel`, `killTunnel`, `saveGround`, `newLaser`, `processLaser`
- short names: `error`, `mission`, and `restoreGame` for the menu's item. The function that reads the saved game isn't `restoreGame` by its
  place, so it has a name of ours, `restoreSave`
- `loadEnemy`, not `loadEnemies`; `SFX` and `Sample` for sounds

A third pass made its lists from the words and patterns of the names with evidence: 208,704 names for 477 functions that were still open.
Of them it finds 37 with over 70% and 82 with over 50%; with the places exchanged, five times, none and 0 to 2. By hand we tried 5,668 more for 111
functions. 39 of these fit over 100 times better than by chance, but 13 to 30 do with the places exchanged, so there a name counts only if it was among the first tries
or has a partner. We took 81 names (`decomp/names.new`, with their numbers and those we left out). Now 362 of our 792 names fit, 286 before. A name chosen
because it fits proves less than the figure of `names.py` for it: we expect about 55 of the 76 new ones to be right. What they show:

- `topClip` and `botClip` were exchanged in our sources: `scaleY` is negative, so y > z is the top of the picture
- more groups: `initEarthQuake`, `killEarthQuake`, `loadEarthQuake`, `saveEarthQuake` (all empty here); `initKeyBuffer`, `bufferKey`, `bufferScan`; `displayMap`,
  `drawMapDot`, `drawMapBlip`, `clearMapWindow`, `computeMapSize`; `initAVI`, `killAVI`; `initListBox`, `readListBoxItem`
- the commands of a model have short names without a verb: `badType`, `color`, `jump`, `keyFrame`

Terminal Velocity gave a test of its own. Its link cuts the code by the length of the names. With `closeCockpit` `main` had too long ones,
and with `initStick` and `killStick`, found from FURY3.EXE, it fits again; with `badType` the commands were too long, and with `color` they fit.

Terminal Velocity still links byte for byte with these names, and its 86 pages of addresses to correct are in their order, which depends on names.
That agrees, but is weak: the same names dealt out at random break only 2 of the pages.

Later the steps of functions that have the same name in two games were laid side by side: where Terminal Velocity or Hellbender calls something of another name at the same step,
that name was tried on Fury3's jumps, 463 in all. `initCockpit`, for what we called `loadCockpitModels`, has the only place left for that name, and `initStick`, for `findJoystickCalls`, fits 203 times better than by chance;
it stands behind `killStick` everywhere, and Terminal Velocity's `main` calls it at that step. A third, `setFaceLight` for `facesCamera`, fits by chance only: the function sets nothing.
For 24 empty or short functions, `freeObjects` and `initObjects` among them, 3,107 names were tried: 17 fit, 12 to 13 do by chance, so none was taken. `freeObjects` keeps its name, though the original's must have its hash at 412 to 415 and ours is at 285.

The names of variables leave a trace too: the compiler writes a file's variables without a value in the order of another hash of
their names, over 1,024 places (`h = h * 4 + (h >> 7) + c`, in 361 of 361 neighbours of our object files). About one in five of our names
fits as the original's. The places are known to 20 to 600 of 1,024 only, so single names can't be tested. One group could: the six pointers to
WinG's functions are `lpfnWinGBitBlt` and so on. File by file the same computation finds little: 3 of 350 variables over 80% and 8 over 60%, with
the places exchanged 0 and 1; in the editor 0 and 4 of 311, exchanged 1 and 2. The best are `eyeX`, `eyeY`, `eyeZ` together and `faceClippedLeft`, `leftCorners`
in `clip.c`, where `faceClippedTop` fits better than our `faceClippedBottom` did. It is too weak to look for names with.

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
