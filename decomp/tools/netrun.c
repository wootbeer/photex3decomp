/* The connection of netrun.py: a service for the game's own DirectPlay (src/hellbender/dplaydll.h, struct ServicePlay), in the place of the
   DPWSOCK.DLL that the game loads from its folder "system". Nothing goes over a net: the players' lists and what they send
   each other lie in one file that all the programs of a game have mapped, so nothing gets lost and a message is there at once.
   The environment names the file and the program's place in the game:

       HELLNET   the file, SHARED long and all 0 at the start      HELLSEAT  1, 2, ...

   Every call that changes something goes to the end of HELLNET.log as well: kind, seat, two numbers, the length, and that many bytes. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DPERR(n) (0x88770000 | (n))
enum { PLAYERS = 16, WAITING = 256, LONGEST = 600 };
enum { LOG_OPEN = 1, LOG_CREATE, LOG_DESTROY, LOG_CLOSE, LOG_ENABLE, LOG_SEND, LOG_SYSTEM, LOG_ENUM };
enum { ADDPLAYER = 3, DELETEPLAYER = 5, SESSIONLOST = 0x31 };

typedef struct {
    DWORD dwSize;
    GUID guidSession;
    DWORD dwSession, dwMaxPlayers, dwCurrentPlayers, dwFlags;
    char szSessionName[32], szUserField[16];
    DWORD dwReserved1;
    char szPassword[16];
    DWORD dwReserved2, dwUser1, dwUser2, dwUser3, dwUser4;
} SESSION;

typedef struct { DWORD from, size; char data[LONGEST]; } WAITER;
typedef struct { DWORD id, group, seat, in, out; char name[20], longName[52]; WAITER queue[WAITING]; } PLAYER;
typedef struct {
    DWORD fail;                 /* netrun.py sets it: the next call that can fail does so, with this answer */
    DWORD open, closed, host, count;
    SESSION session;
    PLAYER players[PLAYERS];
} SHARED;

typedef struct { void **calls; int references, joined; } OBJECT;

SHARED *shared;
int seat;
char logName[MAX_PATH];

void note(int kind, int a, int b, void *data, int size)
{
    int head[5];
    FILE *f = fopen(logName, "ab");

    head[0] = kind;
    head[1] = seat;
    head[2] = a;
    head[3] = b;
    head[4] = size;
    fwrite(head, 4, 5, f);
    if (size)
        fwrite(data, 1, size, f);
    fclose(f);
}

HRESULT failure(void)
{
    HRESULT v = shared->fail;

    shared->fail = 0;
    return v;
}

PLAYER *find(DWORD id)
{
    int i;

    for (i = 0; i < PLAYERS; i++)
        if (id && shared->players[i].id == id)
            return &shared->players[i];
    return 0;
}

void give(PLAYER *p, DWORD from, void *data, DWORD size)
{
    WAITER *w = &p->queue[p->in % WAITING];

    if (p->in - p->out >= WAITING)
        note(LOG_SYSTEM, -1, p->id, 0, 0);              /* netrun.py calls this an error */
    else {
        w->from = from;
        w->size = size;
        memcpy(w->data, data, size);
        p->in++;
    }
}

/* DirectPlay's own messages, to all but one */
void tell(int kind, PLAYER *who)
{
    struct { int kind, isPlayer; DWORD id; char longName[52], name[20]; int count; } added;
    struct { int kind; DWORD id; } gone;
    int i;

    memset(&added, 0, sizeof added);
    added.kind = kind;
    added.isPlayer = !who->group;
    added.id = who->id;
    strcpy(added.longName, who->longName);
    strcpy(added.name, who->name);
    added.count = shared->session.dwCurrentPlayers;
    gone.kind = kind;
    gone.id = who->id;
    for (i = 0; i < PLAYERS; i++)
        if (shared->players[i].id && !shared->players[i].group && &shared->players[i] != who) {
            if (kind == ADDPLAYER)
                give(&shared->players[i], 0, &added, sizeof added);
            else
                give(&shared->players[i], 0, &gone, sizeof gone);
        }
}

HRESULT WINAPI QueryInterface(OBJECT *o, const IID *id, void **object)
{
    *object = 0;
    return E_NOINTERFACE;
}

ULONG WINAPI AddRef(OBJECT *o)
{
    return ++o->references;
}

ULONG WINAPI Release(OBJECT *o)
{
    if (--o->references)
        return o->references;
    free(o);
    return 0;
}

