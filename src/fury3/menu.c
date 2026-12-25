#include <windows.h>
#include <windowsx.h>
#include "game.h"

/* The commands of the menu */
enum { MENU_HELP = 32775, MENU_USE_HELP, MENU_QUICK_HELP, MENU_STRATEGY = 32779, MENU_CHASE, MENU_OUTSIDE, MENU_FULL_COCKPIT, MENU_MUTE,
    MENU_NEW, MENU_RESUME, MENU_SAVE, MENU_SAVE_AS, MENU_HIGH_SCORE, MENU_COCKPIT = 32790, MENU_END = 32792,
    MENU_FULL_SCREEN = 40005, MENU_MAP, MENU_NO_INSTRUMENTS = 40008, MENU_HEAD_UP, MENU_GAME_OPTIONS = 40013, MENU_SOUND_OPTIONS,
    MENU_GRAPHICS_OPTIONS, MENU_CONTROL_OPTIONS, MENU_PAUSE = 40018, MENU_ABOUT = 57664, MENU_EXIT };

enum { ABOUT_DIALOG = 100, SOUND_DIALOG, GAME_DIALOG, GRAPHICS_DIALOG, CONTROL_DIALOG, QUICK_HELP_DIALOG = 139, PILOT_DIALOG = 141,
    END_DIALOG = 143, WORDS_DIALOG, MISSION_DIALOG, RETRY_DIALOG, SCORES_DIALOG = 151, PAUSE_DIALOG, COLORS_DIALOG = 154 };
enum { HELP_BUTTON = 1007, MISSION_COMBO = 1017, DIFFICULTY_COMBO = 1017, WORDS_EDIT = 1022, CALL_SIGN_EDIT };

/* The page of the help file on the registration, and on the strategy */
#define HELP_REGISTRATION 900
#define HELP_STRATEGY 16000

/* What the title screen is asked to do */
enum { ENDING = -1, NOTHING, NEW_GAME, RESUME_GAME };

/* declared by address */
extern HINSTANCE instance;
extern HWND window;
extern HMENU menu;
extern int fullScreen, windowsVersion, showQuickHelpFlag, showColorWarningFlag, levelRunning, movieOpen, splashClosed, noSoundBoard,
    longRangeRadar, chaseView, cockpitMode, attractMode, inTunnel, manyColors, quitFlag, windowChanged, demoPlaying, demoRecording,
    totalAir, totalGround, totalGreen, answer;
extern char helpFile[], openFileName[], saveFileName[], wordsOfWisdom[30], pilotName[], callSign[], commandFile[], demoLevel[];
extern unsigned char keys[128], *frameBuffer;
void toggleFullScreen();
void leaveFullScreen();
void clearControlKeys();
void centerDialog();
void fillCombo();
int getComboItem();
void startMusic();
void stopMusic();
void setPressedKey();
void askOpenLevel();
int askSaveFile();
int saveGameAs();
void showHighScores();
void saveScores();
void waitNoKey();
void clearFrame();
void flipFrame();
void drawText();
void showPicture();
void loadPalette();
void setPalette();
void loadMod();
void endBusy();
void loadDemo();
void playLevel();
int readTimer();
void waitIdle();
void benchmark();
void filmMenu();
int keyWaiting();
void newGame();
void playSavedGame();

BOOL CALLBACK quickHelpDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK warningDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK aboutDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK soundOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK gameOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK graphicsOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK controlOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK highScoresDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

int menuChoice = ENDING, idleLimit = 30 * 65536, idleTime = 0;
char *difficulties[4] = { "Easy", "Normal", "Hard", "Furious" };
unsigned char *titlePicture = 0;
char **choiceList;
int choiceCount, chosenMission, demoNumber;

