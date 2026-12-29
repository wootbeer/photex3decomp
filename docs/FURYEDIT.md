F!Zone
======

The target
----------
F!Zone (WizardWorks, 1996) is an add-on for Fury3: new levels, and the level editor. Of its programs two are Terminal
Reality's:

- `FURY3.EXE`: the one of the Fury3 CD, byte for byte. So F!Zone's game is Fury3's decomp ([FURY3.md](FURY3.md)); its
  levels are data (`FURYSE\FURYSE.POD`, `FURYSE.VOX`).
- `FURYEDIT.EXE`, the editor: 545,280 bytes, SHA-1 `c1897de62cfb82bf43769f1f1e8e0434f31f858f`, linked on 18 April 1996.
  This is what is decompiled here. Code at 401000 (297,934 bytes), entry 44189b. It has its relocations, no debug
  information. Put the installed F!Zone in `gamefiles/furyedit`.

The compiler
------------
**Microsoft Visual C++ 2.2**, `/O2`, as for Fury3 ([FURY3.md](FURY3.md) has its rules): the linker's version is 2.55 in both.
`python decomp/tools/matchwin.py furyedit` compiles `src/fury3` with the files of `src/furyedit` in place of those of the same
name, and compares with FURYEDIT.EXE:

- `matchwin.py` counts the 892 functions of the source. The program has 659 of them; the other 233 come with Fury3's files and are
  not in FURYEDIT.EXE, so they cannot be the same as anything. The counts below are therefore out of 659.
  `meaning.py furyedit` lists those that are not the same: 537 + 122 = 659.
- Without fillers **449** have the same code (101,214 bytes), 444 with all addresses. From Fury3's source alone it was 331 and 328.
- With a start number for each file, `decomp/furyedit/numbers.txt`, made by `python decomp/tools/startnumbers.py furyedit`: **535**
  with all addresses, 537 with the same code (146,726 bytes). These numbers are fillers, not evidence: they stand for symbols of headers that we
  don't know.
- With more fillers, between the functions, `decomp/furyedit/between.txt`: **623** (198,967 bytes), all with all addresses; 32 of the 49 files with C are completely right then. (It was 545 and 626 before three
  functions got a variable more; see docs/FURY3.md.) It is made by `python decomp/tools/betweennumbers.py`; docs/FURY3.md tells how much such a match says. The last six before `renderShadow` came only by its
  `--look` and `--climb`, which search far more, so they say less than the others that their source is right. The last six of all (`steerShip`,
  `editEnemies`, `initGraphics`, `groundHeight`, `logicFlying`, `logicGroundDumb`) came by `--totals`, `steerShip` by the headers' order too.

The 115 that were not the same with one number for each file, by what they needed (`renderShadow` came later, see the end):

| | | |
|---|---|---|
| Fillers between the functions, all in one build | 69 | `between.txt` |
| Another start number of the file, or that and tried alone in it | 28 | found by some 640 tries of all three numbers for each file. Alone: `logicTargeting`, `translateMixTable`, `playModRow`, `drawMapDot` (since then in the whole file too), `drawCompassArrow`, `makeCityBlock`, `computeTunnelSectionPoints`, `groundHeight`, `drawSkyStars`, `drawTunnelExit`. The other functions of the file were only declared, so it isn't shown that the whole file can have it |
| Another order of `game.h` | 2 | `setWindowSize`, `textureGround`: right with three or four variables declared before the others. The order in `game.h` is a guess of ours |
| Right at nothing that was tried | 16 | see the end |

Two things make it easier than FURY3.EXE:

- It is not linked incrementally: no table of jumps, and hardly any free room between functions.
- What it shares with Fury3 has to be matched only once, where the source did not change in the eight months between.

