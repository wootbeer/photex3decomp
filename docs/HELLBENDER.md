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
- `direct3d.cpp`, `netplay.cpp`, `dplaydll.cpp` and `dplayobj.cpp` have `/Ob1` instead of `/Ob2`: their small functions are called, not put
  in place. In all four many functions come out right that way that do not otherwise. `matchwin.py` has them in `FILE_OPTIONS`.
- Whether `/Zi` or `/Z7` was given is open: it changes no code.
- The program was linked with `/debug /debugtype:cv`: it still has a debug directory with the path of its `.pdb` file, and with it a list
  of the frames of 3,799 functions (FPO): the bytes of locals and parameters, and the registers saved. `python decomp/tools/frames.py`
  compares ours with it. Of 2,129 functions 2,106 have the same frame. A wrong one means a real error: a parameter or a local too
  many or missing. The count of parameters agrees everywhere now, with those that nothing reads. FURY3.EXE has no such list.

The source
----------
`src/hellbender` has the files of Hellbender's own, 61 in C, 3 in assembler and the rest in C++; what it lacks still comes from
`src/fury3` and `src/tv`. `python decomp/tools/matchwin.py hellbender -v` lists what is the same: 1,962 of the 2,378 functions
have the same code (342,351 bytes), 1,960 with all addresses. The program has 2,363 of them, so 401 are not the same yet. The
other 15 of the source are pieces without a name (`$E303` and so on) that set up the C++ files' own objects at the start; they have no
known place in the program.
The numbers are older than the last changes of the source, which cost more there than they show; they are looked for anew at the end.
Without the start numbers of `numbers.txt` it is 1,800 (297,730 bytes), 1,797 with all addresses. The rest is
written too, but only nearly the same.
With more fillers, between the functions (`between.txt`), it is 2,000 (358,135 bytes), 1,998 with all addresses. That is a count of its
own: `docs/FURY3.md` tells what such a match says, much for the statements, little for the order of declarations and operands.
The search was cut short: it stops at the first tries that help. `betweenwrong.txt` has the 365 functions with an address that are not the same there either.

Between equal ways the compiler decides by the running numbers of the symbols, so a declaration more or less moves some functions in
or out; in C++ files every declaration in the precompiled header does. Functions *after* one in the file count for it too, and so
does the order of declarations.
`numbers.txt` has a start number for each file (made by `startnumbers.py`): **fillers, not evidence.** One number for all files does
not exist.

There are three such numbers, and they work apart: the symbols before the file (repeating after 256), the symbols between
`game.h`'s and the file's own (256 too), and the variables of the functions before (32). `numbers.txt` can hold all three.
So a function that is the same at no start number need not be written wrong: `fillPictureHoles` is the same at about one in ten of
random triples, but at none without the second number. Trying random triples tells the two cases apart. About 1,150 triples were
tried for each C file. Of the functions there with an address of their own 42 are left that are the same at none (118
at first). `never.txt` lists them, with what differs. At their best 32 of the 42 lack no instruction and have none too many, 4 are still worded wrong somewhere and the table tells what is left of each.

What these functions do was also compared as expressions: every store, call, argument and comparison written out in terms of parameters
and variables. That found errors that had passed for a choice of registers, among them that `fitCurve` had the weights of two points
swapped, `steerShip` did not stop the bank when a mission is finished, `initStick` took the number of buttons for the most
buttons, `drawSectionWalls` forgot the second triangle's distance, `readCourse` kept one number for another, `drawShipStatus` drew a line
to 250 instead of 50, and `giveWeapon` gave nothing for number 10. The comparison
(`expressions.py`, list in `expressions.txt`) does not see which variable on the stack is handed over by its address.

`meaning.py` follows the jumps path by path (list in `paths.txt`), and found what the first can't see: `playLevel` asked for no network game
where the program asks for one when the pause ends, `processNav` loaded the music file though the CD's music is off, `openSoundDevice`
stopped at a block without a header instead of passing over it, and `drawCockpit` and `lookAround` drew on after a look to the side.
All are corrected; no other difference in meaning is known now.

`trymeaning.py` goes the other way and tries the functions out: an interpreter goes through both codes with the same made-up numbers in
memory and compares what they leave there, what they call and with what. No code of the program is run by the machine. Where no
numbers lead behind a question, `-f` gives the same question of the run the other answer in both codes, or the same number to a `switch`, and
goes on. Of the 397 functions that are not the same, meaning.py followed 328 whole; of the other 69 all but 11 were tried on every branch;
in those 11 what differs was read by hand. As a second check the instructions of the 58 were compared without registers and order. No
difference in behaviour is known now. `paths.txt` has the state of each. That is no proof: of 79 errors put into right functions on
purpose, 6 seconds each, trying alone noticed 63. Nearly all of the 16 it passed over were real changes (a packet's length in one case of a
`switch`, a turned question, a "<" for a "<="), 12 of them in functions where it had not yet come behind every branch. In 547 functions with
the same code turned questions gave no false alarm, the numbers alone 2, from code addresses left on the stack.

It works for Fury3 and its editor too (`trymeaning.py fury3`, `furyedit`). Of the 117 functions there that were not the same (at f42126e) 115 did
the same in all that was tried. The other two are no errors: `setFaceNormalUV` adds its three products in another order, so the last digits differ,
and in `editLineTimed` two questions stand the other way round, so turning them does not turn the same one. In 687 functions with the same code
there were 3 false alarms: `fileSize` (a function of the C library with another name), `dialogGraphicsOptions` (its own static variables) and
`askPilot` (the empty text).

The order in which floating point numbers are added was compared by itself, as a tree of sums for each value stored, where the code goes
straight on. `fitCurve` adds in the program's order everywhere, also in the `curveSpeeds` put in place there. Eight other functions of ours
add in another: `logicTargeting`, `coreBoss`, `cityBoss`, `sortObjects`, `joinMatrices`, `vectorFromEnemy`, `vectorToEnemy` and `vectorFromBody`.
Each of them is right at some start number, so it is the compiler that chooses the order, by the symbols' numbers. The last digit of what
they work out can differ from the program's in a build where they are not the same.

Our program was also run beside the original (`hellrun.py`, which tells how). Both start under Wine 9, drawing in software at 320 by 200,
without the network. They get the same clock and the same keys, and are held at every picture. All variables are compared by name,
1,291 of them with 3.6 million bytes, and the picture and all enemies. All 26 levels were played:

| Way | Pictures | Functions called |
|---|---|---|
| flown with random keys and all weapons, 1,000 pictures a level | 26,364 | 754 |
| every kind of enemy with 50 ways to act in turn | 13,364 | 768 |
| the menu and the options' dialog | 13,364 | 805 |
| the cheats' codes and the developers' keys | 14,269 | 787 |
| without the full shield, until the ship is lost, and again | 45,265 | 764 |
| to the end of each level | 7,289 | 741 |
| with the story: texts, the flight down to the ship, what comes after a level | 16,738 | 726 |
| at 320 by 400 and at 640 by 480 | 5,564 each | |
| flown with sound and music | 8,164 | |
| saving a game and going back to it, 23 levels | 10,872 | 826 |

These on some levels only: saving by the menu, and going back from the title; four demos recorded, and played with the game's `demo1` (8,550
pictures); the options' pages with other settings, the default ones and Cancel (3 levels); full screen (3); six films, 1.5 seconds of each;
without the depth buffer (8); without the sky's picture, perspective and with coarse textures; the makers' flags; the mouse switched
on, but not moved.

The files that the two write were compared too. The settings and the demos are the same byte by byte. A saved game differs in six numbers
of its head (seven once): what was on the stack behind the ends of its texts. The registry is not written to. Of the sound the names, channels,
places and volumes of all that is asked for are the same (6,799 in 26 levels), and so is what `fillBuffer` mixes, in mono, stereo and ProLogic.
For that one block is mixed at each picture, not when Windows has played one, so when `feedWaveOut` is called was not compared.

At the end nothing differed that comes from the source. Two things did on the way:

- `newFlyingPart` chooses one of 4 models by `rand() * 4 / RAND_MAX`, which is 4 if `rand` gives its highest number. The program then reads an
  empty place behind them and draws nothing. Our `partModels` had only 4 places, and the little ship of the map was drawn instead. It has 6 now:
  that is the room the program keeps, and `partModelNames` has as many.
- In our linked program variables of some files lay on top of others: a fault of `linkwin.py`, not of the source.

What still differs: the folder's name, the numbers and addresses Windows gives, and what nobody has set. `shownFaces` and `shipMatrix` keep some of
what was on the stack. The original has four mistakes of that kind. `logicBoomAndZoom` and `logicChamberGuard2` steer by what
is left on the stack while the enemy turns away. `steerEnemy` looks for the ground ahead with the speed `world` before it is worked out; it showed only when
enemies got other ways to act (`l:hoth2`), and with zeros there both games are the same through `l:hoth2` and `l:roid4`, 900 pictures each.
`drawCavernMap` reads before the start of `cavernMap` near its edge. The test puts zeros there or leaves those points out.
As a test of the test the original beside itself was the same, and with one weapon's speed 1 higher in ours the shots, the enemies' lights and the
picture differed from the second level's 7th picture on.

**The game with others** was run too, with two players (`netrun.py`, which tells how): the original twice, beside ours twice, and ours as the
host with the original as the guest and the other way round. Hellbender has DirectPlay in itself, and offers a connection for each service whose
DLL is in its folder `system`: "WinSock TCP" and "WinSock IPX" (`DPWSOCK.DLL`), "Modem" (`DPSERIAL.DLL`), "Internet (TCP/IP)" (`DPSOCKET.DLL`), and
what `dpspinfo.txt` names. The game's own DLLs load under Wine 9, but two programs on one machine do not come together, tried by a small program of
our own with nothing but the loopback device:

