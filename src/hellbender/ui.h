/* Dialogs with a picture behind them, and the controls that draw themselves */
#ifndef UI_H
#define UI_H
#include <afxext.h>
#include <afxcoll.h>
#include "app.h"

/* The text of a control can say how it looks: "#name,number,number". These read such a text */
int readNumbers(char *text, CString &name, POINT *place);
int readNumbers(char *text, CString &name, POINT *place, int *number);
int readNumbers(char *text, CString &name, RECT *rect);
int readNumbers(char *text, CString &name, RECT *rect, int *number);

/* ours: all names of functions and variables; unused ones do nothing in this program */
class CUIDialog : public CDialog
{
    DECLARE_DYNCREATE(CUIDialog)
public:
    UINT id;
    char pictureName[20];
    CPicturePalette colors;
    CPicture picture;
    CObArray fonts, unused;
    int unused1, unused2;
    UINT timers[5];

    CUIDialog();
    CUIDialog(UINT id);
    virtual ~CUIDialog();
    virtual BOOL OnInitDialog();
    virtual void drawBackground(CDC *dc);
    virtual void loadPicture();
    virtual void addFont(char *name, int height);
    virtual CFont *getFont(int number);
    virtual void stopTimers();
    afx_msg void OnTake() { OnOK(); }
    afx_msg void OnLeave() { OnCancel(); }

protected:
    afx_msg void OnDestroy();
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg void OnContextMenu(CWnd *window, CPoint point);
    afx_msg BOOL OnHelpInfo(HELPINFO *info);
    DECLARE_MESSAGE_MAP()
};

/* The same as a view. No template of the program names it */
class CUIFormView : public CFormView
{
    DECLARE_DYNCREATE(CUIFormView)
public:
    UINT id;
    char pictureName[20];
    CPicturePalette colors;
    CPicture picture;
    CObArray fonts, unused;
    int unused1, unused2;
    UINT timers[5];

    CUIFormView();
    CUIFormView(UINT id);
    virtual ~CUIFormView();
    virtual void DoDataExchange(CDataExchange *exchange);
    virtual void OnInitialUpdate();
    virtual int v67();
    virtual void stopTimers();
    virtual void drawBackground(CDC *dc);
    virtual void loadPicture();
    virtual void addFont(char *name, int height);
    virtual CFont *getFont(int number);
    virtual void v73(int number);
    virtual void v74();
    virtual void v75(int number);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    DECLARE_MESSAGE_MAP()
};

/* What the window that gets a control's messages must know: the game stops its keys when the focus goes */
#define WINDOW_PROC(base) \
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam) \
    { \
        switch (message) { \
        case WM_KILLFOCUS: \
            theGame->loseFocus(this); \
            break; \
        case WM_HELPHITTEST: \
            return GetDlgCtrlID() | 0x80000000; \
        } \
        return base::WindowProc(message, wParam, lParam); \
    }

/* A button whose picture holds four states below each other: at rest, pressed, with the focus, switched off */
class CUIPictureButton : public CButton
{
public:
    CPicture *picture;
    CPicturePalette *colors;

    CUIPictureButton();
    virtual ~CUIPictureButton();
    WINDOW_PROC(CButton)
    virtual void DrawItem(DRAWITEMSTRUCT *item);
    virtual void load(char *name, CPicturePalette *palette);
    DECLARE_MESSAGE_MAP()
};

/* A text in a font and color of its own */
class CUIText : public CStatic
{
public:
    CFont *font;
    COLORREF color, background;
    UINT format;
    int transparent;
    CString text;
    int ready;

    CUIText();
    virtual ~CUIText();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
    virtual void set(CFont *font, COLORREF color, COLORREF background, UINT format, int transparent);

protected:
    afx_msg void OnPaint();
    DECLARE_MESSAGE_MAP()
};

class CUIEdit : public CEdit
{
public:
    CFont *font;
    COLORREF color, background, selected;

    CUIEdit();
    virtual ~CUIEdit();
    WINDOW_PROC(CEdit)
    virtual void set(CFont *font, COLORREF color, COLORREF background, COLORREF selected);

protected:
    afx_msg HBRUSH OnCtlColor(CDC *dc, CWnd *window, UINT kind);
    afx_msg void OnContextMenu(CWnd *window, CPoint point);
    DECLARE_MESSAGE_MAP()
};

