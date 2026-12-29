/* The dialogs for a game with others, the one of the title, and the credits */
#include "stdafx.h"
#include "netgame.h"
#include <mmsystem.h>

enum { TIMER_GATHER = 'gthr', TIMER_SHIPS = 'slsh', TIMER_DRAW = 'blit', TIMER_SESSIONS = 'sess' };
enum { MESSAGE_TEXT = 3, MESSAGE_CANCELLED = 5, MESSAGE_PLAYERS_WANTED = 21, MESSAGE_START = 22 };

typedef struct { int x, y, z; } VEC;
typedef struct { VEC low, high, middle; int size; VEC half; } BOX;
typedef struct { int at[6], speed[6], known; BOX box; int shield, shieldTime; } REMOTE;

extern "C" {
extern NETPLAYER players[8];
extern REMOTE remotes[8];
extern int fromTitle, lobbyKind, playerCount, playerNumber, difficulty, missionCount, infoClock, shield;
extern int joystickActive, throttleMin, throttleMax, xStickMin, xStickMax, yStickMin, yStickMax, buttonFunction0[8];
extern int formShown, listedPlayers, shipTaken;
extern char *shipNames[];
extern CPicturePalette *formColors;
extern char *missionChoices[], callsign[], netGameName[], netAddress[], levelFileName[];
extern char netLevelNames[8][80];
extern int zoom, lightX, lightY, lightZ, viewA, viewB, viewC, eyeX, eyeY, eyeZ;
extern int *playerModels[], chosenShip, chosenShipAngle, chosenShipTime;
extern int viewStretched, windowWidth, windowHeight;
void killStick(void);
void findJoystickCalls(void);
void setDefaultButtons(int joystick, int *buttons);
void processPacket(void);
void measureFrameTime(void);
void sendToAll(void *message);
void sendPlayerInfo(void);
char *nextLobbyPacket(void);
void clearWindow(int color);
void setCameraMatrix(int pitch, int bank, int heading);
BOX computeModelSize(int *model);
int *setPlace(int *place);
void pushTurnedMatrix(int pitch, int bank, int heading, int x, int y, int z);
void popMatrix(void);
void drawAllStars(void);
void drawModel(int *model);

int joiningGame = 1;
/* Turns and moves of the ship that the buttons of an earlier dialog made. Only the button's constructor sets them now */
int shipX = 0, shipY = 0, shipZ = 0, shipPitch = 0, shipBank = 0, shipHeading = 0;
int turnsUp = 0, turnsDown = 0, turnsLeft = 0, turnsRight = 0, banksLeft = 0, banksRight = 0, zoomsOut = 0, zoomsIn = 0, shipTurns = 1;
int drawingShip = 0, chosenLevel = 0;
char creditsText[] =
    "Developed by Terminal Reality Inc.\r\n\r\nProgramming:\r\n\r\nMark Randel\r\nRichard Harvey\r\n"
    "Scott Johnson\r\nPaul Russell\r\n\r\nArt:\r\n\r\nDrew Haworth\r\nMark Humphrey\r\nRay Rodriguez\r\n\r\n"
    "Cinematics:\r\n\r\nKarl Hagood\r\nChea O'Neil\r\n\r\nMusic and Sound Effects:\r\n\r\nKyle Richards\r\n"
    "\r\nLevel Design:\r\n\r\nJoe Selinske\r\nMichael Porter\r\nDavid Glasscock\r\n\r\nAdditional Art:\r\n"
    "\r\nTerry Simmons\r\nMichael Porter\r\nChuck Carson\r\n\r\nBiz:\r\n\r\nBrett Combs\r\n\r\n"
    "Story Concept:\r\n\r\nGeof Miller\r\nJoe Selinske\r\nKarl Hagood\r\n\r\n"
    "Featuring the Voice Talents of:\r\n\r\nGillian Anderson\r\nRussell Johnson\r\n\r\n\r\n"
    "Microsoft Publishing Team\r\n\r\nDanan Davis - Producer\r\nEdward Ventura - Planner\r\n"
    "Chris DiCesare - Product Manager\r\nAlexandra Shapiro - Cinematic Producer\r\n"
    "Nancy Mutzel - Casting Director\r\nSteve Kastner - Product Support\r\n"
    "Heather Burgess - Associate Planner\r\n\r\nDevelopment:\r\n\r\n"
    "John Stephens - 3D Graphics Acceleration\r\nCraig Henry - Development Lead\r\n\r\nDocumentation:\r\n\r\n"
    "Jennifer Epps - Art Director\r\nAmy Robison - Editor\r\nDaj Oberg - Writer\r\n"
    "Connie Braat - Designer\r\nChris Lassen - Senior Designer\r\nJoAnne Williams - Designer\r\n"
    "Laurence K. Smith - Localization Manager\r\n\r\nTesting:\r\n\r\nMatt Kowalczyk - Test Lead\r\n"
    "Dustin Rector - Tester\r\nEric Spunaugle - Tester\r\nRick Lockyear - Tester\r\nHarold Ryan - Tester\r\n"
    "Ryan Steffen - Beta Coordinator\r\nAndy Wood - Beta Sysop\r\n\r\nManagement:\r\n\r\nStuart Moulder\r\n"
    "Robert Gallup\r\nBrian Bennink\r\nJo Tyo\r\nKathleen Billington\r\n";
int shipSteps;
/* 33 to 40 bytes: what lies after it says so */
char netLevelName[40];
char endPacket1[5], endPacket2[5], chatText[256], playerTexts[8][41], levelFiles[8][80];
}

extern "C" int mission()
{
    CMissionDialog dialog(0);

    return dialog.DoModal();
}

extern "C" int askDifficulty()
{
    int answer;

    if (!fromTitle) {
        CDifficultyDialog dialog(0);

        answer = dialog.DoModal();
    } else
        answer = 1;
    return answer;
}

