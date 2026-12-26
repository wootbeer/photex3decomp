/* What DllMain does in DPLAY.DLL. A C file: playInstance lies with the commons, which C++ does not have */
#include <windows.h>

extern CRITICAL_SECTION playLock;
HINSTANCE playInstance;

void startDirectPlayLibrary(HINSTANCE library)
{
    playInstance = library;
    InitializeCriticalSection(&playLock);
}

void stopDirectPlayLibrary(void)
{
    DeleteCriticalSection(&playLock);
}
