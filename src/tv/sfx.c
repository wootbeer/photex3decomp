#include "game.h"

/* declared by address */
extern int D_db174;
int loadSound();
void sub_29800();

extern struct { char name[20]; int rate, size; void *data; } D_db074[8];
extern int soundVolume;

int sub_294d0(char *name)
{
    int i;

    for (i = 0; i < 8; i++)
        if (strcmp(D_db074[i].name, name) == 0 && D_db074[i].data)
            return i;
    return -1;
}

void sub_296f0(void)
{
    D_db174 = 0;
}

void sub_29700(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (D_db074[i].data)
            sub_29800(D_db074[i].data);
        D_db074[i].data = 0;
    }
}

/* A sound that comes from nowhere */
void sub_29730(char *name)
{
    int n;

    if (soundFlag) {
        n = loadSound(name);
        if (n != -1) {
            D_b46e4[11].used = D_db074[n].data;
            D_b46e4[11].at = 0;
            D_b46e4[11].rate = D_db074[n].rate;
            D_b46e4[11].size = D_db074[n].size;
            D_b46e4[11].volume = fixMul(63, soundVolume);
            D_b46e4[11].volumes[0] = fixMul(63, soundVolume);
            D_b46e4[11].volumes[1] = fixMul(63, soundVolume);
            D_b46e4[11].volumes[2] = fixMul(63, soundVolume);
            D_b46e4[11].volumes[3] = fixMul(63, soundVolume);
            D_b46e4[11].loop = 0;
        }
    }
}

void sub_29800(void *data)
{
    int i;

    for (i = 8; i < 12; i++)
        if (D_b46e4[i].used == data)
            D_b46e4[i].used = 0;
    free(data);
}

void sub_29a90(void *data, int size, int rate)
{
    int i;

    for (i = 8; i < 12; i++) {
        D_b46e4[i].used = data;
        D_b46e4[i].rate = rate;
        D_b46e4[i].size = size;
        D_b46e4[i].at = 0;
        D_b46e4[i].volume = fixMul(63, soundVolume);
        D_b46e4[i].volumes[0] = fixMul(31, soundVolume);
        D_b46e4[i].volumes[1] = fixMul(31, soundVolume);
        D_b46e4[i].volumes[2] = fixMul(0, soundVolume);
        D_b46e4[i].volumes[3] = fixMul(0, soundVolume);
        D_b46e4[i].loop = 1;
    }
}

void sub_29b50(void)
{
}
