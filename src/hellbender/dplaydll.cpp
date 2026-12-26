/* What is DPLAY.DLL elsewhere: the DirectPlay object that the game talks to. It checks what it gets, and hands each call on to the
   object of a service (DPWSOCK.DLL, DPSERIAL.DLL, DPSOCKET.DLL), which lie in the game's folder "system".
   Microsoft's own code, it seems, that was compiled into the game with these places changed; written again here from the program */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "netgame.h"

#define SERVICES_KEY "Software\\Microsoft\\Hellbender\\Services"
#define MAGIC 0x4b797261                /* 'Kyra' */

#define ERROR_ALREADY MAKE_HRESULT(1, 0x877, 5)
#define ERROR_TOO_SMALL MAKE_HRESULT(1, 0x877, 30)
#define ERROR_EXCEPTION MAKE_HRESULT(1, 0x877, 90)
#define ERROR_FLAGS MAKE_HRESULT(1, 0x877, 120)
#define ERROR_OBJECT MAKE_HRESULT(1, 0x877, 130)
#define ERROR_NO_SERVICE MAKE_HRESULT(1, 0x877, 250)

typedef struct {
    DWORD dwSize, dwFlags, dwMaxBufferSize, dwMaxQueueSize, dwMaxPlayers, dwHundredBaud, dwLatency;
} DPCAPS;

enum { NAME = 20, LONGNAME = 52 };

/* The object of a service. Groups are players with a flag */
struct ServicePlay {
    virtual HRESULT WINAPI QueryInterface(REFIID id, void **object) = 0;
    virtual ULONG WINAPI AddRef() = 0;
    virtual ULONG WINAPI Release() = 0;
    virtual HRESULT WINAPI AddPlayerToGroup(DPID group, DPID player) = 0;
    virtual HRESULT WINAPI Close(DWORD flags) = 0;
    virtual HRESULT WINAPI CreatePlayer(DPID *id, char *name, char *longName, HANDLE *event, BOOL isPlayer) = 0;
    virtual HRESULT WINAPI DeletePlayerFromGroup(DPID group, DPID player) = 0;
    virtual HRESULT WINAPI DestroyPlayer(DPID id, BOOL isPlayer) = 0;
    virtual HRESULT WINAPI EnableNewPlayers(BOOL on) = 0;
    virtual HRESULT WINAPI EnumGroupPlayers(DPID group, PLAYERCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumPlayers(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, SESSIONCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI GetCaps(void *caps) = 0;
    virtual HRESULT WINAPI GetMessageCount(DPID id, DWORD *count) = 0;
    virtual HRESULT WINAPI GetPlayerCaps(DPID id, void *caps) = 0;
    virtual HRESULT WINAPI GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize) = 0;
    virtual HRESULT WINAPI Initialize(GUID *service) = 0;
    virtual HRESULT WINAPI Open(DPSESSIONDESC *session, HANDLE unused) = 0;
    virtual HRESULT WINAPI Receive(DPID *from, DPID *to, DWORD flags, void *data, DWORD *size) = 0;
    virtual HRESULT WINAPI SaveSession(void *data, DWORD *size) = 0;
    virtual HRESULT WINAPI LoadPlayer(char *name, void *data, DWORD size) = 0;
    virtual HRESULT WINAPI LoadSession(char *name, void *data, DWORD size) = 0;
    virtual HRESULT WINAPI Send(DPID from, DPID to, DWORD flags, void *data, DWORD size) = 0;
    virtual HRESULT WINAPI SetPlayerName(DPID id, char *name, char *longName, BOOL isPlayer) = 0;
};

class CDirectPlay : public IDirectPlay {
public:
    ULONG references;
    DPCAPS caps;
    ServicePlay *play;
    HINSTANCE library;
    DWORD magic;
    GUID service;

    CDirectPlay();
    ~CDirectPlay();
    void *operator new(size_t size);
    void operator delete(void *p);
    void releaseAll();
    HRESULT loadPlayers();
    HRESULT loadSessions();

