/* The functions of the Windows side that take its types */
#include <windows.h>

/* window */
void deleteBitmap(HGDIOBJ object);
void setFullScreen(HWND hwnd, int full);
int AppPaint(HWND hwnd, HDC dc);
void newWindowSize(HWND hwnd, UINT message, WPARAM how, LPARAM size);
void drawBitmap(HDC dc, HBITMAP bitmap, int x, int y);
LRESULT CALLBACK AppWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
int AppInit(HINSTANCE self, HINSTANCE previous, int show, char *command);
int WINAPI WinMain(HINSTANCE self, HINSTANCE previous, char *command, int show);

/* menu */
int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id);
void centerDialog(HWND dialog);
void setComboBox(HWND combo, int item);
void fillCombo(HWND combo, int chosen, int count, char *items[], int number);
int getComboItem(HWND combo);
void initListBox(HWND list, int chosen, int count, char *items[], int number);
void replaceListItem(HWND list, int item, char *s);
int readListBoxItem(HWND list);
void paintDialogBitmap(HWND dialog, HBITMAP bitmap, int x, int y);
BOOL CALLBACK dialogQuickHelp(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogColorWarning(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogTerminalReality(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogAbout(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogSoundAdvanced(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogSoundOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogGameOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogGraphicsOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogChangeKeySetting(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCustomizeKeyboard(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
int askRestoreDefaults(HWND dialog);
BOOL CALLBACK changeButtonDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCustomizeJoystick(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCalibrateCenter(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCalibrateMove(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCalibrateThrotMin(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogCalibrateThrotMax(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
int calibrateWindowsJoystick(HWND dialog);
BOOL CALLBACK dialogControlOptions(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
UINT CALLBACK centerDialogHook(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
UINT CALLBACK centerDialogHook95(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
void getSavedFileName(OPENFILENAME *o);
BOOL CALLBACK saveChangesDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK selectPodsDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK playFury3Dialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK newLevelDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
void writeCustomPods(HWND list);
BOOL CALLBACK dialogHighScore(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
long AppCommand(HWND owner, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogSelectMission(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK registrationDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogEndGame(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogWordsOfWisdom(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogGameOver(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
BOOL CALLBACK dialogPaused(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* movie */
void moveMovie(HWND hwnd);
void closeMovie(HWND hwnd);
void openMovie(HWND hwnd, char *path);
void playMovie(HWND hwnd, int play);
