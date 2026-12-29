/* The pages of the options, and the dialogs for the keys and for the joystick's buttons */
#include "stdafx.h"
#include <mmsystem.h>

#define KEYS 84
#define FUNCTIONS 51
#define BUTTONS 8
#define JOYSTICK_TIMER 'joys'

extern "C" {
extern int cinemaFlag, showDemoFlag, airShadowFlag, perspectiveFlag, partsFlag, skyTextureFlag, cockpitHandFlag, textureResolution;
extern int commentaryFlag, advancedSoundOptions, redbookFlag, stereoFlag, stereoBoard, stereoBufferSize, waveBlocks;
extern int soundBoardCount, preferredSoundDevice, soundVolume, musicVolume;
extern char soundBoardNames[][256], helpFileName[];
extern int joystickX, joystickY, joystickButtons, joystickThrottle, xStickMin, joystickActive, joystickButtonCount, hasRudder, rudderActive;
extern int xcenter, ycenter, xStickMax, yStickMin, yStickMax, throttleMax, throttleMin;
extern int autoLevel, useJoystickDeadZone, joystickDeadZonePercent;
extern int buttonFunction0[BUTTONS];
/* The same as in game.h, as far as the pages need it */
extern struct {
    int kind;
    char missionFile[40], files[15][40];
    int light[9];
    char films[5][40];
    int skyHeight;
    char courseFile[40], groundLightFile[40];
    int secondFogColor, cdTrack;
} currentLevel;
extern int answerGiven;
extern int
    weaponKey, fireKey, leftKey, rightKey, upKey, downKey, rollLeftKey, rollRightKey, throttleUpKey,
    throttleDownKey, keyCloak, keyMissileLock, keyBeacon, keyHeadlight, keyNaviComp, keyNavChoose, keyMap,
    keyMapZoomIn, keyMapZoomOut, keyTransferWeapon, keyTransferShields, keyCrosshair, keyVulcanCannon,
    keyDispersionCannon, keySKL, keyRFL20, keyDOM, keyCruiseMissile, keyViperMissile, keyClusterMissile,
    keyMIRVMissile, keyGuidedMIRV, keyMine, keySelectPrevWeapon, keySelectNextWeapon, keyChangeViews, keyInstrument,
    keyMultiTalk, keyMultiTaunt1, keyMultiTaunt2, keyMultiTaunt3, keyMultiTaunt4, keyMultiTaunt5, keyMultiTaunt6,
    keyMultiTaunt7, keyEndGame, keyViewLeft, keyViewRight, keyViewForward, keyViewBack, keyCockpitLabel;
void readJoystick(void);
void killStick(void);
void initStick(void);
void killTexture(void);
void initTexture(void);
void loadSky(char *name, char *palette, int height);
void restartSound(void);
int playCdTrack(int track);
void setSoundBuffers(int mono, int stereo, int blocks);
void readSoundSettings(int defaults);
void writeButtonLines(void);
void writeKeyLines(void);

/* The new keys, until the player takes them. The first ten lie in window.cpp */
extern int
    newWeaponKey, newFireKey, newLeftKey, newRightKey, newUpKey, newDownKey, newRollLeftKey, newRollRightKey,
    newThrottleUpKey, newThrottleDownKey, keysChanged;
int
    newKeyCloak, newKeyMissileLock, newKeyBeacon, newKeyHeadlight,
    newKeyNaviComp, newKeyNavChoose, newKeyMap, newKeyMapZoomIn, newKeyMapZoomOut, newKeyTransferWeapon,
    newKeyTransferShields, newKeyCrosshair, newKeyVulcanCannon, newKeyDispersionCannon, newKeySKL, newKeyRFL20,
    newKeyDOM, newKeyCruiseMissile, newKeyViperMissile, newKeyClusterMissile, newKeyMIRVMissile, newKeyGuidedMIRV,
    newKeyMine, newKeySelectPrevWeapon, newKeySelectNextWeapon, newKeyChangeViews, newKeyInstrument,
    newKeyMultiTalk, newKeyMultiTaunt1, newKeyMultiTaunt2, newKeyMultiTaunt3, newKeyMultiTaunt4, newKeyMultiTaunt5,
    newKeyMultiTaunt6, newKeyMultiTaunt7, newKeyEndGame, newKeyViewLeft, newKeyViewRight, newKeyViewForward,
    newKeyViewBack, newKeyCockpitLabel;
int newButtons[BUTTONS], chosenJoystick, newFunction, chosenKey, chosenButton, newKey;
char *keyFunctionNames[FUNCTIONS], *buttonNames[BUTTONS], *keyNames[128];
char keyFunctionText[2048], buttonNameText[228], keyNameText[2048];
char buttonLineText[BUTTONS][40], keyLineText[FUNCTIONS][40];
char missionText[1024], missionLine[80];
/* Nothing uses it. That it was here shows in 200 bytes between two of these variables that no code points to */
char unusedText6[200];
}

extern "C" unsigned char keyOrder[KEYS] = {
    30, 48, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 16, 19, 31, 20, 22, 17, 45, 21, 44, 9, 10, 11, 63, 64,
    65, 66, 67, 68, 87, 88, 39, 40, 41, 51, 53, 55, 12, 13, 57, 28, 29, 42, 54, 58, 69, 70, 71, 79, 72, 80, 73, 81,
    75, 76, 77, 2, 3, 4, 5, 6, 7, 8, 14, 59, 60, 61, 62, 56, 52, 46, 47, 74, 78, 1, 15, 25, 26, 27, 82, 83
};

extern "C" char *buttonLines[BUTTONS] = {
    buttonLineText[0], buttonLineText[1], buttonLineText[2], buttonLineText[3], buttonLineText[4],
    buttonLineText[5], buttonLineText[6], buttonLineText[7]
};

extern "C" char *keyLines[FUNCTIONS] = {
    keyLineText[0], keyLineText[1], keyLineText[2], keyLineText[3], keyLineText[4], keyLineText[5], keyLineText[6],
    keyLineText[7], keyLineText[8], keyLineText[9], keyLineText[10], keyLineText[11], keyLineText[12],
    keyLineText[13], keyLineText[14], keyLineText[15], keyLineText[16], keyLineText[17], keyLineText[18],
    keyLineText[19], keyLineText[20], keyLineText[21], keyLineText[22], keyLineText[23], keyLineText[24],
    keyLineText[25], keyLineText[26], keyLineText[27], keyLineText[28], keyLineText[29], keyLineText[30],
    keyLineText[31], keyLineText[32], keyLineText[33], keyLineText[34], keyLineText[35], keyLineText[36],
    keyLineText[37], keyLineText[38], keyLineText[39], keyLineText[40], keyLineText[41], keyLineText[42],
    keyLineText[43], keyLineText[44], keyLineText[45], keyLineText[46], keyLineText[47], keyLineText[48],
    keyLineText[49], keyLineText[50]
};

extern "C" int *newButtonKeys[BUTTONS] = {
    &newButtons[0], &newButtons[1], &newButtons[2], &newButtons[3], &newButtons[4], &newButtons[5], &newButtons[6],
    &newButtons[7]
};

