/* The Windows side of Hellbender, in C++ on MFC 4.1: its classes, and what it uses of the game's C files */
#ifndef APP_H
#define APP_H
#include <afxwin.h>
#include <afxext.h>
#include <afxdlgs.h>
#include <afxcmn.h>
#include <afxpriv.h>

typedef struct {
    int kind;
    char pilot[20], name[20];
    int number, unknown30, unknown34, kills, deaths, version, team, ship, game;
    char level[20];
    int flags, unused68, dead;
} NETPLAYER;
typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;

/* The game as a document: all it holds is the name of the file that the game was saved in */
class CTRIDoc : public CDocument
{
protected:
    CTRIDoc();
    DECLARE_DYNCREATE(CTRIDoc)
    friend class CTRIDocTemplate;
    friend class CHellbenderApp;

public:
    char fileName[256];

    virtual ~CTRIDoc();
    virtual BOOL OnNewDocument();
    virtual void Serialize(CArchive &archive);
    virtual BOOL CanCloseFrame(CFrameWnd *frame);
    virtual void getName(char *name);
    virtual void clearName();
    virtual void setName(char *name);
    virtual void restoreGame();
    virtual void saveGame();

protected:
    afx_msg void OnPauseGame();
    afx_msg void OnUpdatePauseGame(CCmdUI *item);
    afx_msg void OnUpdateEndGame(CCmdUI *item);
    afx_msg void OnEndGame();
    afx_msg void OnUpdateSaveGame(CCmdUI *item);
    afx_msg void OnUpdateSaveGameAs(CCmdUI *item);
    afx_msg void OnUpdateResumeGame(CCmdUI *item);
    afx_msg void OnResumeGame();
    afx_msg void OnSaveGame();
    afx_msg void OnSaveGameAs();
    DECLARE_MESSAGE_MAP()
};

class CTRICommandLine;
class CPicture;
class CDisplayWnd;
class CPicturePalette;
class CTRIDocTemplate;
class CTRIWnd;

/* A ring of numbers. The keys that were let go wait in one until the game has seen them */
class CKeyQueue
{
public:
    int *items, head, tail, size;

    CKeyQueue(int count);
    virtual ~CKeyQueue();
    void allocate();
    void release();
    void add(int item);
    void clearKeys();
};

/* ours: nothing uses it */
class CTRIThread : public CWinThread
{
public:
    CTRIThread(AFX_THREADPROC function, LPVOID parameter);
};

/* The program without what is Hellbender's own: window, idle time, options, start and end. ours: the names of its functions
   and variables; those that do nothing here and are not known keep their number in the vtable */
class CTRIApp : public CWinApp
{
public:
    int idleTime, unused1, demoDelay, atTitle, lastTime, ready, unused2[5];
    CPicture *title;
    CPicturePalette *titlePalette;
    CDocument *document;
    CWnd *busyWindow;
    CObList *captions;
    CTRIDocTemplate *documentTemplate;
    char registryKey[32];
    int windowHidden, command;

    CTRIApp();
    virtual BOOL InitApplication();
    virtual BOOL InitInstance();
    virtual int Run();
    virtual BOOL PreTranslateMessage(MSG *message);
    virtual BOOL PumpMessage();
    virtual BOOL OnIdle(LONG count);
    virtual int ExitInstance();

