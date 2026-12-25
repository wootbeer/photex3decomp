# photex3decomp
Decomp of Terminal Velocity, Fury3, F!Zone and Hellbender, the games on Terminal Reality's Photex engine.

| Game | State |
|---|---|
| Terminal Velocity 1.2 (DOS, 1995) | Mapped; matching: 727 of 741 functions the same, 211,184 of 297,334 bytes, the 29,513 bytes in assembler are the same too, and 263 functions more are the C library's, found in the compiler's own. All of the game is written; 14 functions are not yet the same. Linked as the original was, 44 of its 55 object files are ours, with every byte of code the same |
| Fury3 (Windows, 1995) | Mapped; its compiler found; its own source is written but for 24 empty functions; 554 of its 792 functions come out the same, 549 of them with every address, and all of its 16,759 bytes in assembler |
| F!Zone (Windows, 1996): its level editor; its game is Fury3's program | Mapped; the same compiler; 343 functions the same from Fury3's source, 339 of them with every address, and the assembler, which is Fury3's |
| Hellbender (Windows 95, 1996) | Mapped; its compiler found; 123 functions come out the same from Fury3's and Terminal Velocity's source, 117 of them with every address, and all of its 38,423 bytes in assembler |

The first goal is C that compiles to the same bytes as the original programs. Ports come after that.

- [docs/DECOMP.md](docs/DECOMP.md): the tools
- [docs/TV.md](docs/TV.md): what we know of Terminal Velocity
- [docs/FURY3.md](docs/FURY3.md): the same for Fury3
- [docs/HELLBENDER.md](docs/HELLBENDER.md): the same for Hellbender
- [docs/FURYEDIT.md](docs/FURYEDIT.md): the same for F!Zone and its level editor
- [docs/NAMES.md](docs/NAMES.md): the manuals' terms, for names
- [docs/PLAN.md](docs/PLAN.md): the plan

You need your own copy of the games. Nothing from them is in this repository.
