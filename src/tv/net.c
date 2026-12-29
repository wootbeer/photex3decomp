#include "game.h"
#include "double.h"
int packetFrom;

/* declared by address */
extern VEC velocity;
extern int powerUpCount, packetBad, chaseView, netFlag, levelRunning, shipPitch, shipBank, shipHeading, netGame,
    shieldTime, shield, turnSpeedPitch, turnSpeedBank, turnSpeedHeading, penColor, frameBuffer;
void showRankings();
void addObjectToWorld();
void drawText();
int playSFXPan();
void hitShip();
int getTime();
void drawClearText();
int newLaser();
int newExplosion();
void newSmoke();
void bigExplosion();
int hitEnemies();
void drawMapDot();
void displayMessage();
void solidBox();
int groundHeight();
void freeModel();
void matchPalette();
void trackPlayer();
void sendPlayerInfo();
int waitForPlayers();
void playNetGame();
int selectPlanet();
int initCommit();
int receivePacket();
int sendPacket();
int textWidth();
void waitNoKey();
void endOfSendAnswer();
void showPlayerRankings();
void showTeamRanking();
void showBaseRanking();

typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;
typedef struct { int kind, number, kills, suicides; char pilot[20], name[20]; int version, team, ship, game; char level[20]; VEC basePlaces[2]; int basesDestroyed[2]; } PLAYER;
extern struct { VEC at; int kind, size, time; } powerUps[];
extern struct { VEC at; int kind, name[20], pitch, bank, heading, restOfGoal[14]; } goals[];
typedef struct { int limits[9], size, hitBox[3]; } BOX;
typedef struct { int at[6], speed[6], known; BOX box; int shield, shieldTime; } REMOTE;
char macros[10][40];
REMOTE remotes[8];
int commitPlayers;

extern struct { VEC at; int turnAndType[4], health, showComplex, startHealth, logicPlaces[15], state, restOfEnemy[19]; } *enemies;

typedef struct { float a[10]; } TEN;
extern TEN shipMatrix;
TEN anglesToMatrix(int, int, int);
BOX computeModelSize(int *);
char *readMacro(int);
extern char pilotName[], callSign[];
extern char keys[128];
extern int *receivedData;
extern int goalDistance, currentGoal;
int hitPauses[8];
char macroLine[80];
int netLevelNumber, consolePlayer;
extern int zoom, resumeFlag, gameRunning, goalBearing, lightZ, lightY, lightX;
typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;
void *loadMenuPicture(void);
int playLevel();
void loadLevel();
void popMatrix();
void showPicture();
int waitIdle();
void setWindowSize();
void drawBrightText();
int setPlace();
void drawModel();
void drawAllStars();
void setCameraMatrix();
void pushTurnedMatrix();
char netLevelPlaying[40];
int *playerModels[8], enemyBase, ownKills;
void stopMusic();
void resetWeapons();
int editLineAnimated();
void drawChosenShip();

int typingMessage = 0;
int playerColors[] = { 223, 48, 80, 31, 127, 140, 175, 156 };
int chosenShip = 0;
char *playerModelNames[8] = {
    "snowftr.bin", "icebrd.bin", "hawk.bin", "gull1.bin", "snowftr.bin", "icebrd.bin", "hawk.bin", "gull1.bin"
};
char *netGameNames[4] = { "Normal", "Dogfight", "Team Dogfight", "Base Defender" };
int playerNumber = 0, playerCount = 1, positionClock = 0, trackedPlayer = 0, infoClock = 0, showRankingsFlag = 0,
    unusedNet = 0, smokeClock = 0, chosenShipAngle = 0;
PLAYER players[8];
extern int netGameKind;          /* is players[0].game; with that waitForPlayers has other registers */
int ownSuicides;

/* What the player has set a key to say */
char *readMacro(int n)
{
    char s[20], *start, *end;
    int c;
    FILE *f;

    sprintf(s, "CommbatMacro#%d", n);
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

    for (i = 0; i < playerCount; i++)
        players[i].number = -1;
}

/* Starts a game over the network, if COMMIT started this program */
void initNetGame(void)
{
    char s[80], *macro;
    int i;

    netFlag = initCommit();
    printf("Net play flag is : %d\n", netFlag);
    if (netFlag) {
        playerNumber = consolePlayer;
        playerCount = commitPlayers;
        printf("I am player #%d\n", playerNumber);
        printf("There are %d players total.\n", playerCount);
        if (playerCount > 8) {
            sprintf(s, "Too many players (%d max)", 8);
            error(s);
        }
        for (i = 0; i < 8; i++) {
            playerModels[i] = loadModel(playerModelNames[i]);
            remotes[i].box = computeModelSize(playerModels[i]);
        }
        sprintf(pilotName, "PN:%d", playerNumber);
        sprintf(callSign, "CS:%d", playerNumber);
        keys[28] = 1;
        trackPlayer();
        for (i = 0; i < 10; i++) {
            macro = readMacro(i);
            if (macro) {
                strcpy(macros[i], macro);
                printf("Macro %d: %s\n", i, macro);
            }
        }
        for (i = 0; i < playerCount; i++)
            players[i].number = -1;
    }
}

