#include <windows.h>
#include <mmsystem.h>
#include "game.h"

/* The music on the CD, played by Windows' MCI */

int cdOpen = 0, cdPaused = 0;
int cdStarted = 0;
extern HWND mainWindow;

MCI_OPEN_PARMS cdParameters;            /* its wDeviceID is cdDevice */
int cdAudioPlaying = 0;

int openCdAudio(void)
{
    cdAudioPlaying = 0;
    cdPaused = 0;
    cdParameters.wDeviceID = 0;
    cdParameters.lpstrDeviceType = "cdaudio";
    cdOpen = !mciSendCommand(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_SHAREABLE | MCI_WAIT, (DWORD)&cdParameters);
    return cdOpen;
}

/* Has the track play from the next turn of the game on */
int playCdTrack(int track)
{
    if (cdOpen && redbookFlag) {
        if (isCdTrack(track)) {
            cdAudioPlaying = track;
            musicStarted = 0;
            return 1;
        }
        return 0;
    }
    return 0;
}

int countCdTracks(void)
{
    int n = 0;
    MCI_STATUS_PARMS status;

    if (!cdOpen)
        return 0;
    status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    if (!mciSendCommand(cdParameters.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status))
        n = status.dwReturn;
    return n;
}

/* Track 1 holds the game's data, so the music begins with 2 */
int isCdTrack(int track)
{
    int found = 0;
    MCI_STATUS_PARMS status;

    if (!cdOpen)
        return 0;
    status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
    if (!mciSendCommand(cdParameters.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status) && track > 1
        && track <= status.dwReturn)
        found = 1;
    return found;
}

int startCdTrack(int track)
{
    MCI_SET_PARMS set;
    MCI_PLAY_PARMS play;
    DWORD error;

    cdStarted = 0;
    if (!cdOpen) {
        cdAudioPlaying = 0;
        return 0;
    }
    if (musicFlag && isCdTrack(track)) {
        set.dwTimeFormat = MCI_FORMAT_TMSF;
        if (mciSendCommand(cdParameters.wDeviceID, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&set)) {
            cdAudioPlaying = 0;
            return 0;
        }
        play.dwFrom = MCI_MAKE_TMSF(track, 0, 0, 0);
        play.dwTo = MCI_MAKE_TMSF(track + 1, 0, 0, 0);
        play.dwCallback = MAKELONG(mainWindow, 0);
        error = mciSendCommand(cdParameters.wDeviceID, MCI_PLAY, MCI_NOTIFY | MCI_FROM | MCI_TO, (DWORD)&play);
        if (error)                      /* the last track has none after it */
            error = mciSendCommand(cdParameters.wDeviceID, MCI_PLAY, MCI_NOTIFY | MCI_FROM, (DWORD)&play);
        if (error) {
            mciSendCommand(cdParameters.wDeviceID, MCI_CLOSE, 0, 0);
            cdOpen = 0;
            cdAudioPlaying = 0;
            cdStarted = 0;
            return 0;
        }
        cdAudioPlaying = track;
        cdStarted = 1;
        return 1;
    }
    cdAudioPlaying = 0;
    return 0;
}

void stopCd(void)
{
    if (cdOpen && cdStarted) {
        mciSendCommand(cdParameters.wDeviceID, MCI_STOP, MCI_WAIT, 0);
        cdStarted = 0;
    }
}

void pauseCd(void)
{
    if (cdOpen && !cdPaused) {
        mciSendCommand(cdParameters.wDeviceID, MCI_PAUSE, MCI_WAIT, 0);
        cdPaused = 1;
    }
}

void resumeCd(void)
{
    if (cdOpen && cdPaused) {
        if (mciSendCommand(cdParameters.wDeviceID, MCI_RESUME, MCI_WAIT, 0))
            startCdTrack(cdAudioPlaying);
        cdPaused = 0;
    }
}

int playNextCdTrack(void)
{
    int track, old, n, started = 0;

    if (cdOpen && cdAudioPlaying > 0) {
        old = cdAudioPlaying;
        track = old + 1;
        stopCd();
        n = countCdTracks();
        if (n < track)
            track = 2;
        started = startCdTrack(track);
        if (!started)
            started = startCdTrack(old);
    }
    return started;
}

int playPreviousCdTrack(void)
{
    int track, old, n, started = 0;

    if (cdOpen && cdAudioPlaying > 0) {
        old = cdAudioPlaying;
        track = old - 1;
        stopCd();
        n = countCdTracks();
        if (track < 2)
            track = n;
        started = startCdTrack(track);
        if (!started)
            started = startCdTrack(old);
    }
    return started;
}

void restartCdTrack(void)
{
    if (cdAudioPlaying)
        startCdTrack(cdAudioPlaying);
}
