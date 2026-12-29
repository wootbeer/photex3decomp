# photex3decomp
Decomp of Terminal Velocity, Fury3, F!Zone and Hellbender, the games on Terminal Reality's Photex engine.

| Game | State |
|---|---|
| Terminal Velocity 1.2 (DOS, 1995) | Mapped; matching: all 741 functions the same, 226,507 of 297,334 bytes, the 29,513 bytes in assembler are the same too, and 263 functions more are the C library's, found in the compiler's own. All of the game is written. Linked as the original was, all 55 object files are ours and the program is the same, byte for byte, but for what is not in a source (docs/LINK.md) |
| Fury3 (Windows, 1995) | Mapped; its compiler found; all of the game is written, in the original's order of files; 690 of the 794 functions of the source come out the same with every address (563 without fillers that move the compiler's count of symbols for each file; 773 with more fillers, between functions), and all of its 16,837 bytes in assembler. It links with the original's linker: the data the same byte for byte; with the fillers between functions the code has the same length too. Run beside the original, with the same clock and keys, it gives the same pictures in all 24 levels, and the same saved games |
| F!Zone (Windows, 1996): its level editor; its game is Fury3's program | Mapped; the same compiler; all of the editor is written, on top of Fury3's source: 538 of the 659 functions in C that the program has come out the same with every address (443 without a filler that moves the compiler's count of symbols for each file; 621 with more fillers, between functions), and the assembler, which is Fury3's. Run beside the original, its tools give the same pictures and write the same files |
| Hellbender (Windows 95, 1996) | Mapped; its compiler found; nearly all of the game is written; 1,963 of the 2,363 functions that the program has come out the same (340,072 bytes), 1,961 of them with every address (1,774 without a filler that moves the compiler's count of symbols for each file; 2,016 with more fillers, between functions), and all of its 39,255 bytes in assembler. Run beside the original, with the same clock and keys, it plays all 26 levels, the story, demos, saved games and a network game of two players the same |

The first goal is C that compiles to the same bytes as the original programs. Ports come after that.

- [docs/DECOMP.md](docs/DECOMP.md): the tools
- [docs/TV.md](docs/TV.md): what we know of Terminal Velocity
- [docs/FURY3.md](docs/FURY3.md): the same for Fury3
- [docs/HELLBENDER.md](docs/HELLBENDER.md): the same for Hellbender
- [docs/FURYEDIT.md](docs/FURYEDIT.md): the same for F!Zone and its level editor
- [docs/NAMES.md](docs/NAMES.md): the manuals' terms, for names
- [docs/PLAN.md](docs/PLAN.md): the plan

You need your own copy of the games. Nothing from them is in this repository.
