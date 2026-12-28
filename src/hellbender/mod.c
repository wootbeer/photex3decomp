#include "game.h"
/* How far each voice goes for a byte of the output: the song's by their period, the game's by their rate */
#define SET_STEPS \
    for (i = 0; i < modVoices; i++) { \
        if (voices[i].rate) \
            voices[i].step = 3536900 * 256 / voices[i].rate / mixSpeed; \
        else \
            voices[i].step = 0; \
        voices[i].control[END] = voices[i].size << 8; \
    } \
    for (i = 0; i < 32; i++) { \
        if (sfxVoices[i].used) { \
            sfxVoices[i].step = (sfxVoices[i].rate << 8) / mixSpeed; \
            sfxVoices[i].control[2] = sfxVoices[i].size << 8; \
        } \
    } \
    song = voices[0].used || voices[1].used || voices[2].used || voices[3].used || voices[4].used || voices[5].used;
/* Adds a voice of the song */
#define MUSIC(to, n) \
    if (voices[n].used) { \
        to += byteTimes(voices[n].volume, ((char *)voices[n].used)[voices[n].at >> 8]); \
        voices[n].at += voices[n].step; \
        if (voices[n].at >= voices[n].control[END]) \
            voices[n].used = 0; \
    }
/* A sound of the game is at its end: once more, or somebody wants to know */
#define SOUND_END(v) \
    if (v->at >= v->control[2]) { \
        if (v->loopStart) \
            v->at -= v->control[2]; \
        else { \
            if (v->atEnd) \
                v->atEnd(v); \
            v->used = 0; \
            v->playing = 0; \
            v->channel = 0; \
        } \
    }
/* Those that are too far away to be heard go on all the same */
#define REST(count) \
    if (soundFlag) { \
        for (n = mixedSounds; n < 32; n++) { \
            voice = &sfxVoices[n]; \
            if (voice->used) { \
                voice->at += voice->step * count; \
                SOUND_END(voice) \
            } \
        } \
    }
#define LIMIT(n) \
    if (n > 8191) \
        n = 8191; \
    if (n < -8191) \
        n = -8191;

/* A sample times a volume, halved */

SFXVOICE sfxVoices[32];

__inline int byteTimes(int volume, char sample)
{
    __asm {
        mov al, byte ptr volume
        mov ah, sample
        imul ah
        shl eax, 16
        sar eax, 17
    }
}

typedef struct { char name[20]; int length, finetune, volume, loop, loopLength; } SAMPLE;

extern short periods[][36];
void *modSamples[31], *modPatterns[128];
/* The song: its patterns' order and how many there are, the rows' period in ticks and what a row takes */
extern int showModFlag;
int modOrder[128], patternCount, instrumentsUsed, patternsOffset, orderStart;

char modName[20], songTitle[20];
SAMPLE instruments[31];
extern int musicStarted;
int mixedSounds;
int songLength, modTick;

enum { LOOP_LENGTH, TARGET, SLIDE, END };       /* in VOICE.control */

int musicTempo = 500, mixSpeed = 11025, ticksPerRow = 6, modVoices = 4, monoSfx = 0, maxMixedSounds = 6;
char noteNames[36][4] = {
    "C-1", "C#1", "D-1", "D#1", "E-1", "F-1", "F#1", "G-1", "G#1", "A#1", "A#1", "B-1", "C-2", "C#2", "D-2", "D#2", "E-2",
    "F-2", "F#2", "G-2", "G#2", "A#2", "A#2", "B-2", "C-3", "C#3", "D-3", "D#3", "E-3", "F-3", "F#3", "G-3", "G#3", "A#3",
    "A#3", "B-3"
};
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

VOICE voices[8];
int songAt, songRow;

/* The note a period stands for */
void noteName(char *text, int period)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (periods[0][i] == period) {
            found = i;
            break;
        }
    if (found == -1) {
        sprintf(text, "...");
        return;
    }
    sprintf(text, "%s", noteNames[found]);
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
    patternCount = songLength = 0;
}

