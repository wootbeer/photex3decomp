#include "game.h"

/* declared by address */
extern int D_1070f4, D_113a18, D_114380, D_114388, D_114390, D_114394, D_114398, D_11439c, D_1143a0, D_1143a8,
    D_64ce8, D_64e0c, D_64e2c, D_68a24, D_68a48, D_68a7c, D_68a80, D_68a84, D_68a88, D_68a8c, D_68a90, D_68a98,
    D_7cb10, D_7cb14, D_7cb18, D_7ced4, D_7cf4c, D_7cf64, D_7cf78, D_7cf7c, D_7cf80, D_7cf8c, D_7cf90, D_7cf94,
    D_7cfb8, D_7cfd0;
void addObject();
void drawText();
int playSoundAt();
void sub_131d0();
int sub_1371a();
void sub_14d40();
int sub_19070();
int sub_19860();
void sub_1c5a0();
void sub_1cb00();
int sub_29290();
void sub_2a090();
void sub_2cbe0();
void sub_2f920();
int sub_3c940();
void sub_40550();
void sub_4b880();
void sub_4d280();
void sub_4d790();
int sub_4ef20();
void sub_4f240();
int sub_4f430();
int sub_4fd70();
int sub_4fe20();
int sub_4fed0();
int textWidth();
void waitKey();
void sub_4d780();
void sub_4e720();
void sub_4e780();
void sub_4e8f0();

typedef struct { VEC at; int unknown[13]; } PLACE;
typedef struct { int kind, number, kills, suicides; char pilot[20], name[20]; int version, team, ship, game; char level[52]; } PLAYER;
extern PLAYER D_1139d4[];
extern struct { VEC at; int flags, unknown[2]; } D_106604[];
extern struct { VEC at; int unknown[21], pitch, bank, heading, unknown2[14]; } D_105124[];
typedef struct { int unknown[9], size, unknown2[3]; } BOX;
typedef struct { int at[6], speed[6], here; BOX box; int shield, weapon; } REMOTE;
extern REMOTE D_113ffc[];

extern struct { VEC at; int unknown[4], health, unknown2[37]; } *D_68158;
extern VEC D_113a30[2];

extern int D_68a28[], D_113dfc[], *D_113ddc[], D_113a48[2];
extern char D_113e1c[80];

typedef struct { float a[10]; } TEN;
extern TEN D_81d1c;
TEN sub_115e0(int, int, int);
extern struct { int distance, isNear; } D_113994[8];
BOX readModelVertices(int *);
char *sub_4c880(int);
extern char D_113e6c[10][40], D_dc3bc[], D_dc394[], D_1138f4[], D_7ce44[128], D_7ce60, *D_68a4c[8];

extern char D_113944[], D_113db4[], D_113a1c[];
extern int *D_1143ac;

extern VEC D_113a30[2];
extern int *D_113ddc[8];

extern int D_1065f4, D_1065f8, D_114384, D_11438c, D_11437c, D_64cd0, D_64e10, D_64e14, D_68a9c, D_7cee8, D_7cf18, D_7cf1c,
    D_7cf20;
extern char *D_68a6c[4], D_113714[6][80];
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
void *sub_2db10(void);
int gameKeys();
void loadLevel();
void popMatrix();
void showTitle();
int sub_137d2();
void sub_14910();
void sub_14c90();
int sub_157c0();
void sub_17270();
void sub_18420();
void sub_1cd00();
void sub_1d220();
void sub_22790();
void sub_401a0();
int sub_4b4a0();
void sub_4f800();

/* What the player has set a key to say */
char *sub_4c880(int n)
{
    char s[20], *p, *q;
    int c;
    FILE *f;

    sprintf(s, "CommbatMacro#%d", n);
    f = fopen("setup.cfg", "rt");
    if (!f)
        fatalError("Cannot open setup.cfg");
    while ((c = getc(f)) != EOF) {
        ungetc(c, f);
        fgets(D_113e1c, 79, f);
        D_113e1c[strlen(s)] = 0;
        if (!strcmp(D_113e1c, s)) {
            p = strchr(D_113e1c + 16, '"');
            if (!p)
                return 0;
            p++;
            q = strchr(p, '"');
            if (!q)
                return 0;
            *q = 0;
            return p;
        }
    }
    fclose(f);
    return 0;
}

void sub_4c9b0(void)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        D_1139d4[i].number = -1;
}

/* Starts a game over the network, if COMMIT started this program */
void sub_4c9e0(void)
{
    char s[80], *p;
    int i;

    D_64e0c = sub_4fd70();
    printf("Net play flag is : %d\n", D_64e0c);
    if (D_64e0c) {
        D_68a7c = D_114398;
        D_68a80 = D_11439c;
        printf("I am player #%d\n", D_68a7c);
        printf("There are %d players total.\n", D_68a80);
        if (D_68a80 > 8) {
            sprintf(s, "Too many players (%d max)", 8);
            fatalError(s);
        }
        for (i = 0; i < 8; i++) {
            D_113ddc[i] = loadModel(D_68a4c[i]);
            D_113ffc[i].box = readModelVertices(D_113ddc[i]);
        }
        sprintf(D_dc3bc, "PN:%d", D_68a7c);
        sprintf(D_dc394, "CS:%d", D_68a7c);
        D_7ce60 = 1;
        sub_4d280();
        for (i = 0; i < 10; i++) {
            p = sub_4c880(i);
            if (p) {
                strcpy(D_113e6c[i], p);
                printf("Macro %d: %s\n", i, p);
            }
        }
        for (i = 0; i < D_68a80; i++)
            D_1139d4[i].number = -1;
    }
}