char typedMessage[80];
char lastMessage[80];
struct { int distance, isNear; } flyBys[8];
int frameClock, ownBase;

void killNetGame(void)
{
    int i;

    if (netFlag)
        for (i = 0; i < 8; i++)
            freeModel(playerModels[i]);
}

/* The size of a packet */
int packetLength(int *packet)
{
    switch (*packet) {
    case 4:
    case 14:
        return 28;
    case 5:
    case 11:
        return 4;
    case 1:
        return 64;
    case 2:
        return 44;
    case 3:
        return 48;
    case 6:
    case 9:
        return 12;
    case 7:
        return 20;
    case 8:
    case 12:
        return 8;
    case 10:
        return 16;
    case 13:
        return 124;
    }
    error("Bad packet size!");
    return 4;
}

/* Sends it to all the others */
void sendToAll(int *packet)
{
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber)
            sendPacket(packet, packetLength(packet), i);
}

/* The next good packet, or 0 */
int *nextPacket(void)
{
    if (receivePacket()) {
        if (!packetBad)
            return receivedData;
        return 0;
    }
    return 0;
}

void receiveMessage(int *packet)
{
    displayMessage(packet + 1, 5 << 16);
    strcpy(lastMessage, (char *)(packet + 1));
}

/* Where another player is */
void receivePosition(int *packet)
{
    remotes[packetFrom].at[0] = packet[1];
    remotes[packetFrom].at[1] = packet[2];
    remotes[packetFrom].at[2] = packet[3];
    remotes[packetFrom].at[3] = packet[4];
    remotes[packetFrom].at[4] = packet[5];
    remotes[packetFrom].at[5] = packet[6];
    remotes[packetFrom].speed[0] = packet[7];
    remotes[packetFrom].speed[1] = packet[8];
    remotes[packetFrom].speed[2] = packet[9];
    remotes[packetFrom].speed[3] = packet[10];
    remotes[packetFrom].speed[4] = packet[11];
    remotes[packetFrom].speed[5] = packet[12];
    remotes[packetFrom].shield = packet[13];
    remotes[packetFrom].shieldTime = packet[14];
    remotes[packetFrom].known = 1;
}

char planetNames[6][80];
int chosenShipTime;

/* Tells the others where this player is, eight times a second */
void sendPosition(void)
{
    int packet[16];

    if (netGame) {
        positionClock += frameTime;
        if (positionClock >= 0x2000) {
            positionClock -= 0x2000;
            packet[0] = 1;
            packet[1] = ship.x;
            packet[2] = ship.y;
            packet[3] = ship.z;
            packet[4] = shipPitch;
            packet[5] = shipBank;
            packet[6] = shipHeading;
            packet[7] = velocity.x;
            packet[8] = velocity.y;
            packet[9] = velocity.z;
            packet[10] = turnSpeedPitch;
            packet[11] = turnSpeedBank;
            packet[12] = turnSpeedHeading;
            packet[13] = shield;
            packet[14] = shieldTime;
            sendToAll(packet);
        }
    }
}

/* Where another player is, and how the ship is turned */
void receiveShot(int *packet)
{
    int cosB, cosC, cosA, sinC, sinA, sinB;
    BODY body;

    body.at.x = packet[1];
    body.at.y = packet[2];
    body.at.z = packet[3];
    body.pitch = packet[4];
    body.bank = packet[5];
    body.heading = packet[6];
    sinA = sine(packet[4]);
    cosA = cosine(packet[4]);
    sinB = sine(packet[5]);
    cosB = cosine(packet[5]);
    sinC = sine(packet[6]);
    cosC = cosine(packet[6]);
    body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    body.m[2] = fixMul(sinC, cosA);
    body.m[3] = fixMul(sinB, cosA);
    body.m[4] = fixMul(cosB, cosA);
    body.m[5] = -sinA;
    body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    body.m[8] = fixMul(cosC, cosA);
    newLaser(&body, packet[8], packet[9], packet[10], packet[7]);
}

void movePlayers(void)
{
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            remotes[i].at[0] += fixMul(remotes[i].speed[0], frameTime);
            remotes[i].at[1] += fixMul(remotes[i].speed[1], frameTime);
            remotes[i].at[2] += fixMul(remotes[i].speed[2], frameTime);
            remotes[i].at[3] += fixMul(remotes[i].speed[3], frameTime);
            remotes[i].at[4] += fixMul(remotes[i].speed[4], frameTime);
            remotes[i].at[5] += fixMul(remotes[i].speed[5], frameTime);
        }
}