extern "C" int *newKeys[FUNCTIONS] = {
    &newWeaponKey, &newFireKey, &newLeftKey, &newRightKey, &newUpKey, &newDownKey, &newRollLeftKey,
    &newRollRightKey, &newThrottleUpKey, &newThrottleDownKey, &newKeyCloak, &newKeyMissileLock, &newKeyBeacon,
    &newKeyHeadlight, &newKeyNaviComp, &newKeyNavChoose, &newKeyMap, &newKeyMapZoomIn, &newKeyMapZoomOut,
    &newKeyTransferWeapon, &newKeyTransferShields, &newKeyCrosshair, &newKeyVulcanCannon, &newKeyDispersionCannon,
    &newKeySKL, &newKeyRFL20, &newKeyDOM, &newKeyCruiseMissile, &newKeyViperMissile, &newKeyClusterMissile,
    &newKeyMIRVMissile, &newKeyGuidedMIRV, &newKeyMine, &newKeySelectPrevWeapon, &newKeySelectNextWeapon,
    &newKeyChangeViews, &newKeyInstrument, &newKeyMultiTalk, &newKeyMultiTaunt1, &newKeyMultiTaunt2,
    &newKeyMultiTaunt3, &newKeyMultiTaunt4, &newKeyMultiTaunt5, &newKeyMultiTaunt6, &newKeyMultiTaunt7,
    &newKeyEndGame, &newKeyViewLeft, &newKeyViewRight, &newKeyViewForward, &newKeyViewBack, &newKeyCockpitLabel
};

extern "C" char *bufferSizeNames[16] = {
    "1024", "1280", "1536", "1792", "2048", "2304", "2560", "2816",
    "3072", "3328", "3584", "3840", "4096", "4352", "4608", "4864"
};
extern "C" char *bufferCountNames[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
extern "C" char *zoneNames[] = { "25%", "50%", "75%", "100%" };

extern "C" void setDefaultKeys(void)
{
    newWeaponKey = 33;
    newFireKey = 57;
    newLeftKey = 75;
    newRightKey = 77;
    newUpKey = 72;
    newDownKey = 80;
    newRollLeftKey = 71;
    newRollRightKey = 73;
    newThrottleUpKey = 45;
    newThrottleDownKey = 44;
    newKeyCloak = 46;
    newKeyMissileLock = 47;
    newKeyBeacon = 48;
    newKeyHeadlight = 38;
    newKeyNaviComp = 49;
    newKeyNavChoose = 15;
    newKeyMap = 50;
    newKeyMapZoomIn = 26;
    newKeyMapZoomOut = 27;
    newKeyTransferWeapon = 51;
    newKeyTransferShields = 52;
    newKeyCrosshair = 20;
    newKeyVulcanCannon = 41;
    newKeyDispersionCannon = 2;
    newKeySKL = 3;
    newKeyRFL20 = 4;
    newKeyDOM = 5;
    newKeyCruiseMissile = 6;
    newKeyViperMissile = 7;
    newKeyClusterMissile = 8;
    newKeyMIRVMissile = 9;
    newKeyGuidedMIRV = 10;
    newKeyMine = 11;
    newKeySelectPrevWeapon = 12;
    newKeySelectNextWeapon = 13;
    newKeyChangeViews = 24;
    newKeyInstrument = 23;
    newKeyMultiTalk = 63;
    newKeyMultiTaunt1 = 64;
    newKeyMultiTaunt2 = 65;
    newKeyMultiTaunt3 = 66;
    newKeyMultiTaunt4 = 67;
    newKeyMultiTaunt5 = 87;
    newKeyMultiTaunt6 = 88;
    newKeyMultiTaunt7 = 68;
    newKeyEndGame = 1;
    newKeyViewLeft = 82;
    newKeyViewRight = 83;
    newKeyViewForward = 74;
    newKeyViewBack = 78;
    newKeyCockpitLabel = 53;
}

/* What the buttons do when the player chooses the joystick */
extern "C" void setDefaultButtons(int joystick, int *buttons)
{
    if (!joystick)
        return;
    buttons[0] = 1;
    buttons[1] = 0;
    buttons[2] = 10;
    buttons[3] = 11;
    buttons[4] = 33;
    buttons[5] = 34;
    buttons[6] = 20;
    buttons[7] = 19;
    switch (joystick) {
    case 1:
        buttons[0] = 1;
        if (joystickButtonCount <= 4) {
            buttons[1] = 0;
            buttons[2] = 8;
            buttons[3] = 9;
        } else {
            buttons[1] = 11;
            buttons[2] = 33;
            buttons[3] = 0;
            buttons[4] = 10;
            buttons[5] = 34;
            buttons[6] = 9;
            buttons[7] = 8;
        }
        break;
    case 2:
        buttons[0] = 1;
        buttons[1] = 0;
        buttons[2] = 8;
        buttons[3] = 9;
        break;
    case 3:
    case 4:
        if (joystickButtonCount <= 4) {
            buttons[0] = 1;
            buttons[1] = 0;
            buttons[2] = 33;
            buttons[3] = 34;
            return;
        }
        buttons[1] = 0;
        buttons[2] = 10;
        buttons[3] = 11;
        buttons[4] = 33;
        buttons[5] = 34;
        buttons[6] = 20;
        buttons[7] = 19;
        buttons[0] = 1;
    }
}

/* Divides a string of the resources into its lines */
extern "C" void readNames(UINT id, char *text, int size, int count, char **names)
{
    CString string;
    char *from;
    int i;

    string.LoadString(id);
    from = string.GetBuffer(size);
    memset(text, 0, size);
    memcpy(text, from, size);
    string.ReleaseBuffer();
    names[0] = strtok(text, "\n");
    for (i = 1; i < count; i++)
        names[i] = strtok(0, "\n");
}

extern "C" int changeSetting(int *setting, int newValue)
{
    int changed = *setting != newValue;

    *setting = newValue;
    return changed;
}

/* The work of one button */
extern "C" int CALLBACK changeButtonDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND list = GetDlgItem(dialog, 7203);
    int i, item;

    switch (message) {
    case WM_INITDIALOG:
        SetDlgItemText(dialog, 7202, buttonNames[chosenButton]);
        for (i = 0; i < FUNCTIONS; i++) {
            item = SendMessage(list, CB_ADDSTRING, 0, (LPARAM)keyFunctionNames[i]);
            SendMessage(list, CB_SETITEMDATA, item, i + 300);
        }
        newKey = 0;
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case 7204:
            newFunction = SendMessage(list, CB_GETCURSEL, 0, 0);
            answerGiven = 1;
            if (newFunction < 0)
                answerGiven = 0;
            EndDialog(dialog, 0);
            return 1;
        case IDCANCEL:
        case 7205:
            answerGiven = 0;
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

/* The key for one kind of work */
extern "C" int CALLBACK dialogChangeKeySetting(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND list = GetDlgItem(dialog, 7303);
    int i, item, found;

    switch (message) {
    case WM_INITDIALOG:
        SetDlgItemText(dialog, 7302, keyFunctionNames[chosenKey]);
        for (i = 0;; i++) {
            if (i >= KEYS)
                break;
            item = SendMessage(list, CB_ADDSTRING, 0, (LPARAM)keyNames[keyOrder[i]]);
            SendMessage(list, CB_SETITEMDATA, item, i + 300);
        }
        found = -1;
        for (i = 0; i < KEYS; i++)
            if (keyOrder[i] == newKey) {
                found = i;
                break;
            }
        if (found == -1)
            error("Bad key index");
        SendMessage(list, CB_SETCURSEL, found, 0);
        newKey = 0;
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case 7304:
            newKey = keyOrder[SendMessage(list, CB_GETCURSEL, 0, 0)];
        case IDCANCEL:
        case 7305:
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

/* Four dialogs that measure the joystick until a button is pressed. Nothing uses them: Windows' own panel does it */
extern "C" int CALLBACK centerDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        xcenter = joystickX;
        ycenter = joystickY;
        answerGiven = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return 1;
    }
    switch (message) {
    case WM_INITDIALOG:
        while (joystickButtons)
            readJoystick();
        answerGiven = 0;
        SetTimer(dialog, 1, 100, 0);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

extern "C" int CALLBACK rangeDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (xStickMin > joystickX)
        xStickMin = joystickX;
    if (joystickX > xStickMax)
        xStickMax = joystickX;
    if (joystickY < yStickMin)
        yStickMin = joystickY;
    if (joystickY > yStickMax)
        yStickMax = joystickY;
    if (joystickButtons) {
        answerGiven = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return 1;
    }
    switch (message) {
    case WM_INITDIALOG:
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        xStickMax = 0;
        yStickMax = 0;
        xStickMin = 65535;
        yStickMin = 65535;
        answerGiven = 0;
        SetTimer(dialog, 1, 100, 0);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

extern "C" int CALLBACK throttleMinDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        throttleMin = joystickThrottle;
        answerGiven = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return 1;
    }
    switch (message) {
    case WM_INITDIALOG:
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        answerGiven = 0;
        SetTimer(dialog, 1, 100, 0);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

extern "C" int CALLBACK throttleMaxDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        throttleMax = joystickThrottle;
        answerGiven = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return 1;
    }
    switch (message) {
    case WM_INITDIALOG:
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        answerGiven = 0;
        SetTimer(dialog, 1, 100, 0);
        return 1;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return 1;
        }
        break;
    }
    return 0;
}

extern "C" char *getKeyName(int key)
{
    return keyNames[key];
}

IMPLEMENT_DYNCREATE(CPageGame, CPropertyPage)

CPageGame::CPageGame() : CPropertyPage(12011)
{
}

CPageGame::~CPageGame()
{
}

void CPageGame::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
    DDX_Control(exchange, 6600, videos);
    DDX_Control(exchange, 6603, currentMission);
}

BEGIN_MESSAGE_MAP(CPageGame, CPropertyPage)
    ON_BN_CLICKED(6600, OnVideos)
END_MESSAGE_MAP()

IMPLEMENT_DYNCREATE(CPageGraphics, CPropertyPage)

CPageGraphics::CPageGraphics() : CPropertyPage(20201)
{
}

CPageGraphics::~CPageGraphics()
{
}

void CPageGraphics::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
    DDX_Control(exchange, 6714, hardwareAccelerator);
    DDX_Control(exchange, 6713, hand);
}