    virtual void doCommand();
    virtual int setUp();
    virtual void prepare();
    virtual void setDirectory();
    virtual void start();
    virtual void warnWrongColors();
    virtual void loadMenuBackground();
    virtual void playTitleMusic();
    virtual void deleteTitle();
    virtual void showFrame();
    virtual void playFirstDemo(int number);
    virtual int isTypedKey(MSG *message);
    virtual void loseFocus(CWnd *);
    virtual void setActive(int on);
    virtual void showBusy();
    virtual void endBusy();
    virtual void askOptions(int page);
    virtual void playMusic();
    virtual CDocument *getDocument();
    virtual CFrameWnd *makeMainWindow();
    virtual CWnd *getMainWindow();
    virtual HWND getViewWindow();
    virtual void getWindowSize(int *width, int *height);
    virtual void viewMade(CWnd *frame);
    virtual void viewClosed();
    virtual int isWindowHidden();
    virtual void v66(int);
    virtual int isFullScreen();
    virtual CDocument *openDocument();
    virtual void addTemplates();
    virtual void soundOff();
    virtual void soundOn();
    virtual void v72(int);
    virtual void v73();
    virtual void v74(int);
    virtual void v75(int);
    virtual int v76();
    virtual int v77();
    virtual void v78();
    virtual int hostGame();
    virtual int joinGame();
    virtual int waitAsHost();
    virtual int askSession();
    virtual int waitAsGuest();
    virtual int askPilot(int);
    virtual int acceptPlayer(int);
    virtual void addPlayer(NETPLAYER *player);
    virtual void removePlayer(int);
    virtual void v88();
    virtual void playNet(int);
    virtual void clearPlayers();
    virtual void leftNetGame();
    virtual void sessionLost();
    virtual void playVideo(char *name);
    virtual void message2029();
    virtual void beforeExit();
    virtual void beforeClose();
    virtual int askQuit(int);
    virtual int useCommandLine(CTRICommandLine *line);
    virtual void readCommandLine();
    virtual void closeHelp();

    static void makeSquares();
    unsigned freeMemory();
    void waitSeconds(int seconds);
    void findDisplayWindow();
    void addCaption(CTRIWnd *child);
    void drawCaptions();
    void setChecked(CWnd *dialog, int id, int on);
    void initListBox(CWnd *dialog, int id, char **items, int count, int first, int chosen);
    int readListBoxItem(CWnd *dialog, int id);
    void fillCombo(CWnd *dialog, int id, char **items, int count, int first, int chosen);
    int getComboItem(CWnd *dialog, int id);
    int isChecked(CWnd *dialog, int id);
    void setResolution(int resolution);
    void setDisplay(int display);
    void resetIdleTime();
    void nameCheats();
    void sizeWindow();
    void getTitle(CPicture **picture, CPicturePalette **palette);
    int ignoresMessages();

    afx_msg void OnAppAbout();
    afx_msg void OnUpdateAppAbout(CCmdUI *item);
    afx_msg void OnUpdateMute(CCmdUI *item);
    afx_msg void OnMute();
    afx_msg void OnUpdateHighScores(CCmdUI *item);
    afx_msg void OnHighScores();
    afx_msg void OnExit();
    afx_msg void OnUpdateFullScreen(CCmdUI *item);
    afx_msg void OnFullScreen();
    afx_msg void OnUpdateCheat(CCmdUI *item);
    afx_msg void OnCheatInvincible();
    afx_msg void OnCheatPlanet1();
    afx_msg void OnCheatPlanet2();
    afx_msg void OnCheatPlanet3();
    afx_msg void OnCheatPlanet4();
    afx_msg void OnCheatPlanet5();
    afx_msg void OnCheatPlanet6();
    afx_msg void OnCheatPlanet7();
    afx_msg void OnCheatPlanet8();
    afx_msg void OnCheatPlanet9();
    afx_msg void OnCheatDispersionCannon();
    afx_msg void OnCheatShields();
    afx_msg void OnCheatWeapon2();
    afx_msg void OnCheatRapidFireLaser();
    afx_msg void OnCheatDeadOnMissile();
    afx_msg void OnCheatCruiseMissile();
    afx_msg void OnCheatViperMissile();
    afx_msg void OnCheatClusterMissile();
    afx_msg void OnCheatMirvMissile();
    afx_msg void OnCheatGuidedMirv();
    afx_msg void OnCheatFloatingMine();
    afx_msg void OnCheatNextLevel();
    afx_msg void OnCheatHover();
    afx_msg void OnCheatAfterburner();
    afx_msg void OnCheatOscilloscope();
    afx_msg void OnCheatTurbo();
    afx_msg void OnCheatFrameRate();
    afx_msg void OnCheatWeapons();
    afx_msg void OnUpdateExit(CCmdUI *item);
    afx_msg void OnOptions();
    afx_msg void OnUpdateOptions(CCmdUI *item);
    afx_msg void OnUpdateSizeWindow(CCmdUI *item);
    afx_msg void OnHostGame();
    afx_msg void OnUpdateHostGame(CCmdUI *item);
    afx_msg void OnJoinGame();
    afx_msg void OnUpdateJoinGame(CCmdUI *item);
    void dumpViewSize();
    DECLARE_MESSAGE_MAP()
};
extern CTRIApp *theGame;