/* DirectPlay names one player. The first one has made the game */
BOOL CALLBACK listPlayers(DPID id, char *name, char *longName, DWORD flags, void *context)
{
    char text[128];

    if (joinedGame && context) {
        if (id == ownId)
            playerNumber = listedPlayers;
        playerIds[listedPlayers].number = listedPlayers;
        if (playerIds[listedPlayers].id != id)
            playerTexts[listedPlayers][0] = 0;
        strncpy(players[listedPlayers].callsign, name, 20);
        playerIds[listedPlayers].id = id;
        if (listedPlayers == 0)
            wsprintf(text, "%d. %s (host)\t%s", listedPlayers + 1, name, playerTexts[listedPlayers]);
        else
            wsprintf(text, "%d. %s\t%s", listedPlayers + 1, name, playerTexts[listedPlayers]);
        ((CListBox *)context)->AddString(text);
        listedPlayers++;
    }
    return 1;
}

/* A joystick that has not moved cannot be there */
void checkJoystick()
{
    if (windowsVersion >= 0x400) {
        killStick();
        findJoystickCalls();
    }
    if (joystickActive >= 3 && throttleMin == throttleMax) {
        joystickActive = 2;
        MessageBox(window, "Cannot detect throttle.  Turning throttle off. Try again and click Calibrate after selecting "
            "Joystick with Throttle.", programName, MB_ICONEXCLAMATION);
    }
    if (joystickActive && (xStickMax == xStickMin || yStickMax == yStickMin)) {
        joystickActive = 0;
        MessageBox(window, "Cannot detect joystick, setting keyboard control. Try again and click Calibrate after "
            "selecting Joystick.", programName, MB_ICONEXCLAMATION);
    }
    if (joystickActive == 0) {
        throttleMin = 0;
        throttleMax = 0;
        xStickMin = 0;
        xStickMax = 0;
        yStickMin = 0;
        yStickMax = 0;
    }
}

CShipButton::CShipButton()
{
    turning = 0;
    shipTurns = 1;
    shipPitch = 0;
    shipBank = 0;
    shipHeading = 0;
    shipX = 0;
    shipY = 0;
    shipZ = -6144;
    zoom = 32768;
    time = getTime();
    setWindowSize(0, 0, screenWidth, screenHeight);
}

void CShipButton::setTurning(int on)
{
    turning = on;
}

int CShipButton::isTurning()
{
    return turning;
}

void turnShipUp()
{
    shipTurns = 0;
    shipPitch -= frameTime / 2;
}

void turnShipDown()
{
    shipTurns = 0;
    shipPitch += frameTime / 2;
}

void turnShipLeft()
{
    shipTurns = 0;
    shipHeading -= frameTime / 2;
}

void turnShipRight()
{
    shipTurns = 0;
    shipHeading += frameTime / 2;
}

void bankShipLeft()
{
    shipTurns = 0;
    shipBank -= frameTime / 2;
}

void bankShipRight()
{
    shipTurns = 0;
    shipBank += frameTime / 2;
}

void zoomShipOut()
{
    zoom -= 512;
    if (zoom < 256)
        zoom = 256;
}

void zoomShipIn()
{
    zoom += 512;
    if (zoom > 0x1000000)
        zoom = 0x1000000;
}

void resetShip()
{
    shipTurns = 1;
    shipZ = -6144;
    zoom = 32768;
    shipPitch = 0;
    shipBank = 0;
    shipHeading = 0;
    shipX = 0;
    shipY = 0;
}

void setTurnsUp(int on)
{
    turnsUp = on != 0;
    if (turnsUp) {
        turnsDown = 0;
        shipTurns = 0;
    }
}

void setTurnsDown(int on)
{
    turnsDown = on != 0;
    if (turnsDown) {
        turnsUp = 0;
        shipTurns = 0;
    }
}

void setTurnsLeft(int on)
{
    turnsLeft = on != 0;
    if (turnsLeft) {
        turnsRight = 0;
        shipTurns = 0;
    }
}

void setTurnsRight(int on)
{
    turnsRight = on != 0;
    if (turnsRight) {
        turnsLeft = 0;
        shipTurns = 0;
    }
}

void setBanksLeft(int on)
{
    banksLeft = on != 0;
    if (banksLeft) {
        banksRight = 0;
        shipTurns = 0;
    }
}

void setBanksRight(int on)
{
    banksRight = on != 0;
    if (banksRight) {
        banksLeft = 0;
        shipTurns = 0;
    }
}

void setZoomsOut(int on)
{
    zoomsOut = on != 0;
    if (zoomsOut) {
        zoomsIn = 0;
        shipTurns = 0;
    }
}

void setZoomsIn(int on)
{
    zoomsIn = on != 0;
    if (zoomsIn) {
        zoomsOut = 0;
        shipTurns = 0;
    }
}

void switchTurning()
{
    shipTurns = 1 - shipTurns;
}

/* The one of matrix.h, which is for the C files */
__inline int fixMul(int a, int b)
{
    __asm {
        mov eax, a
        mov edx, b
        imul edx
        shrd eax, edx, 16
    }
}