| Service | What happens |
|---|---|
| WinSock TCP | the guest finds the game, but both want UDP port 5750, so opening it fails: it needs two addresses |
| WinSock IPX | there is no IPX: opening fails |
| Modem | offers "Dial a New Number", and opening fails without a modem |
| Internet | the host opens a game; the guest is asked for the address in a dialog; not tried further |

So a service of ours, `netrun.c`, stands in their place, and hands the messages on in a file that both have mapped. It writes down each, so what
is sent can be compared byte by byte. Wine's own DirectPlay has no part in it.

| Way | Pictures, both players | |
|---|---|---|
| a fight on each of the three net levels, the guest leaves, then the host | 660, 1,460 and 3,060 | lasers, missiles, mines, quakes, taunts, typed messages, ranks, deaths, scores |
| the host leaves, on two levels | 557 each | ours with the original |
| one thing of every kind to take, put there by the test, and the cloak | 1,180 and 980 | packets that no such level sends came from the test |
| calls that fail with 13 errors in turn; the guest's session is lost | 1,143 | "The network connection was lost" |
| from a lobby (`/H`, `/J:`), by the variables they set | 180 | |
| the dialogs of an earlier version, whose lines the menu has no more | 177 | |
| every dialog of the net, with Back, Cancel, double clicks, all ships, no name, no game, a host who goes | 134 looks at the display | |

In all of them ours and the original sent the same, in the same order, but for bytes that no source sets: 4 in packet 1, 4 in packet 21, bits in
packet 2, and what is behind the end of the texts in 3 and 14. The variables, the pictures, the settings and, in the dialogs, every point of the display (with
the ships of `CShipButton::DrawItem`) were the same too, but for what is said below, a handle and those bytes of the stack in `sentPacket`. **No
correction was needed.** As a test of the test the original beside itself was the same; `shield` 1 higher was seen at that picture, and `ownKills` 1
higher in the packet with the score and in the results. There is no time limit in the program.

The original has a mistake here, and so has ours: `sendRidicule` puts the name and the sentence into 44 letters. With a name of nine or more
the sixth taunt with words, "Would you like training wheels?", writes over the return address, and the program ends.

**Windows, mouse, menu, joystick, CD** and what nothing calls were done with `windowrun.py`, which tells how. It ends with an error if something
differs, if a program does not close, or if one does not come to rest in five minutes; `stick95` takes a quarter of an hour. What the game asks Windows for outside
of itself is caught and compared, and gets an answer from the test: a joystick with throttle and rudder, a CD with twelve tracks, and help and a
web browser that open nothing. It can also say it is Windows 95 (names with "95"), where the game goes other ways than under NT, which Wine is. A
function that nothing calls is called by the test in both programs with the same numbers, and what it returns and changes is compared.

| Script | Called by the test | Pictures | Looks at the display |
|---|---|---|---|
| `menu`, `windows`, `dialogs`, `controls`, `keys`: every line of the menu, clicks, messages, buttons, keys; the first four as Windows 95 too | 1,548 | 14 | 372 |
| `options`: every page and button of the settings | 24 | | 67 |
| `stick95`: the settings with five kinds of joystick, a flight with it, measuring it | 78 | 537 | 294 |
| `cd`, `film`, `missing`: tracks and errors of the CD, a film, files that are not there | 393 | 2,056 | 13 |
| `level`, `level95`: clicks, menu and full screen in a level, the codes that end it, the end of the game | 8 | 1,394 | 62 |
| `enter0` to `enter6`, `start`, `demo`, `restore`, `quit`: every way out of the title | | 164 | 136 |
| `calls-morbos`, `calls-iowah2`, `calls-jurasic3`: functions that nothing calls or no level needs, with the level's enemies, courses and squares | 7,755 | 204 | 9 |

Nothing differed that comes from the source, and **no correction was needed**: every look at the display was the same in every point, and so were all
variables but for those named above, handles, and places that Windows gives. `displayMode` was another for a single step: always in the program that
runs first, whichever it is, so that is the time the switch takes. Without the file on the CD both end with the same message, and a briefing about an
enemy of `jurasic3` that has nothing to draw divides by zero in both at the same place. As a test of the test the original beside itself was the same,
and `shield` and `soundVolume` 1 higher were seen at once. One look of `menu`, the fifteenth, sometimes has 12 points different: x 403, y 454
to 465, white in one and black in the other. That is the text cursor blinking in "File name" of Windows' own box for opening a file. The original
beside itself, alone in the folder, had the same 12 points in 4 of 11 runs (display 96 and 97), so it is the time and not the source. In `options` the clock differs at look 41 for two or three
looks, by another amount each time, and with the original twice too (`--second o`); its 67 displays are the same. Two things of Wine 9 had to be led past: it goes on using the freed colours of a palette
made empty, which gives random colours, and it has no ports of the VGA, so `copyTall` was left out as Windows 95.

**Where our source could still be wrong unnoticed** was then looked at directly: functions that no run had called and that are not the same, neither in the
plain build nor with fillers. There were 78. All did the same in both codes: 73 on every branch both ways, five with some branches read
instead; 49 of them in the game too (`decomp/hellbender/unsure.txt` lists the 67 that are not the same yet). And 178 functions that ran are not the same either, so a branch that no run takes could hide an error: 155
did the same on every branch, in the other 23 what was left open was read. No difference in behaviour was found.

**Not tried:** Direct3D (Wine has none here), a real network, more than two players, a real joystick or its port, a real CD, and Windows itself. 1,481 of the
2,413 functions of the game's part were called in some run, 91 of them only or also by the test itself; `decomp/hellbender/notcalled.txt` lists the
other 932 with the reasons. No level has a tunnel or a text for its story (`morbos.txt` was put in), and `demo3` names a level that is not there: both
programs say "Unable to read level".

Small functions as `static`, `__inline`, a macro or written out in place were tried in 29 C files and, the free functions, in 8 C++
files, and the macros `DELTA`, `DISTANCE`, `WRAP` and `SLOPE` and sums of three `fixMul` as functions. None makes one of the functions of
`never.txt` or `nevercpp.txt` right that isn't without it at enough start numbers.

**The places of `game.h`'s variables count, relative to each other.** For a function only those that it, or one it has in place, names itself:
of 17,520 moves of such a variable 477 made a wrong function right, of 63,267 moves of others 34. What counts is the distance of two
of them in the table, and it repeats after 32. It was tried for all C files but textmodel, font, net, mod, nav, spans, keyframe and window (more of those below), at 256 random sets
of distances. Few functions depend on it: about 20 are right much more often then, and `runHeadlight`, never right at 1,150 start numbers, at 105 of
the 256. For each of these every variable was moved by 1 to 16 places, at 8 numbers, and the smallest move that helps was checked over all C files
at 24 numbers. These are taken over; no file has a function that is right clearly less often for it:

| Move | Right before and after, of 24 numbers |
| --- | --- |
| `keyHeadlight` behind `keyNaviComp` | `runHeadlight` 0, 23 |
| `gameTime` before `buttonThrottleDown` | `sinkToPlayer` 0, 17 |
| `lookPitch` and `lookHeading` before `skyTextureFlag` | `drawCockpit` 3, 24; `lookAround` 3, 24 |
| `keyViewRight` before `keyViewLeft` | with the one above `turnHead` 3, 17 |

Without any filler 6 functions more (1,759 for 1,753) were the same by that and none less.
Then a set of moves was looked for together: 512 random sets of distances for each C file, the windows of distances that each function wants (they show for
22 of 317 functions; with the results shuffled for 3), and the moves that serve most of them, checked again over all C files at 24 numbers:

| Move | Right before and after, of 24 numbers |
| --- | --- |
| `skyHeight` before `missiles` | `clipAtSky` 2, 20; `clipBoxAtSky` 12, 21; `drawRain` and `drawLightning` 14, 23 |
| `textureV` and `viewWidth` behind `viewC` | `scaleTextureCorners` 12, 21 |
| `fireKey` and `leftKey` behind `hoverCheat` | `typeText` 7, 20 |
| `fullScreen` behind `weaponNames` | `playVideo` 4, 19 |
| `lastHitType` before `lastHitEnemy` | `processLaser` 1, 8 |
| `netGame` before `shipModel` | of 256 numbers `newLaser` 0, 9 and `burstGuidedMirv` 0, 22 |
| `playerNumber` and `playerCount` out of "video" to the head of "net" | of 32 `canTarget` 2, 26, `playerIsAlive` 8, 28, `drawLaser` 18, 28, `nearestPlayer` 5, 13; of 128 `stepToNextGoal` now 14; it costs `typeMessage` 11, 5, `drawTargetingDiamond3d` 11, 1, `drawTargetingBox3d` 7, 0; over all C and C++ files 1.81 functions more are right |

A move is judged by the average over many numbers, not by the count at number 0. Moves of `lookHeading` and the eye's place were
tried and cost as much as they bring. The same was done with **each file's own variables**: only 8 of 267 functions depend on their distances (none in the
shuffled results), 6 of these have the right one, `drawWeaponIcon`'s are `static` and stand in the order of their addresses, and `placeNaviComp` would like
`naviCompX` 14 or more places behind `naviCompHeight`. All this shows distances modulo 32 only, not the original's header: each of these moves has others that do as well.

**The older games decide wordings.** `twins.py` lists the functions whose twin of the same name is right in another game. Each differing line of the twins was tried
here, and so were variables that only the twins still use. Right for the first time (of random numbers and distances):