/* An instrument of a .MOD: its numbers have the high byte first and count words */
void readModSample(FILE *f, SAMPLE *sample)
{
    unsigned char b[8];

    fread(sample->name, 22, 1, f);
    fread(b, 8, 1, f);
    sample->length = ((b[0] << 8) + b[1]) * 2;
    sample->finetune = b[2] & 15;
    sample->volume = b[3];
    sample->loop = ((b[4] << 8) + b[5]) * 2;
    sample->loopLength = ((b[6] << 8) + b[7]) * 2;
}

/* Reads a song, a .MOD with 4, 6 or 8 voices and 31 or 15 instruments */
void loadMod(char *name)
{
    FILE *f;
    int i, start, size, n;
    char mark[5] = { 0, 0, 0, 0, 0 };

    strcpy(modName, name);
    stopMusic();
    killMod();
    cdAudioPlaying = 0;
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
    for (i = 0; i < 128; i++)
        modOrder[i] = getc(f);
    patternCount = 0;
    for (i = 0; i < 128; i++)
        if (modOrder[i] > patternCount)
            patternCount = modOrder[i];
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
    for (n = 0; n < instrumentsUsed; n++)
        if (instruments[n].length > 0) {
            modSamples[n] = malloc(instruments[n].length);
            if (!modSamples[n]) {
                killMod();
                lowMemoryNoMusic();
                fclose(f);
                return;
            }
            fread(modSamples[n], instruments[n].length, 1, f);
        }
    fclose(f);
}