void CShipButton::DrawItem(DRAWITEMSTRUCT *item)
{
    RECT rect;
    CDC unused, *dc = CDC::FromHandle(item->hDC);
    int place[4], shownWidth, shownHeight, height;
    BOX box;
    CPalette *before, *colors;
    int now, width;
    HDC to;

    if (drawingShip > 0)
        return;
    drawingShip++;
    width = screenWidth;
    height = screenHeight;
    setScreenSize(320, 200);
    setWindowSize(0, 0, screenWidth - 1, screenHeight - 1);
    clearWindow(0);
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    setCameraMatrix(0, 0, 0);
    box = computeModelSize(playerModels[chosenShip]);
    eyeX = 0;
    eyeY = 0;
    eyeZ = fixMul(-box.size, 98304);
    place[1] = 0;
    place[2] = 0;
    place[3] = 0;
    setPlace(place);
    pushTurnedMatrix(4096, 0, chosenShipAngle, 0, 0, 0);
    drawAllStars();
    drawModel(playerModels[chosenShip]);
    popMatrix();
    now = getTime();
    frameTime = (now - chosenShipTime) / 18;
    if (frameTime > 16384)
        frameTime = 16384;
    chosenShipTime = now;
    chosenShipAngle += frameTime / 8;
    to = dc->GetSafeHdc();
    rect = item->rcItem;
    colors = CPalette::FromHandle(palette);
    before = dc->SelectPalette(colors, FALSE);
    dc->RealizePalette();
    shownWidth = rect.right - rect.left;
    shownHeight = rect.bottom - rect.top;
    viewStretched = shownWidth == 320 && shownHeight == 200 ? 0 : 1;
    if (windowsVersion != 0x300) {
        windowWidth = shownWidth;
        windowHeight = shownHeight;
        if (!viewStretched)
            BitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, SRCCOPY);
        else {
            SetStretchBltMode(to, COLORONCOLOR);
            StretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, 320, 200, SRCCOPY);
        }
    } else {
        if (!viewStretched) {
            windowWidth = shownWidth;
            windowHeight = shownHeight;
            lpfnWinGBitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0);
        } else {
            windowWidth = shownWidth;
            windowHeight = shownHeight;
            lpfnWinGStretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, 320, 200);
        }
    }
    dc->SelectPalette(before, FALSE);
    setScreenSize(width, height);
    setWindowSize(0, 0, screenWidth - 1, screenHeight - 1);
    drawingShip--;
}

CMissionDialog::CMissionDialog(CWnd *parent) : CUIDialog(145)
{
    strcpy(pictureName, "");
}

void CMissionDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 1017, missions);
}

BEGIN_MESSAGE_MAP(CMissionDialog, CUIDialog)
END_MESSAGE_MAP()

void CMissionDialog::OnCancel()
{
    EndDialog(-1);
}

void CMissionDialog::OnOK()
{
    EndDialog(missions.GetCurSel());
}

BOOL CMissionDialog::OnInitDialog()
{
    int i;

    CUIDialog::OnInitDialog();
    for (i = 0; i < missionCount; i++)
        missions.AddString(missionChoices[i]);
    missions.SetCurSel(0);
    return 1;
}

CWaitingDialog::CWaitingDialog(CWnd *parent) : CUIDialog(174)
{
    strcpy(pictureName, "");
}

void CWaitingDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 1078, text);
    DDX_Control(exchange, 1080, list);
}

BEGIN_MESSAGE_MAP(CWaitingDialog, CUIDialog)
    ON_WM_TIMER()
    ON_BN_CLICKED(1079, OnCancel)
END_MESSAGE_MAP()

BOOL CWaitingDialog::OnInitDialog()
{
    char line[40];

    CUIDialog::OnInitDialog();
    SetTimer(TIMER_GATHER, 2000, 0);
    listedPlayers = 0;
    joinedGame->EnumPlayers(session.dwSession, listPlayers, &list, 0);
    wsprintf(line, "Waiting for %d players", playersWanted);
    text.SetWindowText(line);
    return 1;
}

void CWaitingDialog::OnCancel()
{
    EndDialog(IDCANCEL);
}

void CWaitingDialog::OnTimer(UINT id)
{
    if (id == TIMER_GATHER) {
        list.ResetContent();
        listedPlayers = 0;
        joinedGame->EnumPlayers(session.dwSession, listPlayers, &list, 0);
        if (listedPlayers == playersWanted) {
            KillTimer(TIMER_GATHER);
            EndDialog(IDOK);
        }
    }
    CUIDialog::OnTimer(id);
}

CPilotDialog::CPilotDialog(CWnd *parent) : CUIDialog(245)
{
    strcpy(pictureName, "");
}

void CPilotDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 1024, callSign);
    DDX_Control(exchange, 1116, realName);
}

BEGIN_MESSAGE_MAP(CPilotDialog, CUIDialog)
END_MESSAGE_MAP()

BOOL CPilotDialog::OnInitDialog()
{
    CUIDialog::OnInitDialog();
    realName.LimitText(11);
    callSign.LimitText(11);
    return 1;
}

/* The program puts the names the other way round: the field for the call sign goes to the longer name */
void CPilotDialog::OnOK()
{
    CString sign, name;

    callSign.GetWindowText(sign);
    strcpy(netGameName, sign);
    realName.GetWindowText(name);
    strcpy(callsign, name);
    CUIDialog::OnOK();
}

CShipDialog::CShipDialog(CWnd *parent) : CUIDialog(246)
{
    strcpy(pictureName, "");
}

void CShipDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 6512, cancel);
    DDX_Control(exchange, 6501, hellbender);
    DDX_Control(exchange, 6510, list);
    DDX_Control(exchange, 6511, playGame);
    DDX_Control(exchange, 6500, ship);
}

BEGIN_MESSAGE_MAP(CShipDialog, CUIDialog)
    ON_WM_TIMER()
    ON_BN_CLICKED(6511, OnPlayGame)
    ON_BN_CLICKED(6501, OnHellbender)
    ON_BN_CLICKED(6502, OnWarHammer)
    ON_BN_CLICKED(6503, OnNemesis)
    ON_BN_CLICKED(6504, OnSunfire)
    ON_BN_CLICKED(6505, OnSandTiger)
    ON_BN_CLICKED(6506, OnBehemoth)
    ON_BN_CLICKED(6507, OnSilverHornet)
    ON_BN_CLICKED(6508, OnDeathbringer)
    ON_BN_CLICKED(6512, OnCancel)
END_MESSAGE_MAP()

