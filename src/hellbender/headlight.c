#include "game.h"

/* The key for the light, and the energy that it takes while it is on */
void runHeadlight(void)
{
    int used;

    if (keys[keyHeadlight] && !typingMessage) {
        keys[keyHeadlight] = 0;
        lightsOn = !lightsOn;
    }
    if (lightsOn) {
        used = -fixMul(128, frameTime);
        if (-(used * 4) < shipEnergy)
            addShipEnergy(used);
        else
            lightsOn = 0;
    }
}

/* Empty in the program, and nothing calls it; the name is ours */
void endOfHeadlight(void)
{
}