What it is made of
------------------
Fury3's engine with an editor around it, 54 object files before the run-time library (43f7a2): `decomp/furyedit/objects.txt` has
where each begins, and whether that is proven. The order is another than in Fury3. Proven borders are those where the variables
show one: each file's variables with a value and its strings stand together in .data, those without one together in .bss, in the
reverse order of the files. Three files are only the editor's: `filemgr.c`, `editor.c` and `fractal.c`.

`src/furyedit` has these three, and a copy of a Fury3 file where at least one function of it differs. A first comment in each says
what is different. Of the 681 functions 21 are assembler, and two are the parts of an
exception filter in `AppInit`. The others:

| File | Same | Changed | Own | The changed ones |
|---|---|---|---|---|
| joystick | all | | | assembler, every byte the same |
| texmap | all | | | assembler, every byte the same |
| model | 2/3 | 3/3 | 2/2 | `loadModel`, `freeModel`, `loadPartialModel` |
| cockpit | 5/5 |  |  |  |
| window | 18/18 | 7/7 |  | `openSoundOrFilm`, `showSplash`, `AppWndProc`, `AppExit`, `textMode`, `AppInit`, `closeSplash` |
| video | 4/4 |  |  |  |
| enemy | 68/70 | 2/2 |  | `modelCorner`, `logicFactory` |
| movie | 3/3 | 2/2 |  | `playVideo`, `filmMenu` |
| joyapi | 3/3 |  |  |  |
| view | 3/3 | 1/1 |  | `setCockpitView` |
| weapon | 12/12 |  |  |  |
| main | 3/3 | 2/2 | 1/1 | `gameMain`, `shutdownGame` |
| filemgr |  |  | 15/15 |  |
| pcx | 2/2 |  |  |  |
| ini | 3/3 | 1/1 |  | `readIni` |
| editor |  |  | 62/62 |  |
| sky | 11/12 |  |  |  |
| textanim | 3/3 |  |  |  |
| render3d | 46/48 | 1/1 |  | `drawModel` |
| title | 6/6 | 5/5 |  | `showLoadingLevel`, `showIntro`, `benchmark`, `fadeInScreen`, `lowMemoryNoMusic` |
| tunnelnav | 1/1 |  |  |  |
| shadow | 3/3 |  |  |  |
| menu | 19/19 | 8/8 | 13/13 | `getSavedFileName`, `askOpenLevel`, `updateMenu`, `AppCommand`, `loadMenuBackground`, `loadMenuMusic`, `playNextDemo`, `playMenu` |
| game | 8/8 | 1/1 |  | `drawMessage` |
| navtarg | 14/15 | 1/1 |  | `drawSatelliteMap` |
| initpow | 1/1 |  |  |  |
| pod | 4/4 | 1/1 | 2/2 | `initPod` |
| keyframe | 2/3 |  |  |  |
| mod | 12/12 |  |  |  |
| texture | 7/7 |  |  |  |
| state | 3/3 |  |  |  |
| cockmdl | 2/2 |  |  |  |
| ship | 13/14 |  |  |  |
| sound | 16/17 |  |  |  |
| matrix | 14/15 |  |  |  |
| path | 1/1 |  |  |  |
| sfx | 6/7 |  |  |  |
| tunnel | 58/59 | 0/1 |  | `randomTunnel` |
| control | 0/1 | 1/1 |  | `processPlayerShip` |
| clip | 14/14 |  |  |  |
| ground | 24/24 | 1/1 | 1/1 | `drawGroundTile` |
| nav | 4/4 |  |  |  |
| level | 8/8 |  |  |  |
| font | 27/27 | 6/6 |  | `drawText`, `drawLetter`, `drawBrightLetter`, `loadFogTable`, `saveFogTable`, `loadLightTable` |
| timer | 8/8 |  |  |  |
| powerup | 10/10 |  |  |  |
| object | 10/11 |  |  |  |
| net | 8/8 |  |  |  |
| input | 1/1 | 1/1 | 2/2 | `getString` |
| mouse | 6/6 | 1/1 |  | `clearMouseButtons` |
| fractal |  |  | 4/4 |  |
| **all** | 496/511 | 45/46 | 102/102 | and 21 in assembler |

