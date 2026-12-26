/* ground.c: the ground and the caverns below it: how high they are, which way they look, what is above and below a point.
   Each square of 0x80000 is two triangles; the boxes on it are 256ths high, as the ground */

#include "game.h"

void resetFog(void)
{
    fogEnd = 0x300000;
    fogStart = 0x100000;
}

void killGround(void)
{
}

/* How high the ground is */
int groundHeight(unsigned z, unsigned x)
{
    int x0, z0, ha, hb, hc, hd, fx, fz, slopeX, slopeZ;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = groundSquares[z0][x0].height << 8;
            hb = groundSquares[z0][x0 + 1 & 127].height << 8;
            hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            slopeX = hb - ha;
            slopeZ = hc - hb;
            return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        ha = groundSquares[z0][x0].height << 8;
        hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
        hd = groundSquares[z0 + 1 & 127][x0].height << 8;
        slopeX = hc - hd;
        slopeZ = hd - ha;
        return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    } else {
        fx = 65536 - fx;
        if (fx > fz) {
            ha = groundSquares[z0][x0].height << 8;
            hb = groundSquares[z0][x0 + 1 & 127].height << 8;
            hd = groundSquares[z0 + 1 & 127][x0].height << 8;
            slopeX = ha - hb;
            slopeZ = hd - ha;
            return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        hb = groundSquares[z0][x0 + 1 & 127].height << 8;
        hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
        hd = groundSquares[z0 + 1 & 127][x0].height << 8;
        slopeX = hd - hc;
        slopeZ = hc - hb;
        return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    }
}

/* Which way the ground looks */
VEC groundNormal(unsigned z, unsigned x)
{
    VEC v;
    int fx, fz, x0, z0, ha, hb, hc, hd;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = groundSquares[z0][x0].height << 8;
            hb = groundSquares[z0][x0 + 1 & 127].height << 8;
            hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            v.x = ha - hb;
            v.y = 0x80000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        } else {
            ha = groundSquares[z0][x0].height << 8;
            hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            hd = groundSquares[z0 + 1 & 127][x0].height << 8;
            v.x = hd - hc;
            v.y = 0x80000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        }
    } else {
        if (65536 - fx > fz) {
            ha = groundSquares[z0][x0].height << 8;
            hb = groundSquares[z0][x0 + 1 & 127].height << 8;
            hd = groundSquares[z0 + 1 & 127][x0].height << 8;
            v.x = ha - hb;
            v.y = 0x80000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        } else {
            hb = groundSquares[z0][x0 + 1 & 127].height << 8;
            hc = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            hd = groundSquares[z0 + 1 & 127][x0].height << 8;
            v.x = hd - hc;
            v.y = 0x80000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        }
    }
}

/* The same for the floor of the cavern */
VEC cavernFloorNormal(unsigned z, unsigned x)
{
    VEC v;
    int fx, fz, x0, z0, ha, hb, hc, hd;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = cavernSquares[z0][x0].floor << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            v.x = ha - hb;
            v.y = 0x80000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        } else {
            ha = cavernSquares[z0][x0].floor << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            v.x = hd - hc;
            v.y = 0x80000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        }
    } else {
        if (65536 - fx > fz) {
            ha = cavernSquares[z0][x0].floor << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            v.x = ha - hb;
            v.y = 0x80000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        } else {
            hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            v.x = hd - hc;
            v.y = 0x80000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        }
    }
}

/* The ceiling looks down */
VEC cavernCeilingNormal(unsigned z, unsigned x)
{
    VEC v;
    int fx, fz, x0, z0, ha, hb, hc, hd;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = cavernSquares[z0][x0].ceiling << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            v.x = hb - ha;
            v.y = -0x80000;
            v.z = hc - hb;
            v = unitVectorFloat(&v);
            return v;
        } else {
            ha = cavernSquares[z0][x0].ceiling << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            v.x = hc - hd;
            v.y = -0x80000;
            v.z = hd - ha;
            v = unitVectorFloat(&v);
            return v;
        }
    } else {
        if (65536 - fx > fz) {
            ha = cavernSquares[z0][x0].ceiling << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            v.x = hb - ha;
            v.y = -0x80000;
            v.z = hd - ha;
            v = unitVectorFloat(&v);
            return v;
        } else {
            hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            v.x = hc - hd;
            v.y = -0x80000;
            v.z = hc - hb;
            v = unitVectorFloat(&v);
            return v;
        }
    }
}

