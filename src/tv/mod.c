#include "game.h"

/* declared by address */
extern int musicStarted, musicTempo, ticksPerRow, songLength, modTick, songPosition, songRow;
void endOfStartMusic();
void freeMod();

extern short periods[][36];
typedef struct { char name[20]; int length, finetune, volume, loop, loopLength; } SAMPLE;
extern void *modSamples[31], *modPatterns[128];
extern char noteNames[36][4];
extern short volumeTable[64][256];

/* The song: its patterns' order and how many there are, the rows' period in ticks and what a row takes */
extern int showModFlag, modVoices, modOrder[128], patternCount, instrumentCount, patternsStart, orderStart;
extern char modName[], songTitle[20];
extern SAMPLE instruments[31];
void lowMemoryNoMusic();
void stopMusic();
enum { LOOP_LENGTH, TARGET, SLIDE, END };       /* in VOICE.control */

/* The note a period stands for */
void noteName(char *s, int period)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (periods[0][i] == period) {
            found = i;
            break;
        }
    if (found == -1) {
        sprintf(s, "...");
        return;
    }
    sprintf(s, "%s", noteNames[found]);
}

void freeMod(void)
{
    int i;

    i = 0;
    while (i < 31) {
        if (modSamples[i]) {
            free(modSamples[i]);
            modSamples[i] = 0;
        }
        i++;
    }
    i = 0;
    while (i < 128) {
        if (modPatterns[i]) {
            free(modPatterns[i]);
            modPatterns[i] = 0;
        }
        i++;
    }
    songLength = 0;
}

/* An instrument of a .MOD: its numbers have the high byte first and count words */
void readModSample(FILE *f, SAMPLE *p)
{
    unsigned char b[8];

    fread(p->name, 22, 1, f);
    fread(b, 8, 1, f);
    p->length = ((b[0] << 8) + b[1]) * 2;
    p->finetune = b[2] & 15;
    p->volume = b[3];
    p->loop = ((b[4] << 8) + b[5]) * 2;
    p->loopLength = ((b[6] << 8) + b[7]) * 2;
}

/* Reads a song, a .MOD with 4, 6 or 8 voices and 31 or 15 instruments */
void loadMod(char *name)
{
    char mark[5] = "";
    int start, i, size;
    FILE *f;

    strcpy(modName, name);
    stopMusic();
    freeMod();
    orderStart = 950;
    patternsStart = 1084;
    instrumentCount = 31;
    f = openFile("music", name, "rb");
    if (!f) {
        f = fopen(name, "rb");
        if (!f)
            fatalError("Unable to open MOD file");
    }
    start = ftell(f);
    fread(songTitle, 20, 1, f);
    fseek(f, start + 1080, 0);
    fread(mark, 4, 1, f);
    modVoices = 4;
    if (!strcmp(mark, "6CHN"))
        modVoices = 6;
    else if (!strcmp(mark, "8CHN"))
        modVoices = 8;
    else if (!strcmp(mark, "FLT8"))
        modVoices = 8;
    else if (!strcmp(mark, "FLT4"))
        modVoices = 4;
    else if (strcmp(mark, "M.K.")) {
        orderStart = 470;
        patternsStart = 600;
        instrumentCount = 15;
    }
    fseek(f, start + 20, 0);
    for (i = 0; i < instrumentCount; i++)
        readModSample(f, &instruments[i]);
    fseek(f, orderStart + start, 0);
    songLength = getc(f);
    fseek(f, orderStart + 2 + start, 0);
    i = 0;
    while (i < 128) {
        modOrder[i] = getc(f);
        i++;
    }
    patternCount = 0;
    i = 0;
    while (i < 128) {
        if (modOrder[i] > patternCount)
            patternCount = modOrder[i];
        i++;
    }
    patternCount++;
    size = modVoices * 256;
    fseek(f, patternsStart + start, 0);
    for (i = 0; i < patternCount; i++) {
        modPatterns[i] = malloc(size);
        if (!modPatterns[i]) {
            freeMod();
            lowMemoryNoMusic();
            fclose(f);
            return;
        }
        fread(modPatterns[i], size, 1, f);
    }
    for (i = 0; i < instrumentCount; i++)
        if (instruments[i].length > 0) {
            modSamples[i] = malloc(instruments[i].length);
            if (!modSamples[i]) {
                freeMod();
                lowMemoryNoMusic();
                fclose(f);
                return;
            }
            fread(modSamples[i], instruments[i].length, 1, f);
        }
    fclose(f);
}

