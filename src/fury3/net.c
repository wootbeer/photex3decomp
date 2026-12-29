#include "game.h"

int typingMessage = 0;
int playerColors[8] = { 223, 48, 80, 31, 127, 140, 175, 156 };
int chosenShip = 0;
char *playerModelNames[8] = {
    "snowftr.bin", "icebrd.bin", "hawk.bin", "gull1.bin", "snowftr.bin", "icebrd.bin", "hawk.bin", "gull1.bin"
};
char *netGameNames[4] = { "Normal", "Dogfight", "Team Dogfight", "Base Defender" };
int playerNumber = 0, playerCount = 1;

/* What Terminal Velocity does here over a network. This version is for one player */
void initNetGame(void)
{
}

void killNetGame(void)
{
}

void processPacket(void)
{
}

void endOfProcessNet(void)
{
}

void addPlayers(void)
{
}

void sendLaserFire(int *shot)
{
}

void endOfSendShot(void)
{
}

void sendPowerUpTaken(int n)
{
}

void endOfSendPowerUpTaken(void)
{
}

void placeNetPlayer(void)
{
}

void sendExplosion(void)
{
}

void sendEnemyHealth(int number, int health, int power)
{
}

void endOfSendEnemyHealth(void)
{
}

void emptyNet(void)
{
}

int checkPlayerHit(void)
{
    return 0;
}

void drawPlayerBlips(int sinH, int cosH)
{
}

void countSuicide(void)
{
}
