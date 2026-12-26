/* What is Hellbender's own of the application; app.h could serve other games */
#ifndef HELLAPP_H
#define HELLAPP_H
#include "app.h"

enum {
    MENU_NET_GAME = 32819, MENU_CHASE_OFF = 32824, MENU_CHASE_NEAR = 32825, MENU_CHASE_FAR = 32826,
    MENU_COCKPIT_2 = 32827, MENU_COCKPIT_1 = 32828, MENU_COCKPIT_0 = 32829, MENU_MISSION_FILM = 32834, MENU_WEB_PAGE = 32835,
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
    virtual int v85(int number);
    virtual void addPlayer(NETPLAYER *player);
    virtual void playNet(int terms);
    virtual void clearPlayers();
    virtual void v96();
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
    afx_msg void OnCockpit2();
    afx_msg void OnUpdateCockpit2(CCmdUI *item);
    afx_msg void OnCockpit1();
    afx_msg void OnUpdateCockpit1(CCmdUI *item);
    afx_msg void OnCockpit0();
    afx_msg void OnUpdateCockpit0(CCmdUI *item);
    afx_msg void OnChaseNear();
    afx_msg void OnUpdateChaseNear(CCmdUI *item);
    afx_msg void OnChaseOff();
    afx_msg void OnUpdateChaseOff(CCmdUI *item);
    afx_msg void OnChaseFar();
    afx_msg void OnUpdateChaseFar(CCmdUI *item);
    afx_msg void OnNetGame();
    afx_msg void OnUpdateNetGame(CCmdUI *item);
    afx_msg void OnMissionFilm();
    afx_msg void OnUpdateMissionFilm(CCmdUI *item);
    afx_msg void OnWebPage();
    afx_msg void OnUpdateWebPage(CCmdUI *item);
    afx_msg void OnLabels();
    afx_msg void OnUpdateLabels(CCmdUI *item);
    DECLARE_MESSAGE_MAP()
};
#endif
