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
**Microsoft Visual C++ 2.2**, as for Fury3: the linker's version is 2.55 in both. From Fury3's
source, not changed, 331 functions come out the same, 328 with all addresses (443 with the symbols' numbers moved,
`docs/FURY3.md`).
Two things make it easier than FURY3.EXE:

- It is not linked incrementally: no table of jumps, and hardly any free room between functions.
- What it shares with Fury3 has to be matched only once, where the source did not change in the eight months between.

What it is made of
------------------
Fury3's engine with an editor around it. Of its 671 functions before the run-time library (43f7a2):

- 496 pair with one of Fury3, 430 of them with the same number of instructions: `decomp/furyedit/pairs.txt`, made by
  `python decomp/tools/pair.py`.
- 175 have no pair. Most are the editor's own; some are engine functions that changed or that the pairing could not tell
  apart, and the texture mappers in assembly.

`decomp/furyedit/symbols.txt` has the names. Those of the editor's own functions are ours, from its menus, dialogs and
messages: `python decomp/tools/photex.py furyedit res` prints the menus and dialogs with their command numbers.

The editor
----------
`windowProc` (4067f0) passes menu commands to `windowCommand` (426a70). That does the work itself or sets a mode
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
| 16 | Tunnel Attack | 26e60 logicTunnelAttack | 411c00 logicTunnelAttack |
| 17 | Takeoff and escape | 27070 logicTakeoff | 411ee0 logicTakeoff |
| 18 | Falling Astroid | 270e0 logicAsteroid | 411f80 logicAsteroid |
| 19 | C-Nome | 27250 logicCNome | 412190 logicCNome |
| 20 | C-Nome Legs | 25de0 | 4100d0 |
| 21 | C-Nome Factory | 27470 logicCNomeFactory | 412400 logicCNomeFactory |
| 22 | Geiger Boss | 24a90 logicTargeting | 40e670 logicTargeting |
| 23 | Volcano Boss | 27700 logicVolcanoBoss | 412680 logicVolcanoBoss |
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
| 35 | Bob and attack | 26c60 logicStaticFiring | 413490 logicBobAndAttack |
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
