/* wcc386 /4s /oatx /oe=17 /fpi /fp3 /zq */
#include "game.h"
/* declared by address */
extern int showModFlag, windowsFlag, musicStarted, maxMonoSpeed, maxStereoSpeed, songAt, songRow;
void drawText();
void editLine();
void loadMod();
int playModRow();
void soundDebugMenu();
void startMusic();
int mixSound();
void stopVoices();
void fillMixBuffer();
void testSamples();
void waitNoKey();
void restartSound();
void endOfSongMenu();

extern char keys[128];

#pragma function(memset);

typedef struct { unsigned short selector, segment; } DOSBLOCK;
char *soundBuffer;
DOSBLOCK mixBufferMemory;
DOSBLOCK allocDosMemory(int size);

int soundPhase = -1, backfillMode = 1, soundBusy = 0;
char *soundCardNames[10] = {
    "Aria, Sierra Semiconductor", "Advanced Gravis UltraSound", "No digital sound card", "ProAudio Spectrum 16",
    "ProAudio Spectrum 8", "Sound Blaster 16", "SoundBlaster CLONE", "SoundBlaster, Creative Labs", "Sound Blaster Pro",
    "Default"
};
int stereoSpeeds[10] = { 22050, 22050, 11025, 22050, 22050, 22050, 22050, 11025, 11025, 22050 };
int monoSpeeds[12] = { 22050, 44100, 11025, 22050, 22050, 44100, 22050, 22050, 22050, 22050, 0, 0 };
void callDigpak(), setDpmiMode(), digPlay(), stopDigpak(), setPlayMode(), loadSoundDriver();
int mixBufferFilled;
void initSound(), freeSoundDriver(), feedBackfill(), feedPolled(), feedSound(), stopMusic(), setMixSpeed(), songMenu(),
    soundTick(), endOfStartMusic();
int postAudioPending(), audioCapabilities(), massageAudio(), reportDmac(), pendingAddress(), semaphoreAddress(),
    setBackFillMode(), audioPendingStatus();

void callDigpak(union REGS *r)
{
    soundBusy++;
    int386(0x66, r, r);
    soundBusy--;
}

void setDpmiMode(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x6a0;
    r.x.edx = 1;
    callDigpak(&r);
}

void digPlay(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x688;
    r.x.esi = n;
    callDigpak(&r);
}