void sendKilled(int player)
{
    int packet[3];
    char s[80];

    packet[0] = 9;
    packet[1] = player;
    packet[2] = playerNumber;
    sendPacket(packet, packetLength(packet), player);
    sprintf(s, "Killed by %s", players[player].name);
    displayMessage(s, 131072);
}

void receiveHit(int *packet)
{
    int before = shield;

    hitShip(packet[1]);
    if (before > 0 && shield <= 0)
        sendKilled(packet[2]);
}

void receivePowerUpTaken(int *packet)
{
    int i, found = -1;

    for (i = 0; i < powerUpCount; i++)
        if (powerUps[i].at.x == packet[2] && powerUps[i].at.y == packet[3] && powerUps[i].at.z == packet[4]) {
            found = i;
            break;
        }
    if (found != -1) {
        powerUps[found].kind |= 0x80000000;
        powerUps[found].time = 0;
    }
}

/* The way to the player, or in a team game the base, that this player follows; the Enter key and the button pick the next */
void trackPlayer(void)
{
    int angle;
    int x, z;
    char s[40];
    float dx, dz, x2, z2;

    if (!players[playerNumber].team) {
        ownBase = 0;
        enemyBase = 1;
    } else {
        ownBase = 1;
        enemyBase = 0;
    }
    if (keys[28] && !typingMessage) {
        trackedPlayer++;
        if (trackedPlayer >= playerCount)
            trackedPlayer = -2;
        if (trackedPlayer == playerNumber) {
            trackedPlayer++;
            if (trackedPlayer >= playerCount)
                trackedPlayer = -2;
        }
        if (trackedPlayer < 0 && netGame != 3)
            trackedPlayer = 0;
        if (trackedPlayer == playerNumber) {
            trackedPlayer++;
            if (trackedPlayer >= playerCount)
                trackedPlayer = -2;
        }
        if (trackedPlayer < 0 && netGame == 1)
            trackedPlayer = 0;
    }
    if ((keys[28] || keys[14]) && !typingMessage) {
        keys[28] = 0;
        keys[14] = 0;
        switch (trackedPlayer) {
        case -2:
            sprintf(s, "Tracking your base");
            break;
        case -1:
            sprintf(s, "Tracking enemy base");
            break;
        default:
            if (netGame == 1)
                sprintf(s, "Tracking %s", players[trackedPlayer].name);
            else if (players[playerNumber].team == players[trackedPlayer].team)
                sprintf(s, "%s (Friend)", players[trackedPlayer].name);
            else
                sprintf(s, "%s (Foe)", players[trackedPlayer].name);
        }
        displayMessage(s, 131072);
    }
    currentGoal = 0;
    goals[0].kind = GOAL_TARGET;
    switch (trackedPlayer) {
    case -2:
        x = enemies[ownBase].at.x;
        z = enemies[ownBase].at.z;
        break;
    case -1:
        x = enemies[enemyBase].at.x;
        z = enemies[enemyBase].at.z;
        break;
    default:
        x = remotes[trackedPlayer].at[0];
        z = remotes[trackedPlayer].at[2];
    }
    dx = DELTA(ship.x, x);
    dz = DELTA(ship.z, z);
    angle = atan2(dx, dz) * 32768.0 / PI;
    x2 = dx * dx;
    z2 = dz * dz;
    goalDistance = sqrt(x2 + z2) / 65536.0;
    goalBearing = angle - shipHeading & 65535;
}

void receiveExplosion(int *packet)
{
    BODY body;
    int i = packet[1];

    body.at.x = remotes[i].at[0];
    body.at.y = remotes[i].at[1];
    body.at.z = remotes[i].at[2];
    bigExplosion(&body, remotes[i].box.size);
}

void receiveKill(int *packet)
{
    char s[80];

    if (netGame != 1 && players[packet[2]].team == players[playerNumber].team) {
        ownSuicides++;
        sprintf(s, "Killed %s (friend)", players[packet[2]].name);
    } else {
        ownKills++;
        sprintf(s, "Killed %s", players[packet[2]].name);
    }
    displayMessage(s, 131072);
}

void receiveEnemyHealth(int *packet)
{
    int y;
    VEC at;
    int z, x;

    if (enemies[packet[1]].health > packet[2])
        enemies[packet[1]].health = packet[2];
    x = enemies[packet[1]].at.x;
    at.x = x;
    y = enemies[packet[1]].at.y;
    at.y = y;
    z = enemies[packet[1]].at.z;
    at.z = z;
    hitEnemies(&at, packet[3]);
}

void sendAnswer(void)
{
    int packet[2];

    packet[1] = playerNumber;
    packet[0] = 12;
    sendPacket(packet, packetLength(packet), 0);
    endOfSendAnswer();
}

