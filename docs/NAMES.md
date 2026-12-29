Names from the manuals
======================

Weapons by key. Terminal Velocity's and Fury3's seven do nearly the same, slot by slot.

| Key | Terminal Velocity | Fury3 | Hellbender |
|---|---|---|---|
| ~ | | | Valkyrie cannon |
| 1 | PAC Plasma Assault Cannon | SKL ServoKinetic Laser | Dispersion cannon |
| 2 | ION Ion-Burst | DC14 Dispersion Cannon | ServoKinetic laser |
| 3 | RTL Rapid Targeting Laser | RFL20 Rapid-Fire Laser | Rapid-fire 500 laser |
| 4 | MAM Manually-Aimed Missile | DOM Dead-On Missile | Sledgehammer rocket |
| 5 | SAD Seek-And-Destroy | VIP Viper | Scorcher missile |
| 6 | SWT Shock Wave Torpedo | BFM Bion Fury Missile | Viper missile |
| 7 | DAM Discrete Annihilation Missile | FFF F3 | Legion missile |
| 8 | | | Independence missile |
| 9 | | | Hellion missile |
| 0 | | | Doomsday mine |

Terminal Velocity
-----------------
- Objectives: TGT target, TUN tunnel, XIT exit tunnel, CHK checkpoint, DUN departure unit, BOS boss.
- Cockpit: SECT, WEPN, DIST, AMMO, NAV; short range radar, long range radar, shield, throttle.
- Powerups: afterburner (FLY), shield, power core, invincibility, invisibility.
- Targets: air, mobile ground, immobile ground, bosses; bunkers, shield generators.
- Places: Ymir, Centauri III, Proxima Seven, Tei Tenga, Erigone, Moon Dagger, Crythania, Ositsho, Ceres, unknown body.
- Comm-bat (network play), Master, Dogfight, Team Dogfight, Arctic and Canyon teams, RemoteRidicule, macros.

Fury3
-----
- Display: Velocity Register, Shield Strength Register, Objective Tracker, Distance Indicator, Compass, Satellite Map.
- Views: Full Cockpit, Head-Up Display, No Instruments; Cockpit, Chase, Outside.
- PowerUps: Shield Boost, Shields Restored, Invincibility, Invisibility, Turbo Thrust.
- Places: Terran, L24-D, Ares, New Kroy, Sebek, Vestra, Tiamat, Fury.

Hellbender
----------
- Panels: Status display, Objective display, Compass, Navigation computer, Map display, Ship Status (hull, speed, turbo
  fuel), Energy Control (shield, main cell, weapon).
- Cloaking, beacon, headlight; energy and repair droid restores.

Kinds of goals
--------------
The numbers in the .NAV files, the same in all games, and what the cockpit calls them. Hellbender has more of them.

| Kind | In the source | Terminal Velocity | Hellbender | |
|---|---|---|---|---|
| 0 | GOAL_TARGET | TGT | TGT | |
| 1 | GOAL_TUNNEL | TUN | TUN | |
| 2 | GOAL_CHECKPOINT | CHK | CHK | |
| 3 | GOAL_JUMP_ZONE | DUN | JMP | |
| 4 | GOAL_EXIT | XIT | EXT | |
| 5 | GOAL_BOSS | BOS | GRD | in the levels: Robotic Simian Guardian, Death Ankh, Nyx (SHIP.NAV), FX4, Shiva |
| 6 | GOAL_START | STR | STR | |
| 7 | GOAL_SYNC_POINT | | | "Sync point: auto added": what follows waits until all before it is done |
| 8 | GOAL_DROP_BEACON | | RES | a rescue beacon for the prisons of Eyrie |
| 9 | GOAL_END | | | the end of the list |
| 10 | GOAL_WARP | | | to another place at once; in no level |
| 11 | GOAL_BEACON | | BCN | the player's own beacons |
| 12 | GOAL_ESCORT | | EST | Rishi's shuttle and the Coalition's on Iowah: the friendly enemies with logic 50 |
| 13 | GOAL_MESSAGE_POD | | MSG | the pod on Morbos |
| 14 | GOAL_DUEL | | TGT | the last fight with Nyx among the asteroids: the story goes on also for who loses it |
| 15 | GOAL_PLAYER | | PLY | another player |

Field names from Hellbender's files
-----------------------------------
In the developers' own words, from GAME.POD:

