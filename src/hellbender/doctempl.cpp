/* What makes the document with its window and its view. The game has one of them */
#include "stdafx.h"

CTRIDocTemplate::CTRIDocTemplate(UINT id, CRuntimeClass *document, CRuntimeClass *frame, CRuntimeClass *view)
    : CMultiDocTemplate(id, document, frame, view)
{
    onlyDocument = 0;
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

    if (!onlyDocument)
        return;
    autoDelete = onlyDocument->m_bAutoDelete;
    onlyDocument->m_bAutoDelete = 0;
    while (!onlyDocument->m_viewList.IsEmpty()) {
        frame = ((CView *)onlyDocument->m_viewList.GetHead())->GetParentFrame();
        onlyDocument->PreCloseFrame(frame);
        frame->DestroyWindow();
        theGame->viewClosed();
    }
    onlyDocument->m_bAutoDelete = autoDelete;
}

/* Opens a new window for the document */
void CTRIDocTemplate::openView()
{
    int autoDelete, width, height;
    LONG exStyle, newExStyle;
    CFrameWnd *frame;
    CMainFrame *main;
    HWND client;

    if (!onlyDocument)
        return;
    closeViews();
    autoDelete = onlyDocument->m_bAutoDelete;
    onlyDocument->m_bAutoDelete = 0;
    frame = CMultiDocTemplate::CreateNewFrame(onlyDocument, 0);
    onlyDocument->m_bAutoDelete = autoDelete;
    main = (CMainFrame *)theGame->getMainWindow();
    if (main) {
        theGame->getWindowSize(&width, &height);
        frame->SetWindowPos(0, -2, -2, width + 6, height + 4, SWP_NOZORDER);
        if (main->isFullScreen() && windowsVersion >= 0x400) {
            client = main->m_hWndMDIClient;
            exStyle = GetWindowLong(client, GWL_EXSTYLE);
            newExStyle = exStyle & ~WS_EX_CLIENTEDGE;
            if (newExStyle != exStyle) {
                SetWindowLong(client, GWL_EXSTYLE, newExStyle);
                ::SetWindowPos(client, 0, 0, 0, 0, 0,
                               SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOREPOSITION / 2);
            }
        }
    }
    InitialUpdateFrame(frame, onlyDocument, TRUE);
    theGame->viewMade(frame);
}

CDocument *CTRIDocTemplate::CreateNewDocument()
{
    CDocument *document = CMultiDocTemplate::CreateNewDocument();

    if (document)
        onlyDocument = (CTRIDoc *)document;
    return document;
}

CDocument *CTRIDocTemplate::getDocument()
{
    return onlyDocument;
}