void sub_4cba0(void)
{
    int i;

    if (D_64e0c)
        for (i = 0; i < 8; i++)
            sub_40550(D_113ddc[i]);
}

/* The size of a packet */
int sub_4cc00(int *packet)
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
    fatalError("Bad packet size!");
    return 4;
}

/* Sends it to all the others */
void sub_4cc70(int *packet)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        if (i != D_68a7c)
            sub_4fed0(packet, sub_4cc00(packet), i);
}

/* Where another player is */
void sub_4cd10(int *packet)
{
    D_113ffc[D_1143a0].at[0] = packet[1];
    D_113ffc[D_1143a0].at[1] = packet[2];
    D_113ffc[D_1143a0].at[2] = packet[3];
    D_113ffc[D_1143a0].at[3] = packet[4];
    D_113ffc[D_1143a0].at[4] = packet[5];
    D_113ffc[D_1143a0].at[5] = packet[6];
    D_113ffc[D_1143a0].speed[0] = packet[7];
    D_113ffc[D_1143a0].speed[1] = packet[8];
    D_113ffc[D_1143a0].speed[2] = packet[9];
    D_113ffc[D_1143a0].speed[3] = packet[10];
    D_113ffc[D_1143a0].speed[4] = packet[11];
    D_113ffc[D_1143a0].speed[5] = packet[12];
    D_113ffc[D_1143a0].shield = packet[13];
    D_113ffc[D_1143a0].weapon = packet[14];
    D_113ffc[D_1143a0].here = 1;
}

/* Tells the others where this player is, eight times a second */
void sub_4cdc0(void)
{
    int packet[16];

    if (D_7ced4) {
        D_68a84 += frameTime;
        if (D_68a84 >= 0x2000) {
            D_68a84 -= 0x2000;
            packet[0] = 1;
            packet[1] = D_7cb04.x;
            packet[2] = D_7cb04.y;
            packet[3] = D_7cb04.z;
            packet[4] = D_7cb10;
            packet[5] = D_7cb14;
            packet[6] = D_7cb18;
            packet[7] = D_7cf8c;
            packet[8] = D_7cf90;
            packet[9] = D_7cf94;
            packet[10] = D_7cf78;
            packet[11] = D_7cf7c;
            packet[12] = D_7cf80;
            packet[13] = D_7cf64;
            packet[14] = D_7cf4c;
            sub_4cc70(packet);
        }
    }
}

/* Where another player is, and how the ship is turned */
void sub_4cea0(int *packet)
{
    int cosB, cosC, cosA, sinC, sinA, sinB;
    struct { VEC at; int turn[3], unknown18, m[9]; } p;

    p.at.x = packet[1];
    p.at.y = packet[2];
    p.at.z = packet[3];
    p.turn[0] = packet[4];
    p.turn[1] = packet[5];
    p.turn[2] = packet[6];
    sinA = fixSin(packet[4]);
    cosA = fixCos(packet[4]);
    sinB = fixSin(packet[5]);
    cosB = fixCos(packet[5]);
    sinC = fixSin(packet[6]);
    cosC = fixCos(packet[6]);
    p.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    p.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    p.m[2] = fixMul(sinC, cosA);
    p.m[3] = fixMul(sinB, cosA);
    p.m[4] = fixMul(cosB, cosA);
    p.m[5] = -sinA;
    p.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    p.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    p.m[8] = fixMul(cosC, cosA);
    sub_19070(&p, packet[8], packet[9], packet[10], packet[7]);
}

void sub_4d050(void)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        if (i != D_68a7c) {
            D_113ffc[i].at[0] += fixMul(D_113ffc[i].speed[0], frameTime);
            D_113ffc[i].at[1] += fixMul(D_113ffc[i].speed[1], frameTime);
            D_113ffc[i].at[2] += fixMul(D_113ffc[i].speed[2], frameTime);
            D_113ffc[i].at[3] += fixMul(D_113ffc[i].speed[3], frameTime);
            D_113ffc[i].at[4] += fixMul(D_113ffc[i].speed[4], frameTime);
            D_113ffc[i].at[5] += fixMul(D_113ffc[i].speed[5], frameTime);
        }
}

void sub_4d140(int player)
{
    int packet[3];
    char s[80];

    packet[0] = 9;
    packet[1] = player;
    packet[2] = D_68a7c;
    sub_4fed0(packet, sub_4cc00(packet), player);
    sprintf(s, "Killed by %s", D_1139d4[player].name);
    sub_2cbe0(s, 131072);
}

void sub_4d1c0(int *packet)
{
    int before = D_7cf64;

    sub_131d0(packet[1]);
    if (before > 0 && D_7cf64 <= 0)
        sub_4d140(packet[2]);
}

void sub_4d200(int *packet)
{
    int i, found = -1;

    for (i = 0; i < D_1070f4; i++)
        if (D_106604[i].at.x == packet[2] && D_106604[i].at.y == packet[3] && D_106604[i].at.z == packet[4]) {
            found = i;
            break;
        }
    if (found != -1) {
        D_106604[found].flags |= 0x80000000;
        D_106604[found].unknown[1] = 0;
    }
}