BEGIN_MESSAGE_MAP(CPageGraphics, CPropertyPage)
END_MESSAGE_MAP()

IMPLEMENT_DYNCREATE(CPageSound, CPropertyPage)

CPageSound::CPageSound() : CPropertyPage(20200)
{
    isOpen = 0;
}

CPageSound::~CPageSound()
{
}

void CPageSound::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
    DDX_Control(exchange, 6802, voiceOver);
    DDX_Control(exchange, 6803, formatText);
    DDX_Control(exchange, 6816, soundCard);
    DDX_Control(exchange, 6801, music);
    DDX_Control(exchange, 1142, frame);
    DDX_Control(exchange, 6815, reset);
    DDX_Control(exchange, 6812, soundCardText);
    DDX_Control(exchange, 6810, bufferSizeText);
    DDX_Control(exchange, 6808, bufferCountText);
    DDX_Control(exchange, 6814, test);
    DDX_Control(exchange, 6804, format);
    DDX_Control(exchange, 6809, bufferCount);
    DDX_Control(exchange, 6811, bufferSize);
    DDX_Control(exchange, 6807, advanced);
    DDX_Control(exchange, 6800, sound);
}

LRESULT CPageSound::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (isOpen) {
        CWnd *cd = GetDlgItem(6805), *synthesizer = GetDlgItem(6806);
        CButton *voice;

        if ((music.GetState() & 3) && soundBoardCount) {
            cd->EnableWindow(1);
            synthesizer->EnableWindow(1);
        } else {
            cd->EnableWindow(0);
            synthesizer->EnableWindow(0);
        }
        voice = (CButton *)GetDlgItem(6802);
        if ((sound.GetState() & 3) && soundBoardCount)
            voice->EnableWindow(1);
        else {
            voice->SetCheck(0);
            voice->EnableWindow(0);
        }
    }
    return CPropertyPage::WindowProc(message, wParam, lParam);
}

void CPageSound::OnDestroy()
{
    isOpen = 0;
    CPropertyPage::OnDestroy();
}

BEGIN_MESSAGE_MAP(CPageSound, CPropertyPage)
    ON_BN_CLICKED(6815, OnResetSound)
    ON_BN_CLICKED(6814, OnTest)
    ON_WM_DESTROY()
    ON_BN_CLICKED(6807, OnAdvanced)
END_MESSAGE_MAP()

IMPLEMENT_DYNCREATE(CPageControls, CPropertyPage)

CPageControls::CPageControls() : CPropertyPage(20102)
{
}

CPageControls::~CPageControls()
{
}

void CPageControls::DoDataExchange(CDataExchange *exchange)
{
    CPropertyPage::DoDataExchange(exchange);
    DDX_Control(exchange, 1167, nullZoneText);
    DDX_Control(exchange, 6907, nullZone);
    DDX_Control(exchange, 6906, useNullZone);
}

BEGIN_MESSAGE_MAP(CPageControls, CPropertyPage)
    ON_BN_CLICKED(6901, OnCalibrate)
    ON_CBN_EDITCHANGE(6900, OnChooseJoystick)
    ON_BN_CLICKED(6903, OnCustomizeJoystick)
    ON_BN_CLICKED(6902, OnCustomizeKeyboard)
END_MESSAGE_MAP()

IMPLEMENT_DYNAMIC(CTRIProperties, CPropertySheet)

CTRIProperties::CTRIProperties(UINT id, CWnd *parent, UINT page) : CPropertySheet(id, parent, page)
{
}

