#include "game.h"

/* declared by address */
extern int D_64d48, D_64d8c, D_67888, D_6788c, D_7cf30, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb4, D_7cfb8, D_7cfdc;
void popMatrix();
int sub_107a0();
void sub_13d40();
int sub_157c0();
int sub_15a80();
int sub_15b00();
int sub_16ba0();
int sub_16c10();
void sub_1e410();
void sub_1e7d0();
void sub_17bd0();
void sub_18b60();
void sub_18ce0();

extern struct { int unknown, id; char name[16]; } D_9e278;
typedef struct { VEC at; int unknown[15]; } OBJECT;
extern OBJECT objects[];
extern int D_a4050[2000];
extern VEC D_9e290[2000];

extern unsigned char D_7cb44[256][3];

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int unknown00, count, vertex, flag, unknown10, unknown14, v[4]; } FACE;
typedef struct { int unknown; VEC at; } CAMERA;
extern struct { int u, v, unknown[6]; } D_69290[4];
int worldToView(int, VEC *);
int sub_1d220(int, int, int, int, int, int);
extern char D_7ce14[3];

void sub_17b40(void)
{
    int i;

    for (i = 0; i < 2000; i++) {
        D_9e290[i].x = (rand() << 8) - 0x400000;
        D_9e290[i].y = rand() << 8;
        D_9e290[i].z = (rand() << 8) - 0x400000;
        D_a4050[i] = rand() / 1024;
        if (i > 1000)
            D_9e290[i].y = -D_9e290[i].y;
    }
    sub_17bd0();
}

void sub_17bd0(void)
{
}

/* The sky and its colours; "stars.vox" is a black one */
void loadSky(char *name, char *palette)
{
    int i;
    FILE *f;

    D_7cf30 = 0;
    if (strcmp(name, "stars.vox")) {
        strcpy(D_9e278.name, name);
        D_9e278.id = -1;
        sub_107a0(&D_9e278);
        D_7cf30 = 1;
        f = openFile("art", palette, "rb");
        if (!f)
            fatalError("Unable to open sky.act");
        fseek(f, 576, 1);
        fread(&D_7cb44[240], 48, 1, f);
        fclose(f);
        return;
    }
    for (i = 240; i < 256; i++) {
        D_7cb44[i][0] = 0;
        D_7cb44[i][1] = 0;
        D_7cb44[i][2] = 0;
    }
}

void sub_17cd0(void)
{
    sub_42fe5(-1);
}

/* A sky of one colour, and the ground under it */
void sub_17ce0(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    camera.at.x = D_7cfe4;
    camera.at.y = 0;
    camera.at.z = D_7cfec;
    sub_157c0(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
    D_7cfb4 = 13;
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_15a80(&face);
    camera.at.x = D_7cfe4;
    camera.at.y = D_67888;
    camera.at.z = D_7cfec;
    sub_157c0(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
    D_7cfb4 = 12;
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_15a80(&face);
    camera.at.x = D_7cfe4;
    camera.at.y = 0;
    camera.at.z = D_7cfec;
    sub_157c0(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    sub_1d220(0, 0, D_7cfdc, 0, 0, 0);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0xfffff;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = 0x20000;
    worldToView(3, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.z = -p.z;
    worldToView(5, &p);
    p.x = p.z;
    p.x = -p.x;
    worldToView(4, &p);
    D_69290[0].u = 0xff0000;
    D_69290[1].u = 0xff0000;
    D_69290[2].u = 0xf00000;
    D_69290[3].u = 0xf00000;
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 3;
    face.v[3] = 2;
    sub_15b00(&face);
    popMatrix();
}

/* The stars */
void sub_180b0(void)
{
    int i;
    unsigned char *to;
    int y;
    int x;
    int z;
    int vx;
    int vy;
    int vz;
    VEC *p;

    sub_42fe5(0);
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        p = &D_9e290[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = D_93574[D_a4050[i]];
                }
            }
        }
    }
}

/* The stars, some of them */
void sub_18270(void)
{
    unsigned char *to;
    int i;
    int y;
    int x;
    int z;
    int vx;
    int vy;
    int vz;
    VEC *p;

    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        p = &D_9e290[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = D_93574[D_a4050[i]];
                }
            }
        }
    }
}