/* The way to the player, or in a team game the base, that this player follows; the T key and the button pick the next */
void sub_4d280(void)
{
    int dx;
    char s[50];
    int dz;
    float a;
    int angle;
    float b;
    int x;
    int z;

    if (!D_1139d4[D_68a7c].team) {
        D_114384 = 0;
        D_11438c = 1;
    } else {
        D_114384 = 1;
        D_11438c = 0;
    }
    if (D_7ce60 && !D_68a24) {
        D_68a88++;
        if (D_68a88 >= D_68a80)
            D_68a88 = -2;
        if (D_68a88 == D_68a7c) {
            D_68a88++;
            if (D_68a88 >= D_68a80)
                D_68a88 = -2;
        }
        if (D_68a88 < 0 && D_7ced4 != 3)
            D_68a88 = 0;
        if (D_68a88 == D_68a7c) {
            D_68a88++;
            if (D_68a88 >= D_68a80)
                D_68a88 = -2;
        }
        if (D_68a88 < 0 && D_7ced4 == 1)
            D_68a88 = 0;
    }
    if ((D_7ce60 || D_7ce44[14]) && !D_68a24) {
        D_7ce60 = 0;
        D_7ce44[14] = 0;
        switch (D_68a88) {
        case -2:
            sprintf(s, "Tracking your base");
            break;
        case -1:
            sprintf(s, "Tracking enemy base");
            break;
        default:
            if (D_7ced4 == 1)
                sprintf(s, "Tracking %s", D_1139d4[D_68a88].name);
            else if (D_1139d4[D_68a7c].team == D_1139d4[D_68a88].team)
                sprintf(s, "%s (Friend)", D_1139d4[D_68a88].name);
            else
                sprintf(s, "%s (Foe)", D_1139d4[D_68a88].name);
        }
        sub_2cbe0(s, 131072);
    }
    D_1065f8 = 0;
    D_105124[0].unknown[0] = 0;
    switch (D_68a88) {
    case -2:
        x = D_68158[D_114384].at.x;
        z = D_68158[D_114384].at.z;
        break;
    case -1:
        x = D_68158[D_11438c].at.x;
        z = D_68158[D_11438c].at.z;
        break;
    default:
        x = D_113ffc[D_68a88].at[0];
        z = D_113ffc[D_68a88].at[2];
    }
    dx = DELTA(D_7cb04.x, x);
    dz = DELTA(D_7cb04.z, z);
    angle = atan2(dx, dz) * 32768.0 / PI;
    D_1065f4 = sqrt((double)dx * dx + (double)dz * dz) / 65536.0;
    D_7cee8 = angle - D_7cb18 & 65535;
}

void sub_4d570(int *packet)
{
    PLACE p;
    int i = packet[1];

    p.at.x = D_113ffc[i].at[0];
    p.at.y = D_113ffc[i].at[1];
    p.at.z = D_113ffc[i].at[2];
    sub_1cb00(&p, D_113ffc[i].box.size);
}

void sub_4d5c0(int *packet)
{
    char s[80];

    if (D_7ced4 != 1 && D_1139d4[packet[2]].team == D_1139d4[D_68a7c].team) {
        D_114388++;
        sprintf(s, "Killed %s (friend)", D_1139d4[packet[2]].name);
    } else {
        D_114390++;
        sprintf(s, "Killed %s", D_1139d4[packet[2]].name);
    }
    sub_2cbe0(s, 131072);
}

void sub_4d680(int *packet)
{
    int y;
    VEC at;
    int z, x;

    if (D_68158[packet[1]].health > packet[2])
        D_68158[packet[1]].health = packet[2];
    x = D_68158[packet[1]].at.x;
    at.x = x;
    y = D_68158[packet[1]].at.y;
    at.y = y;
    z = D_68158[packet[1]].at.z;
    at.z = z;
    sub_29290(&at, packet[3]);
}

void sub_4d740(void)
{
    int packet[2];

    packet[1] = D_68a7c;
    packet[0] = 12;
    sub_4fed0(packet, sub_4cc00(packet), 0);
    sub_4d780();
}

void sub_4d780(void)
{
}

/* Every five seconds the others hear who this is */
void sub_4d790(void)
{
    PLAYER p;

    D_68a8c += frameTime;
    if (D_68a8c > 5 << 16) {
        D_68a8c -= 5 << 16;
        p = D_1139d4[D_68a7c];
        p.kind = 13;
        p.number = D_68a7c;
        p.kills = D_114390;
        p.suicides = D_114388;
        strcpy(p.pilot, D_dc3bc);
        strcpy(p.name, D_dc394);
        p.version = 1;
        p.ship = D_68a48;
        p.team = D_68a48 >= 2;
        if (D_68a7c == 0) {
            p.game = D_7ced4;
            sprintf(p.level, "multi%d.lvl", D_114394 + 1);
        } else {
            p.game = -1;
            sprintf(p.level, "bogus");
        }
        sub_4cc70(&p);
        D_1139d4[D_68a7c] = p;
    }
}

void sub_4d8f0(PLAYER *p)
{
    if (!D_68a7c && !p->number)
        fatalError("Cannot send to self!");
    D_1139d4[p->number] = *p;
}

/* Player 1 puts a team's base somewhere */
void sub_4d930(int team)
{
    int x, z;

    if (team != 0 && team != 1)
        fatalError("Bad base set");
    if (D_68a7c)
        fatalError("Non player 1 set position");
    x = rand() * 56 / 32767u + 4;
    z = rand() * 24 / 32767u + 4;
    z += team * 32;
    x <<= 20;
    z <<= 20;
    D_113a30[team].x = x;
    D_113a30[team].z = z;
    D_113a30[team].y = sub_3c940(z, x);
}