| Function | Wording | From | Right |
| --- | --- | --- | --- |
| `logicFactory` | one variable for the kind looked for and the place found | editor and Fury3; as good in Terminal Velocity | 12 of 384 |
| `playMission` | `loadMission`, which it has in place, still declares the `p` of the shareware notice | Fury3 and Terminal Velocity | 2 of 320 |
| `setCameraMatrix` | still declares `a` and `b` | Terminal Velocity | 3 of 1,024 |
| `loadMod` | a counter of its own for the samples | tried; as good in Terminal Velocity, not found in Fury3 at 32 numbers | 3 of 864 |
| `missileHitsGround` | the place first into `x`, `z`, `y`, then into the structure | tried | 41 of 48 |
| `hitAround` | the same; the names are ours, three more variables are certain | the function above | 13 of 48 |
| `attackRetreat` | the same, and `if` and `else` for `mode` | the function above | 2 of 64 |

The unused variables show only that something more was declared there. `loadMixTable` and `setWindowSize` have the text that is right in Fury3; in the second
two sums are right at different start numbers, never both.

**Random distances show what is worded wrong.** At the distances of the source a function of `never.txt` differs in many places; at the best of some hundred random
sets only the real differences are left, and those that are there at every set are not a matter of order. So `lineHitsBox` came out (`part[n] * (way.x / 65536.0)`,
and `sideNormals` a table of ints as `sides` is), `briefEnemy` (two statements in `missionBriefing`'s order) and `hitCavernEdge` (an `i` of its own in both
cases; `floors` 8, 9 or 24 variables from `ceilings`). `steerShip` is right as it is written at 1 of 640 sets.

**The same in the C++ files.** Every name that one of them uses, in the headers and the file itself, was set at random distances, 500 times, and for every
function the distance of each two of its names was compared with being right. For most functions it does not count: they are right as often with random distances
as with random start numbers alone. For ten it decides nearly alone, and sharply: one step more and a function that was always right never is. Besides the distance
of two names of ours there is that to the names of MFC, which stand before `app.h` in the precompiled header. Four functions asked for a place 13 to 22,
11 to 27, 17 to 26 and 9 to 19 further back for `useDirect3D`, `smackBuffer`, `wasWindow` and `displayMode`, and two for `gamePIXX` 6 to 18 further back.
The two lines with `soundFlag` and `gamePIXX`, 17 names, put before the three with `levelRunning` give all of that but `smackBuffer`.

| Move | Right before and after, of 256 numbers |
| --- | --- |
| `app.h`: `attractMode` before `levelRunning` | `OnResumeGame` 0, 256 |
| `hellapp.cpp`: `chaseView` before `cockpitMode` | `OnUpdateCockpit1` 12, 248 |
| `netgame.h`: `playersWanted` before `listedPlayers` | `OnTimer` of `CWaitingDialog` 1, 235 |
| `app.h`: `soundFlag` to `unusedNet` before `attractMode` | `OnFullScreen` 99, 240; `startDirectDraw` 60, 198; `updateFilm` 71, 207; `OnKillActive` of `CPageGame` 27, 63 |
| `app.h`: `resolution` before `wideScreen` | `setResolution` 76, 133 |
| `options.cpp`: `xStickMin` before `joystickActive` | `rangeDialog` 15, 116 |

An average number makes 988.1 of the C++ files' functions right now, 982.8 before; the largest losses are `OnPaint` of `CDisplayWnd` (29, 15) and `setDisplay` (103, 87).
The last two moves are the weakest. Moves of names that a function does not name changed next to nothing. As above this shows distances modulo 32
only: other moves do as well, and it is a guess that these are the original's. 33 other sets of system headers before `app.h` were tried too: the one with `afxdb.h` gives
`smackBuffer`, `useDirect3D` and `displayMode` their places as well, but nothing in the program uses a database, and in sum none was better by more than chance.

In textmodel, font, net, mod, nav, spans and keyframe the places of **their own** globals and types do not count: at 768 random sets of distances 129.9 functions
are right on average, at 384 without them 130.0, and of 502 pairs of names none stands out more than chance allows.

**The number of variables in a small function counts for the ones after it.** `haveSameSide` has two pointers in its inner loop, `CORNER *p = &a[i], *q = &b[j]`:
so it is right by itself (at 5 of 32 random numbers, without them at none). `joinPartTriangles`, which has it in place, was right only without them, because it lacked
two variables itself: with `PARTFACE *a = &part->faces[i], *b = &part->faces[j]` behind its first test it is right with them too, and `joinModelTriangles`, never right
before, at 31 of 32.

