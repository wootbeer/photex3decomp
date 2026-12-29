/* The DirectPlay object itself, another file of DPLAY.DLL's code: its data lies behind the texts of dplaydll.cpp */
#include "dplaydll.h"

extern "C" {
CRITICAL_SECTION playLock = { 0 };
extern const GUID IID_IDirectPlay = { 0x5454e9a0, 0xdb65, 0x11ce, { 0x92, 0x1c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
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
    return DPERR_ALREADYINITIALIZED;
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
    CDirectPlay *created;
    HINSTANCE library;
    CREATEPLAY create;
    ServicePlay *play;

    ENTER();
    created = new CDirectPlay;
    if (created && object && !IsBadWritePtr(object, 4)) {
        library = LoadLibrary(file);
        if (library) {
            create = (CREATEPLAY)GetProcAddress(library, "CreateNewDirectPlay");
            if (create) {
                play = create(service);
                if (play) {
                    created->play = play;
                    created->library = library;
                    *object = created;
                    created->service = *service;
                    LEAVE();
                    return 0;
                }
            }
        }
    }
    delete created;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::CreatePlayer(DPID *id, char *name, char *longName, HANDLE *event)
{
    HRESULT result;
    char ownName[DPSHORTNAMELEN + 1], ownLongName[DPLONGNAMELEN + 1];
    BOOL bad = FALSE;

    ENTER();
    if (IS_VALID(this)) {
        if (name && longName && (!event || !IsBadWritePtr(event, 4)) && CAN_WRITE(id, 4)) {
            __try {
                lstrcpyn(ownLongName, longName, DPLONGNAMELEN);
                lstrcpyn(ownName, name, DPSHORTNAMELEN);
                ownLongName[DPLONGNAMELEN] = 0;
                ownName[DPSHORTNAMELEN] = 0;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::GetPlayerName(DPID id, char *name, DWORD *size, char *longName, DWORD *longSize)
{
    char ownName[DPSHORTNAMELEN], ownLongName[DPLONGNAMELEN];
    DWORD longCount = DPLONGNAMELEN, count = DPSHORTNAMELEN;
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
                result = DPERR_BUFFERTOOSMALL;
                least = *size;
            } else
                least = count;
            *size = count;
            count = least;
        }
        if (longSize) {
            DWORD least;

            if (*longSize && *longSize < longCount) {
                result = DPERR_BUFFERTOOSMALL;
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
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::EnumGroupPlayers(DPID group, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (flags & 4) {
            LEAVE();
            return DPERR_INVALIDFLAGS;
        }
        __try {
            result = play->EnumGroupPlayers(group, callback, context, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            result = DPERR_EXCEPTION;
        }
        LEAVE();
        return result;
    }
    LEAVE();
    return DPERR_INVALIDOBJECT;
}

/* Gives the service the players of earlier games, from the registry. The number stays 0, so it is always the first */
HRESULT CDirectPlay::loadPlayers()
{
    HRESULT result = 0;
    HKEY services = 0, service = 0, players = 0;
    char name[256], idText[256];
    BYTE data[512];
    DWORD size = sizeof name, length = sizeof data, type;

    ENTER();
    guidToText(&this->service, idText);
    if (IS_VALID(this)) {
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, idText, 0, 0, &service)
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
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::loadSessions()
{
    int i = 0;
    HRESULT result;
    HKEY services = 0, service = 0, saved = 0;
    char name[256], idText[256];
    BYTE data[512];
    DWORD size = sizeof name, length = sizeof data, type;

    guidToText(&this->service, idText);
    ENTER();
    if (IS_VALID(this)) {
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, idText, 0, 0, &service)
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
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::EnumGroups(DWORD sessionId, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        result = EnumPlayers(sessionId, callback, context, flags | 0x80000020);
        LEAVE();
        return result;
    }
    LEAVE();
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::EnumPlayers(DWORD sessionId, LPDPENUMPLAYERSCALLBACK callback, void *context, DWORD flags)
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
            result = play->EnumPlayers(sessionId, callback, context, flags);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            result = DPERR_EXCEPTION;
        }
        LEAVE();
        return result;
    }
    LEAVE();
    return DPERR_INVALIDOBJECT;
}

HRESULT CDirectPlay::EnumSessions(DPSESSIONDESC *wanted, DWORD timeout, LPDPENUMSESSIONSCALLBACK callback, void *context, DWORD flags)
{
    HRESULT result;

    ENTER();
    if (IS_VALID(this)) {
        if (CAN_WRITE(wanted, sizeof(DPSESSIONDESC)) && wanted->dwSize == sizeof(DPSESSIONDESC) && callback) {
            if (flags & 4) {
                result = loadSessions();
                if (result) {
                    LEAVE();
                    return result;
                }
            }
            result = play->EnumSessions(wanted, timeout, callback, context, flags);
            LEAVE();
            return result;
        }
        LEAVE();
        return E_INVALIDARG;
    }
    LEAVE();
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
}

/* Keeps the session in the registry under this name */
HRESULT CDirectPlay::SaveSession(char *name)
{
    HRESULT result;
    DWORD size = 0;
    HKEY services = 0, service = 0, saved = 0;
    char idText[256];
    void *data;

    ENTER();
    if (IS_VALID(this)) {
        if (!name) {
            LEAVE();
            return E_INVALIDARG;
        }
        guidToText(&this->service, idText);
        if (!RegOpenKeyEx(HKEY_LOCAL_MACHINE, SERVICES_KEY, 0, 0, &services) && !RegOpenKeyEx(services, idText, 0, 0, &service)
            && !RegOpenKeyEx(service, "Sessions", 0, 0, &saved)) {
            result = play->SaveSession(0, &size);
            if (result == DPERR_BUFFERTOOSMALL) {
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
    return DPERR_INVALIDOBJECT;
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
    return DPERR_INVALIDOBJECT;
}

/* Without a name it leaves the lock held, as the original does */
HRESULT CDirectPlay::SetPlayerName(DPID id, char *name, char *longName)
{
    HRESULT result;
    char ownName[DPSHORTNAMELEN + 1], ownLongName[DPLONGNAMELEN + 1];
    BOOL bad = FALSE;

    ENTER();
    if (IS_VALID(this)) {
        if (name && longName) {
            __try {
                lstrcpyn(ownLongName, longName, DPLONGNAMELEN);
                lstrcpyn(ownName, name, DPSHORTNAMELEN);
                ownLongName[DPLONGNAMELEN] = 0;
                ownName[DPSHORTNAMELEN] = 0;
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
    return DPERR_INVALIDOBJECT;
}
