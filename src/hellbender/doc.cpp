/* The document: pausing, ending, saving and resuming the game from the menu */
#include "stdafx.h"

IMPLEMENT_DYNCREATE(CTRIDoc, CDocument)

BEGIN_MESSAGE_MAP(CTRIDoc, CDocument)
    ON_COMMAND(MENU_PAUSE, OnPauseGame)
    ON_UPDATE_COMMAND_UI(MENU_PAUSE, OnUpdatePauseGame)
    ON_UPDATE_COMMAND_UI(MENU_END_GAME, OnUpdateEndGame)
    ON_COMMAND(MENU_END_GAME, OnEndGame)
    ON_UPDATE_COMMAND_UI(MENU_SAVE, OnUpdateSaveGame)
    ON_UPDATE_COMMAND_UI(MENU_SAVE_AS, OnUpdateSaveGameAs)
    ON_UPDATE_COMMAND_UI(MENU_RESUME, OnUpdateResumeGame)
    ON_COMMAND(MENU_RESUME, OnResumeGame)
    ON_COMMAND(MENU_SAVE, OnSaveGame)
    ON_COMMAND(MENU_SAVE_AS, OnSaveGameAs)
END_MESSAGE_MAP()

CTRIDoc::CTRIDoc()
{
    fileName[0] = 0;
}

CTRIDoc::~CTRIDoc()
{
}

BOOL CTRIDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument())
        return FALSE;
    return TRUE;
}

void CTRIDoc::Serialize(CArchive &archive)
{
}

void CTRIDoc::getName(char *name)
{
    strcpy(name, fileName);
}

void CTRIDoc::clearName()
{
    fileName[0] = 0;
}

void CTRIDoc::setName(char *name)
{
    strcpy(fileName, name);
}

/* The menu presses the key for the game: P */
void CTRIDoc::OnPauseGame()
{
    if (levelRunning)
        keys[25] = 1;
}

void CTRIDoc::OnUpdatePauseGame(CCmdUI *item)
{
    if (levelRunning == 1 && !attractMode) {
        item->Enable(TRUE);
        if (frameTime)
            item->SetCheck(0);
        else
            item->SetCheck(1);
    } else {
        item->Enable(FALSE);
        item->SetCheck(0);
    }
}

void CTRIDoc::OnUpdateEndGame(CCmdUI *item)
{
    if (levelRunning == 1 && !attractMode)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
}

/* ESC */
void CTRIDoc::OnEndGame()
{
    keys[1] = 1;
}

void CTRIDoc::OnUpdateSaveGame(CCmdUI *item)
{
    item->Enable(levelRunning == 1 && !inNetGame && !attractMode);
}

void CTRIDoc::OnUpdateSaveGameAs(CCmdUI *item)
{
    item->Enable(levelRunning == 1 && !inNetGame && !attractMode);
}

void CTRIDoc::OnUpdateResumeGame(CCmdUI *item)
{
    item->Enable(!inNetGame && !movieOpen && !attractMode && levelRunning != 2);
}

/* Asks for a saved game. A running game takes it up when it sees F3; the attract mode is ended first */
void CTRIDoc::OnResumeGame()
{
    CString path, filter;
    int answer;
    SAVE save;
    char folder[256];
    FILE *f;

    if (fullScreen)
        toggleFullScreenMode();
    filter.LoadString(SAVE_FILTER);
    {
        CFileDialog dialog(TRUE, "hel", NULL, OFN_HIDEREADONLY | OFN_FILEMUSTEXIST, filter, NULL);

        sprintf(folder, "%s\\data", programDirectory);
        dialog.m_ofn.lpstrInitialDir = folder;
        answer = dialog.DoModal();
        if (answer == IDOK) {
            path = dialog.GetPathName();
            f = fopen(path, "rb");
            if (f) {
                fread(&save, 1, sizeof(save), f);
                fclose(f);
            } else {
                resumeFileName[0] = 0;
                clearName();
                answer = IDCANCEL;
            }
            if (strcmp(save.text, "hellbender")) {
                MessageBox(window, "Unable to resume game!", programName, MB_ICONEXCLAMATION);
                resumeFileName[0] = 0;
                clearName();
                answer = IDCANCEL;
            }
        }
    }
    SetCurrentDirectory(programDirectory);
    if (answer == IDOK) {
        strcpy(fileName, path);
        strcpy(resumeFileName, fileName);
        if (levelRunning && !attractMode)
            keys[61] = 99;
        else if (attractMode) {
            keys[1] = 1;
            keys[57] = 1;
            setPressedKey(57);
        }
        if (!levelRunning)
            restoreGame();
    }
}

void CTRIDoc::OnSaveGame()
{
    keys[31] = 0;
    if (!strlen(fileName))
        OnSaveGameAs();
    else {
        strcpy(saveFileName, fileName);
        saveGame();
    }
}

void CTRIDoc::OnSaveGameAs()
{
    CString path, filter;
    int answer, wasFull;
    char folder[256];

    wasFull = fullScreen;
    if (fullScreen)
        toggleFullScreenMode();
    filter.LoadString(SAVE_FILTER);
    {
        CFileDialog dialog(FALSE, "hel", NULL, OFN_HIDEREADONLY, filter, NULL);

        sprintf(folder, "%s\\data", programDirectory);
        dialog.m_ofn.lpstrInitialDir = folder;
        dialog.m_ofn.Flags |= OFN_OVERWRITEPROMPT;
        answer = dialog.DoModal();
        if (answer == IDOK)
            path = dialog.GetPathName();
    }
    SetCurrentDirectory(programDirectory);
    if (answer == IDOK) {
        strcpy(fileName, path);
        strcpy(saveFileName, fileName);
        saveGame();
    }
    if (wasFull)
        setDisplay(2);
}

BOOL CTRIDoc::CanCloseFrame(CFrameWnd *frame)
{
    return FALSE;
}

/* The game saves itself when it sees F2 */
void CTRIDoc::saveGame()
{
    keys[60] = 99;
}

void CTRIDoc::restoreGame()
{
    theGame->deleteTitle();
    playSavedGame(resumeFileName);
    theGame->loadMenuBackground();
    theGame->playTitleMusic();
    theGame->showFrame();
}
