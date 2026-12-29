/* The game's use of DirectPlay: what the players send */
#include "stdafx.h"
#include "netgame.h"

enum { PACKET_SIZE = 2048 };
enum { DPRECEIVE_ALL = 1, DPRECEIVE_TOPLAYER = 2, DPSEND_GUARANTEE = 1, DPSEND_TRYONCE = 4 };
enum { DPSYS_ADDPLAYER = 3, DPSYS_DELETEPLAYER = 5, DPSYS_DELETEFROMGROUP = 0x21, DPSYS_SESSIONLOST = 0x31 };
#define DPERR(n) MAKE_HRESULT(1, 0x877, n)
#define DPERR_ACTIVEPLAYERS DPERR(20)
#define DPERR_BUFFERTOOSMALL DPERR(30)
#define DPERR_EXCEPTION DPERR(90)
#define DPERR_INVALIDOBJECT DPERR(130)
#define DPERR_INVALIDPLAYER DPERR(150)
#define DPERR_NOMESSAGES DPERR(190)
#define DPERR_UNAVAILABLE DPERR(250)
#define DPERR_BUSY DPERR(270)
#define DPERR_USERCANCEL DPERR(280)

extern "C" {
extern NETPLAYER players[8];
extern int playerCount;
extern char callsign[], netLongName[];
int serviceCount = 0, sessionCount = 0;
IDirectPlay *joinedGame = 0;
int stopSearch = 0, quietErrors = 0, netState = 0, hosting = 0;
char netErrorText[80];
DPSESSIONDESC session, sessions[32];
SERVICE services[10];
char sentPacket[PACKET_SIZE];
HANDLE netEvent;
}

int startNet()
{
    int i;

    startDirectPlayLibrary(instance);
    theGame->clearPlayers();
    netEvent = CreateEvent(0, 0, 0, 0);
    netLongName[0] = 0;
    receivedData = (char *)malloc(PACKET_SIZE);
    for (i = 0; i < 8; i++) {
        playerIds[i].id = 0;
        playerIds[i].number = -1;
    }
    playerCount = 0;
    netState = 0;
    return 1;
}

void stopNet()
{
    char *data = receivedData;

    if (data) {
        free(data);
        receivedData = 0;
    }
    stopDirectPlayLibrary();
}

int startService(GUID *service)
{
    HRESULT result;

    result = DirectPlayCreate(service, &joinedGame, 0);
    if (result)
        joinedGame = 0;
    return result == 0;
}

int leaveNet()
{
    HRESULT result = 0;

    if (joinedGame) {
        if (ownId)
            joinedGame->DestroyPlayer(ownId);
        result = joinedGame->Close();
        joinedGame->Release();
        joinedGame = 0;
    }
    return result == 0;
}

/* The number of a player. Who is not in the list yet gets the next one, but the answer is -1 this time */
int findPlayer(DPID id)
{
    int i, found = -1;

    for (i = 0; i < 8; i++)
        if (playerIds[i].id == id) {
            found = i;
            break;
        }
    if (found == -1 && id) {
        playerIds[playerCount].id = id;
        playerIds[playerCount].number = playerCount;
        playerCount++;
    }
    return found;
}

/* Looks for a number and does nothing with it. No one calls it */
void findNumber(int number)
{
    int i;

    for (i = 0; i < 8; i++)
        if (playerIds[i].number == number)
            break;
}

/* Reads one packet, if there is one. DirectPlay's own messages come from player 0 */
int readNetPacket()
{
    BYTE good;
    DWORD size;
    HRESULT result;
    DPID from, *gone;
    char line[80], *packet;
    int length, sum;
    CString text;

    packetBad = 0;
    if (WaitForSingleObject(&netEvent, 0) == WAIT_TIMEOUT)
        good = 0;
    else {
        good = 1;
        size = PACKET_SIZE;
        result = joinedGame->Receive(&from, &ownId, DPRECEIVE_TOPLAYER, receivedData, &size);
        if (result == DPERR_NOMESSAGES)
            return 0;
        wsprintf(line, "ReadPacket:Receive:%d:[%d]", size, result);
        reportDirectPlayError(result, line);
        if (from == ownId)
            return 0;
        receivedLength = size;
        if (from) {
            packetFrom = findPlayer(from);
            length = receivedLength - 4;
            packet = receivedData;
            memcpy(&sum, packet + length, 4);
            if (sum != checksum(packet, length)) {
                packetBad = 1;
                good = 1;
            }
            receivedLength = length;
        } else {
            switch (*(int *)receivedData) {
            case DPSYS_ADDPLAYER:
                packet = receivedData;
                if (((int *)packet)[1])
                    addNetPlayer(((DPID *)packet)[2], packet + 64, packet + 12);
                return 0;
            case DPSYS_DELETEPLAYER:
                gone = (DPID *)receivedData + 1;
                joinedGame->DestroyPlayer(*gone);
                theGame->removePlayer(*gone);
                return 0;
            case DPSYS_SESSIONLOST:
                text.LoadString(50007);
                MessageBox(window, text, programName, MB_ICONEXCLAMATION);
                netState = 1;
                theGame->sessionLost();
                return 0;
            case DPSYS_DELETEFROMGROUP:
                good = 0;
                return good;
            default:
                good = 0;
                break;
            }
        }
    }
    return good;
}