/* Starts the music */
void startMusic(void)
{
    int i, j, n;

    songPosition = 0;
    songRow = 0;
    modTick = 0;
    for (i = 0; i < 8; i++) {
        voices[i].used = 0;
        voices[i].loop = 0;
        voices[i].control[0] = 0;
    }
    musicTempo = 500;
    ticksPerRow = 6;
    for (i = 0; i < 64; i++)
        for (j = 0; j < 256; j++) {
            n = j;
            if (n > 127)
                n |= 0xffffff00;
            volumeTable[i][j] = n * i / 2;
        }
    musicStarted = 1;
    endOfStartMusic();
}

int tunePeriod(int key, int row)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (key == periods[0][i]) {
            found = i;
            break;
        }
    if (found == -1)
        return key;
    return periods[row][found];
}

/* One tick of the song: what the row says for each voice */
int playModRow(void)
{
    int i, command, note, effect, n, sample, period;
    VOICE *v;
    char s[4];

    if (patternCount) {
        if (songPosition >= songLength) {
            songPosition = 0;
            songRow = 0;
            modTick = 0;
        }
        if (showModFlag && !modTick)
            printf("T%3d P%3d S%2d : ", songPosition, modOrder[songPosition], songRow);
        for (i = 0; i < modVoices; i++) {
            v = &voices[i];
            note = songRow;
            note = ((int *)modPatterns[modOrder[songPosition]])[i + note * modVoices];
            sample = (note & 0xf0) + (note >> 20 & 15);
            period = ((note & 15) << 8) + (note >> 8 & 255);
            effect = (note >> 24 & 255) + ((note >> 16 & 15) << 8);
            if (sample > 31)
                sample = 0;
            if (showModFlag && !modTick) {
                noteName(s, period);
                printf("%s %2d %3x   ", s, sample, effect);
            }
            command = effect >> 8 & 255;
            if (command == 3 || command == 5) {
                if (period && command == 3) {
                    v->control[TARGET] = tunePeriod(period, instruments[v->instrument - 1].finetune);
                    period = 0;
                }
                if (effect & 255 && command == 3)
                    v->control[SLIDE] = effect & 255;
                if (v->control[SLIDE]) {
                    if (v->rate < v->control[TARGET]) {
                        v->rate += v->control[SLIDE];
                        if (v->rate > v->control[TARGET]) {
                            v->rate = v->control[TARGET];
                            v->control[SLIDE] = 0;
                        }
                    }
                    if (v->rate > v->control[TARGET]) {
                        v->rate -= v->control[SLIDE];
                        if (v->rate < v->control[TARGET]) {
                            v->rate = v->control[TARGET];
                            v->control[SLIDE] = 0;
                        }
                    }
                }
            }
            if (!period && sample && command != 3 && command != 5)
                period = v->rate;
            if (!sample && period && command != 3 && command != 5)
                sample = v->instrument;
            if (sample)
                v->instrument = sample;
            if (sample && period && !modTick) {
                n = sample - 1;
                v->used = modSamples[n];
                v->volume = fixMul(musicVolume, instruments[n].volume);
                v->at = 0;
                v->rate = tunePeriod(period, instruments[n].finetune);
                v->size = instruments[n].length;
                v->control[LOOP_LENGTH] = instruments[n].loopLength;
                v->loop = instruments[n].loop;
                v->control[SLIDE] = 0;
                v->instrument = sample;
            }
            switch (effect >> 8 & 15) {
            case 1:
                v->rate -= effect & 255;
                break;
            case 2:
                v->rate += effect & 255;
                break;
            case 5:
                v->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 9:
                if (!modTick)
                    v->at = (effect & 255) << 16;
                break;
            case 10:
                v->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 11:
                if (modTick >= ticksPerRow - 1) {
                    songPosition = (effect & 255) - 1;
                    songRow = 63;
                    modTick = ticksPerRow;
                }
                break;
            case 12:
                v->volume = fixMul(musicVolume, effect & 255);
                break;
            case 13:
                songRow = 63;
                break;
            case 15:
                n = effect & 255;
                if (n == 0)
                    n = 1;
                if (n < 32 && n > 0) {
                    musicTempo = 3000 / n;
                    ticksPerRow = n;
                } else {
                    musicTempo = n * 24 / 6;
                    ticksPerRow = 6;
                }
                break;
            }
            switch (effect >> 4 & 255) {
            case 0xe1:
                if (!modTick)
                    v->rate -= effect & 15;
                break;
            case 0xe2:
                if (!modTick)
                    v->rate += effect & 15;
                break;
            case 0xe5:
                v->rate = tunePeriod(v->rate, effect & 15);
                break;
            case 0xea:
                if (!modTick)
                    v->volume += effect & 15;
                break;
            case 0xeb:
                if (!modTick)
                    v->volume -= effect & 15;
                break;
            }
            if (v->rate > 856)
                v->rate = 856;
            if (v->rate < 113)
                v->rate = 113;
            if (v->volume < 0)
                v->volume = 0;
            if (v->volume > 63)
                v->volume = fixMul(musicVolume, 63);
        }
        modTick++;
        if (modTick >= ticksPerRow) {
            modTick = 0;
            songRow++;
            if (songRow > 63) {
                songRow = 0;
                songPosition++;
                if (songPosition >= songLength)
                    songPosition = 0;
            }
        }
        if (showModFlag && !modTick)
            printf("\n");
    }
    return 1;
}

