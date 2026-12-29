#include "game.h"

/* What the machines send each other: the first number is the kind, and packetLength knows how long each is */
typedef struct { int kind, pitch : 16, bank : 16, heading : 16, turnSpeedPitch : 16, turnSpeedBank : 16, turnSpeedHeading : 16, unused; VEC at, velocity; int shield, shieldTime; } POSITIONPACKET;
typedef struct { int kind, player : 4, weapon : 8, unused : 20, power : 24, guns : 8, wing : 1, speed; } SHOTSPACKET;
typedef struct { int kind; char text[44]; } MESSAGEPACKET;
typedef struct { int kind, power, from; } HITPACKET;
typedef struct { int kind, number; VEC at; } POWERUPPACKET;
typedef struct { int kind, player, by; } KILLPACKET;
typedef struct { int kind, enemy, health, power; } ENEMYPACKET;
typedef struct { int kind, number; } NUMBERPACKET;
typedef struct { int kind, number; char name[20]; } RIDICULEPACKET;
typedef struct { int kind; VEC at; int turn[3], target, power, topSpeed, owner, speed, weapon, turnRate; } MISSILEPACKET;
typedef struct { int kind; VEC at; int owner, distance, power, lifeTime; } MINEPACKET;
typedef struct { int kind, on; VEC at; } CLOAKPACKET;
typedef struct { int kind, id, number; } PLAYERPACKET;
typedef struct { int kind, number, box, x, y, z; } QUAKEPACKET;

typedef struct { int used; VEC at; int pitch, heading, distance, owner, power, lifeTime, time, awake; } MINE;
typedef struct { int kind; double m[9]; } TEN;

/* What the net's part of the program sets while a packet comes in */
extern int netState, gamePaused, goalHeading, shieldTime, turnSpeedPitch, turnSpeedBank,
    turnSpeedHeading, gameRunning, resumeFlag, ownId, netFlag;
extern char levelFileName[];
extern MINE mines[];
extern TEN shipMatrix;
TEN anglesToMatrix(int, int, int);
int startNet(void), readNetPacket(void), writeTVPacket(), getTime();
void stopNet(void), displayMessage(), netFireStraight(), netFireSpreads(), startGroundQuake(), startBoxQuake(), hitShip(), warnMissileLock();
int playSFXPan(), distance(), textWidth(), heightBelow(), keyPressed(), getKey(), isGroundLogic();
void drawText(), drawClearText(), drawBrightText(), redrawCockpit(), redrawCockpitPicture(), waitNoKey(), clearFrame();
void matchPalette(), placeAtRandomGoal(), stopMusic(), resetCheats(), stopMissileLockSound(), setWindowSize(), clearWindow();
void setCameraMatrix(), pushTurnedMatrix(), drawModel(), popMatrix(), drawBigBlip(), drawRadarName();
void sendPlayerInfo(void), sendInfoInTime(void), drawPlayerRankings(void), drawBaseRanking(void);
void *addMine();

char macroLine[80];
int *playerModels[9];
char netLevelNames[8][80];
int hitPauses[8], savedHits[8], ownKills, ownDeaths, netLevelNumber, bytesSent, bytesReceived;
char netLevelPlaying[40], lastMessage[80], typedMessage[56], macros[10][40];
struct { int distance, isNear; } flyBys[8];
struct { int id, number; } playerIds[8];
REMOTE remotes[9];
PLAYER players[8];
int chosenShipTime, netStartTime;

int typingMessage = 0, chosenShipAngle = 0, trackedPlayer = 0, infoClock = 0, inNetGame = 0;
int playerColors[8] = { 223, 48, 80, 31, 127, 140, 175, 156 };
int chosenShip = 0, sendInfoFlag = 0;
char *shipNames[10] = {
    "Hellbender", "War Hammer", "Nemesis", "Sun Fire", "Sand Tiger", "Behemoth", "Silver Hornet", "Deathbringer", "Armored RV", 0
};
char *playerModelNames[10] = {
    "ship.bin", "netship2.bin", "netship3.bin", "netship4.bin", "netship5.bin", "netship6.bin", "netship7.bin",
    "netship8.bin", "netship9.bin", 0
};
char *netGameNames[4] = { "Normal", "Dogfight", "Team Dogfight", "Base Defender" };
int playerNumber = 0, playerCount = 1, listedPlayers = 0, playerAdded = 0;
/* What is called unused has its place in the program, but nothing uses it */
int unusedNet1 = 0, positionClock = 0, showRankingsFlag = 0, unusedNet2 = 0, smokeClock = 0;
char waitingSigns[4] = { '\\', '-', '/', '|' };
int blipColor = 96, blipStep = 1;

char levelFileName[80], netLongName[32], callsign[28];
int volatile packetFrom, receivedLength;
volatile int packetBad;
int playersWanted, ownId, *volatile receivedData;
static char lostText[40];
static char unusedNet[4096];        /* the program keeps this much room, but nothing uses it */
static int netStarted, lastHeard[8], frameClock;

int openNet(void)
{
    return startNet();
}

int netStart(void)
{
    return netStarted = startNet();
}

void closeNet(void)
{
    stopNet();
}

void netEnd(void)
{
    if (netStarted) {
        stopNet();
        netStarted = 0;
    }
    playerNumber = 0;
    playerCount = 1;
}

/* The next good packet, or 0 */
int *nextPacket(void)
{
    if (readNetPacket()) {
        bytesReceived += receivedLength;
        if (!packetBad)
            return receivedData;
        return 0;
    }
    return 0;
}

/* The same, for the dialog where the players gather */
int *nextLobbyPacket(void)
{
    if (readNetPacket()) {
        bytesReceived += receivedLength;
        if (!packetBad)
            return receivedData;
        return 0;
    }
    return 0;
}

void writePacket(int *packet, int length, int to)
{
    if (to < 0)
        writeTVPacket(packet, length, -1);
    else
        writeTVPacket(packet, length, to);
}

/* Sends it to one player, or with -1 to all */
void sendPacket(int *packet, int length, int to)
{
    if (to < 0)
        bytesSent += playerCount * length;
    else
        bytesSent += length;
    writePacket(packet, length, to);
}

