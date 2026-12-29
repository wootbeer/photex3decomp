#include "game.h"

int nextSound;

struct { char name[20]; int rate, size; void *data; } sounds[16];

int soundCount = 8;

int findSample(char *name)
{
    int i;

    for (i = 0; i < soundCount; i++)
        if (strcmp(sounds[i].name, name) == 0 && sounds[i].data)
            return i;
    return -1;
}

/* The number of a sound, loaded if it is not there yet. Only the last ones are kept */
int loadSample(char *name)
{
    int i, n;
    FILE *f;

    struct { char wave[8]; int size; } head;
    struct { int id, size; } riff, chunk;
#pragma pack(1)
    struct { short tag, channels; int rate, bytes; short align; int bits; char more[10]; } format;
#pragma pack()

    n = findSample(name);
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
    fread(&chunk, 1, 8, f);
    n = nextSound;
    if (sounds[n].data) {
        freeSample(sounds[n].data);
        sounds[n].data = 0;
    }
    strcpy(sounds[n].name, name);
    sounds[n].data = malloc(chunk.size);
    if (!sounds[n].data) {
        for (i = 0; i < soundCount; i++)
            if (sounds[i].data) {
                freeSample(sounds[i].data);
                sounds[i].data = 0;
            }
        sounds[n].data = malloc(chunk.size);
        if (!sounds[n].data) {
            fclose(f);
            return -1;
        }
    }
    fread(sounds[n].data, chunk.size, 1, f);
    fclose(f);
    sounds[n].size = chunk.size;
    sounds[n].rate = format.rate;
    nextSound++;
    nextSound &= soundCount - 1;
    return n;
}

void initSFX(void)
{
    nextSound = 0;
    if (physicalMemory > 9000000)
        soundCount = 16;
}

void killSFX(void)
{
    int i;

    for (i = 0; i < soundCount; i++) {
        if (sounds[i].data)
            freeSample(sounds[i].data);
        sounds[i].data = 0;
    }
}

/* A sound that comes from nowhere */
void playSFX(char *name)
{
    int n, voice;

    if (soundFlag) {
        n = loadSample(name);
        if (n != -1) {
            voice = 11;
            voices[voice].used = sounds[n].data;
            voices[voice].rate = sounds[n].rate;
            voices[voice].size = sounds[n].size;
            voices[voice].at = 0;
            voices[voice].volume = fixMul(63, soundVolume);
            voices[voice].volumes[0] = fixMul(63, soundVolume);
            voices[voice].volumes[1] = fixMul(63, soundVolume);
            voices[voice].volumes[2] = fixMul(63, soundVolume);
            voices[voice].volumes[3] = fixMul(63, soundVolume);
            voices[voice].loop = 0;
        }
    }
}

void freeSample(void *samples)
{
    int i;

    for (i = 8; i < 12; i++)
        if (voices[i].used == samples)
            voices[i].used = 0;
    free(samples);
}

/* Plays a sound that comes from a place, on one of four channels: louder left or right, in front or behind */
int playSFXPan(char *name, int channel, VEC *at)
{
    CAMERA camera;
    VEC seen;
    int n, voice, pan, left, right;

    camera.at.x = at->x;
    camera.at.y = at->y;
    camera.at.z = at->z;
    setPlace(&camera);
    seen.x = 0;
    seen.y = 0;
    seen.z = 0;
    seen = viewPoint(&seen);
    seen.x >>= viewShift;
    seen.y >>= viewShift;
    seen.z >>= viewShift;
    if (channel < 0 || channel > 3)
        error("Bad SFX channel");
    if (!soundFlag)
        return -1;
    n = loadSample(name);
    if (n == -1)
        return -1;
    voice = channel + 8;
    voices[voice].used = sounds[n].data;
    voices[voice].rate = sounds[n].rate;
    voices[voice].size = sounds[n].size;
    voices[voice].at = 0;
    voices[voice].volume = fixMul(63, soundVolume);
    voices[voice].loop = 0;
    pan = seen.x / 16384;
    if (pan < -63)
        pan = -63;
    if (pan > 63)
        pan = 63;
    pan /= 2;
    left = 32 - pan;
    right = pan + 32;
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

        pan = seen.z / 16384;
        if (pan < -63)
            pan = -63;
        if (pan > 63)
            pan = 63;
        pan /= 2;
        front = 32 - pan;
        back = pan + 32;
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

void playSFXRepeat(void *samples, int size, int rate)
{
    int volume, i;

    for (i = 8; i < 12; i++) {
        voices[i].used = samples;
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
