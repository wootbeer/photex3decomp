/* The functions of the Windows side that take its types */
#include <windows.h>

/* window */
void deleteBitmap(HGDIOBJ object);
void setFullScreen(HWND hwnd, int full);
int paintWindow(HWND hwnd, HDC dc);
void windowSizeChanged(HWND hwnd, UINT message, WPARAM how, LPARAM size);
void drawBitmap(HDC dc, HBITMAP bitmap, int x, int y);
LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
int initApplication(HINSTANCE self, HINSTANCE previous, char *command, int show);
int WINAPI WinMain(HINSTANCE self, HINSTANCE previous, char *command, int show);

/* menu */
int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id);
void centerDialog(HWND dialog);
void selectComboItem(HWND combo, int item);
void fillCombo(HWND combo, int chosen, int count, char *items[], int number);
int getComboItem(HWND combo);
void fillList(HWND list, int chosen, int count, char *items[], int number);
void replaceListItem(HWND list, int item, char *s);
int getListItem(HWND list);
void paintDialogBitmap(HWND dialog, HBITMAP bitmap, int x, int y);
BOOL CALLBACK quickHelpDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK warningDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK aboutTerminalRealityDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK aboutDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK advancedSoundDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK soundOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK gameOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK graphicsOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK changeKeyDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK customizeKeyboardDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
int askRestoreDefaults(HWND dialog);
BOOL CALLBACK changeButtonDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK customizeJoystickDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK centerJoystickDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK joystickExtremesDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK minThrottleDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK maxThrottleDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
int calibrateWindowsJoystick(HWND dialog);
BOOL CALLBACK controlOptionsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
UINT CALLBACK fileDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
UINT CALLBACK explorerDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
void getSavedFileName(OPENFILENAME *o);
BOOL CALLBACK saveChangesDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK selectPodsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK playFury3Dialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK newLevelDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
void writeCustomPods(HWND list);
BOOL CALLBACK highScoresDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
long windowCommand(HWND owner, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK selectMissionDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK registrationDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK endGameDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK highScoreDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK retryDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK pauseDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* movie */
void placeMovie(HWND hwnd);
void closeMovie(HWND hwnd);
void openMovie(HWND hwnd, char *path);
void playMovie(HWND hwnd, int play);