VEC getGridSquare(int x, int z)
{
    VEC v;

    v.x = (x & 0x7f80000) >> 19;
    v.y = 0;
    v.z = (z & 0x7f80000) >> 19;
    return v;
}

int computeGridX(unsigned x)
{
    return (x & 0x3f80000) >> 19;
}

int computeGridZ(unsigned z)
{
    return (z & 0x3f80000) >> 19;
}

/* What is above a point: the ceiling (3) or a box in the cavern (4), a box on the ground (1), or nothing. 2: the point is
   below the floor. On the edge of two squares the one with the higher box counts */
int layerAbove(unsigned z, unsigned x, int y)
{
    int x0, z0, h, layer;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    h = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        layer = 2;
        if (cavernSquares[z0][x0].floor < h) {
            if (cavernBoxes[z0][x0].bottom > h && cavernBoxes[z0][x0].top != cavernBoxes[z0][x0].bottom)
                return 4;
            return 3;
        }
    } else {
        if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        layer = -1;
        if (groundBoxes[z0][x0].bottom > h && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
            layer = 1;
    }
    return layer;
}

int layerAt(unsigned z, unsigned x, int y)
{
    return layerBelow(z, x, y);
}

/* What is below a point: the ground (0), a box on it (1), the floor of the cavern (2), a box on that (4). 3: neither, or
   the ground has a hole here */
int layerBelow(unsigned z, unsigned x, int y)
{
    int x0, z0, h, layer;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    h = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        if (cavernBoxes[z0][x0].bottom < h && cavernBoxes[z0][x0].top != cavernBoxes[z0][x0].bottom)
            return 4;
        if (cavernSquares[z0][x0].floor < h)
            layer = 3;
        else
            layer = 2;
        return layer;
    }
    if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
        x0 = x0 - 1 & 127;
    if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
        z0 = z0 - 1 & 127;
    if (groundBoxes[z0][x0].bottom < h && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
        return 1;
    if (groundHeight(z, x))
        return 0;
    return 3;
}

/* How high the floor of the cavern is */
int cavernHeight(unsigned z, unsigned x)
{
    int x0, z0, ha, hb, hc, hd, fx, fz, slopeX, slopeZ;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = cavernSquares[z0][x0].floor << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            slopeX = hb - ha;
            slopeZ = hc - hb;
            return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        ha = cavernSquares[z0][x0].floor << 8;
        hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
        hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
        slopeX = hc - hd;
        slopeZ = hd - ha;
        return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    } else {
        fx = 65536 - fx;
        if (fx > fz) {
            ha = cavernSquares[z0][x0].floor << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            slopeX = ha - hb;
            slopeZ = hd - ha;
            return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        hb = cavernSquares[z0][x0 + 1 & 127].floor << 8;
        hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
        hd = cavernSquares[z0 + 1 & 127][x0].floor << 8;
        slopeX = hd - hc;
        slopeZ = hc - hb;
        return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    }
}

/* How high its ceiling is */
int cavernTop(unsigned z, unsigned x)
{
    int x0, z0, ha, hb, hc, hd, fx, fz, slopeX, slopeZ;

    fx = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fz = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = cavernSquares[z0][x0].ceiling << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            slopeX = hb - ha;
            slopeZ = hc - hb;
            return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        ha = cavernSquares[z0][x0].ceiling << 8;
        hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
        hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
        slopeX = hc - hd;
        slopeZ = hd - ha;
        return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    } else {
        fx = 65536 - fx;
        if (fx > fz) {
            ha = cavernSquares[z0][x0].ceiling << 8;
            hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            slopeX = ha - hb;
            slopeZ = hd - ha;
            return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        hb = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
        hc = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
        hd = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
        slopeX = hd - hc;
        slopeZ = hc - hb;
        return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    }
}

