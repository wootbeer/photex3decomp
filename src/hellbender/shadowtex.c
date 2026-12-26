#include "game.h"

typedef struct { float m[3][4]; VEC turn, at; } MATRIX;
extern int *targetModel;

#define LOAD_TEXTURE(file) \
    t.id = 0; \
    strcpy(t.name, file); \
    setTex(&t);

/* The textures that come with the ship */
void loadShadowTextures(void)
{
    TEXTURENAME t;

    loadModelTextures(shipModel);
    loadModelTextures(targetModel);
    LOAD_TEXTURE("SHADOW.RAW")
    LOAD_TEXTURE("sheild0.raw")
    LOAD_TEXTURE("sheild1.raw")
    LOAD_TEXTURE("sheild2.raw")
    LOAD_TEXTURE("sheild3.raw")
}

void initShadows(void)
{
}

void freeShadows(void)
{
}

/* The angles and the place that a matrix stands for: ship.c's matrixToAngle with floats */
void matrixAngles(MATRIX *m)
{
    float pitch, cosP, cosB, sinB, sinH, bank, cosH, sinP;
    float heading;

    sinP = -m->m[1][2];
    cosP = sqrt(1.0 - sinP * sinP);
    if (sinP > -1.0 && sinP < 1.0)
        pitch = asin(sinP);
    else if (sinP <= -1.0)
        pitch = -16383.0;               /* a slip: 90 degrees, but taken for radians */
    else
        pitch = 16383.0;
    sinH = m->m[0][2] / cosP;
    cosH = m->m[2][2] / cosP;
    if (cosH > 1.0)
        cosH = 1.0;
    if (cosH < -1.0)
        cosH = -1.0;
    if (sinH < 0.707 && sinH > -0.707) {
        heading = asin(sinH);
        if (cosH < 0)
            heading = PI - heading;
    } else {
        heading = acos(cosH);
        if (sinH < 0)
            heading = -heading;
    }
    sinB = m->m[1][0] / cosP;
    cosB = m->m[1][1] / cosP;
    if (cosB > 1.0)
        cosB = 1.0;
    if (cosB < -1.0)
        cosB = -1.0;
    if (sinB < 0.707 && sinB > -0.707) {
        bank = asin(sinB);
        if (cosB < 0)
            bank = PI - bank;
    } else {
        bank = acos(cosB);
        if (sinB < 0)
            bank = -bank;
    }
    m->turn.x = (int)(pitch * (32768 / PI)) & 65535;
    m->turn.x = m->turn.x << 16 >> 16;
    m->turn.y = (int)(bank * (32768 / PI)) & 65535;
    m->turn.z = (int)(heading * (32767 / PI)) & 65535;
    m->at.x = m->m[0][3] * 256.0;
    m->at.y = m->m[1][3] * 256.0;
    m->at.z = m->m[2][3] * 256.0;
}