/* Puts the flags back */
void sub_4d9f0(void)
{
    int i;

    if (D_7ced4 != 3)
        return;
    if (!D_68a7c) {
        if (D_68158[0].unknown2[17] == 100 || D_68158[0].health <= 0) {
            sub_4d930(0);
            D_113a48[1]++;
        }
        if (D_68158[1].unknown2[17] == 100 || D_68158[1].health <= 0) {
            sub_4d930(1);
            D_113a48[0]++;
        }
    }
    for (i = 0; i < 2; i++) {
        if (D_113a30[i].x != D_68158[i].at.x || D_113a30[i].z != D_68158[i].at.z) {
            D_68158[i].unknown2[17] = 0;
            D_68158[i].health = D_68158[i].unknown2[1];
        }
        D_68158[i].at.x = D_113a30[i].x;
        D_68158[i].at.z = D_113a30[i].z;
        D_68158[i].at.y = sub_3c940(D_68158[i].at.z, D_68158[i].at.x);
    }
}

void sub_4daf0(int *packet)
{
    char s[40];
    VEC at;

    sprintf(s, "tri%d.wav", packet[1]);
    at.x = D_7cb04.x;
    at.y = D_7cb04.y;
    at.z = D_7cb04.z;
    playSoundAt(s, 2, &at);
    playSoundAt(s, 3, &at);
    sprintf(s, "Remote Ridicule from %s", packet + 2);
    sub_2cbe0(s, 0x50000);
}

/* A function key: laughs at another player, or with Shift sends what the key says */
void sub_4db80(int n)
{
    struct { int kind, n; char name[20]; } ridicule;
    VEC at;
    struct { int kind; char text[44]; } message;
    char s[80], *p;

    if (!D_7ce44[42] && !D_7ce44[54]) {
        ridicule.n = n;
        ridicule.kind = 14;
        strcpy(ridicule.name, D_dc394);
        sub_4cc70(&ridicule);
        sprintf(s, "Sent Remote Ridicule #%d", n, D_1139d4[D_68a88].name);
        sub_2cbe0(s, 65536);
        sprintf(s, "tri%d.wav", ridicule.n);
        at.x = D_7cb04.x;
        at.y = D_7cb04.y;
        at.z = D_7cb04.z;
        playSoundAt(s, 2, &at);
        playSoundAt(s, 3, &at);
        return;
    }
    p = D_113e6c[n - 1];
    if (strlen(p)) {
        message.kind = 3;
        sprintf(message.text, "%s: \"%s\"", D_dc394, p);
        sub_4cc70(&message);
        sprintf(s, "Sent msg : %s", p);
        sub_2cbe0(s, 65536);
        waitKey();
    }
}

/* The line where a message is typed */
void sub_4dd40(void)
{
    struct { int kind; char text[44]; } message;
    char s[80];
    int n, c, width;

    sub_2f920(2, D_64da4 - 10, D_64da0 - 2, D_64da4 - 2, 0);
    sprintf(s, "Enter Msg: %s_", D_1138f4);
    drawText(s, 2, D_64da4 - 10);
    width = textWidth(s) + 2;
    if (sub_137c1()) {
        c = (unsigned char)sub_137ab();
        n = strlen(D_1138f4);
        if (c == 8 && n > 0)
            D_1138f4[n - 1] = 0;
        if (c == 13 && n > 0) {
            message.kind = 3;
            sprintf(message.text, "%s: \"%s\"", D_dc394, D_1138f4);
            sub_4cc70(&message);
            D_68a24 = 0;
            sprintf(s, "Sent msg : %s", D_1138f4);
            sub_2cbe0(s, 65536);
            waitKey();
        }
        if (c == 13 && n == 0)
            D_68a24 = 0;
        if (c > 31 && c < 128 && n < 30 && width < D_64da0 - 16) {
            D_1138f4[n] = c;
            D_1138f4[n + 1] = 0;
        }
        if (c == 27)
            D_68a24 = 0;
    }
}

/* Another player flies past */
void sub_4deb0(int n)
{
    int which = rand() / 8192;
    VEC at;

    at.x = D_113ffc[n].at[0];
    at.y = D_113ffc[n].at[1];
    at.z = D_113ffc[n].at[2];
    switch (which) {
    case 0:
        playSoundAt("flyby56.wav", 3, &at);
        break;
    case 1:
        playSoundAt("flyby60.wav", 3, &at);
        break;
    case 2:
        playSoundAt("flyby80.wav", 3, &at);
        break;
    default:
        playSoundAt("flyby81.wav", 3, &at);
    }
}

/* Do the others come near, and from the front? Then they are heard */
void sub_4df50(void)
{
    int i;
    float front;
    TEN turn;

    for (i = 0; i < D_68a80; i++)
        if (i != D_68a7c) {
            D_113994[i].distance = distance(D_7cb04.x, D_7cb04.y, D_7cb04.z, D_113ffc[i].at[0], D_113ffc[i].at[1],
                D_113ffc[i].at[2]) / 65536;
            if (D_113994[i].distance < 40) {
                if (!D_113994[i].isNear) {
                    turn = sub_115e0(D_113ffc[i].at[3], D_113ffc[i].at[4], D_113ffc[i].at[5]);
                    front = turn.a[3] * D_81d1c.a[3] + turn.a[6] * D_81d1c.a[6] + turn.a[9] * D_81d1c.a[9];
                    if (front < 0) {
                        sub_4deb0(i);
                        D_113994[i].isNear = 1;
                    }
                }
            } else
                D_113994[i].isNear = 0;
        }
}