CTRIProperties::CTRIProperties(const char *title, CWnd *parent, UINT page) : CPropertySheet(title, parent, page)
{
}

CTRIProperties::~CTRIProperties()
{
}

BEGIN_MESSAGE_MAP(CTRIProperties, CPropertySheet)
    ON_WM_CONTEXTMENU()
    ON_COMMAND(12321, OnDefault)
    ON_COMMAND(IDOK, OnTake)
    ON_WM_HELPINFO()
END_MESSAGE_MAP()

/* The button that is "Apply" elsewhere puts the page's settings back to what they were at first */
void CTRIProperties::OnDefault()
{
    CPropertyPage *page = GetActivePage();

    if (page)
        page->OnApply();
}

void CTRIProperties::OnTake()
{
    CPropertyPage *page = GetActivePage();

    if (page) {
        page->OnOK();
        EndDialog(0);
    }
}

void CTRIProperties::OnContextMenu(CWnd *window, CPoint point)
{
    HWND handle;
    DWORD topics[4];

    window = WindowFromPoint(point);
    if (window) {
        handle = window->GetSafeHwnd();
        topics[0] = window->GetDlgCtrlID();
        topics[1] = window->GetDlgCtrlID();
        topics[2] = 0;
        topics[3] = 0;
        ::WinHelp(handle, helpFileName, HELP_WM_HELP, (DWORD)topics);
    }
}

BOOL CTRIProperties::OnHelpInfo(HELPINFO *info)
{
    DWORD topics[4];

    if (info->iContextType == HELPINFO_WINDOW) {
        topics[0] = info->iCtrlId;
        topics[1] = info->iCtrlId;
        topics[2] = 0;
        topics[3] = 0;
        ::WinHelp((HWND)info->hItemHandle, helpFileName, HELP_WM_HELP, (DWORD)topics);
        return 1;
    }
    return CPropertySheet::OnHelpInfo(info);
}

BOOL CTRIProperties::OnInitDialog()
{
    BOOL result = CPropertySheet::OnInitDialog();
    CWnd *apply = GetDlgItem(12321), *help;

    if (!apply)
        ::MessageBox(::window, "Could not set Apply to Default", programName, MB_ICONEXCLAMATION);
    else {
        apply->SetWindowText("&Default");
        apply->EnableWindow(1);
    }
    help = GetDlgItem(IDHELP);
    if (!help)
        ::MessageBox(::window, "Could not remove help button", programName, MB_ICONEXCLAMATION);
    else
        help->ShowWindow(SW_HIDE);
    SetWindowLong(m_hWnd, GWL_EXSTYLE, GetWindowLong(m_hWnd, GWL_EXSTYLE) | WS_EX_CONTEXTHELP);
    return result;
}

CJoystickDialog::CJoystickDialog(CWnd *parent) : CUIDialog(7110)
{
    strcpy(pictureName, "");
}

void CJoystickDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CJoystickDialog, CUIDialog)
    ON_BN_CLICKED(7102, OnDefaults)
    ON_BN_CLICKED(7101, OnChange)
    ON_BN_CLICKED(7103, OnOK)
    ON_BN_CLICKED(7104, OnCancel)
    ON_WM_TIMER()
END_MESSAGE_MAP()

CKeyDialog::CKeyDialog(CWnd *parent) : CUIDialog(7099)
{
    strcpy(pictureName, "");
}

void CKeyDialog::DoDataExchange(CDataExchange *exchange)
{
    CUIDialog::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CKeyDialog, CUIDialog)
    ON_BN_CLICKED(7002, OnDefaults)
    ON_BN_CLICKED(7001, OnChange)
    ON_BN_CLICKED(7003, OnOK)
    ON_BN_CLICKED(7004, OnCancel)
END_MESSAGE_MAP()

/* Shows the text of the mission that runs, too */
BOOL CPageGame::OnInitDialog()
{
    FILE *file;
    char *end;

    CPropertyPage::OnInitDialog();
    theGame->setChecked(this, 6600, cinemaFlag);
    theGame->setChecked(this, 6601, showDemoFlag);
    currentMission.LimitText(sizeof missionText - 1);
    if (!currentLevel.missionFile || !currentLevel.missionFile[0] || !levelRunning) {
        currentMission.SetWindowText("No current mission");
        return 1;
    }
    if (!strcmp(currentLevel.missionFile, "null.txt")) {
        currentMission.SetWindowText("No mission text");
        return 1;
    }
    file = openFile("data", currentLevel.missionFile, "rt");
    if (!file) {
        currentMission.SetWindowText("Mission file not found");
        return 1;
    }
    if (feof(file)) {
        currentMission.SetWindowText("No mission text");
        fclose(file);
        return 1;
    }
    fscanf(file, "%s\n", missionLine);
    fscanf(file, "%s\n", missionLine);
    missionText[0] = 0;
    while (fgets(missionLine, 75, file) && strlen(missionText) < sizeof missionText - sizeof missionLine + 1
        && missionLine[0] != '.') {
        end = strchr(missionLine, '\n');
        if (end) {
            *end++ = '\r';
            *end++ = '\n';
            *end = 0;
        }
        strcat(missionText, missionLine);
    }
    fclose(file);
    currentMission.SetWindowText(missionText);
    return 1;
}

void CPageGame::OnVideos()
{
}

/* Takes what the page shows. Returns if a setting has changed */
int CPageGame::takeSettings()
{
    int checked, changes = 0;

    checked = theGame->isChecked(this, 6600);
    if (changeSetting(&cinemaFlag, checked))
        changes++;
    checked = theGame->isChecked(this, 6601);
    if (changeSetting(&showDemoFlag, checked))
        changes++;
    return changes != 0;
}

BOOL CPageGame::OnKillActive()
{
    if (takeSettings())
        CancelToClose();
    return CPropertyPage::OnKillActive();
}

void CPageGame::OnOK()
{
    cinemaFlag = theGame->isChecked(this, 6600);
    showDemoFlag = theGame->isChecked(this, 6601);
    writeIni();
}

void CPageGame::OnCancel()
{
    CPropertyPage::OnCancel();
}

BOOL CPageGame::OnApply()
{
    theGame->setChecked(this, 6600, 1);
    theGame->setChecked(this, 6601, 1);
    return 0;
}

BOOL CPageGraphics::OnInitDialog()
{
    CComboBox *combo;

    CPropertyPage::OnInitDialog();
    combo = (CComboBox *)GetDlgItem(6707);
    combo->SetCurSel(airShadowFlag);
    combo = (CComboBox *)GetDlgItem(6701);
    combo->SetCurSel(perspectiveFlag);
    combo = (CComboBox *)GetDlgItem(6703);
    combo->SetCurSel(textureResolution);
    combo = (CComboBox *)GetDlgItem(6711);
    combo->SetCurSel(preferredDisplay);
    combo = (CComboBox *)GetDlgItem(6709);
    combo->SetCurSel(partsFlag);
    theGame->setChecked(this, 6712, skyTextureFlag);
    theGame->setChecked(this, 6713, cockpitHandFlag);
    if (preferredDisplay == 2 && usedDirect3D) {
        hardwareAccelerator.EnableWindow(1);
        hardwareAccelerator.SetCheck(useDirect3D);
    } else
        hardwareAccelerator.EnableWindow(0);
    oldTextures = textureResolution;
    oldShadows = airShadowFlag;
    oldDisplay = preferredDisplay;
    return 1;
}