**Values with a variable of their own** made more functions right than any other change of late. One more variable was put into every function of a
file at once, only to look: those that became right more often lacked one, and its use was then looked for. Right at so many of 64 random sets before and after:
`logicMiner` 17 and 64 (the distance to the prey), `processFlyingPart` 1 and 58 (the model), `updateSwitch` 5 and 38 (whether the box has moved), `tunnelAttack`
3 and 36, `drawMapGoals` 9 and 23, `timeWallSearch` 0 and 8. Some of these values are never used, and the compiler leaves them out: `tunnelAttack` works out how fast the enemy turns, as
the other kinds of logic do; `hitGroundQuake` puts the ship's square into `shipX` and `shipZ` (0 and 6; its calls without a use for the result showed it),
`logicPursue` how the two stand in the dogfight. `loadEnemy` has Fury3's counters, one for each loop, and `drawBurst` and `moveMines` were never right before.
These are in the source but the program does nothing with them; they were **found by trying**, and only their number is sure, not their names or what they held:
`turn` of `tunnelAttack`, `shipX` and `shipZ` of `hitGroundQuake`, `ways` of `logicPursue`, `hit` of `timeWallSearch`, and `read` and `line` of `selectMission`
(any two more do there: 0 and 6 of 64, in Fury3's twin 5 and 19).
Every place where a function reads or works out the same twice was tried in a variable too, by machine, in the C files of the game itself: `allocCache` has the side of its textures
in one (18 and 53), `lowestHeight` the radius (18 and 55). That one took `getDogfightPosition` with it (64 and 6), until `steerEnemy` lost a variable: one `acceleration` for the turn and
the flight. The two together are better than either alone. Many functions gain from any one more variable, whatever it holds (`moveCruiseMissile` 1 and 5, `newPlayerLaser`,
`logicSeekAndDestroy`, `lastFreePoint`); apart from `topSpeed` in the first nothing was put in. `layerAbove`, never right before, is right at 13 of 96 with the box's
bottom in a `short`: the program compares it with 16 bits and with 32. `newFireBall` has its three distances
as `x, z, flat`: `x` before `z` is the best over all three programs (mean of the logarithm of the differences 0.48 in Hellbender, 0.34 in the editor, 1.21 in Fury3; `z` before `x` 1.73, 1.31 and 0.23; one variable less 1.00, 0.70 and 1.01).
`hitObstacle` lacked four instructions at every number until the middle of the section stood in two variables (`middleX`, `middleY`): the program reads both before it shifts either. `cavernSquareKind`,
never right before, is right at 3 of 128 with the box's bottom read before its top and the floors declared last.
**Judged by the mean of log(1 + differences)** (`nearer.py`) instead of by how often they are right, the functions of `never.txt` and those right at under a tenth of the numbers gave these, before and after at 48 numbers:
`flyInFormation` 3.54 and 2.40 (`e->speed` itself, not a copy; never right before, now 3 of 48), `drawMapDot` 3.02 and 2.36 (the second sum in two steps, as in Fury3), `lightFrom` 1.75 and 1.41 (the edge of the cone in a variable; 0 and 6, but the old wording was right too with a function behind it, so this is no proof),
`solidBox` 2.91 and 2.45 (all variables at the head of the function, where Fury3 and TV have `i` and `p`; 0 and 4), `followCourseAttitude` 3.05 and 1.79 (`db` declared after `dh`, by trying only), `enemyShootsMissile` 2.63 and 2.44 (its sum turned; hardly more than chance).
The three heights of `ground.c` were tried with one order for all of them, and with Fury3's variables `h`, `oddX` and `fromRight`: nothing better in all three.
`roomiestCorner` was tried in some 120 wordings more: only `(unsigned)-(bottom - top) < 1` is nearer (1.95 for 2.31), and nobody writes that, so it is not in. `drawWaitingFaces` and `drawShipStatus` were tried again too, with other wordings of the functions they take in: nothing.

`roomiestCorner` was then tried in some 60 forms more: the two shorts compared as `(char *)top == (char *)bottom` keep the 32 bits (`sub`, `cmp 1`) as `(unsigned)(top - bottom) < 1` does, and only which of the two is loaded first and the place of
the `pop`s are left then. Nobody writes either, so it is as it was. No gain from unsigned variables, a `switch` on the difference, `abs`, a square, shifts, the difference in a variable of the function, or the comparison before `same == 4`. Nothing calls it.

**Orders of declarations that mean something.** The sines of three angles: all functions with such a list were tried with the angles in the six orders. `anglesToMatrix`
is right at 9 of 32 random numbers with heading, pitch, bank (before 1 of 32), and has no other text then but for the order of the factors, which goes by the number whatever the source says. At the
number that it has now the program multiplies in another order there than ours, so the last digit of `shipMatrix` differs in the runs beside the original (since this change).
`x`, `y`, `z` in other orders: `logicFlying` 1 to 8, `addDynamicLights` 4 to 9, `coreBoss` 0 to 1 of 32, `drawSomeStars` 5 to 11 and `drawAllStars` 0 to 1 of 64. These were found by trying; the numbers speak for them, nothing else does.
Values in variables or not: `loadGround` counts the textures of a square with `i` (log 7.8 to 6.9, not yet right), `roomPastBox` has no variable for the next column (0 to 4 of 32).
All 330 weak functions were gone through for variables that are set once and written out instead and for two variables that could be one; nothing else was both better and what somebody would write.
A known condition asked again (kind a of `textorder.py`) was tried for 17 of the functions of `never.txt`: nothing. In `waitForPlayers` it helps a little (4.69 to 4.58) but only around the loop
over the versions, where nobody would ask, so it is not in.

**What is other text and what is only another register** (`nearer.py GAME FILE.c FUNCTION -t`). With registers and places on the stack left out, `setGameMode`, `loadNav`, `readTextModel`, `loadAscModel` and `hitParts` have all of the program's instructions in its
order at some number: nothing in their text stands earlier or later than in the program, so what is left is a tie of registers. `loadGround` has one place left (the program loads an address once before a test, ours in both branches), `drawBox3d` 14 instructions.
Where text was left, two things helped:

- **A variable of its own for each thing** instead of one used again for something else. Every variable of a C function that is set anew for another purpose was split by machine, and what came nearer was written by hand. `lineHitsEnemy` lacked 12 instructions at
  the nearest number and lacks 2 with three numbers each for the start, the end, the place and the normal; `drawSnow`, never right before, is right at 3 of 96 with the distances from the eye apart from those from the ship; `drawNavCode` at 6 of 96 (none before)
  with the seconds, the width, the right side and the bottom in four variables, where ours had put them all in `n` and `i`; `fireSpreads`, `drawGroundMap` and `drawObjectShadow` (its variables in the blocks that use them) are only nearer.
- **Brackets in sums of floats**: `a + (b + c)`, as `vectorToBody` had them already, makes `vectorFromBody` right at 26 of 96 (2 of 32 before).

`logicTargeting` has its floats as `x, z, y, flat, time` (11 of 40, before 1), `logicAnubis` the frame in a variable (3 of 24, before none), `sendRidicule` its two halves as `if` and `else` (3 of 96, before none); turned round it is right as often, but then the texts stand in another order in the data than in the program's: a run beside the original showed it after `blipStep`. `breakText` has its body in an `else` instead of a `return` before it (5 of 96, before none). All this was **found by trying**.
Not taken over although nearer in itself: two variables more in `flyInFormation` (3 of 48), because `getDogfightPosition` behind it is right at every number with ours and at none with them; and the blocks of `processBoxQuake`, which was better at one set of numbers and worse at another.
`findJoystickCalls` is `initStick` now, TV's name; `startGoalBoxes`, `startGoalGround`, `startNextBoxes`, `startNextGround`, `boxStep` and `groundStep` say that they are about quakes (`startGoalBoxQuakes` and so on), and `findGroundTexture` is `findSwitchTextures`.
`loadCockpitModels` stays declared in `game.h`, though Hellbender has no such function: without the line 51 functions fewer are the same.

**The order of declarations** was taken from Fury3's, the editor's and TV's twins for all weak functions that have one, by machine: `turnGunTo` 9 and 48 of 64 (Fury3's order), `logicFlyingDumb` 13 and 26 (the editor's),
`subModel` nearer (Fury3's). By trying only: `moveEnemyTo` 20 and 55 (the two amounts first, as they are set), `newFlyingPart` 2 and 62 (`b` last). The orders of the twins are known no better than ours. Neither of the two orders found by trying holds in Fury3 and the editor: there theirs is right at nearly every number and ours at hardly any.
No one order suits all three programs, so both sides' orders are a makeshift.
For the weak functions, locals that take a `short` or `char` field were tried with the field's own type, and others as `unsigned`, up to 16 of each function (7 for those of `never.txt`).
The type itself helped nowhere for sure: `groundNormal` and `cavernCeilingNormal` gain with `hc` unsigned (26 and 40, 27 and 37 of 64), but a height is not, so it is not in.
Neighbouring squares worked out before (`x1` for `x + 1 & 127`) were tried the same way and are wrong in `groundNormal`, `isHole` and `drawGroundBox`.

**How many variables are missing** can be asked for: with 0 to 8 variables that nothing uses put into a function, one at a time, some that are never right become right at
most numbers. Such variables are not left in; they only say that the source has some more, and one with a use must be found. `OnCustomizeKeyboard` of
`CPageControls` was right with one: the answer of the dialog in a variable, as the other handlers have it. `loadLightTable` too: a counter of its own for the second loop.
`drawColoredLetter` had lost the `b` that its twins read a dot into (4 of 64 numbers, 32 with it), `sendToAll` the `i` of the loop that Fury3 has there (it stands
unused now, a guess), `OnInitDialog` of `CNetGameDialog` a counter of its own for the list of planets (1 of 48 numbers, 24 with it).
Where no use for it shows it stays as it is: `loadFogTable` (right at 25 of 36 numbers with one more, at 1 as it is), `findFreeVoice` (5 more), `CUIFormView::addFont` (2),
`CDirectPlay::Receive` (4), `makeTextures3D` (3), `OnLButtonDown` of the status bar (4). `mixProLogic` differs in the sides of two comparisons only with 6 more, and
`loadNav` in registers and sides with 5, so their wording may be right. A number of missing variables above 3 says little: in the DirectPlay object each function wants
another one, and what serves one costs another as much. `addFont` is right at 44 of 48 with the width and the weight of the font in variables; nothing speaks for that but the number.

All functions that are right at fewer than 6 of 10 numbers were reworded by machine with these habits: a counter for each loop, a pointer to the element that a loop uses, a place read
into `x`, `y`, `z`, the answer of a call, an argument or the result in a variable, `GetSafeHwnd()`, a variable used once put in place. Of some 870 wordings a dozen
helped. The C files behind `sound.c` and the C++ functions right behind a message map were done last: only the difference in height put in place in `addSmokeTrail` helps, a little (of 64 numbers 39, 48). Found by it, and in the source now or in a wording that does as well: `boxHasMoved`'s answer in a variable in `updateSwitch` (0 of 48
numbers, 29 with it), a counter of its own for the second loop of `loadEarthQuake` (0, 18), the phrase in a pointer in `sayFile` (8, 14).

**A test of what is known already.** Three functions that no number had made right are right now. In `OnActivateApp` the program loads `appActive` behind the store of
`filledScreen`, ours before it. A test that the compiler finds out late to be always true or always false still parts the code around it, and one such test is enough:
inside `if (appActive)` the keys are paused `if (appActive && levelRunning && ...)`. Right at 40 of 40 numbers. In `loadMenuBackground` the part that frees the picture lies in the middle and
not at the end once the picture is made behind a second `!title` (40 of 40). `setUp` wanted `frameInfo.head` through a pointer, which gives the order of the four stores, and one use more of
`screen`, as places on the stack go by the count of uses: 30 of 40. The second `!title` and the `++` in `*screen++` are guesses: they change nothing that the function does, and something with
the same effect stood there, but not surely these. The same kind of trace is left in `askOptions`, `showFrame`, `reloadTexture3D` and `load` of `CUIShapedPicture`
(`decomp/hellbender/nevercpp.txt` says where); there only a branch with a result that nothing uses gives it, so they stay as they are.
`decomp/tools/textorder.py` writes a function in such ways, among them the orders of a `switch`, and says which come nearer. It gave nothing for most of the functions tried.

What leaves no trace, by trial: a debug line that is an empty function in place, an empty macro or an `if (0)`, whatever it stands behind. Two branches with the same real
statements (a call, a store) leave too much: the test itself stays in the code. So the four are not explained by either.

`load` of `CPicture` has a counter and a pointer of its own in each of the two blocks that change the colors, and a second counter for the second loop: 10 instructions are
different at best, 15 to 24 before, all of them in one place, the registers of the two pointers of the first loop. It is right at none of 150 numbers still, and the second
counter is a guess. The start numbers of `ui` were chosen for the text before that: five small functions of `ui` are wrong with them now and two others right, until they are chosen again.

**A test that the compiler takes out again leaves its trace.** `OnContextMenu` of `CTRIProperties` was never right with `window->m_hWnd` and is at every number with
`window->GetSafeHwnd()`, though the test for 0 in it is not in the code, as the window was tested before. In `setUp` a place on the stack goes by how often a variable
is used, and a use that was dropped still counts.

In `processNav` `goal` is set before `target` and `n` now, which takes away 5 differences at every number.

**A difference that is the same at every number means that the wording is wrong**, one that changes with the numbers that a tie falls the other way. The
functions that are never right were compared with the program at 24 or 32 numbers for that. Something of the program's code is missing at every number in: `askOptions`,
`chooseAdapter`, `showFrame`, `reloadTexture3D`; `load` of `CUIShapedPicture`; `processPacket`, `processNav`,
`joinMatrices` and `isInPart`. Only ties are left in `load` and `draw` of `CPicture`, `load` of `CUIShapedButton` and `CUISwitch`, `OnTimer` of `CGatherDialog`, `showFilmDirect`;
`drawFace3D`; `loadMod`, `loadKeyframedAscModel`, `placeSounds`, `drawSpanPicture`, `loadNav`, `drawNaviComp`, `drawLine`, `setWindowSize`, `setGameMode`, `loadAscModel`, `readTextModel` and `hitParts`.
Tried for the first kind without success: `showFrame` in some 60 more forms, `chooseAdapter` in 70, `reloadTexture3D` in 50, `OnTimer` of `CGatherDialog` in 20 more.

**What is missing at every number shows the statements' order.** With that list as the guide four functions that never were right are so at some numbers:
`clipLine2D` (8 of 104) with the products in a variable of their own and the corner's side taken before the sum, `keyFrame` (2 of 112) and `centerModel` (5 of 76) with
their variables declared in the order in which they are set, `loadMixTable` (1 of 96) with the text and the file before the numbers. `drawFace3D` went from
95 instructions to 2 at the best: the place in the commands is taken from `nextCommand` anew in each branch and not kept from the start, a flag is turned before the command
that hands it on is written, the last texture is one choice, and the index into the palette is multiplied by 3 in each of the two cases.
`decomp/tools/lacking.py` makes that list. In `readNetPacket` it led from 14 instructions at best to 3, which are only two registers: the case without a message is asked for
first (`== WAIT_TIMEOUT`, then `else`), which writes the three zeros without a register, and the case of DPSYS_DELETEFROMGROUP returns by itself, which puts
the default case where the program has it. `releaseSound` and `feedWaveOut` keep the header in a variable for the two uses before the buffer is filled.
**What is missing in a function can lie in one that stands in it in place**: `bossEditor` lacked 16 instructions, all in the loop of `joinPartTriangles`, whose own code
is the same either way; with the corners named by the part and not by the two pointers it is right at 6 of 64 numbers.
In `receiveShots` and `receiveMissile` the sines and cosines are declared in the order in which they are set: right at 53 and 60 of 64 numbers, before at 5 and 4;
`turnPartAround`, `moveTextModel` and `decodeProductId` gain less by such orders.
Every `if` with an `else` was turned round, one at a time, in all functions of these files that are right at less than 20% of the numbers: nothing more.
**The mixer's voices.** `mixMono`, `mixStereo` and `mixProLogic` compare each of the song's six voices with its end, and the six comparisons fall the same way in all three
(`jl jg jg jl jl jl`). That is no wording: which side stands first goes by the place of `voices` among the symbols, with a period of 17, not 32. One start number of
17 (10, 27, 44, 61 ... with `game.h` as it is) gives the program's six in all three; `mixStereo` is right at some of those (3 of 24), the other two were not there. What
`mixProLogic` seemed to lack at every number (453810) looks like a tie of registers too: the program has `modVoices` in ecx, which must wait for the product made in it, ours in edi.

**The order of the text counts where the code does not show it.** `WindowProc` of `CMainFrame` loaded `wParam` before a test, the program behind it, at 578 pairs of numbers and in some 30 wordings.
With `case WM_SYSCOMMAND` written before `case WM_DISPLAYCHANGE` it is right at 23 of 24. The compiler sorts the jumps of a `switch` itself, so all 24 orders of its four cases give the same layout,
but the first use of `wParam` in the text decides whether its load is lifted over the test: the 12 orders with these two so are right, the other 12 are not. The order of the other cases stays unknown.

**Some of what is missing at every number is the headers' matter.** The side of a comparison between two globals, or which of them is loaded first, can hang on how far
apart they are declared, and the start numbers move both alike. `markGoal` lacks its jump behind `currentGoal < playerCount` at every number, and so does `processNav`; with
`playerCount` declared elsewhere in `game.h` it is there for about every second place. No place serves all files: over the
whole program the present one is the best of three (854.1 functions right on average, against 853.7 and 852.3), so it stayed. `lacking.py --headers` strews declarations between and into the headers' and says what is
missing even so. That is the case for what is left in `reloadTexture3D`, `chooseAdapter`, `showFrame`, `askOptions`,
`processPacket` (all four), for the loads in `processNav` and for `load` of `CUIShapedPicture`: there it is something else than the headers. `readNetPacket` lacks nothing at every
number; its two places are the same with other headers (0 of 96). `addFont` of `CUIFormView` was in this list by too small a sample: it is right as it stands wherever the
number of variables inside is 30 or 31 modulo 32.

**Tried without success on the C++ files that are weak:** pointers and other globals read several times in one block taken into a variable, and variables set once taken out again
(320 forms in 60 of the 102 functions that are right at less than 65% of the numbers; the others have no such place; 281 were compared, at 6 numbers each, 22 were cut off, and
the rest took a parameter or a variable that is changed for something else and did not compile): none is better. 27 sets of compiler options for all of `mainfrm` and `direct3d` with the precompiled header made alike (`/Zi`, `/Z7`, `/Gy`, `/GR`, `/GF`, `/Oa`, `/Op`,
`/Zp1`, `/J`, `/G3` to `/GB` and others): `reloadTexture3D` and `chooseAdapter` stay as they are, or get worse. By hand some 40 of `load` of `CUIShapedPicture`, 18 of `readNetPacket` and 12 of the last `draw` of `CPicture`.
**The players' table is one struct**: `NETPLAYER` in the C++ files and `PLAYER` in `game.h` describe the same 112 bytes, so the numbers that the C++ files called
`counts[0]` to `[7]` have the names that `sendPlayerInfo` shows (`kills`, `deaths`, `version`, `team`, `ship`, `game`), then `level`, `flags` and `dead`.
The list of places in it that `netgame.h` had is gone, five symbols less before `netdlg`, `netplay`, `dplay`, `dplaydll` and `dplayobj`; their start numbers in `numbers.txt` are
5 higher for that (in `dplayobj` behind the headers), without a search, and the same functions come out right as before.

**Plain orders of declarations, tried on every C file.** Of each function the natural groupings (structs, numbers, sines and cosines) in all orders, as kept, as set and as first used, at 16 to 24
start numbers; what seemed to help was tried again at one or two other sets of numbers, and dropped if it did not hold. How often right, before and now: `logicAlienBoss` 1 and 30 of 40 (`turn` before
`speed`), `aimAtPoint` 10 and 33 of 40, `steerMissile` 1 and 14, `aimAhead` 1 and 14, `inSameTriangle` 0 and 12, `logicStaticFiring` 11 and 16, `enemyGunShoots` 1 and 4, `enemyShoots` 0 and 1.
Never right before: `missionBriefing` (4 of 96) and `initStick` (2 of 96); this one needed the throttle's largest value read before its smallest too. `seesThroughCavern`,
`pushEnemyWithForce` and `drawTunnelMouth` are only nearer. All were **found by trying**, so they say what fits, not what stood there. In `hitObstacle` the last radius uses the variable `side`
again and the sums stand as in Fury3: 3 instructions of 518 are left. For `drawAllStars`, `initSound`, `releaseSound`, `attackRetreat`, `shrinkTexture`, `vectorFromBody`, `setCamera`,
`burstGuidedMirv`, `fireSmartBomb`, `markPlayer` and `moveMines` no such order helps.

**What was tried without success.** `solidBox` and `followCourseAttitude` gain by one variable more, but by any: a pointer, a width, one that nothing uses. So only their number shows, and
nothing was put in. `drawWaitingFaces`: `setFaceDepth` and `addFace`, which it has in place, are right by themselves and only as they are worded, so the fault is in its own text; 22 wordings of it
changed nothing. `wrapCoursePoint` cannot be turned round either: every function that has it in place would be lost. Other wordings of `drawObjectShadow`, `lineHitsEnemy`, `drawDisplay`, `hitParts`,
`loadEnemy`, `drawLine` and `trackTarget` left what is missing there as it was.

`keyFrame`: Fury3's copy and the editor's come out no worse with the order of variables that Hellbender's has (at 48 numbers the average logarithm of the differing
instructions is 6.71 against 6.69 with their own, and 6.07 against 6.09), and Hellbender's is worse with Fury3's (6.07 against 5.54). So one order can serve all three; the
way in which the sums are written makes no difference in any.

