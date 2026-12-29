Plan
====

1. **Terminal Velocity, map** (done): LE reader, functions, object files, first names.
2. **Compiler** (done): Watcom C/C++ 10.0a. For Fury3 and F!Zone's editor, Visual C++ 2.2 by its linker and library;
   for Hellbender, Visual C++ 4.1. See TV.md, FURY3.md and HELLBENDER.md.
3. **Match** (Terminal Velocity done) file by file: C for the C, MASM source for the assembly. The run-time comes from the compiler's library.
4. **Link** with WLINK and compare all of GAME.EXE (done: the same byte for byte).
5. **Fury3**, **F!Zone's editor** (the same compiler, most of the same code), then **Hellbender** (all mapped): the same steps, starting from the code they share with Terminal Velocity.
6. **Freeze**, only when all four are done: Terminal Velocity, Fury3, F!Zone's editor and Hellbender each compile and link to
   the original program, byte for byte, and their names are as good as we can get them. Then each one's source is kept as it is: a git
   tag and an untouched copy of its own, for history. Nothing modern goes in before that, and the frozen copies are never changed.
   Before the freeze comes the last search for fillers, once, when the wording is final: "The final search, not run yet" in FURY3.md says how.
   Until then there are only backups, in `backups/`, each with its date; the names in `src/` go on getting better.
7. **One engine**: from another copy, never in the matching source, the four are brought together: one shared Photex engine,
   with what is each game's own on top of it. This comes before any modern feature, so that each is built only once.
8. **Ports and features** on that engine: Windows, Linux, Steam Deck, Android; SDL.
9. **One editor**: a new F!Zone, part of the app itself, for the levels of Terminal Velocity, Fury3 and Hellbender alike. The
   original editor is frozen like the games. Hellbender's file formats are still to be compared with the others'.
