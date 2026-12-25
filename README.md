# photex3decomp
Decomp of Terminal Velocity, Fury3, F!Zone and Hellbender, the games on Terminal Reality's Photex engine.

| Game | State |
|---|---|
| Terminal Velocity 1.2 (DOS, 1995) | Mapped; matching: 654 functions the same, 165,968 of 296,609 bytes, the 29,508 bytes in assembler come out the same but for an encoding choice of the assembler, and 263 functions more are the C library's, found in the compiler's own. All of the game is written; 72 functions are not yet the same |
| Fury3 (Windows, 1995) | Mapped; its compiler found; 144 functions come out the same from Terminal Velocity's source (addresses not compared yet) |
| F!Zone (Windows, 1996): its level editor; its game is Fury3's program | Mapped; the same compiler; 109 functions the same way |
| Hellbender (Windows 95, 1996) | Mapped; its compiler found; 58 functions come out the same from Terminal Velocity's source (addresses not compared yet) |

The first goal is C that compiles to the same bytes as the original programs. Ports come after that.

- [docs/DECOMP.md](docs/DECOMP.md): the tools
- [docs/TV.md](docs/TV.md): what we know of Terminal Velocity
- [docs/FURY3.md](docs/FURY3.md): the same for Fury3
- [docs/HELLBENDER.md](docs/HELLBENDER.md): the same for Hellbender
- [docs/FURYEDIT.md](docs/FURYEDIT.md): the same for F!Zone and its level editor
- [docs/NAMES.md](docs/NAMES.md): the manuals' terms, for names
- [docs/PLAN.md](docs/PLAN.md): the plan

You need your own copy of the games. Nothing from them is in this repository.
