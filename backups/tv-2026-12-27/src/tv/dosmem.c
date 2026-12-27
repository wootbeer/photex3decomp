#include "game.h"

typedef struct { unsigned short selector, segment; } DOSMEMORY;

/* Memory below 1 MB, for the network's driver: 0 if there is none */
DOSMEMORY allocDosMemory(int size)
{
    union REGS r;
    struct SREGS s;
    DOSMEMORY m;

    memset(&s, 0, sizeof s);
    r.w.ax = 0x100;
    r.w.bx = size / 16 + 1;
    int386(0x31, &r, &r);
    if (!r.x.cflag) {
        m.segment = r.x.eax;
        m.selector = r.x.edx;
    } else {
        m.segment = 0;
        m.selector = 0;
    }
    return m;
}
