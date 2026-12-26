/* What makes the document with its window and its view. The game has one of them */
#include "stdafx.h"

CTRIDocTemplate::CTRIDocTemplate(UINT id, CRuntimeClass *document, CRuntimeClass *frame, CRuntimeClass *view)
    : CMultiDocTemplate(id, document, frame, view)
{
    made = 0;
}

/* Not used */
void CTRIDocTemplate::setView(CRuntimeClass *view)
{
    m_pViewClass = view;
}

/* Closes the windows of the document, which itself stays */
void CTRIDocTemplate::closeViews()
{
    int autoDelete;
    CFrameWnd *frame;

    if (!made)
        return;
    autoDelete = made->m_bAutoDelete;
    made->m_bAutoDelete = 0;
    while (!made->m_viewList.IsEmpty()) {
        frame = ((CView *)made->m_viewList.GetHead())->GetParentFrame();
        made->PreCloseFrame(frame);
        frame->DestroyWindow();
        theGame->viewClosed();
    }
    made->m_bAutoDelete = autoDelete;
}

/* Opens a new window for the document */
void CTRIDocTemplate::openView()
{
    int autoDelete, width, height;
    LONG style, newStyle;
    CFrameWnd *frame;
    CMainFrame *main;
    HWND client;

    if (!made)
        return;
    closeViews();
    autoDelete = made->m_bAutoDelete;
    made->m_bAutoDelete = 0;
    frame = CMultiDocTemplate::CreateNewFrame(made, 0);
    made->m_bAutoDelete = autoDelete;
    main = (CMainFrame *)theGame->getMainWindow();
    if (main) {
        theGame->getWindowSize(&width, &height);
        frame->SetWindowPos(0, -2, -2, width + 6, height + 4, SWP_NOZORDER);
        if (main->isFullScreen() && windowsVersion >= 0x400) {
            client = main->m_hWndMDIClient;
            style = GetWindowLong(client, GWL_EXSTYLE);
            newStyle = style & ~WS_EX_CLIENTEDGE;
            if (newStyle != style) {
                SetWindowLong(client, GWL_EXSTYLE, newStyle);
                ::SetWindowPos(client, 0, 0, 0, 0, 0,
                               SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOREPOSITION / 2);
            }
        }
    }
    InitialUpdateFrame(frame, made, TRUE);
    theGame->viewMade(frame);
}

CDocument *CTRIDocTemplate::CreateNewDocument()
{
    CDocument *document = CMultiDocTemplate::CreateNewDocument();

    if (document)
        made = (CTRIDoc *)document;
    return document;
}

CDocument *CTRIDocTemplate::getDocument()
{
    return made;
}
