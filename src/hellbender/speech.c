/* speech.c: the spoken messages of the computer, put together from single words. */

#include "game.h"

#define SPEECH_SIZE 200000

typedef struct {
    int count;
    int parts[4];                       /* the kind in the upper half */
    char *files[2], *texts[2];
} PHRASE;

#define PART_PHRASE 0x10000             /* another phrase, its number in the lower half */
#define PART_FIRST 0x20000
#define PART_SECOND 0x30000
#define PART_NUMBER 0x40000
#define PART_TIME 0x50000
#define PART_GIVEN 0x60000              /* the phrase with the number that was given */

extern int tenSecondsClock, countdown, secondsClock;
extern PHRASE phrases[300];

static unsigned char speechData[SPEECH_SIZE];
static char speechText[256];
int tenSecondsClock, countdown, secondsClock;
int speechLength = 0, speechBusy = 0;
char *hundreds[] = {
    "zero.wav", "one.wav", "two.wav", "three.wav", "four.wav", "five.wav", "six.wav", "seven.wav", "eight.wav", "nine.wav"
};

void startCountdown(int time)
{
    countdown = time;
    secondsClock = 65536;
    tenSecondsClock = 10 * 65536;
}

void stopCountdown(void)
{
    countdown = 0;
    secondsClock = 65536;
    tenSecondsClock = 10 * 65536;
}

/* Says the time that is left: every ten seconds, and the last ten one by one */
void countDown(void)
{
    int seconds;

    if (countdown > 0) {
        seconds = countdown >> 16;
        countdown -= frameTime;
        if (countdown < 0)
            countdown = 0;
        secondsClock -= frameTime;
        if (secondsClock < 0) {
            secondsClock += 65536;
            if (seconds < 10)
                sayPhrase(0, seconds);
        }
        tenSecondsClock -= frameTime;
        if (tenSecondsClock < 0) {
            tenSecondsClock += 10 * 65536;
            if (seconds >= 10)
                sayPhrase(1, seconds);
        }
    }
}

/* Twice as loud */
void makeLouder(unsigned char *data, int size)
{
    int i, n;

    for (i = 0; i < size; i++) {
        n = data[i] * 2 - 256;
        if (n > 127)
            n = 127;
        if (n < -127)
            n = -127;
        n += 128;
        data[i] = n;
    }
}

void loadSpeech(char *name)
{
    struct { char wave[8]; int size; } head;
    struct { int id, size; } riff, data;
    struct { short tag, channels; int rate, bytes; short align; int bits; char more[8]; } format;

    if (commentaryFlag && name && *name) {
        FILE *f;
        f = openFile("sound", name, "rb");
        if (f) {
            fread(&riff, 1, 8, f);
            fread(&head, 1, 12, f);
            fread(&format, 1, head.size, f);
            format.bits &= 0xffff;
            fread(&data, 1, 8, f);
            if (speechLength + data.size < SPEECH_SIZE) {
                int bytes, i;
                fread(&speechData[speechLength], data.size, 1, f);
                for (i = 0; i < data.size; i++) {
                    int n;
                    n = speechData[speechLength + i] * 2 - 256;
                    if (n > 127)
                        n = 127;
                    if (n < -127)
                        n = -127;
                    n += 128;
                    speechData[speechLength + i] = n;
                }
                bytes = data.size;
                speechLength += bytes;
            }
            fclose(f);
        }
    }
}

void loadPhrasePart(char *name)
{
    if (!speechBusy)
        loadSpeech(name);
}

void sayNumber(int number)
{
    int hundred, ten, one;

    hundred = number / 100;
    ten = number % 100 / 10;
    one = number % 100 % 10;
    if (hundred) {
        loadSpeech(hundreds[hundred]);
        loadSpeech("hundred.wav");
    }
    if (number < 20) {
        switch (number) {
        case 0:
            loadSpeech("zero.wav");
            break;
        case 1:
            loadSpeech("one.wav");
            break;
        case 2:
            loadSpeech("two.wav");
            break;
        case 3:
            loadSpeech("three.wav");
            break;
        case 4:
            loadSpeech("four.wav");
            break;
        case 5:
            loadSpeech("five.wav");
            break;
        case 6:
            loadSpeech("six.wav");
            break;
        case 7:
            loadSpeech("seven.wav");
            break;
        case 8:
            loadSpeech("eight.wav");
            break;
        case 9:
            loadSpeech("nine.wav");
            break;
        case 10:
            loadSpeech("ten.wav");
            break;
        case 11:
            loadSpeech("eleven.wav");
            break;
        case 12:
            loadSpeech("twelve.wav");
            break;
        case 13:
            loadSpeech("thirteen.wav");
            break;
        case 14:
            loadSpeech("fourteen.wav");
            break;
        case 15:
            loadSpeech("fifteen.wav");
            break;
        case 16:
            loadSpeech("sixteen.wav");
            break;
        case 17:
            loadSpeech("seventee.wav");
            break;
        case 18:
            loadSpeech("eighteen.wav");
            break;
        case 19:
            loadSpeech("nineteen.wav");
            break;
        }
    } else {
        switch (ten) {
        case 2:
            loadSpeech("twenty.wav");
            break;
        case 3:
            loadSpeech("thirty.wav");
            break;
        case 4:
            loadSpeech("forty.wav");
            break;
        case 5:
            loadSpeech("fifty.wav");
            break;
        case 6:
            loadSpeech("sixty.wav");
            break;
        case 7:
            loadSpeech("seventy.wav");
            break;
        case 8:
            loadSpeech("eighty.wav");
            break;
        case 9:
            loadSpeech("ninety.wav");
            break;
        }
        switch (one) {
        case 1:
            loadSpeech("one.wav");
            break;
        case 2:
            loadSpeech("two.wav");
            break;
        case 3:
            loadSpeech("three.wav");
            break;
        case 4:
            loadSpeech("four.wav");
            break;
        case 5:
            loadSpeech("five.wav");
            break;
        case 6:
            loadSpeech("six.wav");
            break;
        case 7:
            loadSpeech("seven.wav");
            break;
        case 8:
            loadSpeech("eight.wav");
            break;
        case 9:
            loadSpeech("nine.wav");
            break;
        }
    }
}

