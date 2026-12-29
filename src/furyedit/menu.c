/* The menu's commands and the dialogs of the editor. Fury3's options, saved games and pilots are left out; new are the dialogs that
   open, save and begin a level, and the ones that start Fury3 with other levels */
#include "win.h"
#include <windowsx.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <io.h>
#include <string.h>
#include "game.h"
/* Two messages of Windows 95 */
#define EXPLORER_NOTIFY 0x4e
#define EXPLORER_READY (-601)
#define EXPLORER_STYLE 0x80000
/* The page of the help file on the registration, and on the strategy */
#define HELP_REGISTRATION 900
#define HELP_STRATEGY 16000

extern HWND window;
extern HINSTANCE instance;
extern HMENU menu;
extern int answer;
extern int pressedKey;

/* What the help file calls its pages by */
enum { HELP_PILOT = 900, HELP_GAME = 2000, HELP_GRAPHICS = 3000, HELP_SOUND = 4000, HELP_ADVANCED_SOUND = 5000, HELP_CONTROL = 7000,
    HELP_JOYSTICK = 8000, HELP_KEYBOARD = 9000, HELP_CHANGE_BUTTON = 12000, HELP_CHANGE_KEY = 13000, HELP_MORE = 18000,
    HELP_COLORS = 19000 };
/* The numbers of the dialogs and of what is in them */
enum { DEFAULT_BUTTON = 1015, HELP_BUTTON = 1007, CHANGE_BUTTON = 3, SKIP_CHECK = 1021, FUNCTION_TEXT = 1016, SETTING_LIST = 1013,
    ITEM_LIST = 1013 };
enum { ABOUT_MAKERS_DIALOG = 153, MAKERS_BUTTON = 1019, OWNER_TEXT = 1064 };
enum { ADVANCED_SOUND_DIALOG = 136, SIZE_COMBO = 1017, COUNT_COMBO = 1018, BOARD_TEXT = 1020, TEST_BUTTON = 1019, STANDARD_BUTTON = 1062,
    JOHN_COTE_BUTTON = 1063 };
enum { SOUND_CHECK = 1000, SOUND_COMBO, MUSIC_CHECK, MUSIC_COMBO, FORMAT_COMBO = 1005, ADVANCED_BUTTON = 1019 };
enum { VIDEO_CHECK = 1001, BRIEFING_CHECK, DEMO_CHECK };
enum { QUALITY_COMBO = 1006, SHADOW_COMBO = 1008, TEXTURE_COMBO, SKY_CHECK, DEBRIS_COMBO = 1017 };
enum { KEY_DIALOG = 134, BUTTON_DIALOG = 135, KEY_COMBO = 1017 };
enum { CENTER_DIALOG = 147, EXTREMES_DIALOG, MIN_THROTTLE_DIALOG, MAX_THROTTLE_DIALOG };
enum { KEYBOARD_DIALOG = 105, JOYSTICK_DIALOG, KEYBOARD_BUTTON = 1008, JOYSTICK_BUTTON, CALIBRATE_BUTTON, CONTROL_COMBO = 1012,
    LEVEL_CHECK = 1059 };
enum { SAVE_DIALOG = 173, NO_BUTTON = 1068 };
enum { NEW_LEVEL_DIALOG = 174, FRACTAL_RADIO = 1069, COPY_RADIO, FLAT_RADIO };
enum { PLAY_DIALOG = 185, PODS_DIALOG, SPECIAL_BUTTON = 1071, CUSTOM_BUTTON, ORIGINAL_BUTTON };

static char unusedMenu0[256], saveDirectory[256], productOwner[256], productCompany[256], productId[256];
static char unusedMenu1[256], unusedMenu2[256], chosenFileName[256], oldFileName[256];
/* The room of something that the program no longer uses; it is of this file or of one of the next, up to level.c */
static char unusedMenu4[17000];
char dataDirectory[256];
unsigned char *groundHeights, *groundTextures;
char keyLines[10][40], buttonLines[4][40];
int oldBufferSize, oldWaveBlocks;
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
enum { ABOUT_DIALOG = 100, SOUND_DIALOG, GAME_DIALOG, GRAPHICS_DIALOG, CONTROL_DIALOG, QUICK_HELP_DIALOG = 139, PILOT_DIALOG = 141,
    END_DIALOG = 143, WORDS_DIALOG, MISSION_DIALOG, RETRY_DIALOG, SCORES_DIALOG = 151, PAUSE_DIALOG, COLORS_DIALOG = 154 };
