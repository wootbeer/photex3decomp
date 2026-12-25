/* wcc386 /4s /oe=20 /onatx /fpi87 /fp3 */
#include "game.h"

/* declared by address */
extern int D_64cd8, D_64cdc, D_64ce4, D_64ce8, D_64d48, D_64d54, D_64d58, D_64d5c, D_7cb10, D_7cb14, D_7cb18, D_7cb28,
    D_7cb30, D_7cb34, D_7cb40, D_7cf18, D_7cf1c, D_7cf20, D_7cfd8, D_7cfdc, D_7cfe0;
int sub_1cd00();
int sub_3c940();

extern struct { int unknown, id; char name[16]; } D_9e278;

VEC sub_38340(VEC *), sub_38f00(VEC *, int);

void sub_17500(void)
{
    D_7cfe4 = D_7cb04.x;
    D_7cfe8 = D_7cb04.y;
    D_7cfec = D_7cb04.z;
    D_7cfe0 = D_7cb10 + D_64d54;
    D_7cfd8 = D_7cb14 + D_64d58;
    D_7cfdc = D_7cb18 + D_64d5c;
}

/* The camera, D_64cd8 away from the player */
void sub_17560(void)
{
    int sinUp = fixSin(D_64cdc), cosUp = fixCos(D_64cdc);
    int sinTurn = fixSin(D_7cb18 + D_64ce4), cosTurn = fixCos(D_7cb18 + D_64ce4);

    D_7cfe4 = D_7cb04.x - fixMul(fixMul(sinTurn, D_64cd8), cosUp);
    D_7cfe8 = D_7cb04.y + fixMul(sinUp, D_64cd8);
    D_7cfec = D_7cb04.z - fixMul(fixMul(cosTurn, D_64cd8), cosUp);
    D_7cfe0 = D_64cdc;
    D_7cfd8 = 0;
    D_7cfdc = D_7cb18 + D_64ce4;
}

/* The camera behind the player, turned as the ship is; in a tunnel it is kept inside the walls */
void sub_17650(void)
{
    VEC d, p;

    D_7cfe4 = D_7cb04.x - fixMul(D_7cb28, D_64cd8 / 2);
    D_7cfe8 = D_7cb04.y - fixMul(D_7cb34, D_64cd8 / 2) + fixMul(D_7cb30, D_64cd8 / 2);
    D_7cfec = D_7cb04.z - fixMul(D_7cb40, D_64cd8 / 2);
    D_7cfe4 = D_7cb04.x - fixMul(D_7cb28, D_64cd8);
    D_7cfe8 = D_7cb04.y - fixMul(D_7cb34, D_64cd8) + fixMul(D_7cb30, D_64cd8 / 2);
    D_7cfec = D_7cb04.z - fixMul(D_7cb40, D_64cd8);
    D_7cfe0 = D_7cb10;
    D_7cfd8 = D_7cb14;
    D_7cfdc = D_7cb18;
    if (D_64d48 == 1) {
        p.x = D_7cfe4 - 47000;
        p.y = D_7cfe8 - 47000;
        p.z = D_7cfec;
        d = sub_38340(&p);
        D_7cfe4 += d.x;
        D_7cfe8 += d.y;
        D_7cfec += d.z;
        p.x = D_7cfe4 + 47000;
        p.y = D_7cfe8 - 47000;
        p.z = D_7cfec;
        d = sub_38340(&p);
        D_7cfe4 += d.x;
        D_7cfe8 += d.y;
        D_7cfec += d.z;
        p.x = D_7cfe4 + 47000;
        p.y = D_7cfe8 + 47000;
        p.z = D_7cfec;
        d = sub_38340(&p);
        D_7cfe4 += d.x;
        D_7cfe8 += d.y;
        D_7cfec += d.z;
        p.x = D_7cfe4 - 47000;
        p.y = D_7cfe8 + 47000;
        p.z = D_7cfec;
        d = sub_38340(&p);
        D_7cfe4 += d.x;
        D_7cfe8 += d.y;
        D_7cfec += d.z;
    }
}

/* Puts the camera where the chosen view has it */
void drawTargetView(void)
{
    VEC p;

    viewA = D_7cf20;
    viewB = D_7cf1c;
    viewC = D_7cf18;
    switch (D_64ce8) {
    case 0:
        sub_17500();
        break;
    case 2:
        sub_17560();
        break;
    case 1:
        sub_17650();
        break;
    case 3:
        fatalError("No target view");
        break;
    case 4:
        fatalError("No missile view");
        break;
    }
    if (D_64d48 != 1 && sub_3c940(D_7cfec, D_7cfe4) + 4096 > D_7cfe8)
        D_7cfe8 = sub_3c940(D_7cfec, D_7cfe4) + 4096;
    if (D_64d48 == 1) {
        p.x = D_7cfe4;
        p.y = D_7cfe8;
        p.z = D_7cfec;
        p = sub_38f00(&p, 0);
        D_7cfe4 += p.x;
        D_7cfe8 += p.y;
        D_7cfec += p.z;
    }
    D_7cfe4 = D_7cfe4 << 4 >> 4;
    D_7cfec = D_7cfec << 4 >> 4;
    sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
}