void updateMenu(void)
{
    if (!movieOpen && splashClosed)
        EnableMenuItem(menu, MENU_FULL_SCREEN, MF_ENABLED);
    else
        EnableMenuItem(menu, MENU_FULL_SCREEN, MF_GRAYED);
    if (!noSoundBoard && !movieOpen) {
        EnableMenuItem(menu, MENU_MUTE, MF_ENABLED);
        EnableMenuItem(menu, MENU_SOUND_OPTIONS, MF_ENABLED);
    } else {
        EnableMenuItem(menu, MENU_MUTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_SOUND_OPTIONS, MF_GRAYED);
    }
    if (fullScreen)
        CheckMenuItem(menu, MENU_FULL_SCREEN, MF_CHECKED);
    else
        CheckMenuItem(menu, MENU_FULL_SCREEN, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_COCKPIT, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_CHASE, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_OUTSIDE, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_FULL_COCKPIT, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_HEAD_UP, MF_UNCHECKED);
    CheckMenuItem(menu, MENU_NO_INSTRUMENTS, MF_UNCHECKED);
    if (longRangeRadar)
        CheckMenuItem(menu, MENU_MAP, MF_CHECKED);
    else
        CheckMenuItem(menu, MENU_MAP, MF_UNCHECKED);
    if (!soundFlag && !musicFlag)
        CheckMenuItem(menu, MENU_MUTE, MF_CHECKED);
    else
        CheckMenuItem(menu, MENU_MUTE, MF_UNCHECKED);
    if (levelRunning != 1) {
        EnableMenuItem(menu, MENU_PAUSE, MF_GRAYED);
        CheckMenuItem(menu, MENU_PAUSE, MF_UNCHECKED);
    } else {
        EnableMenuItem(menu, MENU_PAUSE, MF_ENABLED);
        if (frameTime)
            CheckMenuItem(menu, MENU_PAUSE, MF_UNCHECKED);
        else
            CheckMenuItem(menu, MENU_PAUSE, MF_CHECKED);
    }
    if (levelRunning == 1) {
        EnableMenuItem(menu, MENU_COCKPIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_CHASE, MF_ENABLED);
        EnableMenuItem(menu, MENU_OUTSIDE, MF_ENABLED);
        EnableMenuItem(menu, MENU_FULL_COCKPIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_HEAD_UP, MF_ENABLED);
        EnableMenuItem(menu, MENU_NO_INSTRUMENTS, MF_ENABLED);
        EnableMenuItem(menu, MENU_MAP, MF_ENABLED);
        switch (chaseView) {
        case 0:
            CheckMenuItem(menu, MENU_COCKPIT, MF_CHECKED);
            switch (cockpitMode) {
            case 0:
                CheckMenuItem(menu, MENU_HEAD_UP, MF_CHECKED);
                break;
            case 1:
                CheckMenuItem(menu, MENU_FULL_COCKPIT, MF_CHECKED);
                break;
            case 2:
                CheckMenuItem(menu, MENU_NO_INSTRUMENTS, MF_CHECKED);
                break;
            }
            break;
        case 1:
            CheckMenuItem(menu, MENU_CHASE, MF_CHECKED);
            if (cockpitMode != 2)
                CheckMenuItem(menu, MENU_HEAD_UP, MF_CHECKED);
            else
                CheckMenuItem(menu, MENU_NO_INSTRUMENTS, MF_CHECKED);
            break;
        case 2:
            CheckMenuItem(menu, MENU_OUTSIDE, MF_CHECKED);
            if (cockpitMode != 2)
                CheckMenuItem(menu, MENU_HEAD_UP, MF_CHECKED);
            else
                CheckMenuItem(menu, MENU_NO_INSTRUMENTS, MF_CHECKED);
            break;
        }
    } else {
        EnableMenuItem(menu, MENU_COCKPIT, MF_GRAYED);
        EnableMenuItem(menu, MENU_CHASE, MF_GRAYED);
        EnableMenuItem(menu, MENU_OUTSIDE, MF_GRAYED);
        EnableMenuItem(menu, MENU_FULL_COCKPIT, MF_GRAYED);
        EnableMenuItem(menu, MENU_HEAD_UP, MF_GRAYED);
        EnableMenuItem(menu, MENU_NO_INSTRUMENTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_MAP, MF_GRAYED);
    }
    switch (menuChoice) {
    default:
        EnableMenuItem(menu, MENU_NEW, MF_GRAYED);
        EnableMenuItem(menu, MENU_CONTROL_OPTIONS, MF_ENABLED);
        EnableMenuItem(menu, MENU_HIGH_SCORE, MF_ENABLED);
        if (levelRunning != 1) {
            EnableMenuItem(menu, MENU_RESUME, MF_GRAYED);
            EnableMenuItem(menu, MENU_SAVE, MF_GRAYED);
            EnableMenuItem(menu, MENU_SAVE_AS, MF_GRAYED);
            EnableMenuItem(menu, MENU_END, MF_GRAYED);
        } else {
            EnableMenuItem(menu, MENU_RESUME, MF_ENABLED);
            EnableMenuItem(menu, MENU_SAVE, MF_ENABLED);
            EnableMenuItem(menu, MENU_SAVE_AS, MF_ENABLED);
            EnableMenuItem(menu, MENU_END, MF_ENABLED);
        }
        break;
    case ENDING:
        EnableMenuItem(menu, MENU_NEW, MF_GRAYED);
        EnableMenuItem(menu, MENU_END, MF_GRAYED);
        EnableMenuItem(menu, MENU_RESUME, MF_GRAYED);
        EnableMenuItem(menu, MENU_SAVE, MF_GRAYED);
        EnableMenuItem(menu, MENU_SAVE_AS, MF_GRAYED);
        EnableMenuItem(menu, MENU_CONTROL_OPTIONS, MF_GRAYED);
        EnableMenuItem(menu, MENU_HIGH_SCORE, MF_GRAYED);
        break;
    case NOTHING:
        EnableMenuItem(menu, MENU_NEW, MF_ENABLED);
        EnableMenuItem(menu, MENU_END, MF_GRAYED);
        EnableMenuItem(menu, MENU_RESUME, MF_ENABLED);
        EnableMenuItem(menu, MENU_SAVE, MF_GRAYED);
        EnableMenuItem(menu, MENU_SAVE_AS, MF_GRAYED);
        EnableMenuItem(menu, MENU_CONTROL_OPTIONS, MF_ENABLED);
        EnableMenuItem(menu, MENU_HIGH_SCORE, MF_ENABLED);
        break;
    }
    if (attractMode) {
        EnableMenuItem(menu, MENU_MAP, MF_GRAYED);
        EnableMenuItem(menu, MENU_PAUSE, MF_GRAYED);
    }
}