enum { MISSION_COMBO = 1017, DIFFICULTY_COMBO = 1017, WORDS_EDIT = 1022, CALL_SIGN_EDIT };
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
char **choiceList;
int choiceCount, chosenMission;

/* The product's number, the owner and the company are hidden among other bytes by the setup program. Gives 0 if they are right */
int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id)
{
    unsigned char plain[152], *at;
    int ownerSum, j;
    unsigned char *q;
    int companyLength, ownerLength;
    unsigned char byte;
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
    at = plain + 15;
    sum = 0;
    for (i = ownerLength; i-- > 0;) {
        byte = *at++;
        *owner++ = byte;
        if (byte < ' ')
            return 7;
        sum += byte;
    }
    sum &= 255;
    *owner = 0;
    if (sum != ownerSum)
        return 8;
    sum = 0;
    for (i = companyLength; i-- > 0;) {
        byte = *at++;
        *company++ = byte;
        if (byte < ' ')
            return 9;
        sum += byte;
    }
    sum &= 255;
    *company = 0;
    if (sum != companySum)
        return 10;
    q = filler;
    for (i = 112 - ownerLength - companyLength; i-- > 0;) {
        if (!*q)
            q = filler;
        if (*at++ != *q++)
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
    HGLOBAL resource;
    unsigned char *from;

    sprintf(name, "%s\\system\\fury3pid.dll", programDirectory);
    library = LoadLibrary(name);
    if (library > (HINSTANCE)32) {
        place = FindResource(library, MAKEINTRESOURCE(196), MAKEINTRESOURCE(106));
        if (place) {
            resource = LoadResource(library, place);
            if (resource) {
                from = LockResource(resource);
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

void setComboBox(HWND combo, int choice)
{
    SendMessage(combo, CB_SETCURSEL, choice, 0);
}

void fillCombo(HWND combo, int chosen, int count, char *items[], int firstData)
{
    int i, place;

    for (i = 0; i < count; i++) {
        place = SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)items[i]);
        SendMessage(combo, CB_SETITEMDATA, place, firstData + i);
    }
    SendMessage(combo, CB_SETCURSEL, chosen, 0);
}

int getComboItem(HWND combo)
{
    return SendMessage(combo, CB_GETCURSEL, 0, 0);
}

void initListBox(HWND listBox, int chosen, int count, char *items[], int firstData)
{
    int i, place;

    for (i = 0; i < count; i++) {
        place = SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)items[i]);
        SendMessage(listBox, LB_SETITEMDATA, place, firstData + i);
    }
    SendMessage(listBox, LB_SETCURSEL, chosen, 0);
}

void replaceListItem(HWND listBox, int item, char *s)
{
    SendMessage(listBox, LB_DELETESTRING, item, 0);
    SendMessage(listBox, LB_INSERTSTRING, item, (LPARAM)s);
    SendMessage(listBox, LB_SETCURSEL, item, 0);
}

int readListBoxItem(HWND listBox)
{
    return SendMessage(listBox, LB_GETCURSEL, 0, 0);
}

static void drawDialogBitmap(HDC dc, HBITMAP bitmap, int x, int y)
{
    BITMAP picture;
    HDC memory;
    POINT size, from;

    memory = CreateCompatibleDC(dc);
    SelectObject(memory, bitmap);
    SetMapMode(memory, GetMapMode(dc));
    GetObject(bitmap, sizeof(BITMAP), &picture);
    size.x = picture.bmWidth;
    size.y = picture.bmHeight;
    DPtoLP(dc, &size, 1);
    from.x = 0;
    from.y = 0;
    DPtoLP(memory, &from, 1);
    BitBlt(dc, x, y, size.x, size.y, memory, from.x, from.y, SRCCOPY);
    DeleteDC(memory);
}

void paintDialogBitmap(HWND dialog, HBITMAP bitmap, int x, int y)
{
    PAINTSTRUCT paint;
    HDC dc;

    dc = BeginPaint(dialog, &paint);
    drawDialogBitmap(dc, bitmap, x, y);
    EndPaint(dialog, &paint);
}

UINT CALLBACK centerDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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

UINT CALLBACK centerDialogHook95(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message != EXPLORER_NOTIFY)
        return 0;
    if (((NMHDR *)lParam)->code == EXPLORER_READY)
        centerDialog(((NMHDR *)lParam)->hwndFrom);
    return 1;
}

/* The directory of the last file becomes the one that the dialog starts in */
void getSavedFileName(OPENFILENAME *request)
{
    int i;
    char name[256], *file;

    file = request->lpstrFile;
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
    request->lpstrInitialDir = saveDirectory;
    strcpy(chosenFileName, name);
}

