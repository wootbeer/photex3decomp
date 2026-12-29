#include "game.h"

int *powerUpModels[31];

POWERUP powerUps[300];
int powerUpCount;

char *powerUpModelNames[32] = {
    "f6rfl.bin", "powerpla.bin", "f6dc.bin", "f6dom.bin", "f6vip.bin", "powersup.bin", "powershe.bin", "powervis.bin",
    "powerinv.bin", "f6gmv.bin", "powerzap.bin", "powercan.bin", "f6cru.bin", "f6cls.bin", "f6mirv.bin", "f6mine.bin",
    "f6dam1.bin", "f6dam2.bin", "f6dam3.bin", "f6eng1.bin", "f6eng2.bin", "f6eng3.bin", "powercan.bin", "f6swep.bin",
    "f6swep.bin", "f6swep.bin", "f6swep.bin", "f6swep.bin", "f6swep.bin", "f6swep.bin", "f6swep.bin"
};
char *powerUpNames[31] = {
    "Rapid-Fire Lasers", "ServoKinetic Lasers (Not used)", "Dispersion Cannon 14", "Dead-On Missiles", "Vipers",
    "Bion Fury Missiles (Not used)", "Shield Restore (not used)", "Cloak (Multi only)", "Invincibility", "Guided MIRV",
    "Turbo Thrust (Not used)", "Energy Can (Not used)", "Cruise", "Cluster", "MIRV", "MINE", "Damage 25%",
    "Damage 50%", "Damage 100%", "Energy 25%", "Energy 50%", "Energy 100%", "Message Pod", "Super Weapon Piece 1",
    "Super Weapon Piece 2", "Super Weapon Piece 3", "Super Weapon Piece 4", "Super Weapon Piece 5",
    "Super Weapon Piece 6", "Super Weapon Piece 7", "Super Weapon Piece 8"
};

void initPowerUp(void)
{
    int i;

    for (i = 0; i < 31; i++)
        powerUpModels[i] = loadModel(powerUpModelNames[i]);
    resetWeapons(1);
}

void killPowerUp(void)
{
    int i;

    for (i = 0; i < 31; i++) {
        freeModel(powerUpModels[i]);
        powerUpModels[i] = 0;
    }
}

void loadPowerUp(char *name)
{
    int i;
    BOX box;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        error("Unable to load powerUp");
    fscanf(f, "%d\n", &powerUpCount);
    for (i = 0; i < powerUpCount; i++) {
        fscanf(f, "%d,%d,%d,%d\n", &powerUps[i].at.x, &powerUps[i].at.y, &powerUps[i].at.z, &powerUps[i].kind);
        box = computeModelSize(powerUpModels[powerUps[i].kind]);
        powerUps[i].size = box.size;
        if (levelKind != 1)
            powerUps[i].at.y = powerUps[i].size * 2 + heightBelow(powerUps[i].at.z, powerUps[i].at.x, powerUps[i].at.y);
    }
    fclose(f);
}

void savePowerUp(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        error("Unable to save powerUp");
    fprintf(f, "%d\n", powerUpCount);
    for (i = 0; i < powerUpCount; i++)
        fprintf(f, "%d,%d,%d,%d\n", powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, powerUps[i].kind);
    fclose(f);
}

void drawPowerUp(int *powerUp)
{
    int at[4];

    at[1] = powerUp[0];
    at[2] = powerUp[1];
    at[3] = powerUp[2];
    setPlace(at);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    drawModel(powerUpModels[powerUp[3]]);
    popMatrix();
}

/* All eight pieces are there: the player has the super weapon */
void checkSuperWeapon(int pieces)
{
    if (pieces == 0xff) {
        weapons[30].ammo = -1;
        currentWeapon = 30;
        sayPhrase(68, 0);
    }
}

