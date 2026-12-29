#include <windows.h>
#include <mmsystem.h>
#include "game.h"
#undef isalnum
#undef isspace
#define BLOCKS 8

extern HWND window;
int isalnum(int), isspace(int);

HGLOBAL waveHeaderHandles[BLOCKS], waveBufferHandles[BLOCKS];
WAVEHDR *waveHeaders[BLOCKS];
PCMWAVEFORMAT waveFormat;
char soundBoardName[256], mixBuffer[44100];
int preferredSoundDevice = 0, soundBoardCount = 0;
int soundBufferSize = 1024, monoBufferSize = 1024, stereoBufferSize = 3072, waveBlocks = 3, noSoundBoard = 0;
char *soundInf = ".\\system\\hellbend.inf", *waveBlocksKey = "WaveBlocks", *waveBlockLenKey = "WaveBlockLen",
     *userSection = "User Section";
int waveOutOpened = 0, soundHeld = 0, soundMissed = 0;
char soundBoardNames[8][256];
char *waveBuffers[BLOCKS];
WAVEOUTCAPS waveCaps;
HWAVEOUT waveOut;
int mixPosition, mixBufferFilled, stereoBoard, soundPhase;

unsigned char *soundBuffer;

void openSoundBuffers(void)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        waveBufferHandles[i] = GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE, 0x4000);
        if (!waveBufferHandles[i])
            error("GlobalAlloc1 fail!");
        waveBuffers[i] = GlobalLock(waveBufferHandles[i]);
        if (!waveBuffers[i])
            error("sndBuffer allocation failed!");
        waveHeaderHandles[i] = GlobalAlloc(GMEM_MOVEABLE | GMEM_SHARE, sizeof(WAVEHDR));
        if (!waveHeaderHandles[i])
            error("GlobalAlloc2 fail!");
        waveHeaders[i] = GlobalLock(waveHeaderHandles[i]);
        if (!waveHeaders)
            error("pwaveHeader allocation failed!");
    }
}

void closeSoundBuffers(void)
{
    int i;

    for (i = 0; i < BLOCKS; i++) {
        if (GlobalFree(waveBufferHandles[i]))
            MessageBox(window, "Free fail 1", programName, MB_OK);
        if (GlobalFree(waveHeaderHandles[i]))
            MessageBox(window, "Free fail 2", programName, MB_OK);
    }
}

/* Cuts a device's name at the first sign that is no letter, digit or space. Returns what is left of its length */
int cleanDeviceName(char *name)
{
    char *letter = name;

    if (!name || !*name)
        return 0;
    while (*letter && (isalnum(*letter) || isspace(*letter)))
        letter++;
    *letter-- = 0;
    while (letter >= name && isspace(*letter))
        *letter-- = 0;
    return lstrlen(name);
}

void showSoundMessage(char *text)
{
    soundFlag = musicFlag = 0;
    MessageBox(window, text, programName, MB_ICONEXCLAMATION);
}

/* The size and number of the blocks for this sound board, the player's own if there are any */
void readSoundSettings(int defaults)
{
    char section[256];
    int length, blocks;

    switch (windowsVersion) {
    case 0x350:
        sprintf(section, "WinNT:Default");
        break;
    case 0x400:
        sprintf(section, "Win95:Default");
        break;
    default:
        sprintf(section, "Win32s:Default");
    }
    stereoBufferSize = GetPrivateProfileInt(soundBoardName, waveBlockLenKey, -1, soundInf);
    if (stereoBufferSize == -1)
        stereoBufferSize = GetPrivateProfileInt(section, waveBlockLenKey, 3072, soundInf);
    waveBlocks = GetPrivateProfileInt(soundBoardName, waveBlocksKey, -1, soundInf);
    if (waveBlocks == -1)
        waveBlocks = GetPrivateProfileInt(section, waveBlocksKey, 3, soundInf);
    if (!defaults) {
        length = GetPrivateProfileInt(userSection, waveBlockLenKey, -1, soundInf);
        blocks = GetPrivateProfileInt(userSection, waveBlocksKey, -1, soundInf);
        if (length != -1)
            stereoBufferSize = length;
        if (blocks != -1)
            waveBlocks = blocks;
    }
    monoBufferSize = stereoBufferSize / 2;
    if (stereoFlag)
        soundBufferSize = stereoBufferSize;
    else
        soundBufferSize = monoBufferSize;
}

void writeSoundSettings(int defaults)
{
    char s[80];
    int written;

    sprintf(s, "%d", monoBufferSize);
    sprintf(s, "%d", stereoBufferSize);
    if (!defaults)
        written = WritePrivateProfileString(userSection, waveBlockLenKey, s, soundInf);
    else
        written = WritePrivateProfileString(soundBoardName, waveBlockLenKey, s, soundInf);
    if (written != TRUE)
        showSoundMessage("Unable to write .INF");
    sprintf(s, "%d", waveBlocks);
    if (!defaults)
        written = WritePrivateProfileString(userSection, waveBlocksKey, s, soundInf);
    else
        written = WritePrivateProfileString(soundBoardName, waveBlocksKey, s, soundInf);
    if (written != TRUE)
        showSoundMessage("Unable to write .INF");
}

