/* The DirectPlay object and the services below it, for dplaydll.cpp and dplayobj.cpp */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "netgame.h"

#define SERVICES_KEY "Software\\Microsoft\\Hellbender\\Services"
#define MAGIC 0x4b797261                /* 'Kyra' */

#define DPERR_ALREADYINITIALIZED MAKE_HRESULT(1, 0x877, 5)
#define DPERR_BUFFERTOOSMALL MAKE_HRESULT(1, 0x877, 30)
#define DPERR_EXCEPTION MAKE_HRESULT(1, 0x877, 90)
#define DPERR_INVALIDFLAGS MAKE_HRESULT(1, 0x877, 120)
#define DPERR_INVALIDOBJECT MAKE_HRESULT(1, 0x877, 130)
#define DPERR_UNAVAILABLE MAKE_HRESULT(1, 0x877, 250)

typedef struct {
    DWORD dwSize, dwFlags, dwMaxBufferSize, dwMaxQueueSize, dwMaxPlayers, dwHundredBaud, dwLatency;
} DPCAPS;

enum { DPSHORTNAMELEN = 20, DPLONGNAMELEN = 52 };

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
    virtual HRESULT WINAPI EnumGroupPlayers(DPID group, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumPlayers(DWORD sessionId, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, LPDPENUMSESSIONSCALLBACK callback, void *context, DWORD flags) = 0;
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
    HRESULT WINAPI EnumGroupPlayers(DPID group, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags);
    HRESULT WINAPI EnumGroups(DWORD sessionId, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags);
    HRESULT WINAPI EnumPlayers(DWORD sessionId, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags);
    HRESULT WINAPI EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, LPDPENUMSESSIONSCALLBACK callback, void *context, DWORD flags);
    HRESULT WINAPI GetCaps(void *caps);
    HRESULT WINAPI GetMessageCount(DPID id, DWORD *count);
    HRESULT WINAPI GetPlayerCaps(DPID id, void *caps);
    HRESULT WINAPI GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize);
    HRESULT WINAPI Initialize(GUID *service);
    HRESULT WINAPI Open(DPSESSIONDESC *session);
    HRESULT WINAPI Receive(DPID *from, DPID *to, DWORD flags, void *data, DWORD *size);
    HRESULT WINAPI SaveSession(char *name);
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
extern CRITICAL_SECTION playLock;
HRESULT createDirectPlay(GUID *service, IDirectPlay **object, char *file);
void guidToText(GUID *id, char *text);
}
