/* What is Hellbender's own of the application; app.h could serve other games */
#ifndef HELLAPP_H
#define HELLAPP_H

enum {
    MENU_MULTIPLAYER_GAME = 32819, MENU_COCKPIT_VIEW = 32824, MENU_CHASE_VIEW = 32825, MENU_OUTSIDE_VIEW = 32826,
    MENU_FULL_INSTRUMENTS = 32827, MENU_HEADS_UP_DISPLAY = 32828, MENU_NO_INSTRUMENTS = 32829, MENU_MISSION_FILM = 32834, MENU_WEB_PAGE = 32835,
    COMMAND_SAVED_GAME = 10000, COMMAND_TITLE_GAME = 10001, COMMAND_TITLE_NET = 10002, COMMAND_OPEN_FILE = 10003
};

class CHellCommandLine : public CTRICommandLine
{
public:
    int unused1, unused2;

    CHellCommandLine();
    virtual void ParseParam(const char *text, BOOL option, BOOL last);
};

class CHellbenderApp : public CTRIApp
{
public:
    CHellbenderApp();
    virtual ~CHellbenderApp();
    virtual void WinHelp(DWORD data, UINT command);
    virtual void doCommand();
    virtual void prepare();
    virtual void start();
    virtual void playFirstDemo(int number);
    virtual int hostGame();
    virtual int askHosted();
    virtual int askJoined();
    virtual int askTerms(int number);
    virtual int acceptPlayer(int number);
    virtual void addPlayer(NETPLAYER *player);
    virtual void playNet(int terms);
    virtual void clearPlayers();
    virtual void beforeClose();
    virtual int askQuit(int number);
    virtual void readCommandLine();
    virtual void closeHelp();
    virtual void resetIdleTime();
    virtual void playMenu();
    virtual void playNetGame();
    virtual void showAbout();
    virtual void showMissionFilm();
    virtual void openWebPage();
    virtual void switchLabels();
    virtual void openSavedGame();
    virtual void playDemo();
    virtual void openCommandFile();
    virtual int useCommandLine(CHellCommandLine *line);

    afx_msg void OnNewGame();
    afx_msg void OnUpdateNewGame(CCmdUI *item);
    afx_msg void OnAbout();
    afx_msg void OnFullInstruments();
    afx_msg void OnUpdateFullInstruments(CCmdUI *item);
    afx_msg void OnHeadsUpDisplay();
    afx_msg void OnUpdateHeadsUpDisplay(CCmdUI *item);
    afx_msg void OnNoInstruments();
    afx_msg void OnUpdateNoInstruments(CCmdUI *item);
    afx_msg void OnChaseView();
    afx_msg void OnUpdateChaseView(CCmdUI *item);
    afx_msg void OnCockpitView();
    afx_msg void OnUpdateCockpitView(CCmdUI *item);
    afx_msg void OnOutsideView();
    afx_msg void OnUpdateOutsideView(CCmdUI *item);
    afx_msg void OnMultiplayerGame();
    afx_msg void OnUpdateMultiplayerGame(CCmdUI *item);
    afx_msg void OnMissionFilm();
    afx_msg void OnUpdateMissionFilm(CCmdUI *item);
    afx_msg void OnWebPage();
    afx_msg void OnUpdateWebPage(CCmdUI *item);
    afx_msg void OnLabels();
    afx_msg void OnUpdateLabels(CCmdUI *item);
    DECLARE_MESSAGE_MAP()
};
#endif