"Same" is Fury3's source without a change of what it does; for those that don't come out the same it is an assumption, from the same calls,
strings and numbers. Eleven were right in Fury3 at some number and in the editor at none (`renderShadow` is no longer one of them), so they may be worded otherwise in the
editor: `resetEnemy`, `enemyShoots`, `drawSomeStars`, `drawPlanetMap`, `renderShadow`, `subModel`, `wipe`, `computeModelSize`, `loadSample`,
`moveFreely`, `hitObstacle`. `drawTunnelObjects` has one variable less than Fury3's, as in Hellbender: so it is right in the editor, and not in
Fury3. "Changed" is a function of Fury3 that the editor has otherwise. The numbers
are: come out the same with all addresses at one or more of the numbers tried, or another order of `game.h` (docs/FURY3.md) / all.

`/O2` has every function apart for the linker, which leaves out those that nothing calls. So a function of Fury3 that is not in
the editor may have been in its source all the same, and the copies keep them (joystick set-up, demos, network).

`decomp/furyedit/symbols.txt` has the names, `decomp/names.txt` the reasons. Those of the editor's own functions are ours, from
its menus, dialogs and messages: `python decomp/tools/photex.py furyedit res` prints the menus and dialogs with their command
numbers. `decomp/furyedit/pairs.txt`, made by `pair.py` before there was source, has the same function in Fury3 and here by the look
of the code; where it differs from symbols.txt it is wrong (its `newGame` at 4253e0 is `newLevel`).

What the editor changed in Fury3's files
----------------------------------------
- The small letters are 6 wide and 7 high (Fury3: 8 high), so everything that writes lines is changed: `font.c`, `title.c`,
  `game.c`, `navtarg.c`, the dialogs.
- The camera can stand away from the ship (`view.c`, `editOffset`), the ground can be drawn with the edges of its squares
  (`ground.c`), and a mouse click is put in a queue of 32 (`window.c`, `mouse.c`).
- Every model that is read or freed is written into MODEL.MR (`model.c`). `modelCorner` looks if the corner is there.
- It has its own list of pods, makes the directories that it writes to, and can go through the files of the pods by directory and
  extension (`pod.c`).
- It shows no films (`movie.c`), and at the end it removes POD.INI and MISSION.INI (`window.c`).
- `processPlayerShip` has keys of the makers: L and S read and write the ship's place in MRGL.MOD, Z turns the developer's keys on and off.
- `randomTunnel`, in Fury3 a tunnel made by chance, makes one of 90 sections with one texture.
- The game itself can still be played in it, up to the menus of Fury3.

The editor
----------
`AppWndProc` (4067f0) passes menu commands to `AppCommand` (426a70). That does the work itself or sets a mode
(5c35e4) and a key (5c8a24, as if it had been typed). `editLevel` (418da0) is the editor's main loop: it turns the mode
into a key and calls the tool for it. The program still has tools without a menu item, only a key.

| Menu | Function |
|---|---|
| New Level | 4253e0 newLevel: 414f80 createLevelFiles, 4145e0 copyTerrain, 43f5c0 makeFractalGround |
| Open Level | 424590 askOpenLevel, then 418da0 editLevel |
| Build Custom Pod | 414a00 buildCustomPod |
| Play Fury3 | 4251b0 playFury3: writes POD.INI and MISSION.INI, then starts FURY3.EXE |
| Ground Altitude Editor | 41a3b0 groundAltitudeEditor |
| Texture Placement Editor | 419de0 texturePlacementEditor |
| Tunnel Editor | 41ed60 tunnelEditor |
| Tunnel Segment Editor | 41b0b0 tunnelSegmentEditor |
| Enemy Editor | 416da0 enemyEditor |
| Place Enemies | 4186d0 placeEnemies |
| Move/Delete Enemies | 41bf10 editEnemies |
| Place PowerUps | 41d460 placePowerUps |
| Move/Delete PowerUps | 41d840 editPowerUps |
| Place Navigation Points | 41d170 navEditor |
| (no item) | 41db30 textureAnimEditor |
| (no item, key T) | 41efd0 emptyTunnelTool: does nothing |
| (File Manager, a command without an item) | 412a70 fileManager: makes, unpacks and lists .PODs, describes a mission |

