#include "game.h"

int nextSound;

struct { char name[20]; int rate, size; void *data; int free; } sounds[64];

AMBIENTSOUND ambientSounds[32];

int soundCount = 64, ambientSoundCount = 0;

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
    int formatSize;
    int i, number;
    char s[256];
    FILE *f;

    struct { char wave[8]; int size; } head;
    struct { int id, size; } riff, chunk;
    struct { short tag, channels; int rate, bytes; short align; int bits; char more[8]; } format;    /* bits lies two bytes further on than in the file: the original's slip */

    number = findSample(name);
    if (number != -1)
        return number;
    f = openFile("sound", name, "rb");
    if (!f) {
        f = fopen(name, "rb");
        if (!f)
            return -1;
    }
    fread(&riff, 1, 8, f);
    fread(&head, 1, 12, f);
    formatSize = head.size;
    if (formatSize <= 0 || head.size > sizeof format) {
        sprintf(s, "Bad wave length : %d in %s", head.size, name);
        error(s);
    }
    fread(&format, 1, head.size, f);
    format.bits &= 0xffff;
    fread(&chunk, 1, 8, f);
    number = nextSound;
    while (!sounds[number].free) {
        number++;
        number &= soundCount - 1;
    }
    if (sounds[number].data) {
        freeSample(sounds[number].data);
        sounds[number].data = 0;
        sounds[number].name[0] = 0;
    }
    strcpy(sounds[number].name, name);
    sounds[number].data = malloc(chunk.size);
    if (!sounds[number].data) {
        for (i = 0; i < soundCount; i++)
            if (sounds[i].data && sounds[i].free) {
                freeSample(sounds[i].data);
                sounds[i].data = 0;
                sounds[i].name[0] = 0;
            }
        sounds[number].data = malloc(chunk.size);
        if (!sounds[number].data) {
            fclose(f);
            return -1;
        }
    }
    fread(sounds[number].data, chunk.size, 1, f);
    fclose(f);
    sounds[number].size = chunk.size;
    sounds[number].rate = format.rate;
    sounds[number].free = 1;
    nextSound++;
    nextSound &= soundCount - 1;
    return number;
}

void initSFX(void)
{
    int i;

    if (physicalMemory > 9000000)
        soundCount = 16;
    nextSound = 0;
    for (i = 0; i < soundCount; i++) {
        sounds[i].free = 1;
        sounds[i].data = 0;
    }
    for (i = 0; i < 32; i++) {
        sfxVoices[i].used = 0;
        sfxVoices[i].volume = 0;
        sfxVoices[i].volumes[0] = 0;
        sfxVoices[i].volumes[1] = 0;
        sfxVoices[i].volumes[2] = 0;
        sfxVoices[i].volumes[3] = 0;
        sfxVoices[i].at = 0;
        sfxVoices[i].loopStart = 0;
        sfxVoices[i].loopEnd = 0;
        sfxVoices[i].size = 0;
        sfxVoices[i].playing = 0;
        sfxVoices[i].channel = 0;
        sfxVoices[i].atEnd = 0;
    }
}

void killSFX(void)
{
    int i;

    for (i = 0; i < soundCount; i++) {
        if (sounds[i].data)
            freeSample(sounds[i].data);
        sounds[i].data = 0;
        sounds[i].name[0] = 0;
    }
}

/* A sound that comes from nowhere */
void playSFX(char *name)
{
    VEC at;

    at.x = -1;
    at.z = -1;
    at.y = -1;
    playSFXPan(name, 0, &at);
}

void freeSample(void *samples)
{
    int i;

    for (i = 0; i < 32; i++)
        if (sfxVoices[i].used == samples) {
            sfxVoices[i].used = 0;
            sfxVoices[i].volume = 0;
            sfxVoices[i].volumes[0] = 0;
            sfxVoices[i].volumes[1] = 0;
            sfxVoices[i].volumes[2] = 0;
            sfxVoices[i].volumes[3] = 0;
            sfxVoices[i].at = 0;
            sfxVoices[i].loopStart = 0;
            sfxVoices[i].loopEnd = 0;
            sfxVoices[i].size = 0;
            sfxVoices[i].playing = 0;
            sfxVoices[i].channel = 0;
            sfxVoices[i].atEnd = 0;
        }
    free(samples);
}

