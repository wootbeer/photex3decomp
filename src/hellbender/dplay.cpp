/* The dialogs that open a game over a network: with which service, which game to join, or the name of a new one */
#include "stdafx.h"
#include "netgame.h"

enum { TIMER_SESSIONS = 'sess' };

extern "C" {
extern char callsign[], netLongName[];
}

CJoinDialog::CJoinDialog(CWnd *parent) : CDialog(172, parent)
{
}

CJoinDialog::CJoinDialog(UINT id, CWnd *parent) : CDialog(id, parent)
{
}

void CJoinDialog::DoDataExchange(CDataExchange *exchange)
{
}

BEGIN_MESSAGE_MAP(CJoinDialog, CDialog)
    ON_LBN_SELCHANGE(1042, OnChoose)
    ON_LBN_DBLCLK(1042, OnOpen)
END_MESSAGE_MAP()

void CJoinDialog::OnOpen()
{
    if (((CListBox *)GetDlgItem(1042))->GetCurSel() >= 0)
        OnOK();
}

void CJoinDialog::OnOK()
{
    DirectPlayCreate(&services[((CListBox *)GetDlgItem(1042))->GetCurSel()].id, &joinedGame, 0);
    CDialog::OnOK();
}

void CJoinDialog::OnChoose()
{
    CListBox *list = (CListBox *)GetDlgItem(1042);
    CWnd *button = GetDlgItem(IDOK);

    if (list->GetCurSel() >= 0)
        button->EnableWindow(1);
    else
        button->EnableWindow(0);
}

BOOL CJoinDialog::OnInitDialog()
{
    CWnd *button;
    int i;
    CListBox *list;

    CDialog::OnInitDialog();
    serviceCount = 0;
    stopSearch = 0;
    if (!DirectPlayEnumerate(addService, 0)) {
        list = (CListBox *)GetDlgItem(1042);
        list->ResetContent();
        for (i = 0; i < serviceCount; i++)
            list->AddString(services[i].name);
        if (serviceCount > 0)
            list->SetCurSel(0);
        else {
            button = GetDlgItem(IDOK);
            button->EnableWindow(0);
        }
    }
    return 1;
}

CHostDialog::CHostDialog(CWnd *parent) : CDialog(209, parent)
{
    players = 8;
}

CHostDialog::CHostDialog(int number, CWnd *parent) : CDialog(209, parent)
{
    players = number;
}

CHostDialog::CHostDialog(int number, UINT id, CWnd *parent) : CDialog(id, parent)
{
    players = number;
}

void CHostDialog::DoDataExchange(CDataExchange *exchange)
{
}

BEGIN_MESSAGE_MAP(CHostDialog, CDialog)
    ON_LBN_SELCHANGE(1042, OnChoose)
    ON_LBN_DBLCLK(1042, OnOpen)
END_MESSAGE_MAP()

BOOL CHostDialog::OnInitDialog()
{
    int i;
    CString text;
    CListBox *list;
    CWnd *button;

    CDialog::OnInitDialog();
    serviceCount = 0;
    stopSearch = 0;
    if (!DirectPlayEnumerate(addService, 0)) {
        list = (CListBox *)GetDlgItem(1042);
        list->ResetContent();
        for (i = 0; serviceCount > i; i++)
            list->AddString(services[i].name);
        if (serviceCount > 0)
            list->SetCurSel(0);
        else {
            button = GetDlgItem(IDOK);
            button->EnableWindow(0);
        }
    }
    text.LoadString(11000);
    CWnd *edit = GetDlgItem(1043);
    edit->SetWindowText(text);
    return 1;
}

void CHostDialog::OnOK()
{
    startService(&services[((CListBox *)GetDlgItem(1042))->GetCurSel()].id);
    if (joinedGame) {
        memset(&session, 0, sizeof session);
        CWnd *edit = GetDlgItem(1043);
        edit->GetWindowText(session.szSessionName, 32);
        session.dwSize = sizeof session;
        session.guidSession = gameGuid;
        session.dwMaxPlayers = players;
        session.dwFlags = DPOPEN_CREATESESSION;
        joinedGame->Open(&session);
        createOwnPlayer(&ownId, callsign, netLongName);
        addNetPlayer(ownId, callsign, netLongName);
    }
    CDialog::OnOK();
}

