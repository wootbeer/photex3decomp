/* Hellbender's own application: its menu, the start, demos and games with others */
#include "stdafx.h"
#include "netgame.h"
#include <shellapi.h>

extern "C" {
extern char helpFileName[256], webPageLocation[256], netAddress[256], netGameName[], startFilmName[];
extern int chaseView, cockpitMode, chosenCockpitMode, cockpitLabels, cinemaFlag, keyCockpitLabel, playerCount;
extern int fromTitle, saveAfterGame, lobbyKind, netGame, demoRecording;
extern NETPLAYER players[8];
/* By this DirectPlay knows the game */
GUID gameGuid = { 0x1c1310a0, 0x6869, 0x11cf, { 0xa2, 0x8b, 0x00, 0x80, 0x29, 0xe7, 0xbf, 0x7e } };
extern char netSessionName[], demoLevel[];
void newGame(void);
void playNetGame(void);
void playLevel(char *name);
void loadDemo(char *name);
void playLevelMovie(void);
void playStartScene(void);
void sendToAll(void *message);
int joinLobby(void);
}

CHellbenderApp theHellbender;

BEGIN_MESSAGE_MAP(CHellbenderApp, CTRIApp)
    ON_COMMAND(MENU_NEW_GAME, OnNewGame)
    ON_UPDATE_COMMAND_UI(MENU_NEW_GAME, OnUpdateNewGame)
    ON_COMMAND(ID_APP_ABOUT, OnAbout)
    ON_COMMAND(MENU_FULL_INSTRUMENTS, OnFullInstruments)
    ON_UPDATE_COMMAND_UI(MENU_FULL_INSTRUMENTS, OnUpdateFullInstruments)
    ON_COMMAND(MENU_HEADS_UP_DISPLAY, OnHeadsUpDisplay)
    ON_UPDATE_COMMAND_UI(MENU_HEADS_UP_DISPLAY, OnUpdateHeadsUpDisplay)
    ON_COMMAND(MENU_NO_INSTRUMENTS, OnNoInstruments)
    ON_UPDATE_COMMAND_UI(MENU_NO_INSTRUMENTS, OnUpdateNoInstruments)
    ON_COMMAND(MENU_CHASE_VIEW, OnChaseView)
    ON_UPDATE_COMMAND_UI(MENU_CHASE_VIEW, OnUpdateChaseView)
    ON_COMMAND(MENU_COCKPIT_VIEW, OnCockpitView)
    ON_UPDATE_COMMAND_UI(MENU_COCKPIT_VIEW, OnUpdateCockpitView)
    ON_COMMAND(MENU_OUTSIDE_VIEW, OnOutsideView)
    ON_UPDATE_COMMAND_UI(MENU_OUTSIDE_VIEW, OnUpdateOutsideView)
    ON_COMMAND(MENU_MULTIPLAYER_GAME, OnMultiplayerGame)
    ON_UPDATE_COMMAND_UI(MENU_MULTIPLAYER_GAME, OnUpdateMultiplayerGame)
    ON_COMMAND(MENU_MISSION_FILM, OnMissionFilm)
    ON_UPDATE_COMMAND_UI(MENU_MISSION_FILM, OnUpdateMissionFilm)
    ON_COMMAND(MENU_WEB_PAGE, OnWebPage)
    ON_UPDATE_COMMAND_UI(MENU_WEB_PAGE, OnUpdateWebPage)
    ON_COMMAND(ID_HELP_USING, OnLabels)
    ON_UPDATE_COMMAND_UI(ID_HELP_USING, OnUpdateLabels)
END_MESSAGE_MAP()

CHellbenderApp::CHellbenderApp()
{
    theGame = this;
    resumeFileName[0] = 0;
}

CHellbenderApp::~CHellbenderApp()
{
    theGame = 0;
}

/* Does what the menu or the title asked for */
void CHellbenderApp::doCommand()
{
    switch (command) {
    case MENU_NEW_GAME:
        playSingleGame();
        break;
    case MENU_RESUME:
        openSavedGame();
        break;
    case MENU_MULTIPLAYER_GAME:
        playNetGame();
        break;
    case MENU_MISSION_FILM:
        showMissionFilm();
        break;
    case MENU_WEB_PAGE:
        openWebPage();
        break;
    case ID_APP_ABOUT:
        showAbout();
        break;
    case ID_HELP_USING:
        switchLabels();
        break;
    case COMMAND_DEMO:
        playDemo();
        break;
    case COMMAND_TITLE_GAME:
        fromTitle = 1;
        playSingleGame();
        fromTitle = 0;
        break;
    case COMMAND_TITLE_NET:
        fromTitle = 1;
        playNetGame();
        fromTitle = 0;
        break;
    case COMMAND_OPEN_FILE:
        openCommandFile();
        break;
    }
    CTRIApp::doCommand();
}