/* The window's inside that shows the game's picture */
/* The window that shows the whole screen without DirectDraw */
class CDisplayWnd : public CButton
{
public:
    int shown;

    CDisplayWnd();
    virtual ~CDisplayWnd();
    virtual void DrawItem(DRAWITEMSTRUCT *item);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnPaint();
    DECLARE_MESSAGE_MAP()
};

/* The view: the picture of the game in its window */
class CTRIView : public CView
{
protected:
    CTRIView();
    DECLARE_DYNCREATE(CTRIView)

public:
    HWND display;
    int shown;

    virtual ~CTRIView();
    void openDisplay();
    HWND getDisplay();
    virtual void OnDraw(CDC *dc);

protected:
    virtual BOOL OnPreparePrinting(CPrintInfo *info);
    virtual void OnBeginPrinting(CDC *dc, CPrintInfo *info);
    virtual void OnEndPrinting(CDC *dc, CPrintInfo *info);
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    afx_msg void OnRButtonDown(UINT flags, CPoint point);
    afx_msg void OnPaletteChanged(CWnd *focus);
    afx_msg BOOL OnQueryNewPalette();
    DECLARE_MESSAGE_MAP()
};

/* Keeps the one document of the program */
class CTRIDocTemplate : public CMultiDocTemplate
{
public:
    CTRIDoc *onlyDocument;

    CTRIDocTemplate(UINT id, CRuntimeClass *document, CRuntimeClass *frame, CRuntimeClass *view);
    void setView(CRuntimeClass *view);
    virtual void closeViews();
    virtual void openView();
    virtual CDocument *CreateNewDocument();
    CDocument *getDocument();
};

/* The window that the game's view fills inside the main window */
/* The bar at the lower edge with its four pictures, which open the options. ours: nothing makes one */
class CTRIStatusBar : public CControlBar
{
    DECLARE_DYNCREATE(CTRIStatusBar)
public:
    CTRIStatusBar();
    virtual ~CTRIStatusBar();
    BOOL Create(CWnd *parent, DWORD style, UINT id);
    virtual void OnUpdateCmdUI(CFrameWnd *target, BOOL disable);
    virtual CSize CalcFixedLayout(BOOL stretch, BOOL horizontal);
    virtual void DoPaint(CDC *dc);
    virtual void drawPictures(CDC *dc, RECT *rect, int right);
    virtual void pressed(int page);

protected:
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    DECLARE_MESSAGE_MAP()
};

class CTRIWnd : public CMDIChildWnd
{
    DECLARE_DYNCREATE(CTRIWnd)
public:
    CTRIWnd();
    virtual ~CTRIWnd();
    void openDisplay();
    HWND getDisplay();
    virtual BOOL PreCreateWindow(CREATESTRUCT &create);
    virtual void OnUpdateFrameMenu(BOOL active, CWnd *window, HMENU menu);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnPaint();
    afx_msg void OnGetMinMaxInfo(MINMAXINFO *info);
    afx_msg void OnSize(UINT type, int width, int height);
    DECLARE_MESSAGE_MAP()
};

/* The main window */
class CMainFrame : public CMDIFrameWnd
{
    DECLARE_DYNAMIC(CMainFrame)

public:
    LONG (WINAPI *changeDisplay)(DEVMODE *mode, DWORD flags);
    int fillsScreen, unused1, style, exStyle, clientStyle, clientExStyle, modeChanged, filledScreen, changing, unused2, unused3[64], maximized;