/* What the game does for the network in every picture */
void sub_4e0c0(void)
{
    struct { int kind, number; } answer;
    int i, n, *packet;

    if (D_7ce44[38] && !D_68a24) {
        sub_2cbe0(D_113944, 10 << 16);
        D_7ce44[38] = 0;
    }
    if (strcmp(D_113db4, D_113a1c) && D_64e2c && D_68a7c) {
        D_7ce44[1] = 1;
        D_7cf64 = 0;
        for (i = 0; i < D_68a80; i++)
            D_1139d4[i].number = -1;
        D_114390 = 0;
        D_114388 = 0;
    }
    for (i = 0; i < D_68a80; i++) {
        D_113dfc[i] -= frameTime;
        if (D_113dfc[i] < 0)
            D_113dfc[i] = 0;
    }
    sub_4df50();
    if (D_68a24)
        sub_4dd40();
    else {
        if (D_7ce44[20]) {
            D_7ce44[20] = 0;
            D_68a24 = 1;
            waitKey();
        }
        sub_13792();
        D_1138f4[0] = 0;
    }
    sub_4d280();
    for (i = 59, n = 1; i <= 68; i++, n++)
        if (D_7ce44[i]) {
            D_7ce44[i] = 0;
            sub_4db80(n);
        }
    if (D_7ce44[31] && !D_68a24) {
        D_7ce44[31] = 0;
        D_68a90 = 1 - D_68a90;
        if (!D_68a90)
            clearFrame();
    }
    if (D_68a90) {
        sub_4b880(D_7cfd0);
        switch ((unsigned)D_7ced4) {
        case 1:
            sub_4e720();
            break;
        case 2:
            sub_4e720();
            sub_4e780();
            break;
        case 3:
            sub_4e720();
            sub_4e8f0();
            break;
        }
    }
    D_64ce8 = 0;
    sub_4d790();
    sub_4d9f0();
    if (D_64e0c) {
        sub_4cdc0();
        sub_4d050();
        for (;;) {
            if (sub_4fe20() && !D_1143a8)
                packet = D_1143ac;
            else
                packet = 0;
            if (!packet)
                break;
            switch (*packet) {
            case 1:
                sub_4cd10(packet);
                break;
            case 2:
                sub_4cea0(packet);
                break;
            case 3:
                sub_2cbe0(packet + 1, 5 << 16);
                strcpy(D_113944, (char *)(packet + 1));
                break;
            case 4:
            case 5:
                break;
            case 6:
                n = D_7cf64;
                sub_131d0(packet[1]);
                if (n > 0 && D_7cf64 <= 0)
                    sub_4d140(packet[2]);
                break;
            case 7:
                sub_4d200(packet);
                break;
            case 8:
                sub_4d570(packet);
                break;
            case 9:
                sub_4d5c0(packet);
                break;
            case 10:
                sub_4d680(packet);
                break;
            case 11:
                answer.kind = 12;
                answer.number = D_68a7c;
                sub_4fed0(&answer, sub_4cc00(&answer), 0);
                break;
            case 12:
                break;
            case 13:
                sub_4d8f0(packet);
                break;
            case 14:
                sub_4daf0(packet);
                break;
            default:
                fatalError("Unknown packet!");
                break;
            }
        }
    }
}

void sub_4e420(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        D_113ffc[i].here = 0;
        D_113ffc[i].shield = 0;
    }
}

void sub_4e440(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

/* The players, the best first */
void sub_4e720(void)
{
    char s[40];
    int order[8], score[8];
    int i, j, y, n;

    for (i = 0; i < D_68a80; i++) {
        order[i] = i;
        score[i] = D_1139d4[i].kills - D_1139d4[i].suicides;
    }
    for (i = 0; i < D_68a80 - 1; i++)
        for (j = i + 1; j < D_68a80; j++)
            if (score[i] < score[j]) {
                sub_4e440(&score[i], &score[j]);
                sub_4e440(&order[i], &order[j]);
            }
    sprintf(s, "Player Rankings");
    y = 64;
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, 48);
    if (D_7ced4 == 1)
        sub_14d40("Rank    Name", 3, y);
    else
        sub_14d40("Rank    Team", 3, y);
    sub_14d40("Call Sign", 120, y);
    sub_14d40("Kill", 232, y);
    sub_14d40("Sui", 256, y);
    sub_14d40("Score", 280, y);
    y += 16;
    for (i = 0; i < D_68a80; i++) {
        n = order[i];
        sprintf(s, "%d", i + 1);
        sub_14d40(s, 8, y);
        if (D_7ced4 == 1)
            sub_14d40(D_1139d4[n].pilot, 24, y);
        else if (D_1139d4[n].team == 0)
            sub_14d40("Arctic", 24, y);
        else
            sub_14d40("Canyon", 24, y);
        if (D_113ffc[n].shield == 0 && n != D_68a7c)
            sprintf(s, "%s (out)", D_1139d4[n].name);
        else
            sprintf(s, "%s", D_1139d4[n].name);
        sub_14d40(s, 120, y);
        sprintf(s, "%d", D_1139d4[n].kills);
        sub_14d40(s, 240, y);
        sprintf(s, "%d", D_1139d4[n].suicides);
        sub_14d40(s, 264, y);
        sprintf(s, "%d", score[i]);
        sub_14d40(s, 288, y);
        y += 8;
    }
}