In `loadKeyframedAscModel` the length of the text stands in a variable, as it does in its twin `loadAscModel`.

`volatile` was tried for each plain global that the C files `sound`, `mod`, `net`, `font`, `nav`, `spans`, `keyframe` and `textmodel` use: it helps in none but `net.c`.

The room for variables on the stack follows the numbers too: of the C files' functions that are not the same only two had another room than
the program at each of 24 triples. One was `setPartNormals`: with its variables declared inside its loop it has the right room and is the same at some
triples (2 of 72, none of about 1,150 before). So **the block a variable is declared in counts**, not only the order. All variables that only
one inner block uses were moved there by a program, file by file, and one by one in the functions of `never.txt`. That makes `processMissile`
right at 57 of 72 triples instead of 3, `processFireBall` at 39 instead of 2, `addLightTextures` at 9 instead of 1, `loadSpeech` at 10 instead of 3
and `logicFlying` at 5 instead of none; these are written so now. A variable that several blocks use, each for
itself, can be declared in each of them: that brings `newExplosion` from 3 to 82 of 96 and `brighten` from 4 to 35. `blocks.py` tries all this, for
the three games. In 25 others it makes it worse, so there they stand at the top. The other one
with too little room was `processNav`, 4 bytes: with the number of goals in a variable of its own, `unsigned count`, it has the right room. It is
still not the same.

Other things that count (nav, spans, keyframe, textmodel, font, window, options):
- A group of cases can have braces and variables of its own: `markGoal` is right at 1 of 10 triples that way, at none before.
- `for (i = 0, n = goal->count; i < n; i++)`, the end in a variable: `isGoalEnemy`. A row in a pointer, `row[x]`: `buildSpans`.
- One variable for the same thing three times in place of three: `createWindowsPalette` with one `color`. The opposite in `initGraphics`: its last
  loop needed casts to `unsigned`, and has a counter of its own without them now.
- Variables that are set to a constant at the start are set in the order in which the source has them, whatever the numbers: so
  `viewKeyframedModel` shows the order of its declarations.
- Where a function has another one in place, the symbols *between the two definitions* count as well, not only those before both. `breakText` has
  `textWidth` and `drawLetter` in place. With fillers by chance before the function, behind it and before those that it has in place, these are
  right as they are written: `breakText` (21 of 96), `damagePlayers` (5), `drawTextModel` (2 of 64), and of the C++ ones `CUIPicture::load` (7 of 96)
  and `readNumbers` with a `RECT` (1 of 96). `never.txt` and `nevercpp.txt` have them no more.
- A value that the program stores or loads only *behind* a test that has nothing to do with it stands at the head of both branches in the source:
  the compiler takes it out of them, but not over the test. Where it stands before the `if` in the source, it comes before the test. So
  `CShipButton::DrawItem` sets the window's size in each branch, and is right at 5 of 8 triples instead of none.