void askOpenLevel(void)
{
    OPENFILENAME request;

    memset(&request, 0, sizeof(request));
    request.lStructSize = sizeof(request);
    request.hwndOwner = window;
    request.hInstance = instance;
    request.lpstrFilter = "Level Files (.LVL)\0*.lvl\0All Files (*.*)\0*.*\0";
    request.nFilterIndex = 1;
    request.lpstrFile = openFileName;
    request.nMaxFile = 256;
    sprintf(dataDirectory, "%s\\levels", programDirectory);
    request.lpstrInitialDir = dataDirectory;
    request.lpstrTitle = "Edit Fury Level";
    request.Flags = OFN_FILEMUSTEXIST | OFN_ENABLEHOOK | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    request.lpstrDefExt = "lvl";
    if (windowsVersion < 0x400)
        request.lpfnHook = centerDialogHook;
    else {
        request.lpfnHook = centerDialogHook95;
        request.Flags |= EXPLORER_STYLE;
    }
    strcpy(oldFileName, openFileName);
    getSavedFileName(&request);
    if (!GetOpenFileName(&request))
        openFileName[0] = 0;
}

int askSaveFile(void)
{
    OPENFILENAME request;
    FILE *f;

    memset(&request, 0, sizeof(request));
    request.lStructSize = sizeof(request);
    request.hwndOwner = window;
    request.hInstance = instance;
    request.lpstrFilter = "Fury3 Files (.FFF)\0*.fff\0All Files (*.*)\0*.*\0\0\0";
    request.nFilterIndex = 1;
    strcpy(oldFileName, saveFileName);
    request.lpstrFile = saveFileName;
    request.nMaxFile = 256;
    sprintf(dataDirectory, "%s\\data", programDirectory);
    request.lpstrInitialDir = dataDirectory;
    request.lpstrTitle = "Save Game";
    request.Flags = OFN_FILEMUSTEXIST | OFN_ENABLEHOOK | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;
    request.lpstrDefExt = "fff";
    if (windowsVersion < 0x400)
        request.lpfnHook = centerDialogHook;
    else {
        request.lpfnHook = centerDialogHook95;
        request.Flags |= EXPLORER_STYLE;
    }
    getSavedFileName(&request);
    if (!GetSaveFileName(&request)) {
        if (CommDlgExtendedError())
            MessageBox(window, "Invalid filename!", programName, MB_ICONEXCLAMATION);
        strcpy(saveFileName, oldFileName);
        return 0;
    }
    f = fopen(saveFileName, "wb");
    if (!f) {
        MessageBox(window, "Invalid filename!", programName, MB_ICONEXCLAMATION);
        saveFileName[0] = 0;
        strcpy(saveFileName, oldFileName);
        return 0;
    }
    fclose(f);
    return 1;
}

/* Asks for the file's name only if there is none yet */
int saveGameAs(void)
{
    int saved;

    if (!saveFileName[0]) {
        int full;

        full = fullScreen;
        if (full)
            toggleFullScreenMode();
        saved = askSaveFile();
        if (full)
            toggleFullScreenMode();
        return saved;
    }
    return 1;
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
    OPENFILENAME request;

    memset(&request, 0, sizeof(request));
    request.lStructSize = sizeof(request);
    request.hwndOwner = window;
    request.hInstance = instance;
    request.lpstrFilter = "Level Files (.LVL)\0*.lvl\0All Files (*.*)\0*.*\0";
    request.nFilterIndex = 1;
    request.lpstrFile = saveFileName;
    request.nMaxFile = 256;
    sprintf(dataDirectory, "%s\\levels", programDirectory);
    request.lpstrInitialDir = dataDirectory;
    request.lpstrTitle = "Save New Level";
    request.Flags = OFN_FILEMUSTEXIST | OFN_ENABLEHOOK | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT;
    request.lpstrDefExt = "lvl";
    if (windowsVersion < 0x400)
        request.lpfnHook = centerDialogHook;
    else {
        request.lpfnHook = centerDialogHook95;
        request.Flags |= EXPLORER_STYLE;
    }
    getSavedFileName(&request);
    return GetSaveFileName(&request) ? 1 : 0;
}