int packetLength(int *packet);
void sendToAll(int *packet)
{
    int i;

    sendPacket(packet, packetLength(packet), -1);
}

/* What the player has set a key to say */
char *readMacro(int number)
{
    char s[20], *start, *end;
    int c;
    FILE *f;

    sprintf(s, "CommbatMacro#%d", number);
    f = fopen("setup.cfg", "rt");
    if (!f)
        error("Cannot open setup.cfg");
    while ((c = getc(f)) != EOF) {
        ungetc(c, f);
        fgets(macroLine, 79, f);
        macroLine[strlen(s)] = 0;
        if (!strcmp(macroLine, s)) {
            start = strchr(macroLine + 16, '"');
            if (!start)
                return 0;
            start++;
            end = strchr(start, '"');
            if (!end)
                return 0;
            *end = 0;
            return start;
        }
    }
    fclose(f);
    return 0;
}

void forgetPlayers(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        players[i].number = -1;
        hitPauses[i] = 0;
        savedHits[i] = 0;
        players[i].deaths = 0;
        players[i].kills = 0;
    }
}

void loadShipModels(void)
{
    int i, *p;

    netFlag = 1;
    for (i = 0; i < 9; i++)
        playerModels[i] = loadModel(playerModelNames[i]);
    p = playerModels[0];
    if (*p != 20)
        error("Bad ship model!");
    p[1] /= 4;
    for (i = 0; i < 9; i++)
        remotes[i].box = computeModelSize(playerModels[i]);
    forgetPlayers();
}

void killNetGame(void)
{
    int i;

    if (netFlag)
        for (i = 0; i < 9; i++)
            freeModel(playerModels[i]);
    netFlag = 0;
}

/* The size of a packet */
int packetLength(int *packet)
{
    switch (*packet) {
    case 0:
        return 0;
    case 1:
        return sizeof(POSITIONPACKET);
    case 2:
        return sizeof(SHOTSPACKET);
    case 3:
        return sizeof(MESSAGEPACKET);
    case 4:
        return 28;
    case 5:
        return 4;
    case 6:
        return sizeof(HITPACKET);
    case 7:
        return sizeof(POWERUPPACKET);
    case 8:
        return sizeof(NUMBERPACKET);
    case 9:
        return sizeof(KILLPACKET);
    case 10:
        return sizeof(ENEMYPACKET);
    case 11:
        return 4;
    case 12:
        return sizeof(NUMBERPACKET);
    case 13:
        return sizeof(PLAYER);
    case 14:
        return sizeof(RIDICULEPACKET);
    case 15:
        return sizeof(MISSILEPACKET);
    case 17:
        return sizeof(MINEPACKET);
    case 18:
        return sizeof(NUMBERPACKET);
    case 19:
        return sizeof(NUMBERPACKET);
    case 20:
        return sizeof(CLOAKPACKET);
    case 21:
        return sizeof(PLAYERPACKET);
    case 22:
        return 36;
    case 23:
        return sizeof(QUAKEPACKET);
    }
    error("Bad packet size!");
    return 4;
}

void receiveMessage(MESSAGEPACKET *packet)
{
    displayMessage(packet->text, 5 << 16);
    strcpy(lastMessage, packet->text);
}

extern volatile int packetFrom;

/* Where another player is */
void receivePosition(POSITIONPACKET *packet)
{
    int n = packetFrom;

    remotes[n].at[0] = packet->at.x;
    remotes[n].at[1] = packet->at.y;
    remotes[n].at[2] = packet->at.z;
    remotes[n].at[3] = packet->pitch;
    remotes[n].at[4] = packet->bank;
    remotes[n].at[5] = packet->heading;
    remotes[n].speed[0] = packet->velocity.x;
    remotes[n].speed[1] = packet->velocity.y;
    remotes[n].speed[2] = packet->velocity.z;
    remotes[n].speed[3] = packet->turnSpeedPitch;
    remotes[n].speed[4] = packet->turnSpeedBank;
    remotes[n].speed[5] = packet->turnSpeedHeading;
    remotes[n].shield = packet->shield;
    remotes[n].shieldTime = packet->shieldTime;
    remotes[n].known = 1;
}

/* Tells the others where this player is, eight times a second */
void sendPosition(void)
{
    POSITIONPACKET packet;

    if (netGame) {
        positionClock += frameTime;
        if (positionClock >= 0x2000) {
            positionClock -= 0x2000;
            packet.kind = 1;
            packet.at.x = ship.at.x;
            packet.at.y = ship.at.y;
            packet.at.z = ship.at.z;
            packet.pitch = ship.pitch;
            packet.bank = ship.bank;
            packet.heading = ship.heading;
            packet.velocity.x = velocity.x;
            packet.velocity.y = velocity.y;
            packet.velocity.z = velocity.z;
            packet.turnSpeedPitch = turnSpeedPitch;
            packet.turnSpeedBank = turnSpeedBank;
            packet.turnSpeedHeading = turnSpeedHeading;
            packet.shield = shield;
            packet.shieldTime = shieldTime;
            sendToAll(&packet);
            remotes[playerNumber].at[0] = ship.at.x;
            remotes[playerNumber].at[1] = ship.at.y;
            remotes[playerNumber].at[2] = ship.at.z;
            remotes[playerNumber].at[3] = ship.pitch;
            remotes[playerNumber].at[4] = ship.bank;
            remotes[playerNumber].at[5] = ship.heading;
            remotes[playerNumber].shield = shield;
        }
    }
}

/* Another player fires the guns: from where that player is now */
void receiveShots(SHOTSPACKET *packet)
{
    BODY body;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    body.at.x = remotes[packet->player].at[0];
    body.at.y = remotes[packet->player].at[1];
    body.at.z = remotes[packet->player].at[2];
    body.pitch = remotes[packet->player].at[3];
    body.bank = remotes[packet->player].at[4];
    body.heading = remotes[packet->player].at[5];
    sinA = sine(body.pitch);
    cosA = cosine(body.pitch);
    sinB = sine(body.bank);
    cosB = cosine(body.bank);
    sinC = sine(body.heading);
    cosC = cosine(body.heading);
    body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    body.m[2] = fixMul(sinC, cosA);
    body.m[3] = fixMul(sinB, cosA);
    body.m[4] = fixMul(cosB, cosA);
    body.m[5] = -sinA;
    body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    body.m[8] = fixMul(cosC, cosA);
    if (packet->weapon != 2)
        netFireStraight(&body, packet->power, packet->speed, packet->player, packet->weapon, packet->guns, packet->wing);
    else
        netFireSpreads(&body, packet->power, packet->speed, packet->player, packet->weapon, packet->guns, packet->wing);
}