void endOfSendAnswer(void)
{
}

/* Every five seconds the others hear who this is */
void sendPlayerInfo(void)
{
    PLAYER player;

    infoClock += frameTime;
    if (infoClock > 5 << 16) {
        infoClock -= 5 << 16;
        player = players[playerNumber];
        player.kind = 13;
        player.number = playerNumber;
        player.kills = ownKills;
        player.suicides = ownSuicides;
        strcpy(player.pilot, pilotName);
        strcpy(player.name, callSign);
        player.version = 1;
        player.ship = chosenShip;
        player.team = chosenShip >= 2;
        if (playerNumber == 0) {
            player.game = netGame;
            sprintf(player.level, "multi%d.lvl", netLevelNumber + 1);
        } else {
            player.game = -1;
            sprintf(player.level, "bogus");
        }
        sendToAll(&player);
        players[playerNumber] = player;
    }
}

void receivePlayerInfo(PLAYER *player)
{
    if (!playerNumber && !player->number)
        error("Cannot send to self!");
    players[player->number] = *player;
}

/* Player 1 puts a team's base somewhere */
void placeBase(int team)
{
    int x, z;

    if (team != 0 && team != 1)
        error("Bad base set");
    if (playerNumber)
        error("Non player 1 set position");
    x = rand() * 56 / 32767u + 4;
    z = rand() * 24 / 32767u + 4;
    z += team * 32;
    x <<= 20;
    z <<= 20;
    players[0].basePlaces[team].x = x;
    players[0].basePlaces[team].z = z;
    players[0].basePlaces[team].y = groundHeight(z, x);
}

/* Puts the bases back */
void updateBases(void)
{
    int i;

    if (netGame != 3)
        return;
    if (!playerNumber) {
        if (enemies[0].state == 100 || enemies[0].health <= 0) {
            placeBase(0);
            players[0].basesDestroyed[1]++;
        }
        if (enemies[1].state == 100 || enemies[1].health <= 0) {
            placeBase(1);
            players[0].basesDestroyed[0]++;
        }
    }
    for (i = 0; i < 2; i++) {
        if (players[0].basePlaces[i].x != enemies[i].at.x || players[0].basePlaces[i].z != enemies[i].at.z) {
            enemies[i].health = enemies[i].startHealth;
            enemies[i].state = 0;
        }
        enemies[i].at.x = players[0].basePlaces[i].x;
        enemies[i].at.z = players[0].basePlaces[i].z;
        enemies[i].at.y = groundHeight(enemies[i].at.z, enemies[i].at.x);
    }
}

void receiveRidicule(int *packet)
{
    char s[40];
    VEC at;

    sprintf(s, "tri%d.wav", packet[1]);
    at.x = ship.x;
    at.y = ship.y;
    at.z = ship.z;
    playSFXPan(s, 2, &at);
    playSFXPan(s, 3, &at);
    sprintf(s, "Remote Ridicule from %s", packet + 2);
    displayMessage(s, 0x50000);
}

/* A function key: laughs at another player, or with Shift sends what the key says */
void sendRidicule(int n)
{
    struct { int kind, n; char name[20]; } ridicule;
    VEC at;
    struct { int kind; char text[44]; } message;
    char s[80], *macro;

    if (!keys[42] && !keys[54]) {
        ridicule.n = n;
        ridicule.kind = 14;
        strcpy(ridicule.name, callSign);
        sendToAll(&ridicule);
        sprintf(s, "Sent Remote Ridicule #%d", n, players[trackedPlayer].name);
        displayMessage(s, 65536);
        sprintf(s, "tri%d.wav", ridicule.n);
        at.x = ship.x;
        at.y = ship.y;
        at.z = ship.z;
        playSFXPan(s, 2, &at);
        playSFXPan(s, 3, &at);
        return;
    }
    macro = macros[n - 1];
    if (strlen(macro)) {
        message.kind = 3;
        sprintf(message.text, "%s: \"%s\"", callSign, macro);
        sendToAll(&message);
        sprintf(s, "Sent msg : %s", macro);
        displayMessage(s, 65536);
        waitNoKey();
    }
}