void sub_18420(void)
{
    int i;
    unsigned char *to;
    int oldY;
    int oldX;
    int oldZ;
    int y;
    int z;
    int x;
    int vx;
    int vy;
    int vz;
    VEC *p;

    oldX = viewX;
    oldY = viewY;
    oldZ = viewZ;
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 2000; i++) {
        p = &D_9e290[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = D_93574[D_a4050[i]];
                }
            }
        }
    }
    viewX = oldX;
    viewY = oldY;
    viewZ = oldZ;
}

/* The sky seen from above the clouds */
void sub_18610(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    camera.at.x = 0;
    camera.at.y = D_67888;
    camera.at.z = 0;
    sub_157c0(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
    D_69290[0].u = 0x3fffffff;
    D_69290[0].v = 0x3fffffff;
    D_69290[1].u = 0;
    D_69290[1].v = 0x3fffffff;
    D_69290[2].u = 0;
    D_69290[2].v = 0;
    D_69290[3].u = 0x3fffffff;
    D_69290[3].v = 0;
    face.count = 4;
    face.vertex = 0;
    face.flag = 1;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_107a0(&D_9e278);
    sub_16c10(&face);
    camera.at.x = D_7cfe4;
    camera.at.y = D_67888 * 4;
    camera.at.z = D_7cfec;
    sub_157c0(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
    D_7cfb4 = 12;
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_15a80(&face);
    camera.at.x = D_7cfe4;
    camera.at.y = D_67888;
    camera.at.z = D_7cfec;
    sub_157c0(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    sub_1d220(0, 0, D_7cfdc, 0, 0, 0);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0xfffff;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = 0x20000;
    worldToView(3, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.z = -p.z;
    worldToView(5, &p);
    p.x = p.z;
    p.x = -p.x;
    worldToView(4, &p);
    D_69290[0].u = 0xff0000;
    D_69290[1].u = 0xff0000;
    D_69290[2].u = 0xf00000;
    D_69290[3].u = 0xf00000;
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 3;
    face.v[3] = 2;
    sub_15b00(&face);
    popMatrix();
    if (!D_7ce14[0] && !D_7ce14[1] && !D_7ce14[2])
        sub_18270();
}

void sub_18a40(char *name)
{
    D_64d8c = 1;
    strcpy(D_9e278.name, name);
    D_9e278.id = -1;
    sub_107a0(&D_9e278);
}

void sub_18b60(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    sub_42fe5(-1);
    camera.at.x = 0;
    camera.at.y = D_67888;
    camera.at.z = 0;
    sub_157c0(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
    D_69290[0].u = 0x3fffffff;
    D_69290[0].v = 0x3fffffff;
    D_69290[1].u = 0;
    D_69290[1].v = 0x3fffffff;
    D_69290[2].u = 0;
    D_69290[2].v = 0;
    D_69290[3].u = 0x3fffffff;
    D_69290[3].v = 0;
    face.count = 4;
    face.vertex = 0;
    face.flag = -1;
    face.unknown10 = 0;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_107a0(&D_9e278);
    sub_16ba0(&face);
}

void sub_18a90(void)
{
    if (D_64d48 != 1 && !D_64d8c) {
        if (D_7cf30) {
            if (D_67888 - D_6788c > D_7cfe8) {
                if (skyTextureFlag)
                    sub_18b60();
                else
                    sub_17ce0();
            } else if (D_67888 + D_6788c < D_7cfe8) {
                sub_18610();
                sub_18ce0();
            } else
                sub_42fe5(-1);
        } else
            sub_180b0();
    }
}

void sub_18b20(void)
{
    if (D_64d8c)
        return;
    if (!D_7cf30) {
        sub_180b0();
        return;
    }
    if (D_7cfe8 < D_67888) {
        if (skyTextureFlag)
            sub_18b60();
        else
            sub_17ce0();
    } else {
        sub_18610();
        sub_18ce0();
    }
}

void sub_18ce0(void)
{
    int i;

    sub_1e7d0();
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > D_67888)
            sub_1e410(objects + i);
}

/* The same, when the camera is not above the clouds yet */
/* The clouds, seen from below */
/* A frame round the picture */
void sub_18d30(void)
{
    D_7cfb8 = 4;
    sub_13d40(D_7cfac, D_7cf9c, D_7cfa8, D_7cf9c);
    sub_13d40(D_7cfac, D_7cf98, D_7cfa8, D_7cf98);
    sub_13d40(D_7cfac, D_7cf9c, D_7cfac, D_7cf98);
    sub_13d40(D_7cfa8, D_7cf9c, D_7cfa8, D_7cf98);
}