/* Another player fires a missile */
void receiveMissile(MISSILEPACKET *packet)
{
    BODY body;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    body.at.x = packet->at.x;
    body.at.y = packet->at.y;
    body.at.z = packet->at.z;
    body.pitch = packet->turn[0];
    body.bank = packet->turn[1];
    body.heading = packet->turn[2];
    sinA = sine(packet->turn[0]);
    cosA = cosine(packet->turn[0]);
    sinB = sine(packet->turn[1]);
    cosB = cosine(packet->turn[1]);
    sinC = sine(packet->turn[2]);
    cosC = cosine(packet->turn[2]);
    body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    body.m[2] = fixMul(sinC, cosA);
    body.m[3] = fixMul(sinB, cosA);
    body.m[4] = fixMul(cosB, cosA);
    body.m[5] = -sinA;
    body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    body.m[8] = fixMul(cosC, cosA);
    newMissile(&body, packet->target, packet->power, packet->topSpeed, packet->owner, packet->speed, packet->weapon, packet->turnRate);
}

void receiveMine(MINEPACKET *packet)
{
    addMine(packet->at.x, packet->at.y, packet->at.z, packet->owner, packet->distance, packet->power, packet->lifeTime);
}

void sendMine(MINE *mine)
{
    MINEPACKET packet;

    packet.kind = 17;
    packet.at.x = mine->at.x;
    packet.at.y = mine->at.y;
    packet.at.z = mine->at.z;
    packet.owner = mine->owner;
    packet.distance = mine->distance;
    packet.power = mine->power;
    packet.lifeTime = mine->lifeTime;
    sendToAll(&packet);
}

void receiveMineGone(NUMBERPACKET *packet)
{
    if (packet->number >= 0 && packet->number < 100)
        mines[packet->number].used = 0;
    else
        error("Bad mine exploded packet");
}

void sendMineGone(int number)
{
    NUMBERPACKET packet;

    packet.kind = 18;
    packet.number = number;
    sendToAll(&packet);
}

void receiveMissileGone(NUMBERPACKET *packet)
{
    if (packet->number >= 0 && packet->number < 16) {
        missiles[packet->number].speed = 0;
        missiles[packet->number].lifeTime = 0;
        missiles[packet->number].target = -1;
        warnMissileLock();
    } else
        error("Bad missile exploded packet");
}

void sendMissileGone(int number)
{
    NUMBERPACKET packet;

    packet.kind = 19;
    packet.number = number;
    sendToAll(&packet);
}

void receiveCloak(CLOAKPACKET *packet)
{
    if (packet->on)
        playSFXPan(weaponTypes[29].sound, 4, &packet->at);
    else
        playSFXPan("uncloak2.wav", 4, &packet->at);
}

void sendCloak(int on, VEC *at)
{
    CLOAKPACKET packet;

    packet.kind = 20;
    packet.on = on;
    packet.at = *at;
    sendToAll(&packet);
}

void receiveQuake(QUAKEPACKET *packet)
{
    if (!packet->box)
        startGroundQuake(packet->number);
    else
        startBoxQuake(packet->number, packet->x, packet->y, packet->z);
}

void sendQuake(int number, int box, int x, int y, int z)
{
    QUAKEPACKET packet;

    packet.kind = 23;
    packet.number = number;
    packet.box = box;
    packet.x = x;
    packet.y = y;
    packet.z = z;
    sendToAll(&packet);
}

/* Terminal Velocity moves the others here between two packets. Here it is empty, but the program
   calls it. A guess: with a parameter in the old style, which the call leaves out, the compiler calls it too */
void movePlayers(n)
int n;
{
}

/* The one who shot this player hears of it */
void sendKilledBy(int player)
{
    KILLPACKET packet;
    char s[80];

    packet.kind = 9;
    packet.player = player;
    packet.by = playerNumber;
    sendPacket(&packet, packetLength(&packet), player);
    sprintf(s, "Killed by %s", players[player].name);
    displayMessage(s, 131072);
    ownDeaths++;
    players[playerNumber].deaths++;
}

void receiveHit(HITPACKET *packet)
{
    int before = shield;
    char s[80];

    hitShip(packet->power);
    if (before > 0 && shield <= 0) {
        if (playerNumber == packet->from) {
            sprintf(s, "You killed yourself");
            displayMessage(s, 131072);
            ownDeaths++;
            players[playerNumber].deaths++;
        } else
            sendKilledBy(packet->from);
    }
}

void receivePowerUpTaken(POWERUPPACKET *packet)
{
    int i, found = -1;

    for (i = 0; i < powerUpCount; i++)
        if (powerUps[i].at.x == packet->at.x && powerUps[i].at.y == packet->at.y && powerUps[i].at.z == packet->at.z) {
            found = i;
            break;
        }
    if (found != -1) {
        powerUps[found].kind |= 0x80000000;
        powerUps[found].time = 0;
    }
}

/* Gives every player a number */
void sendPlayerNumbers(void)
{
    PLAYERPACKET packet;
    int i;

    for (i = 0; i < playerCount; i++) {
        playerIds[i].number = i;
        packet.kind = 15;
        packet.number = i;
        packet.id = playerIds[i].id;
        sendToAll(&packet);
    }
}

/* A player's number has changed: the two change places in the list */
void receivePlayerNumber(PLAYERPACKET *packet)
{
    PLAYER t, *a, *b;
    int id;
    int i;

    id = packet->id;
    if (id == ownId) {
        if (playerNumber != packet->number) {
            a = &players[playerNumber];
            b = &players[packet->number];
            t = *a;
            *a = *b;
            *b = t;
            playerNumber = packet->number;
        }
    } else {
        a = &players[packet->number];
        b = 0;
        if (a->number != packet->id) {
            for (i = 0; i < playerCount; i++)
                if (players[i].number == packet->id) {
                    b = &players[i];
                    break;
                }
            t = *a;
            *a = *b;
            *b = t;
        }
    }
}