/* The line where a message is typed */
void typeMessage(void)
{
    struct { int kind; char text[44]; } message;
    char s[80];
    int n, c, width;

    solidBox(2, screenHeight - 10, screenWidth - 2, screenHeight - 2, 0);
    sprintf(s, "Enter Msg: %s_", typedMessage);
    drawText(s, 2, screenHeight - 10);
    width = textWidth(s) + 2;
    if (keyPressed()) {
        c = (unsigned char)getKey();
        n = strlen(typedMessage);
        if (c == 8 && n > 0)
            typedMessage[n - 1] = 0;
        if (c == 13 && n > 0) {
            message.kind = 3;
            sprintf(message.text, "%s: \"%s\"", callSign, typedMessage);
            sendToAll(&message);
            typingMessage = 0;
            sprintf(s, "Sent msg : %s", typedMessage);
            displayMessage(s, 65536);
            waitNoKey();
        }
        if (c == 13 && n == 0)
            typingMessage = 0;
        if (c > 31 && c < 128 && n < 30 && width < screenWidth - 16) {
            typedMessage[n] = c;
            typedMessage[n + 1] = 0;
        }
        if (c == 27)
            typingMessage = 0;
    }
}

/* Another player flies past */
void playFlyBy(int n)
{
    int sound = rand() / 8192;
    VEC at;

    at.x = remotes[n].at[0];
    at.y = remotes[n].at[1];
    at.z = remotes[n].at[2];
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
void checkFlyBys(void)
{
    int i;
    float front;
    TEN turn;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            flyBys[i].distance = distance(ship.x, ship.y, ship.z, remotes[i].at[0], remotes[i].at[1],
                remotes[i].at[2]) / 65536;
            if (flyBys[i].distance < 40) {
                if (!flyBys[i].isNear) {
                    turn = anglesToMatrix(remotes[i].at[3], remotes[i].at[4], remotes[i].at[5]);
                    front = turn.a[3] * shipMatrix.a[3];
                    front += turn.a[6] * shipMatrix.a[6];
                    front += turn.a[9] * shipMatrix.a[9];
                    if (front < 0) {
                        playFlyBy(i);
                        flyBys[i].isNear = 1;
                    }
                }
            } else
                flyBys[i].isNear = 0;
        }
}

