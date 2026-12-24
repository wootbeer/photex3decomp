Decomp
======

Needs Python 3 and `pip install capstone`. Copy the installed game (the folder with GAME.EXE) to `gamefiles/tv`, or
set `TV_DIR` to it.

```
python decomp/tools/tvtool.py check         # is it a GAME.EXE we know?
python decomp/tools/tvtool.py funcs         # every function -> decomp/tv/functions.txt
python decomp/tools/tvtool.py list          # annotated disassembly -> build/tv.lst
python decomp/tools/tvtool.py list 32d20    # one function
python decomp/tools/tvtool.py strings       # the strings and who uses them
python decomp/tools/tvtool.py pod FILE DIR  # unpack a .POD
```

| File | What |
|---|---|
| `decomp/tv/symbols.txt` | Names by address, written by hand |
| `decomp/tv/objects.txt` | The object files, written by hand |
| `decomp/tv/functions.txt` | The function map, made by `funcs` |
| `decomp/tools/le.py`, `codemap.py` | The LE reader; finds functions, switch tables, object files |
