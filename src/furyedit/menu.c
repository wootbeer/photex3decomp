/* The menu's commands and the dialogs of the editor. Fury3's options, saved games and pilots are left out; new are the dialogs that
   open, save and begin a level, and the ones that start Fury3 with other levels */
#include "win.h"
#include <windowsx.h>
#include <commdlg.h>
#include <io.h>
#include <string.h>
#include "game.h"
/* Two messages of Windows 95 */
#define EXPLORER_NOTIFY 0x4e
#define EXPLORER_READY (-601)
#define EXPLORER_STYLE 0x80000
#define HELP_STRATEGY 16000

extern HWND window;
extern HINSTANCE instance;
extern HMENU menu;
extern int answer;
extern int pressedKey;

/* What the help file calls its pages by */
enum { HELP_MORE = 18000, HELP_COLORS = 19000 };
/* The numbers of the dialogs and of what is in them */
enum { HELP_BUTTON = 1007, SKIP_CHECK = 1021, ITEM_LIST = 1013 };
enum { ABOUT_MAKERS_DIALOG = 153, MAKERS_BUTTON = 1019, OWNER_TEXT = 1064 };
enum { SAVE_DIALOG = 173, NO_BUTTON = 1068 };
enum { NEW_LEVEL_DIALOG = 174, FRACTAL_RADIO = 1069, COPY_RADIO, FLAT_RADIO };
enum { PLAY_DIALOG = 185, PODS_DIALOG, SPECIAL_BUTTON = 1071, CUSTOM_BUTTON, ORIGINAL_BUTTON };

static char unusedMenu0[256], saveDirectory[256], productOwner[256], productCompany[256], productId[256];
static char unusedMenu1[256], unusedMenu2[256], chosenFileName[256], oldFileName[256];
/* The room of something that the program no longer uses; it is of this file or of one of the next, up to level.c */
static char unusedMenu4[17016];
char dataDirectory[256];
unsigned char *groundHeights, *groundTextures;
char keyLines[10][40], buttonLines[4][40];
int oldBufferSize, oldWaveBlocks, oldTextureResolution, oldAirShadow;
int changedKey, newKey, changedButton, newButton, answer;
int newUpKey, newDownKey, newLeftKey, newRightKey, newFireKey, newWeaponKey, newThrotUp, newThrotDown, newRollLeftKey, newRollRightKey;
int newButtonFire, newButtonWeapon, newButtonThrottleUp, newButtonThrottleDown;

/* The commands of the menu */
enum { MENU_HELP = 32775, MENU_USE_HELP, MENU_QUICK_HELP, MENU_STRATEGY = 32779, MENU_MUTE = 32783, MENU_START, MENU_SAVE = 32786,
    MENU_BUILD_POD = 32791, MENU_OPEN, MENU_NEW, MENU_ALTITUDES = 32795, MENU_TEXTURES, MENU_TUNNELS = 32798, MENU_ENEMY_EDITOR = 32800,
    MENU_PLACE_ENEMIES, MENU_EDIT_ENEMIES, MENU_NAV_POINTS, MENU_PLACE_POWER_UPS, MENU_EDIT_POWER_UPS, MENU_FILE_MANAGER, MENU_ADD_ENEMY,
    MENU_NEXT_ENEMY, MENU_PREVIOUS_ENEMY, MENU_CLOSE, MENU_TUNNEL_SEGMENTS, MENU_COMPLEX_MODEL = 32813, MENU_SIMPLE_MODEL, MENU_ADD_TUNNEL,
    MENU_DELETE_TUNNEL, MENU_MOVE_TUNNEL, MENU_EDIT_TUNNEL, MENU_ADD_NAV, MENU_DELETE_NAV, MENU_INSERT_NAV, MENU_MOVE_NAV, MENU_SWITCH_NAV,
    MENU_NAV_MAP, MENU_PLAY, MENU_FULL_SCREEN = 40005, MENU_PAUSE = 40018, MENU_COPY = 57634, MENU_CUT, MENU_PASTE = 57637,
    MENU_UNDO = 57643, MENU_ABOUT = 57664, MENU_EXIT };
enum { ABOUT_DIALOG = 100, QUICK_HELP_DIALOG = 139, WORDS_DIALOG = 144, SCORES_DIALOG = 151, COLORS_DIALOG = 154 };
enum { WORDS_EDIT = 1022 };
/* What the title screen is asked to do, and what is done instead of it */
enum { ENDING = -1, NOTHING, NEW_LEVEL, OPEN_LEVEL, EDITING, USING_TOOL };

/* the keys in the order of the list to choose from */
unsigned char keyOrder[59] = { 30, 48, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, 16, 19, 31, 20, 22, 17, 45, 21, 44, 9, 10, 11, 63, 64, 65, 66, 67,
    68, 84, 85, 39, 40, 41, 51, 53, 55, 12, 13, 57, 28, 29, 42, 54, 58, 69, 70, 71, 79, 72, 80, 73, 81, 75, 76, 77 };
int menuChoice = ENDING, closeLevel = 0, idleLimit = 30 * 65536, idleTime = 0;
char *bufferSizes[16] = { "1024", "1280", "1536", "1792", "2048", "2304", "2560", "2816", "3072", "3328", "3584", "3840", "4096", "4352", "4608",
    "4864" };