/* What the game does for the network in every picture */
void processPacket(void)
{
    struct { int kind, number; } answer;
    int i, *packet, n;

    if (keys[38] && !typingMessage) {
        displayMessage(lastMessage, 10 << 16);
        keys[38] = 0;
    }
    if (strcmp(netLevelPlaying, players[0].level) && levelRunning && playerNumber) {
        keys[1] = 1;
        shield = 0;
        for (i = 0; i < playerCount; i++)
            players[i].number = -1;
        ownKills = 0;
        ownSuicides = 0;
    }
    for (i = 0; i < playerCount; i++) {
        hitPauses[i] -= frameTime;
        if (hitPauses[i] < 0)
            hitPauses[i] = 0;
    }
    checkFlyBys();
    if (typingMessage)
        typeMessage();
    else {
        if (keys[20]) {
            keys[20] = 0;
            typingMessage = 1;
            waitNoKey();
        }
        initKeyBuffer();
        typedMessage[0] = 0;
    }
    trackPlayer();
    for (i = 59; i <= 68; i++)
        if (keys[i]) {
            keys[i] = 0;
            sendRidicule(i - 58);
        }
    if (keys[31] && !typingMessage) {
        keys[31] = 0;
        showRankingsFlag = 1 - showRankingsFlag;
        if (!showRankingsFlag)
            clearFrame();
    }
    if (showRankingsFlag) {
        matchPalette(frameBuffer);
        showRankings();
    }
    chaseView = 0;
    sendPlayerInfo();
    updateBases();
    if (netFlag) {
        sendPosition();
        movePlayers();
        for (;;) {
            packet = nextPacket();
            if (!packet)
                break;
            switch (*packet) {
            case 1:
                receivePosition(packet);
                break;
            case 2:
                receiveShot(packet);
                break;
            case 3:
                receiveMessage(packet);
                break;
            case 4:
            case 5:
                break;
            case 6:
                n = shield;
                hitShip(packet[1]);
                if (n > 0 && shield <= 0)
                    sendKilled(packet[2]);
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
                answer.kind = 12;
                answer.number = playerNumber;
                sendPacket(&answer, packetLength(&answer), 0);
                break;
            case 12:
                break;
            case 13:
                receivePlayerInfo(packet);
                break;
            case 14:
                receiveRidicule(packet);
                break;
            default:
                error("Unknown packet!");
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

/* The players, the best first */
void showPlayerRankings(void)
{
    /* wording found by trying; the original's is not known */
    char s[40];
    int rank, y1, y7, y6, y, order[8], j, k, score[8], n, y2, m, m1, copy;
    int first, y4, nextY, y5, m2;

    for (k = 0; k < playerCount; k++) {
        order[k] = k;
        score[k] = players[k].kills - players[k].suicides;
    }
    for (k = 0; k < playerCount - 1; k++)
        for (j = k + 1; j < playerCount; j++)
            if (score[k] < score[j]) {
                first = k;
                copy = first;
                swapInts(&score[copy], &score[j]);
                swapInts(&order[k], &order[j]);
            }
    sprintf(s, "Player Rankings");
    y = 64;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, 48);
    if (netGame == 1)
        drawClearText("Rank    Name", 3, y);
    else
        drawClearText("Rank    Team", 3, y);
    y7 = y6 = copy = y5 = y4 = copy = y2 = y1 = y;
    drawClearText("Call Sign", 120, y7);
    drawClearText("Kill", 232, y);
    drawClearText("Sui", 256, y);
    drawClearText("Score", 280, y);
    y += 16;
    for (k = 0; k < playerCount; k++) {
        n = order[k];
        rank = k;
        sprintf(s, "%d", rank + 1);
        drawClearText(s, 8, y);
        if (netGame == 1)
            drawClearText(players[n].pilot, 24, y);
        else if (players[n].team == 0)
            drawClearText("Arctic", 24, y);
        else
            drawClearText("Canyon", 24, y);
        m = m2 = m1 = n;
        if (remotes[m].shield == 0 && m != playerNumber)
            sprintf(s, "%s (out)", players[n].name);
        else
            sprintf(s, "%s", players[n].name);
        drawClearText(s, 120, y);
        sprintf(s, "%d", players[n].kills);
        drawClearText(s, 240, y);
        sprintf(s, "%d", players[n].suicides);
        drawClearText(s, 264, y);
        sprintf(s, "%d", score[k]);
        drawClearText(s, 288, y);
        y += 8;
        nextY = y;
        n = nextY;
        y = n;
    }
}

void showTeamRanking(void)
{
    char s[80];
    int i, kills, suicides, y;

    y = screenHeight;
    sprintf(s, "Team Dogfight Ranking");
    y -= 56;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    y += 16;
    kills = 0;
    suicides = 0;
    for (i = 0; i < playerCount; i++)
        if (players[i].team == 0) {
            suicides += players[i].suicides;
            kills += players[i].kills;
        }
    sprintf(s, "Arctic Team : Kills %d, Suicides %d, Score : %d", kills, suicides, kills - suicides);
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    y += 16;
    kills = 0;
    suicides = 0;
    for (i = 0; i < playerCount; i++)
        if (players[i].team == 1) {
            suicides += players[i].suicides;
            kills += players[i].kills;
        }
    sprintf(s, "Canyon Team : Kills %d, Suicides %d, Score : %d", kills, suicides, kills - suicides);
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
}

void showBaseRanking(void)
{
    char s[80];
    int y = screenHeight;

    sprintf(s, "Base Defender Team Ranking");
    y -= 56;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    sprintf(s, "Arctic Team : Bases Destroyed : %d", players[0].basesDestroyed[0]);
    y += 16;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
    sprintf(s, "Canyon Team : Bases Destroyed : %d", players[0].basesDestroyed[1]);
    y += 16;
    drawClearText(s, (screenWidth - textWidth(s)) / 2, y);
}

void showRankings(void)
{
    switch ((unsigned)netGame) {
    case 1:
        showPlayerRankings();
        break;
    case 2:
        showPlayerRankings();
        showTeamRanking();
        break;
    case 3:
        showPlayerRankings();
        showBaseRanking();
        break;
    }
}

/* Draws the others; those badly hit smoke every second */
void addPlayers(void)
{
    int i, smoke = 0;
    BODY body;

    smokeClock += frameTime;
    if (smokeClock > 65536) {
        smoke = 1;
        smokeClock -= 65536;
    }
    for (i = 0; i < playerCount; i++)
        if (remotes[i].shield > 0 && remotes[i].known) {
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

void sendLaserFire(int *shot)
{
    int packet[11];

    packet[0] = 2;
    packet[1] = shot[5];
    packet[2] = shot[6];
    packet[3] = shot[7];
    packet[4] = shot[8];
    packet[5] = shot[9];
    packet[6] = shot[10];
    packet[7] = shot[4];
    packet[8] = shot[0];
    packet[9] = shot[2];
    packet[10] = playerNumber;
    sendToAll(packet);
}

void explodeAt(VEC *at)
{
    BODY body;

    body.at.x = at->x;
    body.at.y = at->y;
    body.at.z = at->z;
    newExplosion(&body, 60000, 1, 1);
}

/* This player hits another one */
void hitPlayer(int n, int b)
{
    struct { int kind, hit, from; } packet;
    BODY body;
    VEC at;

    packet.hit = b;
    packet.from = playerNumber;
    packet.kind = 6;
    sendPacket(&packet, packetLength(&packet), n);
    at.x = remotes[n].at[0];
    at.y = remotes[n].at[1];
    at.z = remotes[n].at[2];
    body.at.x = at.x;
    body.at.y = at.y;
    body.at.z = at.z;
    newExplosion(&body, 60000, 1, 1);
    hitPauses[n] = 65536;
}

/* Does this player's shot hit another one? */
int checkPlayerHit(VEC *at, int b, int from)
{
    int i, size;

    if (from == playerNumber)
        for (i = 0; i < playerCount; i++)
            if (i != playerNumber && !remotes[i].shieldTime && !hitPauses[i] && remotes[i].shield > 0) {
                size = remotes[i].box.size;
                if (DISTANCE(remotes[i].at[0], at->x) < size && DISTANCE(remotes[i].at[1], at->y) < size
                    && DISTANCE(remotes[i].at[2], at->z) < size) {
                    hitPlayer(i, b);
                    return 1;
                }
            }
    return 0;
}

void sendPowerUpTaken(int n)
{
    int packet[5];

    packet[0] = 7;
    packet[1] = n;
    packet[2] = powerUps[n].at.x;
    packet[3] = powerUps[n].at.y;
    packet[4] = powerUps[n].at.z;
    sendToAll(packet);
}

void placeNetPlayer(void)
{
    ship.x = goals[playerNumber].at.x;
    ship.z = goals[playerNumber].at.z;
    shipPitch = goals[playerNumber].pitch;
    shipBank = goals[playerNumber].bank;
    shipHeading = goals[playerNumber].heading;
    ship.y = groundHeight(ship.z, ship.x) + 0x100000;
}

void sendExplosion(void)
{
    int packet[2];

    packet[0] = 8;
    packet[1] = playerNumber;
    sendToAll(packet);
}

void sendEnemyHealth(int number, int health, int power)
{
    int packet[4];

    packet[0] = 10;
    packet[1] = number;
    packet[3] = power;
    packet[2] = health;
    sendToAll(packet);
}

void measureFrameTime(void)
{
    int now = getTime();

    frameTime = (now - frameClock) / 18;
    if (frameTime > 16384 || frameTime < 0)
        frameTime = 16384;
    frameClock = now;
}

void drawTextInMiddle(char *s, int y)
{
    int x = (screenWidth - textWidth(s)) / 2;

    drawText(s, x, y);
}

/* Waits until all the players are there: false after Escape */
int waitForPlayers(void)
{
    char s[80], t[8];
    void *picture;
    int ready, i, x, y, bad, kind, j;

    shield = 65536;
    if (!chooseShip())
        return 0;
    stopMusic();
    picture = loadMenuPicture();
    do {
        processPacket();
        measureFrameTime();
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        ready = 0;
        sprintf(t, "%d", frameTime);
        t[3] = 0;
        sprintf(s, "Talking to other players...%s", t + 1);
        x = (screenWidth - textWidth(s)) / 2;
        y = 32;
        drawText(s, x, y);
        y = 48;
        drawBrightText("Player", 48, y);
        drawBrightText("Name", 104, y);
        drawBrightText("Call Sign", 192, y);
        y = 56;
        for (i = 0; i < playerCount; i++) {
            if (players[i].number != -1) {
                sprintf(s, "%d", i + 1);
                drawText(s, 64, y);
                drawText(players[i].pilot, 104, y);
                drawText(players[i].name, 192, y);
                ready++;
            }
            y += 8;
        }
        if (ready == playerCount) {
            kind = netGameKind;
            sprintf(s, "Game is %s.", netGameNames[kind]);
            x = (screenWidth - textWidth(s)) / 2;
            drawText(s, x, 120);
            sprintf(s, "Press SPACE to start", netGameNames[kind]);
            x = (screenWidth - textWidth(s)) / 2;
            drawText(s, x, 128);
            if (keys[57]) {
                keys[57] = 0;
                break;
            }
        }
        flipFrame();
    } while (!keys[1]);
    if (picture)
        free(picture);
    if (keys[1])
        return 0;
    bad = -1;
    for (j = 1; j < playerCount; j++)
        if (players[j].version != players[0].version)
            bad = j;
    if (bad != -1) {
        sprintf(s, "Player %d has wrong game version.", bad + 1);
        error(s);
    }
    if (keys[1])
        return 0;
    return 1;
}

/* Plays the level again and again, until this player leaves; then the scores */
void playNetGame(void)
{
    struct { int kind; char text[44]; } message;
    int i;

    for (i = 0; i < 8; i++) {
        remotes[i].known = 0;
        remotes[i].shield = 0;
    }
    loadLevel(players[0].level);
    strcpy(netLevelPlaying, players[0].level);
    gameRunning = 0;
    resumeFlag = 0;
    for (;;) {
        shieldTime = 65536;
        shield = 65536;
        if (gameRunning)
            resumeFlag = 1;
        resetWeapons(1);
        playLevel(players[0].level);
        if (keys[1]) {
            message.kind = 3;
            sprintf(message.text, "%s leaves the game", callSign);
            sendToAll(&message);
            shield = 0;
            positionClock += 65536;
            sendPosition();
            if (!playerNumber) {
                netLevelNumber = 99;
                infoClock += 16 << 16;
                sendPlayerInfo();
                forgetPlayers();
                ownKills = 0;
                ownSuicides = 0;
            }
            break;
        }
        gameRunning = 1;
        resumeFlag = 1;
    }
    showPicture("vel2.raw");
    matchPalette(frameBuffer);
    showRankings();
    flipFrame();
    waitNoKey();
    do {
        do
            waitIdle();
        while (!keyPressed());
    } while ((getKey() & 255) != 27);
}

/* The first player picks the level: -1 after Escape */
int selectPlanet(void)
{
    char s[80], *title = "Select planet";
    int count;
    void *picture;
    int i, x, y, key, chosen = 0;
    FILE *f;

    picture = loadMenuPicture();
    f = fopen("multi.ini", "rt");
    if (!f) {
        count = 6;
        sprintf(planetNames[0], "Pentamonium");
        sprintf(planetNames[1], "Battledrome");
        sprintf(planetNames[2], "King of the Mountain");
        sprintf(planetNames[3], "Devil's Forge");
        sprintf(planetNames[4], "Power Pill");
        sprintf(planetNames[5], "Towers of Babel");
    } else {
        fscanf(f, "%d\n", &count);
        if (count > 6)
            count = 6;
        for (i = 0; i < count; i++)
            fgets(planetNames[i], 79, f);
        fclose(f);
    }
    waitNoKey();
    for (;;) {
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        x = (screenWidth - textWidth(title)) / 2;
        drawText(title, x, 40);
        y = 56;
        for (i = 0; i < count; i++) {
            sprintf(s, "%s", planetNames[i]);
            x = (screenWidth - textWidth(s)) / 2;
            if (i == chosen)
                drawBrightText(s, x, y);
            else
                drawText(s, x, y);
            y += 8;
        }
        sprintf(s, "Use Up/Down/Enter to select");
        x = (screenWidth - textWidth(s)) / 2;
        y += 8;
        drawText(s, x, y);
        flipFrame();
        key = toupper(getKey() & 255);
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
        drawText("Please select different ships.", 0, 8);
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
    char s[80];
    int at[4], now;

    setWindowSize(80, 22, 239, 99);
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
    if (chosenShip < 2)
        sprintf(s, "Arctic Team");
    else
        sprintf(s, "Canyon Team");
    drawClearText(s, (screenWidth - textWidth(s)) / 2, 23);
    setWindowSize(0, 0, screenWidth, screenHeight);
}

/* The player picks a ship and types a name: false after Escape */
int chooseShip(void)
{
    SAVE save;
    int music = musicFlag, key;

    musicFlag = 0;
    chosenShip = 0;
    waitNoKey();
    showPicture("brief.raw");
    flipFrame();
    drawBrightText("Choose a ship, press ENTER", 62, 148);
    drawBrightText("Use Arrow Keys to change", 62, 156);
    for (;;) {
        drawChosenShip();
        flipFrame();
        if (keys[72] || keys[75]) {
            keys[72] = 0;
            keys[75] = 0;
            chosenShip++;
            if (chosenShip >= 4)
                chosenShip = 0;
        }
        if (keys[80] || keys[77]) {
            keys[80] = 0;
            keys[77] = 0;
            chosenShip--;
            if (chosenShip < 0)
                chosenShip = 3;
        }
        if (keyPressed())
            key = (unsigned char)getKey();
        if (key == 13)
            break;
        if (key == 27)
            return 0;
    }
    showPicture("brief.raw");
    flipFrame();
    drawBrightText("Enter your name, pilot", 62, 148);
    if (!editLineAnimated(save.pilot, 9, 62, 156, ": ", drawChosenShip))
        return 0;
    if (strlen(save.pilot) == 0)
        sprintf(save.pilot, "John Doe %d", playerNumber + 1);
    drawBrightText("Enter your call sign", 62, 164);
    if (!editLineAnimated(save.callSign, 9, 62, 172, ": ", drawChosenShip))
        return 0;
    if (strlen(save.callSign) == 0)
        sprintf(save.callSign, "Ice Man %d", playerNumber + 1);
    strcpy(pilotName, save.pilot);
    strcpy(callSign, save.callSign);
    musicFlag = music;
    return 1;
}

/* The others on the radar */
void drawPlayerBlips(int sinH, int cosH)
{
    int i;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            if (netGame != 1) {
                if (players[i].team == 0)
                    penColor = 31;
                else
                    penColor = 80;
            } else
                penColor = playerColors[i];
            if (remotes[i].shield > 0)
                drawMapDot(remotes[i].at[0], remotes[i].at[1], remotes[i].at[2], sinH, cosH);
        }
}

void countSuicide(void)
{
    ownSuicides++;
}