/* The way to the player that is tracked */
void measureWayToPlayer(void)
{
    float dx, dz;

    if (trackedEnemy >= 0) {
        currentGoal = 0;
        goals[0].kind = GOAL_TARGET;
        dx = DELTA(ship.at.x, remotes[trackedEnemy].at[0]);
        dz = DELTA(ship.at.z, remotes[trackedEnemy].at[2]);
        goalHeading = (int)(atan2(dx, dz) * 32768.0 / PI) - ship.heading & 65535;
        goalDistance = sqrt(dx * dx + dz * dz) / 65536.0;
    }
}

/* The next player to follow, or in a team game the base */
void trackPlayer(void)
{
    char s[40];

    trackedPlayer++;
    if (trackedPlayer >= playerCount)
        trackedPlayer = -2;
    if (trackedPlayer == playerNumber) {
        trackedPlayer++;
        if (trackedPlayer >= playerCount)
            trackedPlayer = -2;
    }
    if (players[trackedPlayer].flags & 2)
        trackedPlayer++;
    if (trackedPlayer < 0 && netGame != 3)
        trackedPlayer = 0;
    if (trackedPlayer == playerNumber) {
        trackedPlayer++;
        if (trackedPlayer >= playerCount)
            trackedPlayer = -2;
    }
    if (trackedPlayer < 0 && netGame == 1)
        trackedPlayer = 0;
    switch (trackedPlayer) {
    case -2:
        sprintf(s, "Tracking your base");
        break;
    case -1:
        sprintf(s, "Tracking enemy base");
        break;
    default:
        sprintf(s, "Tracking %s", players[trackedPlayer].name);
    }
    displayMessage(s, 131072);
}

void receiveExplosion(NUMBERPACKET *packet)
{
    BODY body;

    int n = packet->number;

    body.at.x = remotes[n].at[0];
    body.at.y = remotes[n].at[1];
    body.at.z = remotes[n].at[2];
    bigExplosion(&body, remotes[n].box.size);
}

void receiveKill(KILLPACKET *packet)
{
    char s[80];

    ownKills++;
    players[playerNumber].kills++;
    sprintf(s, "Killed %s", players[packet->by].name);
    displayMessage(s, 131072);
}

void receiveEnemyHealth(ENEMYPACKET *packet)
{
    ENEMY *enemy = &enemies[packet->enemy];
    ENEMYTYPE *type = &enemyTypes[enemy->type];
    VEC at;

    enemy->health = packet->health - packet->power;
    if (enemy->health <= 0)
        blowUpEnemy(enemy, type);
    else {
        at.x = enemies[packet->enemy].at.x;
        at.y = enemies[packet->enemy].at.y;
        at.z = enemies[packet->enemy].at.z;
        explodeSmall(&at, 65536);
        throwEnemyPart(&at, enemy, type);
    }
}

void sendAnswer(NUMBERPACKET *from)
{
    NUMBERPACKET packet;

    packet.kind = 12;
    packet.number = playerNumber;
    sendToAll(&packet);
}

void endOfSendAnswer(void *packet)
{
}

void emptyNet(void *packet)
{
}

/* Every five seconds the others hear who this is */
void sendInfoInTime(void)
{
    if (sendInfoFlag) {
        infoClock += frameTime;
        if (infoClock > 5 << 16 && frameTime || !(getTime() % 5u * (18 << 16)) && !frameTime) {
            if (frameTime)
                infoClock -= 5 << 16;
            sendPlayerInfo();
        }
    }
}

void sendPlayerInfo(void)
{
    PLAYER player;

    player = players[playerNumber];
    player.number = playerNumber;
    player.kills = ownKills;
    player.deaths = ownDeaths;
    player.kind = 13;
    strcpy(player.name, callsign);
    player.version = 1;
    player.ship = chosenShip;
    if (playerNumber == 0) {
        player.game = netGame;
        sprintf(player.level, "%s", levelFileName);
    } else {
        player.game = -1;
        sprintf(player.level, "bogus");
        player.unused68 = 0;
    }
    if (gamePaused)
        player.flags |= 4;
    else
        player.flags &= ~4;
    if (invisibleTime)
        player.flags |= 2;
    else
        player.flags &= ~2;
    if (remotes[playerNumber].shield > 0)
        player.dead = 0;
    else
        player.dead = 1;
    players[playerNumber] = player;
    sendToAll(&player);
}

void receivePlayerInfo(PLAYER *player)
{
    if (!playerNumber && !player->number)
        error("processPacketPlayer:won't let network tell me my own info");
    players[player->number] = *player;
    lastHeard[player->number] = getTime();
    if (players[player->number].dead)
        remotes[player->number].shield = 0;
}

/* Player 1 puts a team's base somewhere: no longer, only the random numbers are still drawn */
void placeBase(int team)
{
    if (team != 0 && team != 1)
        error("Bad base set");
    if (playerNumber)
        error("Non player 1 set position");
    rand();
    rand();
}

void updateBases(void)
{
}

void receiveRidicule(RIDICULEPACKET *packet)
{
    char s[40];
    VEC at;

    sprintf(s, "taunt%d.wav", packet->number);
    at.x = ship.at.x;
    at.y = ship.at.y;
    at.z = ship.at.z;
    playSFXPan(s, 2, &at);
    playSFXPan(s, 4, &at);
    sprintf(s, "Remote Ridicule from %s", packet->name);
    displayMessage(s, 0x50000);
}

/* Taunts another player, or with Shift sends what the key says */
void sendRidicule(int number)
{
    RIDICULEPACKET ridicule;
    VEC at;
    MESSAGEPACKET message;
    char s[80], *macro;

    if (!keys[42] && !keys[54]) {
        ridicule.kind = 14;
        ridicule.number = number;
        strcpy(ridicule.name, callsign);
        sendToAll(&ridicule);
        sprintf(s, "Sent Remote Ridicule #%d", number, players[trackedPlayer].name);
        displayMessage(s, 65536);
        sprintf(s, "taunt%d.wav", ridicule.number);
        at.x = ship.at.x;
        at.y = ship.at.y;
        at.z = ship.at.z;
        playSFXPan(s, 2, &at);
        playSFXPan(s, 4, &at);
    } else {
        macro = macros[number - 1];
        if (strlen(macro)) {
            message.kind = 3;
            sprintf(message.text, "%s: \"%s\"", callsign, macro);
            sendToAll(&message);
            sprintf(s, "Sent: %s", macro);
            displayMessage(s, 65536);
        }
    }
}