void sub_4e780(void)
{
    char s[80];
    int i, kills, suicides, y;

    y = D_64da4;
    sprintf(s, "Team Dogfight Ranking");
    y -= 56;
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
    y += 16;
    kills = 0;
    suicides = 0;
    for (i = 0; i < D_68a80; i++)
        if (D_1139d4[i].team == 0) {
            suicides += D_1139d4[i].suicides;
            kills += D_1139d4[i].kills;
        }
    sprintf(s, "Arctic Team : Kills %d, Suicides %d, Score : %d", kills, suicides, kills - suicides);
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
    y += 16;
    kills = 0;
    suicides = 0;
    for (i = 0; i < D_68a80; i++)
        if (D_1139d4[i].team == 1) {
            suicides += D_1139d4[i].suicides;
            kills += D_1139d4[i].kills;
        }
    sprintf(s, "Canyon Team : Kills %d, Suicides %d, Score : %d", kills, suicides, kills - suicides);
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
}

void sub_4e8f0(void)
{
    char s[80];
    int y = D_64da4;

    sprintf(s, "Base Defender Team Ranking");
    y -= 56;
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
    sprintf(s, "Arctic Team : Bases Destroyed : %d", D_113a48[0]);
    y += 16;
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
    sprintf(s, "Canyon Team : Bases Destroyed : %d", D_113a48[1]);
    y += 16;
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, y);
}

void sub_4e700(void)
{
    switch ((unsigned)D_7ced4) {
    case 1:
        sub_4e720();
        break;
    case 2:
        sub_4e720();
        sub_4e780();
        break;
    case 3:
        sub_4e720();
        sub_4e8f0();
        break;
    }
}

/* Draws the others; those badly hit smoke every second */
void sub_4e9e0(void)
{
    int i, smoke = 0;
    PLACE o;

    D_68a98 += frameTime;
    if (D_68a98 > 65536) {
        smoke = 1;
        D_68a98 -= 65536;
    }
    for (i = 0; i < D_68a80; i++)
        if (D_113ffc[i].shield > 0 && D_113ffc[i].here) {
            o.at.x = D_113ffc[i].at[0];
            o.at.y = D_113ffc[i].at[1];
            o.at.z = D_113ffc[i].at[2];
            o.unknown[0] = D_113ffc[i].at[3];
            o.unknown[1] = D_113ffc[i].at[4];
            o.unknown[2] = D_113ffc[i].at[5];
            addObject(&o, D_113ddc[D_1139d4[i].ship], 65536);
            if (D_113ffc[i].shield < 16384 && smoke)
                sub_1c5a0(&o, D_113ffc[i].box.size);
        }
}

void sub_4eae0(int *p)
{
    int packet[11];

    packet[0] = 2;
    packet[1] = p[5];
    packet[2] = p[6];
    packet[3] = p[7];
    packet[4] = p[8];
    packet[5] = p[9];
    packet[6] = p[10];
    packet[7] = p[4];
    packet[8] = p[0];
    packet[9] = p[2];
    packet[10] = D_68a7c;
    sub_4cc70(packet);
}

void sub_4eb50(VEC *at)
{
    PLACE p;

    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p, 60000, 1, 1);
}

/* This player hits another one */
void sub_4eb90(int n, int b)
{
    struct { int kind, hit, from; } packet;
    PLACE o;
    VEC at;

    packet.hit = b;
    packet.from = D_68a7c;
    packet.kind = 6;
    sub_4fed0(&packet, sub_4cc00(&packet), n);
    at.x = D_113ffc[n].at[0];
    at.y = D_113ffc[n].at[1];
    at.z = D_113ffc[n].at[2];
    o.at.x = at.x;
    o.at.y = at.y;
    o.at.z = at.z;
    sub_19860(&o, 60000, 1, 1);
    D_113dfc[n] = 65536;
}

/* Does this player's shot hit another one? */
int sub_4ec40(VEC *at, int b, int from)
{
    int i, size;

    if (from == D_68a7c)
        for (i = 0; i < D_68a80; i++)
            if (i != D_68a7c && !D_113ffc[i].weapon && !D_113dfc[i] && D_113ffc[i].shield > 0) {
                size = D_113ffc[i].box.size;
                if (DISTANCE(D_113ffc[i].at[0], at->x) < size && DISTANCE(D_113ffc[i].at[1], at->y) < size
                    && DISTANCE(D_113ffc[i].at[2], at->z) < size) {
                    sub_4eb90(i, b);
                    return 1;
                }
            }
    return 0;
}

void sub_4ed50(int n)
{
    int packet[5];

    packet[0] = 7;
    packet[1] = n;
    packet[2] = D_106604[n].at.x;
    packet[3] = D_106604[n].at.y;
    packet[4] = D_106604[n].at.z;
    sub_4cc70(packet);
}

void sub_4edb0(void)
{
    D_7cb04.x = D_105124[D_68a7c].at.x;
    D_7cb04.z = D_105124[D_68a7c].at.z;
    D_7cb10 = D_105124[D_68a7c].pitch;
    D_7cb14 = D_105124[D_68a7c].bank;
    D_7cb18 = D_105124[D_68a7c].heading;
    D_7cb04.y = sub_3c940(D_7cb04.z, D_7cb04.x) + 0x100000;
}

void sub_4ee30(void)
{
    int packet[2];

    packet[0] = 8;
    packet[1] = D_68a7c;
    sub_4cc70(packet);
}