char *bufferCounts[8] = { "1", "2", "3", "4", "5", "6", "7", "8" };
char *volumes[4] = { "25%", "50%", "75%", "100%" };
char *formats[3] = { "Mono", "Stereo", "Surround" };
char *shadowDetails[3] = { "None (faster)", "Low Detail", "High Detail (slower)" };
char *imageQualities[2] = { "Normal Quality (faster)", "High Quality (slower)" };
char *textureDetails[2] = { "Low Detail (faster)", "High Detail (slower)" };
char *debrisAmounts[3] = { "Off (faster)", "Normal", "Overkill (slower)" };
char *keyFunctions[10] = { "Nose Down", "Nose Up", "Left", "Right", "Fire", "Turbo Thrust", "Throttle Up", "Throttle Down", "Roll Left",
    "Roll Right" };
int *newKeys[10] = { &newUpKey, &newDownKey, &newLeftKey, &newRightKey, &newFireKey, &newWeaponKey, &newThrotUp, &newThrotDown, &newRollLeftKey,
    &newRollRightKey };
char *keyNames[86] = { "ESC", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "BACKSPACE", "TAB", "Q", "W", "E", "R", "T", "Y", "U", "I",
    "O", "P", "[", "]", "ENTER", "CTRL", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "`", "LEFT SHIFT", "\\", "Z", "X", "C", "V", "B",
    "N", "M", ",", ".", "/", "RIGHT SHIFT", "*", "ALT", "SPACEBAR", "CAPS LOCK", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10",
    "NUM LOCK", "SCROLL LOCK", "HOME", "UP ARROW", "PAGE UP", "-", "LEFT ARROW", "CENTER", "RIGHT ARROW", "+", "END", "DOWN ARROW", "PAGE DOWN",
    "INS", "DEL", "F11", "F12", 0 };
char *keyList[10] = { keyLines[0], keyLines[1], keyLines[2], keyLines[3], keyLines[4], keyLines[5], keyLines[6], keyLines[7], keyLines[8],
    keyLines[9] };
int settingsChanged = 0, unusedMenu3 = 4;
char *buttonFunctions[4] = { "Fire", "Turbo Thrust", "Throttle Up", "Throttle Down" };
int *newButtons[4] = { &newButtonFire, &newButtonWeapon, &newButtonThrottleUp, &newButtonThrottleDown };
char *buttonNames[9] = { "x", "Button 1", "Button 2", "x", "Button 3", "x", "x", "x", "Button 4" };
char *buttonList[4] = { buttonLines[0], buttonLines[1], buttonLines[2], buttonLines[3] };
char *controls[4] = { "Keyboard", "Gamepad", "Joystick", "Joystick with Throttle" };
char *difficulties[4] = { "Easy", "Normal", "Hard", "Furious" };
unsigned char *titlePicture = 0;
char openFileName[256], saveFileName[256];

/* The product's number, the owner and the company are hidden among other bytes by the setup program. Gives 0 if they are right */
int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id)
{
    unsigned char plain[152], *p;
    int ownerSum, j;
    unsigned char *q;
    int companyLength, ownerLength;
    unsigned char c;
    int i, companySum, sum;

    char filler[] = "LtRrBceHabCT AhlenN";

    if (!from || from[127] || !owner || !company || !id)
        return 1;
    plain[127] = 'k';
    i = 16;
    for (j = 127; j-- > 0;) {
        plain[j] = from[i];
        i = i + 17 & 127;
    }
    for (j = 126; j-- > 0;)
        plain[j + 1] ^= plain[j];
    ownerLength = (plain[2] << 4) + plain[1] - 1717;
    if (ownerLength == 0 || ownerLength > 52)
        return 5;
    companyLength = (plain[4] << 4) + plain[3] - 1717;
    if (companyLength == 0 || companyLength > 52)
        return 6;
    ownerSum = (plain[6] << 4) + plain[5] - 1717;
    companySum = (plain[8] << 4) + plain[7] - 1717;
    p = plain + 15;
    sum = 0;
    for (i = ownerLength; i-- > 0;) {
        c = *p++;
        *owner++ = c;
        if (c < ' ')
            return 7;
        sum += c;
    }
    sum &= 255;
    *owner = 0;
    if (sum != ownerSum)
        return 8;
    sum = 0;
    for (i = companyLength; i-- > 0;) {
        c = *p++;
        *company++ = c;
        if (c < ' ')
            return 9;
        sum += c;
    }
    sum &= 255;
    *company = 0;
    if (sum != companySum)
        return 10;
    q = filler;
    for (i = 112 - ownerLength - companyLength; i-- > 0;) {
        if (!*q)
            q = filler;
        if (*p++ != *q++)
            return 11;
    }
    lstrcpy(id, from + 128);
    return lstrlen(id) == 20 ? 0 : 12;
}