/* The line where a message is typed */
void typeMessage(void)
{
    MESSAGEPACKET message;
    char s[80];
    int n, c, width;

    solidBox(2, screenHeight - 9, screenWidth - 2, screenHeight - 2, 0);
    sprintf(s, "Enter Msg: %s_", typedMessage);
    drawText(s, 2, screenHeight - 9);
    width = textWidth(s) + 2;
    if (keyPressed()) {
        c = (char)getKey();
        n = strlen(typedMessage);
        if (c == 8 && n > 0)
            typedMessage[n - 1] = 0;
        if (c == 13 && n > 0) {
            message.kind = 3;
            sprintf(message.text, "%s: \"%s\"", callsign, typedMessage);
            sendToAll(&message);
            typingMessage = 0;
            sprintf(s, "Sent msg : %s", typedMessage);
            displayMessage(s, 65536);
            waitNoKey();
            redrawCockpit();
        }
        if (c == 13 && n == 0)
            typingMessage = 0;
        if (c > 31 && c < 128 && n < 30 && width < screenWidth - 12) {
            typedMessage[n] = c;
            typedMessage[n + 1] = 0;
        }
        if (c == 27)
            typingMessage = 0;
    }
}

/* Another player flies past */
void playFlyBy(int player)
{
    int sound = rand() / 8192;
    VEC at;

    at.x = remotes[player].at[0];
    at.y = remotes[player].at[1];
    at.z = remotes[player].at[2];
    switch (sound) {
    case 0:
        playSFXPan("flyby56.wav", 3, &at);
        break;
    case 1:
        playSFXPan("flyby60.wav", 3, &at);
        break;
    case 2:
        playSFXPan("flyby80.wav", 3, &at);
        break;
    default:
        playSFXPan("flyby81.wav", 3, &at);
    }
}

/* Do the others come near, and from the front? Then they are heard */
void checkPlayerFlyBys(void)
{
    TEN turn;
    double front;
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            int d;

            flyBys[i].distance = d = distance(ship.at.x, ship.at.y, ship.at.z, remotes[i].at[0], remotes[i].at[1],
                remotes[i].at[2]) / 65536;
            if (d < 40) {
                if (!flyBys[i].isNear) {
                    turn = anglesToMatrix(remotes[i].at[3], remotes[i].at[4], remotes[i].at[5]);
                    front = turn.m[2] * shipMatrix.m[2] + turn.m[5] * shipMatrix.m[5] + turn.m[8] * shipMatrix.m[8];
                    if (front < 0) {
                        playFlyBy(i);
                        flyBys[i].isNear = 1;
                    }
                }
            } else
                flyBys[i].isNear = 0;
        }
}

/* Players that were not heard of for a while are out */
void loseContact(void)
{
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber && (unsigned)(getTime() - lastHeard[i]) > 0x1200000 && !(players[i].flags & 4)
            && lastHeard[i] && remotes[i].shield > 0) {
            remotes[i].shield = 0;
            sprintf(lostText, "Lost contact with %s", players[i].name);
            displayMessage(lostText, 0x30000);
        }
}

void drawRankings(void);

/* What the game does for the network in every picture */
void processPacket(void)
{
    int i, *packet;
    char s[60];

    if (strcmp(netLevelPlaying, players[0].level) && levelRunning && playerNumber) {
        keys[keyEndGame] = 1;
        shield = 0;
        forgetPlayers();
        ownKills = 0;
        ownDeaths = 0;
    }
    for (i = 0; i < playerCount; i++) {
        hitPauses[i] -= frameTime;
        if (hitPauses[i] < 0)
            hitPauses[i] = 0;
        if (hitPauses[i] > 0x100000)
            hitPauses[i] = 0;
    }
    checkPlayerFlyBys();
    if (typingMessage) {
        if (directDrawFlag)
            lockFrame();
        typeMessage();
        unlockFrame();
    } else {
        if (keys[keyMultiTalk]) {
            keys[keyMultiTalk] = 0;
            typingMessage = 1;
            waitNoKey();
        }
        initKeyBuffer();
        typedMessage[0] = 0;
    }
    if (!typingMessage) {
        if (keys[keyMultiTaunt1]) {
            keys[keyMultiTaunt1] = 0;
            sendRidicule(1);
        } else if (keys[keyMultiTaunt2]) {
            keys[keyMultiTaunt2] = 0;
            sendRidicule(2);
        } else if (keys[keyMultiTaunt3]) {
            keys[keyMultiTaunt3] = 0;
            sendRidicule(3);
        } else if (keys[keyMultiTaunt4]) {
            keys[keyMultiTaunt4] = 0;
            sendRidicule(4);
        } else if (keys[keyMultiTaunt5]) {
            keys[keyMultiTaunt5] = 0;
            sendRidicule(5);
        } else if (keys[keyMultiTaunt6]) {
            keys[keyMultiTaunt6] = 0;
            sendRidicule(6);
        } else if (keys[keyMultiTaunt7]) {
            keys[keyMultiTaunt7] = 0;
            sendRidicule(7);
        }
    }
    if (keys[31] && !typingMessage) {
        keys[31] = 0;
        showRankingsFlag = 1 - showRankingsFlag;
        if (!showRankingsFlag) {
            clearFrame();
            redrawCockpitPicture();
        }
    }
    if (showRankingsFlag) {
        matchPalette(frameBuffer);
        drawRankings();
    }
    sendInfoInTime();
    if (netFlag) {
        sendPosition();
        movePlayers();
        loseContact();
        for (i = 0; i < playerCount; i++)
            savedHits[i] = fixMul(59000, savedHits[i]);
        for (;;) {
            packet = nextPacket();
            if (!packet)
                break;
            switch (*packet) {
            case 0:
                break;
            case 1:
                receivePosition(packet);
                break;
            case 2:
                receiveShots(packet);
                break;
            case 3:
                receiveMessage(packet);
                break;
            case 4:
                break;
            case 5:
                netState = 2;
                break;
            case 6:
                receiveHit(packet);
                break;
            case 7:
                receivePowerUpTaken(packet);
                break;
            case 8:
                receiveExplosion(packet);
                break;
            case 9:
                receiveKill(packet);
                break;
            case 10:
                receiveEnemyHealth(packet);
                break;
            case 11:
                sendAnswer(packet);
                break;
            case 12:
                break;
            case 13:
                receivePlayerInfo(packet);
                break;
            case 14:
                receiveRidicule(packet);
                break;
            case 15:
                receiveMissile(packet);
                break;
            case 17:
                receiveMine(packet);
                break;
            case 18:
                receiveMineGone(packet);
                break;
            case 19:
                receiveMissileGone(packet);
                break;
            case 20:
                receiveCloak(packet);
                break;
            case 21:
                break;
            case 22:
                break;
            case 23:
                receiveQuake(packet);
                break;
            default:
                sprintf(s, "Unknown packet type %d", *packet);
                error(s);
                break;
            }
        }
    }
}

