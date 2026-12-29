#include "game.h"
int modOrder[128], songAt, songRow;
char songTitle[28];
/* declared by address */
extern int musicStarted;
void endOfStartMusic();
void killMod();

extern short periods[][36];
typedef struct { char name[20]; int length, finetune, volume, loop, loopLength; } SAMPLE;
/* The song: its patterns' order and how many there are, the rows' period in ticks and what a row takes */
extern int showModFlag;
void lowMemoryNoMusic();
void stopMusic();
enum { LOOP_LENGTH, TARGET, SLIDE, END };       /* in VOICE.control */

int musicTempo = 500, mixSpeed = 11025, ticksPerRow = 6, modVoices = 4;
char noteNames[36][4] = {
    "C-1", "C#1", "D-1", "D#1", "E-1", "F-1", "F#1", "G-1", "G#1", "A#1", "A#1", "B-1", "C-2", "C#2", "D-2", "D#2", "E-2",
    "F-2", "F#2", "G-2", "G#2", "A#2", "A#2", "B-2", "C-3", "C#3", "D-3", "D#3", "E-3", "F-3", "F#3", "G-3", "G#3", "A#3",
    "A#3", "B-3"
};
short volumeLookup[64][256];
SAMPLE instruments[31];
void *modPatterns[128];
int instrumentsUsed, modTick;
void *modSamples[31];
int patternsOffset, orderStart;
short periods[16][36] = {
    { 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240,
      226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113 },
    { 850, 802, 757, 715, 674, 637, 601, 567, 535, 505, 477, 450, 425, 401, 379, 357, 337, 318, 300, 284, 268, 253, 239,
      225, 213, 201, 189, 179, 169, 159, 150, 142, 134, 126, 119, 113 },
    { 844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474, 447, 422, 398, 376, 355, 335, 316, 298, 282, 266, 251, 237,
      224, 211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118, 112 },
    { 838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470, 444, 419, 395, 373, 352, 332, 314, 296, 280, 264, 249, 235,
      222, 209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118, 111 },
    { 832, 785, 741, 699, 660, 623, 588, 555, 524, 495, 467, 441, 416, 392, 370, 350, 330, 312, 294, 278, 262, 247, 233,
      220, 208, 196, 185, 175, 165, 156, 147, 139, 131, 124, 117, 110 },
    { 826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463, 437, 413, 390, 368, 347, 328, 309, 292, 276, 260, 245, 232,
      219, 206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116, 109 },
    { 820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460, 434, 410, 387, 365, 345, 325, 307, 290, 274, 258, 244, 230,
      217, 205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115, 109 },
    { 814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457, 431, 407, 384, 363, 342, 323, 305, 288, 272, 256, 242, 228,
      216, 204, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114, 108 },
    { 907, 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254,
      240, 226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120 },
    { 900, 850, 802, 757, 715, 675, 636, 601, 567, 535, 505, 477, 450, 425, 401, 379, 357, 337, 318, 300, 284, 268, 253,
      238, 225, 212, 200, 189, 179, 169, 159, 150, 142, 134, 126, 119 },
    { 894, 844, 796, 752, 709, 670, 632, 597, 563, 532, 502, 474, 447, 422, 398, 376, 355, 335, 316, 298, 282, 266, 251,
      237, 223, 211, 199, 188, 177, 167, 158, 149, 141, 133, 125, 118 },
    { 887, 838, 791, 746, 704, 665, 628, 592, 559, 528, 498, 470, 444, 419, 395, 373, 352, 332, 314, 296, 280, 264, 249,
      235, 222, 209, 198, 187, 176, 166, 157, 148, 140, 132, 125, 118 },
    { 881, 832, 785, 741, 699, 660, 623, 588, 555, 524, 494, 467, 441, 416, 392, 370, 350, 330, 312, 294, 278, 262, 247,
      233, 220, 208, 196, 185, 175, 165, 156, 147, 139, 131, 123, 117 },
    { 875, 826, 779, 736, 694, 655, 619, 584, 551, 520, 491, 463, 437, 413, 390, 368, 347, 328, 309, 292, 276, 260, 245,
      232, 219, 206, 195, 184, 174, 164, 155, 146, 138, 130, 123, 116 },
    { 868, 820, 774, 730, 689, 651, 614, 580, 547, 516, 487, 460, 434, 410, 387, 365, 345, 325, 307, 290, 274, 258, 244,
      230, 217, 205, 193, 183, 172, 163, 154, 145, 137, 129, 122, 115 },
    { 862, 814, 768, 725, 684, 646, 610, 575, 543, 513, 484, 457, 431, 407, 384, 363, 342, 323, 305, 288, 272, 256, 242,
      228, 216, 203, 192, 181, 171, 161, 152, 144, 136, 128, 121, 114 }
};
void noteName(), readModSample(), loadMod(), startMusic(), mixSound(), stopVoices();
int tunePeriod(), playModRow(), mixMono(), mixStereo(), mixProLogic();

