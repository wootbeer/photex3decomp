/* The dialogs that give the joystick's buttons and the keys their work */
#include "ui.h"

class CJoystickDialog : public CUIDialog
{
public:
    int buttons;

    CJoystickDialog(CWnd *parent = 0);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();
    virtual void DoDataExchange(CDataExchange *exchange);

protected:
    afx_msg void OnDefaults();
    afx_msg void OnChange();
    afx_msg void OnTimer(UINT id);
    DECLARE_MESSAGE_MAP()
};

class CKeyDialog : public CUIDialog
{
public:
    CKeyDialog(CWnd *parent = 0);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();
    virtual void DoDataExchange(CDataExchange *exchange);

protected:
    afx_msg void OnDefaults();
    afx_msg void OnChange();
    DECLARE_MESSAGE_MAP()
};