    CMainFrame();
    virtual ~CMainFrame();
    virtual BOOL PreCreateWindow(CREATESTRUCT &create);
    virtual BOOL PreTranslateMessage(MSG *message);
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    virtual BOOL LoadFrame(UINT id, DWORD style, CWnd *parent, CCreateContext *context);
    virtual void OnUpdateFrameTitle(BOOL add);
    virtual void fillScreen(int changeMode);
    virtual void leaveScreen();
    virtual void v66();
    virtual void v67();
    virtual int isChanging();
    virtual void setChanging(int on);
    virtual void showAgain();
    virtual void v71(int);
    virtual int changeStyle(HWND hwnd, DWORD remove, DWORD add, UINT flags);
    virtual int changeExStyle(HWND hwnd, DWORD remove, DWORD add, UINT flags);
    virtual int isFullScreen();
    virtual int v75();
    virtual void v76(int);
    virtual void fitView();
    virtual void hideEdge();
    virtual void showEdge();
    virtual void forgetFullScreen();
    virtual int changeLong(HWND hwnd, int index, DWORD remove, DWORD add, UINT flags);
    void splitMenuText(CDC *dc, char *text, char *plain, int *key, int *left, int *height, int *width);

protected:
    afx_msg int OnCreate(CREATESTRUCT *create);
    afx_msg void OnWindowNew();
    afx_msg void OnActivateApp(BOOL active, HTASK task);
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    afx_msg void OnRButtonDown(UINT flags, CPoint point);
    afx_msg void OnClose();
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO *info);
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg int OnMouseActivate(CWnd *desktop, UINT hitTest, UINT message);
    afx_msg void OnMeasureItem(int id, MEASUREITEMSTRUCT *item);
    afx_msg void OnDrawItem(int id, DRAWITEMSTRUCT *item);
    afx_msg LRESULT OnMenuChar(UINT letter, UINT flags, CMenu *menu);
    afx_msg BOOL OnHelpInfo(HELPINFO *info);
    afx_msg void OnHelp();
    DECLARE_MESSAGE_MAP()
};

/* What was written behind the program's name: /? /J:address, or a saved game */
class CTRICommandLine : public CCommandLineInfo
{
public:
    char address[32];
    int lobbyKind, unused, wasOption;

    CTRICommandLine();
    virtual void ParseParam(const char *text, BOOL option, BOOL last);
};

/* The window about the game; with another list of credits when it is given one */
class CAboutDialog : public CDialog
{
public:
    int credits;
    CStatic product;

    CAboutDialog();
    CAboutDialog(int credits);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    afx_msg void OnCredits();
    DECLARE_MESSAGE_MAP()
};

/* A palette with the colors of a bitmap */
class CPicturePalette : public CPalette
{
public:
    LOGPALETTE *colors;

    CPicturePalette();
    virtual ~CPicturePalette();
    BOOL make(BITMAPINFO *info);
    int countEntries();
    int makeIdentity();
    int mixWithSystem();
    int nearest(COLORREF color);
    static int isNotCore(BITMAPINFOHEADER *head);
    static int countColors(BITMAPINFOHEADER *head);
};

/* A bitmap whose points the program can reach */
class CPicture : public CObject
{
public:
    DIBSECTION section;
    int unused;
    CBitmap bitmap;
    unsigned char *bits;
    int unused1[2], topDown;

    CPicture();
    virtual ~CPicture();
    int load(char *name, CPicturePalette *palette, unsigned flags);
    int make(BITMAPINFO *info, int usage);
    void fill(unsigned char color);
    void fill(int left, int top, int right, int bottom, unsigned char color);
    void drawMasked(CPicture *to, RECT *rect, int mask);
    void drawMasked(CPicture *to, int x, int y, int width, int height, int mask);
    void drawMasked(CPicture *to, RECT *rect, POINT *from, int mask);
    void drawMasked(CPicture *to, int x, int y, int width, int height, int fromX, int fromY, int mask);
    void drawShape(CPicture *to, int x, int y, int width, int height, int fromX, int fromY, unsigned char color, int mask, int all);
    void draw(CPicture *to, RECT *rect);
    void draw(CPicture *to, int x, int y, int width, int height);
    void draw(CPicture *to, RECT *rect, POINT *from);
    void draw(CPicture *to, int x, int y, int width, int height, int fromX, int fromY);
    void stretch(CDC *dc, RECT *to, DWORD rop);
    void show(CDC *dc, RECT *to, DWORD rop);
    void show(CDC *dc, int x, int y, int width, int height, DWORD rop);
    void show(CDC *dc, RECT *to, POINT *from, DWORD rop);
    void show(CDC *dc, int x, int y, int width, int height, int fromX, int fromY, DWORD rop);
    int unusedColor();
    int lineBytes();
};