/* How far each voice goes for a byte of the output: the song's by their period, the game's by their rate */
#define SET_STEPS \
    for (i = 0; i < modVoices; i++) { \
        if (voices[i].rate) \
            voices[i].step = 3536900 * 256 / voices[i].rate / mixSpeed; \
        else \
            voices[i].step = 0; \
        voices[i].control[END] = voices[i].size << 8; \
    } \
    for (i = 8; i < 12; i++) { \
        voices[i].step = (voices[i].rate << 8) / mixSpeed; \
        voices[i].control[END] = voices[i].size << 8; \
    }
#define NOW(v) ((unsigned char *)voices[v].used)[voices[v].at >> 8]
/* Adds a voice of the song */
#define MUSIC(to, v) \
    if (voices[v].used) { \
        to += volumeTable[voices[v].volume][NOW(v)]; \
        voices[v].at += voices[v].step; \
        if (voices[v].at >= voices[v].control[END]) \
            voices[v].used = 0; \
    }
/* and goes on with one of the game's */
#define NEXT(v) \
    voices[v].at += voices[v].step; \
    if (voices[v].at >= voices[v].control[END]) { \
        if (voices[v].loop) \
            voices[v].at -= voices[v].control[END]; \
        else \
            voices[v].used = 0; \
    }
#define LIMIT(n) \
    if (n > 8191) \
        n = 8191; \
    if (n < -8191) \
        n = -8191;

/* The sound until the next tick, for one loudspeaker */
int mixMono(unsigned char *to)
{
    int count, n;
    unsigned c;
    int i;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        n = 0;
        if (musicFlag) {
            MUSIC(n, 0)
            MUSIC(n, 1)
            MUSIC(n, 2)
            MUSIC(n, 3)
            MUSIC(n, 4)
            MUSIC(n, 5)
        }
#define SOUND(v) \
        if (voices[v].used) { \
            c = NOW(v) + 128 & 255; \
            n += volumeTable[voices[v].volume][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        LIMIT(n)
        n = (n >> 6) + 128;
        to[i] = n;
    }
    return count;
}

/* The same for two */
int mixStereo(unsigned char *to)
{
    int count;
    unsigned c;
    int i, left, right, a, b;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        if (musicFlag) {
            a = 0;
            b = 0;
            MUSIC(a, 0)
            MUSIC(b, 1)
            MUSIC(a, 2)
            MUSIC(b, 3)
            MUSIC(a, 4)
            MUSIC(b, 5)
            left += b / 2 + a;
            right += a / 2 + b;
        }
#define SOUND(v) \
        if (voices[v].used) { \
            c = NOW(v) + 128 & 255; \
            left += volumeTable[voices[v].volumes[0]][c]; \
            right += volumeTable[voices[v].volumes[1]][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    return count * 2;
}

/* The same with surround: what comes from behind is added on the left and taken away on the right */
int mixSurround(unsigned char *to)
{
    int count, i, left, right, behind, a, b;
    unsigned c;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        behind = 0;
        if (musicFlag) {
            a = 0;
            b = 0;
            MUSIC(a, 0)
            MUSIC(b, 1)
            MUSIC(a, 2)
            MUSIC(b, 3)
            MUSIC(a, 4)
            MUSIC(b, 5)
            left += b / 2 + a;
            right += a / 2 + b;
        }
#define SOUND(v) \
        if (voices[v].used) { \
            c = NOW(v) + 128 & 255; \
            left += volumeTable[voices[v].volumes[0]][c]; \
            right += volumeTable[voices[v].volumes[1]][c]; \
            behind += volumeTable[voices[v].volumes[3]][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        left += behind;
        right -= behind;
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    return count * 2;
}

void mixSound(unsigned char *to)
{
    if (stereoFlag == 1)
        mixStereo(to);
    if (stereoFlag == 2)
        mixSurround(to);
    if (stereoFlag == 0)
        mixMono(to);
}

void stopVoices(void)
{
    int i;

    for (i = 0; i < 12; i++)
        voices[i].used = 0;
}