- `sumX = sumY = sumZ = n = 0` behind the six limits, and `x`, `y`, `z` and `v` of the loop's own: `measureTextModel`, at 1 of 64 triples; the best had
  been 59 instructions off.
- **A corner is turned from `x1`, `y1`, `z1` into `x`, `y`, `z` and put back before the next turn**: `centerModel` and `groundModel`. The program keeps the first
  coordinate twice, which is such a copy; with it both have the right number of instructions, and `groundModel` is the same for the first time, at 3 of 40
  triples (at 1 of 128 others). The three rows then stand in their natural order; the odd order they had before made up for the missing copy. `centerModel` still
  has the sums of the second turn in another order, a tie. Where the sums and the
  corners are declared is a guess. All 24 orders of the groups were tried for both: `groundModel` is right only with sums, `lowest`, `x`, `x1` or `x`, `x1`, sums,
  `lowest` (1 of 16 each), `centerModel` is nearest (8 off) with `x1` first and `x` last. No order suits both, so each keeps its own.
- `CUIDialog::OnTake` and `OnLeave` never existed: at their places the program has the compiler's own jumps to the virtual `OnOK` and `OnCancel`,
  and MFC's table of `CDialog` (4f1c28) uses the same two. The tables of the dialogs name `OnOK` and `OnCancel` now.

**What the C++ files' numbers say about their common headers.** Each of the 15 files with `stdafx.h` was compiled with 0 to 255 declarations behind
the header. Whatever is put into `stdafx.h`, `ui.h` or the class headers only moves that number (tried with `ui.cpp`): an `enum` with the dialog's number in 17 classes, as the
wizard writes it, gives the very same code as 34 declarations, five prototypes with two parameters as 15, five more member functions as 5. (Only another header of
Windows, `mmsystem.h`, does a little more.) So the 256 numbers stand for nearly all headers that could have been, and if only something common were lacking,
one number would be good for all files. There is none: at the best one, 149, 93 of the functions that depend on the number are right; if the files'
lists are turned against each other by chance, the best number has 96 in the middle (98% of the chance turns are as good). Not for the files with `stdafx.h`
alone either, nor for only the first one, two, three or five such functions of each file, which have the least before them. The same measure would have
found a common number in 96% of the cases if it held for only 30% of these functions, in 58% at 20%. So most of them are off by something in their own files:
within a file the functions do not agree on a number either, but for `ui.cpp`, where numbers one above a multiple of 32 are the best (p = 0.02, one of 11
files looked at, so weak). Nothing in the headers can be proven this way for now, and nothing was put into them.

Everything before `texmap.asm` (49ffb0) has a source now, except some empty functions. The other `sub_` pieces in `functions.txt`
are parts of the C++ functions before them, cut off by the compiler's cleaning up after exceptions.

Written is not proven. What is a guess:

- Three dead variables, all called `unused` and handed to `drawSquare` (ground.c), are there only because the compiler then does what
  the program shows. The same holds for the call of `emptySoundWave` in game.c: with any one statement more in `drawFrameOfLevel`
  the program's `playLevel` calls that function rather than having it in place; which statement it was is not known. Each has a comment.
- `unusedGround1` to `3` (ground.c) and `unusedNet` (net.c) stand for rooms among the variables without a value that nothing refers to.
  Their sizes and the files they are in are proven, their names and how they are divided are not.
- Parameters in the old style of C (`void logicTakeoff(e, t)`, the types below) in three functions: `logicTakeoff`, `ceilingHeight` and
  `loadTexturesOfModel`. The compiler never puts such a function in place, and these three the program calls everywhere, though they are
  small enough. That the original had them so is likely, not proven. **Whole files in the old style are ruled out:** with the types
  in `game.h` every call of a small function of the game's own is where the program has it, but for the three functions of the next
  point. With all of a file's functions in the old style 27 files lose functions (enemy.c 23, net.c 23, render3d.c 34) and none gains one;
  steering.c and textmodel.c were not tried, the compiler stops with an internal error there.
- `processPacket` calls `movePlayers` although only a `ret` is left of it. The compiler does so if the function has a parameter in the old
  style that the call leaves out, so ours has one: a guess.
- Local variables that only name a value: `next` in `followCourse`, `way` in `isNearPoint`, `hit` in `isInShadow`, `n` in `restoreGameState`,
  `from` in `translateMixTable` and `drawSpanPicture`, `p` in `loadCockpitPictures`. They follow from the code the compiler makes, in the function
  itself or where it is put in place; their names are ours. With the first two `logicPathDogfight` and `logicTransportDisappear` call
  `wrapCoursePoint` as the program does.
- `fillBuffer` declares `n` before `left`: so it is the same at 41 of 192 triples, `startWaveOut` at 34 and `releaseSound` at 1, but `feedWaveOut`,
  which has the same lines, at none. The other way round it is 5, 8, 0 and 1. No order was found that suits all four.
- A statement without effect (`p.kind = 0`) as the last case, 14, of `giveWeapon`: the table of the `switch` has an entry of its own for it.
- Functions of which only a `ret` is left (`emptyGround1`, `emptyRadar1`, `emptyTitle1` and so on): their places and the bytes of their
  parameters are proven, names and types are not. The values handed to `emptySoundWave` and `allocDepthBuffer` are guesses too.
- Variables called `unused...` have their place and value in `.data`, but nothing refers to them. Of `unusedPlace1` and `2` (collide.c)
  only the 8 bytes, all 0, are proven; whether they are numbers, and two, is not.
- Five tests that can't fail stand for messages that are in the program although no code uses them: 'Not enough memory for SVGA' in
  `gameMain`, 'Unable to read ground box layer 0' in `loadGround`, 'VRAM hose!' in `initGraphics`, 'FB frag 1' in `setGameMode` and
  'FB frag 2' in `setMenuMode`. Terminal Velocity has the same tests in main.c and font.c; the one in `loadGround` is a guess.
- `packetFrom`, `receivedLength`, `receivedData` and `packetBad` are `volatile` in net.c: with the first `receivePosition`, with the second `nextPacket`
  and `nextLobbyPacket` become the same, with the third `processPacket` comes nearer; the fourth changes nothing there. The C++ files say the same
  now but for `receivedLength`: with the other three `volatile` `OnTimer` of CGatherDialog differs in registers only (47 instructions before, 4 now),
  `readNetPacket` comes nearer (33, 26), and `stopNet` is the same with the pointer in a variable. `receivedLength` stays plain in `netgame.h`, as
  `readNetPacket` gets worse with it, so the two declarations differ in that. A guess in `OnTimer`: `kind` is read through a `volatile` pointer.
- What `volatile` shows: our compiler takes a load of a plain global up over a call's result and a test. Where the program doesn't,
  `volatile` is a reason to try. The other plain globals of seven C++ files, one at a time at 4 numbers, gave nothing.
- `int` or `LONG`, `UINT` or `DWORD`: for local variables and members the compiler makes the same code of both, in all C++ files at 16 numbers.
  Only where a value changes from one to the other can it count (`draw` of `CPicture` with `LONG` pitches moves `addFont` behind it from 1 to 23 of 24, but is
  farther from the program itself, so it stays `int`); `LONG` in `load` of `CUISwitch` counts for its address, not its width.
- The angles (491ae0-492940) stand at the front of `steering.c`: the enemies' logic has the small ones in place, so it was one file.
- Which of the Smacker library's numbers 9 and 10 is which function; the program has only the numbers.

Three small functions that nothing calls (`killEarthQuake`, `squaresApartX`, `squaresApartZ`) were missing until the gaps between the
listed functions were looked at for bytes that are no filler. All gaps in the game's part are checked now. Their names are ours.

What made functions the same, beside the usual:

- What both branches of an `if` do, written in each of them and not before it: the compiler puts it between the test and the jump (`resetWeapons`).
- **How another function of the file is written.** `memset(messageLines, ...)` in `clearCockpitMessages` takes the array's address, and after that every
  write through a pointer may change it, in `breakMessage` too. A loop gives `clearCockpitMessages` the same code without that. `breakMessage` also
  needs `ctype.h` before `game.h`: the order of `__mb_cur_max`, which `stdlib.h` declares too, and `_pctype`. With both it is right at 4 of 48 numbers, before at
  none of 512. At number 0 the new order costs `drawMessages`, `turnHead` and `lookToSide`, which are right at others.

- A step of its own for a value that is worked on twice: `to &= 0xfff; to += high;` and not one sum (`shotHitsLamp`, the same at 415 of 1,148
  triples and at none before). An address with a name where a loop uses it again (`drawSpanPicture`, `loadKeyframes`,
  `loadCockpitPictures`): these three now differ in registers and order only.
- Arrays, structs and other variables in memory lie on the stack in the order of how often they are used, divided by their size, the least used
  first. Neither their names nor the order of declaration count.
- In a small function that is put in place, an answer named before it is asked: `hit = groundBetween(...); if (hit)`, not
  `if (groundBetween(...))` (`shadeGround`, `loadAscModel`, `restoreGameState`).
- An inner loop's value from the outer one with a name of its own (`from = paletteUnmap[i]`), a difference with a name of its own instead
  of a parameter that is changed (`drawRadarName`), and one set of variables used again for the difference now and later (`aimAhead`).
- Two nested tests with the pointer moved between them, not one long condition with an index: `q += modelStructSize(q) / 4; if (*q == 24)`
  (`turnAll`).
- `top` before `bottom` where a box sinks (`processBoxQuake`).
- Variables that only a loop's body uses, declared there: the four differences in `nearestColor` (so `createQuickColorMap` is the same).
- Separate tests with an early `return` rather than one long condition (`drawCockpit`), `if`/`else` rather than a value that is overwritten
  (`displayCloudPolygon`), a time chosen first and divided in a second step (`moveSquareAlone`).
