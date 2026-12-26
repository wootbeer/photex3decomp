/* What a game over a network asks before it starts: with whom, and how */
class CJoinDialog : public CDialog
{
public:
    CJoinDialog(CWnd *parent = NULL);
    CJoinDialog(UINT id, CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

protected:
    afx_msg void OnChoose();
    afx_msg void OnOpen();
    DECLARE_MESSAGE_MAP()
};

class CHostDialog : public CDialog
{
public:
    int players;

    CHostDialog(CWnd *parent = NULL);
    CHostDialog(int players, CWnd *parent);
    CHostDialog(int players, UINT id, CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

protected:
    afx_msg void OnChoose();
    afx_msg void OnOpen();
    DECLARE_MESSAGE_MAP()
};

class CSessionDialog : public CDialog
{
public:
    UINT timer;

    CSessionDialog(CWnd *parent = NULL);
    CSessionDialog(UINT id, CWnd *parent);
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual BOOL OnInitDialog();
    virtual void OnOK();

protected:
    afx_msg void OnChoose();
    afx_msg void OnOpen();
    afx_msg void OnTimer(UINT id);
    DECLARE_MESSAGE_MAP()
};
