Plan
====

1. **Terminal Velocity, map** (done): LE reader, functions, object files, first names.
2. **Compiler** (done): Watcom C/C++ 10.0a. For Fury3 and F!Zone's editor, Visual C++ 2.2 by its linker and library;
   for Hellbender, Visual C++ 4.1. See TV.md, FURY3.md and HELLBENDER.md.
3. **Match** (Terminal Velocity begun, small functions first) file by file: C for the C, WASM source for the assembly. The run-time comes from the compiler's library.
4. **Link** with WLINK and compare all of GAME.EXE.
5. **Fury3**, **F!Zone's editor** (the same compiler, most of the same code), then **Hellbender** (all mapped): the same steps, starting from the code they share with Terminal Velocity.
6. Ports (Windows, Linux, Steam Deck, Android; SDL) start from a copy, never in the matching source.