BOOL CPageGraphics::OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info)
{
    CComboBox *display = (CComboBox *)GetDlgItem(6711);
    CButton *button = (CButton *)GetDlgItem(6714);

    if (display->GetCurSel() == 2 && usedDirect3D)
        button->EnableWindow(1);
    else {
        button->EnableWindow(0);
        button->SetCheck(0);
    }
    return CPropertyPage::OnCmdMsg(id, code, extra, info);
}

int CPageGraphics::takeSettings()
{
    int changes = 0;

    if (changeSetting(&skyTextureFlag, theGame->isChecked(this, 6712)))
        changes++;
    if (changeSetting(&cockpitHandFlag, theGame->isChecked(this, 6713)))
        changes++;
    if (changeSetting(&airShadowFlag, theGame->getComboItem(this, 6707)))
        changes++;
    if (changeSetting(&perspectiveFlag, theGame->getComboItem(this, 6701)))
        changes++;
    if (changeSetting(&textureResolution, theGame->getComboItem(this, 6703)))
        changes++;
    if (changeSetting(&preferredDisplay, theGame->getComboItem(this, 6711)))
        changes++;
    if (changeSetting(&partsFlag, theGame->getComboItem(this, 6709)))
        changes++;
    if (changeSetting(&useDirect3D, hardwareAccelerator.GetCheck()))
        changes++;
    if (textureResolution != oldTextures || airShadowFlag != oldShadows) {
        killTexture();
        initTexture();
        oldTextures = textureResolution;
        if (levelRunning)
            loadSky(currentLevel.files[4], currentLevel.files[5], currentLevel.skyHeight);
    }
    return changes != 0;
}

BOOL CPageGraphics::OnKillActive()
{
    if (takeSettings())
        CancelToClose();
    return CPropertyPage::OnKillActive();
}

void CPageGraphics::OnOK()
{
    takeSettings();
    writeIni();
    setViewZoom();
    redrawCockpit();
}

void CPageGraphics::OnCancel()
{
    CPropertyPage::OnCancel();
}

BOOL CPageGraphics::OnApply()
{
    CComboBox *combo;

    combo = (CComboBox *)GetDlgItem(6701);
    combo->SetCurSel(1);
    combo = (CComboBox *)GetDlgItem(6703);
    combo->SetCurSel(1);
    combo = (CComboBox *)GetDlgItem(6707);
    combo->SetCurSel(0);
    combo = (CComboBox *)GetDlgItem(6709);
    combo->SetCurSel(1);
    combo = (CComboBox *)GetDlgItem(6711);
    combo->SetCurSel(1);
    theGame->setChecked(this, 6712, 1);
    theGame->setChecked(this, 6713, 1);
    return 0;
}

BOOL CPageSound::OnInitDialog()
{
    CComboBox *combo;
    int i;

    CPropertyPage::OnInitDialog();
    enableAll();
    theGame->setChecked(this, 6800, soundFlag);
    theGame->setChecked(this, 6801, musicFlag);
    theGame->setChecked(this, 6802, commentaryFlag);
    theGame->setChecked(this, 6807, advancedSoundOptions);
    OnAdvanced();
    theGame->setChecked(this, 6805, redbookFlag);
    theGame->setChecked(this, 6806, redbookFlag == 0);
    combo = (CComboBox *)GetDlgItem(6804);
    combo->SetCurSel(stereoFlag);
    combo = (CComboBox *)GetDlgItem(6811);
    combo->EnableWindow(stereoBoard != 0);
    if (stereoFlag)
        blocks = 2;
    else
        blocks = 1;
    theGame->fillCombo(this, 6811, bufferSizeNames, 16, -1, (stereoBufferSize - 1024) / 256);
    theGame->fillCombo(this, 6809, bufferCountNames, 8, -1, waveBlocks - 1);
    oldSize = stereoBufferSize;
    oldBlocks = waveBlocks;
    isOpen = 1;
    soundCard.ResetContent();
    for (i = 0; i < soundBoardCount; i++)
        soundCard.AddString(soundBoardNames[i]);
    soundCard.SetCurSel(preferredSoundDevice);
    return 1;
}

/* Nothing on the page can be used without a sound board */
void CPageSound::enableAll()
{
    if (soundBoardCount) {
        formatText.EnableWindow(1);
        soundCard.EnableWindow(1);
        music.EnableWindow(1);
        frame.EnableWindow(1);
        reset.EnableWindow(1);
        soundCardText.EnableWindow(1);
        bufferSizeText.EnableWindow(1);
        bufferCountText.EnableWindow(1);
        test.EnableWindow(1);
        format.EnableWindow(1);
        bufferCount.EnableWindow(1);
        bufferSize.EnableWindow(1);
        advanced.EnableWindow(1);
        sound.EnableWindow(1);
        voiceOver.EnableWindow(1);
    } else {
        advancedSoundOptions = 0;
        formatText.EnableWindow(0);
        soundCard.EnableWindow(0);
        music.EnableWindow(0);
        frame.EnableWindow(0);
        reset.EnableWindow(0);
        soundCardText.EnableWindow(0);
        bufferSizeText.EnableWindow(0);
        bufferCountText.EnableWindow(0);
        test.EnableWindow(0);
        format.EnableWindow(0);
        bufferCount.EnableWindow(0);
        bufferSize.EnableWindow(0);
        advanced.EnableWindow(0);
        sound.EnableWindow(0);
        voiceOver.EnableWindow(0);
    }
}

void CPageSound::OnAdvanced()
{
    if (advanced.GetCheck() == 1) {
        test.ShowWindow(SW_SHOWNORMAL);
        bufferCountText.ShowWindow(SW_SHOWNORMAL);
        bufferSizeText.ShowWindow(SW_SHOWNORMAL);
        soundCardText.ShowWindow(SW_SHOWNORMAL);
        bufferSize.ShowWindow(SW_SHOWNORMAL);
        bufferCount.ShowWindow(SW_SHOWNORMAL);
        reset.ShowWindow(SW_SHOWNORMAL);
        frame.ShowWindow(SW_SHOWNORMAL);
        soundCard.ShowWindow(SW_SHOWNORMAL);
        test.EnableWindow(1);
        bufferCountText.EnableWindow(1);
        bufferSizeText.EnableWindow(1);
        soundCardText.EnableWindow(1);
        bufferSize.EnableWindow(1);
        bufferCount.EnableWindow(1);
        reset.EnableWindow(1);
        frame.EnableWindow(1);
        soundCard.EnableWindow(1);
    } else {
        test.ShowWindow(SW_HIDE);
        bufferCountText.ShowWindow(SW_HIDE);
        bufferSizeText.ShowWindow(SW_HIDE);
        soundCardText.ShowWindow(SW_HIDE);
        bufferSize.ShowWindow(SW_HIDE);
        bufferCount.ShowWindow(SW_HIDE);
        reset.ShowWindow(SW_HIDE);
        frame.ShowWindow(SW_HIDE);
        soundCard.ShowWindow(SW_HIDE);
        test.EnableWindow(0);
        bufferCountText.EnableWindow(0);
        bufferSizeText.EnableWindow(0);
        soundCardText.EnableWindow(0);
        bufferSize.EnableWindow(0);
        bufferCount.EnableWindow(0);
        reset.EnableWindow(0);
        frame.EnableWindow(0);
        soundCard.EnableWindow(0);
    }
}

