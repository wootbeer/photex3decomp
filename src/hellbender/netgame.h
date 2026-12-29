/* The game's side of DirectPlay 1. The interface as in the first DirectX: our own words, from how the program calls it */
#ifndef NETGAME_H
#define NETGAME_H
#include <objbase.h>

typedef DWORD DPID;

typedef struct {
    DWORD dwSize;
    GUID guidSession;
    DWORD dwSession, dwMaxPlayers, dwCurrentPlayers, dwFlags;
    char szSessionName[32], szUserField[16];
    DWORD dwReserved1;
    char szPassword[16];
    DWORD dwReserved2, dwUser1, dwUser2, dwUser3, dwUser4;
} DPSESSIONDESC;

enum { DPOPEN_OPENSESSION = 1, DPOPEN_CREATESESSION = 2, DPOPEN_ADDRESS = 4, DPENUMSESSIONS_AVAILABLE = 1 };

typedef BOOL (CALLBACK *PLAYERCALLBACK)(DPID id, char *name, char *longName, DWORD flags, void *context);
typedef BOOL (CALLBACK *SESSIONCALLBACK)(DPSESSIONDESC *session, void *context, DWORD *timeout, DWORD flags);
typedef BOOL (CALLBACK *SERVICECALLBACK)(GUID *id, char *name, DWORD major, DWORD minor, void *context);

struct IDirectPlay {
    virtual HRESULT WINAPI QueryInterface(REFIID id, void **object) = 0;
    virtual ULONG WINAPI AddRef() = 0;
    virtual ULONG WINAPI Release() = 0;
    virtual HRESULT WINAPI AddPlayerToGroup(DPID group, DPID player) = 0;
    virtual HRESULT WINAPI Close() = 0;
    virtual HRESULT WINAPI CreatePlayer(DPID *id, char *name, char *longName, HANDLE *event) = 0;
    virtual HRESULT WINAPI CreateGroup(DPID *id, char *name, char *longName) = 0;
    virtual HRESULT WINAPI DeletePlayerFromGroup(DPID group, DPID player) = 0;
    virtual HRESULT WINAPI DestroyPlayer(DPID id) = 0;
    virtual HRESULT WINAPI DestroyGroup(DPID id) = 0;
    virtual HRESULT WINAPI EnableNewPlayers(BOOL on) = 0;
    virtual HRESULT WINAPI EnumGroupPlayers(DPID group, PLAYERCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumGroups(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumPlayers(DWORD session, PLAYERCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, SESSIONCALLBACK call, void *context, DWORD flags) = 0;
    virtual HRESULT WINAPI GetCaps(void *caps) = 0;
    virtual HRESULT WINAPI GetMessageCount(DPID id, DWORD *count) = 0;
    virtual HRESULT WINAPI GetPlayerCaps(DPID id, void *caps) = 0;
    virtual HRESULT WINAPI GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize) = 0;
    virtual HRESULT WINAPI Initialize(GUID *service) = 0;
    virtual HRESULT WINAPI Open(DPSESSIONDESC *session) = 0;
    virtual HRESULT WINAPI Receive(DPID *from, DPID *to, DWORD flags, void *data, DWORD *size) = 0;
    virtual HRESULT WINAPI SaveSession(char *text) = 0;
    virtual HRESULT WINAPI Send(DPID from, DPID to, DWORD flags, void *data, DWORD size) = 0;
    virtual HRESULT WINAPI SetPlayerName(DPID id, char *name, char *longName) = 0;
};

/* What a service calls itself, and its number */
typedef struct { GUID id; char name[80]; } SERVICE;
typedef struct { DPID id; int number; } PLAYERID;

/* Places in NETPLAYER.counts */
enum { NET_KILLS = 2, NET_DEATHS = 3, NET_VERSION = 4, NET_SHIP = 6 };

extern "C" {
extern IDirectPlay *joinedGame;
extern DPSESSIONDESC session, sessions[32];
extern SERVICE services[10];
extern PLAYERID playerIds[8];
extern GUID gameGuid;
extern DPID ownId;
extern int sendInfoFlag;
extern int serviceCount, sessionCount, stopSearch, netState, playersWanted, listedPlayers, joiningGame;
extern volatile int packetFrom, packetBad;
extern int receivedLength;             /* volatile in net.c, where the program proves it; as such here readNetPacket is farther away: the difference is a trial */
extern char *volatile receivedData, sentPacket[];
extern HANDLE netEvent;
HRESULT WINAPI DirectPlayCreate(GUID *service, IDirectPlay **object, void *outer);
HRESULT WINAPI DirectPlayEnumerate(SERVICECALLBACK call, void *context);
BOOL CALLBACK listPlayers(DPID id, char *name, char *longName, DWORD flags, void *context);
BOOL CALLBACK addSession(DPSESSIONDESC *found, void *context, DWORD *timeout, DWORD flags);
BOOL CALLBACK addService(GUID *id, char *name, DWORD major, DWORD minor, void *context);
int createOwnPlayer(DPID *id, char *name, char *longName);
void addNetPlayer(DPID id, char *name, char *longName);
int startNet(void);
void stopNet(void);
int startService(GUID *service);
int startNamedService(GUID *wanted);
int leaveNet(void);
int findPlayer(DPID id);
int joinLobby(void);
int isInNetGame(void);
int checksum(void *data, int size);
void startDirectPlayLibrary(HINSTANCE library);
void stopDirectPlayLibrary(void);
extern int quietErrors, playerAdded;
extern char netErrorText[];
int readNetPacket(void);
int writeTVPacket(void *data, int size, int to);
void reportDirectPlayError(HRESULT error, char *where);
}
#endif