void sayMinutes(int time)
{
    int minutes, seconds;

    minutes = time / 60;
    seconds = time % 60;
    if (minutes) {
        sayNumber(minutes);
        if (minutes > 1)
            loadSpeech("minutes.wav");
        else
            loadSpeech("minute.wav");
    }
    if (seconds) {
        sayNumber(seconds);
        if (seconds) {
            if (seconds == 1)
                loadSpeech("second.wav");
            else
                loadSpeech("seconds.wav");
        }
    }
}

/* Says a phrase and writes it into speechText */
void sayParts(int phrase, int value)
{
    int i;
    char s[60];

    for (i = 0; i < phrases[phrase].count; i++) {
        switch (phrases[phrase].parts[i] & 0xffff0000) {
        case PART_PHRASE:
            sayParts(phrases[phrase].parts[i] & 0xffff, 0);
            break;
        case PART_FIRST:
            loadPhrasePart(phrases[phrase].files[0]);
            strcat(speechText, " ");
            strcat(speechText, phrases[phrase].texts[0]);
            break;
        case PART_SECOND:
            loadPhrasePart(phrases[phrase].files[1]);
            strcat(speechText, " ");
            strcat(speechText, phrases[phrase].texts[1]);
            break;
        case PART_NUMBER:
            sayNumber(value);
            sprintf(s, " %d", value);
            strcat(speechText, s);
            break;
        case PART_TIME:
            sayMinutes(value);
            sprintf(s, " %d seconds", value);
            strcat(speechText, s);
            break;
        case PART_GIVEN:
            sayParts(value, 0);
            break;
        }
    }
}

int speechPlaying(void)
{
    return findVoice(0, 32) >= 0;
}

/* Says a phrase if nobody is speaking, and shows it */
void sayPhrase(int phrase, int value)
{
    int i, length, time;
    SFXVOICE *voice;

    if (phrase < 0 || phrase >= 300)
        error("Bad phrase!");
    speechBusy = 0;
    if (findVoice(0, 32) >= 0)
        speechBusy = 1;
    if (!speechBusy) {
        memset(speechData, 0, SPEECH_SIZE);
        speechLength = 0;
    }
    speechText[0] = 0;
    sayParts(phrase, value);
    length = strlen(speechText);
    time = length / 20 + 4 << 16;
    if (speechText[0] == ' ')
        for (i = 0; i < length; i++)
            speechText[i] = speechText[i + 1];
    displayMessage(speechText, time);
    if (!speechBusy) {
        i = findFreeVoice();
        if (i >= 0) {
            voice = &sfxVoices[i];
            memset(voice, 0, sizeof(SFXVOICE));
            voice->from.y = -1;
            voice->from.z = -1;
            voice->from.x = -1;
            voice->at = 0;
            voice->volume = 63;
            voice->size = speechLength;
            voice->volumes[0] = 63;
            voice->volumes[1] = 63;
            voice->rate = 11025;
            voice->volumes[2] = 63;
            voice->volumes[3] = 63;
            voice->playing = 0;
            voice->distance = 0x7fffffff;
            voice->lastDistance = 0x7fffffff;
            voice->used = speechData;
            voice->channel = 32;
        }
    }
}
/* The phrase that is this file */
void sayFile(char *name)
{
    int i;
    PHRASE *phrase;

    if (strlen(name) && strcmp(name, "null"))
        for (i = 0; i < 300; i++) {
            phrase = &phrases[i];
            if (phrase->count == 1 && phrase->parts[0] == PART_FIRST && !strcmp(phrase->files[0], name)) {
                sayPhrase(i, 0);
                return;
            }
        }
}