VOICE voices[12];
char modName[20];
int songLength, patternCount;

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

void killMod(void)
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
void readModSample(FILE *f, SAMPLE *sample)
{
    unsigned char bytes[8];

    fread(sample->name, 22, 1, f);
    fread(bytes, 8, 1, f);
    sample->length = ((bytes[0] << 8) + bytes[1]) * 2;
    sample->finetune = bytes[2] & 15;
    sample->volume = bytes[3];
    sample->loop = ((bytes[4] << 8) + bytes[5]) * 2;
    sample->loopLength = ((bytes[6] << 8) + bytes[7]) * 2;
}

/* Reads a song, a .MOD with 4, 6 or 8 voices and 31 or 15 instruments */
void loadMod(char *name)
{
    char mark[5] = "";
    int start, i, size;
    FILE *f;

    strcpy(modName, name);
    stopMusic();
    killMod();
    orderStart = 950;
    patternsOffset = 1084;
    instrumentsUsed = 31;
    f = openFile("music", name, "rb");
    if (!f) {
        f = fopen(name, "rb");
        if (!f)
            error("Unable to open MOD file");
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
        patternsOffset = 600;
        instrumentsUsed = 15;
    }
    fseek(f, start + 20, 0);
    for (i = 0; i < instrumentsUsed; i++)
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
    fseek(f, patternsOffset + start, 0);
    for (i = 0; i < patternCount; i++) {
        modPatterns[i] = malloc(size);
        if (!modPatterns[i]) {
            killMod();
            lowMemoryNoMusic();
            fclose(f);
            return;
        }
        fread(modPatterns[i], size, 1, f);
    }
    for (i = 0; i < instrumentsUsed; i++)
        if (instruments[i].length > 0) {
            modSamples[i] = malloc(instruments[i].length);
            if (!modSamples[i]) {
                killMod();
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

    songAt = 0;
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
            volumeLookup[i][j] = n * i / 2;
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
    VOICE *voice;
    char s[4];

    if (patternCount) {
        if (songAt >= songLength) {
            songAt = 0;
            songRow = 0;
            modTick = 0;
        }
        if (showModFlag && !modTick)
            printf("T%3d P%3d S%2d : ", songAt, modOrder[songAt], songRow);
        for (i = 0; i < modVoices; i++) {
            voice = &voices[i];
            note = songRow;
            note = ((int *)modPatterns[modOrder[songAt]])[i + note * modVoices];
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
                    voice->control[TARGET] = tunePeriod(period, instruments[voice->instrument - 1].finetune);
                    period = 0;
                }
                if (effect & 255 && command == 3)
                    voice->control[SLIDE] = effect & 255;
                if (voice->control[SLIDE]) {
                    if (voice->rate < voice->control[TARGET]) {
                        voice->rate += voice->control[SLIDE];
                        if (voice->rate > voice->control[TARGET]) {
                            voice->rate = voice->control[TARGET];
                            voice->control[SLIDE] = 0;
                        }
                    }
                    if (voice->rate > voice->control[TARGET]) {
                        voice->rate -= voice->control[SLIDE];
                        if (voice->rate < voice->control[TARGET]) {
                            voice->rate = voice->control[TARGET];
                            voice->control[SLIDE] = 0;
                        }
                    }
                }
            }
            if (!period && sample && command != 3 && command != 5)
                period = voice->rate;
            if (!sample && period && command != 3 && command != 5)
                sample = voice->instrument;
            if (sample)
                voice->instrument = sample;
            if (sample && period && !modTick) {
                n = sample - 1;
                voice->used = modSamples[n];
                voice->volume = fixMul(musicVolume, instruments[n].volume);
                voice->at = 0;
                voice->rate = tunePeriod(period, instruments[n].finetune);
                voice->size = instruments[n].length;
                voice->control[LOOP_LENGTH] = instruments[n].loopLength;
                voice->loop = instruments[n].loop;
                voice->control[SLIDE] = 0;
                voice->instrument = sample;
            }
            switch (effect >> 8 & 15) {
            case 1:
                voice->rate -= effect & 255;
                break;
            case 2:
                voice->rate += effect & 255;
                break;
            case 5:
                voice->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 9:
                if (!modTick)
                    voice->at = (effect & 255) << 16;
                break;
            case 10:
                voice->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 11:
                if (modTick >= ticksPerRow - 1) {
                    songAt = (effect & 255) - 1;
                    songRow = 63;
                    modTick = ticksPerRow;
                }
                break;
            case 12:
                voice->volume = fixMul(musicVolume, effect & 255);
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
                    voice->rate -= effect & 15;
                break;
            case 0xe2:
                if (!modTick)
                    voice->rate += effect & 15;
                break;
            case 0xe5:
                voice->rate = tunePeriod(voice->rate, effect & 15);
                break;
            case 0xea:
                if (!modTick)
                    voice->volume += effect & 15;
                break;
            case 0xeb:
                if (!modTick)
                    voice->volume -= effect & 15;
                break;
            }
            if (voice->rate > 856)
                voice->rate = 856;
            if (voice->rate < 113)
                voice->rate = 113;
            if (voice->volume < 0)
                voice->volume = 0;
            if (voice->volume > 63)
                voice->volume = fixMul(musicVolume, 63);
        }
        modTick++;
        if (modTick >= ticksPerRow) {
            modTick = 0;
            songRow++;
            if (songRow > 63) {
                songRow = 0;
                songAt++;
                if (songAt >= songLength)
                    songAt = 0;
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
        to += volumeLookup[voices[v].volume][NOW(v)]; \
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
    unsigned now;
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
            now = NOW(v) + 128 & 255; \
            n += volumeLookup[voices[v].volume][now]; \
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
    unsigned now;
    int i, left, right, leftVoices, rightVoices;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        if (musicFlag) {
            leftVoices = 0;
            rightVoices = 0;
            MUSIC(leftVoices, 0)
            MUSIC(rightVoices, 1)
            MUSIC(leftVoices, 2)
            MUSIC(rightVoices, 3)
            MUSIC(leftVoices, 4)
            MUSIC(rightVoices, 5)
            left += rightVoices / 2 + leftVoices;
            right += leftVoices / 2 + rightVoices;
        }
#define SOUND(v) \
        if (voices[v].used) { \
            now = NOW(v) + 128 & 255; \
            left += volumeLookup[voices[v].volumes[0]][now]; \
            right += volumeLookup[voices[v].volumes[1]][now]; \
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
int mixProLogic(unsigned char *to)
{
    int count, i, left, right, behind, leftVoices, rightVoices;
    unsigned now;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        behind = 0;
        if (musicFlag) {
            leftVoices = 0;
            rightVoices = 0;
            MUSIC(leftVoices, 0)
            MUSIC(rightVoices, 1)
            MUSIC(leftVoices, 2)
            MUSIC(rightVoices, 3)
            MUSIC(leftVoices, 4)
            MUSIC(rightVoices, 5)
            left += rightVoices / 2 + leftVoices;
            right += leftVoices / 2 + rightVoices;
        }
#define SOUND(v) \
        if (voices[v].used) { \
            now = NOW(v) + 128 & 255; \
            left += volumeLookup[voices[v].volumes[0]][now]; \
            right += volumeLookup[voices[v].volumes[1]][now]; \
            behind += volumeLookup[voices[v].volumes[3]][now]; \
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
        mixProLogic(to);
    if (stereoFlag == 0)
        mixMono(to);
}

void stopVoices(void)
{
    int i;

    for (i = 0; i < 12; i++)
        voices[i].used = 0;
}
