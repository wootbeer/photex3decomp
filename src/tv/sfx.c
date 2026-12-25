#include "game.h"

/* declared by address */
extern int D_db174;
int sub_157c0();
void sub_29800();

extern struct { char name[20]; int rate, size; void *data; } D_db074[8];

typedef struct { int unknown; VEC at; } CAMERA;

int sub_294d0(char *name)
{
    int i;

    for (i = 0; i < 8; i++)
        if (strcmp(D_db074[i].name, name) == 0 && D_db074[i].data)
            return i;
    return -1;
}

/* The number of a sound, loaded if it is not there yet. The last eight are kept */
int loadSound(char *name)
{
    int n;
    struct { char wave[8]; int size; } head;
    int i;
    struct { int id, size; } riff, data;
    struct { short tag, channels; int rate, bytes; short align, bits, extra; char more[10]; } format;
    FILE *f;

    n = sub_294d0(name);
    if (n != -1)
        return n;
    f = openFile("sound", name, "rb");
    if (!f) {
        f = fopen(name, "rb");
        if (!f)
            return -1;
    }
    fread(&riff, 1, 8, f);
    fread(&head, 1, 12, f);
    fread(&format, 1, head.size, f);
    format.extra = 0;
    fread(&data, 1, 8, f);
    n = D_db174;
    if (D_db074[n].data) {
        sub_29800(D_db074[n].data);
        D_db074[n].data = 0;
    }
    strcpy(D_db074[n].name, name);
    D_db074[n].data = malloc(data.size);
    if (!D_db074[n].data) {
        for (i = 0; i < 8; i++)
            if (D_db074[i].data) {
                sub_29800(D_db074[i].data);
                D_db074[i].data = 0;
            }
        D_db074[n].data = malloc(data.size);
        if (!D_db074[n].data) {
            fclose(f);
            return -1;
        }
    }
    fread(D_db074[n].data, data.size, 1, f);
    fclose(f);
    D_db074[n].size = data.size;
    D_db074[n].rate = format.rate;
    D_db174 = D_db174 + 1 & 7;
    return n;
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

/* Plays a sound that comes from a place, on one of four channels: louder left or right, in front or behind */
int playSoundAt(char *name, int channel, VEC *at)
{
    CAMERA c;
    VEC v;
    int n, a, left, right, front, back;

    c.at.x = at->x;
    c.at.y = at->y;
    c.at.z = at->z;
    sub_157c0(&c);
    v.x = 0;
    v.y = 0;
    v.z = 0;
    v = viewPoint(&v);
    v.x >>= viewShift;
    v.y >>= viewShift;
    v.z >>= viewShift;
    if (channel < 0 || channel > 3)
        fatalError("Bad SFX channel");
    if (!soundFlag)
        return -1;
    n = loadSound(name);
    if (n == -1)
        return -1;
    channel += 8;
    D_b46e4[channel].used = D_db074[n].data;
    D_b46e4[channel].at = 0;
    D_b46e4[channel].volume = 63;
    D_b46e4[channel].loop = 0;
    D_b46e4[channel].rate = D_db074[n].rate;
    D_b46e4[channel].size = D_db074[n].size;
    a = v.x / 16384;
    if (a < -63)
        a = -63;
    if (a > 63)
        a = 63;
    a /= 2;
    left = 32 - a;
    right = a + 32;
    if (right > 63)
        right = 63;
    if (right < 0)
        right = 0;
    if (left > 63)
        left = 63;
    if (left < 0)
        left = 0;
    D_b46e4[channel].volumes[0] = fixMul(right, soundVolume);
    D_b46e4[channel].volumes[1] = fixMul(left, soundVolume);
    if (stereoFlag == 2) {
        a = v.z / 16384;
        if (a < -63)
            a = -63;
        if (a > 63)
            a = 63;
        a /= 2;
        front = 32 - a;
        back = a + 32;
        if (front > 63)
            front = 63;
        if (front < 0)
            front = 0;
        if (back > 63)
            back = 63;
        if (back < 0)
            back = 0;
        D_b46e4[channel].volumes[2] = fixMul(front, soundVolume);
        D_b46e4[channel].volumes[3] = fixMul(back, soundVolume);
        D_b46e4[channel].volumes[0] = D_b46e4[channel].volumes[0] * front / 64;
        D_b46e4[channel].volumes[1] = D_b46e4[channel].volumes[1] * front / 64;
    }
    return channel;
}

void sub_29a90(void *data, int size, int rate)
{
    int v903;
    int i;

    for (i = 8; 12 > i; i++) {
        D_b46e4[i].used = data;
        D_b46e4[i].rate = rate;
        D_b46e4[i].size = size;
        D_b46e4[i].at = 0;
        D_b46e4[i].volume = fixMul(63, soundVolume);
        v903 = fixMul(31, soundVolume);
        D_b46e4[i].volumes[0] = v903;
        D_b46e4[i].volumes[1] = fixMul(31, soundVolume);
        D_b46e4[i].volumes[2] = fixMul(0, soundVolume);
        D_b46e4[i].volumes[3] = fixMul(0, soundVolume);
        D_b46e4[i].loop = 1;
    }
}

void sub_29b50(void)
{
}