int CPageSound::takeSettings()
{
    int changes = 0;

    if (changeSetting(&soundFlag, theGame->isChecked(this, 6800)))
        changes++;
    if (changeSetting(&musicFlag, theGame->isChecked(this, 6801)))
        changes++;
    if (changeSetting(&commentaryFlag, theGame->isChecked(this, 6802)))
        changes++;
    if (changeSetting(&redbookFlag, theGame->isChecked(this, 6805)))
        changes++;
    if (changeSetting(&advancedSoundOptions, theGame->isChecked(this, 6807)))
        changes++;
    soundVolume = 65536;
    musicVolume = 65536;
    if (changeSetting(&stereoFlag, theGame->getComboItem(this, 6804)))
        changes++;
    if (changeSetting(&preferredSoundDevice, theGame->getComboItem(this, 6816)))
        changes++;
    restartSound();
    if (soundFlag || musicFlag || commentaryFlag || redbookFlag)
        if (!levelRunning || frameTime) {
            if (levelRunning && (!redbookFlag || !playCdTrack(currentLevel.cdTrack))) {
                loadMod(currentLevel.files[8]);
                redbookFlag = 0;
            }
            theGame->playMusic();
        }
    return changes != 0;
}

BOOL CPageSound::OnKillActive()
{
    if (takeSettings())
        CancelToClose();
    takeBuffers();
    return CPropertyPage::OnKillActive();
}

void CPageSound::OnOK()
{
    takeSettings();
    takeBuffers();
    writeIni();
}

void CPageSound::OnCancel()
{
    setSoundBuffers(oldSize / 2, oldSize, oldBlocks);
    CPropertyPage::OnCancel();
}

void CPageSound::OnResetSound()
{
    CComboBox *combo;

    readSoundSettings(1);
    combo = (CComboBox *)GetDlgItem(6811);
    combo->SetCurSel((stereoBufferSize - 1024) / 256);
    combo = (CComboBox *)GetDlgItem(6809);
    combo->SetCurSel(waveBlocks - 1);
    setSoundBuffers(stereoBufferSize / 2, stereoBufferSize, waveBlocks);
}

void CPageSound::takeBuffers()
{
    int bytes = atoi(bufferSizeNames[theGame->getComboItem(this, 6811)]);

    blocks = theGame->getComboItem(this, 6809) + 1;
    setSoundBuffers(bytes / 2, bytes, blocks);
}

void CPageSound::OnTest()
{
    commentaryFlag = 1;
    soundFlag = 1;
    musicFlag = 1;
    takeBuffers();
    theGame->playMusic();
}

BOOL CPageSound::OnApply()
{
    CComboBox *combo;

    theGame->setChecked(this, 6800, 1);
    theGame->setChecked(this, 6801, 1);
    theGame->setChecked(this, 6802, 1);
    theGame->setChecked(this, 6805, redbookFlag);
    theGame->setChecked(this, 6806, redbookFlag == 0);
    combo = (CComboBox *)GetDlgItem(6804);
    combo->SetCurSel(1);
    if (advanced.GetCheck() == 1)
        OnReset();
    return 0;
}

BOOL CPageControls::OnInitDialog()
{
    CComboBox *joysticks;
    CWnd *button;

    CPropertyPage::OnInitDialog();
    oldJoystick = joystickActive;
    joystick = joystickActive;
    chosenJoystick = joystickActive;
    joysticks = (CComboBox *)GetDlgItem(6900);
    if (windowsVersion != 0x300 && !joyGetNumDevs()) {
        joystickActive = 0;
        joysticks->EnableWindow(0);
    }
    joysticks->SetCurSel(joystickActive);
    theGame->setChecked(this, 6904, autoLevel);
    theGame->setChecked(this, 6905, rudderActive);
    theGame->setChecked(this, 6906, useJoystickDeadZone);
    keysChanged = 0;
    if (useJoystickDeadZone)
        useNullZone.EnableWindow(1);
    else
        useNullZone.EnableWindow(0);
    nullZone.SetRange(0, 65536);
    nullZone.SetPos(joystickDeadZonePercent);
    nullZone.SetLineSize(8192);
    if (!joystickActive) {
        button = GetDlgItem(6903);
        button->EnableWindow(0);
    }
    button = GetDlgItem(6905);
    button->EnableWindow(hasRudder && joystickActive > 0);
    killStick();
    initStick();
    return 1;
}