void clearPlayers(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        remotes[i].known = 0;
        remotes[i].shield = 0;
    }
}

void swapInts(int *a, int *b)
{
    int old = *a;

    *a = *b;
    *b = old;
}

/* The players, the best first: two points for a kill, one less for a death */
void drawPlayerRankings(void)
{
    int score[8], order[8];
    char s[40];
    int i, j, n;

    if (directDrawFlag)
        lockFrame();
    for (i = 0; playerCount > i; i++) {
        order[i] = i;
        score[i] = players[i].kills * 2 - players[i].deaths;
    }
    for (i = 0; i < playerCount - 1; i++)
        for (j = i + 1; j < playerCount; j++)
            if (score[i] < score[j]) {
                swapInts(&score[i], &score[j]);
                swapInts(&order[i], &order[j]);
            }
    j = screenHeight * 98 / 480;
    sprintf(s, "Player Rankings");
    drawClearText(s, (screenWidth - textWidth(s)) / 2, j);
    j += 21;
    if (netGame == 1)
        drawClearText("Rank    Name", 3, j);
    else
        drawClearText("Rank    Team", 3, j);
    drawClearText("Call Sign", 90, j);
    drawClearText("Kill", 156, j);
    drawClearText("Death", 174, j);
    drawClearText("Score", 210, j);
    j += 16;
    for (i = 0; i < playerCount; i++) {
        n = order[i];
        sprintf(s, "%d", i + 1);
        drawClearText(s, 6, j);
        if (netGame == 1)
            drawClearText(players[n].name, 18, j);
        if (!remotes[n].shield && playerNumber != n)
            sprintf(s, "%s (out)", players[n].name);
        else
            sprintf(s, "%s", players[n].name);
        drawClearText(s, 90, j);
        sprintf(s, "%d", players[n].kills);
        drawClearText(s, 156, j);
        sprintf(s, "%d", players[n].deaths);
        drawClearText(s, 174, j);
        sprintf(s, "%d", score[i]);
        drawClearText(s, 210, j);
        j += 8;
    }
    unlockFrame();
}

void drawTeamRanking(void)
{
}

void drawBaseRanking(void)
{
    char s[80];
    int y = screenHeight - 49;

    sprintf(s, "Base Defender Team Ranking");
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    y += 14;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    y += 14;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    y += 14;
}

void drawRankings(void)
{
    switch (netGame) {
    case 1:
        drawPlayerRankings();
        break;
    case 2:
        drawPlayerRankings();
        drawTeamRanking();
        break;
    case 3:
        drawPlayerRankings();
        drawBaseRanking();
        break;
    }
}

/* Draws the others; those badly hit smoke every second */
void addPlayers(void)
{
    BODY body;
    int smoke, i;

    smoke = 0;

    smokeClock += frameTime;
    if (smokeClock > 65536) {
        smokeClock -= 65536;
        smoke = 1;
    }
    for (i = 0; i < playerCount; i++)
        if (remotes[i].shield > 0 && !(players[i].flags & 2) && remotes[i].known) {
            body.at.x = remotes[i].at[0];
            body.at.y = remotes[i].at[1];
            body.at.z = remotes[i].at[2];
            body.pitch = remotes[i].at[3];
            body.bank = remotes[i].at[4];
            body.heading = remotes[i].at[5];
            addObjectToWorld(&body, playerModels[players[i].ship], 65536);
            if (remotes[i].shield < 16384 && smoke)
                newSmoke(&body, remotes[i].box.size);
        }
}

void sendShots(int player, int weapon, int power, int guns, int wing, int speed)
{
    SHOTSPACKET packet;

    packet.kind = 2;
    packet.weapon = weapon;
    packet.power = power;
    packet.speed = speed;
    packet.player = player;
    packet.guns = guns;
    packet.wing = wing;
    sendToAll(&packet);
}

void sendMissile(MISSILE *missile)
{
    MISSILEPACKET packet;

    packet.kind = 15;
    packet.at.x = missile->at.x;
    packet.at.y = missile->at.y;
    packet.at.z = missile->at.z;
    packet.turn[0] = missile->turn[0];
    packet.turn[1] = missile->turn[1];
    packet.turn[2] = missile->turn[2];
    packet.target = missile->target;
    packet.power = missile->power;
    packet.topSpeed = missile->topSpeed;
    packet.owner = missile->owner;
    packet.speed = missile->speed;
    packet.weapon = missile->weapon;
    packet.turnRate = missile->turnRate;
    sendToAll(&packet);
}

void explodeAt(VEC *at, int owner)
{
    BODY body;

    body.at.x = at->x;
    body.at.y = at->y;
    body.at.z = at->z;
    newExplosion(&body, 60000, 1, 1);
}

/* This player hits another one */
void hitPlayer(int player, int power)
{
    HITPACKET packet;
    BODY body;

    packet.kind = 6;
    packet.power = power;
    packet.from = playerNumber;
    sendPacket(&packet, packetLength(&packet), player);
    body.at.x = remotes[player].at[0];
    body.at.y = remotes[player].at[1];
    body.at.z = remotes[player].at[2];
    newExplosion(&body, 60000, 1, 1);
    hitPauses[player] = 65536;
}

