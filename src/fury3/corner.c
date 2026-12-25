#include "game.h"

/* declared by address */
extern int clippedCornerCount, textureV, textureU, smallTexture;

typedef struct { int x, y, z, u, v, scale, screen[2]; } CORNER;
extern CORNER clippedFace[];

/* Pictures of 64 x 64 in one of 256 x 256: textureU and textureV say which */
void scaleTextureCorners(void)
{
    int i;
    CORNER *p;

    if (smallTexture) {
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->u = p->u / 4 + textureU;
            p->v = p->v / 4 + textureV;
            p++;
        }
    }
}