/* What the player gets. False if it is of no use now */
int takePowerUp(POWERUP *powerUp)
{
    switch (powerUp->kind) {
    case 0:
        weapons[3].ammo += 100;
        sayPhrase(16, 0);
        break;
    case 2:
        weapons[2].ammo += 100;
        sayPhrase(14, 0);
        break;
    case 3:
        if (netGame)
            weapons[18].ammo += 6;
        else
            weapons[18].ammo += 20;
        sayPhrase(17, 0);
        break;
    case 4:
    case 5:
        if (netGame)
            weapons[19].ammo += 4;
        else
            weapons[19].ammo += 20;
        sayPhrase(19, 0);
        break;
    case 17:
        if (shield > 60000) {
            sayPhrase(78, 0);
            return 0;
        }
        shield += 0x8000;
        if (shield > 65535) {
            shield = 65535;
            sayPhrase(75, 0);
        } else
            sayPhrase(74, 0);
        displayMessage("50% Damage Repair", 65536);
        playSFX("power-1.wav");
        break;
    case 7:
        displayMessage("Cloaking Device", 65536);
        break;
    case 9:
        weapons[27].ammo++;
        sayPhrase(22, 0);
        break;
    case 10:
        weapons[22].ammo = 65535;
        displayMessage("Afterburner Fuel", 65536);
        playSFX("power-1.wav");
        break;
    case 11:
        if (shield >= 65530) {
            sayPhrase(78, 0);
            return 0;
        }
        shield += 0x4000;
        if (shield > 65535) {
            shield = 65535;
            sayPhrase(66, 0);
        } else
            sayPhrase(41, 0);
        break;
    case 12:
        if (netGame)
            weapons[24].ammo += 2;
        else
            weapons[24].ammo += 5;
        sayPhrase(18, 0);
        break;
    case 13:
        if (netGame)
            weapons[25].ammo += 2;
        else
            weapons[25].ammo += 10;
        sayPhrase(20, 0);
        break;
    case 14:
        weapons[26].ammo++;
        sayPhrase(21, 0);
        break;
    case 15:
        weapons[28].ammo += 5;
        sayPhrase(23, 0);
        break;
    case 16:
        if (shield > 60000) {
            sayPhrase(78, 0);
            return 0;
        }
        shield += 0x4000;
        if (shield > 65535) {
            shield = 65535;
            sayPhrase(75, 0);
        } else
            sayPhrase(74, 0);
        break;
    case 18:
        if (shield > 60000) {
            sayPhrase(78, 0);
            return 0;
        }
        shield = 65535;
        sayPhrase(75, 0);
        break;
    case 19:
        if (shipEnergy >= 65535) {
            sayPhrase(77, 0);
            return 0;
        }
        if (shipEnergy < 65536) {
            displayMessage("25% Energy Boost", 65536);
            sayPhrase(72, 0);
        }
        addShipEnergy(0x4000);
        break;
    case 20:
        if (shipEnergy >= 65535) {
            sayPhrase(77, 0);
            return 0;
        }
        if (shipEnergy < 0x8000) {
            displayMessage("50% Energy Boost", 65536);
            sayPhrase(72, 0);
        }
        addShipEnergy(0x8000);
        break;
    case 21:
        if (shipEnergy >= 65535) {
            sayPhrase(77, 0);
            return 0;
        }
        shipEnergy = 65535;
        sayPhrase(39, 0);
        break;
    case 22:
        sayPhrase(85, 0);
        break;
    case 23:
        superWeaponPieces |= 1;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 24:
        superWeaponPieces |= 2;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 25:
        superWeaponPieces |= 4;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 26:
        superWeaponPieces |= 8;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 27:
        superWeaponPieces |= 16;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 28:
        superWeaponPieces |= 32;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 29:
        superWeaponPieces |= 64;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    case 30:
        superWeaponPieces |= 128;
        sayPhrase(67, 0);
        checkSuperWeapon(superWeaponPieces);
        break;
    }
    powerUp->time = 0;
    powerUp->kind |= 0x80000000;
    return 1;
}

/* Draws the power-ups and gives them to the player who comes near. In a network game they come back */
void processPowerUp(void)
{
    BODY place;
    VEC at;
    POWERUP *powerUp;
    int i, j, took;

    for (i = 0; i < powerUpCount; i++) {
        powerUp = &powerUps[i];
        if (powerUp->kind & 0x80000000) {
            if (!netGame)
                continue;
            powerUp->time += frameTime;
            if (powerUp->time <= 120 << 16)
                continue;
            powerUp->kind &= 0x7fffffff;
            place.at.x = powerUp->at.x;
            place.at.y = powerUp->at.y;
            place.at.z = powerUp->at.z;
            newSmoke(&place, powerUp->size);
        }
        if (!briefing && abs((powerUp->at.x << 6) - (ship.at.x << 6) >> 6) < powerUp->size
            && abs((powerUp->at.y << 6) - (ship.at.y << 6) >> 6) < powerUp->size
            && abs((powerUp->at.z << 6) - (ship.at.z << 6) >> 6) < powerUp->size) {
            took = takePowerUp(powerUp);
            if (took && (powerUp->kind & 0x7fffffff) == 22) {
                for (j = 0; j < 50; j++)
                    if (goals[j].kind == GOAL_MESSAGE_POD && goals[j].goal.count == i) {
                        goals[j].done = 1;
                        break;
                    }
                if (j == 50)
                    error("processPowerup: no nav point for message pod");
            }
            if (netGame && took)
                sendPowerUpTaken(i);
        } else {
            at.x = powerUp->at.x;
            at.y = powerUp->at.y;
            at.z = powerUp->at.z;
            addDrawing(drawPowerUp, powerUp, &at, powerUp->size);
        }
    }
}