/* Does this player's shot hit another one? What cannot be sent at once is saved up */
int checkPlayerHit(VEC *at, int power, int from)
{
    int i, size;

    if (from != playerNumber)
        return 0;
    for (i = 0; playerCount > i; i++)
        if (playerNumber != i && !remotes[i].shieldTime && remotes[i].shield > 0) {
            size = remotes[i].box.size;
            if (DISTANCE(remotes[i].at[0], at->x) < size && DISTANCE(remotes[i].at[1], at->y) < size
                && DISTANCE(remotes[i].at[2], at->z) < size) {
                savedHits[i] = savedHits[i] + power;
                if (savedHits[i] > 65536)
                    savedHits[i] = 65536;
                if (!hitPauses[i]) {
                    hitPlayer(i, savedHits[i]);
                    savedHits[i] = 0;
                }
                return 1;
            }
        }
    return 0;
}

/* Hits all the others that are near, but one */
void damagePlayers(VEC *at, int size, int not, int power)
{
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != not && i != playerNumber && !remotes[i].shieldTime && !hitPauses[i] && remotes[i].shield > 0
            && DISTANCE(remotes[i].at[0], at->x) < size && DISTANCE(remotes[i].at[1], at->y) < size
            && DISTANCE(remotes[i].at[2], at->z) < size)
            hitPlayer(i, power);
}

void sendPowerUpTaken(int number)
{
    POWERUPPACKET packet;

    packet.kind = 7;
    packet.number = number;
    packet.at.x = powerUps[number].at.x;
    packet.at.y = powerUps[number].at.y;
    packet.at.z = powerUps[number].at.z;
    sendToAll(&packet);
}

/* At first each player begins at the goal with its number, after that at any */
void placeNetPlayer(void)
{
    if (ownDeaths > 0)
        placeAtRandomGoal(&ship);
    else {
        ship.at.x = goals[playerNumber].at.x;
        ship.at.y = goals[playerNumber].at.y;
        ship.at.z = goals[playerNumber].at.z;
        ship.pitch = goals[playerNumber].goal.count;
        ship.bank = goals[playerNumber].goal.list[0];
        ship.heading = goals[playerNumber].goal.list[1];
    }
    ship.at.y = heightBelow(ship.at.z, ship.at.x, ship.at.y);
    if (ship.at.y < 0)
        ship.at.y += 0x80000;
    else
        ship.at.y += 0x200000;
}

void sendExplosion(void)
{
    NUMBERPACKET packet;

    packet.kind = 8;
    packet.number = playerNumber;
    sendToAll(&packet);
}

void sendEnemyHealth(int number, int health, int power)
{
    ENEMYPACKET packet;

    packet.kind = 10;
    packet.enemy = number;
    packet.power = power;
    packet.health = health;
    sendToAll(&packet);
}

void measureFrameTime(void)
{
    int now = getTime();

    frameTime = (now - frameClock) / 18;
    if (frameTime > 16384 || frameTime < 0)
        frameTime = 16384;
    frameClock = now;
}

void drawTextInMiddle(char *text, int y)
{
    int x = (screenWidth - textWidth(text)) / 2;

    drawText(text, x, y);
}

/* Waits until all the players are there: false when the game is ended */
int waitForPlayers(void)
{
    char s[80];
    void *picture;
    int i, i2, y, bad, ready, sign;

    sign = 0;

    shield = 65536;
    for (i = 0; i < playerCount; i++)
        players[i].number = -1;
    stopMusic();
    picture = loadMenuPicture();
    do {
        processPacket();
        playerCount = listedPlayers;
        measureFrameTime();
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        ready = 0;
        sprintf(s, "Talking to other players...%c", waitingSigns[sign++ & 3]);
        drawBrightText(s, 30, 28);
        y = 42;
        drawBrightText("Player", 36, y);
        drawBrightText("Name", 78, y);
        drawBrightText("Call Sign", 144, y);
        y = 49;
        for (i = 0; i < playerCount; i++) {
            if (players[i].number != -1) {
                sprintf(s, "%d", i + 1);
                drawText(s, 48, y);
                drawText(players[i].name, 144, y);
                ready++;
            }
            y = y + 7;
        }
        y += 7;
        if (ready == playerCount) {
            sprintf(s, "Press SPACE to start", netGameNames[players[0].game]);
            y += 7;
            drawTextInMiddle(s, y);
            if (keys[57]) {
                keys[57] = 0;
                break;
            }
        }
        flipFrame();
    } while (!keys[keyEndGame]);
    if (picture)
        free(picture);
    if (keys[keyEndGame])
        return 0;
    bad = -1;
    for (i2 = 1; i2 < playerCount; i2++)
        if (players[i2].version != players[0].version)
            bad = i2;
    if (bad != -1) {
        sprintf(s, "Player %d has wrong game version.", bad + 1);
        error(s);
    }
    if (keys[keyEndGame])
        return 0;
    return 1;
}

/* Plays the level again and again, until this player leaves */
void playNetGame(void)
{
    MESSAGEPACKET message;
    int i, leaving;

    netGame = 1;
    resetCheats();
    clearPlayers();
    strcpy(netLevelPlaying, players[0].level);
    gameRunning = 0;
    resumeFlag = 0;
    for (i = 0; i < playerCount; i++) {
        lastHeard[i] = 0;
        hitPauses[i] = 0;
        savedHits[i] = 0;
        players[i].deaths = 0;
        players[i].kills = 0;
    }
    ownKills = 0;
    ownDeaths = 0;
    for (;;) {
        shieldTime = 65536;
        shield = 65536;
        if (gameRunning)
            resumeFlag = 1;
        resetWeapons(1);
        playLevel(players[0].level);
        stopMissileLockSound();
        if (keys[keyEndGame] || quitFlag) {
            message.kind = 3;
            sprintf(message.text, "%s leaves the game", callsign);
            sendToAll(&message);
            shield = 0;
            positionClock += 65536;
            sendPosition();
            if (!playerNumber) {
                netLevelNumber = 99;
                infoClock += 16 << 16;
                sendInfoInTime();
                leaving = 5;
                sendToAll(&leaving);
                ownKills = 0;
                ownDeaths = 0;
            }
            break;
        }
        gameRunning = 1;
        resumeFlag = 1;
    }
    waitNoKey();
}