HRESULT WINAPI None2(OBJECT *o, int a, int b)
{
    return 0;
}

HRESULT WINAPI DestroyPlayer(OBJECT *o, DWORD id, BOOL isPlayer)
{
    PLAYER *p = find(id);

    note(LOG_DESTROY, id, isPlayer, 0, 0);
    if (!p)
        return DPERR(150);
    shared->session.dwCurrentPlayers--;
    tell(DELETEPLAYER, p);
    p->id = 0;
    return 0;
}

/* The session ends with the one who made it */
HRESULT WINAPI Close(OBJECT *o, DWORD flags)
{
    int i;

    note(LOG_CLOSE, flags, 0, 0, 0);
    for (i = 0; i < PLAYERS; i++)
        if (shared->players[i].id && shared->players[i].seat == (DWORD)seat)
            DestroyPlayer(o, shared->players[i].id, TRUE);
    if (shared->host == (DWORD)seat)
        shared->open = 0;
    return 0;
}

HRESULT WINAPI CreatePlayer(OBJECT *o, DWORD *id, char *name, char *longName, HANDLE *event, BOOL isPlayer)
{
    int i;
    PLAYER *p;

    for (i = 0; i < PLAYERS && shared->players[i].id; i++)
        ;
    if (i == PLAYERS)
        return DPERR(250);
    p = &shared->players[i];
    p->group = !isPlayer;
    p->seat = seat;
    p->in = p->out = 0;
    strncpy(p->name, name, 19);
    strncpy(p->longName, longName, 51);
    *id = p->id = 100 + ++shared->count;
    shared->session.dwCurrentPlayers++;
    note(LOG_CREATE, *id, isPlayer, p->name, sizeof p->name + sizeof p->longName);
    tell(ADDPLAYER, p);
    return 0;
}

HRESULT WINAPI EnableNewPlayers(OBJECT *o, BOOL on)
{
    note(LOG_ENABLE, on, 0, 0, 0);
    shared->closed = !on;
    return 0;
}

typedef BOOL (CALLBACK *PLAYERCALL)(DWORD id, char *name, char *longName, DWORD flags, void *context);
typedef BOOL (CALLBACK *SESSIONCALL)(SESSION *found, void *context, DWORD *timeout, DWORD flags);

HRESULT WINAPI EnumPlayers(OBJECT *o, DWORD session, PLAYERCALL call, void *context, DWORD flags)
{
    int i;
    PLAYER *p, *q;
    DWORD last = 0;

    for (;;) {                                          /* in the order in which they came */
        for (p = 0, i = 0; i < PLAYERS; i++) {
            q = &shared->players[i];
            if (q->id > last && (!p || q->id < p->id))
                p = q;
        }
        if (!p)
            return 0;
        last = p->id;
        if (p->group ? !(flags & 0x20) : flags >> 31)
            continue;
        if (!call(p->id, p->name, p->longName, p->group ? 0x20 : 0, context))
            return 0;
    }
}

HRESULT WINAPI EnumGroupPlayers(OBJECT *o, DWORD group, PLAYERCALL call, void *context, DWORD flags)
{
    return 0;
}

HRESULT WINAPI EnumSessions(OBJECT *o, SESSION *wanted, DWORD timeout, SESSIONCALL call, void *context, DWORD flags)
{
    SESSION found;

    if (shared->fail)
        return failure();
    if (shared->open && !(flags & 1 && shared->closed) && !memcmp(&shared->session.guidSession, &wanted->guidSession, sizeof(GUID))) {
        found = shared->session;
        if (!call(&found, context, &timeout, 0))
            return 0;
    }
    call(0, context, &timeout, 1);
    return 0;
}

HRESULT WINAPI Caps(OBJECT *o, DWORD *caps)
{
    memset(caps + 1, 0, 24);
    caps[2] = 512;
    caps[4] = PLAYERS;
    return 0;
}

HRESULT WINAPI GetPlayerCaps(OBJECT *o, DWORD id, DWORD *caps)
{
    return Caps(o, caps);
}

HRESULT WINAPI GetMessageCount(OBJECT *o, DWORD id, DWORD *count)
{
    PLAYER *p = find(id);

    if (!p)
        return DPERR(150);
    *count = p->in - p->out;
    return 0;
}