int postAudioPending(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x695;
    r.x.esi = n;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

int soundBufferHalf;
short *digpakSemaphore;
DOSBLOCK soundBufferMemory;
int soundCard;

int audioCapabilities(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68c;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

int massageAudio(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68a;
    r.x.esi = n;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

int reportDmac(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x69d;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

int pendingAddress(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x699;
    callDigpak(&r);
    return (r.x.eax & 0xffff) + ((r.x.edx & 0xffff) << 4);
}

int semaphoreAddress(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x699;
    callDigpak(&r);
    return (r.x.ebx & 0xffff) + ((r.x.edx & 0xffff) << 4);
}

int setBackFillMode(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x69c;
    r.x.edx = n;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

void stopDigpak(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68f;
    callDigpak(&r);
}

int audioPendingStatus(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x696;
    callDigpak(&r);
    return r.x.eax & 0xffff;
}

void setPlayMode(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x698;
    r.x.edx = n;
    callDigpak(&r);
}

int pendingAt;
struct { short at, segment, size, pending, pendingSegment, speed; } *digpakSound;
DOSBLOCK digpakDosMemory;
int mixPosition;
char *mixBuffer;

void loadSoundDriver(void)
{
    char s[80];
    int i, found = 9;
    FILE *f = fopen("soundrv.com", "rb");

    fseek(f, 12, 0);
    fread(s, 1, 79, f);
    fclose(f);
    for (i = 0; 10 > i; i++)
        if (strcmp(s, soundCardNames[i]) == 0) {
            found = i;
            break;
        }
    printf("DIGPAK : %s\n", s);
    printf("TVOS has determined card to be : %s\n", soundCardNames[found]);
    if (found == 2) {
        soundFlag = 0;
        musicFlag = 0;
    }
    maxStereoSpeed = stereoSpeeds[found];
    soundCard = found;
    maxMonoSpeed = monoSpeeds[found];
}

/* Starts the sound */
void initSound(void)
{
    int *vector, n;

    vector = (int *)0x198;
    if (!*vector || *vector == -1)
        fatalError("Sound driver not loaded!");
    setDpmiMode();
    loadSoundDriver();
    if (soundCard == 1)
        windowsFlag = 1;
    digpakDosMemory = allocDosMemory(12);
    digpakSound = (void *)(digpakDosMemory.segment << 4);
    soundBufferMemory = allocDosMemory(0x20000);
    soundBufferMemory.segment = (soundBufferMemory.segment + 0x1000) & 0xf000;
    soundBuffer = (char *)(soundBufferMemory.segment << 4);
    mixBufferMemory = allocDosMemory(44100);
    mixBuffer = (char *)(mixBufferMemory.segment << 4);
    if (!mixBuffer) {
        mixBuffer = malloc(44100);
        if (!mixBuffer)
            fatalError("Out of mixBuffer memory!");
    }
    digpakSound->speed = mixSpeed;
    *(int *)&digpakSound->pending = 0;
    digpakSound->segment = soundBufferMemory.segment;
    soundPhase = 0;
    digpakSound->at = 0;
    pendingAt = pendingAddress();
    digpakSemaphore = (short *)semaphoreAddress();
    soundBufferHalf = mixSpeed / 8;
    n = audioCapabilities();
    switch ((unsigned)stereoFlag) {
    case 0:
        printf("Setting mono playback mode!\n");
        break;
    case 1:
        printf("Setting <<< STEREO >>> playback mode!\n");
        break;
    case 2:
        printf("Setting <<< Surround >>> playback mode\n");
        break;
    }
    restartSound();
    if (n & 0x200) {
        if (setBackFillMode(1) != 1) {
            printf("Unable to set backfill mode!\n");
            printf("Using polled audio mode!\n");
            backfillMode = 0;
        }
    } else {
        printf("Using polled audio mode!\n");
        backfillMode = 0;
    }
}

void freeSoundDriver(void)
{
}

/* Fills a buffer with the music, row after row */
void fillMixBuffer(char *to)
{
    int n, room, done = 0;

    do {
        if (mixPosition >= mixBufferFilled) {
            playModRow();
            mixPosition = 0;
            mixBufferFilled = mixSound(mixBuffer);
        }
        room = soundBufferHalf - done;
        n = mixBufferFilled - mixPosition;
        if (room < n)
            n = room;
        memcpy(to + done, mixBuffer + mixPosition, n);
        done += n;
        mixPosition += n;
    } while (done < soundBufferHalf);
}

/* Keeps the sound card's buffer filled, half after half */
void feedBackfill(void)
{
    switch ((unsigned)soundPhase) {
    case 0:
        playModRow();
        mixBufferFilled = 0;
        mixPosition = 0;
        fillMixBuffer(soundBuffer);
        fillMixBuffer(soundBuffer + soundBufferHalf);
        digpakSound->at = 0;
        digpakSound->size = soundBufferHalf * 2;
        soundPhase = 1;
        setBackFillMode(1);
        massageAudio((int)digpakSound);
        digPlay((int)digpakSound);
        break;
    case 1:
        if (reportDmac() < soundBufferHalf) {
            fillMixBuffer(soundBuffer);
            digpakSound->at = 0;
            massageAudio((int)digpakSound);
            postAudioPending((int)digpakSound);
            soundPhase = 2;
        }
        break;
    case 2:
        if (reportDmac() > soundBufferHalf) {
            fillMixBuffer(soundBuffer + soundBufferHalf);
            digpakSound->at = soundBufferHalf;
            massageAudio((int)digpakSound);
            postAudioPending((int)digpakSound);
            soundPhase = 1;
        }
        break;
    }
}

/* The same for a card without a buffer that goes round */
void feedPolled(void)
{
    switch ((unsigned)soundPhase) {
    case 0:
        playModRow();
        mixBufferFilled = 0;
        mixPosition = 0;
        fillMixBuffer(soundBuffer);
        digpakSound->at = 0;
        digpakSound->size = soundBufferHalf;
        soundPhase = 2;
        massageAudio((int)digpakSound);
        postAudioPending((int)digpakSound);
        break;
    case 1:
        if (audioPendingStatus() != 2) {
            fillMixBuffer(soundBuffer);
            digpakSound->at = 0;
            massageAudio((int)digpakSound);
            postAudioPending((int)digpakSound);
            soundPhase = 2;
        }
        break;
    case 2:
        if (audioPendingStatus() != 2) {
            fillMixBuffer(soundBuffer + soundBufferHalf);
            digpakSound->at = soundBufferHalf;
            massageAudio((int)digpakSound);
            postAudioPending((int)digpakSound);
            soundPhase = 1;
        }
        break;
    }
}

void feedSound(void)
{
    if (backfillMode)
        feedBackfill();
    else
        feedPolled();
}

void stopMusic(void)
{
    soundBusy++;
    stopVoices();
    soundPhase = 0;
    stopDigpak();
    songRow = 0;
    songAt = 0;
    musicStarted = 0;
    soundBusy--;
}

void setMixSpeed(int speed)
{
    mixSpeed = speed;
    soundBufferHalf = speed / 8;
    digpakSound->speed = mixSpeed;
    if (stereoFlag)
        soundBufferHalf *= 2;
    if (soundCard == 1)
        soundBufferHalf = 320;
}

/* Sets the speed of the sound again */
void restartSound(void)
{
    if (!(audioCapabilities() & 0x80))
        stereoFlag = 0;
    stopMusic();
    if (stereoFlag)
        setPlayMode(1);
    else
        setPlayMode(0);
    setMixSpeed(mixSpeed);
}

/* Plays the songs one after another, and + and - go through them */
void songMenu(void)
{
    musicFlag = 1;
    showModFlag = 1;
    startMusic();
    do {
        clearKeyBuffer();
        if (keys[13]) {
            songAt++;
            songRow = 0;
            keys[13] = 0;
        }
        if (keys[12]) {
            songAt--;
            songRow = 0;
            if (songAt < 0)
                songAt = 0;
            keys[12] = 0;
        }
    } while (!keys[1]);
    keys[1] = 0;
    showModFlag = 0;
    stopMusic();
    fflush(stdout);
    endOfSongMenu();
}

void endOfSongMenu(void)
{
}

/* Called by the timer: goes on with the sound if the driver is free. The game calls stopDigpak here, where the compiler
   would copy it in place; what kept it from that is not known, so it is called through its address */
void soundTick(void)
{
    if (musicStarted && !*digpakSemaphore) {
        soundBusy++;
        if (soundBusy == 1) {
            if (musicFlag || soundFlag) {
                if (backfillMode)
                    feedBackfill();
                else
                    feedPolled();
            } else
                (*stopDigpak)();
        }
        soundBusy--;
    }
}

void endOfStartMusic(void)
{
}