/* Shows who has which ship. The game begins when all have one */
void CShipDialog::OnTimer(UINT id)
{
    char line[72];
    int i, different, ready;

    if (id == TIMER_SHIPS) {
        processPacket();
        measureFrameTime();
        playerCount = listedPlayers;
        if (netState == 2) {
            KillTimer(TIMER_SHIPS);
            KillTimer(TIMER_DRAW);
            wsprintf(line, "Game cancelled by the host");
            ::MessageBox(::window, line, programName, MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
            OnCancel();
            return;
        }
        list.ResetContent();
        ready = 0;
        for (i = 0; i < playerCount; i++) {
            wsprintf(line, "%s:", players[i].callsign);
            list.AddString(line);
            if (playerNumber == i && sendInfoFlag && players[i].number < 0) {
                wsprintf(line, "  %s", shipNames[players[i].counts[NET_SHIP]]);
                list.AddString(line);
            } else if (players[i].number >= 0) {
                if (players[i].gone)
                    wsprintf(line, "  Out of game", shipNames[players[i].counts[NET_SHIP]]);
                else
                    wsprintf(line, "  %s", shipNames[players[i].counts[NET_SHIP]]);
                list.AddString(line);
                ready++;
            } else {
                strcpy(line, "  none yet");
                list.AddString(line);
            }
        }
        if (ready < playerCount)
            return;
        different = -1;
        for (i = 1; i < playerCount; i++)
            if (players[0].counts[NET_VERSION] != players[i].counts[NET_VERSION])
                different = i;
        if (different != -1) {
            CString text;

            KillTimer(TIMER_SHIPS);
            KillTimer(TIMER_DRAW);
            text.LoadString(3002);
            ::MessageBox(::window, text, programName, MB_ICONEXCLAMATION);
            OnCancel();
            return;
        }
        KillTimer(TIMER_SHIPS);
        KillTimer(TIMER_DRAW);
        EndDialog(1);
    }
    if (id == TIMER_DRAW && ship.turning)
        ship.InvalidateRect(0, FALSE);
    CUIDialog::OnTimer(id);
}

BOOL CShipDialog::OnInitDialog()
{
    int i;

    CUIDialog::OnInitDialog();
    shipSteps = 0;
    playerCount = listedPlayers;
    sendInfoFlag = 0;
    infoClock = 0;
    for (i = 0; i < playerCount; i++)
        players[i].number = -1;
    chosenShip = 0;
    ship.setTurning(1);
    SetTimer(TIMER_DRAW, 10, 0);
    SetTimer(TIMER_SHIPS, 100, 0);
    shield = 65536;
    hellbender.SetCheck(1);
    return 1;
}

void CShipDialog::OnPlayGame()
{
    sendInfoFlag = 1;
    playGame.EnableWindow(0);
    remotes[playerNumber].shield = 65536;
    players[playerNumber].counts[NET_SHIP] = chosenShip;
    sendPlayerInfo();
}

/* Who presses the eighth, the eighth, the fourth and the fifth button gets the ninth ship */
void CShipDialog::OnHellbender()
{
    chosenShip = 0;
    shipSteps = 0;
}

void CShipDialog::OnWarHammer()
{
    chosenShip = 1;
    shipSteps = 0;
}

void CShipDialog::OnNemesis()
{
    chosenShip = 2;
    shipSteps = 0;
}

void CShipDialog::OnSunfire()
{
    chosenShip = 3;
    if (shipSteps == 2)
        shipSteps++;
    else
        shipSteps = 0;
}

void CShipDialog::OnSandTiger()
{
    chosenShip = 4;
    if (shipSteps == 3)
        chosenShip = 8;
    shipSteps = 0;
}

void CShipDialog::OnBehemoth()
{
    chosenShip = 5;
    shipSteps = 0;
}

void CShipDialog::OnSilverHornet()
{
    chosenShip = 6;
    shipSteps = 0;
}

void CShipDialog::OnDeathbringer()
{
    chosenShip = 7;
    if (shipSteps == 0 || shipSteps == 1)
        shipSteps++;
    else
        shipSteps = 0;
}

void CShipDialog::OnCancel()
{
    int message;

    KillTimer(TIMER_DRAW);
    KillTimer(TIMER_SHIPS);
    if (!joiningGame) {
        message = MESSAGE_CANCELLED;
        sendToAll(&message);
    } else {
        sendInfoFlag = 1;
        remotes[playerNumber].shield = 0;
        sendPlayerInfo();
    }
    if (joinedGame) {
        joinedGame->DestroyPlayer(ownId);
        joinedGame->Close();
        joinedGame->Release();
        joinedGame = 0;
    }
    EndDialog(0);
}

CResultsDialog::CResultsDialog(CWnd *parent) : CUIDialog(249)
{
    strcpy(pictureName, "");
}

void CResultsDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CResultsDialog, CUIDialog)
END_MESSAGE_MAP()

/* The points of up to eight players: two for a kill, and one less for a death */
BOOL CResultsDialog::OnInitDialog()
{
    char line[32];
    int points[8], i, j;
    CWnd *field;

    CUIDialog::OnInitDialog();
    for (i = 0; i < playerCount; i++)
        points[i] = 2 * players[i].counts[NET_KILLS] - players[i].counts[NET_DEATHS];
    for (i = 1; i <= playerCount; i++) {
        field = GetDlgItem(5010 + i);
        wsprintf(line, "%d", points[i - 1]);
        field->SetWindowText(line);
        field = GetDlgItem(5020 + i);
        field->SetWindowText(players[i - 1].callsign);
        field = GetDlgItem(5030 + i);
        wsprintf(line, "%d", players[i - 1].counts[NET_KILLS]);
        field->SetWindowText(line);
        field = GetDlgItem(5040 + i);
        wsprintf(line, "%d", players[i - 1].counts[NET_DEATHS]);
        field->SetWindowText(line);
    }
    for (i = playerCount + 1; i <= 8; i++)
        for (j = 0; j < 4; j++) {
            field = GetDlgItem(5010 + i + 10 * j);
            line[0] = 0;
            field->SetWindowText(line);
        }
    return 1;
}

CTitleDialog::CTitleDialog() : CUIDialog(265)
{
    strcpy(pictureName, "qconfig.bmp");
}

CTitleDialog::~CTitleDialog()
{
    formShown = 0;
    formColors = 0;
}

void CTitleDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 6010, fullScreenText);
    DDX_Control(exchange, 6003, difficultyText);
    DDX_Control(exchange, 6001, joystickText);
    DDX_Control(exchange, 6008, restore);
    DDX_Control(exchange, 6006, newGame);
    DDX_Control(exchange, 6009, demo);
    DDX_Control(exchange, 1238, close);
    DDX_Control(exchange, 1240, mainMenu);
    DDX_Control(exchange, 6007, multiplayer);
    DDX_Control(exchange, 6005, full);
    DDX_Control(exchange, 6004, difficulties);
    DDX_Control(exchange, 6002, joysticks);
}

BEGIN_MESSAGE_MAP(CTitleDialog, CUIDialog)
    ON_BN_CLICKED(6009, OnDemo)
    ON_BN_CLICKED(6008, OnRestore)
    ON_BN_CLICKED(6007, OnMultiplayer)
    ON_BN_CLICKED(6006, OnNewGame)
    ON_BN_CLICKED(1240, OnMainMenu)
    ON_BN_CLICKED(1238, OnCancel)
END_MESSAGE_MAP()

void CTitleDialog::takeSettings()
{
    difficulty = difficulties.GetCurSel();
    joystickActive = joysticks.GetCurSel();
    checkJoystick();
    if (oldJoystick != joystickActive)
        setDefaultButtons(joystickActive, buttonFunction0);
    if (full.down == 1)
        autoFullScreen = 1;
    else
        autoFullScreen = 0;
}

void CTitleDialog::OnDemo()
{
    takeSettings();
    writeIni();
    EndDialog(0);
}

void CTitleDialog::OnRestore()
{
    takeSettings();
    writeIni();
    EndDialog(1);
}

void CTitleDialog::OnNewGame()
{
    takeSettings();
    writeIni();
    EndDialog(2);
}

void CTitleDialog::OnMultiplayer()
{
    takeSettings();
    writeIni();
    EndDialog(4);
}

void CTitleDialog::OnCancel()
{
    EndDialog(5);
}

void CTitleDialog::OnMainMenu()
{
    takeSettings();
    writeIni();
    EndDialog(3);
}

/* The Enter key does what the button with the focus does */
void CTitleDialog::OnOK()
{
    if (restore.GetState() & 8)
        OnRestore();
    else if (newGame.GetState() & 8)
        OnNewGame();
    else if (demo.GetState() & 8)
        OnDemo();
    else if (close.GetState() & 8)
        OnCancel();
    else if (mainMenu.GetState() & 8)
        OnMainMenu();
    else if (multiplayer.GetState() & 8)
        OnMultiplayer();
    else
        CUIDialog::OnOK();
}

BOOL CTitleDialog::OnInitDialog()
{
    CDC unused;
    RECT screen;
    int left, top;

    CUIDialog::OnInitDialog();
    ::GetWindowRect(::GetDesktopWindow(), &screen);
    left = (screen.right - screen.left - 560) / 2;
    top = (screen.bottom - screen.top - 420) / 2;
    SetWindowPos(0, left, top, 560, 420, SWP_NOZORDER);
    restore.load("restobtn.bmp", &picture, &colors);
    newGame.load("newgbtn.bmp", &picture, &colors);
    demo.load("demobtn.bmp", &picture, &colors);
    close.load("qclosbtn.bmp", &picture, &colors);
    mainMenu.load("mmenubtn.bmp", &picture, &colors);
    multiplayer.load("multpbtn.bmp", &picture, &colors);
    full.load("bchekbtn.bmp", &picture, &colors, getFont(1), 0xffffff, 0, 0xa0a0a0, 0, 1);
    addFont("Times New Roman Bold", -40);
    addFont("Arial Bold", -12);
    joystickText.set(getFont(1), 0xffffff, 0, 0, 1);
    difficultyText.set(getFont(1), 0xffffff, 0, 0, 1);
    fullScreenText.set(getFont(1), 0xffffff, 0, 0, 1);
    if (windowsVersion != 0x300 && !joyGetNumDevs()) {
        joystickActive = 0;
        joysticks.EnableWindow(0);
    }
    killStick();
    findJoystickCalls();
    joysticks.set(getFont(2), 0xff0000, 0xffffff, 0xff);
    difficulties.set(getFont(2), 0xff0000, 0xffffff, 0xff);
    difficulties.SetCurSel(1);
    joysticks.SetCurSel(joystickActive);
    oldJoystick = joystickActive;
    if (autoFullScreen)
        full.setDown(1);
    else
        full.setDown(0);
    return 1;
}

void CTitleDialog::loadPicture()
{
    picture.load(pictureName, &colors, 14);
    formShown = 1;
    formColors = &colors;
}

CDifficultyDialog::CDifficultyDialog(CWnd *parent) : CUIDialog(502)
{
    strcpy(pictureName, "");
}

void CDifficultyDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 6101, difficulties);
}

BEGIN_MESSAGE_MAP(CDifficultyDialog, CUIDialog)
    ON_BN_CLICKED(6102, OnBeginMission)
    ON_BN_CLICKED(6103, OnCancel)
END_MESSAGE_MAP()

void CDifficultyDialog::OnBeginMission()
{
    difficulty = difficulties.GetCurSel();
    EndDialog(1);
}

void CDifficultyDialog::OnCancel()
{
    EndDialog(0);
}

BOOL CDifficultyDialog::OnInitDialog()
{
    CUIDialog::OnInitDialog();
    difficulties.SetCurSel(difficulty);
    return 1;
}

CNetGameDialog::CNetGameDialog(CWnd *parent) : CUIDialog(8011)
{
    strcpy(pictureName, "");
}

void CNetGameDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 6310, openText);
    DDX_Control(exchange, 6302, join);
    DDX_Control(exchange, 6303, host);
    DDX_Control(exchange, 6306, planetText);
    DDX_Control(exchange, 6304, gameNameText);
    DDX_Control(exchange, 1088, frame);
    DDX_Control(exchange, 6311, games);
    DDX_Control(exchange, 6305, gameName);
    DDX_Control(exchange, 6307, planets);
    DDX_Control(exchange, 6301, callSign);
}