void readProductId(void)
{
    char name[256];
    HINSTANCE library;
    HRSRC place;
    HGLOBAL data;
    unsigned char *from;

    sprintf(name, "%s\\system\\fury3pid.dll", programDirectory);
    library = LoadLibrary(name);
    if (library > (HINSTANCE)32) {
        place = FindResource(library, MAKEINTRESOURCE(196), MAKEINTRESOURCE(106));
        if (place) {
            data = LoadResource(library, place);
            if (data) {
                from = LockResource(data);
                decodeProductId(from, productOwner, productCompany, productId);
            }
        }
        FreeLibrary(library);
    }
}

void clearControlKeys(void)
{
    keys[weaponKey] = 0;
    keys[fireKey] = 0;
    keys[leftKey] = 0;
    keys[rightKey] = 0;
    keys[upKey] = 0;
    keys[downKey] = 0;
    keys[throttleUpKey] = 0;
    keys[throttleDownKey] = 0;
    keys[rollLeftKey] = 0;
    keys[rollRightKey] = 0;
}

void centerDialog(HWND dialog)
{
    RECT screen, own, rest;
    HWND desktop;

    desktop = GetDesktopWindow();
    GetWindowRect(desktop, &screen);
    GetWindowRect(dialog, &own);
    CopyRect(&rest, &screen);
    OffsetRect(&own, -own.left, -own.top);
    OffsetRect(&rest, -rest.left, -rest.top);
    OffsetRect(&rest, -own.right, -own.bottom);
    SetWindowPos(dialog, 0, screen.left + rest.right / 2, screen.top + rest.bottom / 2, 0, 0, SWP_NOSIZE);
}

void stopDisplayDib(void)
{
    if (fullScreen)
        toggleFullScreenMode();
}

UINT CALLBACK fileDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        centerDialog(dialog);
        SetFocus((HWND)wParam);
        SendMessage((HWND)wParam, EM_SETSEL, 0, -1);
        if (oldFileName[0]) {
            SendMessage((HWND)wParam, EM_REPLACESEL, 0, (LPARAM)oldFileName);
            SendMessage((HWND)wParam, EM_SETSEL, 0, -1);
        }
    }
    return 0;
}

UINT CALLBACK explorerDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message != EXPLORER_NOTIFY)
        return 0;
    if (((NMHDR *)lParam)->code == EXPLORER_READY)
        centerDialog(((NMHDR *)lParam)->hwndFrom);
    return 1;
}

/* The directory of the last file becomes the one that the dialog starts in */
void getSavedFileName(OPENFILENAME *o)
{
    int i;
    char name[256], *file;

    file = o->lpstrFile;
    i = strlen(file);
    if (!i)
        return;
    while (i > 0) {
        if (file[i] == '\\')
            break;
        i--;
    }
    if (!i)
        return;
    strcpy(saveDirectory, file);
    strcpy(name, &file[i + 1]);
    saveDirectory[i] = 0;
    strcpy(file, name);
    o->lpstrInitialDir = saveDirectory;
    strcpy(chosenFileName, name);
}

void askOpenLevel(void)
{
    OPENFILENAME o;

    memset(&o, 0, sizeof(o));
    o.lStructSize = sizeof(o);
    o.hwndOwner = window;
    o.hInstance = instance;
    o.lpstrFilter = "Level Files (.LVL)\0*.lvl\0All Files (*.*)\0*.*\0";
    o.nFilterIndex = 1;
    o.lpstrFile = openFileName;
    o.nMaxFile = 256;
    sprintf(dataDirectory, "%s\\levels", programDirectory);
    o.lpstrInitialDir = dataDirectory;
    o.lpstrTitle = "Edit Fury Level";
    o.Flags = OFN_FILEMUSTEXIST | OFN_ENABLEHOOK | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    o.lpstrDefExt = "lvl";
    if (windowsVersion < 0x400)
        o.lpfnHook = fileDialogHook;
    else {
        o.lpfnHook = explorerDialogHook;
        o.Flags |= EXPLORER_STYLE;
    }
    strcpy(oldFileName, openFileName);
    getSavedFileName(&o);
    if (!GetOpenFileName(&o))
        openFileName[0] = 0;
}

BOOL CALLBACK saveChangesDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(dialog, IDOK);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        case NO_BUTTON:
            EndDialog(dialog, NO_BUTTON);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* Gives 1 for yes, 2 for cancel and 1068 for no */
int askSaveChanges(void)
{
    return DialogBox(instance, MAKEINTRESOURCE(SAVE_DIALOG), window, saveChangesDialog);
}

int askNewLevel(void)
{
    OPENFILENAME o;

    memset(&o, 0, sizeof(o));
    o.lStructSize = sizeof(o);
    o.hwndOwner = window;
    o.hInstance = instance;
    o.lpstrFilter = "Level Files (.LVL)\0*.lvl\0All Files (*.*)\0*.*\0";
    o.nFilterIndex = 1;
    o.lpstrFile = saveFileName;
    o.nMaxFile = 256;
    sprintf(dataDirectory, "%s\\levels", programDirectory);
    o.lpstrInitialDir = dataDirectory;
    o.lpstrTitle = "Save New Level";
    o.Flags = OFN_FILEMUSTEXIST | OFN_ENABLEHOOK | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;
    o.lpstrDefExt = "lvl";
    if (windowsVersion < 0x400)
        o.lpfnHook = fileDialogHook;
    else {
        o.lpfnHook = explorerDialogHook;
        o.Flags |= EXPLORER_STYLE;
    }
    getSavedFileName(&o);
    return GetSaveFileName(&o) ? 1 : 0;
}