void sub_4ee60(int a, int b, int c)
{
    int packet[4];

    packet[0] = 10;
    packet[1] = a;
    packet[3] = c;
    packet[2] = b;
    sub_4cc70(packet);
}

void sub_4eea0(void)
{
    int now = sub_1371a();

    frameTime = (now - D_114380) / 18;
    if (frameTime > 16384 || frameTime < 0)
        frameTime = 16384;
    D_114380 = now;
}

void sub_4eee0(char *s, int y)
{
    int x = (D_64da0 - textWidth(s)) / 2;

    drawText(s, x, y);
}

/* Waits until all the players are there: false after Escape */
int sub_4ef20(void)
{
    char s[80], t[8];
    void *picture;
    int ready, i, x, y, bad;

    D_7cf64 = 65536;
    if (!sub_4f9e0())
        return 0;
    sub_22790();
    picture = sub_2db10();
    do {
        sub_4e0c0();
        sub_4eea0();
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        ready = 0;
        sprintf(t, "%d", frameTime);
        t[3] = 0;
        sprintf(s, "Talking to other players...%s", t + 1);
        x = (D_64da0 - textWidth(s)) / 2;
        drawText(s, x, 32);
        sub_14c90("Player", 48, 48);
        sub_14c90("Name", 104, 48);
        sub_14c90("Call Sign", 192, 48);
        y = 56;
        for (i = 0; i < D_68a80; i++) {
            if (D_1139d4[i].number != -1) {
                sprintf(s, "%d", i + 1);
                drawText(s, 64, y);
                drawText(D_1139d4[i].pilot, 104, y);
                drawText(D_1139d4[i].name, 192, y);
                ready++;
            }
            y += 8;
        }
        if (ready == D_68a80) {
            sprintf(s, "Game is %s.", D_68a6c[D_113a18]);
            x = (D_64da0 - textWidth(s)) / 2;
            drawText(s, x, 120);
            sprintf(s, "Press SPACE to start", D_68a6c[D_113a18]);
            x = (D_64da0 - textWidth(s)) / 2;
            drawText(s, x, 128);
            if (D_7ce44[57]) {
                D_7ce44[57] = 0;
                break;
            }
        }
        flipFrame();
    } while (!D_7ce44[1]);
    if (picture)
        free(picture);
    if (D_7ce44[1])
        return 0;
    bad = -1;
    for (i = 1; i < D_68a80; i++)
        if (D_1139d4[0].version != D_1139d4[i].version)
            bad = i;
    if (bad != -1) {
        sprintf(s, "Player %d has wrong game version.", bad + 1);
        fatalError(s);
    }
    if (D_7ce44[1])
        return 0;
    return 1;
}

/* Plays the level again and again, until this player leaves; then the scores */
void sub_4f240(void)
{
    struct { int kind; char text[44]; } message;
    int i;

    for (i = 0; i < 8; i++) {
        D_113ffc[i].here = 0;
        D_113ffc[i].shield = 0;
    }
    loadLevel(D_113a1c);
    strcpy(D_113db4, D_113a1c);
    D_64e14 = 0;
    D_64e10 = 0;
    for (;;) {
        D_7cf4c = 65536;
        D_7cf64 = 65536;
        if (D_64e14)
            D_64e10 = 1;
        sub_401a0(1);
        gameKeys(D_113a1c);
        if (D_7ce44[1]) {
            message.kind = 3;
            sprintf(message.text, "%s leaves the game", D_dc394);
            sub_4cc70(&message);
            D_7cf64 = 0;
            D_68a84 += 65536;
            sub_4cdc0();
            if (!D_68a7c) {
                D_114394 = 99;
                D_68a8c += 16 << 16;
                sub_4d790();
                sub_4c9b0();
                D_114390 = 0;
                D_114388 = 0;
            }
            showTitle("vel2.raw");
            sub_4b880(D_7cfd0);
            switch ((unsigned)D_7ced4) {
            case 1:
                sub_4e720();
                break;
            case 2:
                sub_4e720();
                sub_4e780();
                break;
            case 3:
                sub_4e720();
                sub_4e8f0();
                break;
            }
            flipFrame();
            waitKey();
            do {
                do
                    sub_137d2();
                while (!sub_137c1());
            } while ((sub_137ab() & 255) != 27);
            return;
        }
        D_64e14 = 1;
        D_64e10 = 1;
    }
}

/* The first player picks the level: -1 after Escape */
int sub_4f430(void)
{
    char s[80], *title = "Select planet";
    int count;
    void *picture;
    int i, x, y, key, chosen = 0;
    FILE *f;

    picture = sub_2db10();
    f = fopen("multi.ini", "rt");
    if (!f) {
        count = 6;
        sprintf(D_113714[0], "Pentamonium");
        sprintf(D_113714[1], "Battledrome");
        sprintf(D_113714[2], "King of the Mountain");
        sprintf(D_113714[3], "Devil's Forge");
        sprintf(D_113714[4], "Power Pill");
        sprintf(D_113714[5], "Towers of Babel");
    } else {
        fscanf(f, "%d\n", &count);
        if (count > 6)
            count = 6;
        for (i = 0; i < count; i++)
            fgets(D_113714[i], 79, f);
        fclose(f);
    }
    waitKey();
    for (;;) {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        x = (D_64da0 - textWidth(title)) / 2;
        drawText(title, x, 40);
        y = 56;
        for (i = 0; i < count; i++) {
            sprintf(s, "%s", D_113714[i]);
            x = (D_64da0 - textWidth(s)) / 2;
            if (i == chosen)
                sub_14c90(s, x, y);
            else
                drawText(s, x, y);
            y += 8;
        }
        sprintf(s, "Use Up/Down/Enter to select");
        x = (D_64da0 - textWidth(s)) / 2;
        y += 8;
        drawText(s, x, y);
        flipFrame();
        key = toupper(sub_137ab() & 255);
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= count)
                chosen = 0;
        }
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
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
    waitKey();
    if (picture)
        free(picture);
    return chosen;
}

