Terminal Velocity: a backup of 27 December 2026
===============================================

The matching source as it was in commit 373619daf79249ad3d056b84ad34d9fb18aa7f2d: all 741 functions compile to the same code, and
the link gives the CD-ROM's GAME.EXE (v1.2) byte for byte. It has its own tools, so it can be built by itself: put `gamefiles/tv`,
`watcom` and `masm` here as docs/LINK.md says, then `python decomp/tools/link.py ready --whole`.

Don't change anything here. This is a safety copy, not the final frozen one: that is made for all four programs together, when all of
them are done. Work goes on in `src/tv`.