/* Fury3 reads from pod.ini and mission.ini which pods and which missions there are: writes the ones chosen in the list */
void writeCustomPods(HWND list)
{
    FILE *pods, *missions, *from, *to;
    char name[32], line[256];
    int chosen[64], count, i;
    unsigned char c;

    strcpy(line, fury3Directory);
    strcat(line, "\\pod.ini");
    remove(line);
    pods = fopen(line, "wt");
    strcpy(line, fury3Directory);
    strcat(line, "\\mission.ini");
    remove(line);
    missions = fopen(line, "wt");
    if (pods && missions) {
        count = SendMessage(list, LB_GETSELITEMS, 64, (LPARAM)chosen);
        fprintf(pods, "%d\n", count + 2);
        fprintf(pods, "%s\n", ".\\system\\startup.pod");
        fprintf(pods, "%s\n", ".\\system\\fury3.pod");
        fprintf(missions, "%d\n", count);
        for (i = 0; i < count; i++) {
            char *end;

            SendMessage(list, LB_GETTEXT, chosen[i], (LPARAM)name);
            end = strchr(name, '.');
            if (end)
                *end = 0;
            strcpy(line, name);
            strcat(line, ".vox\n");
            fprintf(missions, line);
            strcpy(line, fury3Directory);
            strcat(line, "\\custom\\");
            strcat(line, name);
            strcat(line, ".pod\n");
            fprintf(pods, line);
            sprintf(line, "%s.vox", name);
            remove(line);
            to = fopen(line, "wt");
            sprintf(line, "custom\\%s.vox", name);
            from = fopen(line, "rt");
            if (to && from) {
                while (!feof(from)) {
                    c = getc(from);
                    putc(c, to);
                }
                fclose(to);
                fclose(from);
            }
        }
        fclose(missions);
        fclose(pods);
    } else
        MessageBox(window, "Unable to create .INI files before launch.", programName, MB_ICONEXCLAMATION);
}

