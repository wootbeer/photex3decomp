/* The dialogs for a game with others, the one of the title, and the credits. The names of the classes are ours */
#ifndef NETDLG_H
#define NETDLG_H
#include "ui.h"

/* 145: a mission to start with */
class CMissionDialog : public CUIDialog
{
public:
    CComboBox missions;

    CMissionDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();

    DECLARE_MESSAGE_MAP()
};

/* 502: how hard the game is to be */
class CDifficultyDialog : public CUIDialog
{
public:
    CUIComboBox levels;

    CDifficultyDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();

protected:
    afx_msg void OnTake();
    DECLARE_MESSAGE_MAP()
};

/* The button on which the ship turns */
class CShipButton : public CButton
{
public:
    int time, unused, turning;

    CShipButton();
    void setTurning(int on);
    int isTurning();
    virtual void DrawItem(DRAWITEMSTRUCT *item);
};

/* 174: waits for the other players */
class CWaitingDialog : public CUIDialog
{
public:
    CStatic text;
    CListBox list;

    CWaitingDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();

protected:
    afx_msg void OnTimer(UINT id);
    DECLARE_MESSAGE_MAP()
};

/* 245: the call sign and the real name */
class CPilotDialog : public CUIDialog
{
public:
    CEdit callSign, realName;

    CPilotDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()
};

/* 246: the ship to fly, and which ones the others have */
class CShipDialog : public CUIDialog
{
public:
    CButton button1, button2;
    CListBox list;
    CButton take;
    CShipButton ship;

    CShipDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();

protected:
    afx_msg void OnTimer(UINT id);
    afx_msg void OnTake();
    afx_msg void OnShip1();
    afx_msg void OnShip2();
    afx_msg void OnShip3();
    afx_msg void OnShip4();
    afx_msg void OnShip5();
    afx_msg void OnShip6();
    afx_msg void OnShip7();
    afx_msg void OnShip8();
    DECLARE_MESSAGE_MAP()
};

/* 249: the results of the game */
class CResultsDialog : public CUIDialog
{
public:
    CResultsDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()
};

/* 265: what to do, asked at the start */
class CTitleDialog : public CUIDialog
{
public:
    CUIText title, difficultyText, joystickText;
    CUIShapedButton restore, start, demo, quit, menu, multiplayer;
    CUICheckBox full;
    CUIComboBox difficulties, joysticks;
    int oldJoystick;

    CTitleDialog();
    virtual ~CTitleDialog();
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();
    virtual void loadPicture();
    virtual void takeSettings();

protected:
    afx_msg void OnDemo();
    afx_msg void OnRestore();
    afx_msg void OnMultiplayer();
    afx_msg void OnStart();
    afx_msg void OnMenu();
    DECLARE_MESSAGE_MAP()
};

/* 8011: the games that are open and the levels to choose for one's own */
class CNetGameDialog : public CUIDialog
{
public:
    CStatic openText;
    CUIRadioButton join, host;
    CStatic levelText, nameText;
    CButton frame;
    CListBox games;
    CEdit gameName;
    CComboBox levels;
    CEdit pilot;

    CNetGameDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();

protected:
    afx_msg void OnJoin();
    afx_msg void OnHost();
    afx_msg void OnBack();
    afx_msg void OnStart();
    afx_msg void OnTimer(UINT id);
    afx_msg void OnOpen();
    DECLARE_MESSAGE_MAP()
};

/* 12012: the players who gather for a game, with what they write */
class CGatherDialog : public CUIDialog
{
public:
    CButton start;
    CEdit typed;
    CListBox list;

    CGatherDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();
    virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);

protected:
    afx_msg void OnTimer(UINT id);
    afx_msg void OnBack();
    afx_msg void OnStart();
    DECLARE_MESSAGE_MAP()
};

/* 6017: chooses among the services that DirectPlay offers */
class CServiceDialog : public CUIDialog
{
public:
    CServiceDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnCancel();

protected:
    afx_msg void OnOpen();
    afx_msg void OnTake();
    afx_msg void OnChoose();
    DECLARE_MESSAGE_MAP()
};

/* 273: only a picture */
class CLogoDialog : public CDialog
{
public:
    CLogoDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual void OnOK();

    DECLARE_MESSAGE_MAP()
};

/* 501: the credits */
class CCreditsDialog : public CDialog
{
public:
    CListBox lines;

    CCreditsDialog(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()
};
#endif