void CHostDialog::OnChoose()
{
    CListBox *list = (CListBox *)GetDlgItem(1042);
    CWnd *button = GetDlgItem(IDOK);

    if (list->GetCurSel() >= 0)
        button->EnableWindow(1);
    else
        button->EnableWindow(0);
}

void CHostDialog::OnOpen()
{
    CListBox *list = (CListBox *)GetDlgItem(1042);
    CWnd *name = GetDlgItem(1043);

    if (list->GetCurSel() >= 0 && name->GetWindowTextLength() > 0)
        OnOK();
}

CSessionDialog::CSessionDialog(CWnd *parent) : CDialog(211, parent)
{
}

CSessionDialog::CSessionDialog(UINT id, CWnd *parent) : CDialog(id, parent)
{
}

void CSessionDialog::DoDataExchange(CDataExchange *exchange)
{
}

BEGIN_MESSAGE_MAP(CSessionDialog, CDialog)
    ON_LBN_SELCHANGE(1047, OnChoose)
    ON_LBN_DBLCLK(1047, OnOpen)
    ON_WM_TIMER()
END_MESSAGE_MAP()

BOOL CSessionDialog::OnInitDialog()
{
    DPSESSIONDESC wanted;
    CListBox *list;
    CWnd *button;
    int i;

    CDialog::OnInitDialog();
    sessionCount = 0;
    memset(&wanted, 0, sizeof wanted);
    wanted.dwSize = sizeof wanted;
    wanted.guidSession = gameGuid;
    stopSearch = 0;
    if (!joinedGame->EnumSessions(&wanted, 1000, addSession, 0, DPENUMSESSIONS_AVAILABLE)) {
        list = (CListBox *)GetDlgItem(1047);
        list->ResetContent();
        for (i = 0; i < sessionCount; i++)
            list->AddString(sessions[i].szSessionName);
        if (sessionCount > 0)
            list->SetCurSel(0);
        else {
            button = GetDlgItem(IDOK);
            button->EnableWindow(0);
        }
    }
    timer = ::SetTimer(m_hWnd, TIMER_SESSIONS, 500, 0);
    return 1;
}

void CSessionDialog::OnChoose()
{
    CListBox *list = (CListBox *)GetDlgItem(1047);
    CWnd *button = GetDlgItem(IDOK);

    if (list->GetCurSel() >= 0)
        button->EnableWindow(1);
    else
        button->EnableWindow(0);
}

void CSessionDialog::OnOK()
{
    int chosen;

    chosen = ((CListBox *)GetDlgItem(1047))->GetCurSel();
    sessions[chosen].dwFlags = DPOPEN_OPENSESSION;
    if (!joinedGame->Open(&sessions[chosen])) {
        session = sessions[chosen];
        createOwnPlayer(&ownId, callsign, netLongName);
        addNetPlayer(ownId, callsign, netLongName);
    }
    CDialog::OnOK();
}

void CSessionDialog::OnOpen()
{
    if (((CListBox *)GetDlgItem(1047))->GetCurSel() >= 0)
        OnOK();
}

/* Looks for games again */
void CSessionDialog::OnTimer(UINT id)
{
    DPSESSIONDESC wanted;
    CListBox *list;
    CWnd *button;
    int i, chosen;

    if (id == TIMER_SESSIONS) {
        sessionCount = 0;
        memset(&wanted, 0, sizeof wanted);
        wanted.dwSize = sizeof wanted;
        wanted.guidSession = gameGuid;
        stopSearch = 0;
        if (!joinedGame->EnumSessions(&wanted, 1000, addSession, 0, DPENUMSESSIONS_AVAILABLE)) {
            list = (CListBox *)GetDlgItem(1047);
            button = GetDlgItem(IDOK);
            chosen = list->GetCurSel();
            list->ResetContent();
            for (i = 0; i < sessionCount; i++)
                list->AddString(sessions[i].szSessionName);
            if (sessionCount > 0) {
                if (chosen < sessionCount)
                    list->SetCurSel(chosen);
                else
                    list->SetCurSel(0);
                button->EnableWindow(1);
            } else
                button->EnableWindow(0);
        } else {
            list = (CListBox *)GetDlgItem(1047);
            button = GetDlgItem(IDOK);
            list->ResetContent();
            button->EnableWindow(0);
        }
    }
    CDialog::OnTimer(id);
}

int isInNetGame()
{
    return joinedGame != 0;
}