    HRESULT WINAPI QueryInterface(REFIID id, void **object);
    ULONG WINAPI AddRef();
    ULONG WINAPI Release();
    HRESULT WINAPI AddPlayerToGroup(DPID group, DPID player);
    HRESULT WINAPI Close();
    HRESULT WINAPI CreatePlayer(DPID *id, char *name, char *longName, HANDLE *event);
    HRESULT WINAPI CreateGroup(DPID *id, char *name, char *longName);
    HRESULT WINAPI DeletePlayerFromGroup(DPID group, DPID player);
    HRESULT WINAPI DestroyPlayer(DPID id);
    HRESULT WINAPI DestroyGroup(DPID id);
    HRESULT WINAPI EnableNewPlayers(BOOL on);
    HRESULT WINAPI EnumGroupPlayers(DPID group, PLAYERCALLBACK call, void *context, DWORD flags);
    HRESULT WINAPI EnumGroups(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags);
    HRESULT WINAPI EnumPlayers(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags);
    HRESULT WINAPI EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, SESSIONCALLBACK call, void *context, DWORD flags);
    HRESULT WINAPI GetCaps(void *caps);
    HRESULT WINAPI GetMessageCount(DPID id, DWORD *count);
    HRESULT WINAPI GetPlayerCaps(DPID id, void *caps);
    HRESULT WINAPI GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize);
    HRESULT WINAPI Initialize(GUID *service);
    HRESULT WINAPI Open(DPSESSIONDESC *session);
    HRESULT WINAPI Receive(DPID *from, DPID *to, DWORD flags, void *data, DWORD *size);
    HRESULT WINAPI SaveSession(char *text);
    HRESULT WINAPI Send(DPID from, DPID to, DWORD flags, void *data, DWORD size);
    HRESULT WINAPI SetPlayerName(DPID id, char *name, char *longName);
};

#define ENTER() EnterCriticalSection(&playLock)
#define LEAVE() LeaveCriticalSection(&playLock)
#define IS_VALID(p) ((p) && (p)->play && !IsBadWritePtr(p, sizeof(CDirectPlay)) && (p)->magic == MAGIC)
#define CAN_WRITE(p, size) ((p) && !IsBadWritePtr(p, size))

typedef struct { GUID id; char idText[MAX_PATH], file[MAX_PATH], name[MAX_PATH]; } KNOWNSERVICE;
typedef ServicePlay *(*CREATEPLAY)(GUID *service);