/* What the player starts with */
void resetWeapons(int all)
{
    int i;

    invisibleTime = 0;
    invincibleTime = 0;
    if (all) {
        for (i = 0; i < 32; i++)
            weapons[i].ammo = 0;
        if (netGame) {
            currentWeapon = 23;
            weapons[23].ammo = -1;
            weapons[1].ammo = -1;
            weapons[22].ammo = 0x7fff;
            weapons[28].ammo = 10;
            weapons[19].ammo = playerCount;
            weapons[18].ammo = playerCount * 5;
            spareEnergy = 0x8000;
            shipEnergy = 0x8000;
            weaponEnergy = 0x4000;
            shieldEnergy = 0x4000;
        } else {
            currentWeapon = 23;
            weapons[23].ammo = -1;
            weapons[1].ammo = -1;
            weapons[18].ammo = 20;
            weapons[24].ammo = 2;
            weapons[19].ammo = 5;
            weapons[22].ammo = 65536;
            spareEnergy = 0x8000;
            shipEnergy = 0x8000;
            weaponEnergy = 0x8000;
            shieldEnergy = 0x8000;
        }
        if (!isNyxDuel())
            superWeaponPieces = 0;
    }
}

void createPowerUp(VEC *at, int kind)
{
    BOX box;
    int low, high;

    if (powerUpCount < 299) {
        powerUps[powerUpCount].at.x = at->x;
        powerUps[powerUpCount].at.y = at->y;
        powerUps[powerUpCount].at.z = at->z;
        powerUps[powerUpCount].kind = kind;
        if (powerUps[powerUpCount].at.y > skyHeight * 2)
            powerUps[powerUpCount].at.y = skyHeight * 2;
        box = computeModelSize(powerUpModels[kind]);
        powerUps[powerUpCount].size = box.size;
        low = box.size * 2 + heightBelow(at->z, at->x, at->y);
        if (at->y < low)
            powerUps[powerUpCount].at.y = low;
        high = ceilingHeight(at->z, at->x, at->y) - box.size * 2;
        if (at->y > high) {
            if (at->y < low)
                high = (high + low) / 2;
            powerUps[powerUpCount].at.y = high;
        }
        powerUpCount++;
    }
}

void giveWeapon(int kind)
{
    POWERUP powerUp;

    switch (kind) {
    case 1:
        powerUp.kind = 2;
        takePowerUp(&powerUp);
        break;
    case 3:
        powerUp.kind = 0;
        takePowerUp(&powerUp);
        break;
    case 4:
        powerUp.kind = 3;
        takePowerUp(&powerUp);
        break;
    case 5:
        powerUp.kind = 12;
        takePowerUp(&powerUp);
        break;
    case 6:
        powerUp.kind = 4;
        takePowerUp(&powerUp);
        break;
    case 7:
        powerUp.kind = 13;
        takePowerUp(&powerUp);
        break;
    case 8:
        powerUp.kind = 14;
        takePowerUp(&powerUp);
        break;
    case 9:
        powerUp.kind = 9;
        takePowerUp(&powerUp);
        break;
    case 10:
        powerUp.kind = 15;
        takePowerUp(&powerUp);
        break;
    case 15:
        powerUp.kind = 21;
        takePowerUp(&powerUp);
        break;
    case 99:
        superWeaponPieces = 255;
        weapons[30].ammo = -1;
        currentWeapon = 30;
        playSFX("power-1.wav");
    case 14:                /* a guess: only that something without effect stands here, not what */
        powerUp.kind = 0;
        break;
    }
}

/* Their textures into the cache */
void loadPowerUpTextures(void)
{
    int i;

    for (i = 0; i < 31; i++)
        loadModelTextures(powerUpModels[i]);
}