/* A game for one, and after it the title again */
void CHellbenderApp::playSingleGame()
{
    CTRIDoc *document;

    deleteTitle();
    atTitle = 0;
    resumeFileName[0] = 0;
    document = (CTRIDoc *)getDocument();
    document->clearName();
    newGame();
    if (!quitFlag) {
        loadMenuBackground();
        playTitleMusic();
        atTitle = 1;
        resetIdleTime();
        if (saveAfterGame)
            document->OnResumeGame();
    }
}

int CHellbenderApp::askQuit(int number)
{
    int answer;

    {
        CDialog dialog(275, m_pMainWnd);

        answer = dialog.DoModal();
    }
    keys[1] = 0;
    waitNoKey();
    return answer == IDOK;
}

void CHellbenderApp::OnUpdateNewGame(CCmdUI *item)
{
    item->Enable(ready && atTitle && !levelRunning);
}

/* Four dialogs one after another, each with a way back to the one before */
void CHellbenderApp::playNetGame()
{
    int answer = 1, step = 0;

    inNetGame = 1;
    netStart();
    clearPlayers();
    while (answer != IDCANCEL) {
        switch (step) {
        case 0:
            if (lobbyKind)
                answer = joinLobby() != 0;
            else {
                CServiceDialog dialog(0);

                answer = dialog.DoModal();
            }
            break;
        case 1: {
            CNetGameDialog dialog(0);

            answer = dialog.DoModal();
            break;
        }
        case 2: {
            CGatherDialog dialog(0);

            answer = dialog.DoModal();
            break;
        }
        case 3: {
            CShipDialog dialog(0);

            answer = dialog.DoModal();
            break;
        }
        }
        if (!answer)
            break;
        step = answer == -1 ? step - 1 : step + 1;
        if (step >= 4)
            break;
    }
    if (step == 4) {
        playNet(0);
        leaveNet();
    }
    netEnd();
    resetIdleTime();
    inNetGame = 0;
    if (!quitFlag) {
        loadMenuBackground();
        playTitleMusic();
        atTitle = 1;
        resetIdleTime();
    }
}

int CHellbenderApp::hostGame()
{
    return 0;
}

void CHellbenderApp::OnUpdateMultiplayerGame(CCmdUI *item)
{
    item->Enable(ready && atTitle && !levelRunning);
}

void CHellbenderApp::addPlayer(NETPLAYER *player)
{
    struct { int kind, playersWanted, unused; } message;

    CTRIApp::addPlayer(player);
    players[playerCount] = *player;
    message.kind = 21;
    message.playersWanted = playersWanted;
    sendToAll(&message);
}

void CHellbenderApp::clearPlayers()
{
    int i;

    CTRIApp::clearPlayers();
    netGameName[0] = 0;
    netSessionName[0] = 0;
    for (i = 0; i < 8; i++) {
        players[i].unknown30 = 0;
        players[i].unknown34 = 0;
        players[i].kills = 0;
        players[i].deaths = 0;
        players[i].version = 0;
        players[i].team = 0;
        players[i].ship = 0;
        players[i].game = 0;
        players[i].flags = 0;
        players[i].unused68 = 0;
    }
}

int CHellbenderApp::askPilot(int number)
{
    CPilotDialog dialog(0);
    int answer = dialog.DoModal();

    if (answer != IDOK)
        return 0;
    return answer == IDOK;
}

void CHellbenderApp::playNet(int result)
{
    CResultsDialog dialog(0);

    theGame->deleteTitle();
    ::playNetGame();
    if (!quitFlag)
        dialog.DoModal();
    theGame->loadMenuBackground();
}

int CHellbenderApp::waitAsHost()
{
    CWaitingDialog waitingDialog(0);
    CShipDialog ship(0);

    if (waitingDialog.DoModal() == IDCANCEL)
        return IDCANCEL;
    if (ship.DoModal() == IDCANCEL)
        return IDCANCEL;
    return IDOK;
}

