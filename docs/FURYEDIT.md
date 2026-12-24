F!Zone's editor
===============

`FURYEDIT.EXE`, the level editor of F!Zone (WizardWorks, 1996): 545,280 bytes, linked on 18 April 1996 with linker 2.55,
the same as Fury3. It is Fury3's engine with an editor around it, and we use it only for names: put the installed
F!Zone in `gamefiles/furyedit`. The FURY3.EXE that F!Zone installs is the one of the Fury3 CD, byte for byte.

Of its functions before the run-time library, 496 pair with one of Fury3, 432 of them with the same number of
instructions. `decomp/furyedit/symbols.txt` has the ones with a name.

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
| 21 | C-Nome Factory | 27470 initCNomeFactory | 412400 initCNomeFactory |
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