What an enemy does
------------------
The editor has a list of 43 kinds of behaviour (5c35f8). The number is in the enemy's definition (at 0xc), and both
Terminal Velocity (table at 2855c) and Fury3 (413970, table at 413dc0) jump by it to 43 places. The functions
below are the first that each of those calls; most then call a second one that several share (25de0 / 4100d0 or
25e40 / 410150). An empty place does its work without one.

| | Editor | Terminal Velocity | Fury3 |
|---|---|---|---|
| 0 | Ground/Static | 25de0 | 4100d0 |
| 1 | Ground/Targeting (Smart) | 24a90 logicTargeting | 40e670 logicTargeting |
| 2 | Flying (Dumb) | 25110 logicFlyingDumb | 40ef50 logicFlyingDumb |
| 3 | Ground/Targeting (Dumb) | 25c50 logicGroundDumb | 40fec0 logicGroundDumb |
| 4 | Flying (Smart) | 252d0 logicFlying | 40f170 logicFlying |
| 5 | Spin Bank for Drill | 25de0 | 410080 logicSpinForDrill |
| 6 | Sphere Boss (Smart) | 24a90 logicTargeting | 40e670 logicTargeting |
| 7 | Flying Attack/Retreat (Smart) | 25810 logicAttackRetreat | 40f9d0 logicAttackRetreat |
| 8 | CISHIP split (Smart) | 25810 logicAttackRetreat | 40f9d0 logicAttackRetreat |
| 9 | Ground/Static/Ruin |  | 410380 logicRuin |
| 10 | Target heading (Smart) | 26030 logicTargetHeading | 4103b0 logicTargetHeading |
| 11 | Target pitch (Smart) | 26150 logicTargetPitch | 410520 logicTargetPitch |
| 12 | Core Boss (Smart) | 268f0 logicCoreBoss | 4114f0 logicCoreBoss |
| 13 | City Boss (Smart) | 26ac0 logicCityBoss | 411760 logicCityBoss |
| 14 | Static Firing (Smart) | 26c60 logicStaticFiring | 411990 logicStaticFiring |
| 15 | Sitting Duck | 25de0 | 4100d0 |
| 16 | Tunnel Attack | 26e60 tunnelAttack | 411c00 tunnelAttack |
| 17 | Takeoff and escape | 27070 logicTakeoff | 411ee0 logicTakeoff |
| 18 | Falling Astroid | 270e0 logicAsteroid | 411f80 logicAsteroid |
| 19 | C-Nome | 27250 logicCNome | 412190 logicCNome |
| 20 | C-Nome Legs | 25de0 | 4100d0 |
| 21 | C-Nome Factory | 27470 logicCNomeFactory | 412400 logicCNomeFactory |
| 22 | Geiger Boss | 24a90 logicTargeting | 40e670 logicTargeting |
| 23 | Volcano Boss | 27700 volcanoBossLogic | 412680 volcanoBossLogic |
| 24 | Volcano | 25de0 | 4100d0 |
| 25 | Missile | 278a0 logicMissile | 412880 logicMissile |
| 26 | Bob | 27980 logicBob | 4129a0 logicBob |
| 27 | Alien Boss | 27a20 logicAlienBoss | 412a50 logicAlienBoss |
| 28 | Canyon Boss 1 | 27d10 logicCanyonBoss | 412df0 logicCanyonBoss |
| 29 | Canyon Boss 2 | 25810 logicAttackRetreat | 40f9d0 logicAttackRetreat |
| 30 | Lava Man | 27bc0 logicLavaMan | 412c50 logicLavaMan |
| 31 | Artic Boss | 26c60 logicStaticFiring | 412ec0 logicArcticBoss |
| 32 | Helicopter | 27df0 logicHelicopter | 412f10 logicHelicopter |
| 33 | Tree |  | 413410 logicTree |
| 34 | Ceiling Static | 3cad0 | 413460 logicCeilingStatic |
| 35 | Bob and attack | 26c60 logicStaticFiring | 413490 logicBobAttack |
| 36 | Forward drive | 28130 logicForwardDrive | 4134c0 logicForwardDrive |
| 37 | Falling stalag | 281b0 logicStalagmite | 413590 logicStalagmite |
| 38 | Attack/Retreat below sky | 25810 logicAttackRetreat | 40f9d0 logicAttackRetreat |
| 39 | Attack/Retreat above sky | 25810 logicAttackRetreat | 40f9d0 logicAttackRetreat |
| 40 | Bob above sky | 27980 logicBob | 4129a0 logicBob |
| 41 | Factory (fireSpeed=time,thrust=type) | 28330 logicFactory | 413730 logicFactory |
| 42 | Anubis (thrustSpeed = frame #) | 26c60 logicStaticFiring | 413930 logicAnubis |

Other lists
-----------
- Kinds of target (5c36b8): Air Enemy, Bunker, Ground Enemy, Ground Other, None.
- What stands in a tunnel (5c36d0), from 0: None, Doorway, Red closed door, Red blown open door, Beam on top / bot /
  left / right, Sliding door right / left / top / bot, Half beam on top / bot / left / right, Rotating bot half beam,
  Rotating quarter beam (Q1 open), Fan, Jaws top and bot, Jaws left and right, Twisted beam on top / bot / left / right,
  Electric Field, Crystal top / bop / left / right, Iris.
- Shots (5c16f8), from 0: Purple Laser, ServoKinetic Laser, Dispersion Cannon 14, Rapid-Fire Laser 20, Fire Ball, Green
  Laser, Red Laser, Blue Laser, Bullet, Purple Ball for Mine, Blue Fire Ball for Artic, Gold Ball for Canyon, Atom Weapon
  for Asteroid, Purple Ring, Boss W6, Boss W7, Boss W8, Enemy Missile, Dead-On Missile, Viper, Bion Fury Missile, F3,
  Turbo Thrust.

The link
--------
`MASM_DIR=... python decomp/tools/linkwin.py furyedit [-v]` links the editor with LINK 2.55 (`/subsystem:windows /incremental:no`)
and compares it with FURYEDIT.EXE:

| | Ours | |
|---|---|---|
| `.bss` | the same | all 355 variables that both name are at their place |
| `.data` | the same size | all 338 variables at their place; five strings stand elsewhere, which moves 1,705 bytes |
| `.text` | 32 bytes shorter | 18 functions have another size and move what follows, see below |
| `.rdata` | 24 bytes shorter | three constants that nothing in the program uses are lacking, see below |
| `.idata` | the same | the same in every byte: all five libraries are from Visual C++ 2.0 |
| `.rsrc` | the same, but for the times in it | **taken from your own FURYEDIT.EXE** for the time of the link |
| `.reloc` | shorter | follows the code |

As for Fury3 the tool puts variables in the program's order (26 files), since our names don't give it, and takes the small font from
the program.

What the places showed, all corrected in the source:

- Arrays: `textureList` has 3,072 names, `levelStages` 128, `pilotName` and `selectedModel` 40 bytes, `faceClippedTop` 32 corners
  as in Terminal Velocity (Fury3's file says 64), `dataDirectory` 256. `editX`, `editY`, `editZ` are three ints.
- `explosionPicture1` and `2` are one array of two: a pointer, an int and the name, 32 bytes each. Each name then has 24 bytes, so
  nothing overflows. Fury3 has the same bytes; its file still says otherwise. Terminal Velocity's two names are 24 bytes apart, as in
  its GROUNDTEXTURE (likely).
- The menu still has the variables and lists of Fury3's dialogs for the keys; only functions that nothing calls use them (see below).
- At first the editor makes room for 128 small textures, and `svgaFlag` and the finer textures are on.
- `respawnEnemy` does without the message if there is nothing to copy.
- Unused, `unused...`: 17,000 bytes of static variables in menu.c or a file behind it, 13 masks in ground.c, 16 bytes in nav.c, and single ints.
  Which file has the 17,000 bytes is not known. They were 17,008, which put `saveDirectory`, the three `product...` names, `chosenFileName` and `oldFileName` 256 bytes too low and `loadingSteps` 8 too high.
  The table above did not show it, since the linker's map has no static variables; the run beside the original did.

Run beside the original
-----------------------
`python decomp/tools/editrun.py OURS.EXE FOLDER e:city.lvl` runs FURYEDIT.EXE and ours the same way, as `samerun.py` does for the game (FURY3.md), and compares every
picture, the enemies, the ground's heights and squares, .data and .bss, which functions were called, and every file that is written. It opens a level, starts each tool that the level has, gives it keys, letters, mouse
clicks and answers by chance (the same in both), saves its work, and closes and saves the level.

| Run, with the fillers for 620 functions | Pictures compared |
|---|---|
| 11 levels outside with their nine tools: ground, squares, enemies, power-ups, navigation points, tunnels | 10,960 |
| 5 tunnels with their tools | 3,690 |
| three new levels, and a pod of one's own | 5,782 |
| the seven lines of the file manager | 4,120 |
| both ways to start Fury3, About and Help | 88 |

**No difference** in any picture, enemy or height, and all files are the same byte for byte, 9 to 85 for each run. The first run did show one: variables of menu.c stood 256 bytes too low
in ours (see "What the places showed"), which changed nothing that was seen. In .data and .bss now differ:

- what Windows gives: handles of the window, the thread's number, and at times those of open files. So they do with the original against itself.
- in `objects` the address of the function that draws a power-up, as `.text` is shorter in ours (looked up word for word in one of the tunnels, and with the
  source of `resetEnemy` and `drawTunnel` changed at picture 1,300 of `terran.lvl` and a new level: 43dc50 for 43dd40, four times, and otherwise only what Windows gives; 2,635 pictures, no difference).

Of the original two faults were seen, both the same in ours. `createTunnel` never sets the height of a new tunnel's two ends, so what is left on the stack goes into the .TDF: the original does not even write the same file
twice. For the comparison the stack is cleared before it in both. And placing enemies in a new level that has no kinds of enemies yet ends the editor with "Bad MRGL type".

How much the test sees: with 2 instead of 1 as the step in which the ground rises, the heights differ in `city.lvl` as soon as the key is pressed, and the picture one later. But the size of the brush up to 4 instead of
5 was not seen, since the key was not pressed often enough. 463 of the 687 functions were called. Of the 39 that are wrong ten were not: `drawFloorSquare`, `enemyShoots`, `fillBuffer`, `loadSample`, `logicFlying`, `logicFlyingDumb`,
`logicGroundDumb`, `playModRow`, `respawnEnemy` and `steerShip`. Not run: sound, joystick, `textureAnimEditor`, which no line of the menu
starts, and the dialogs for files, whose answers are given to the program. The editor has no game of its own: "Play" writes POD.INI and MISSION.INI
and starts FURY3.EXE, which was not there in the runs, so only the two files were compared.

The strings of a function stand in `.data` from its last to its first. So `buildTextureList` has its good case first, and the last case of
`enemyEditor` is '0'. "Level not found!" in
`editLevel` stands as if it were written before the main loop; three wordings with it there give other code, so that is open.

Functions that nothing calls
----------------------------
The linker leaves them out, but they leave traces:

- **The order of the imports.** The linker sorts them by DLL with `qsort`, which is not stable: the order inside a DLL depends on how
  many functions each file asked for, those included that only a left-out function calls. With Fury3's dialogs for options, keys, joystick, saving
  and pilots in `menu.c`, as in Fury3's own, all 152 are at their place; without them 57 were. Nothing was chosen for that: it is every
  function that Fury3's `menu.c` has and the editor's lacked. One more function of `menu.c` now comes out right without a filler.
- **Variables with a value**, which stay: `loginAngle` of `briefing.c` between `texture` and `state`, and the six of `demo.c` between `ground` and
  `nav`, where Fury3 has it too. We had taken them for unused variables of `state.c` and `nav.c`. `objects.txt` has both files with a # .
- **Constants**, which stay too: 10430.378 of `briefing.c`.

`joyconf.c` and `showFrame` in `window.c` have to be there because others call them (guessed: where `joyconf` stands).

Some traces are of functions that we don't have, and have not made up:

- In `editor.c`, between `tunnelSegmentEditor` and `editEnemies`, one with the texts "Not enough memory to continue.", "Sect %d,%d" and "Click
  on :". `viewTunnelMap` has the same three, so it was probably its like, for placing something else on the map.
- In `editor.c`, between `placeEnemies` and `tunnelSegmentEditor`, one with the constant 360, and 0 and 720 as floats (likely; the same eight
  bytes could be one double, 20 * 2^64).
- In `fractal.c`, between `smoothGround` and `makeFractalGround`, one that asks "Smoothing (0-255): ".
- Between `control` and `nav`, one with the constant 65536.

The first and the third, and `editLevel`'s string, are all that `.data` differs by.

Beside the imports, only the constants say something of this kind. The strings of a left-out function are seen above; the order of the code
says nothing, since the linker leaves no trace of what it takes out.

The bytes that are lacking
--------------------------
`.text`, 32 bytes. Each function is rounded up to 16 bytes. These had another room than in the program, before `pickOnMap` was right and the numbers changed, and their sum was the 32. Now it is 80:

| | |
|---|---|
| Shorter | `textureGround` 48, `hitObstacle` 48; `resetEnemy`, `logicFlyingDumb`, `enemyGunShoots`, `logicTree`, `makeCityBlock`, `drawPlanetMap`, `placeObjects` 16 each |
| Longer | `pickOnMap` 32, `drawGroundTile` 32; `respawnEnemy`, `drawMapSquare`, `drawSomeStars`, `subModel`, `fillBuffer`, `groundHeight`, `translateLightTable` 16 each |

Twelve of the 18 have the right size at another number, or with fillers between the functions, or `textureGround` with another order of `game.h`.
The other six are at the end, under those right at nothing tried.

`.rdata`, 24 bytes: 5bf088 (the constant 360), 5bf090 (0 and 720 as floats) and 5bf100 (65536), 8 bytes each. No code in the program
reads them. They are of the functions above that the linker left out, so we have nothing to correct.

Constants
---------
The compiler puts each floating point number once into an object file, and the linker does not join those of two files. So two functions
that use the same address are of one file, and two addresses with the same number are of two files. `python decomp/tools/constants.py GAME`
lists both for our borders. In the editor nothing speaks against them, and three of twelve neighbours are proven to be two files: enemy and
weapon, editor and title, matrix and tunnel. In Fury3 four are: enemy and weapon, game and keyframe, ship and matrix, matrix and tunnel.

What is open
------------
Sixteen functions, now fifteen, came out right at no number, in no place and with no order of `game.h` that was tried:

- Eleven are Fury3's and right there (the list under the table): the choice of registers, or the order of a comparison, differs.
- `steerShip` and `closeSoundBuffers` are right in Fury3 only with another order of `game.h`. Since `lowestThrottle` comes before `shield`, `steerShip` is right in both with fillers. What the functions of
  both programs ask of that order, and what not, is in docs/FURY3.md.
- `pushTurnedMatrix`: 4 instructions at best, registers of single sums; open in Fury3 too. `keyFrame` was one of these until the order of its variables was changed; it is right at 2 of 288 numbers now (docs/FURY3.md).
- `randomTunnel`, changed in the editor, was the third. It is right at 7 of 300 numbers with Hellbender's declarations, and at none of 300 with Fury3's. What looks left over
  in it is in the program: `x` and `y` by `rand` and then 0, a `kind` that is always 0 and still goes to the `switch`, and the number that `sprintf` gets and does not use.

`translateMixTable`, `displayMapBackground`, `drawPlanetMap`, `resetEnemy` and `drawTunnel` are right at some numbers in both programs since their wording was changed (the table in docs/FURY3.md).
`playSpecialLevels` was right at 1 of 64 start numbers, the one we had. With `missions` declared before `pods` it is right at 63 of 64. `writeCustomPods`, which begins alike, needs the other order. `createTunnelShape` has its variables in the order in which they are set now:
right at 7 of 256 orders, 5 before, and nearer on average (2.90 for 3.54, mean of log(1 + differing instructions)). `enemyGunShoots` is in docs/FURY3.md.

`logicFlyingDumb` has its variables in another order than in Fury3: here it is right at 6 of 90 numbers with it and at none with Fury3's order. Fury3's own is right with this one
at 2 of 90 only, with its own at about 30. So this order is a trial, and the common one is still to be found.

Of the 37 that are wrong with the fillers `pushTurnedMatrix` was right nowhere. The others were right in Fury3 with the same source,
or at some number here. docs/FURY3.md has a table of them, with how often each is right at random numbers and what is left. In two of them, `enemyGunShoots` and `hitObstacle`, an instruction more
or less is there at every number. That follows from the choice of registers; both are right in Fury3 from the same text.
`betweennumbers.py --fewest` brought the lines of `between.txt` from 144 to 129 for the 626 functions of then.

`renderShadow` was one of the eleven. With `camera` declared first, and the variables that keep the scale, the centre and the eye in this order, it is right at some numbers in the editor, few of them (1 of 64),
and in Fury3 at a few more than before (49 of 64, 46 before). That is weak evidence: a trial wording.

`pickOnMap` was the seventeenth. The program keeps the left edge of the map in a register, and two variables of the frame that shrinks around a place on the stack, at the
same addresses as the two numbers that `sscanf` reads for the jump. So they are the same variables, and a variable whose address is taken stays out of the registers. With this, and `flash + i`
written out each time, it is right at half of the numbers tried.

`insertNavPoint` and `catalogPod` have the counter of their loop in the block that uses it: right at 66 of 192 numbers instead of 11, and 44 instead of 18.

In `filemgr.c`, `fractal.c`, `clip.c`, `pod.c`, `weapon.c`, `powerup.c`, `pcx.c` and `menu.c` every function is right at once with fillers between some of them
(`decomp/furyedit/between.txt`). So there only symbols are lacking between them.

**Wordings found by trying.** These say what the program does, but how they are written (the order of declarations, a value kept in a variable or
not) was chosen because it comes out the same: `groundHeight`, `drawTunnelObjects`, `drawGroundTile`, `loadTexture`, `textureGround`, `drawFloorSquare`,
`displayMapBackground`, `moveFreely`, `logicStaticFiring`, `drawTunnel`, `hitObstacle`, `setWindowSize`, `initGraphics`, `keyFrame`, `pickOnMap`, `renderShadow`, and the declarations of `randomTunnel` and of those listed in FURY3.md.