void sub_4f6c0(void)
{
    if (!D_68a7c) {
        D_114394 = sub_4f430();
        if (D_114394 == -1)
            return;
    }
    D_7ced4 = 1;
    if (!sub_4ef20())
        return;
    sub_4f240();
}

/* There have to be two teams for a team game */
int sub_4f6f0(void)
{
    int i, teams = 0;

    if (D_7ced4 == 1)
        return 1;
    for (i = 0; i < D_68a80; i++) {
        if (!D_1139d4[i].team)
            teams |= 1;
        else
            teams |= 2;
    }
    if (teams != 3) {
        clearFrame();
        drawText("There need to be different teams.", 0, 0);
        drawText("Please select different ships.", 0, 8);
        flipFrame();
        waitKey();
        sub_137ab();
        return 0;
    }
    return 1;
}

void sub_4f780(void)
{
    if (!D_68a7c) {
        D_114394 = sub_4f430();
        if (D_114394 == -1)
            return;
    }
    D_7ced4 = 2;
    if (sub_4ef20() && sub_4f6f0())
        sub_4f240();
}

void sub_4f7d0(void)
{
    if (!sub_4ef20())
        return;
    D_7ced4 = D_113a18;
    if (!sub_4f6f0())
        return;
    sub_4f240();
}

/* The chosen ship turns */
void sub_4f800(void)
{
    BOX b;
    char s[80];
    int at[4], now;

    sub_14910(80, 22, 239, 99);
    sub_42fe5(0);
    viewA = D_7cf20;
    viewB = D_7cf1c;
    viewC = D_7cf18;
    D_64cd0 = 32768;
    sub_1cd00(0, 0, 0);
    b = readModelVertices(D_113ddc[D_68a48]);
    D_7cfe4 = 0;
    D_7cfe8 = 0;
    D_7cfec = fixMul(-b.size, 0x18000);
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    sub_157c0(at);
    sub_1d220(4096, 0, D_68a9c, 0, 0, 0);
    sub_18420();
    sub_17270(D_113ddc[D_68a48]);
    popMatrix();
    now = sub_1371a();
    frameTime = (now - D_11437c) / 18;
    if (frameTime > 0x4000)
        frameTime = 0x4000;
    D_11437c = now;
    D_68a9c += frameTime / 8;
    if (D_68a48 < 2)
        sprintf(s, "Arctic Team");
    else
        sprintf(s, "Canyon Team");
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, 23);
    sub_14910(0, 0, D_64da0, D_64da4);
}

/* The player picks a ship and types a name: false after Escape */
int sub_4f9e0(void)
{
    SAVE s;
    int music = musicFlag, key;

    musicFlag = 0;
    D_68a48 = 0;
    waitKey();
    showTitle("brief.raw");
    flipFrame();
    sub_14c90("Choose a ship, press ENTER", 62, 148);
    sub_14c90("Use Arrow Keys to change", 62, 156);
    for (;;) {
        sub_4f800();
        flipFrame();
        if (D_7ce44[72] || D_7ce44[75]) {
            D_7ce44[72] = 0;
            D_7ce44[75] = 0;
            D_68a48++;
            if (D_68a48 >= 4)
                D_68a48 = 0;
        }
        if (D_7ce44[80] || D_7ce44[77]) {
            D_7ce44[80] = 0;
            D_7ce44[77] = 0;
            D_68a48--;
            if (D_68a48 < 0)
                D_68a48 = 3;
        }
        if (sub_137c1())
            key = (unsigned char)sub_137ab();
        if (key == 13)
            break;
        if (key == 27)
            return 0;
    }
    showTitle("brief.raw");
    flipFrame();
    sub_14c90("Enter your name, pilot", 62, 148);
    if (!sub_4b4a0(s.pilot, 9, 62, 156, ": ", sub_4f800))
        return 0;
    if (strlen(s.pilot) == 0)
        sprintf(s.pilot, "John Doe %d", D_68a7c + 1);
    sub_14c90("Enter your call sign", 62, 164);
    if (!sub_4b4a0(s.name, 9, 62, 172, ": ", sub_4f800))
        return 0;
    if (strlen(s.name) == 0)
        sprintf(s.name, "Ice Man %d", D_68a7c + 1);
    strcpy(D_dc3bc, s.pilot);
    strcpy(D_dc394, s.name);
    musicFlag = music;
    return 1;
}

/* The others on the radar */
void sub_4fc30(int a, int b)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        if (i != D_68a7c) {
            if (D_7ced4 != 1) {
                if (D_1139d4[i].team == 0)
                    D_7cfb8 = 31;
                else
                    D_7cfb8 = 80;
            } else
                D_7cfb8 = D_68a28[i];
            if (D_113ffc[i].shield > 0)
                sub_2a090(D_113ffc[i].at[0], D_113ffc[i].at[1], D_113ffc[i].at[2], a, b);
        }
}

void sub_4fce0(void)
{
    D_114388++;
}