BEGIN_MESSAGE_MAP(CNetGameDialog, CUIDialog)
    ON_BN_CLICKED(6302, OnJoin)
    ON_BN_CLICKED(6303, OnHost)
    ON_BN_CLICKED(6403, OnBack)
    ON_BN_CLICKED(6313, OnNext)
    ON_WM_TIMER()
    ON_LBN_DBLCLK(6311, OnOpen)
    ON_BN_CLICKED(6314, OnCancel)
END_MESSAGE_MAP()

void CNetGameDialog::OnJoin()
{
    games.ShowWindow(SW_SHOWNORMAL);
    openText.ShowWindow(SW_SHOWNORMAL);
    gameName.ShowWindow(SW_HIDE);
    planets.ShowWindow(SW_HIDE);
    gameNameText.ShowWindow(SW_HIDE);
    planetText.ShowWindow(SW_HIDE);
    frame.ShowWindow(SW_HIDE);
    games.EnableWindow(1);
    openText.EnableWindow(1);
    gameName.EnableWindow(0);
    planets.EnableWindow(0);
    gameNameText.EnableWindow(0);
    planetText.EnableWindow(0);
    frame.EnableWindow(0);
    host.SetCheck(0);
    joiningGame = 1;
    callSign.SetFocus();
}

void CNetGameDialog::OnHost()
{
    games.ShowWindow(SW_HIDE);
    openText.ShowWindow(SW_HIDE);
    gameName.ShowWindow(SW_SHOWNORMAL);
    planets.ShowWindow(SW_SHOWNORMAL);
    gameNameText.ShowWindow(SW_SHOWNORMAL);
    planetText.ShowWindow(SW_SHOWNORMAL);
    frame.ShowWindow(SW_SHOWNORMAL);
    games.EnableWindow(0);
    openText.EnableWindow(0);
    gameName.EnableWindow(1);
    planets.EnableWindow(1);
    gameNameText.EnableWindow(1);
    planetText.EnableWindow(1);
    frame.EnableWindow(1);
    join.SetCheck(0);
    joiningGame = 0;
    callSign.SetFocus();
}

BOOL CNetGameDialog::OnInitDialog()
{
    FILE *file;
    DPSESSIONDESC wanted;
    CListBox *list;
    int i, j, count, length;
    CWnd *button;

    CUIDialog::OnInitDialog();
    if (lobbyKind == 1) {
        joiningGame = 0;
        join.SetCheck(0);
        host.SetCheck(1);
    } else if (lobbyKind == 2) {
        joiningGame = 1;
        join.SetCheck(1);
        host.SetCheck(0);
    }
    if (strlen(callsign) <= 11)
        callSign.SetWindowText(callsign);
    callSign.LimitText(11);
    playersWanted = 8;
    file = fopen("netlvl.ini", "rt");
    if (!file) {
        count = 3;
        sprintf(netLevelNames[0], "Box Forest");
        strcpy(levelFiles[0], "netlvl1.lvl");
        sprintf(netLevelNames[1], "Close Quarters");
        strcpy(levelFiles[1], "netlvl2.lvl");
        sprintf(netLevelNames[2], "Pariah");
        strcpy(levelFiles[2], "netlvl3.lvl");
    } else {
        fscanf(file, "%d\n", &count);
        if (count > 8)
            count = 8;
        for (i = 0; i < count; i++) {
            fgets(netLevelNames[i], 79, file);
            length = strlen(netLevelNames[i]);
            if (length > 0)
                netLevelNames[i][length - 1] = 0;
            fgets(levelFiles[i], 79, file);
            length = strlen(levelFiles[i]);
            if (length > 0)
                levelFiles[i][length - 1] = 0;
        }
        fclose(file);
    }
    for (j = 0; j < count; j++)
        planets.AddString(netLevelNames[j]);
    planets.SetCurSel(chosenLevel);
    gameName.SetWindowText(netLevelName);
    gameName.LimitText(32);
    sessionCount = 0;
    memset(&wanted, 0, sizeof wanted);
    wanted.dwSize = sizeof wanted;
    wanted.guidSession = gameGuid;
    if (!joinedGame->EnumSessions(&wanted, 1000, addSession, 0, DPENUMSESSIONS_AVAILABLE)) {
        list = (CListBox *)GetDlgItem(6311);
        list->ResetContent();
        for (i = 0; i < sessionCount; i++)
            list->AddString(sessions[i].szSessionName);
        if (sessionCount == 1) {
            button = GetDlgItem(6313);
            button->EnableWindow(1);
            list->SetCurSel(0);
        } else if (sessionCount >= 1) {
            if (list->GetCurSel() == -1)
                list->SetCurSel(0);
            button = GetDlgItem(6313);
            button->EnableWindow(1);
        } else {
            button = GetDlgItem(6313);
            button->EnableWindow(0);
        }
    } else {
        button = GetDlgItem(6313);
        button->EnableWindow(0);
    }
    SetTimer(TIMER_SESSIONS, 3000, 0);
    if (joiningGame) {
        join.SetCheck(1);
        OnJoin();
    } else {
        host.SetCheck(1);
        OnHost();
    }
    return 1;
}

void CNetGameDialog::OnBack()
{
    KillTimer(TIMER_SESSIONS);
    joinedGame->Release();
    joinedGame = 0;
    EndDialog(-1);
}