class CUIComboBox : public CComboBox
{
public:
    CUIEdit *edit;
    CFont *font;
    int readOnly;
    COLORREF color, background, selected;

    CUIComboBox();
    virtual ~CUIComboBox();
    WINDOW_PROC(CComboBox)
    virtual void DrawItem(DRAWITEMSTRUCT *item);
    virtual void MeasureItem(MEASUREITEMSTRUCT *item);
    virtual int CompareItem(COMPAREITEMSTRUCT *item);
    virtual void set(CFont *font, COLORREF color, COLORREF background, COLORREF selected);
    virtual int setReadOnly(int on);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    DECLARE_MESSAGE_MAP()
};

class CUIListBox : public CListBox
{
public:
    CFont *font;
    COLORREF color, background, selected;

    CUIListBox();
    virtual ~CUIListBox();
    WINDOW_PROC(CListBox)
    virtual void DrawItem(DRAWITEMSTRUCT *item);
    virtual void MeasureItem(MEASUREITEMSTRUCT *item);
    virtual int CompareItem(COMPAREITEMSTRUCT *item);
    virtual void set(CFont *font, COLORREF color, COLORREF background, COLORREF selected);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    afx_msg HBRUSH CtlColor(CDC *dc, UINT kind);
    DECLARE_MESSAGE_MAP()
};

/* A picture button that shows what lies behind it where it has no picture */
class CUIShapedButton : public CUIPictureButton
{
public:
    CUIShapedButton();
    virtual ~CUIShapedButton();
    WINDOW_PROC(CUIPictureButton)
    virtual void load(char *name, CPicture *behind, CPicturePalette *palette);
    DECLARE_MESSAGE_MAP()
};

/* A switch with a text beside its picture, which holds five states */
class CUISwitch : public CButton
{
public:
    CPicture picture;
    CPicturePalette *colors;
    CFont *font;
    COLORREF color, background, offColor;
    UINT format;
    int transparent, stateHeight, stateWidth, down, ready;

    CUISwitch();
    virtual ~CUISwitch();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == WM_KILLFOCUS)
            theGame->loseFocus(this);
        return CButton::WindowProc(message, wParam, lParam);
    }
    virtual void DrawItem(DRAWITEMSTRUCT *item);
    virtual void load(char *name, CPicture *behind, CPicturePalette *palette, CFont *font, COLORREF color, COLORREF background,
        COLORREF offColor, UINT format, int transparent);
    void setDown(int on);

protected:
    afx_msg BOOL OnClicked();
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    DECLARE_MESSAGE_MAP()
};

/* One of several, of which one is down */
class CUIRadioButton : public CUISwitch
{
public:
    CUIRadioButton();
    virtual ~CUIRadioButton();
    WINDOW_PROC(CUISwitch)

protected:
    afx_msg BOOL OnClicked();
    DECLARE_MESSAGE_MAP()
};

/* Down and up in turn */
class CUICheckBox : public CUISwitch
{
public:
    CUICheckBox();
    virtual ~CUICheckBox();
    WINDOW_PROC(CUISwitch)

protected:
    afx_msg BOOL OnClicked();
    DECLARE_MESSAGE_MAP()
};

/* Only a picture */
class CUIPicture : public CButton
{
public:
    CPicture *picture;
    CPicturePalette *colors;
    int ready;

    CUIPicture();
    virtual ~CUIPicture();
    WINDOW_PROC(CButton)
    virtual void DrawItem(DRAWITEMSTRUCT *item);
    virtual void load(char *name, CPicturePalette *palette);
    DECLARE_MESSAGE_MAP()
};

class CUIShapedPicture : public CUIPicture
{
public:
    CUIShapedPicture();
    virtual ~CUIShapedPicture();
    virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
    {
        if (message == WM_KILLFOCUS)
            theGame->loseFocus(this);
        return CUIPicture::WindowProc(message, wParam, lParam);
    }
    virtual void load(char *name, CPicture *behind, CPicturePalette *palette);
    DECLARE_MESSAGE_MAP()
};

/* Where the film of the briefing runs */
class CUIFilm : public CButton
{
public:
    CUIFilm();
    virtual ~CUIFilm();
    virtual void DrawItem(DRAWITEMSTRUCT *item);

protected:
    afx_msg BOOL OnEraseBkgnd(CDC *dc);
    DECLARE_MESSAGE_MAP()
};
#endif
