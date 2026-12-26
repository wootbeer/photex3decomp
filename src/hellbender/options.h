/* The pages of the options, and the sheet that holds them */
class CPageGame : public CPropertyPage
{
    DECLARE_DYNCREATE(CPageGame)
public:
    CPageGame();
    virtual ~CPageGame();
    CButton videos, demo;
    CEdit note;

    int take();

    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    virtual void OnOK();
    virtual void OnCancel();
    virtual BOOL OnKillActive();
    virtual void DoDataExchange(CDataExchange *exchange);

protected:
    afx_msg void OnVideos();
    DECLARE_MESSAGE_MAP()
};

class CPageGraphics : public CPropertyPage
{
    DECLARE_DYNCREATE(CPageGraphics)
public:
    CPageGraphics();
    virtual ~CPageGraphics();
    int oldTextures, oldShadows, oldDisplay;
    CButton direct3D, hand;

    int take();
    virtual BOOL OnInitDialog();
    virtual BOOL OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info);
    virtual BOOL OnApply();
    virtual void OnOK();
    virtual void OnCancel();
    virtual BOOL OnKillActive();
    virtual void DoDataExchange(CDataExchange *exchange);
    DECLARE_MESSAGE_MAP()
};

class CPageSound : public CPropertyPage
{
    DECLARE_DYNCREATE(CPageSound)
public:
    CPageSound();
    virtual ~CPageSound();
    int oldSize, oldBlocks, blocks, isOpen;
    CButton commentary;
    CStatic deviceText;
    CComboBox device;
    CButton music, frame, reset;
    CStatic boardText, sizeText, blocksText;
    CButton test;
    CComboBox format, count, size;
    CButton advanced, sound;
    CComboBox unused1, unused2;

    void enableAll();
    int take();
    void takeBuffers();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    virtual BOOL OnInitDialog();
    virtual BOOL OnApply();
    virtual void OnOK();
    virtual void OnCancel();
    virtual BOOL OnKillActive();
    virtual void DoDataExchange(CDataExchange *exchange);

protected:
    afx_msg void OnResetSound();
    afx_msg void OnTest();
    afx_msg void OnDestroy();
    afx_msg void OnAdvanced();
    DECLARE_MESSAGE_MAP()
};

class CPageControls : public CPropertyPage
{
    DECLARE_DYNCREATE(CPageControls)
public:
    CPageControls();
    virtual ~CPageControls();
    int oldJoystick, joystick;
    CStatic zoneText;
    CSliderCtrl zone;
    CButton useZone;

    int take();
    void showChoice();
    int showControlPanel();
    virtual BOOL OnInitDialog();
    virtual BOOL OnCmdMsg(UINT id, int code, void *extra, AFX_CMDHANDLERINFO *info);
    virtual BOOL OnApply();
    virtual void OnOK();
    virtual void OnCancel();
    virtual BOOL OnKillActive();
    virtual void DoDataExchange(CDataExchange *exchange);

protected:
    afx_msg void OnCalibrate();
    afx_msg void OnChooseJoystick();
    afx_msg void OnButtons();
    afx_msg void OnKeys();
    DECLARE_MESSAGE_MAP()
};

class CTRIProperties : public CPropertySheet
{
    DECLARE_DYNAMIC(CTRIProperties)
public:
    CTRIProperties(UINT id, CWnd *parent, UINT page);
    CTRIProperties(const char *title, CWnd *parent, UINT page);
    virtual ~CTRIProperties();
    virtual BOOL OnInitDialog();

protected:
    afx_msg void OnContextMenu(CWnd *window, CPoint point);
    afx_msg BOOL OnHelpInfo(HELPINFO *info);
    afx_msg void OnDefault();
    afx_msg void OnTake();
    DECLARE_MESSAGE_MAP()
};