void getSoundDeviceInfo(void)
{
    char name[256];
    int length;

    length = strlen(waveCaps.szPname);
    if (!length) {
        sprintf(soundBoardName, "Unknown Sound Board");
        return;
    }
    strcpy(name, waveCaps.szPname);
    if (windowsVersion >= 0x400)
        length = cleanDeviceName(name);
    if (!length) {
        sprintf(soundBoardName, "Unknown Sound Board");
        return;
    }
    switch (windowsVersion) {
    case 0x350:
        sprintf(soundBoardName, "WinNT:%s", name);
        break;
    case 0x400:
        sprintf(soundBoardName, "Win95:%s", name);
        break;
    default:
        sprintf(soundBoardName, "Win32s:%s", name);
    }
    if (!strlen(soundBoardName))
        sprintf(soundBoardName, "InvalidDeviceName");
}

void openSoundDevice(void)
{
    char s[256];
    int i, error;

    if (waveOutOpened)
        return;
    if (noSoundBoard) {
        musicFlag = soundFlag = 0;
        return;
    }
    waveFormat.wBitsPerSample = 8;
    waveFormat.wf.wFormatTag = WAVE_FORMAT_PCM;
    if (!stereoFlag) {
        waveFormat.wf.nChannels = 1;
        waveFormat.wf.nBlockAlign = 1;
    } else {
        waveFormat.wf.nChannels = 2;
        waveFormat.wf.nBlockAlign = 2;
    }
    waveFormat.wf.nSamplesPerSec = mixSpeed;
    waveFormat.wf.nAvgBytesPerSec = waveFormat.wf.nChannels * mixSpeed;
    if (waveOutOpen(&waveOut, preferredSoundDevice, (LPWAVEFORMAT)&waveFormat, (DWORD)window, 0, CALLBACK_WINDOW)) {
        waveOutOpened = 0;
        return;
    }
    for (i = 0; i < BLOCKS; i++) {
        if (!waveHeaders[i])
            continue;
        memset(waveHeaders[i], 0, sizeof(WAVEHDR));
        waveHeaders[i]->lpData = waveBuffers[i];
        waveHeaders[i]->dwUser = i;
        waveHeaders[i]->dwBufferLength = soundBufferSize;
        error = waveOutPrepareHeader(waveOut, waveHeaders[i], sizeof(WAVEHDR));
        if (error) {
            sprintf(s, "waveOutPrepareHeader failure.  rc: %d, i: %d,sndBuffer[i]: %x, bufferSize: %d, hwavDevice: %x, pwavHeader[i]: %x",
                    error, i, waveBuffers[i], soundBufferSize, waveOut, waveHeaders[i]);
            MessageBox(window, s, programName, MB_OK);
            waveOutOpened = 0;
            closeSoundDevice();
            return;
        }
    }
    waveOutOpened = 1;
}

void closeSoundDevice(void)
{
    if (waveOutOpened) {
        waveOutOpened = 0;
        if (noSoundBoard) {
            soundFlag = 0;
            musicFlag = 0;
        } else {
            stopMusic();
            waveOutClose(waveOut);
        }
    }
}

void initSound(void)
{
    int failed;
    int i;

    soundBoardCount = waveOutGetNumDevs();
    if (soundBoardCount > 8)
        soundBoardCount = 8;
    if (soundBoardCount <= preferredSoundDevice)
        preferredSoundDevice = 0;
    if (soundBoardCount <= 0) {
        noSoundBoard = 1;
        musicFlag = soundFlag = 0;
        return;
    }
    setMixSpeed(11025);
    for (i = 0; i < soundBoardCount; i++) {
        if (waveOutGetDevCaps(preferredSoundDevice, &waveCaps, sizeof waveCaps)) {
            showSoundMessage("Unable to read device caps");
            return;
        }
        getSoundDeviceInfo();
        strcpy(soundBoardNames[i], soundBoardName);
    }
    failed = waveOutGetDevCaps(preferredSoundDevice, &waveCaps, sizeof waveCaps);
    if (failed) {
        showSoundMessage("Unable to read device caps");
        return;
    }
    getSoundDeviceInfo();
    if (waveCaps.dwFormats & WAVE_FORMAT_1M08)
        stereoBoard = 0;
    if (waveCaps.dwFormats & WAVE_FORMAT_1S08)
        stereoBoard = 1;
    else
        stereoFlag = 0;
    readSoundSettings(0);
    openSoundBuffers();
    openSoundDevice();
}

void endOfInitSound(void)
{
}

