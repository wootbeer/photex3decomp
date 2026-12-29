/* As in Fury3, but the editor can look at the ship from aside */
#include "game.h"

extern int lookBank;
extern struct { int kind, id; char name[16]; } skyTexture;

void setCockpitView(void)
{
    cameraPitch = ship.pitch;
    cameraBank = ship.bank;
    cameraHeading = ship.heading;
    eyeX = ship.at.x - editX;
    eyeY = ship.at.y - editY;
    eyeZ = ship.at.z - editZ;
}

/* The camera, viewDistance away from the player */
void setOutsideView(void)
{
    int sinUp = sine(viewPitch), cosUp = cosine(viewPitch);
    int sinTurn = sine(ship.heading + viewHeading), cosTurn = cosine(ship.heading + viewHeading);

    eyeX = ship.at.x - fixMul(fixMul(sinTurn, viewDistance), cosUp);
    eyeY = ship.at.y + fixMul(sinUp, viewDistance);
    eyeZ = ship.at.z - fixMul(fixMul(cosTurn, viewDistance), cosUp);
    cameraPitch = viewPitch;
    cameraBank = 0;
    cameraHeading = ship.heading + viewHeading;
}

/* The camera behind the player, turned as the ship is; in a tunnel it is kept inside the walls */
void setChaseView(void)
{
    VEC push, eye;

    eyeX = ship.at.x - fixMul(ship.m[2], viewDistance / 2);
    eyeY = ship.at.y - fixMul(ship.m[5], viewDistance / 2) + fixMul(ship.m[4], viewDistance / 2);
    eyeZ = ship.at.z - fixMul(ship.m[8], viewDistance / 2);
    eyeX = ship.at.x - fixMul(ship.m[2], viewDistance);
    eyeY = ship.at.y - fixMul(ship.m[5], viewDistance) + fixMul(ship.m[4], viewDistance / 2);
    eyeZ = ship.at.z - fixMul(ship.m[8], viewDistance);
    cameraPitch = ship.pitch;
    cameraBank = ship.bank;
    cameraHeading = ship.heading;
    if (levelKind == 1) {
        eye.x = eyeX - 47000;
        eye.y = eyeY - 47000;
        eye.z = eyeZ;
        push = outsideWalls(&eye);
        eyeX += push.x;
        eyeY += push.y;
        eyeZ += push.z;
        eye.x = eyeX + 47000;
        eye.y = eyeY - 47000;
        eye.z = eyeZ;
        push = outsideWalls(&eye);
        eyeX += push.x;
        eyeY += push.y;
        eyeZ += push.z;
        eye.x = eyeX + 47000;
        eye.y = eyeY + 47000;
        eye.z = eyeZ;
        push = outsideWalls(&eye);
        eyeX += push.x;
        eyeY += push.y;
        eyeZ += push.z;
        eye.x = eyeX - 47000;
        eye.y = eyeY + 47000;
        eye.z = eyeZ;
        push = outsideWalls(&eye);
        eyeX += push.x;
        eyeY += push.y;
        eyeZ += push.z;
    }
}

/* Puts the camera where the chosen view has it */
void setCamera(void)
{
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    switch (chaseView) {
    case 0:
        setCockpitView();
        break;
    case 2:
        setOutsideView();
        break;
    case 1:
        setChaseView();
        break;
    case 3:
        error("No target view");
        break;
    case 4:
        error("No missile view");
        break;
    }
    if (levelKind != 1 && groundHeight(eyeZ, eyeX) + 4096 > eyeY)
        eyeY = groundHeight(eyeZ, eyeX) + 4096;
    if (levelKind == 1) {
        VEC eye;

        eye.x = eyeX;
        eye.y = eyeY;
        eye.z = eyeZ;
        eye = tunnelCollision(&eye, 0);
        eyeX += eye.x;
        eyeY += eye.y;
        eyeZ += eye.z;
    }
    eyeX = eyeX << 4 >> 4;
    eyeZ = eyeZ << 4 >> 4;
    setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
    if (chaseView == 0 && (lookPitch || lookHeading)) {
        int sinP, cosP, sinB, cosB, sinH, cosH, r00, r01, r02, r10, r11, r12, r20, r21, r22, a00, a01, a10, a11, a20, a21;

        sinP = sine(lookPitch);
        cosP = cosine(lookPitch);
        sinB = sine(0);
        cosB = cosine(0);
        sinH = sine(-lookHeading);
        cosH = cosine(-lookHeading);
        r00 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
        r01 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
        r02 = fixMul(sinH, cosP);
        r10 = fixMul(sinB, cosP);
        r11 = fixMul(cosB, cosP);
        r12 = -sinP;
        r20 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
        r21 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
        r22 = fixMul(cosH, cosP);
        a00 = m00;
        a01 = m01;
        a10 = m10;
        a11 = m11;
        a20 = m20;
        a21 = m21;
        m00 = fixMul(a00, r00) + fixMul(m01, r01) + fixMul(m02, r02);
        m01 = fixMul(a00, r10) + fixMul(m01, r11) + fixMul(m02, r12);
        m02 = fixMul(a00, r20) + fixMul(a01, r21) + fixMul(m02, r22);
        m10 = fixMul(a10, r00) + fixMul(m11, r01) + fixMul(m12, r02);
        m11 = fixMul(a10, r10) + fixMul(m11, r11) + fixMul(m12, r12);
        m12 = fixMul(a10, r20) + fixMul(a11, r21) + fixMul(m12, r22);
        m20 = fixMul(a20, r00) + fixMul(m21, r01) + fixMul(m22, r02);
        m21 = fixMul(a20, r10) + fixMul(m21, r11) + fixMul(m22, r12);
        m22 = fixMul(a20, r20) + fixMul(a21, r21) + fixMul(m22, r22);
    }
}