BOOL CALLBACK selectPodsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND list;
    long find;
    struct _finddata_t file;

    list = GetDlgItem(dialog, ITEM_LIST);
    switch (message) {
    case WM_INITDIALOG:
        find = _findfirst("custom\\*.pod", &file);
        if (find != -1) {
            do
                SendMessage(list, LB_ADDSTRING, 0, (LPARAM)file.name);
            while (!_findnext(find, &file));
        }
        _findclose(find);
        centerDialog(dialog);
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            writeCustomPods(list);
            EndDialog(dialog, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int selectPods(void)
{
    return DialogBox(instance, MAKEINTRESOURCE(PODS_DIALOG), window, selectPodsDialog);
}

BOOL CALLBACK playFury3Dialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case SPECIAL_BUTTON:
            EndDialog(dialog, 1);
            return TRUE;
        case CUSTOM_BUTTON:
            EndDialog(dialog, 2);
            return TRUE;
        case ORIGINAL_BUTTON:
            EndDialog(dialog, 3);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* Starts Fury3 with the levels that come with the editor */
void playSpecialLevels(void)
{
    FILE *pods, *missions, *from, *to;
    char name[256];
    unsigned char c;

    remove("pod.ini");
    pods = fopen("pod.ini", "wt");
    remove("mission.ini");
    missions = fopen("mission.ini", "wt");
    if (pods && missions) {
        fprintf(pods, "%d\n", 2);
        fprintf(pods, "%s\n", ".\\system\\startup.pod");
        fprintf(pods, "%s\\furyse\\furyse.pod\n", fury3Directory);
        fprintf(missions, "%d\n", 1);
        fprintf(missions, "furyse.vox\n");
        fclose(pods);
        fclose(missions);
    }
    strcpy(name, "furyse.vox");
    remove(name);
    to = fopen(name, "wt");
    strcpy(name, "furyse\\furyse.vox");
    from = fopen(name, "rt");
    if (to && from) {
        while (!feof(from)) {
            c = getc(from);
            putc(c, to);
        }
        fclose(to);
        fclose(from);
    }
    strcpy(name, fury3Directory);
    strcat(name, "\\fury3.exe");
    WinExec(name, SW_SHOW);
}

/* Starts Fury3 with the pods that the user chooses */
void playCustomLevels(void)
{
    char name[256];

    if (selectPods()) {
        strcpy(name, fury3Directory);
        strcat(name, "\\fury3.exe");
        WinExec(name, SW_SHOW);
    }
}

/* Without the two lists Fury3 plays its own levels */
void playOriginalLevels(void)
{
    char name[256];

    strcpy(name, fury3Directory);
    strcat(name, "\\pod.ini");
    remove(name);
    strcpy(name, fury3Directory);
    strcat(name, "\\mission.ini");
    remove(name);
    strcpy(name, fury3Directory);
    strcat(name, "\\fury3.exe");
    WinExec(name, SW_SHOW);
}

void playFury3(void)
{
    switch (DialogBox(instance, MAKEINTRESOURCE(PLAY_DIALOG), window, playFury3Dialog)) {
    case 1:
        playSpecialLevels();
        break;
    case 2:
        playCustomLevels();
        break;
    case 3:
        playOriginalLevels();
        break;
    }
}

BOOL CALLBACK newLevelDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND fractalRadio, copyRadio, flatRadio;
    int terrain;

    fractalRadio = GetDlgItem(dialog, FRACTAL_RADIO);
    copyRadio = GetDlgItem(dialog, COPY_RADIO);
    flatRadio = GetDlgItem(dialog, FLAT_RADIO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        SendMessage(fractalRadio, BM_SETCHECK, 1, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            terrain = 0;
            if (SendMessage(fractalRadio, BM_GETCHECK, 0, 0) == 1)
                terrain = 1;
            if (SendMessage(copyRadio, BM_GETCHECK, 0, 0) == 1)
                terrain = 2;
            if (SendMessage(flatRadio, BM_GETCHECK, 0, 0) == 1)
                terrain = 3;
            EndDialog(dialog, terrain);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case FRACTAL_RADIO:
            SendMessage(fractalRadio, BM_SETCHECK, 1, 0);
            SendMessage(copyRadio, BM_SETCHECK, 0, 0);
            SendMessage(flatRadio, BM_SETCHECK, 0, 0);
            return TRUE;
        case COPY_RADIO:
            SendMessage(fractalRadio, BM_SETCHECK, 0, 0);
            SendMessage(copyRadio, BM_SETCHECK, 1, 0);
            SendMessage(flatRadio, BM_SETCHECK, 0, 0);
            return TRUE;
        case FLAT_RADIO:
            SendMessage(fractalRadio, BM_SETCHECK, 0, 0);
            SendMessage(copyRadio, BM_SETCHECK, 0, 0);
            SendMessage(flatRadio, BM_SETCHECK, 1, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* A new level gets its ground by chance, from another level, or flat */
void newLevel(void)
{
    char from[40], s[40];
    int terrain, altitude;

    terrain = DialogBox(instance, MAKEINTRESOURCE(NEW_LEVEL_DIALOG), window, newLevelDialog);
    if (!terrain)
        return;
    from[0] = 0;
    memset(groundHeights, 0, 65536);
    memset(groundTextures, 0, 65536);
    switch (terrain) {
    case 1:
        makeFractalGround(256, 256, 0, 0);
        break;
    case 2:
        askOpenLevel();
        strcpy(from, openFileName);
        break;
    case 3:
        editLine(s, 3, 0, 0, "Enter base altitude (0-255)");
        if (!strlen(s))
            return;
        altitude = atoi(s);
        if (altitude < 0 || altitude > 255) {
            MessageBox(window, "Value must be between 0 and 255.", programName, MB_ICONEXCLAMATION);
            return;
        }
        memset(groundHeights, (unsigned char)altitude, 65536);
        break;
    }
    if (!askNewLevel())
        return;
    strcpy(openFileName, saveFileName);
    createLevelFiles(saveFileName, 4);
    if (strlen(from))
        copyTerrain(from, saveFileName);
    menuChoice = EDITING;
    editLevel(saveFileName);
    menuChoice = NOTHING;
}

BOOL CALLBACK dialogQuickHelp(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        CheckDlgButton(dialog, SKIP_CHECK, showQuickHelpFlag);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            showQuickHelpFlag = IsDlgButtonChecked(dialog, SKIP_CHECK);
            break;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_MORE);
            return TRUE;
        case IDCANCEL:
            break;
        default:
            return FALSE;
        }
        EndDialog(dialog, 0);
        return TRUE;
    }
    return FALSE;
}

BOOL CALLBACK warningDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        CheckDlgButton(dialog, SKIP_CHECK, showColorWarningFlag);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            showColorWarningFlag = IsDlgButtonChecked(dialog, SKIP_CHECK);
            break;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_COLORS);
            return TRUE;
        case IDCANCEL:
            break;
        default:
            return FALSE;
        }
        EndDialog(dialog, 0);
        return TRUE;
    }
    return FALSE;
}