extern "C" {
extern KNOWNSERVICE knownServices[];
extern CRITICAL_SECTION playLock;
extern HINSTANCE playInstance;
HRESULT createDirectPlay(GUID *service, IDirectPlay **object, char *file);

int knownServiceCount = 0;
GUID networkService = { 0x8cab4650, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID ipxService = { 0x8cab4651, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID modemService = { 0x8cab4652, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID internetService = { 0x67f75620, 0x575e, 0x11cf, { 0xaa, 0xf9, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
extern const GUID IID_IDirectPlay = { 0x5454e9a0, 0xdb65, 0x11ce, { 0x92, 0x1c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };

HRESULT WINAPI DirectPlayCreate(GUID *service, IDirectPlay **object, void *outer)
{
    int i;
    HRESULT result;

    if (outer)
        return CLASS_E_NOAGGREGATION;
    if (!CAN_WRITE(object, 4) || !CAN_WRITE(service, sizeof(GUID)))
        return E_INVALIDARG;
    if (!knownServiceCount)
        DirectPlayEnumerate(0, 0);
    for (i = 0;; i++) {
        if (i >= knownServiceCount)
            return ERROR_NO_SERVICE;
        if (!memcmp(&knownServices[i].id, service, sizeof(GUID)))
            break;
    }
    __try {
        result = createDirectPlay(service, object, knownServices[i].file);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        result = ERROR_EXCEPTION;
        *object = 0;
    }
    return result;
}

int hexDigit(char *p)
{
    if (*p >= '0' && *p <= '9')
        return *p - '0';
    if (*p >= 'a' && *p <= 'f')
        return *p - 'a' + 10;
    if (*p >= 'A' && *p <= 'F')
        return *p - 'A' + 10;
    return 0;
}

/* "{", then 32 digits, the bytes as they lie in memory */
void textToGuid(char *text, GUID *id)
{
    unsigned i, j;

    for (i = 0, j = 1; i < sizeof(GUID); i++, j += 2)
        ((BYTE *)id)[i] = hexDigit(&text[j + 1]) + (hexDigit(&text[j]) << 4);
}

void guidToText(GUID *id, char *text)
{
    unsigned i;
    char *p;

    p = text;
    *p++ = '{';
    for (i = 0; i < sizeof(GUID); i++) {
        wsprintf(p, "%2x", ((BYTE *)id)[i]);
        if (p[0] == ' ')
            p[0] = '0';
        if (p[1] == ' ')
            p[1] = '0';
        p += 2;
    }
    text[33] = '}';
    text[34] = 0;
}

/* The services whose DLL is there, and those that the file names */
HRESULT WINAPI DirectPlayEnumerate(SERVICECALLBACK call, void *context)
{
    BOOL more = TRUE;
    HRESULT result = 0;
    FILE *f;
    int i, count;
    char *p;

    knownServiceCount = 0;
    if (!call)
        return E_FAIL;
    if (f = fopen(".\\system\\dpwsock.dll", "r")) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5046ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpwsock.dll");
        lstrcpy(knownServices[knownServiceCount].name, "WinSock TCP Connection");
        knownServices[knownServiceCount].id = networkService;
        __try {
            more = call(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = ERROR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpserial.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5246ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpserial.dll");
        lstrcpy(knownServices[knownServiceCount].name, "Modem Connection");
        knownServices[knownServiceCount].id = modemService;
        __try {
            more = call(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = ERROR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpwsock.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5146ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpwsock.dll");
        lstrcpy(knownServices[knownServiceCount].name, "WinSock IPX Connection");
        knownServices[knownServiceCount].id = ipxService;
        __try {
            more = call(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = ERROR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpsocket.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "2056f7675e57cf11aaf900aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpsocket.dll");
        lstrcpy(knownServices[knownServiceCount].name, "Internet (TCP/IP) Connection");
        knownServices[knownServiceCount].id = internetService;
        __try {
            more = call(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = ERROR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpspinfo.txt", "r"))) {
        fscanf(f, "%d\n", &count);
        for (i = 0; i < count && more; i++) {
            fgets(knownServices[knownServiceCount].idText, MAX_PATH, f);
            if (p = strchr(knownServices[knownServiceCount].idText, '\n'))
                *p = 0;
            textToGuid(knownServices[knownServiceCount].idText, &knownServices[knownServiceCount].id);
            fgets(knownServices[knownServiceCount].name, MAX_PATH, f);
            if (p = strchr(knownServices[knownServiceCount].name, '\n'))
                *p = 0;
            fgets(knownServices[knownServiceCount].file, MAX_PATH, f);
            if (p = strchr(knownServices[knownServiceCount].file, '\n'))
                *p = 0;
            __try {
                more = call(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                more = FALSE;
                result = ERROR_EXCEPTION;
            }
            knownServiceCount++;
        }
        fclose(f);
    }
    return result;
}

/* What DllMain does in the DLL */
void startDirectPlayLibrary(HINSTANCE library)
{
    playInstance = library;
    InitializeCriticalSection(&playLock);
}

void stopDirectPlayLibrary(void)
{
    DeleteCriticalSection(&playLock);
}
}

void *CDirectPlay::operator new(size_t size)
{
    return LocalAlloc(LMEM_FIXED, size);
}

void CDirectPlay::operator delete(void *p)
{
    LocalFree(p);
}

HRESULT CDirectPlay::Initialize(GUID *service)
{
    return ERROR_ALREADY;
}

/* Not used. It would write to 0 if there is no object */
extern "C" void forgetDirectPlay(CDirectPlay *object)
{
    if (object)
        object->releaseAll();
    *(DWORD *)object = 0;
}

void CDirectPlay::releaseAll()
{
    ENTER();
    if (IS_VALID(this)) {
        while (Release())
            ;
        LEAVE();
    } else
        LEAVE();
}

extern "C" HRESULT createDirectPlay(GUID *service, IDirectPlay **object, char *file)
{
    CDirectPlay *made;
    HINSTANCE library;
    CREATEPLAY create;
    ServicePlay *play;

    ENTER();
    made = new CDirectPlay;
    if (made && object && !IsBadWritePtr(object, 4)) {
        library = LoadLibrary(file);
        if (library) {
            create = (CREATEPLAY)GetProcAddress(library, "CreateNewDirectPlay");
            if (create) {
                play = create(service);
                if (play) {
                    made->play = play;
                    made->library = library;
                    *object = made;
                    made->service = *service;
                    LEAVE();
                    return 0;
                }
            }
        }
    }
    delete made;
    IsBadWritePtr(object, 4);
    LEAVE();
    return E_FAIL;
}

HRESULT CDirectPlay::QueryInterface(REFIID id, void **object)
{
    ENTER();
    if (IS_VALID(this)) {
        if (!CAN_WRITE(object, 4)) {
            LEAVE();
            return E_INVALIDARG;
        }
        if (!memcmp(&id, &IID_IUnknown, sizeof(IID)) || !memcmp(&id, &IID_IDirectPlay, sizeof(IID))) {
            AddRef();
            *object = this;
            LEAVE();
            return 0;
        }
        LEAVE();
        return E_NOINTERFACE;
    }
    LEAVE();
    return ERROR_OBJECT;
}

ULONG CDirectPlay::AddRef()
{
    ULONG now;

    ENTER();
    if (IS_VALID(this)) {
        if (play)
            play->AddRef();
        now = ++references;
        LEAVE();
        return now;
    }
    LEAVE();
    return 0;
}

ULONG CDirectPlay::Release()
{
    int now;

    ENTER();
    if (IS_VALID(this)) {
        now = --references;
        if (play)
            play->Release();
        if (now <= 0) {
            now = 0;
            magic = 0;
            LEAVE();
            delete this;
        } else
            LEAVE();
        return now;
    }
    LEAVE();
    return 0;
}

CDirectPlay::CDirectPlay()
{
    references = 1;
    memset(&caps, 0, sizeof caps);
    caps.dwSize = sizeof caps;
    caps.dwFlags = 1;
    caps.dwMaxQueueSize = 64;
    caps.dwMaxPlayers = 16;
    caps.dwHundredBaud = 0;
    caps.dwLatency = 0;
    play = 0;
    library = 0;
    magic = MAGIC;
}

CDirectPlay::~CDirectPlay()
{
}

HRESULT CDirectPlay::GetCaps(void *to)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(to, sizeof(DPCAPS)) && ((DPCAPS *)to)->dwSize == sizeof(DPCAPS)) {
            result = play->GetCaps(to);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::Open(DPSESSIONDESC *session)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(session, sizeof(DPSESSIONDESC)) && session->dwSize == sizeof(DPSESSIONDESC)) {
            result = play->Open(session, 0);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::CreatePlayer(DPID *id, char *name, char *longName, HANDLE *event)
{
    HRESULT result;
    char ownName[NAME + 1], ownLongName[LONGNAME + 1];
    BOOL bad = FALSE;

    ENTER();
    if (IS_VALID(this)) {
        if (name && longName && (!event || !IsBadWritePtr(event, 4)) && CAN_WRITE(id, 4)) {
            __try {
                lstrcpyn(ownLongName, longName, LONGNAME);
                lstrcpyn(ownName, name, NAME);
                ownLongName[LONGNAME] = 0;
                ownName[NAME] = 0;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                bad = TRUE;
            }
            if (bad) {
                LEAVE();
                return E_INVALIDARG;
            }
            result = play->CreatePlayer(id, ownName, ownLongName, event, TRUE);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::DestroyPlayer(DPID id)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->DestroyPlayer(id, TRUE);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::Close()
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->Close(0);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize)
{
    char ownName[NAME], ownLongName[LONGNAME];
    DWORD longCount = LONGNAME, count = NAME;
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (longSize && IsBadWritePtr(longSize, 4)) {
            LEAVE();
            return E_INVALIDARG;
        }
        if (size && IsBadWritePtr(size, 4)) {
            LEAVE();
            return E_INVALIDARG;
        }
        if (longName && longSize && *longSize && IsBadWritePtr(longName, *longSize)) {
            LEAVE();
            return E_INVALIDARG;
        }
        if (name && size && *size && IsBadWritePtr(name, *size)) {
            LEAVE();
            return E_INVALIDARG;
        }
        if (size && !*size)
            name = 0;
        if (longSize && !*longSize)
            longName = 0;
        result = play->GetPlayerName(id, ownName, &count, ownLongName, &longCount);
        if (result) {
            LEAVE();
            return result;
        }
        longCount = lstrlen(ownLongName) + 1;
        count = lstrlen(ownName) + 1;
        if (size) {
            DWORD least;

            if (*size && *size < count) {
                result = ERROR_TOO_SMALL;
                least = *size;
            } else
                least = count;
            *size = count;
            count = least;
        }
        if (longSize) {
            DWORD least;

            if (*longSize && *longSize < longCount) {
                result = ERROR_TOO_SMALL;
                least = *longSize;
            } else
                least = longCount;
            *longSize = longCount;
            longCount = least;
        }
        if (name) {
            lstrcpyn(name, ownName, count);
            name[count - 1] = 0;
        }
        if (longName) {
            lstrcpyn(longName, ownLongName, longCount);
            longName[longCount - 1] = 0;
        }
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::EnumGroupPlayers(DPID group, PLAYERCALLBACK call, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (flags & 4) {
            LEAVE();
            return ERROR_FLAGS;
        }
        __try {
            result = play->EnumGroupPlayers(group, call, context, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            result = ERROR_EXCEPTION;
        }
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

/* Gives the service the players of earlier games, from the registry. The number stays 0, so it is always the first */
HRESULT CDirectPlay::loadPlayers()
{
    HRESULT result = 0;
    HKEY services = 0, service = 0, players = 0;
    char name[256], text[256];
    BYTE data[512];
    DWORD size = sizeof name, length = sizeof data, type;

    ENTER();
    guidToText(&this->service, text);
    if (IS_VALID(this)) {
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, text, 0, 0, &service)
            && !RegOpenKeyEx(service, "Players", 0, 0, &players)) {
            while (!RegEnumValue(players, 0, name, &size, 0, &type, data, &length)) {
                result = play->LoadPlayer(name, data, length);
                if (result)
                    goto done;
                size = 256;
                length = 256;
            }
            result = 0;
        } else
            result = E_FAIL;
done:
        if (services)
            RegCloseKey(services);
        if (service)
            RegCloseKey(service);
        if (players)
            RegCloseKey(players);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::loadSessions()
{
    int i = 0;
    HRESULT result;
    HKEY services = 0, service = 0, saved = 0;
    char name[256], text[256];
    BYTE data[512];
    DWORD size = sizeof name, length = sizeof data, type;

    guidToText(&this->service, text);
    ENTER();
    if (IS_VALID(this)) {
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, text, 0, 0, &service)
            && !RegOpenKeyEx(service, "Sessions", 0, 0, &saved)) {
            while (!RegEnumValue(saved, i, name, &size, 0, &type, data, &length)) {
                result = play->LoadSession(name, data, length);
                if (result)
                    goto done;
                i++;
                size = 256;
                length = 256;
            }
            result = 0;
        } else
            result = E_FAIL;
done:
        if (services)
            RegCloseKey(services);
        if (service)
            RegCloseKey(service);
        if (saved)
            RegCloseKey(saved);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::EnumGroups(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = EnumPlayers(session, call, context, flags | 0x80000020);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::EnumPlayers(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (flags & 4) {
            result = loadPlayers();
            if (result) {
                LEAVE();
                return result;
            }
        }
        __try {
            result = play->EnumPlayers(session, call, context, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            result = ERROR_EXCEPTION;
        }
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, SESSIONCALLBACK call, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(wanted, sizeof(DPSESSIONDESC)) && wanted->dwSize == sizeof(DPSESSIONDESC) && call) {
            if (flags & 4) {
                result = loadSessions();
                if (result) {
                    LEAVE();
                    return result;
                }
            }
            result = play->EnumSessions(wanted, timeout, call, context, flags);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::Send(DPID from, DPID to, DWORD flags, void *data, DWORD size)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (flags & ~7 || (flags & 1 && flags & 4) || !CAN_WRITE(data, size)) {
            LEAVE();
            return E_INVALIDARG;
        }
        result = play->Send(from, to, flags, data, size);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::Receive(DPID *from, DPID *to, DWORD flags, void *data, DWORD *size)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (!flags)
            flags = 1;
        if (flags & ~15 || (flags & 1 && flags & 6) || !from || !to || IsBadWritePtr(from, 4) || IsBadWritePtr(to, 4)
            || !CAN_WRITE(size, 4) || (data && IsBadWritePtr(data, *size))) {
            LEAVE();
            return E_INVALIDARG;
        }
        result = play->Receive(from, to, flags, data, size);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::AddPlayerToGroup(DPID group, DPID player)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->AddPlayerToGroup(group, player);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::CreateGroup(DPID *id, char *name, char *longName)
{
    HRESULT result;
    BOOL bad = FALSE;
    int length, longLength;

    ENTER();
    if (IS_VALID(this)) {
        if (!id) {
            LEAVE();
            return E_INVALIDARG;
        }
        __try {
            length = lstrlen(name);
            longLength = lstrlen(longName);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            bad = TRUE;
        }
        if (bad) {
            LEAVE();
            return E_INVALIDARG;
        }
        result = play->CreatePlayer(id, name, longName, 0, FALSE);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::DeletePlayerFromGroup(DPID group, DPID player)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->DeletePlayerFromGroup(group, player);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::DestroyGroup(DPID id)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->DestroyPlayer(id, FALSE);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::GetMessageCount(DPID id, DWORD *count)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(count, 4)) {
            result = play->GetMessageCount(id, count);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::GetPlayerCaps(DPID id, void *to)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(to, sizeof(DPCAPS)) && ((DPCAPS *)to)->dwSize == sizeof(DPCAPS)) {
            result = play->GetPlayerCaps(id, to);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}

/* Keeps the session in the registry under this name */
HRESULT CDirectPlay::SaveSession(char *name)
{
    HRESULT result;
    DWORD size = 0;
    HKEY services = 0, service = 0, saved = 0;
    char text[256];
    void *data;

    ENTER();
    if (IS_VALID(this)) {
        if (!name) {
            LEAVE();
            return E_INVALIDARG;
        }
        guidToText(&this->service, text);
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, text, 0, 0, &service)
            && !RegOpenKeyEx(service, "Sessions", 0, 0, &saved)) {
            result = play->SaveSession(0, &size);
            if (result == ERROR_TOO_SMALL) {
                data = LocalAlloc(LMEM_FIXED, size);
                if (!data)
                    result = E_OUTOFMEMORY;
                else {
                    result = play->SaveSession(data, &size);
                    if (!result)
                        result = RegSetValueEx(saved, name, 0, REG_BINARY, (BYTE *)data, size) ? E_FAIL : 0;
                    LocalFree(data);
                }
            }
        } else
            result = E_FAIL;
        if (services)
            RegCloseKey(services);
        if (saved)
            RegCloseKey(saved);
        if (service)
            RegCloseKey(service);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

HRESULT CDirectPlay::EnableNewPlayers(BOOL on)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = play->EnableNewPlayers(on);
        LEAVE();
        return result;
    }
    LEAVE();
    return ERROR_OBJECT;
}

/* Without a name it leaves the lock held, as the original does */
HRESULT CDirectPlay::SetPlayerName(DPID id, char *name, char *longName)
{
    HRESULT result;
    char ownName[NAME + 1], ownLongName[LONGNAME + 1];
    BOOL bad = FALSE;

    ENTER();
    if (IS_VALID(this)) {
        if (name && longName) {
            __try {
                lstrcpyn(ownLongName, longName, LONGNAME);
                lstrcpyn(ownName, name, NAME);
                ownLongName[LONGNAME] = 0;
                ownName[NAME] = 0;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                bad = TRUE;
            }
            if (bad) {
                LEAVE();
                return E_INVALIDARG;
            }
            result = play->SetPlayerName(id, ownName, ownLongName, TRUE);
            LEAVE();
            return result;
        }
        return E_INVALIDARG;
    }
    LEAVE();
    return ERROR_OBJECT;
}
