#include "win.h"
#include "game.h"
enum { INPUT_DIALOG = 172, INPUT_EDIT = 1066, QUESTION_TEXT };

extern HWND window;
extern HINSTANCE instance;

char inputText[80], inputQuestion[80];

/* Until no key comes any more */
void waitNoKey(void)
{
    int i, time;

    clearKeyBuffer();
    clearMouseButtons();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
    time = readTimer() >> 16;
    while (time == readTimer() >> 16)
        clearKeyBuffer();
    clearKeyBuffer();
    clearMouseButtons();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
}

/* A question and a line for the answer; Cancel gives an empty one */
BOOL CALLBACK userInputDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND edit = GetDlgItem(dialog, INPUT_EDIT), question = GetDlgItem(dialog, QUESTION_TEXT);

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        SetWindowText(question, inputQuestion);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            GetWindowText(edit, inputText, 79);
            EndDialog(dialog, 0);
            return TRUE;
        case IDCANCEL:
            inputText[0] = 0;
            EndDialog(dialog, 0);
            return TRUE;
        case 1007:                      /* Help */
            return TRUE;
        }
    }
    return FALSE;
}

/* max, x and y are what Fury3's editLine needs; the dialog doesn't */
void askUser(char *s, int max, int x, int y, char *question)
{
    int choice = menuChoice;

    menuChoice = 0;
    strcpy(inputText, s);
    strcpy(inputQuestion, question);
    flipFrame();
    DialogBox(instance, MAKEINTRESOURCE(INPUT_DIALOG), window, userInputDialog);
    strcpy(s, inputText);
    menuChoice = choice;
}

void editLine(char *s, int max, int x, int y, char *question)
{
    askUser(s, max, x, y, question);
    flipFrame();
    waitNoKey();
}
