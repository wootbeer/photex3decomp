#include "game.h"

extern unsigned char mixedColors[65536], fogTableNear[18][256];

/* The game's colors come in ramps. Windows keeps ten colors at each end of the palette for itself, so the ramps
   have to do with 20 colors less */
struct { int first, last; float room, size; } ramps[11];
unsigned char paletteMap[256];
int allocDepthBuffer(int width, int height);
void translateLightTable(void);

void initShadeRamps(void)
{
    int i, j;
    float place;

    ramps[0].first = 0;
    ramps[0].last = 31;
    ramps[1].first = 32;
    ramps[1].last = 63;
    ramps[2].first = 64;
    ramps[2].last = 95;
    ramps[3].first = 96;
    ramps[3].last = 127;
    ramps[4].first = 128;
    ramps[4].last = 159;
    ramps[5].first = 160;
    ramps[5].last = 167;
    ramps[6].first = 168;
    ramps[6].last = 175;
    ramps[7].first = 176;
    ramps[7].last = 191;
    ramps[8].first = 192;
    ramps[8].last = 223;
    ramps[9].first = 224;
    ramps[9].last = 239;
    ramps[10].first = 240;
    ramps[10].last = 255;
    for (i = 0; i < 11; i++) {
        ramps[i].room = ramps[i].last - ramps[i].first + 1;
        ramps[i].size = ramps[i].last - ramps[i].first + 1;
    }
    j = 0;
    for (i = 0; i < 20; i++) {
        ramps[j].room -= 1.0f;
        j++;
        if (j >= 11)
            j = 0;
    }
    place = 10.0f;
    for (i = 0; i < 11; i++)
        for (j = ramps[i].first; j <= ramps[i].last; j++) {
            paletteMap[j] = place;
            place += ramps[i].room / ramps[i].size;
        }
}

void translateMixTable(void)
{
    int i, j;

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++)
            mixedColors[(i << 8) + j] = paletteMap[mixedColors[(i << 8) + j]];
    for (i = 0; i < 256; i++)
        memset(mixedColors + (i << 8), paletteMap[i], 256);
}

void translateLightTable(void)
{
    int i, j;

    for (i = 0; i < 16; i++)
        for (j = 0; j < 256; j++)
            lightTable[(i << 8) + j] = paletteMap[lightTable[(i << 8) + j]];
}

void translateFogTable(void)
{
    int i, j;

    for (i = 0; i < 18; i++)
        for (j = 0; j < 256; j++)
            fogTableNear[i][j] = paletteMap[fogTableNear[i][j]];
}

extern int *depthBuffer;

int allocDepthBuffer(int width, int height)
{
    depthBuffer = malloc(width * height * 4);
    return depthBuffer != 0;
}
