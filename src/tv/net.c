#include "game.h"

/* declared by address */
extern int D_1070f4, D_113a18, D_114380, D_114388, D_114390, D_114394, D_1143a0, D_68a7c, D_68a80, D_68a84, D_7cb10,
    D_7cb14, D_7cb18, D_7ced4, D_7cf4c, D_7cf64, D_7cf78, D_7cf7c, D_7cf80, D_7cf8c, D_7cf90, D_7cf94;
int drawText();
int playSoundAt();
int sub_131d0();
int sub_1371a();
int sub_19860();
int sub_1cb00();
int sub_29290();
int sub_2cbe0();
int sub_3c940();
int sub_4cc00();
int sub_4ef20();
int sub_4f240();
int sub_4f430();
int sub_4fed0();
int textWidth();
int waitKey();

typedef struct { VEC at; int unknown[13]; } PLACE;
typedef struct { int kind, number, unknown[7]; char name[24]; int team, unknown3[15]; } PLAYER;
extern PLAYER D_1139d4[];
extern struct { VEC at; int flags, unknown[2]; } D_106604[];
extern struct { VEC at; int unknown[21], pitch, bank, heading, unknown2[14]; } D_105124[];
typedef struct { int at[6], speed[6], here, unknown[9], size, unknown2[3], shield, weapon; } REMOTE;
extern REMOTE D_113ffc[];
extern unsigned short D_68aa4[256];

extern struct { VEC at; int unknown[4], health, unknown2[37]; } *D_68158;
extern VEC D_113a30[2];

void sub_4c9b0(void)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        D_1139d4[i].number = -1;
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
    REMOTE *p = &D_113ffc[D_1143a0];

    p->at[0] = packet[1];
    p->at[1] = packet[2];
    p->at[2] = packet[3];
    p->at[3] = packet[4];
    p->at[4] = packet[5];
    p->at[5] = packet[6];
    p->speed[0] = packet[7];
    p->speed[1] = packet[8];
    p->speed[2] = packet[9];
    p->speed[3] = packet[10];
    p->speed[4] = packet[11];
    p->speed[5] = packet[12];
    p->shield = packet[13];
    p->weapon = packet[14];
    p->here = 1;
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

void sub_4d050(void)
{
    int i;

    for (i = 0; i < D_68a80; i++)
        if (i != D_68a7c) {
            D_113ffc[i].at[0] += fixMul(frameTime, D_113ffc[i].speed[0]);
            D_113ffc[i].at[1] += fixMul(frameTime, D_113ffc[i].speed[1]);
            D_113ffc[i].at[2] += fixMul(frameTime, D_113ffc[i].speed[2]);
            D_113ffc[i].at[3] += fixMul(frameTime, D_113ffc[i].speed[3]);
            D_113ffc[i].at[4] += fixMul(frameTime, D_113ffc[i].speed[4]);
            D_113ffc[i].at[5] += fixMul(frameTime, D_113ffc[i].speed[5]);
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

void sub_4d570(int *packet)
{
    PLACE p;
    int i = packet[1];

    p.at.x = D_113ffc[i].at[0];
    p.at.y = D_113ffc[i].at[1];
    p.at.z = D_113ffc[i].at[2];
    sub_1cb00(&p, D_113ffc[i].size);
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
    VEC at;

    if (packet[2] < D_68158[packet[1]].health)
        D_68158[packet[1]].health = packet[2];
    at.x = D_68158[packet[1]].at.x;
    at.y = D_68158[packet[1]].at.y;
    at.z = D_68158[packet[1]].at.z;
    sub_29290(&at, packet[3]);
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
    x = (rand() * 56 / 32767u + 4) << 20;
    z = (rand() * 24 / 32767u + 4 + team * 32) << 20;
    D_113a30[team].x = x;
    D_113a30[team].z = z;
    D_113a30[team].y = sub_3c940(z, x);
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

void sub_4f6c0(void)
{
    if (!D_68a7c) {
        D_114394 = sub_4f430();
        if (D_114394 == -1)
            return;
    }
    D_7ced4 = 1;
    if (sub_4ef20())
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
    if (sub_4ef20()) {
        D_7ced4 = D_113a18;
        if (sub_4f6f0())
            sub_4f240();
    }
}

void sub_4fce0(void)
{
    D_114388++;
}

/* A check sum of what is sent */
int sub_501f0(unsigned char *p, unsigned size)
{
    int sum = 0, n;
    unsigned i;

    for (i = 0; i < size; i++) {
        n = (*p++ ^ sum) & 255;
        sum >>= 8;
        sum ^= D_68aa4[n];
    }
    return sum;
}
