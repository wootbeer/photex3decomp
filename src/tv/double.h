/* Most files of the original knew a struct with a double: that is why their variables without a value begin at a multiple
   of 16 (docs/LINK.md). Nothing in the program uses it, so what it was is not known. */
typedef struct { double x, y, z; } DOUBLES;
