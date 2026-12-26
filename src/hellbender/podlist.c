#include "game.h"
#include <direct.h>

void mountPod(char *name);

/* The .PODs that pod.ini lists, or the two of the game */
void mountPodList(void)
{
    int i, n;
    char name[80];
    FILE *f;

    f = fopen("pod.ini", "rt");
    if (!f) {
        mountPod(startupPodName);
        mountPod(gamePodName);
    } else {
        fscanf(f, "%d\n", &n);
        for (i = 0; i < n; i++) {
            fscanf(f, "%s\n", name);
            mountPod(name);
        }
        fclose(f);
    }
    mkdir("data");
}

/* Empty in the program, and nothing calls it; the name is ours */
void endOfPodList(void)
{
}