void showQuickHelp(void)
{
    if (fullScreen)
        toggleFullScreen();
    DialogBox(instance, MAKEINTRESOURCE(QUICK_HELP_DIALOG), window, quickHelpDialog);
}

void showColorWarning(void)
{
    if (fullScreen)
        toggleFullScreen();
    DialogBox(instance, MAKEINTRESOURCE(COLORS_DIALOG), window, warningDialog);
}

/* Does what a line of the menu says */
long windowCommand(HWND owner, UINT message, WPARAM wParam, LPARAM lParam)
{
    int command, full;

    idleTime = 0;
    full = fullScreen;
    command = LOWORD(wParam);
    if (command != MENU_FULL_SCREEN && command != MENU_PAUSE && command != MENU_NEW && command != MENU_SAVE && command != MENU_MUTE)
        leaveFullScreen();
    switch (command) {
    case MENU_HELP:
        if (levelRunning && frameTime) {
            keys[25] = 1;
            frameTime = 0;
        }
        if (windowsVersion < 0x400)
            WinHelp(window, helpFile, HELP_CONTENTS, 0);
        else
            WinHelp(window, helpFile, HELP_FINDER, 0);
        break;
    case MENU_USE_HELP:
        if (levelRunning && frameTime) {
            keys[25] = 1;
            frameTime = 0;
        }
        WinHelp(window, helpFile, HELP_HELPONHELP, 0);
        break;
    case MENU_QUICK_HELP:
        showQuickHelp();
        break;
    case MENU_STRATEGY:
        WinHelp(window, helpFile, HELP_CONTEXT, HELP_STRATEGY);
        break;
    case MENU_CHASE:
        chaseView = 1;
        break;
    case MENU_OUTSIDE:
        chaseView = 2;
        break;
    case MENU_FULL_COCKPIT:
        cockpitMode = 1;
        chaseView = 0;
        break;
    case MENU_MUTE:
        if (!soundFlag && !musicFlag) {
            soundFlag = musicFlag = 1;
            if (!levelRunning || frameTime)
                startMusic();
        } else {
            stopMusic();
            soundFlag = musicFlag = 0;
        }
        break;
    case MENU_NEW:
        if (menuChoice == NOTHING) {
            menuChoice = NEW_GAME;
            if (attractMode) {
                keys[1] = 1;
                setPressedKey(' ');
            }
        }
        saveFileName[0] = 0;
        longRangeRadar = 0;
        break;
    case MENU_RESUME:
        if (longRangeRadar)
            longRangeRadar = 0;
        askOpenLevel();
        if (levelRunning && !attractMode)
            keys[61] = 1;
        else {
            menuChoice = RESUME_GAME;
            if (attractMode) {
                keys[1] = 1;
                keys[57] = 1;
                setPressedKey(57);
            }
        }
        if (full)
            toggleFullScreen();
        if (openFileName[0])
            strcpy(saveFileName, openFileName);
        break;
    case MENU_SAVE:
        if (longRangeRadar)
            longRangeRadar = 0;
        if (inTunnel == 1) {
            keys[60] = 1;
            break;
        }
        if (menuChoice) {
            if (saveGameAs())
                keys[60] = 1;
            if (saveFileName[0])
                strcpy(openFileName, saveFileName);
        }
        break;
    case MENU_SAVE_AS:
        if (longRangeRadar)
            longRangeRadar = 0;
        if (inTunnel == 1) {
            keys[60] = 1;
            break;
        }
        if (menuChoice) {
            if (askSaveFile())
                keys[60] = 1;
            if (saveFileName[0])
                strcpy(openFileName, saveFileName);
        }
        break;
    case MENU_HIGH_SCORE:
        showHighScores();
        break;
    case MENU_COCKPIT:
        chaseView = 0;
        break;
    case MENU_END:
        keys[1] = 1;
        break;
    case MENU_FULL_SCREEN:
        toggleFullScreen();
        break;
    case MENU_MAP:
        longRangeRadar = 1 - longRangeRadar;
        break;
    case MENU_NO_INSTRUMENTS:
        cockpitMode = 2;
        break;
    case MENU_HEAD_UP:
        cockpitMode = 0;
        break;
    case MENU_GAME_OPTIONS:
        DialogBox(instance, MAKEINTRESOURCE(GAME_DIALOG), owner, gameOptionsDialog);
        break;
    case MENU_SOUND_OPTIONS:
        DialogBox(instance, MAKEINTRESOURCE(SOUND_DIALOG), window, soundOptionsDialog);
        break;
    case MENU_GRAPHICS_OPTIONS:
        DialogBox(instance, MAKEINTRESOURCE(GRAPHICS_DIALOG), owner, graphicsOptionsDialog);
        break;
    case MENU_CONTROL_OPTIONS:
        DialogBox(instance, MAKEINTRESOURCE(CONTROL_DIALOG), owner, controlOptionsDialog);
        break;
    case MENU_PAUSE:
        if (levelRunning)
            keys[25] = 1;
        break;
    case MENU_ABOUT:
        DialogBox(instance, MAKEINTRESOURCE(ABOUT_DIALOG), owner, aboutDialog);
        break;
    case MENU_EXIT:
        PostMessage(owner, WM_CLOSE, 0, 0);
        break;
    }
    clearControlKeys();
    return 0;
}

