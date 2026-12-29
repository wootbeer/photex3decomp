#include "game.h"

/* declared by address */
extern int viewDistance, viewPitch, viewHeading, chaseView, levelKind, lookPitch, lookBank, lookHeading, shipPitch, shipBank, shipHeading, shipForwardX,
    shipUpY, shipForwardY, shipForwardZ, lightZ, lightY, lightX, cameraBank, cameraHeading, cameraPitch;
void setCameraMatrix();
int groundHeight();

extern struct { int kind, id; char name[16]; } skyTexture;

VEC outsideWalls(VEC *), tunnelCollision(VEC *, int);

void setCockpitView(void)
{
    eyeX = ship.x;
    eyeY = ship.y;
    eyeZ = ship.z;
    cameraPitch = shipPitch + lookPitch;
    cameraBank = shipBank + lookBank;
    cameraHeading = shipHeading + lookHeading;
}

/* The camera, viewDistance away from the player */
void setOutsideView(void)
{
    int sinUp = sine(viewPitch), cosUp = cosine(viewPitch);
    int sinTurn = sine(shipHeading + viewHeading), cosTurn = cosine(shipHeading + viewHeading);

    eyeX = ship.x - fixMul(fixMul(sinTurn, viewDistance), cosUp);
    eyeY = ship.y + fixMul(sinUp, viewDistance);
    eyeZ = ship.z - fixMul(fixMul(cosTurn, viewDistance), cosUp);
    cameraPitch = viewPitch;
    cameraBank = 0;
    cameraHeading = shipHeading + viewHeading;
}

/* The camera behind the player, turned as the ship is; in a tunnel it is kept inside the walls */
void setChaseView(void)
{
    VEC push, eye;

    eyeX = ship.x - fixMul(shipForwardX, viewDistance / 2);
    eyeY = ship.y - fixMul(shipForwardY, viewDistance / 2) + fixMul(shipUpY, viewDistance / 2);
    eyeZ = ship.z - fixMul(shipForwardZ, viewDistance / 2);
    eyeX = ship.x - fixMul(shipForwardX, viewDistance);
    eyeY = ship.y - fixMul(shipForwardY, viewDistance) + fixMul(shipUpY, viewDistance / 2);
    eyeZ = ship.z - fixMul(shipForwardZ, viewDistance);
    cameraPitch = shipPitch;
    cameraBank = shipBank;
    cameraHeading = shipHeading;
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
    VEC eye;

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
}