int CHellbenderApp::waitAsGuest()
{
    CWaitingDialog waitingDialog(0);
    CShipDialog ship(0);

    playersWanted = session.dwMaxPlayers;
    if (waitingDialog.DoModal() == IDCANCEL)
        return IDCANCEL;
    if (ship.DoModal() == IDCANCEL)
        return IDCANCEL;
    return IDOK;
}

void CHellbenderApp::showAbout()
{
    CAboutDialog dialog(501);

    dialog.DoModal();
}

/* Asks at the start what to do, unless the command line has said it */
void CHellbenderApp::start()
{
    int answer;

    if (resumeFileName[0]) {
        answer = -1;
        command = COMMAND_OPEN_FILE;
    } else if (lobbyKind) {
        answer = -1;
        command = MENU_MULTIPLAYER_GAME;
    } else {
        CTitleDialog dialog;

        answer = dialog.DoModal();
    }
    if (answer == 5) {
        quitFlag = 1;
        return;
    }
    if (autoFullScreen && answer == 2) {
        sizeWindow();
        displayMode = 2;
        CTRIApp::setDisplay(1);
    } else {
        if (m_pMainWnd) {
            windowHidden = 0;
            sizeWindow();
            if (autoFullScreen || desktopWidth == 640) {
                displayMode = 2;
                CTRIApp::setDisplay(1);
            }
            m_pMainWnd->ShowWindow(SW_SHOWNORMAL);
            m_pMainWnd->Invalidate();
            m_pMainWnd->UpdateWindow();
            showFrame();
        }
        if (answer != 2) {
            loadMenuBackground();
            playTitleMusic();
        }
    }
    switch (answer) {
    case 0:
        command = COMMAND_DEMO;
        break;
    case 1:
        command = MENU_RESUME;
        break;
    case 2:
        command = COMMAND_TITLE_GAME;
        break;
    case 4:
        command = COMMAND_TITLE_NET;
        break;
    case 5:
        quitFlag = 1;
        break;
    }
    fromTitle = 0;
}

void CHellbenderApp::OnFullInstruments()
{
    chosenCockpitMode = cockpitMode = 2;
    setViewZoom();
}

void CHellbenderApp::OnUpdateFullInstruments(CCmdUI *item)
{
    if (!chaseView)
        item->Enable(levelRunning);
    else
        item->Enable(FALSE);
    item->SetCheck(cockpitMode == 2 && !chaseView);
}

void CHellbenderApp::OnHeadsUpDisplay()
{
    chosenCockpitMode = cockpitMode = 1;
    setViewZoom();
}

void CHellbenderApp::OnUpdateHeadsUpDisplay(CCmdUI *item)
{
    item->Enable(levelRunning);
    item->SetCheck(cockpitMode == 1 || (chaseView && cockpitMode));
}

void CHellbenderApp::OnNoInstruments()
{
    chosenCockpitMode = cockpitMode = 0;
    setViewZoom();
}

void CHellbenderApp::OnUpdateNoInstruments(CCmdUI *item)
{
    item->Enable(levelRunning);
    item->SetCheck(!cockpitMode);
}

void CHellbenderApp::OnChaseView()
{
    chaseView = 1;
    setViewZoom();
}

void CHellbenderApp::OnUpdateChaseView(CCmdUI *item)
{
    item->Enable(levelRunning && !inNetGame);
    item->SetCheck(chaseView == 1);
}

void CHellbenderApp::OnCockpitView()
{
    chaseView = 0;
    setViewZoom();
}

void CHellbenderApp::OnUpdateCockpitView(CCmdUI *item)
{
    item->Enable(levelRunning);
    item->SetCheck(!chaseView);
}

void CHellbenderApp::OnOutsideView()
{
    chaseView = 2;
    setViewZoom();
}

void CHellbenderApp::OnUpdateOutsideView(CCmdUI *item)
{
    item->Enable(levelRunning && !inNetGame);
    item->SetCheck(chaseView == 2);
}

void CHellbenderApp::showMissionFilm()
{
    playLevelMovie();
    playStartScene();
    redrawCockpit();
    startMusic();
}

void CHellbenderApp::OnUpdateMissionFilm(CCmdUI *item)
{
    if (cinemaFlag == 1 && levelRunning == 1)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
}