HRESULT WINAPI GetPlayerName(OBJECT *o, DWORD id, char *name, DWORD *size, char *longName, DWORD *longSize)
{
    PLAYER *p = find(id);

    if (!p)
        return DPERR(150);
    strcpy(name, p->name);
    strcpy(longName, p->longName);
    return 0;
}

HRESULT WINAPI Initialize(OBJECT *o, GUID *service)
{
    return DPERR(5);
}

HRESULT WINAPI Open(OBJECT *o, SESSION *session, HANDLE unused)
{
    note(LOG_OPEN, session->dwFlags, 0, session, sizeof *session);
    if (shared->fail)
        return failure();
    if (session->dwFlags & 2) {
        if (shared->open)
            return DPERR(250);
        shared->open = 1;
        shared->closed = 0;
        shared->host = seat;
        shared->session = *session;
        shared->session.dwCurrentPlayers = 0;
        session->dwSession = shared->session.dwSession = 0x4e4554;
    } else {
        if (!shared->open || shared->closed)
            return DPERR(250);
        if (session->dwFlags & 4)
            *session = shared->session;
    }
    return 0;
}

HRESULT WINAPI Receive(OBJECT *o, DWORD *from, DWORD *to, DWORD flags, void *data, DWORD *size)
{
    PLAYER *p;
    WAITER *w;
    int i;

    p = flags & 2 ? find(*to) : 0;
    if (!(flags & 2))
        for (i = 0; i < PLAYERS && !p; i++)
            if (shared->players[i].id && shared->players[i].seat == (DWORD)seat && shared->players[i].in != shared->players[i].out)
                p = &shared->players[i];
    if (!p || p->in == p->out)
        return DPERR(190);
    w = &p->queue[p->out % WAITING];
    if (*size < w->size) {
        *size = w->size;
        return DPERR(30);
    }
    *from = w->from;
    *to = p->id;
    *size = w->size;
    memcpy(data, w->data, w->size);
    if (!(flags & 8))
        p->out++;
    return 0;
}

HRESULT WINAPI SaveSession(OBJECT *o, void *data, DWORD *size)
{
    if (!data || *size < sizeof(SESSION)) {
        *size = sizeof(SESSION);
        return DPERR(30);
    }
    memcpy(data, &shared->session, sizeof(SESSION));
    return 0;
}

HRESULT WINAPI Load(OBJECT *o, char *name, void *data, DWORD size)
{
    return 0;
}

HRESULT WINAPI Send(OBJECT *o, DWORD from, DWORD to, DWORD flags, void *data, DWORD size)
{
    int i;

    note(LOG_SEND, to, flags, data, size);
    if (shared->fail)
        return failure();
    if (size > LONGEST)
        return DPERR(230);
    if (to) {
        if (!find(to))
            return DPERR(150);
        give(find(to), from, data, size);
    } else
        for (i = 0; i < PLAYERS; i++)
            if (shared->players[i].id && !shared->players[i].group && shared->players[i].id != from)
                give(&shared->players[i], from, data, size);
    return 0;
}

HRESULT WINAPI SetPlayerName(OBJECT *o, DWORD id, char *name, char *longName, BOOL isPlayer)
{
    PLAYER *p = find(id);

    if (!p)
        return DPERR(150);
    strncpy(p->name, name, 19);
    strncpy(p->longName, longName, 51);
    return 0;
}

void *calls[] = {
    QueryInterface, AddRef, Release, None2, Close, CreatePlayer, None2, DestroyPlayer, EnableNewPlayers, EnumGroupPlayers, EnumPlayers,
    EnumSessions, Caps, GetMessageCount, GetPlayerCaps, GetPlayerName, Initialize, Open, Receive, SaveSession, Load, Load, Send, SetPlayerName
};

__declspec(dllexport) OBJECT *CreateNewDirectPlay(GUID *service)
{
    OBJECT *o;
    HANDLE file;
    char name[MAX_PATH], number[8];

    if (!shared) {
        GetEnvironmentVariable("HELLNET", name, sizeof name);
        GetEnvironmentVariable("HELLSEAT", number, sizeof number);
        seat = atoi(number);
        sprintf(logName, "%s.log", name);
        file = CreateFile(name, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
        shared = MapViewOfFile(CreateFileMapping(file, 0, PAGE_READWRITE, 0, sizeof(SHARED), 0), FILE_MAP_WRITE, 0, 0, 0);
        if (!shared)
            return 0;
    }
    o = calloc(1, sizeof *o);
    o->calls = calls;
    o->references = 1;
    return o;
}
