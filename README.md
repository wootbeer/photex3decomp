# photex3decomp
Decomp of Terminal Velocity, Fury3, F!Zone and Hellbender, the games on Terminal Reality's Photex engine.

| Game | State |
|---|---|
| Terminal Velocity 1.2 (DOS, 1995) | Mapped; matching: 740 of 741 functions the same, 226,070 of 297,334 bytes, the 29,513 bytes in assembler are the same too, and 263 functions more are the C library's, found in the compiler's own. All of the game is written; one function (`testSamples`, 77 bytes) is not yet the same. Linked as the original was, 54 of its 55 object files are ours, with every byte of code the same |
| Fury3 (Windows, 1995) | Mapped; its compiler found; all of the game is written, in the original's order of files; 549 of the 794 functions of the source come out the same, 547 of them with every address, 696 if the compiler's count of symbols is moved, and all of its 16,837 bytes in assembler. It links with the original's linker, the code 16 bytes shorter |
| F!Zone (Windows, 1996): its level editor; its game is Fury3's program | Mapped; the same compiler; 331 functions the same from Fury3's source, 328 of them with every address, and the assembler, which is Fury3's |
| Hellbender (Windows 95, 1996) | Mapped; its compiler found; 121 functions come out the same from Fury3's and Terminal Velocity's source, 115 of them with every address, and all of its 38,423 bytes in assembler |

The first goal is C that compiles to the same bytes as the original programs. Ports come after that.

- [docs/DECOMP.md](docs/DECOMP.md): the tools
- [docs/TV.md](docs/TV.md): what we know of Terminal Velocity
- [docs/FURY3.md](docs/FURY3.md): the same for Fury3
- [docs/HELLBENDER.md](docs/HELLBENDER.md): the same for Hellbender
- [docs/FURYEDIT.md](docs/FURYEDIT.md): the same for F!Zone and its level editor
- [docs/NAMES.md](docs/NAMES.md): the manuals' terms, for names
- [docs/PLAN.md](docs/PLAN.md): the plan

You need your own copy of the games. Nothing from them is in this repository.
