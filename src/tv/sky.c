#include "game.h"

/* declared by address */
extern int D_64d48, D_64d8c, D_67888, D_6788c, D_7cf30, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8;
int sub_107a0();
int sub_13d40();
int sub_17ce0();
int sub_180b0();
int sub_18610();
int sub_18b60();
int sub_1e410();
int sub_1e7d0();
void sub_17bd0();
void sub_18ce0();

extern struct { int unknown, id; char name[16]; } D_9e278;
typedef struct { VEC at; int unknown[15]; } OBJECT;
extern OBJECT objects[];
extern int D_a4050[2000];
extern VEC D_9e290[2000];

extern unsigned char D_7cb44[256][3];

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

void sub_18a40(char *name)
{
    D_64d8c = 1;
    strcpy(D_9e278.name, name);
    D_9e278.id = -1;
    sub_107a0(&D_9e278);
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

void sub_18ce0(void)
{
    int i;

    sub_1e7d0();
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > D_67888)
            sub_1e410(objects + i);
}

/* A frame round the picture */
void sub_18d30(void)
{
    D_7cfb8 = 4;
    sub_13d40(D_7cfac, D_7cf9c, D_7cfa8, D_7cf9c);
    sub_13d40(D_7cfac, D_7cf98, D_7cfa8, D_7cf98);
    sub_13d40(D_7cfac, D_7cf9c, D_7cfac, D_7cf98);
    sub_13d40(D_7cfa8, D_7cf9c, D_7cfa8, D_7cf98);
}