| File | Fields, in order |
|---|---|
| `MODELS\*.TXT`, model | frameCount, timePerFrame; materialCount; materialList; angle; center; magPower; partCount |
| the same, each part | partName; pivot; angleList; centerList; parent, partHP, legFlag; min; max; vertexCount, faceCount; vertexList; material and faceList |
| `DATA\*.CRS`, each course | numPoints, groundCourse, periodic; then the points |
| `DATA\*.DEF`, an enemy | NewHit; NewAtakRet; New2ndweapon; SFX; Path to follow; cannonDamage, laserDamage, missileDamage; Friendly flag; Escape and destroy sound files |
| `DATA\*.QKE` | Ground Quake Count, Entry; Box Quake Count, Entry; Additional quake info; Box quake switch info |
| `LEVELS\*.LVL`, the end | New story stuff; New ground additions; Redbook Audio Track; New Cinematic Info; Weather (0 none, 1 snow, 2 rain, 4 lightning, 6 rain and lightning) |

How locals and parameters are named
-----------------------------------
The programs hold no names of locals, so all of them are ours. The same thing has the same name in Terminal Velocity, Fury3, the editor and the C files of Hellbender:

- What points at one of a list is called by its type: `enemy`, `type` (ENEMYTYPE), `section`, `object`, `shot`, `missile`, `bomb`, `blast`, `flash`, `puff`, `part`, `powerUp`, `goal`, `shadow`, `face`, `texture`, `tunnel`, `voice`.
- `body` is a BODY that is filled in to stand for an enemy; `corner` and `corners` are places of a model, `place` any other, `normal` what stands upright on a face.
- `sinH`, `cosH`: sine and cosine of a heading; `sinA`, `cosA` of another angle. `pitchDelta`, `bankDelta`, `headingDelta`: how far a thing still has to turn. `distance`, or `range` where the function `distance` is called; `squared` before the root.
- `old...` keeps a value that is put back at the end. `command` is a model's command, `corners` its list of corners.
- Left short where everyone writes them so: `i`, `j`, `k`, `n`, `x`, `y`, `z`, `s` a text, `f` a file, `c` a letter, `r`, `g`, `b` a colour, `a` and `b` the two ends of an edge or two numbers.

Hellbender's C++ files follow the same rules, and besides:

- What comes from MFC, DirectX and Windows has the names of their documentation: `IDirect3DExecuteBuffer`, `D3DRENDERSTATE_...`, `DPERR_...`, `LPDPENUMPLAYERSCALLBACK`, `create` for a CREATESTRUCT, `hitTest`, `rop`. `result` is an HRESULT.
- `chosen` is the line of a list that the player has chosen, `combo` a CComboBox, `at` the place in a text, `entry` the number of a colour in a palette. `hardware` and `software` are what a 3D adapter can do itself and what Direct3D does for it.
- NETPLAYER (app.h) is PLAYER (game.h), and its fields have the same names. `pilot` gets DirectPlay's short name, `name` is the one shown and sent.
- Guesses there: `atTitle` (nothing is played, so the menu can start a game), `windowHidden`, `askPilot`, `askSession`, `waitAsHost` and `waitAsGuest` (from the dialogs they open), `disabledColor`, `labelledWidth`, `combined`. What only a number names (`v66` to `v78`, `message2029`) does nothing in this program.

Only guesses: some names of amounts (`across` and `along` in `hitObstacle`, `into` in `bounceFlyingPart`, `amount` in `briefEnemy`). `unused1c` in ENEMYTYPE is the second number of an enemy in the .DEF files, 0, 10 or 199; no program reads it again.

Players' guides
---------------
Read for names only, from the user; their text is not in this repository. What they say counts when the program agrees with it.

- Terminal Velocity FAQ 1.05, Adam Williamson (1995): the menus' key Z is a benchmark; what each cheat code does.
- "ALL of the Cheats, Debug Keys, Secret Keys, and Command Line Parameters", Rich Nagel: Terminal Velocity's hidden menus, -pause, -turbo, -hyper.
- Cheat codes for Fury3 (GameFAQs): WORMIT1 to 8 go to Terran, L24-D, Ares, New Kroy, Sebek, Vestra, Tiamat, Fury.
- Hellbender Unofficial Strategy Guide and FAQ, Kasey Chang (2004): the objectives of each level, the bosses, the places of the super
  weapon's eight pieces, the cheat codes. All its codes are in `cheatCodes`; IMSTUCK is `levelFinished`.

All of these, the three manuals and the help files were read a second time for the variables that nothing uses or reads, the empty functions and `freeObjects`: they name none of them. The radar's arrow of
the manual led to `triangleX` and `triangleY`; `showQuickHelpFlag`, `botCorners` and `faceClippedBottom` came from laying the games' data side by side (names.txt).