/* The first player picks the level: -1 after Escape */
int selectPlanet(void)
{
    char s[80];
    int count;
    void *picture;
    int i, width, y, key, chosen = 0;
    char *title = "Select planet";
    FILE *f;

    picture = loadMenuPicture();
    f = fopen("furynet.ini", "rt");
    if (!f) {
        count = 8;
        sprintf(netLevelNames[0], "iowah");
        sprintf(netLevelNames[1], "Battledrome");
        sprintf(netLevelNames[2], "King of the Mountain");
        sprintf(netLevelNames[3], "Devil's Forge");
        sprintf(netLevelNames[4], "Power Pill");
        sprintf(netLevelNames[5], "Towers of Babel");
    } else {
        fscanf(f, "%d\n", &count);
        if (count > 8)
            count = 8;
        for (i = 0; i < count; i++)
            fgets(netLevelNames[i], 79, f);
        fclose(f);
    }
    waitNoKey();
    for (;;) {
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        width = textWidth(title);
        drawText(title, (screenWidth - width) / 2, 35);
        y = 49;
        for (i = 0; i < count; i++) {
            sprintf(s, "%s", netLevelNames[i]);
            width = textWidth(s);
            if (i == chosen)
                drawBrightText(s, (screenWidth - width) / 2, y);
            else
                drawText(s, (screenWidth - width) / 2, y);
            y += 7;
        }
        sprintf(s, "Use Up/Down/Enter to select");
        y += 7;
        width = textWidth(s);
        drawText(s, (screenWidth - width) / 2, y);
        flipFrame();
        key = toupper((char)getKey());
        if (keys[80]) {
            keys[80] = 0;
            chosen++;
            if (chosen >= count)
                chosen = 0;
        }
        if (keys[72]) {
            keys[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = count - 1;
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
        if (key == 13)
            break;
    }
    waitNoKey();
    if (picture)
        free(picture);
    return chosen;
}

void playDogfight(void)
{
    if (!playerNumber) {
        netLevelNumber = selectPlanet();
        if (netLevelNumber == -1)
            return;
    }
    netGame = 1;
    do
        netStartTime = getTime();
    while (!netStartTime);
    if (!waitForPlayers())
        return;
    playNetGame();
}

/* There have to be two teams for a team game */
int checkTeams(void)
{
    int i, teams = 0;

    if (netGame == 1)
        return 1;
    for (i = 0; i < playerCount; i++) {
        if (!players[i].team)
            teams |= 1;
        else
            teams |= 2;
    }
    if (teams != 3) {
        clearFrame();
        drawText("There need to be different teams.", 0, 0);
        drawText("Please select different ships.", 0, 7);
        flipFrame();
        waitNoKey();
        getKey();
        return 0;
    }
    return 1;
}

void playTeamDogfight(void)
{
    if (!playerNumber) {
        netLevelNumber = selectPlanet();
        if (netLevelNumber == -1)
            return;
    }
    netGame = 2;
    if (waitForPlayers() && checkTeams())
        playNetGame();
}

/* Nothing calls it */
void emptyDogfight(void)
{
}

void joinNetGame(void)
{
    if (!waitForPlayers())
        return;
    netGame = players[0].game;
    if (!checkTeams())
        return;
    playNetGame();
}

/* The chosen ship turns */
void drawChosenShip(void)
{
    BOX box;
    int at[4], now;

    setWindowSize(29, 27, 290, 124);
    clearWindow(0);
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    setCameraMatrix(0, 0, 0);
    box = computeModelSize(playerModels[chosenShip]);
    eyeX = 0;
    eyeY = 0;
    eyeZ = fixMul(-box.size, 0x18000);
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setPlace(at);
    pushTurnedMatrix(4096, 0, chosenShipAngle, 0, 0, 0);
    drawAllStars();
    drawModel(playerModels[chosenShip]);
    popMatrix();
    now = getTime();
    frameTime = (now - chosenShipTime) / 18;
    if (frameTime > 0x4000)
        frameTime = 0x4000;
    chosenShipTime = now;
    chosenShipAngle += frameTime / 8;
    setWindowSize(0, 0, screenWidth, screenHeight);
}

/* The enemies, the things to take and the other players on the radar */
void drawNetRadar(void)
{
    int i, s = sine(cameraHeading), c = cosine(cameraHeading), logic;
    ENEMY *enemy;

    for (i = 0; enemyCount > i; i++) {
        enemy = &enemies[i];
        if (enemy->health > 0 && enemy->state != 301) {
            logic = enemyTypes[enemy->type].logic;
            if (logic != 18 && logic != 33) {
                if (isGroundLogic(logic))
                    penColor = 63;
                else
                    penColor = 148;
                drawBigBlip(enemy->at.x, enemy->at.y, enemy->at.z, s, c);
            }
        }
    }
    blipColor = blipColor + blipStep;
    if (blipColor > 127) {
        blipColor = 126;
        blipStep = -1;
    }
    if (blipColor < 96) {
        blipColor = 97;
        blipStep = 1;
    }
    i = 0;
    for (; i < powerUpCount; i++) {
        penColor = blipColor;
        if (!(powerUps[i].kind & 0x80000000))
            drawBigBlip(powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, s, c);
    }
    penColor = 151;
    for (i = 0; i < playerCount; i++)
        if (i != playerNumber && remotes[i].shield > 0 && !(players[i].flags & 2)) {
            drawBigBlip(remotes[i].at[0], remotes[i].at[1], remotes[i].at[2], s, c);
            drawRadarName(remotes[i].at[0], remotes[i].at[1], remotes[i].at[2], s, c, i);
        }
}

void countSuicide(void)
{
    ownDeaths++;
}

VEC playerPlace(int player)
{
    VEC at;

    at.x = remotes[player].at[0];
    at.y = remotes[player].at[1];
    at.z = remotes[player].at[2];
    return at;
}

int hitPlayers(VEC *point, int power)
{
    VEC at;

    at.x = point->x;
    at.y = point->y;
    at.z = point->z;
    return checkPlayerHit(&at, power, playerNumber);
}