void freeSoundDriver(void)
{
    closeSoundDevice();
    closeSoundBuffers();
    writeSoundSettings(0);
}

void fillBuffer(char *to)
{
    int done = 0, n, left;

    do {
        if (mixPosition >= mixBufferFilled) {
            if (musicFlag)
                playModRow();
            mixPosition = 0;
            mixBufferFilled = mixSound(mixBuffer);
        }
        n = soundBufferSize - done;
        left = mixBufferFilled - mixPosition;
        if (left <= n)
            n = left;
        memcpy(to + done, mixBuffer + mixPosition, n);
        done += n;
        mixPosition += n;
    } while (soundBufferSize > done);
}

void startWaveOut(void)
{
    int i;

    if (!soundFlag && !musicFlag)
        return;
    if (!waveOutOpened || soundPhase)
        return;
    mixBufferFilled = 0;
    mixPosition = 0;
    for (i = 0; waveBlocks > i; i++) {
        fillBuffer(waveBuffers[i]);
        soundBuffer = waveBuffers[i];
        waveHeaders[i]->dwBufferLength = soundBufferSize;
        waveOutPrepareHeader(waveOut, waveHeaders[i], sizeof(WAVEHDR));
        waveOutWrite(waveOut, waveHeaders[i], sizeof(WAVEHDR));
    }
    soundPhase = 2;
}

/* While the voices are changed no sound may be mixed */
void holdSound(void)
{
    soundHeld++;
}

/* Fills the blocks that have been played */
void releaseSound(void)
{
    int i;
    WAVEHDR *header;

    soundHeld--;
    if (!soundMissed)
        return;
    soundMissed = 0;
    if (soundHeld > 0) {
        soundMissed = 1;
        return;
    }
    if (!soundPhase)
        return;
    for (i = 0; waveBlocks > i; i++) {
        header = waveHeaders[i];
        if (header->dwFlags & WHDR_DONE) {
            waveOutUnprepareHeader(waveOut, header, sizeof(WAVEHDR));
            fillBuffer(waveBuffers[i]);
            soundBuffer = waveBuffers[i];
            waveHeaders[i]->dwBufferLength = soundBufferSize;
            waveOutPrepareHeader(waveOut, waveHeaders[i], sizeof(WAVEHDR));
            waveOutWrite(waveOut, waveHeaders[i], sizeof(WAVEHDR));
        }
    }
}

/* Fills the blocks that have been played */
void feedWaveOut(void)
{
    int i;
    WAVEHDR *header;

    if (soundHeld > 0) {
        soundMissed = 1;
        return;
    }
    if (!soundPhase)
        return;
    for (i = 0; waveBlocks > i; i++) {
        header = waveHeaders[i];
        if (header->dwFlags & WHDR_DONE) {
            waveOutUnprepareHeader(waveOut, header, sizeof(WAVEHDR));
            fillBuffer(waveBuffers[i]);
            soundBuffer = waveBuffers[i];
            waveHeaders[i]->dwBufferLength = soundBufferSize;
            waveOutPrepareHeader(waveOut, waveHeaders[i], sizeof(WAVEHDR));
            waveOutWrite(waveOut, waveHeaders[i], sizeof(WAVEHDR));
        }
    }
}

void setMixSpeed(int speed)
{
    mixSpeed = speed;
    if (stereoFlag)
        soundBufferSize = stereoBufferSize;
    else
        soundBufferSize = monoBufferSize;
}

void stopMusic(void)
{
    char s[80];
    int i, error;

    if (noSoundBoard)
        return;
    stopVoices();
    soundPhase = 0;
    if (!waveOutOpened)
        return;
    error = waveOutReset(waveOut);
    if (error) {
        sprintf(s, "Wave out reset fail : %d", error);
        MessageBox(window, s, programName, MB_OK);
    }
    for (i = 0; i < BLOCKS; i++)
        while (waveOutUnprepareHeader(waveOut, waveHeaders[i], sizeof(WAVEHDR)) == WAVERR_STILLPLAYING)
            ;
}

void restartSound(void)
{
    stopMusic();
    if (!stereoBoard)
        stereoFlag = 0;
    closeSoundDevice();
    if (stereoFlag)
        soundBufferSize = stereoBufferSize;
    else
        soundBufferSize = monoBufferSize;
    openSoundDevice();
}

void songMenu(char *name, int x, int y)
{
}

void endOfSongMenu(char *name)
{
}

void soundTick(void)
{
}

void endOfStartMusic(void)
{
    startWaveOut();
}

void setSoundBuffers(int mono, int stereo, int blocks)
{
    monoBufferSize = mono;
    stereoBufferSize = stereo;
    stopMusic();
    if (stereoFlag)
        soundBufferSize = stereoBufferSize;
    else
        soundBufferSize = monoBufferSize;
    waveBlocks = blocks;
    startMusic();
}