/* Joins the chosen game or makes one */
void CNetGameDialog::OnNext()
{
    CString unused;
    int which, failed;

    callSign.GetWindowText(callsign, 11);
    if (!strlen(callsign))
        strncpy(callsign, "John Doe", 11);
    strncpy(netGameName, callsign, 11);
    if (joiningGame) {
        which = ((CListBox *)GetDlgItem(6311))->GetCurSel();
        if (lobbyKind == 2) {
            sessions[which].dwFlags = DPOPEN_ADDRESS;
            strncpy(sessions[which].szSessionName, netAddress, 32);
        } else
            sessions[which].dwFlags = DPOPEN_OPENSESSION;
        if (!joinedGame->Open(&sessions[which])) {
            session = sessions[which];
            createOwnPlayer(&ownId, callsign, netGameName);
            addNetPlayer(ownId, callsign, netGameName);
            strncpy(netLevelName, session.szSessionName, 32);
            KillTimer(TIMER_SESSIONS);
            EndDialog(1);
        } else {
            ::MessageBox(::window, "Connection failed", programName, MB_ICONEXCLAMATION);
            return;
        }
    } else {
        chosenLevel = planets.GetCurSel();
        if (chosenLevel < 0) {
            MessageBox("Invalid Planet Name", programName, MB_ICONEXCLAMATION);
            return;
        }
        sprintf(levelFileName, "%s", levelFiles[chosenLevel]);
        memset(&session, 0, sizeof session);
        gameName.GetWindowText(session.szSessionName, 32);
        if (!strlen(session.szSessionName)) {
            strncpy(session.szSessionName, callsign, 32);
            strncat(session.szSessionName, "'s game", 32);
        }
        session.dwSize = sizeof session;
        session.guidSession = gameGuid;
        session.dwMaxPlayers = playersWanted;
        session.dwFlags = DPOPEN_CREATESESSION;
        if (!joinedGame->Open(&session)) {
            createOwnPlayer(&ownId, callsign, netGameName);
            addNetPlayer(ownId, callsign, netGameName);
            strncpy(netLevelName, session.szSessionName, 32);
            KillTimer(TIMER_SESSIONS);
            EndDialog(1);
        } else {
            ::MessageBox(::window, "Connection failed", programName, MB_ICONEXCLAMATION);
            return;
        }
    }
}

void CNetGameDialog::OnCancel()
{
    KillTimer(TIMER_SESSIONS);
    joinedGame->Release();
    joinedGame = 0;
    EndDialog(0);
}

/* Looks for games again */
void CNetGameDialog::OnTimer(UINT id)
{
    DPSESSIONDESC wanted;
    int i, chosen, result;
    CListBox *list;
    CWnd *button;

    if (id == TIMER_SESSIONS) {
        if (!joiningGame) {
            button = GetDlgItem(6313);
            button->EnableWindow(1);
            return;
        }
        sessionCount = 0;
        memset(&wanted, 0, sizeof wanted);
        wanted.dwSize = sizeof wanted;
        wanted.guidSession = gameGuid;
        result = joinedGame->EnumSessions(&wanted, 1000, addSession, 0, DPENUMSESSIONS_AVAILABLE);
        if (!result) {
            list = (CListBox *)GetDlgItem(6311);
            button = GetDlgItem(6313);
            chosen = list->GetCurSel();
            list->ResetContent();
            for (i = 0; i < sessionCount; i++)
                list->AddString(sessions[i].szSessionName);
            if (sessionCount == 1) {
                button = GetDlgItem(6313);
                button->EnableWindow(1);
                list->SetCurSel(0);
            } else {
                if (chosen == -1)
                    list->SetCurSel(0);
                else
                    list->SetCurSel(chosen);
                button = GetDlgItem(6313);
                button->EnableWindow(1);
            }
        } else {
            list = (CListBox *)GetDlgItem(6311);
            button = GetDlgItem(6313);
            list->ResetContent();
            button->EnableWindow(0);
        }
    }
    CUIDialog::OnTimer(id);
}

void CNetGameDialog::OnOpen()
{
    if (((CListBox *)GetDlgItem(6311))->GetCurSel() >= 0)
        OnNext();
}

CGatherDialog::CGatherDialog(CWnd *parent) : CUIDialog(12012)
{
    strcpy(pictureName, "");
}

void CGatherDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 6404, beginMission);
    DDX_Control(exchange, 6402, sendText);
    DDX_Control(exchange, 6400, list);
}

BEGIN_MESSAGE_MAP(CGatherDialog, CUIDialog)
    ON_WM_TIMER()
    ON_BN_CLICKED(6312, OnBack)
    ON_BN_CLICKED(6404, OnBeginMission)
    ON_BN_CLICKED(6405, OnCancel)
END_MESSAGE_MAP()

BOOL CGatherDialog::OnInitDialog()
{
    char title[60];
    int tab;

    CUIDialog::OnInitDialog();
    beginMission.EnableWindow(0);
    SetTimer(TIMER_GATHER, 1000, 0);
    listedPlayers = 0;
    joinedGame->EnumPlayers(session.dwSession, listPlayers, &list, 0);
    wsprintf(title, "Gathering Players - %s", session.szSessionName);
    SetWindowText(title);
    tab = 68;
    list.SetTabStops(1, &tab);
    sendText.LimitText(255);
    sendText.SetFocus();
    return 1;
}

/* Shows who is there and what each one writes, and waits for the host's start */
void CGatherDialog::OnTimer(UINT id)
{
    int i, j, over;
    char *text;
    struct { int kind; char text[44]; } message;

    if (id == TIMER_GATHER) {
        list.ResetContent();
        listedPlayers = 0;
        joinedGame->EnumPlayers(session.dwSession, listPlayers, &list, 0);
        if (joiningGame)
            beginMission.EnableWindow(0);
        else
            beginMission.EnableWindow(1);
        for (i = 0; i < listedPlayers * 2; i++) {
            if (!nextLobbyPacket())
                break;
            if (packetBad)
                continue;
            if (joiningGame) {
                char *packet = receivedData;
                int kind = *(volatile int *)packet;

                if (kind == MESSAGE_START) {
                    listedPlayers = 0;
                    playerNumber = -1;
                    for (j = 0; j < 8; j++) {
                        if (((int *)packet)[1 + j] < 0)
                            break;
                        playerIds[j].number = j;
                        playerIds[j].id = ((DPID *)packet)[1 + j];
                        if (((DPID *)packet)[1 + j] == ownId)
                            playerNumber = j;
                        listedPlayers++;
                    }
                    if (playerNumber == -1) {
                        OnCancel();
                        return;
                    }
                    OnBeginMission();
                    return;
                }
                if (packet[0] == 0) {
                    char *sign = receivedData;

                    if (sign[1] == 'B' && sign[2] == 'A' && sign[3] == 'K' && sign[4] == 0) {
                        ::MessageBox(::window, "The game was terminated by the host", programName, MB_ICONEXCLAMATION);
                        OnBack();
                        return;
                    }
                }
                if (kind == MESSAGE_PLAYERS_WANTED)
                    playersWanted = ((int *)receivedData)[1];
            }
            strncpy(playerTexts[packetFrom], receivedData + 4, 41);
        }
        sendText.GetWindowText(chatText, 255);
        text = chatText;
        over = strlen(chatText) - 39;
        if (over > 0) {
            text = chatText + over;
            text[0] = '.';
            text[1] = '.';
            text[2] = '.';
        }
        strncpy(playerTexts[playerNumber], text, 39);
        message.kind = MESSAGE_TEXT;
        strncpy(message.text, text, 39);
        sendToAll(&message);
        for (i = listedPlayers; i < playersWanted; i++) {
            wsprintf(chatText, "%d. Open Slot", i + 1);
            list.AddString(chatText);
        }
    }
    CUIDialog::OnTimer(id);
}

