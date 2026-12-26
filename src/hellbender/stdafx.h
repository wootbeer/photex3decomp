/* What all files with MFC begin with, as one precompiled header. The names are the ones Visual C++ gives them.
   That there was one, with the game's own classes in it, shows in the order of the code: the functions that only stand in
   headers come behind each file's own, first the ones the compiler makes for the file's classes, then those of MFC */
#ifndef STDAFX_H
#define STDAFX_H
/* As Visual C++'s wizard writes it: fewer names from Windows' headers. That it was there shows in the order of the compiler's
   table of names: only with it are InitInstance, PumpMessage and the functions with KillTimer all right at once */
#define VC_EXTRALEAN
#include "app.h"
#include "ui.h"
#include "options.h"
#include "keydlg.h"
#include "dplay.h"
#include "netdlg.h"
#include "caption.h"
#include "hellapp.h"
#endif
