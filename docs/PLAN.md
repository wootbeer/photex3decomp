Plan
====

1. **Terminal Velocity, map** (done): LE reader, functions, object files, first names.
2. **Compiler**: find the exact Watcom 10.0 from its run-time library, then the options, on a small file (`level`,
   `voxini`).
3. **Match** file by file: C for the C, WASM source for the assembly. The run-time comes from the compiler's library.
4. **Link** with WLINK and compare all of GAME.EXE.
5. **Fury3**, then **Hellbender** (both mapped): the same steps, starting from the code they share with Terminal Velocity.
6. Ports (Windows, Linux, Steam Deck, Android; SDL) start from a copy, never in the matching source.