- The natural order, `x`, `y`, `z`, and of the declarations as they are used, comes nearer than a scrambled one (`subModel`, `loadAscModel`,
  `lineHitsEnemy`); `createFogTable` is only the same so.
- Variables of floating point: the order in which they are declared goes with the order in which they get their values (`drawCurve`).
- `square & 127` and the like as variables of the inner block for each row and column, and a small function for each corner's light
  (`drawCavernFloor`, `drawCavernCeiling`, `drawGroundTile`).
- A condition of factors as `meets = a; meets *= b; meets *= c;` (`logicSurfaceGuard`). A table's entry read each time and not kept (`findWay`).
- One variable used for two things (`drawPlayerRankings`), and a variable in the small function for its answer (`fliesAsPlayer` in `logicMiner`).

- `i * sizeof(NAME)` in an address multiplies in the loop, where an index makes the compiler add (`loadTexturesOfModel`). Sums of
  addresses taken as `int` stay in the order they are written (`fillPictureHoles`).
- Two pointers made in the loop's body (`CORNER *p = &a[i], *q = &b[j]`) are not the same as the indices (`haveSameSide` has the pointers), and
  `s = &b->sparks[i]` in the body not the same as `s++` in the loop's head (`addSparks`).
- The place of a vector on the stack shows which variable was used again: `a = vectorToFloats(arm); a = scaleVector(&a, ...)`
  (`pushEnemy`, `pushEnemyWithForce`), or that a difference had a variable of its own (`facesPlace`).
- Parameters that are swapped first and copied to variables afterwards (`lineIsOpen`). A result put in a variable before `return` (`lowestHeight`).
- The tables of bytes of a `switch` show empty `case`s: of several in a row every second has an entry of its own (`saveNav`).
- Colors as signed `char`; products written out rather than kept in helper variables, or the other way round; an index like
  `[z + 1 & 127]` in its place instead of worked out before; `vertices[f->v[1]].x` instead of a pointer to the vertex.
- The small functions of the same file. `steerEnemy` has `moveVectorBy` and `fixToFloat` in place, not formulas of its own; that they are in
  place shows in the order of loads and in structs that are copied once more.
- One vector used twice (`offset = vectorFromBody(&prey, &offset)`), and declared for the whole function: variables of an inner block
  share their place on the stack with others, those of the function don't. The size of the stack frame shows both.
- `enemies[i].active` beside a pointer to the same enemy: two running addresses, of which one is thrown away late (`keepEnemiesApart`).
- One variable for the result instead of many `return`s (`getDogfightPosition`): the function by itself is the same either way, but not where
  it is put in place (`logicPursue`, `logicBoomAndZoom`).
- `goto` to a common end is not needed: the compiler joins equal ends itself, and does it as in the program only then (`fireWeapon`).
- In C++ the class's own member (`formColors->GetPaletteEntries`) instead of the Windows function.

`python decomp/tools/classtables.py hellbender` compares the message maps and the tables of virtual functions, which the code
does not show. All 134 of our classes are the same.

`python decomp/tools/meaning.py [FILE]` looks for real errors in the others: it leaves out registers and order, and compares calls, constants,
borders of comparisons, tests of floating point numbers, texts, and where jumps and the cases of a `switch` go. It found that `drawFace3D` takes the farthest corner of a face
and not the nearest, and that the button with the ship forgot `eyeY = 0`; both had passed for a choice of registers. What it prints
is a place to look at, not a proof.

The C++ part
------------
All of the game's C++ is written, though not all of it is the same. Seen through the program's own names (run-time classes, message maps) and its dialogs:

- `triview` CTRIView, the window the game draws in. `childwnd` CTRIWnd around it and CTRIStatusBar. `mainfrm` CMainFrame.
  `doc` CTRIDoc, a saved game. `doctempl` makes these. `app` the program, with the menu's commands. `hellapp` is the program again:
  what is Hellbender's alone, on top of what looks like a part made for more than one game (the CTRI classes).
- `ui` dialogs with a picture behind them and controls that draw themselves. `options` the pages of the options. `netdlg` the
  dialogs before a game, most for the net. `dplay` those for DirectPlay's kinds of connection. `netplay` DirectPlay itself.
- `window` is what the C files ask of the window: frame, colors, display, films, loading window. Much of it is called by nothing.
- `direct3d.cpp` is DirectDraw and Direct3D with execute buffers. The first interfaces, so the headers of 4.1 do not have them:
  `direct3d.h` has the parts the game uses. It was C++: its variables without a value lie in `.bss` like a C++ file's, and
  `GUID adapterId = noGuid` is done by code before the start, which C does not have. It has all 14 GUIDs of `ddraw.h` and `d3d.h`.
- MFC's own functions and classes are used, not Windows' (`CRect`, `KillTimer`, `GetEntryCount`). In `sizeWindow` this and a test
  whose two arms do the same took the difference from 158 instructions to 6.
- The width in `CUISwitch::load` is a `LONG`, and `readNumbers`, which it has in place, gets it as an `int *`. The compiler does not keep such a variable in a
  register, and the program has it in memory: 52 instructions off before, 4 at best now.
- `load` of CUISwitch and CUIShapedButton have loops that look at their end first and jump back, which the compiler only makes of
  `while (1)` with a `break`.

What is not the game's
----------------------
- `library.txt` (made by `libmap.py`): 1,766 pieces, 234,194 bytes, of LIBCMT.LIB and NAFXCW.LIB. All of it lies from 4aba10 on.
  What it does not cover there are the jumps to Windows' functions and small pieces that clean up after exceptions.
- 4a9640-4ab9c0, 9,088 bytes, is DirectPlay's own code, linked in from a library of three files: `dplaydll.cpp`, `dllmain.c` and
  `dplayobj.cpp`, written from the program.
  See below.
- Among the C++ files stand small functions, `sub_...` in `functions.txt`, that the compiler makes itself: they clean up after
  exceptions. They belong to the function before them, and `matchwin.py` counts them so.

DirectPlay's own code
---------------------
`dplaydll` (4a9640), `dllmain` (4a9f00) and `dplayobj` (4a9f30) are, as far as the program shows, the code of Microsoft's DPLAY.DLL of 1995/96, not a
sample of the SDK. They stood in a library, not among the game's objects: only so `playInstance` comes to lie where the program has it.
What speaks for Microsoft's code:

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
`MASM_DIR=... python decomp/tools/linkwin.py hellbender --all FILE [-v]` links with LINK 3.10 of Visual C++ 4.1, in the order of
`objects.txt`. All 85 files take part themselves, none has a stand-in, and no name is missing. The result was not run.

The C files say themselves which variables they have, with sizes and values. `variables.txt` has only three lines left, for things that
are the game's contents: the spoken phrases, the small font and the cockpit's welcome.

| Section | Ours | The program's | |
|---|---|---|---|
| `.text` | 957,849 | 958,057 | see below |
| `.rdata` | 84,136 | 84,136 | the same but for 8 words of the debug directory (times, sizes, places) |
| `.data` | 3,634,592 | 3,638,112 | 92,864 of the 92,884 bytes with values the same, in the same order |
| `.idata` | 12,924 | 12,924 | the same in every byte; needs Visual C++ 2.0's LIB in `vc20` |
| `.rsrc` | 368,920 | 368,920 | taken from the program |

`.text` was 192 bytes longer than the program's. The reason was not the length of the functions that differ, but functions that the program
doesn't have: three small ones for the light of a corner in ground.c, `clamp` in steering.c and `drawBlip3D` in navtarg.c were put in place
everywhere, but as they were not `static`, a copy stayed behind. They are `static` now. The other way round, the program has a `lampTexture`
of its own that nothing calls (48bd10), so it is no `__inline` function. (That `drawBlip3D` was there at all is a guess.)
(It had been 176 before `lineHitsEnemy` became 16 bytes shorter, `lineHitsPlane` and `subModel` 16 longer, by new wordings and another number.)
What is left are the functions that are not the same: 48 bytes too few `drawShipStatus`; 32 too few `CGatherDialog::OnTimer`
`findCavernWay`; 16 too few `CTRIApp::showFrame` `CTRIApp::askOptions` `lineHitsEnemy` `wallBetween` `processPlayerShip` `drawFace3D`
`followCourseAttitude` `distanceToCourse` `findWay` `markGoal` `sendPosition` `logicBackAndRam` `roomPastBox` `isInPart` `hitObstacle`
`CUISwitch::load` `steerMissile` `fireSpreads` `trackTarget`; 16 too many `briefEnemy` `inSameTriangle` `lineHitsPlane` `processNav`
`cavernSquareKind` `subModel` `feedWaveOut` `buildSpans` `measureTextModel` `CPicture::draw` `addMine` `createWindowsPalette`.