/* Plays a sound that comes from a place; a place of -1, -1, -1 is nowhere. One that is still playing begins again.
   On channels 1 and 2 only one sound without a place can be heard at a time */
int playSFXPan(char *name, int channel, VEC *at)
{
    int n, i;
    SFXVOICE *voice;

    if (!soundFlag)
        return -1;
    if (name[0] == 0)
        return -1;
    n = loadSample(name);
    if (n == -1)
        return -1;
    for (i = 0; i < 32; i++)
        if (sfxVoices[i].used == sounds[n].data && at->x == -1 && at->y == -1 && at->z == -1) {
            sfxVoices[i].at = 0;
            return i;
        }
    if (channel == 1 || channel == 2)
        for (i = 0; i < 32; i++)
            if (sfxVoices[i].channel == channel && (at->x != -1 || at->y != -1 || at->z != -1)) {
                sfxVoices[i].at = 0;
                return i;
            }
    i = findFreeVoice();
    if (i < 0)
        return -1;
    voice = &sfxVoices[i];
    voice->from.y = at->x;
    voice->from.x = at->z;
    voice->from.z = at->y;
    voice->distance = 0x7fffffff;
    voice->lastDistance = 0x7fffffff;
    voice->playing = 0;
    voice->channel = channel;
    voice->rate = sounds[n].rate;
    voice->size = sounds[n].size;
    voice->at = 0;
    voice->volume = fixMul(63, soundVolume);
    voice->loopStart = 0;
    voice->atEnd = 0;
    voice->used = sounds[n].data;
    return i;
}

void emptySfx(int n, int volume, int pan)
{
}

int playSoundThen(char *name, int channel, VEC *at, void (*atEnd)())
{
    int i;

    i = playSFXPan(name, channel, at);
    if (i >= 0)
        sfxVoices[i].atEnd = atEnd;
    return i;
}

/* The next voice that plays on a channel, or -1 */
int findVoice(int from, int channel)
{
    int i, found;

    found = -1;
    for (i = from; i < 32; i++)
        if (sfxVoices[i].used && sfxVoices[i].channel == channel) {
            found = i;
            break;
        }
    return found;
}

/* Plays a sound whose part goes round, as an engine. Its number stands in for the channel */
int playSFXRepeat(char *name, int x, int y, int z, int volume, int from, int to)
{
    int i, n;
    VEC at;
    SFXVOICE *voice;

    at.x = x;
    at.y = y;
    at.z = z;
    i = playSFXPan(name, 4, &at);
    n = getTime();
    if (i >= 0) {
        voice = &sfxVoices[i];
        voice->volume = fixMul(volume, soundVolume);
        voice->volumes[0] = fixMul(volume / 2, soundVolume);
        voice->volumes[1] = fixMul(volume / 2, soundVolume);
        if (to == 0) {
            voice->loopStart = 1;
            voice->loopEnd = voice->size << 8;
        } else {
            if (from > 0)
                voice->loopStart = from << 8;
            else
                voice->loopStart = 1;
            voice->loopEnd = (to - from) << 8;
        }
        voice->channel = n;
    }
    return n;
}

/* The sounds that belong to places of the level */
void startAmbientSounds(void)
{
    int i, n;
    VEC at;
    AMBIENTSOUND *sound;
    SFXVOICE *voice;

    for (i = 0; i < ambientSoundCount; i++) {
        sound = &ambientSounds[i];
        at.x = sound->at.x;
        at.y = sound->at.y;
        at.z = sound->at.z;
        n = playSFXPan(sound->name, 4, &at);
        if (n >= 0) {
            voice = &sfxVoices[n];
            voice->volume = fixMul(sound->volume, soundVolume);
            voice->volumes[0] = fixMul(sound->volume / 2, soundVolume);
            voice->volumes[1] = fixMul(sound->volume / 2, soundVolume);
            if (sound->loopEnd == 0) {
                voice->loopStart = 1;
                voice->loopEnd = voice->size << 8;
            } else {
                if (sound->loopStart > 0)
                    voice->loopStart = sound->loopStart << 8;
                else
                    voice->loopStart = 1;
                voice->loopEnd = (sound->loopEnd - sound->loopStart) << 8;
            }
        }
    }
}

void stopAmbientSounds(void)
{
    ambientSoundCount = 0;
}