BOOL CALLBACK dialogTerminalReality(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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

BOOL CALLBACK dialogAbout(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char s[256];

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        sprintf(s, "%s\nProduct ID:%c%c%c%c%c-%c%c%c-%c%c%c%c%c%c%c-%c%c%c%c%c", productOwner, productId[0], productId[1], productId[2],
            productId[3], productId[4], productId[5], productId[6], productId[7], productId[8], productId[9], productId[10], productId[11],
            productId[12], productId[13], productId[14], productId[15], productId[16], productId[17], productId[18], productId[19]);
        SetDlgItemText(dialog, OWNER_TEXT, s);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case MAKERS_BUTTON:
            DialogBox(instance, MAKEINTRESOURCE(ABOUT_MAKERS_DIALOG), dialog, dialogTerminalReality);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK highScoresDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char s[256];

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        loadHighScoreList();
        sprintf(s, "Words of Wisdom from %s", highScores[0].call);
        SetDlgItemText(dialog, 1058, s);
        SetDlgItemText(dialog, 1025, wordsOfWisdom);
        SetDlgItemText(dialog, 1028, highScores[0].call);
        SetDlgItemText(dialog, 1037, highScores[1].call);
        SetDlgItemText(dialog, 1038, highScores[2].call);
        SetDlgItemText(dialog, 1039, highScores[3].call);
        SetDlgItemText(dialog, 1040, highScores[4].call);
        sprintf(s, "%d", highScores[0].air * 100);
        SetDlgItemText(dialog, 1029, s);
        sprintf(s, "%d", highScores[1].air * 100);
        SetDlgItemText(dialog, 1041, s);
        sprintf(s, "%d", highScores[2].air * 100);
        SetDlgItemText(dialog, 1042, s);
        sprintf(s, "%d", highScores[3].air * 100);
        SetDlgItemText(dialog, 1043, s);
        sprintf(s, "%d", highScores[4].air * 100);
        SetDlgItemText(dialog, 1044, s);
        sprintf(s, "%d", highScores[0].ground * 100);
        SetDlgItemText(dialog, 1030, s);
        sprintf(s, "%d", highScores[1].ground * 100);
        SetDlgItemText(dialog, 1045, s);
        sprintf(s, "%d", highScores[2].ground * 100);
        SetDlgItemText(dialog, 1046, s);
        sprintf(s, "%d", highScores[3].ground * 100);
        SetDlgItemText(dialog, 1047, s);
        sprintf(s, "%d", highScores[4].ground * 100);
        SetDlgItemText(dialog, 1048, s);
        sprintf(s, "%d", -highScores[0].green * 100);
        SetDlgItemText(dialog, 1031, s);
        sprintf(s, "%d", -highScores[1].green * 100);
        SetDlgItemText(dialog, 1049, s);
        sprintf(s, "%d", -highScores[2].green * 100);
        SetDlgItemText(dialog, 1050, s);
        sprintf(s, "%d", -highScores[3].green * 100);
        SetDlgItemText(dialog, 1051, s);
        sprintf(s, "%d", -highScores[4].green * 100);
        SetDlgItemText(dialog, 1052, s);
        sprintf(s, "%d", highScores[0].score * 100);
        SetDlgItemText(dialog, 1032, s);
        sprintf(s, "%d", highScores[1].score * 100);
        SetDlgItemText(dialog, 1053, s);
        sprintf(s, "%d", highScores[2].score * 100);
        SetDlgItemText(dialog, 1054, s);
        sprintf(s, "%d", highScores[3].score * 100);
        SetDlgItemText(dialog, 1055, s);
        sprintf(s, "%d", highScores[4].score * 100);
        SetDlgItemText(dialog, 1056, s);
        sprintf(s, "%d", (totalAir + airKills + totalGround + groundKills - totalGreen - greenKills) * 100);
        SetDlgItemText(dialog, 1061, s);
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

/* What can be chosen now */
void updateMenu(void)
{
    switch (menuChoice) {
    default:
        EnableMenuItem(menu, MENU_NEW, MF_ENABLED);
        EnableMenuItem(menu, MENU_OPEN, MF_ENABLED);
        EnableMenuItem(menu, MENU_CLOSE, MF_GRAYED);
        EnableMenuItem(menu, MENU_BUILD_POD, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLAY, MF_ENABLED);
        EnableMenuItem(menu, MENU_FILE_MANAGER, MF_ENABLED);
        EnableMenuItem(menu, MENU_EXIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_UNDO, MF_GRAYED);
        EnableMenuItem(menu, MENU_CUT, MF_GRAYED);
        EnableMenuItem(menu, MENU_COPY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PASTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_ALTITUDES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TEXTURES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNELS, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_POINTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_NEXT_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PREVIOUS_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_COMPLEX_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_SIMPLE_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_INSERT_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_SWITCH_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_MAP, MF_GRAYED);
        break;
    case ENDING:
        EnableMenuItem(menu, MENU_NEW, MF_GRAYED);
        EnableMenuItem(menu, MENU_OPEN, MF_GRAYED);
        EnableMenuItem(menu, MENU_CLOSE, MF_GRAYED);
        EnableMenuItem(menu, MENU_BUILD_POD, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLAY, MF_GRAYED);
        EnableMenuItem(menu, MENU_FILE_MANAGER, MF_GRAYED);
        EnableMenuItem(menu, MENU_EXIT, MF_GRAYED);
        EnableMenuItem(menu, MENU_UNDO, MF_GRAYED);
        EnableMenuItem(menu, MENU_CUT, MF_GRAYED);
        EnableMenuItem(menu, MENU_COPY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PASTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_ALTITUDES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TEXTURES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNELS, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_POINTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_NEXT_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PREVIOUS_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_COMPLEX_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_SIMPLE_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_INSERT_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_SWITCH_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_MAP, MF_GRAYED);
        break;
    case NOTHING:
        EnableMenuItem(menu, MENU_NEW, MF_ENABLED);
        EnableMenuItem(menu, MENU_OPEN, MF_ENABLED);
        EnableMenuItem(menu, MENU_CLOSE, MF_GRAYED);
        EnableMenuItem(menu, MENU_BUILD_POD, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLAY, MF_ENABLED);
        EnableMenuItem(menu, MENU_FILE_MANAGER, MF_ENABLED);
        EnableMenuItem(menu, MENU_EXIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_UNDO, MF_GRAYED);
        EnableMenuItem(menu, MENU_CUT, MF_GRAYED);
        EnableMenuItem(menu, MENU_COPY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PASTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_ALTITUDES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TEXTURES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNELS, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_POINTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_NEXT_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PREVIOUS_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_COMPLEX_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_SIMPLE_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_INSERT_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_SWITCH_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_MAP, MF_GRAYED);
        break;
    case EDITING:
        EnableMenuItem(menu, MENU_NEW, MF_GRAYED);
        EnableMenuItem(menu, MENU_OPEN, MF_GRAYED);
        EnableMenuItem(menu, MENU_CLOSE, MF_ENABLED);
        EnableMenuItem(menu, MENU_BUILD_POD, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLAY, MF_GRAYED);
        EnableMenuItem(menu, MENU_FILE_MANAGER, MF_GRAYED);
        EnableMenuItem(menu, MENU_EXIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_UNDO, MF_GRAYED);
        EnableMenuItem(menu, MENU_CUT, MF_GRAYED);
        EnableMenuItem(menu, MENU_COPY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PASTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_ALTITUDES, inTunnel == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TEXTURES, inTunnel == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TUNNELS, inTunnel == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, inTunnel == 1 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_ENABLED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_ENABLED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_ENABLED);
        EnableMenuItem(menu, MENU_NAV_POINTS, inTunnel == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_ADD_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_NEXT_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PREVIOUS_ENEMY, MF_GRAYED);
        EnableMenuItem(menu, MENU_COMPLEX_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_SIMPLE_MODEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_TUNNEL, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_INSERT_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_SWITCH_NAV, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_MAP, MF_GRAYED);
        break;
    case USING_TOOL:
        EnableMenuItem(menu, MENU_NEW, MF_GRAYED);
        EnableMenuItem(menu, MENU_OPEN, MF_GRAYED);
        EnableMenuItem(menu, MENU_CLOSE, MF_GRAYED);
        EnableMenuItem(menu, MENU_BUILD_POD, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLAY, MF_GRAYED);
        EnableMenuItem(menu, MENU_FILE_MANAGER, MF_GRAYED);
        EnableMenuItem(menu, MENU_EXIT, MF_ENABLED);
        EnableMenuItem(menu, MENU_UNDO, MF_GRAYED);
        EnableMenuItem(menu, MENU_CUT, MF_GRAYED);
        EnableMenuItem(menu, MENU_COPY, MF_GRAYED);
        EnableMenuItem(menu, MENU_PASTE, MF_GRAYED);
        EnableMenuItem(menu, MENU_ALTITUDES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TEXTURES, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNELS, MF_GRAYED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_POINTS, MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_ENEMY, toolMenu == 6 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_NEXT_ENEMY, toolMenu == 6 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_PREVIOUS_ENEMY, toolMenu == 6 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_COMPLEX_MODEL, toolMenu == 6 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_SIMPLE_MODEL, toolMenu == 6 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_TUNNEL, toolMenu == 4 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_TUNNEL, toolMenu == 4 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_TUNNEL, toolMenu == 4 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_EDIT_TUNNEL, toolMenu == 4 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_ADD_NAV, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_DELETE_NAV, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_INSERT_NAV, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_MOVE_NAV, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_SWITCH_NAV, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_NAV_MAP, toolMenu == 11 ? MF_ENABLED : MF_GRAYED);
        break;
    }
}

void showQuickHelp(void)
{
    if (fullScreen)
        toggleFullScreenMode();
    DialogBox(instance, MAKEINTRESOURCE(QUICK_HELP_DIALOG), window, dialogQuickHelp);
}

void showColorWarning(void)
{
    if (fullScreen)
        toggleFullScreenMode();
    DialogBox(instance, MAKEINTRESOURCE(COLORS_DIALOG), window, warningDialog);
}

/* Does what a line of the menu says. The tools are told by toolCommand, or by the key that does the same */
long AppCommand(HWND owner, UINT message, WPARAM wParam, LPARAM lParam)
{
    int command;

    idleTime = 0;
    command = LOWORD(wParam);
    if (command != MENU_FULL_SCREEN && command != MENU_PAUSE && command != MENU_START && command != MENU_SAVE && command != MENU_MUTE)
        stopDisplayDib();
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
    case MENU_BUILD_POD:
        buildCustomPod();
        break;
    case MENU_OPEN:
        menuChoice = OPEN_LEVEL;
        break;
    case MENU_NEW:
        menuChoice = NEW_LEVEL;
        break;
    case MENU_ALTITUDES:
        toolCommand = 1;
        pressedKey = ' ';
        break;
    case MENU_TEXTURES:
        toolCommand = 2;
        pressedKey = ' ';
        break;
    case MENU_TUNNELS:
        toolCommand = 4;
        pressedKey = ' ';
        break;
    case MENU_ENEMY_EDITOR:
        toolCommand = 6;
        pressedKey = ' ';
        break;
    case MENU_PLACE_ENEMIES:
        toolCommand = 7;
        pressedKey = ' ';
        break;
    case MENU_EDIT_ENEMIES:
        toolCommand = 8;
        pressedKey = ' ';
        break;
    case MENU_NAV_POINTS:
        toolCommand = 11;
        pressedKey = ' ';
        break;
    case MENU_PLACE_POWER_UPS:
        toolCommand = 10;
        pressedKey = ' ';
        break;
    case MENU_EDIT_POWER_UPS:
        toolCommand = 9;
        pressedKey = ' ';
        break;
    case MENU_FILE_MANAGER:
        fileManager();
        break;
    case MENU_ADD_ENEMY:
        toolCommand = 100;
        break;
    case MENU_NEXT_ENEMY:
        toolCommand = 101;
        break;
    case MENU_PREVIOUS_ENEMY:
        toolCommand = 102;
        break;
    case MENU_CLOSE:
        closeLevel = 1;
        break;
    case MENU_TUNNEL_SEGMENTS:
        toolCommand = 5;
        pressedKey = ' ';
        break;
    case MENU_COMPLEX_MODEL:
        toolCommand = 103;
        break;
    case MENU_SIMPLE_MODEL:
        toolCommand = 104;
        break;
    case MENU_ADD_TUNNEL:
        pressedKey = '1';
        break;
    case MENU_DELETE_TUNNEL:
        pressedKey = '2';
        break;
    case MENU_MOVE_TUNNEL:
        pressedKey = '3';
        break;
    case MENU_EDIT_TUNNEL:
        pressedKey = '4';
        break;
    case MENU_ADD_NAV:
        pressedKey = '1';
        break;
    case MENU_DELETE_NAV:
        pressedKey = '2';
        break;
    case MENU_INSERT_NAV:
        pressedKey = '4';
        break;
    case MENU_MOVE_NAV:
        pressedKey = '3';
        break;
    case MENU_SWITCH_NAV:
        pressedKey = '6';
        break;
    case MENU_NAV_MAP:
        pressedKey = 'V';
        break;
    case MENU_PLAY:
        playFury3();
        break;
    case MENU_ABOUT:
        DialogBox(instance, MAKEINTRESOURCE(ABOUT_DIALOG), owner, dialogAbout);
        break;
    case MENU_EXIT:
        PostMessage(owner, WM_CLOSE, 0, 0);
        break;
    }
    clearControlKeys();
    return 0;
}

BOOL CALLBACK dialogWordsOfWisdom(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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

void getWordsOfWisdom(void)
{
    stopDisplayDib();
    DialogBox(instance, MAKEINTRESOURCE(WORDS_DIALOG), window, dialogWordsOfWisdom);
    if (!strlen(wordsOfWisdom))
        strcpy(wordsOfWisdom, "Fury3 Rules!");
    saveHighScoreList();
}

void showHighScores(void)
{
    stopDisplayDib();
    DialogBox(instance, MAKEINTRESOURCE(SCORES_DIALOG), window, highScoresDialog);
}

void checkColorWarning(void)
{
    if (!showColorWarningFlag && manyColors)
        showColorWarning();
    if (!manyColors)
        showColorWarningFlag = 0;
}

void loadMenuBackground(void)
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
    showPicture("fztitle.raw");
    loadPalette("vga.act");
    setPalette();
    memcpy(titlePicture, frameBuffer, 64000);
    flipFrame();
}

void freeMenuBackground(void)
{
    if (titlePicture) {
        free(titlePicture);
        titlePicture = 0;
    }
}

void playMenuMusic(void)
{
    endBusy();
}

void playNextDemo(void)
{
}

/* The title screen, until the program ends */
void playMenu(void)
{
    int now, last;
    unsigned time;

    time = 0;
    menuChoice = NOTHING;
    loadMenuBackground();
    playMenuMusic();
    showQuickHelpFlag = 0;
    last = getTime();
    while (!quitFlag) {
        time += frameTime;
        if (time > 65536) {
            if (titlePicture)
                memcpy(frameBuffer, titlePicture, 64000);
            time = 0;
            flipFrame();
        }
        waitIdle();
        now = getTime();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (keys[44]) {
            freeMenuBackground();
            keys[44] = 0;
            benchmark();
            loadMenuBackground();
        }
        if (keys[48]) {
            freeMenuBackground();
            keys[48] = 0;
            filmMenu();
            loadMenuBackground();
        }
        if (keyWaiting()) {
            idleTime = 0;
            waitNoKey();
        }
        switch (menuChoice) {
        case NEW_LEVEL:
            waitNoKey();
            freeMenuBackground();
            newLevel();
            menuChoice = NOTHING;
            loadMenuBackground();
            waitNoKey();
            break;
        case OPEN_LEVEL:
            waitNoKey();
            freeMenuBackground();
            askOpenLevel();
            if (strlen(openFileName)) {
                menuChoice = EDITING;
                editLevel();
            }
            menuChoice = NOTHING;
            loadMenuBackground();
            waitNoKey();
            break;
        }
        if (windowChanged) {
            windowChanged = 0;
            idleTime = 0;
            last = getTime();
            frameTime = 0;
        }
        idleTime += frameTime;
        if (idleTime > idleLimit) {
            idleTime = 0;
            if (showDemoFlag) {
                freeMenuBackground();
                stopMusic();
                playNextDemo();
                loadMenuBackground();
                playMenuMusic();
                waitNoKey();
            }
        }
    }
}