(An address counts as the same wherever it points.) What is left in `.data` are an empty text in
`readTextureAnim`, two in powerup.c and the order of the C library's; behind them, rooms between the common variables that nothing refers to.
`.idata` has one
empty entry more behind the list of DLLs than libraries of 4.1 give: one of the libraries for DDRAW.DLL and SMACKW32.DLL was made by
an older LIB (with 2.0's for either, or for both, the result is the same, so which one is open). The order of the imports is right once the linker
gets Microsoft's `qsort` (docs/FURY3.md).

`stdafx.h` begins with `#define VC_EXTRALEAN`, as Visual C++'s wizard writes it: only with it are `InitInstance`, `PumpMessage`, the destructors
and the functions with `KillTimer` right at once. The header isn't quite the original's yet: `PreTranslateMessage` is right only with one more of
MFC's headers, which others then lose by.

What the layout proved:

- Each object file has its floating point numbers in `.rdata`, each number once, in the order in which the source first has them. So
  numbers that two functions share prove that they are in one file: `matrixAngles` belongs to `textmodel`, not to `shadowtex`, and the angles
  at the front of `steering` to the enemies' logic. A `0` that is compared with a `float` is a number of 4 bytes there and `0.0` one of 8, though the
  code is often the same: that is how `angleOfVector` and `scaleVector` got their `0.0`, and `playerSees` and `enemySees` came out right.
- `childwnd` was two files: CTRIStatusBar has its own, before CTRIWnd.
- The keys that the options page changes (578f48 on) are common variables, so a C file defines them. `keysChanged` (50d75c),
  `listedPlayers`, `shipTaken` and `shipNames` (503bc8-504234) have values in C files, window's and the net game's.
- `netSessionName` lies between two variables of `netdlg` and has 33 to 40 bytes, so it is defined there.
- 512cd8 is CMainFrame's run-time class, so `mainfrm` begins at 49df60.
- The game's `messageText` and the one of `direct3d` are two variables, 0x50 and 0x200 bytes.

The files
---------
The variables and texts in `.data` have the same order as the code, from 500210 to 512550. In each file's part the
variables come first and the texts after them, so a variable after a text shows where a file begins. The texts stand in the order of
the source, each as often as it is written there, also those in code that the compiler throws away. So they show the order of the
functions and of the `case`s, and whether a text was written twice or a small function was put in place: `oldFace` and `oldPairs` have
theirs from one function (`complain`), `receiveCloak` takes its sound from the table of weapons. Small functions are put in place even
where they are defined later in the file; every C file has its functions in the program's order. `objects.txt` has the
files in their order, and for each border whether it is proven that way or taken from the other games.

What the source showed
----------------------
- The ship has three stores, which the instruments' labels name: ship energy, weapon energy (it fills the afterburner too) and shield energy, which makes hits weaker. Two keys move ship energy into the others.
- The cheat codes are stored enciphered; each letter is moved on by its place plus the number of the code. STEROID,
  MAXMEUP, IMSTUCK, FRAMEIT, IMPUMPD, AUNTEM1 to 8, URDEAD1 to 0, URAGONR and TOTLPWR do something; STPNSHP, SSMOKIN,
  SCOPEIT, URDUSTD, WORMIT9 and FREDJL5 are taken and ignored. Typing PICANTE turns on the developers' keys.
  A menu once had a command for each of the first 28 of 31 codes; the commands are still answered, but no menu has them. Their names
  (`OnCheatInvincible` and so on) say what `processCheatCodes` does with the number, for the ignored ones what Fury3's does.
- Level files have parts Fury3's lack; the program writes their titles itself: "!New ground additions" (height of the
  sky, courses, lamps), "@Redbook Audio Track", "=New Cinematic Info", "{ Weather" (1 snow, 2 rain, 4 lightning).
- Mistakes of the original are kept: `readNetPacket` gives Windows the address of its event where the event is meant,
  `moveSquareAlone` tests only x, `isInTriangle` compares with 0x1000 where 0x10000
  seems meant, the two maps pass `solidBox` an argument too many, `isInPart` compares y and z with x,
  `matrixAngles` takes 16383 for radians when something stands upright, `loadSample` reads a sample's bits two bytes too far on, `flyInFormation` calls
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
Three files, all theirs to the byte; whether the original had three or one the bytes do not tell. `video.asm` (49fc70-49ff20, 688 bytes: `copyTall` and `showFilmTall`, for a screen of 320x400 without
DirectDraw) and `joystick.asm` (49ff20-49ffb0, 144 bytes, the game port) are small. No compiler makes their code: `in` and `out` with a
byte in `ah` ready for the next, `pushad`, `loop`, a value kept in `ebp`, an `add` whose carry is the test.

49ffb0-4a95c7, 38,423 bytes, is `src/hellbender/texmap.asm`. With **MASM 6.11** every byte is the same. It is
Terminal Velocity's, 32-pixel lines included, taken further:

- A table of reciprocals takes the place of most divisions (`reciprocals`, 0xffffffff / n).
- New lines: with a light that changes along the line (`...Shaded...`), such a light and fog together, `lineDepthFog` (a model with
  one fog for all of it), `lineDepthOnly`. Their names are ours.
- The screen and the depth buffer are cleared 8 bytes at a time through the floating point unit.
- With Direct3D on, `clearFrame` and `clearWindow` hand over to it.
- `lineLitMaskedFine`, `lineDepth`, `linePerspective32`, `lineFog32`, `lineSky32` and `lineDepthShaded` are used by nothing.

In the C++ files one function has assembler in it: `setScreenColors` (4047e0, direct3d.cpp), marked there. For the first and the last
color it writes to the VGA card's ports. The program loads the port with `mov dx, ...` after the value, straight from memory with
`mov al, ...`; the compiler's `_outp` does not do that. It is the only assembler in the C++ files. The C files have it in
`fixMul`, `fixDiv` and `mulDiv` (matrix.h), `clipDiv` and `clipMul` (clip.c), `byteTimes` (mod.c) and `facesCamera` (render3d.c).

Names
-----
- 126 variables have their original names, from the keys `readIni` (42cc10) uses. `writeIni` agrees on the 80 we could
  check.
- 18 functions have their original names, from their own error messages: `logicFollowPath`, `heightAtGrid`,
  `enemyPtrToIndex` and so on. Some of those messages were copied from another function without changing the name;
  where a function gives two, we took the one before "unknown logic phase".
- The order of the variables without a value says something about the names of the rest. The compiler sorts each file's by a hash of the name:
  `h = h * 4 + (h >> 4) + c`, then `h ^ h >> 16`, of that the last 10 bits (tested with 900 names, all right; in C++ with the name as
  the linker sees it). `python decomp/tools/varnames.py [FILE]` tells how likely each of our names is the original's, and tests others.
  Of 520 names 15 are over 80% likely; with the names shuffled 4 are. Most of the 15 are `gameX1`-`gameY2`, `lightX`-`lightZ` and
  the matrix `s00`-`s22`. In the C++ files few of our names
  stand out (about 4 of 57 in `options`, 2 of 49 in `window`), so most of them are not the original ones.
  335 other names for variables in `globals.c` fitted no better than chance (22 good ones, 21 by chance), and no beginning
  of up to three letters puts the 41 new keys of `options.cpp` in order. So nothing was renamed.
- Error messages also name the MFC classes `CTRIView`, `CTRIDoc`, `CUIDialog` and `CUIFormView`.
- 64 of our names for its own functions are still a guess (132 before): mostly empty functions and virtual ones that nothing calls. Neither
  the code nor a text says what they were for. `emptyRadar1` and the like only tell their place.
- `pairs.txt` has the functions it shares with the other games.
- The developers left text dumps of 18 models in GAME.POD (`MODELS\*.TXT`), and labels in the level files. These are
  their names for the fields: see [NAMES.md](NAMES.md).

Random orders for the C functions that are left
-----------------------------------------------
41 functions, each with the variables of all headers and of its file in 384 random orders (`nearer.py --orders`), 20 of them at 200 orders more. Nothing here was changed in the source.

- Right at some order, so the wording can stand: `setWindowSize` at 12, `hitObstacle` and `drawNaviComp` at 1 each.
- In nearly all others nothing is missing or too much at some orders. The exceptions are `computeModelSize`, where one `call` is a call of itself and only read differently by the tool, and `steerEnemy`.
- Every instruction in its place at some order, so more likely another order than another wording: `drawGroundAndObjects`, `drawCavernAndObjects`, `loadCockpitPictures`, `fitCurve`, `joystickCalibrate`, `wallBetween`, `pushMatrixToward`, `fillPolygon`,
  `loadLevelFiles`, `placeSounds`, `subModel`, `missionBriefing`, `drawSpanPicture`, `drawGroundMap`, `drawCavernMap`, `playLevel`, `feedWaveOut`, `steerEnemy`, `drawSnow`.
- Some instructions in place at under 1% of the orders, so here another wording is worth looking for (the number is the instruction's place in the function):

| Function | What is never there |
|---|---|
| `loadEnemy` | 196-203: a loop that clears two fields counts down from 4 in `edx`, with the zero in `eax` |
| `loadGround` | 449-454: a second pointer, `ebx = esi + 2`, for what is written |
| `drawBox3d` | 484-494, 1064-1070: the places of several arrays on the stack |
| `drawDisplay` | 157, 160: `lea eax, [ecx+4]` and back into `ecx` |
| `logicTransportTakeoffLandLeave` | 242, 257, 266: the sides of three comparisons |
| `lineHitsEnemy` | 359, 360 |
| `drawObjectShadow` | 72, 88: `[edi+eax]` for `[eax+edi]`, as in the editor's `makeCityBlock`, where other loop counters solved it |
| `mixProLogic` | 10-35: a pointer that runs over the voices from their second half on |
| `initStick` | 43, 45; solved since by the order of statements, see above |
| `loadKeyframedAscModel` | 328-397, 681-692 (a `strcmp` with the constant first), 746, 757 |
| `loadAscModel` | 1487-1500: a loop with a pointer `edi` beside `esi` |
| `readTextModel` | 498, 500, 512: a zero in `ecx` |
| `hitParts` | 19-38: a count kept on the stack |
| `loadNav` | nearly every address with `esi` in it: another register for the place in the list |
| `trackTarget` | 74, 81, 146, 174-185: a number set to 2^26 on the stack and compared as float |
| `drawLine` | 28-62 |
| `setGameMode` | 12-21: a loop with two pointers that counts down |
| `flyInFormation` | 46-172: which of the values are kept in registers |
