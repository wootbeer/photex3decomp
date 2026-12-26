/* What all files with MFC begin with, as one precompiled header. The names are the ones Visual C++ gives them.
   That there was one, with the game's own classes in it, shows in the order of the code: the functions that only stand in
   headers come behind each file's own, first the ones the compiler makes for the file's classes, then those of MFC */
#ifndef STDAFX_H
#define STDAFX_H
/* As Visual C++'s wizard writes it for a program with OLE automation and sockets. The names in it show in the order of the
   compiler's table: with VC_EXTRALEAN far more functions are right without a filler than without it, among them all with
   KillTimer. That afxdisp.h and afxsock.h were there is likely: of 30 sets of MFC's headers these two give the most */
#define VC_EXTRALEAN
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>
#include <afxsock.h>

#include "app.h"
#include "ui.h"
#include "options.h"
#include "keydlg.h"
#include "dplay.h"
#include "netdlg.h"
#include "caption.h"
#include "hellapp.h"
#endif
