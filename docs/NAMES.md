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

Players' guides
---------------
Read for names only, from the user; their text is not in this repository. What they say counts when the program agrees with it.

- Terminal Velocity FAQ 1.05, Adam Williamson (1995): the menus' key Z is a benchmark; what each cheat code does.
- "ALL of the Cheats, Debug Keys, Secret Keys, and Command Line Parameters", Rich Nagel: Terminal Velocity's hidden menus, -pause, -turbo, -hyper.
- Cheat codes for Fury3 (GameFAQs): WORMIT1 to 8 go to Terran, L24-D, Ares, New Kroy, Sebek, Vestra, Tiamat, Fury.
- Hellbender Unofficial Strategy Guide and FAQ, Kasey Chang (2004): the objectives of each level, the bosses, the places of the super
  weapon's eight pieces, the cheat codes. All its codes are in `cheatCodes`; IMSTUCK is `levelFinished`.