/* Fury3 reads from pod.ini and mission.ini which pods and which missions there are: writes the ones chosen in the list */
void writeCustomPods(HWND listBox)
{
    FILE *pods, *missions, *from, *to;
    char name[32], line[256];
    int chosen[64], count, i;
    unsigned char byte;

    strcpy(line, fury3Directory);
    strcat(line, "\\pod.ini");
    remove(line);
    pods = fopen(line, "wt");
    strcpy(line, fury3Directory);
    strcat(line, "\\mission.ini");
    remove(line);
    missions = fopen(line, "wt");
    if (pods && missions) {
        count = SendMessage(listBox, LB_GETSELITEMS, 64, (LPARAM)chosen);
        fprintf(pods, "%d\n", count + 2);
        fprintf(pods, "%s\n", ".\\system\\startup.pod");
        fprintf(pods, "%s\n", ".\\system\\fury3.pod");
        fprintf(missions, "%d\n", count);
        for (i = 0; i < count; i++) {
            char *end;

            SendMessage(listBox, LB_GETTEXT, chosen[i], (LPARAM)name);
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
                    byte = getc(from);
                    putc(byte, to);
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
    HWND listBox;
    long find;
    struct _finddata_t file;

    listBox = GetDlgItem(dialog, ITEM_LIST);
    switch (message) {
    case WM_INITDIALOG:
        find = _findfirst("custom\\*.pod", &file);
        if (find != -1) {
            do
                SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)file.name);
            while (!_findnext(find, &file));
        }
        _findclose(find);
        centerDialog(dialog);
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            writeCustomPods(listBox);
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
    unsigned char byte;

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
            byte = getc(from);
            putc(byte, to);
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
        getString(s, 3, 0, 0, "Enter base altitude (0-255)");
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

BOOL CALLBACK dialogColorWarning(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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

BOOL CALLBACK dialogSoundAdvanced(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    char s[256];
    HWND sizes, counts;
    int command, size;

    sizes = GetDlgItem(dialog, SIZE_COMBO);
    counts = GetDlgItem(dialog, COUNT_COMBO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        fillCombo(sizes, (stereoBufferSize - 1024) / 256, 16, bufferSizes, 100);
        fillCombo(counts, waveBlocks - 1, 8, bufferCounts, 200);
        sprintf(s, "%s", soundBoardName);
        SetDlgItemText(dialog, BOARD_TEXT, s);
        oldBufferSize = stereoBufferSize;
        oldWaveBlocks = waveBlocks;
        return TRUE;
    case WM_COMMAND:
        command = LOWORD(wParam);
        switch (command) {
        case IDCANCEL:
            setSoundBuffers(oldBufferSize / 2, oldBufferSize, oldWaveBlocks);
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_ADVANCED_SOUND);
            return TRUE;
        case TEST_BUTTON:
            soundFlag = 1;
            musicFlag = 1;
        case IDOK:
        case JOHN_COTE_BUTTON:
            size = atoi(bufferSizes[getComboItem(sizes)]);
            setSoundBuffers(size / 2, size, getComboItem(counts) + 1);
            if (command == JOHN_COTE_BUTTON)
                writeSoundSettings(1);
            startMusic();
            if (command == IDOK)
                EndDialog(dialog, 0);
            break;
        case STANDARD_BUTTON:
            readSoundSettings(1);
            setComboBox(sizes, (stereoBufferSize - 1024) / 256);
            setComboBox(counts, waveBlocks - 1);
            setSoundBuffers(stereoBufferSize / 2, stereoBufferSize, waveBlocks);
            break;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogSoundOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND sound, music, format;

    sound = GetDlgItem(dialog, SOUND_COMBO);
    music = GetDlgItem(dialog, MUSIC_COMBO);
    format = GetDlgItem(dialog, FORMAT_COMBO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        CheckDlgButton(dialog, SOUND_CHECK, soundFlag);
        CheckDlgButton(dialog, MUSIC_CHECK, musicFlag);
        fillCombo(sound, soundVolume / 16384 - 1, 4, volumes, 100);
        fillCombo(music, musicVolume / 16384 - 1, 4, volumes, 200);
        fillCombo(format, stereoFlag, 3, formats, 300);
        if (!stereoBoard)
            EnableWindow(format, FALSE);
        else
            EnableWindow(format, TRUE);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            soundFlag = IsDlgButtonChecked(dialog, SOUND_CHECK);
            musicFlag = IsDlgButtonChecked(dialog, MUSIC_CHECK);
            soundVolume = (getComboItem(sound) + 1) * 16384;
            musicVolume = (getComboItem(music) + 1) * 16384;
            stereoFlag = getComboItem(format);
            restartSound();
            if (soundFlag || musicFlag)
                if (!levelRunning || frameTime)
                    startMusic();
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_SOUND);
            return TRUE;
        case ADVANCED_BUTTON:
            DialogBox(instance, MAKEINTRESOURCE(ADVANCED_SOUND_DIALOG), dialog, dialogSoundAdvanced);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogGameOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        CheckDlgButton(dialog, BRIEFING_CHECK, briefingFlag);
        CheckDlgButton(dialog, VIDEO_CHECK, cinemaFlag);
        CheckDlgButton(dialog, DEMO_CHECK, showDemoFlag);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            briefingFlag = IsDlgButtonChecked(dialog, BRIEFING_CHECK);
            cinemaFlag = IsDlgButtonChecked(dialog, VIDEO_CHECK);
            showDemoFlag = IsDlgButtonChecked(dialog, DEMO_CHECK);
            break;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_GAME);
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

BOOL CALLBACK dialogGraphicsOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    static int oldTextureResolution, oldAirShadow;
    HWND shadows, quality, textures, debris;

    shadows = GetDlgItem(dialog, SHADOW_COMBO);
    quality = GetDlgItem(dialog, QUALITY_COMBO);
    textures = GetDlgItem(dialog, TEXTURE_COMBO);
    debris = GetDlgItem(dialog, DEBRIS_COMBO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        CheckDlgButton(dialog, SKY_CHECK, skyTextureFlag);
        fillCombo(shadows, airShadowFlag, 3, shadowDetails, 100);
        fillCombo(quality, perspectiveFlag, 2, imageQualities, 200);
        fillCombo(textures, textureResolution, 2, textureDetails, 300);
        fillCombo(debris, partsFlag, 3, debrisAmounts, 400);
        oldTextureResolution = textureResolution;
        oldAirShadow = airShadowFlag;
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            skyTextureFlag = IsDlgButtonChecked(dialog, SKY_CHECK);
            airShadowFlag = getComboItem(shadows);
            perspectiveFlag = getComboItem(quality);
            textureResolution = getComboItem(textures);
            partsFlag = getComboItem(debris);
            if (oldTextureResolution != textureResolution || oldAirShadow != airShadowFlag) {
                killTexture();
                initTexture();
                if (levelRunning)
                    loadSky(currentLevel.files[4], currentLevel.files[5]);
            }
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_GRAPHICS);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogChangeKeySetting(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND combo;
    int i, chosen, place;

    combo = GetDlgItem(dialog, KEY_COMBO);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        SetDlgItemText(dialog, FUNCTION_TEXT, keyFunctions[changedKey]);
        for (i = 0; i < 59; i++) {
            place = SendMessage(combo, CB_ADDSTRING, 0, (LPARAM)keyNames[keyOrder[i] - 1]);
            SendMessage(combo, CB_SETITEMDATA, place, i + 300);
        }
        chosen = -1;
        for (i = 0; i < 59; i++)
            if (keyOrder[i] == newKey) {
                chosen = i;
                break;
            }
        if (chosen == -1)
            error("Bad key index");
        SendMessage(combo, CB_SETCURSEL, chosen, 0);
        newKey = 0;
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            newKey = keyOrder[getComboItem(combo)];
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_CHANGE_KEY);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void describeKey(void)
{
    int i;

    for (i = 0; i < 10; i++)
        sprintf(keyLines[i], "%s : %s", keyFunctions[i], keyNames[*newKeys[i] - 1]);
}

BOOL CALLBACK dialogCustomizeKeyboard(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND listBox;
    int i, j, same;

    listBox = GetDlgItem(dialog, SETTING_LIST);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        newUpKey = upKey;
        newDownKey = downKey;
        newLeftKey = leftKey;
        newRightKey = rightKey;
        newFireKey = fireKey;
        newWeaponKey = weaponKey;
        newThrotUp = throttleUpKey;
        newThrotDown = throttleDownKey;
        newRollLeftKey = rollLeftKey;
        newRollRightKey = rollRightKey;
        describeKey();
        initListBox(listBox, 0, 10, keyList, 30000);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            upKey = newUpKey;
            downKey = newDownKey;
            leftKey = newLeftKey;
            rightKey = newRightKey;
            fireKey = newFireKey;
            weaponKey = newWeaponKey;
            throttleUpKey = newThrotUp;
            throttleDownKey = newThrotDown;
            rollLeftKey = newRollLeftKey;
            rollRightKey = newRollRightKey;
            same = 0;
            settingsChanged = 1;
            for (i = 0; i < 9; i++)
                for (j = i + 1; j < 10; j++)
                    if (*newKeys[j] == *newKeys[i])
                        same++;
            if (same)
                MessageBox(dialog, "Warning!  There are duplicate key settings in this list. This may cause unpredictable key behavior.",
                    programName, MB_ICONEXCLAMATION);
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case CHANGE_BUTTON:
            i = readListBoxItem(listBox);
            if (i >= 0 && i < 10) {
                changedKey = i;
                newKey = *newKeys[i];
                DialogBox(instance, MAKEINTRESOURCE(KEY_DIALOG), dialog, dialogChangeKeySetting);
                if (newKey) {
                    *newKeys[i] = newKey;
                    describeKey();
                    replaceListItem(listBox, i, keyLines[i]);
                }
                return TRUE;
            }
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_KEYBOARD);
            return TRUE;
        case DEFAULT_BUTTON:
            if (askRestoreDefaults(dialog)) {
                newWeaponKey = 33;
                newFireKey = 57;
                newLeftKey = 75;
                newRightKey = 77;
                newUpKey = 72;
                newDownKey = 80;
                newRollLeftKey = 71;
                newRollRightKey = 73;
                newThrotUp = 30;
                newThrotDown = 44;
                describeKey();
                for (i = 0; i < 10; i++)
                    replaceListItem(listBox, i, keyLines[i]);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int askRestoreDefaults(HWND dialog)
{
    return MessageBox(dialog, "Restore these settings to their default values?", programName, MB_OKCANCEL | MB_ICONQUESTION) == IDOK;
}

BOOL CALLBACK changeButtonDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    switch (joystickButtons) {
    case 1:
    case 2:
    case 4:
    case 8:
        newButton = joystickButtons;
        KillTimer(dialog, 1);
        answer = 1;
        EndDialog(dialog, 0);
        break;
    }
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        SetTimer(dialog, 1, 100, 0);
        newButton = -1;
        while (joystickButtons)
            readJoystick();
        SetDlgItemText(dialog, FUNCTION_TEXT, buttonFunctions[changedButton]);
        answer = 0;
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_CHANGE_BUTTON);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

void describeButton(void)
{
    int i;

    for (i = 0; i < 4; i++)
        sprintf(buttonLines[i], "%s : %s", buttonFunctions[i], buttonNames[*newButtons[i]]);
}

BOOL CALLBACK dialogCustomizeJoystick(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND listBox;
    int i, j, count, same;

    listBox = GetDlgItem(dialog, SETTING_LIST);
    count = joystickActive == 3 ? 2 : 4;
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        newButtonFire = buttonFire;
        newButtonWeapon = buttonWeapon;
        newButtonThrottleUp = buttonThrottleUp;
        newButtonThrottleDown = buttonThrottleDown;
        describeButton();
        initListBox(listBox, 0, count, buttonList, 30001);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            buttonFire = newButtonFire;
            buttonWeapon = newButtonWeapon;
            buttonThrottleUp = newButtonThrottleUp;
            buttonThrottleDown = newButtonThrottleDown;
            same = 0;
            settingsChanged = 1;
            for (i = 0; i < 3; i++)
                for (j = i + 1; j < 4; j++)
                    if (*newButtons[j] == *newButtons[i])
                        same++;
            if (same)
                MessageBox(dialog, "Warning!  There are duplicate button settings in this list. This may cause unpredictable button behavior.",
                    programName, MB_ICONEXCLAMATION);
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case CHANGE_BUTTON:
            i = readListBoxItem(listBox);
            if (i >= 0 && i < count) {
                changedButton = i;
                DialogBox(instance, MAKEINTRESOURCE(BUTTON_DIALOG), dialog, changeButtonDialog);
                if (answer) {
                    *newButtons[i] = newButton;
                    describeButton();
                    replaceListItem(listBox, i, buttonLines[i]);
                }
                return TRUE;
            }
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_JOYSTICK);
            return TRUE;
        case DEFAULT_BUTTON:
            if (askRestoreDefaults(dialog)) {
                newButtonFire = 1;
                newButtonWeapon = 2;
                newButtonThrottleUp = 8;
                newButtonThrottleDown = 4;
                describeButton();
                for (i = 0; i < count; i++)
                    replaceListItem(listBox, i, buttonLines[i]);
            }
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogCalibrateCenter(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        xcenter = joystickX;
        ycenter = joystickY;
        answer = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return TRUE;
    }
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        while (joystickButtons)
            readJoystick();
        answer = 0;
        SetTimer(dialog, 1, 100, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogCalibrateMove(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickX < xStickMin)
        xStickMin = joystickX;
    if (joystickX > xStickMax)
        xStickMax = joystickX;
    if (joystickY < yStickMin)
        yStickMin = joystickY;
    if (joystickY > yStickMax)
        yStickMax = joystickY;
    if (joystickButtons) {
        answer = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return TRUE;
    }
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        xStickMax = 0;
        yStickMax = 0;
        xStickMin = 65535;
        yStickMin = 65535;
        answer = 0;
        SetTimer(dialog, 1, 100, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogCalibrateThrotMin(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        throttleMin = joystickThrottle;
        answer = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return TRUE;
    }
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        answer = 0;
        SetTimer(dialog, 1, 100, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogCalibrateThrotMax(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    readJoystick();
    if (joystickButtons) {
        throttleMax = joystickThrottle;
        answer = 1;
        KillTimer(dialog, 1);
        EndDialog(dialog, 0);
        return TRUE;
    }
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        while (joystickButtons) {
            readJoystick();
            waitIdle();
        }
        answer = 0;
        SetTimer(dialog, 1, 100, 0);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
        case IDCANCEL:
            KillTimer(dialog, 1);
            EndDialog(dialog, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

/* Windows 95 does it itself; in Windows 3.1 four dialogs ask for it */
int calibrateWindowsJoystick(HWND dialog)
{
    HINSTANCE library;
    FARPROC show;

    if (windowsVersion >= 0x400) {
        library = LoadLibrary("joy.cpl");
        if (library) {
            show = GetProcAddress(library, "ShowJoyCPL");
            if (show) {
                ((void (WINAPI *)(HWND))show)(0);
                killStick();
                findJoystickCalls();
                return 1;
            }
        }
    }
    DialogBox(instance, MAKEINTRESOURCE(CENTER_DIALOG), dialog, dialogCalibrateCenter);
    if (!answer) {
        joystickActive = 0;
        return 0;
    }
    DialogBox(instance, MAKEINTRESOURCE(EXTREMES_DIALOG), dialog, dialogCalibrateMove);
    if (!answer) {
        joystickActive = 0;
        return 0;
    }
    if (joystickActive == 3) {
        DialogBox(instance, MAKEINTRESOURCE(MIN_THROTTLE_DIALOG), dialog, dialogCalibrateThrotMin);
        if (!answer) {
            joystickActive = 0;
            return 0;
        }
        DialogBox(instance, MAKEINTRESOURCE(MAX_THROTTLE_DIALOG), dialog, dialogCalibrateThrotMax);
        if (!answer) {
            joystickActive = 0;
            return 0;
        }
    }
    return 1;
}

BOOL CALLBACK dialogControlOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND combo, customize, calibrate;
    int count;

    combo = GetDlgItem(dialog, CONTROL_COMBO);
    calibrate = GetDlgItem(dialog, CALIBRATE_BUTTON);
    customize = GetDlgItem(dialog, JOYSTICK_BUTTON);
    EnableWindow(combo, TRUE);
    if (getComboItem(combo))
        EnableWindow(calibrate, TRUE);
    else
        EnableWindow(calibrate, FALSE);
    if (joystickActive && getComboItem(combo))
        EnableWindow(customize, TRUE);
    else
        EnableWindow(customize, FALSE);
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        count = 4;
        if (windowsVersion != 0x300 && !joyGetNumDevs()) {
            count = 1;
            joystickActive = 0;
            EnableWindow(combo, FALSE);
        }
        fillCombo(combo, joystickActive, count, controls, 30000);
        CheckDlgButton(dialog, LEVEL_CHECK, autoLevel);
        settingsChanged = 0;
        killStick();
        findJoystickCalls();
        SetFocus(GetDlgItem(dialog, IDOK));
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            joystickActive = getComboItem(combo);
            autoLevel = IsDlgButtonChecked(dialog, LEVEL_CHECK);
            if (windowsVersion >= 0x400) {
                killStick();
                findJoystickCalls();
            }
            if (joystickActive >= 3) {
                if (throttleMax == throttleMin) {
                    joystickActive = 2;
                    MessageBox(dialog, "Cannot detect throttle.  Turning throttle off. Try again and click Calibrate after selecting "
                        "Joystick with Throttle.", programName, MB_ICONEXCLAMATION);
                }
                if (joystickActive && (xStickMax == xStickMin || yStickMax == yStickMin))
                    joystickActive = 0;
            } else if (joystickActive && (xStickMax == xStickMin || yStickMax == yStickMin)) {
                joystickActive = 0;
                MessageBox(dialog, "Cannot detect joystick, setting keyboard control. Try again and click Calibrate after selecting "
                    "Joystick.", programName, MB_ICONEXCLAMATION);
            }
            if (!joystickActive) {
                throttleMin = 0;
                throttleMax = 0;
                xStickMin = 0;
                xStickMax = 0;
                yStickMin = 0;
                yStickMax = 0;
            }
            writeIni();
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        case HELP_BUTTON:
            WinHelp(window, helpFile, HELP_CONTEXT, HELP_CONTROL);
            return TRUE;
        case KEYBOARD_BUTTON:
            DialogBox(instance, MAKEINTRESOURCE(KEYBOARD_DIALOG), dialog, dialogCustomizeKeyboard);
            if (settingsChanged)
                SetDlgItemText(dialog, IDCANCEL, "Close");
            return TRUE;
        case JOYSTICK_BUTTON:
            DialogBox(instance, MAKEINTRESOURCE(JOYSTICK_DIALOG), dialog, dialogCustomizeJoystick);
            if (settingsChanged)
                SetDlgItemText(dialog, IDCANCEL, "Close");
            return TRUE;
        case CALIBRATE_BUTTON:
            joystickActive = getComboItem(combo);
            if (!calibrateWindowsJoystick(dialog)) {
                joystickActive = 0;
                setComboBox(combo, 0);
            }
            SetFocus(dialog);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

BOOL CALLBACK dialogHighScore(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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
        EnableMenuItem(menu, MENU_ALTITUDES, levelKind == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TEXTURES, levelKind == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TUNNELS, levelKind == 1 ? MF_GRAYED : MF_ENABLED);
        EnableMenuItem(menu, MENU_TUNNEL_SEGMENTS, levelKind == 1 ? MF_ENABLED : MF_GRAYED);
        EnableMenuItem(menu, MENU_ENEMY_EDITOR, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLACE_ENEMIES, MF_ENABLED);
        EnableMenuItem(menu, MENU_EDIT_ENEMIES, MF_ENABLED);
        EnableMenuItem(menu, MENU_PLACE_POWER_UPS, MF_ENABLED);
        EnableMenuItem(menu, MENU_EDIT_POWER_UPS, MF_ENABLED);
        EnableMenuItem(menu, MENU_NAV_POINTS, levelKind == 1 ? MF_GRAYED : MF_ENABLED);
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

void showDialogQuickHelp(void)
{
    if (fullScreen)
        toggleFullScreenMode();
    DialogBox(instance, MAKEINTRESOURCE(QUICK_HELP_DIALOG), window, dialogQuickHelp);
}

void showDialogColorWarning(void)
{
    if (fullScreen)
        toggleFullScreenMode();
    DialogBox(instance, MAKEINTRESOURCE(COLORS_DIALOG), window, dialogColorWarning);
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
        showDialogQuickHelp();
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

BOOL CALLBACK dialogSelectMission(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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

int mission(int count, char *missions[])
{
    choiceCount = count;
    choiceList = missions;
    DialogBox(instance, MAKEINTRESOURCE(MISSION_DIALOG), window, dialogSelectMission);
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
        toggleFullScreenMode();
    DialogBox(instance, MAKEINTRESOURCE(PILOT_DIALOG), window, registrationDialog);
    if (!strlen(pilotName))
        strcpy(pilotName, "");
    if (!strlen(callSign))
        strcpy(callSign, "Councilor");
    if (full)
        toggleFullScreenMode();
    return answer;
}

BOOL CALLBACK dialogEndGame(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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
    DialogBox(instance, MAKEINTRESOURCE(END_DIALOG), window, dialogEndGame);
    return answer;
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

BOOL CALLBACK dialogGameOver(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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
    DialogBox(instance, MAKEINTRESOURCE(RETRY_DIALOG), window, dialogGameOver);
    if (answer) {
        totalAir = 0;
        totalGround = 0;
        totalGreen = 0;
    }
    return answer;
}

void showHighScores(void)
{
    stopDisplayDib();
    DialogBox(instance, MAKEINTRESOURCE(SCORES_DIALOG), window, dialogHighScore);
}

BOOL CALLBACK dialogPaused(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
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
    DialogBox(instance, MAKEINTRESOURCE(PAUSE_DIALOG), window, dialogPaused);
    waitNoKey();
    startMusic();
}

void checkColorWarning(void)
{
    if (!showColorWarningFlag && manyColors)
        showDialogColorWarning();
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

void loadMenuMusic(void)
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
    loadMenuMusic();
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
        if (keyPressed()) {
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
                loadMenuMusic();
                waitNoKey();
            }
        }
    }
}
