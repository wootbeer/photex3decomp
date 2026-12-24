Decomp
======

Needs Python 3 and `pip install capstone`. Copy the installed games to `gamefiles/tv` (the folder with GAME.EXE) and
`gamefiles/fury3` (the one with FURY3.EXE), or set `TV_DIR` and `FURY3_DIR` to them.

```
python decomp/tools/photex.py tv check         # is it a version we know?
python decomp/tools/photex.py tv funcs         # every function -> decomp/tv/functions.txt
python decomp/tools/photex.py tv list          # annotated disassembly -> build/tv.lst
python decomp/tools/photex.py tv list 32d20    # one function
python decomp/tools/photex.py tv strings       # the strings and who uses them
python decomp/tools/photex.py pod FILE DIR     # unpack a .POD
```

The same with `fury3`.

| File | What |
|---|---|
| `decomp/GAME/symbols.txt` | Names by address, written by hand |
| `decomp/GAME/functions.txt` | The function map, made by `funcs` |
| `decomp/tv/objects.txt` | The object files, written by hand |
| `decomp/fury3/pairs.txt` | Functions found in both games that have no name yet |
| `decomp/tools/le.py`, `pe.py` | Readers for the DOS and the Windows programs |
| `decomp/tools/codemap.py` | Finds functions, switch tables, object files |