int CPageControls::takeSettings()
{
    int chosen, changes = 0;

    chosen = theGame->getComboItem(this, 6900);
    if (changeSetting(&joystickActive, chosen))
        changes++;
    chosen = theGame->isChecked(this, 6904);
    if (changeSetting(&autoLevel, chosen))
        changes++;
    chosen = theGame->isChecked(this, 6905);
    if (changeSetting(&rudderActive, chosen))
        changes++;
    chosen = theGame->isChecked(this, 6906);
    if (changeSetting(&useJoystickDeadZone, chosen))
        changes++;
    joystickDeadZonePercent = nullZone.GetPos();
    if (windowsVersion >= 0x400) {
        killStick();
        initStick();
    }
    if (joystickActive >= 3 && throttleMin == throttleMax) {
        joystickActive = 2;
        MessageBox("Cannot detect throttle.  Turning throttle off. Try again and click Calibrate after selecting "
            "Joystick with Throttle.", programName, MB_ICONEXCLAMATION);
    }
    if (joystickActive && (xStickMin == xStickMax || yStickMax == yStickMin)) {
        joystickActive = 0;
        MessageBox("Cannot detect joystick, setting keyboard control. Try again and click Calibrate after "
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
    return changes != 0;
}

BOOL CPageControls::OnKillActive()
{
    if (takeSettings())
        CancelToClose();
    return CPropertyPage::OnKillActive();
}

void CPageControls::OnOK()
{
    takeSettings();
    writeIni();
}

void CPageControls::OnCancel()
{
    joystickActive = oldJoystick;
    CPropertyPage::OnCancel();
}

/* Only what goes with the chosen kind of joystick can be used */
void CPageControls::showChoice()
{
    CComboBox *joysticks = (CComboBox *)GetDlgItem(6900);
    CButton *button = (CButton *)GetDlgItem(6901);
    CWnd *customize = GetDlgItem(6903);
    int chosen;

    chosenJoystick = chosen = joysticks->GetCurSel();
    if (chosen > 0) {
        button->EnableWindow(1);
        customize->EnableWindow(1);
    } else {
        button->EnableWindow(0);
        customize->EnableWindow(0);
    }
    button = (CButton *)GetDlgItem(6905);
    if (!chosen)
        button->SetCheck(0);
    button->EnableWindow(hasRudder && chosen > 0);
    if (joystick != chosen) {
        setDefaultButtons(chosen, buttonFunction0);
        joystick = chosen;
    }
    if (chosen > 1)
        useNullZone.EnableWindow(1);
    else
        useNullZone.EnableWindow(0);
    if (useNullZone.GetCheck()) {
        nullZone.EnableWindow(1);
        nullZoneText.EnableWindow(1);
    } else {
        nullZone.EnableWindow(0);
        nullZoneText.EnableWindow(0);
    }
}

BOOL CPageControls::OnApply()
{
    CComboBox *combo;

    combo = (CComboBox *)GetDlgItem(6900);
    combo->SetCurSel(0);
    theGame->setChecked(this, 6904, 1);
    theGame->setChecked(this, 6905, rudderActive);
    theGame->setChecked(this, 6906, 0);
    showChoice();
    return 0;
}

BOOL CPageControls::OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info)
{
    showChoice();
    return CPropertyPage::OnCmdMsg(id, code, extra, info);
}

void CPageControls::OnCalibrate()
{
    CComboBox *joysticks = (CComboBox *)GetDlgItem(6900);
    CWnd *rudder;

    if (joysticks) {
        joystickActive = joysticks->GetCurSel();
        if (!showControlPanel()) {
            joystickActive = 0;
            joysticks->SetCurSel(0);
        }
    }
    rudder = GetDlgItem(6905);
    rudder->EnableWindow(hasRudder && joystickActive > 0);
}

void CPageControls::OnChooseJoystick()
{
    joystickActive = theGame->getComboItem(this, 6900);
}

void CPageControls::OnCustomizeJoystick()
{
    CString unused1, unused2;
    CJoystickDialog *dialog;

    readNames(2000, keyFunctionText, 2024, FUNCTIONS, keyFunctionNames);
    readNames(131, buttonNameText, 225, BUTTONS, buttonNames);
    dialog = new CJoystickDialog;
    dialog->DoModal();
    delete dialog;
    if (keysChanged)
        SetDlgItemText(IDCANCEL, "Close");
}

void CPageControls::OnCustomizeKeyboard()
{
    CString unused1, unused2;
    CKeyDialog *dialog;
    int i, used, length, answer;

    readNames(2000, keyFunctionText, sizeof keyFunctionText, FUNCTIONS, keyFunctionNames);
    used = 0;
    for (i = 1; i < 128; i++) {
        length = GetKeyNameText(i << 16, keyNameText + used, sizeof keyNameText - used);
        keyNames[i] = keyNameText + used;
        used += length + 1;
        if (used >= (int)sizeof keyNameText)
            error("Out of custom key space");
    }
    dialog = new CKeyDialog;
    answer = dialog->DoModal();
    delete dialog;
    if (keysChanged)
        SetDlgItemText(IDCANCEL, "Close");
}

/* Windows' own dialog for joysticks. Returns 0 if there is none */
int CPageControls::showControlPanel()
{
    HINSTANCE library;
    void (WINAPI *showJoyCPL)(HWND);

    if (windowsVersion >= 0x400 && (library = LoadLibrary("joy.cpl")) != 0
        && (showJoyCPL = (void (WINAPI *)(HWND))GetProcAddress(library, "ShowJoyCPL")) != 0) {
        showJoyCPL(0);
        killStick();
        initStick();
        SetFocus();
        return 1;
    }
    return 0;
}

void CJoystickDialog::OnDefaults()
{
    if (MessageBox("Restore these settings to their default values?", programName, MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
        setDefaultButtons(chosenJoystick, newButtons);
        writeButtonLines();
        theGame->initListBox(this, 7105, buttonLines, buttons, -1, 0);
    }
}

void CJoystickDialog::OnChange()
{
    CListBox *list = (CListBox *)GetDlgItem(7105);
    int chosen = list->GetCurSel();

    if (chosen >= 0 && buttons > chosen) {
        chosenButton = chosen;
        DialogBoxParam(instance, MAKEINTRESOURCE(7200), GetSafeHwnd(), (DLGPROC)changeButtonDialog, 0);
        if (answerGiven) {
            *newButtonKeys[chosen] = newFunction;
            writeButtonLines();
            list->DeleteString(chosen);
            list->InsertString(chosen, buttonLineText[chosen]);
            list->SetCurSel(chosen);
        }
    }
}

void CJoystickDialog::OnOK()
{
    int i, j, sameCount = 0;

    for (i = 0; i < BUTTONS - 1; i++)
        for (j = i + 1; j < BUTTONS; j++)
            if (newButtons[j] == newButtons[i])
                sameCount++;
    memcpy(buttonFunction0, newButtons, sizeof newButtons);
    KillTimer(JOYSTICK_TIMER);
    CUIDialog::OnOK();
}

void CJoystickDialog::OnCancel()
{
    KillTimer(JOYSTICK_TIMER);
    CUIDialog::OnCancel();
}

extern "C" void writeButtonLines(void)
{
    for (int i = 0; i < BUTTONS; i++)
        sprintf(buttonLineText[i], "%s : %s", buttonNames[i], keyFunctionNames[*newButtonKeys[i]]);
}

BOOL CJoystickDialog::OnInitDialog()
{
    CUIDialog::OnInitDialog();
    buttons = joystickButtonCount;
    memcpy(newButtons, buttonFunction0, sizeof newButtons);
    writeButtonLines();
    theGame->initListBox(this, 7105, buttonLines, buttons, -1, 0);
    SetTimer(JOYSTICK_TIMER, 100, 0);
    return 1;
}

/* A button of the joystick chooses its line */
void CJoystickDialog::OnTimer(UINT id)
{
    int chosen;

    if (id == JOYSTICK_TIMER) {
        readJoystick();
        switch (joystickButtons) {
        case 1:
            chosen = 0;
            break;
        case 2:
            chosen = 1;
            break;
        case 4:
            chosen = 2;
            break;
        case 8:
            chosen = 3;
            break;
        case 16:
            chosen = 4;
            break;
        case 32:
            chosen = 5;
            break;
        case 64:
            chosen = 6;
            break;
        case 128:
            chosen = 7;
            break;
        default:
            joystickButtons = 0;
            break;
        }
        if (joystickButtons)
            ((CListBox *)GetDlgItem(7105))->SetCurSel(chosen);
    }
    CUIDialog::OnTimer(id);
}

void CKeyDialog::OnDefaults()
{
    if (MessageBox("Restore these settings to their default values?", programName, MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
        GetDlgItem(7005);
        setDefaultKeys();
        writeKeyLines();
        theGame->initListBox(this, 7005, keyLines, FUNCTIONS, -1, 0);
    }
}

void CKeyDialog::OnChange()
{
    CListBox *list = (CListBox *)GetDlgItem(7005);
    int chosen = list->GetCurSel();

    if (chosen >= 0 && chosen < FUNCTIONS) {
        chosenKey = chosen;
        newKey = *newKeys[chosen];
        DialogBoxParam(instance, MAKEINTRESOURCE(7300), GetSafeHwnd(), (DLGPROC)dialogChangeKeySetting, 0);
        if (newKey) {
            *newKeys[chosen] = newKey;
            writeKeyLines();
            list->DeleteString(chosen);
            list->InsertString(chosen, keyLineText[chosen]);
            list->SetCurSel(chosen);
        }
    }
}

void CKeyDialog::OnCancel()
{
    CUIDialog::OnCancel();
}

void CKeyDialog::OnOK()
{
    int i, j, sameCount = 0;

    for (i = 0; i < FUNCTIONS - 1; i++)
        for (j = i + 1; j < FUNCTIONS; j++)
            if (*newKeys[j] == *newKeys[i])
                sameCount++;
    if (sameCount) {
        CString text;

        text.LoadString(50006);
        ::MessageBox(::window, text, programName, MB_ICONEXCLAMATION);
        return;
    }
    weaponKey = newWeaponKey;
    fireKey = newFireKey;
    leftKey = newLeftKey;
    rightKey = newRightKey;
    upKey = newUpKey;
    downKey = newDownKey;
    rollLeftKey = newRollLeftKey;
    rollRightKey = newRollRightKey;
    throttleUpKey = newThrottleUpKey;
    throttleDownKey = newThrottleDownKey;
    keyCloak = newKeyCloak;
    keyMissileLock = newKeyMissileLock;
    keyBeacon = newKeyBeacon;
    keyHeadlight = newKeyHeadlight;
    keyNaviComp = newKeyNaviComp;
    keyNavChoose = newKeyNavChoose;
    keyMap = newKeyMap;
    keyMapZoomIn = newKeyMapZoomIn;
    keyMapZoomOut = newKeyMapZoomOut;
    keyTransferWeapon = newKeyTransferWeapon;
    keyTransferShields = newKeyTransferShields;
    keyCrosshair = newKeyCrosshair;
    keyVulcanCannon = newKeyVulcanCannon;
    keyDispersionCannon = newKeyDispersionCannon;
    keySKL = newKeySKL;
    keyRFL20 = newKeyRFL20;
    keyDOM = newKeyDOM;
    keyCruiseMissile = newKeyCruiseMissile;
    keyViperMissile = newKeyViperMissile;
    keyClusterMissile = newKeyClusterMissile;
    keyMIRVMissile = newKeyMIRVMissile;
    keyGuidedMIRV = newKeyGuidedMIRV;
    keyMine = newKeyMine;
    keySelectPrevWeapon = newKeySelectPrevWeapon;
    keySelectNextWeapon = newKeySelectNextWeapon;
    keyChangeViews = newKeyChangeViews;
    keyInstrument = newKeyInstrument;
    keyMultiTalk = newKeyMultiTalk;
    keyMultiTaunt1 = newKeyMultiTaunt1;
    keyMultiTaunt2 = newKeyMultiTaunt2;
    keyMultiTaunt3 = newKeyMultiTaunt3;
    keyMultiTaunt4 = newKeyMultiTaunt4;
    keyMultiTaunt5 = newKeyMultiTaunt5;
    keyMultiTaunt6 = newKeyMultiTaunt6;
    keyMultiTaunt7 = newKeyMultiTaunt7;
    keyEndGame = newKeyEndGame;
    keyViewLeft = newKeyViewLeft;
    keyViewRight = newKeyViewRight;
    keyViewForward = newKeyViewForward;
    keyViewBack = newKeyViewBack;
    keyCockpitLabel = newKeyCockpitLabel;
    keysChanged = 1;
    CUIDialog::OnOK();
}

extern "C" void writeKeyLines(void)
{
    for (int i = 0;; i++) {
        if (i >= FUNCTIONS)
            break;
        sprintf(keyLineText[i], "%s : %s", keyFunctionNames[i], keyNames[*newKeys[i]]);
    }
}

BOOL CKeyDialog::OnInitDialog()
{
    CUIDialog::OnInitDialog();
    newWeaponKey = weaponKey;
    newFireKey = fireKey;
    newLeftKey = leftKey;
    newRightKey = rightKey;
    newUpKey = upKey;
    newDownKey = downKey;
    newRollLeftKey = rollLeftKey;
    newRollRightKey = rollRightKey;
    newThrottleUpKey = throttleUpKey;
    newThrottleDownKey = throttleDownKey;
    newKeyCloak = keyCloak;
    newKeyMissileLock = keyMissileLock;
    newKeyBeacon = keyBeacon;
    newKeyHeadlight = keyHeadlight;
    newKeyNaviComp = keyNaviComp;
    newKeyNavChoose = keyNavChoose;
    newKeyMap = keyMap;
    newKeyMapZoomIn = keyMapZoomIn;
    newKeyMapZoomOut = keyMapZoomOut;
    newKeyTransferWeapon = keyTransferWeapon;
    newKeyTransferShields = keyTransferShields;
    newKeyCrosshair = keyCrosshair;
    newKeyVulcanCannon = keyVulcanCannon;
    newKeyDispersionCannon = keyDispersionCannon;
    newKeySKL = keySKL;
    newKeyRFL20 = keyRFL20;
    newKeyDOM = keyDOM;
    newKeyCruiseMissile = keyCruiseMissile;
    newKeyViperMissile = keyViperMissile;
    newKeyClusterMissile = keyClusterMissile;
    newKeyMIRVMissile = keyMIRVMissile;
    newKeyGuidedMIRV = keyGuidedMIRV;
    newKeyMine = keyMine;
    newKeySelectPrevWeapon = keySelectPrevWeapon;
    newKeySelectNextWeapon = keySelectNextWeapon;
    newKeyChangeViews = keyChangeViews;
    newKeyInstrument = keyInstrument;
    newKeyMultiTalk = keyMultiTalk;
    newKeyMultiTaunt1 = keyMultiTaunt1;
    newKeyMultiTaunt2 = keyMultiTaunt2;
    newKeyMultiTaunt3 = keyMultiTaunt3;
    newKeyMultiTaunt4 = keyMultiTaunt4;
    newKeyMultiTaunt5 = keyMultiTaunt5;
    newKeyMultiTaunt6 = keyMultiTaunt6;
    newKeyMultiTaunt7 = keyMultiTaunt7;
    newKeyEndGame = keyEndGame;
    newKeyViewLeft = keyViewLeft;
    newKeyViewRight = keyViewRight;
    newKeyViewForward = keyViewForward;
    newKeyViewBack = keyViewBack;
    newKeyCockpitLabel = keyCockpitLabel;
    writeKeyLines();
    theGame->initListBox(this, 7005, keyLines, FUNCTIONS, -1, 0);
    return 1;
}
