#include "game.h"
extern int physicalMemory;
int setModelPlace();
void freeSound();

/* declared by address */
extern int nextSound, soundCount;

extern struct { char name[20]; int rate, size; void *data; } sounds[16];

int findSound(char *name)
{
    int i;

    for (i = 0; i < soundCount; i++)
        if (strcmp(sounds[i].name, name) == 0 && sounds[i].data)
            return i;
    return -1;
}

/* The number of a sound, loaded if it is not there yet. Only the last ones are kept */
int loadSound(char *name)
{
    int n;
    struct { char wave[8]; int size; } head;
    int i;
    struct { int id, size; } riff, data;
#pragma pack(1)
    struct { short tag, channels; int rate, bytes; short align; int bits; char more[10]; } format;
#pragma pack()
    FILE *f;

    n = findSound(name);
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
    format.bits &= 0xffff;
    fread(&data, 1, 8, f);
    n = nextSound;
    if (sounds[n].data) {
        freeSound(sounds[n].data);
        sounds[n].data = 0;
    }
    strcpy(sounds[n].name, name);
    sounds[n].data = malloc(data.size);
    if (!sounds[n].data) {
        for (i = 0; i < soundCount; i++)
            if (sounds[i].data) {
                freeSound(sounds[i].data);
                sounds[i].data = 0;
            }
        sounds[n].data = malloc(data.size);
        if (!sounds[n].data) {
            fclose(f);
            return -1;
        }
    }
    fread(sounds[n].data, data.size, 1, f);
    fclose(f);
    sounds[n].size = data.size;
    sounds[n].rate = format.rate;
    nextSound++;
    nextSound &= soundCount - 1;
    return n;
}

void resetSounds(void)
{
    nextSound = 0;
    if (physicalMemory > 9000000)
        soundCount = 16;
}

void freeSounds(void)
{
    int i;

    for (i = 0; i < soundCount; i++) {
        if (sounds[i].data)
            freeSound(sounds[i].data);
        sounds[i].data = 0;
    }
}

/* A sound that comes from nowhere */
void playSound(char *name)
{
    int n;

    if (soundFlag) {
        n = loadSound(name);
        if (n != -1) {
            voices[11].used = sounds[n].data;
            voices[11].rate = sounds[n].rate;
            voices[11].size = sounds[n].size;
            voices[11].loop = 0;
            voices[11].at = 0;
            voices[11].volume = fixMul(63, soundVolume);
            voices[11].volumes[0] = fixMul(63, soundVolume);
            voices[11].volumes[1] = fixMul(63, soundVolume);
            voices[11].volumes[2] = fixMul(63, soundVolume);
            voices[11].volumes[3] = fixMul(63, soundVolume);
        }
    }
}

void freeSound(void *data)
{
    int i;

    for (i = 8; i < 12; i++)
        if (voices[i].used == data)
            voices[i].used = 0;
    free(data);
}

typedef struct { int command; VEC at; } CAMERA;

/* Plays a sound that comes from a place, on one of four channels: louder left or right, in front or behind */
int playSoundAt(char *name, int channel, VEC *at)
{
    CAMERA c;
    VEC v;
    int n, voice, a, left, right;

    c.at.x = at->x;
    c.at.y = at->y;
    c.at.z = at->z;
    setModelPlace(&c);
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
    voice = channel + 8;
    voices[voice].used = sounds[n].data;
    voices[voice].rate = sounds[n].rate;
    voices[voice].size = sounds[n].size;
    voices[voice].at = 0;
    voices[voice].volume = fixMul(63, soundVolume);
    voices[voice].loop = 0;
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
    voices[voice].volumes[0] = fixMul(right, soundVolume);
    voices[voice].volumes[1] = fixMul(left, soundVolume);
    left = stereoFlag;
    if (left == 2) {
        int front, back;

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
        voices[voice].volumes[2] = fixMul(front, soundVolume);
        voices[voice].volumes[3] = fixMul(back, soundVolume);
        voices[voice].volumes[0] = voices[voice].volumes[0] * front / 64;
        voices[voice].volumes[1] = voices[voice].volumes[1] * front / 64;
    }
    return voice;
}

void loopSound(void *data, int size, int rate)
{
    int volume, i;

    for (i = 8; i < 12; i++) {
        voices[i].used = data;
        voices[i].rate = rate;
        voices[i].size = size;
        voices[i].at = 0;
        voices[i].volume = fixMul(63, soundVolume);
        volume = fixMul(31, soundVolume);
        voices[i].volumes[0] = volume;
        voices[i].volumes[1] = fixMul(31, soundVolume);
        voices[i].volumes[2] = fixMul(0, soundVolume);
        voices[i].volumes[3] = fixMul(0, soundVolume);
        voices[i].loop = 1;
    }
}