BOOL CALLBACK selectMissionDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND combo;

    combo = GetDlgItem(dialog, MISSION_COMBO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        chosenMission = 0;
        fillCombo(combo, 0, choiceCount, choiceList, 100);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            chosenMission = getComboItem(combo);
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            chosenMission = -1;
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int askMission(int count, char *missions[])
{
    choiceCount = count;
    choiceList = missions;
    DialogBox(instance, MAKEINTRESOURCE(MISSION_DIALOG), window, selectMissionDialog);
    return chosenMission;
}

BOOL CALLBACK registrationDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND combo, edit;

    combo = GetDlgItem(dialog, DIFFICULTY_COMBO);
    edit = GetDlgItem(dialog, CALL_SIGN_EDIT);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        answer = 0;
        pilotName[0] = 0;
        callSign[0] = 0;
        difficulty = 1;
        fillCombo(combo, 1, 4, difficulties, 100);
        SetDlgItemText(dialog, CALL_SIGN_EDIT, "Councilor");
        SendMessage(edit, EM_LIMITTEXT, 9, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            answer = 1;
            sprintf(pilotName, "Councilor");
            GetDlgItemText(dialog, CALL_SIGN_EDIT, callSign, 19);
            difficulty = getComboItem(combo);
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            answer = 0;
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_REGISTRATION);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int askPilot(void)
{
    int full;

    full = fullScreen;
    if (full)
        toggleFullScreen();
    DialogBox(instance, MAKEINTRESOURCE(PILOT_DIALOG), window, registrationDialog);
    if (!strlen(pilotName))
        strcpy(pilotName, "");
    if (!strlen(callSign))
        strcpy(callSign, "Councilor");
    if (full)
        toggleFullScreen();
    return answer;
}

BOOL CALLBACK endGameDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        answer = 0;
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            answer = 1;
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            answer = 0;
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int askEndGame(void)
{
    DialogBox(instance, MAKEINTRESOURCE(END_DIALOG), window, endGameDialog);
    return answer;
}

BOOL CALLBACK highScoreDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND edit;

    edit = GetDlgItem(dialog, WORDS_EDIT);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        answer = 0;
        wordsOfWisdom[0] = 0;
        SetFocus(edit);
        SendMessage(edit, EM_LIMITTEXT, 28, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            answer = 1;
            GetDlgItemText(dialog, WORDS_EDIT, wordsOfWisdom, 29);
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            answer = 0;
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void askWordsOfWisdom(void)
{
    leaveFullScreen();
    DialogBox(instance, MAKEINTRESOURCE(WORDS_DIALOG), window, highScoreDialog);
    if (!strlen(wordsOfWisdom))
        strcpy(wordsOfWisdom, "Fury3 Rules!");
    saveScores();
}

BOOL CALLBACK retryDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        answer = 0;
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            answer = 1;
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            answer = 0;
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int askRetry(void)
{
    DialogBox(instance, MAKEINTRESOURCE(RETRY_DIALOG), window, retryDialog);
    if (answer) {
        totalAir = 0;
        totalGround = 0;
        totalGreen = 0;
    }
    return answer;
}

void showHighScores(void)
{
    leaveFullScreen();
    DialogBox(instance, MAKEINTRESOURCE(SCORES_DIALOG), window, highScoresDialog);
}

BOOL CALLBACK pauseDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void pauseGame(void)
{
    stopMusic();
    DialogBox(instance, MAKEINTRESOURCE(PAUSE_DIALOG), window, pauseDialog);
    waitNoKey();
    startMusic();
}

void checkColorWarning(void)
{
    if (!showColorWarningFlag && manyColors)
        showColorWarning();
    if (!manyColors)
        showColorWarningFlag = 0;
}

void drawTitle(void)
{
    if (!titlePicture) {
        titlePicture = malloc(64000);
        if (!titlePicture) {
            clearFrame();
            drawText("Low on memory...", 0, 0);
            flipFrame();
            return;
        }
    }
    showPicture("title.raw");
    loadPalette("vga.act");
    setPalette();
    memcpy(titlePicture, frameBuffer, 64000);
    flipFrame();
}

void freeTitle(void)
{
    if (titlePicture) {
        free(titlePicture);
        titlePicture = 0;
    }
}

void playMenuMusic(void)
{
    loadMod("sex.mod");
    startMusic();
    endBusy();
}

void playNextDemo(void)
{
    char name[40];

    demoNumber++;
    if (demoNumber > 3)
        demoNumber = 1;
    sprintf(name, "demo%d.dmo", demoNumber);
    loadDemo(name);
    attractMode = 1;
    demoPlaying = 1;
    demoRecording = 0;
    playLevel(demoLevel);
    waitNoKey();
    attractMode = 0;
}

/* The title screen, until the program ends */
void playMenu(void)
{
    int now, last;
    unsigned time;

    time = 0;
    menuChoice = NOTHING;
    drawTitle();
    playMenuMusic();
    if (!showQuickHelpFlag)
        showQuickHelp();
    last = readTimer();
    while (!quitFlag) {
        time += frameTime;
        if (time > 65536) {
            if (titlePicture)
                memcpy(frameBuffer, titlePicture, 64000);
            time = 0;
            flipFrame();
        }
        waitIdle();
        now = readTimer();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (keys[44]) {
            freeTitle();
            keys[44] = 0;
            benchmark();
            drawTitle();
        }
        if (keys[48]) {
            freeTitle();
            keys[48] = 0;
            filmMenu();
            drawTitle();
        }
        if (keyWaiting()) {
            idleTime = 0;
            waitNoKey();
        }
        if (commandFile[0]) {
            strcpy(openFileName, commandFile);
            menuChoice = RESUME_GAME;
            commandFile[0] = 0;
        }
        switch (menuChoice) {
        case NEW_GAME:
            waitNoKey();
            freeTitle();
            newGame();
            menuChoice = NOTHING;
            drawTitle();
            playMenuMusic();
            waitNoKey();
            idleTime = 0;
            break;
        case RESUME_GAME:
            waitNoKey();
            freeTitle();
            stopMusic();
            playSavedGame(openFileName);
            menuChoice = NOTHING;
            drawTitle();
            playMenuMusic();
            waitNoKey();
            idleTime = 0;
            break;
        }
        if (windowChanged) {
            windowChanged = 0;
            idleTime = 0;
            last = readTimer();
            frameTime = 0;
        }
        idleTime += frameTime;
        if (idleTime > idleLimit) {
            idleTime = 0;
            if (showDemoFlag) {
                freeTitle();
                stopMusic();
                playNextDemo();
                drawTitle();
                playMenuMusic();
                waitNoKey();
            }
        }
    }
}