void CGatherDialog::OnBack()
{
    KillTimer(TIMER_GATHER);
    if (!joiningGame) {
        endPacket1[0] = 0;
        endPacket1[1] = 'B';
        endPacket1[2] = 'A';
        endPacket1[3] = 'K';
        endPacket1[4] = 0;
        writeTVPacket(endPacket1, 5, -1);
    }
    if (joinedGame) {
        joinedGame->DestroyPlayer(ownId);
        joinedGame->Close();
    }
    EndDialog(-1);
}

void CGatherDialog::OnCancel()
{
    KillTimer(TIMER_GATHER);
    if (!joiningGame) {
        endPacket2[0] = 0;
        endPacket2[1] = 'B';
        endPacket2[2] = 'A';
        endPacket2[3] = 'K';
        endPacket2[4] = 0;
        writeTVPacket(endPacket2, 5, -1);
    }
    if (joinedGame) {
        joinedGame->DestroyPlayer(ownId);
        joinedGame->Close();
        joinedGame->Release();
        joinedGame = 0;
    }
    EndDialog(0);
}

/* The host tells the others who plays, and lets no one in any more */
void CGatherDialog::OnBeginMission()
{
    struct { int kind; DPID ids[8]; } message;
    int i;

    if (!joiningGame) {
        list.ResetContent();
        listedPlayers = 0;
        joinedGame->EnumPlayers(session.dwSession, listPlayers, &list, 0);
        message.kind = MESSAGE_START;
        for (i = 0; i < 8; i++)
            if (i < listedPlayers)
                message.ids[i] = playerIds[i].id;
            else
                message.ids[i] = -1;
        sendToAll(&message);
        joinedGame->EnableNewPlayers(0);
    }
    KillTimer(TIMER_GATHER);
    EndDialog(1);
}

/* The Enter key empties the line for one's own words */
BOOL CGatherDialog::OnCommand(WPARAM wParam, LPARAM lParam)
{
    if (wParam == IDOK && !lParam) {
        sendText.SetWindowText("");
        return 0;
    }
    return CUIDialog::OnCommand(wParam, lParam);
}

CServiceDialog::CServiceDialog(CWnd *parent) : CUIDialog(6017)
{
    strcpy(pictureName, "");
}

void CServiceDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CServiceDialog, CUIDialog)
    ON_LBN_DBLCLK(6201, OnOpen)
    ON_LBN_SELCHANGE(6201, OnChoose)
    ON_BN_CLICKED(6203, OnCancel)
    ON_BN_CLICKED(6202, OnTake)
END_MESSAGE_MAP()

void CServiceDialog::OnOpen()
{
    DirectPlayCreate(&services[((CListBox *)GetDlgItem(6201))->GetCurSel()].id, &joinedGame, 0);
    EndDialog(1);
}

void CServiceDialog::OnCancel()
{
    EndDialog(0);
}

void CServiceDialog::OnTake()
{
    DirectPlayCreate(&services[((CListBox *)GetDlgItem(6201))->GetCurSel()].id, &joinedGame, 0);
    EndDialog(1);
}

BOOL CServiceDialog::OnInitDialog()
{
    int i;
    CListBox *list;
    CWnd *button;

    CUIDialog::OnInitDialog();
    serviceCount = 0;
    if (!DirectPlayEnumerate(addService, 0)) {
        list = (CListBox *)GetDlgItem(6201);
        list->ResetContent();
        for (i = 0; i < serviceCount; i++)
            list->AddString(services[i].name);
        if (serviceCount > 0)
            list->SetCurSel(0);
        else {
            button = GetDlgItem(6202);
            button->EnableWindow(0);
        }
    }
    return 1;
}

void CServiceDialog::OnChoose()
{
    CListBox *list = (CListBox *)GetDlgItem(6201);
    CWnd *button = GetDlgItem(6202);

    if (list->GetCurSel() >= 0)
        button->EnableWindow(1);
    else
        button->EnableWindow(0);
}

CLogoDialog::CLogoDialog(CWnd *parent) : CDialog(273, parent)
{
}

void CLogoDialog::DoDataExchange(CDataExchange *exchange)
{
    CDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CLogoDialog, CDialog)
END_MESSAGE_MAP()

void CLogoDialog::OnOK()
{
    CDialog::OnOK();
}

CCreditsDialog::CCreditsDialog(CWnd *parent) : CDialog(501, parent)
{
}

void CCreditsDialog::DoDataExchange(CDataExchange *exchange)
{
    CDialog::DoDataExchange(exchange);
    DDX_Control(exchange, 1162, lines);
}

BEGIN_MESSAGE_MAP(CCreditsDialog, CDialog)
END_MESSAGE_MAP()

/* The control is a field for text now, and the program sends it a list's message, too, which does nothing */
BOOL CCreditsDialog::OnInitDialog()
{
    CString text;

    CDialog::OnInitDialog();
    lines.SetWindowText(creditsText);
    text.LoadString(2002);
    lines.AddString(text);
    return 1;
}
