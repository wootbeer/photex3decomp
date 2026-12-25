#include "game.h"

/* declared by address */
extern int musicStarted, backfillMode, soundBusy;
void stopDigpak();
void feedBackfill();
void feedPolled();

extern short *digpakSemaphore;

/* Called by the timer: goes on with the sound if the driver is free */
void soundTick(void)
{
    if (musicStarted && !*digpakSemaphore) {
        soundBusy++;
        if (soundBusy == 1) {
            if (musicFlag || soundFlag) {
                if (backfillMode)
                    feedBackfill();
                else
                    feedPolled();
            } else
                stopDigpak();
        }
        soundBusy--;
    }
}

void endOfStartMusic(void)
{
}