/* How high the thing below a point is */
int heightBelow(unsigned z, unsigned x, int y)
{
    int x0, z0, h;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    h = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        if (cavernBoxes[z0][x0].bottom < h && cavernBoxes[z0][x0].top != cavernBoxes[z0][x0].bottom)
            return cavernBoxes[z0][x0].top << 8;
        return cavernHeight(z, x);
    }
    if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
        x0 = x0 - 1 & 127;
    if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
        z0 = z0 - 1 & 127;
    if (groundBoxes[z0][x0].bottom < h && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
        return groundBoxes[z0][x0].top << 8;
    h = groundHeight(z, x);
    if (!h)
        h = cavernHeight(z, x);
    return h;
}

int heightBelowPoint(VEC *p)
{
    return heightBelow(p->z, p->x, p->y);
}

/* How high the thing above a point is; worldTop: the sky. hasBox isn't used */
int ceilingHeight(unsigned z, unsigned x, int y)
{
    int x0, z0, h, low, hasBox;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    h = y / 256;
    if (y > 0) {
        low = groundBoxes[z0][x0].bottom;
        hasBox = groundBoxes[z0][x0].top != low;
        if (low > h)
            return low << 8;
        return worldTop;
    }
    low = cavernBoxes[z0][x0].bottom;
    hasBox = cavernBoxes[z0][x0].top != low;
    if (low > h)
        return low << 8;
    h = cavernTop(z, x);
    if (!h)
        h = worldTop;
    return h;
}

int heightAbovePoint(VEC *p)
{
    return ceilingHeight(p->z, p->x, p->y);
}

/* The last place on the way from one point to another that is not in the ground, in 32 steps */
VEC lastFreePoint(VEC *from, VEC *to)
{
    VEC step, p;
    int i;

    step.x = (to->x - from->x) / 32;
    step.y = (to->y - from->y) / 32;
    step.z = (to->z - from->z) / 32;
    p = *from;
    for (i = 1; i < 32; i++) {
        p.x += step.x;
        p.y += step.y;
        p.z += step.z;
        if (p.y < heightBelow(p.z, p.x, p.y)) {
            p.x -= step.x;
            p.y -= step.y;
            p.z -= step.z;
            return p;
        }
        if (p.y > ceilingHeight(p.z, p.x, p.y)) {
            p.x -= step.x;
            p.y -= step.y;
            p.z -= step.z;
            return p;
        }
    }
    return p;
}

VEC keepOutOfGround(VEC *from, VEC *to)
{
    int h;

    h = heightBelow(to->z, to->x, to->y);
    if (h > to->y)
        return lastFreePoint(from, to);
    h = ceilingHeight(to->z, to->x, to->y);
    if (to->y > h)
        return lastFreePoint(from, to);
    return *to;
}

void forgetGroundTypes(void)
{
    groundTypeCount = 0;
}

void writeGroundTypes(void)
{
    char name[16], *p;
    int i;
    FILE *f;

    strcpy(name, currentLevel.files[3]);
    p = strchr(name, '.');
    strcpy(p, ".tty");
    f = openFile("data", name, "wt");
    if (!f)
        fatalError("Unable to save ground type list");
    fprintf(f, "%d\n", groundTypeCount);
    for (i = 0; i < groundTypeCount; i++)
        fprintf(f, "%s,%d\n", groundTypes[i].name, groundTypes[i].kind);
    fclose(f);
}

/* The kind of the texture below a point */
int groundTypeBelow(VEC *p)
{
    int layer, x0, z0, n;

    layer = layerBelow(p->z, p->x, p->y);
    z0 = (p->z & 0x3f80000) >> 19;
    x0 = (p->x & 0x3f80000) >> 19;
    switch (layer) {
    case 0:
        n = groundSquares[z0][x0].texture;
        break;
    case 1:
        n = groundBoxes[z0][x0].textures[4];
        break;
    case 2:
        n = cavernSquares[z0][x0].floorTexture;
        break;
    case 3:
        n = cavernSquares[z0][x0].ceilingTexture;
        break;
    case 4:
        n = cavernBoxes[z0][x0].textures[4];
        break;
    }
    return textureTypes[n & 0xfff];
}