/* What the menus say */
enum { MENU_NEW_GAME = 32771, MENU_END_GAME, MENU_RESUME, MENU_PAUSE = 32775, MENU_SAVE = 32831, MENU_SAVE_AS };
enum { SAVE_FILTER = 130 };

extern "C" {
extern int squares[512];
extern char windowTitle[];
extern HWND mainWindow;
void createFilmBitmap(void);
void readTitle(void);
extern unsigned char keys[128];
extern char programDirectory[256], programName[], saveFileName[], resumeFileName[], previousDirectory[];
extern char productOwner[256], productCompany[256], productId[256];
extern int soundFlag, musicFlag, muteFlag, noSoundBoard, showDemoFlag, demoPlaying, pictureShown, aspectRatio;
extern int gamePIXX, gamePIXY, screenWidth, screenHeight, physicalMemory, freePageFile, checkedColors, hosting, unusedNet;
extern int attractMode, levelRunning, inNetGame, frameTime, movieOpen, moviePlaying, fullScreen, quitFlag, briefing;
extern int windowsVersion, winGFlag, directDrawFlag, displayDevices, preferredDisplay, autoFullScreen, pixelDoubleBlit;
extern int useDirect3D, usedDirect3D, resolution, wideScreen, displayMode, desktopWidth, wasWindow, appActive, titleShown;
extern void *frameBits, *filmBits;
extern unsigned char *frameBuffer;
extern struct IDirectPlay *joinedGame;
extern HWND window, displayDib, movieParent;
extern HDC frameDC;
extern HANDLE soundThreadHandle, winG;
extern HCURSOR arrowCursor;
extern HPALETTE palette;
extern HINSTANCE instance;
extern WNDPROC oldDisplayProc;
extern CWnd *viewWindow;
extern struct FRAMEINFO { BITMAPINFOHEADER head; RGBQUAD colors[256]; } frameInfo;
extern char *cheatCodes[];
extern int (__stdcall *lpfnWinGBitBlt)(HDC, int, int, int, int, HDC, int, int);
extern int (__stdcall *lpfnWinGStretchBlt)(HDC, int, int, int, int, HDC, int, int, int, int);
extern FARPROC lpfnWinGRecommendDIBFormat, lpfnWinGCreateBitmap, lpfnWinGCreateDC, lpfnWinGSetDIBColorTable;
extern void *smack, *smackBuffer;
void toggleFullScreenMode(void);
void setDisplay(int mode);
void bufferKey(int key);
void bufferScan(int key);
char typedKey(unsigned char key);
void playSavedGame(char *name);
void error(char *format, ...);
void waitIdle(void);
void waitNoKey(void);
void readIni(void);
void writeIni(void);
int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id);
void readProductId(void);
int readRegistryText(char *key, char *name, char *instead, char *to, int length);
void initPod(void);
void pageFlip(void);
int getTime(void);
int findDirect3D(void);
void closeDirect3D(void);
int startDirectDraw(void);
void stopDirectDraw(void);
int flipDirect3D(void);
void gameMain(void);
void openCdAudio(void);
void stopCd(void);
void shutdownGame(void);
void deleteFrame(void);
void makeFrame(int width, int height);
void netStart(void);
void netEnd(void);
int leaveNet(void);
void updateFilm(void);
void clearFrame(void);
void redrawCockpit(void);
void setScreenSize(int width, int height);
void setWindowSize(int left, int top, int right, int bottom);
void setMenuMode(void);
void renewBitmap(void);
void resizeWindow(void);
void setViewZoom(void);
void setPalette(void);
void loadPalette(char *name);
void drawText(char *text, int x, int y);
void loadMod(char *name);
void startMusic(void);
void stopMusic(void);
void endBusy(void);
void closeMovie(HWND hwnd);
void playVideo(char *kind, char *name);
void processCheatCodes(int cheat);
void showFilmDirect(void);
void showFilmTall(void);
void showFilmLow(void);
void copyTall(void);
FILE *openFile(char *folder, char *name, char *mode);
void __cdecl SmackClose(void *smack);
void __cdecl SmackBufferClose(void *buffer);
int musicThread(void);
LRESULT CALLBACK displayDibProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
}
#endif