void CHellbenderApp::playFirstDemo(int number)
{
    char name[40];

    sprintf(name, "demo1.dmo");
    deleteTitle();
    atTitle = 0;
    stopMusic();
    loadDemo(name);
    netGame = 0;
    attractMode = 1;
    demoRecording = 0;
    demoPlaying = 1;
    playLevel(demoLevel);
    waitNoKey();
    attractMode = 0;
    demoDelay = 60 * 65536;
    loadMenuBackground();
    playTitleMusic();
    atTitle = 1;
    resetIdleTime();
}

void CHellbenderApp::resetIdleTime()
{
    idleTime = 0;
    lastTime = getTime();
}

void CHellbenderApp::beforeClose()
{
}

void CHellbenderApp::openWebPage()
{
    if (strlen(webPageLocation))
        ShellExecute(window, 0, webPageLocation, 0, 0, SW_SHOWNORMAL);
}

void CHellbenderApp::OnUpdateWebPage(CCmdUI *item)
{
    item->Enable(strlen(webPageLocation) && !levelRunning);
}

/* Finds the address of the page and the file with the help */
void CHellbenderApp::prepare()
{
    CString text;

    CTRIApp::prepare();
    text.LoadString(900);
    if (text.GetLength() > 0)
        strcpy(webPageLocation, text);
    if (!helpFileName[0])
        sprintf(helpFileName, "%s\\HELLBEND.HLP", programDirectory);
    strcpy((char *)m_pszHelpFilePath, helpFileName);
}

void CHellbenderApp::switchLabels()
{
    cockpitLabels = !cockpitLabels;
    redrawCockpit();
}

void CHellbenderApp::OnUpdateLabels(CCmdUI *item)
{
    item->Enable(levelRunning);
    item->SetCheck(cockpitLabels);
}

void CHellbenderApp::OnNewGame()
{
    command = MENU_NEW_GAME;
}

void CHellbenderApp::OnAbout()
{
    showAbout();
}

void CHellbenderApp::OnMultiplayerGame()
{
    command = MENU_MULTIPLAYER_GAME;
}

void CHellbenderApp::OnMissionFilm()
{
    showMissionFilm();
}

void CHellbenderApp::OnWebPage()
{
    command = MENU_WEB_PAGE;
}

void CHellbenderApp::OnLabels()
{
    keys[keyCockpitLabel] = 1;
}

void CHellbenderApp::openSavedGame()
{
    CTRIDoc *document = (CTRIDoc *)getDocument();

    if (document)
        document->OnResumeGame();
}

/* Opens the saved game that the command line names */
void CHellbenderApp::openCommandFile()
{
    CTRIDoc *document = (CTRIDoc *)getDocument();

    if (document) {
        document->setName(resumeFileName);
        document->restoreGame();
    }
}

void CHellbenderApp::playDemo()
{
    playFirstDemo(0);
}

int CHellbenderApp::acceptPlayer(int id)
{
    struct { int kind, playersWanted, unused; } message;

    if (!joiningGame) {
        message.playersWanted = playersWanted;
        message.kind = 21;
        sendToAll(&message);
    }
    return 0;
}

void CHellbenderApp::readCommandLine()
{
    CHellCommandLine line;

    ParseCommandLine(line);
    useCommandLine(&line);
}

int CHellbenderApp::useCommandLine(CHellCommandLine *line)
{
    if (line->m_nShellCommand != CCommandLineInfo::FileOpen) {
        if (line->lobbyKind == 1) {
            lobbyKind = 1;
            return 1;
        }
        if (line->lobbyKind == 2) {
            lobbyKind = 2;
            strcpy(netAddress, line->address);
            return 1;
        }
        return 0;
    }
    strcpy(resumeFileName, line->m_strFileName);
    return 1;
}

CHellCommandLine::CHellCommandLine()
{
}

void CHellCommandLine::ParseParam(const char *text, BOOL option, BOOL last)
{
    CTRICommandLine::ParseParam(text, option, last);
}

void CHellbenderApp::WinHelp(DWORD data, UINT command)
{
    ::WinHelp(window, helpFileName, HELP_CONTENTS, 0);
}

void CHellbenderApp::closeHelp()
{
    ::WinHelp(window, helpFileName, HELP_QUIT, 0);
}