/* Sends to one player, or to all if the number is -1. A sum of the bytes goes after them */
int writeTVPacket(void *data, int size, int destination)
{
    HRESULT result;
    char line[80];
    int sum;

    memcpy(sentPacket, data, size);
    sum = checksum(data, size);
    memcpy(sentPacket + size, &sum, sizeof sum);
    size += sizeof sum;
    if (destination == -1) {
        result = joinedGame->Send(ownId, 0, DPSEND_TRYONCE, sentPacket, size);
        if (result != DPERR_INVALIDPLAYER && result < 0) {
            sprintf(line, "WriteTVPacket: send (all) [%d]", result);
            reportDirectPlayError(result, line);
        }
    } else if (destination >= 0 && destination < playerCount) {
        if (playerIds[destination].id == ownId)
            error("WriteTVPacket:Send: I won't send a message to myself");
        result = joinedGame->Send(ownId, playerIds[destination].id, DPSEND_GUARANTEE, sentPacket, size);
        if (result < 0)
            reportDirectPlayError(result, "WriteTVPacket:Send");
    } else
        error("WriteTVPacket: parameter destination is out of range");
    return 1;
}

/* Only writes a text that nothing shows */
void reportDirectPlayError(HRESULT result, char *where)
{
    if (result == 0)
        return;
    if (!quietErrors)
        switch (result) {
        case DPERR_INVALIDPLAYER:
            wsprintf(netErrorText, "%s: invalid player", where);
            break;
        case DPERR_INVALIDOBJECT:
            wsprintf(netErrorText, "%s: invalid Direct Play object passed as parameter", where);
            break;
        case E_INVALIDARG:
            wsprintf(netErrorText, "%s: invalid Direct Play parameter(s)", where);
            break;
        case DPERR_BUSY:
            wsprintf(netErrorText, "%s: Direct Play is busy", where);
            break;
        case E_FAIL:
            wsprintf(netErrorText, "%s: Direct Play Generic Error", where);
            break;
        case DPERR_EXCEPTION:
            wsprintf(netErrorText, "%s: Direct Play Exception", where);
            break;
        case DPERR_UNAVAILABLE:
            wsprintf(netErrorText, "%s: Direct Play unavailable", where);
            break;
        case DPERR_ACTIVEPLAYERS:
            wsprintf(netErrorText, "%s: Active players exist on that session", where);
            break;
        case E_NOTIMPL:
            wsprintf(netErrorText, "%s: function is unsupported", where);
            break;
        case DPERR_USERCANCEL:
            wsprintf(netErrorText, "%s: user cancelled action", where);
            break;
        case DPERR_BUFFERTOOSMALL:
            wsprintf(netErrorText, "%s: buffer too small for packet", where);
            break;
        case DPERR_NOMESSAGES:
            wsprintf(netErrorText, "%s: no messages after all", where);
            break;
        default:
            wsprintf(netErrorText, "%s: direct play function did not return OK", where);
        }
}

int createOwnPlayer(DPID *id, char *name, char *longName)
{
    HRESULT result;

    result = joinedGame->CreatePlayer(id, name, longName, &netEvent);
    return result == 0;
}

void addNetPlayer(DPID id, char *name, char *longName)
{
    if (theGame->acceptPlayer(id)) {
        playerIds[playerCount].id = id;
        playerIds[playerCount].number = playerCount;
        strncpy(players[playerCount].pilot, name, 19);
        players[playerCount].number = playerCount;
        players[playerCount].unknown30 = 0;
        players[playerCount].unknown34 = 0;
        theGame->addPlayer(&players[playerCount]);
        playerAdded = 1;
        playerCount++;
    }
}

BOOL CALLBACK addService(GUID *id, char *name, DWORD major, DWORD minor, void *context)
{
    services[serviceCount].id = *id;
    strcpy(services[serviceCount].name, name);
    serviceCount++;
    if (stopSearch) {
        stopSearch = 0;
        return 0;
    }
    return serviceCount < 10;
}

BOOL CALLBACK addSession(DPSESSIONDESC *found, void *context, DWORD *timeout, DWORD flags)
{
    if (flags == 1)
        return 0;
    if (found) {
        sessions[sessionCount] = *found;
        sessionCount++;
    }
    if (stopSearch) {
        stopSearch = 0;
        return 0;
    }
    if (sessionCount < 32 && found)
        return 1;
    return 0;
}

/* Starts the service with this number, if the computer has it */
int startNamedService(GUID *wanted)
{
    int i;

    serviceCount = 0;
    stopSearch = 0;
    DirectPlayEnumerate(addService, 0);
    for (i = 0; i < serviceCount; i++)
        if (!memcmp(wanted, &services[i].id, sizeof(GUID)))
            break;
    if (i == serviceCount)
        return 0;
    return startService(&services[i].id);
}

GUID tcpService()
{
    GUID id = { 0x67f75620, 0x575e, 0x11cf, { 0xaa, 0xf9, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };

    return id;
}

/* A program for finding other players has started the game: it plays over TCP/IP */
int joinLobby()
{
    GUID wanted, service;

    wanted = tcpService();
    service = wanted;
    return startNamedService(&service);
}