void startMusic(void)
{
    int i, track;

    musicStarted = 1;
    track = cdAudioPlaying;
    if (track && redbookFlag) {
        stopMusic();
        musicStarted = 1;
        stopCd();
        startCdTrack(track);
        killMod();
        endOfStartMusic();
        return;
    }
    stopCd();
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
    int i;

    if (!patternCount)
        return 1;
    if (songLength <= songAt) {
        songAt = 0;
        songRow = 0;
        modTick = 0;
    }
    if (showModFlag && !modTick)
        printf("T%3d P%3d S%2d : ", songAt, modOrder[songAt], songRow);
    for (i = 0; i < modVoices; i++) {
        int command, note, effect, n, sample, period;
        VOICE *voice;

        voice = &voices[i];
        note = songRow;
        note = ((int *)modPatterns[modOrder[songAt]])[i + note * modVoices];
        sample = (note & 0xf0) + (note >> 20 & 15);
        period = ((note & 15) << 8) + (note >> 8 & 255);
        effect = (note >> 24 & 255) + ((note >> 16 & 15) << 8);
        if (sample > 31)
            sample = 0;
        if (showModFlag && !modTick) {
            char s[4];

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
            voice->instrument = sample;
            voice->control[SLIDE] = 0;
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
    if (ticksPerRow <= modTick) {
        modTick = 0;
        songRow++;
        if (songRow > 63) {
            songRow = 0;
            songAt++;
            if (songLength <= songAt)
                songAt = 0;
        }
    }
    if (showModFlag && !modTick)
        printf("\n");
    return 1;
}

#define NOW(v) ((char *)voices[v].used)[voices[v].at >> 8]

/* A free voice of the game's, or -1 */
int findFreeVoice(void)
{
    int i, n = -1;

    holdSound();
    for (i = 0; i < 32; i++)
        if (!sfxVoices[i].used) {
            n = i;
            break;
        }
    releaseSound();
    return n;
}

int compareDistances(SFXVOICE *a, SFXVOICE *b)
{
    if (b->distance == a->distance)
        return 0;
    if (b->distance < a->distance)
        return 1;
    return -1;
}

/* How loud each sound is at each side, and the nearest first: only those are mixed */
void placeSounds(void)
{
    SFXVOICE *voice;
    int dx, sinP, cosP, sinB, cosB, sinH, cosH, a0, a1, a2, b0, b1, b2, c0, c1, c2, i, n, x, y, z, dy, dz, left, right, front, back, sum, speech;

    sinP = sine(lastCameraPitch);
    cosP = cosine(lastCameraPitch);
    sinB = sine(lastCameraBank);
    cosB = cosine(lastCameraBank);
    sinH = sine(lastCameraHeading);
    cosH = cosine(lastCameraHeading);
    a0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    a1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    a2 = fixMul(sinH, cosP);
    b0 = fixMul(sinB, cosP);
    b1 = fixMul(cosB, cosP);
    b2 = -sinP;
    c0 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    c1 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    c2 = fixMul(cosH, cosP);
    for (i = 0; i < 32; i++) {
        if (sfxVoices[i].used) {
            if (sfxVoices[i].from.y == -1 && sfxVoices[i].from.x == -1 && sfxVoices[i].from.z == -1) {      /* everywhere */
                sfxVoices[i].distance = 0;
                sfxVoices[i].volumes[0] = fixMul(63, soundVolume);
                sfxVoices[i].volumes[1] = fixMul(63, soundVolume);
                sfxVoices[i].volumes[2] = fixMul(63, soundVolume);
                sfxVoices[i].volumes[3] = fixMul(63, soundVolume);
                sfxVoices[i].volume = fixMul(63, soundVolume);
            } else {
                sfxVoices[i].distance = abs(distance(lastEye.x, lastEye.y, lastEye.z, sfxVoices[i].from.y, sfxVoices[i].from.z, sfxVoices[i].from.x));
                dx = DELTA(sfxVoices[i].from.y, lastEye.x);
                dy = DELTA(sfxVoices[i].from.z, lastEye.y);
                dz = DELTA(sfxVoices[i].from.x, lastEye.z);
                x = fixMul(dx, a0) + fixMul(dy, b0) + fixMul(dz, c0);
                y = fixMul(dx, a1) + fixMul(dy, b1) + fixMul(dz, c1);
                z = fixMul(dx, a2) + fixMul(dy, b2) + fixMul(dz, c2);
                if (sfxVoices[i].distance <= 0x400000) {
                    n = fixMul((((0x400000 - sfxVoices[i].distance) * 100 / 0x400000) << 16) / 100, soundVolume);
                    left = x / 16384;
                    if (left < -63)
                        left = -63;
                    if (left > 63)
                        left = 63;
                    right = 32 - left / 2;
                    left = left / 2 + 32;
                    if (right > 63)
                        right = 63;
                    if (right < 0)
                        right = 0;
                    if (left > 63)
                        left = 63;
                    if (left < 0)
                        left = 0;
                    if (monoSfx)
                        right = left;
                    sum = right + left;
                    if (sum > 63)
                        sum = 63;
                    if (sum < 0)
                        sum = 0;
                    sfxVoices[i].volume = fixMul(sum, n);
                    sfxVoices[i].volumes[0] = fixMul(right, n);
                    sfxVoices[i].volumes[1] = fixMul(left, n);
                    if (stereoFlag == 2) {
                        front = z / 16384;
                        if (front < -63)
                            front = -63;
                        if (front > 63)
                            front = 63;
                        back = 32 - front / 2;
                        front = front / 2 + 32;
                        if (front > 63)
                            front = 63;
                        if (front < 0)
                            front = 0;
                        if (back > 63)
                            back = 63;
                        if (back < 0)
                            back = 0;
                        sfxVoices[i].volumes[2] = fixMul(front, n);
                        sfxVoices[i].volumes[3] = fixMul(back, n);
                        sfxVoices[i].volumes[0] *= front / 64;
                        sfxVoices[i].volumes[1] *= front / 64;
                    }
                } else {
                    sfxVoices[i].volumes[0] = 0;
                    sfxVoices[i].volumes[1] = 0;
                    sfxVoices[i].volumes[2] = 0;
                    sfxVoices[i].volumes[3] = 0;
                    sfxVoices[i].volume = 0;
                }
            }
        } else {
            sfxVoices[i].distance = 0x7fffffff;
            sfxVoices[i].volumes[0] = 0;
            sfxVoices[i].volumes[1] = 0;
            sfxVoices[i].volumes[2] = 0;
            sfxVoices[i].volumes[3] = 0;
            sfxVoices[i].volume = 0;
        }
    }
    qsort(sfxVoices, 32, sizeof(SFXVOICE), compareDistances);
    speech = 0;
    for (i = 0; i < 32; i++)
        if (sfxVoices[i].channel == 32 && sfxVoices[i].used) {
            speech = 1;
            break;
        }
    if (speech)                                     /* the others are less loud while somebody speaks */
        for (i = 0; i < 32; i++) {
            if (sfxVoices[i].channel != 32) {
                voice = &sfxVoices[i];
                voice->volume >>= 1;
                voice->volumes[0] >>= 1;
                voice->volumes[1] >>= 1;
                voice->volumes[2] >>= 1;
                voice->volumes[3] >>= 1;
            }
        }
    for (i = 0; i < 32; i++)
        sfxVoices[i].lastDistance = i;
    mixedSounds = 0;
    for (i = 0; i < maxMixedSounds; i++) {
        if (!sfxVoices[i].used || !sfxVoices[i].volume && !sfxVoices[i].volumes[0] && !sfxVoices[i].volumes[1])
            break;
        mixedSounds++;
    }
}

int mixMono(unsigned char *to)
{
    int i, j, song, sum, count, n;
    SFXVOICE *voice;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; count > i; i++) {
        sum = 0;
        if (musicFlag && song) {
            MUSIC(sum, 0)
            MUSIC(sum, 1)
            MUSIC(sum, 2)
            MUSIC(sum, 3)
            MUSIC(sum, 4)
            MUSIC(sum, 5)
        }
        if (soundFlag) {
            for (j = 0; j < mixedSounds; j++) {
                voice = &sfxVoices[j];
                if (voice->used) {
                    sum += byteTimes(voice->volume, (char)(((char *)voice->used)[voice->at >> 8] - 128));
                    voice->at += voice->step;
                    SOUND_END(voice)
                }
            }
        }
        LIMIT(sum)
        sum = (sum >> 6) + 128;
        to[i] = sum;
    }
    REST(count)
    return count;
}

int mixStereo(unsigned char *to)
{
    int j, right, n, count, i, song, left, a, b;
    unsigned c;
    SFXVOICE *voice;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        if (musicFlag && song) {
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
        if (soundFlag) {
            for (j = 0; mixedSounds > j; j++) {
                voice = &sfxVoices[j];
                if (voice->used) {
                    c = ((char *)voice->used)[voice->at >> 8] + 128 & 255;
                    left += byteTimes(voice->volumes[0], c);
                    right += byteTimes(voice->volumes[1], c);
                    voice->at += voice->step;
                    SOUND_END(voice)
                }
            }
        }
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    REST(count)
    return count * 2;
}

int mixProLogic(unsigned char *to)
{
    int count, n, i, j, song, left, right, a, b, behind;
    unsigned c;
    SFXVOICE *voice;

    count = mixSpeed * 60 / musicTempo / ticksPerRow;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        behind = 0;
        if (musicFlag && song) {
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
        if (soundFlag) {
            for (j = 0; j < mixedSounds; j++) {
                voice = &sfxVoices[j];
                if (voice->used) {
                    c = ((char *)voice->used)[voice->at >> 8] + 128 & 255;
                    left += byteTimes(voice->volumes[0], c);
                    right += byteTimes(voice->volumes[1], c);
                    behind += byteTimes(voice->volumes[3], c);
                    voice->at += voice->step;
                    SOUND_END(voice)
                }
            }
        }
        left += behind;
        right -= behind;
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    REST(count)
    return count * 2;
}

int mixSound(unsigned char *to)
{
    if (soundFlag)
        placeSounds();
    switch (stereoFlag) {
    case 1:
        return mixStereo(to);
    case 2:
        return mixProLogic(to);
    }
    return mixMono(to);
}

void stopGameSounds(void)
{
    int i;

    for (i = 0; i < 32; i++) {
        sfxVoices[i].used = 0;
        sfxVoices[i].playing = 0;
        sfxVoices[i].channel = 0;
        sfxVoices[i].atEnd = 0;
    }
}

void stopSong(void)
{
    int i;

    for (i = 0; i < 8; i++)
        voices[i].used = 0;
    musicStarted = 0;
}

void stopVoices(void)
{
    stopSong();
    stopGameSounds();
    stopCd();
}
