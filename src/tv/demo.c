#include "game.h"
struct { int kind, time; VEC at; int turn[4]; } demoRecords[1024];
/* declared by address */
extern int shipPitch, shipBank, shipHeading, currentWeapon;
void getString();
void setShipMatrix();
int getKeyScan();
void displayMessage();
void waitNoKey();

extern char keys[128];
/* What the player did: where the ship was, or a key */

typedef struct { VEC at; int turn[4]; } BODY;

int demoRecording = 0, demoPlaying = 0, demoTime = 0, demoLength = 0, demoKeysFrom = 0, demoKeysTo = 0, unusedDemo = 0;

void loadDemo(), saveDemo(), startDemo(), finishDemo(), recordDemo(), recordDemoKey(), playDemoKeys(), playDemo(), processDemo();
char demoLevel[40];
int unusedDemo2[9];

/* Without a name, asks for one */
void loadDemo(char *name)
{
    char s[80];
    int i;
    FILE *f;

    if (!name) {
        clearFrame();
        waitNoKey();
        getString(s, 20, 0, 0, "Load which demo : ");
    } else
        strcpy(s, name);
    f = openFile("demo", s, "rt");
    if (!f)
        error("Unable to load demo");
    fscanf(f, "%d\n", &demoLength);
    fscanf(f, "%s\n", demoLevel);
    if (demoLength > 1024)
        demoLength = 1024;
    for (i = 0; i < demoLength; i++) {
        fscanf(f, "%d,%d\n", &demoRecords[i].kind, &demoRecords[i].time);
        switch (demoRecords[i].kind) {
        case 0:
            fscanf(f, "%d,%d,%d\n", &demoRecords[i].at.x, &demoRecords[i].at.y, &demoRecords[i].at.z);
            fscanf(f, "%d,%d,%d,%d\n", &demoRecords[i].turn[0], &demoRecords[i].turn[1], &demoRecords[i].turn[2],
                &demoRecords[i].turn[3]);
            break;
        case 1:
            fscanf(f, "%d\n", &demoRecords[i].at.x);
            break;
        default:
            error("Unknown demo record");
        }
    }
    fclose(f);
}

void saveDemo(char *name)
{
    char s[80];
    int i;
    FILE *f;

    if (!name) {
        clearFrame();
        waitNoKey();
        getString(s, 20, 0, 0, "Save demo (CR to abort) : ");
    } else
        strcpy(s, name);
    f = openFile("demo", s, "wt");
    if (f) {
        fprintf(f, "%d\n", demoLength);
        fprintf(f, "%s\n", demoLevel);
        for (i = 0; i < demoLength; i++) {
            fprintf(f, "%d,%d\n", demoRecords[i].kind, demoRecords[i].time);
            switch (demoRecords[i].kind) {
            case 0:
                fprintf(f, "%d,%d,%d\n", demoRecords[i].at.x, demoRecords[i].at.y, demoRecords[i].at.z);
                fprintf(f, "%d,%d,%d,%d\n", demoRecords[i].turn[0], demoRecords[i].turn[1], demoRecords[i].turn[2],
                    demoRecords[i].turn[3]);
                break;
            case 1:
                fprintf(f, "%d\n", demoRecords[i].at.x);
                break;
            default:
                error("Unknown demo record");
            }
        }
        fclose(f);
    }
}

void startDemo(void)
{
    demoTime = 0;
    if (demoPlaying) {
        demoKeysFrom = 0;
        demoKeysTo = 0;
    }
    if (demoRecording)
        demoLength = 0;
}

void finishDemo(void)
{
    if (demoRecording) {
        demoRecording = 0;
        saveDemo(0);
        return;
    }
    if (demoPlaying)
        demoPlaying = 0;
}

/* Keeps where the ship is, and the keys pressed */
void recordDemo(void)
{
    BODY *place;

    demoRecords[demoLength].time = demoTime;
    demoRecords[demoLength].kind = 0;
    place = (BODY *)&demoRecords[demoLength].at;
    place->at.x = ship.x;
    place->at.y = ship.y;
    place->at.z = ship.z;
    place->turn[0] = shipPitch;
    place->turn[1] = shipBank;
    place->turn[2] = shipHeading;
    if (currentWeapon == 22)
        place->turn[3] = 1;
    else
        place->turn[3] = 0;
    demoLength++;
    if (demoLength > 1024) {
        displayMessage("Demo Record Done", 65536);
        if (demoRecording) {
            demoRecording = 0;
            saveDemo(0);
        } else if (demoPlaying)
            demoPlaying = 0;
    } else
        while (keyPressed()) {
            demoRecords[demoLength].time = demoTime;
            demoRecords[demoLength].kind = 1;
            demoRecords[demoLength].at.x = (unsigned char)getKeyScan();
            demoLength++;
            if (demoLength > 1024) {
                displayMessage("Demo Record Done", 65536);
                if (demoRecording) {
                    demoRecording = 0;
                    saveDemo(0);
                } else if (demoPlaying)
                    demoPlaying = 0;
                break;
            }
        }
}

void recordDemoKey(int key)
{
    demoRecords[demoLength].time = demoTime;
    demoRecords[demoLength].kind = 1;
    demoRecords[demoLength].at.x = key;
    demoLength++;
    if (demoLength > 1024) {
        displayMessage("Demo Record Done", 65536);
        if (demoRecording) {
            demoRecording = 0;
            saveDemo(0);
            return;
        }
        if (demoPlaying)
            demoPlaying = 0;
    }
}

void playDemoKeys(int from, int to)
{
    int i;

    for (i = from; i < to; i++)
        if (demoRecords[i].kind == 1)
            keys[demoRecords[i].at.x] = 1;
}

/* One moment of a demo: the ship between the place before and the one after it */
void playDemo(void)
{
    int start;
    BODY *to;
    int last, k;
    BODY *from;
    int i, end, turn, next, x;

    next = -1;
    for (k = 0; k < demoLength; k++)
        if (demoRecords[k].time > demoTime && demoRecords[k].kind == 0) {
            next = k;
            break;
        }
    if (next == -1) {
        finishDemo();
        displayMessage("Demo Play Done", 0x10000);
        return;
    }
    to = (BODY *)&demoRecords[next].at;
    end = demoRecords[next].time;
    last = -1;
    for (i = next - 1; i >= 0; i--)
        if (demoRecords[i].kind == 0) {
            last = i;
            break;
        }
    if (last == -1) {
        from = (BODY *)&demoRecords[0].at;
        start = 0;
    } else {
        from = (BODY *)&demoRecords[last].at;
        start = demoRecords[last].time;
    }
    x = from->at.x + mulDiv(to->at.x - from->at.x, demoTime - start, end - start);
    ship.x = x;
    ship.y = from->at.y + mulDiv(to->at.y - from->at.y, demoTime - start, end - start);
    ship.z = from->at.z + mulDiv(to->at.z - from->at.z, demoTime - start, end - start);
    turn = ((to->turn[0] << 16) - (from->turn[0] << 16)) >> 16;
    shipPitch = from->turn[0] + mulDiv(turn, demoTime - start, end - start);
    shipPitch &= 65535;
    turn = ((to->turn[1] << 16) - (from->turn[1] << 16)) >> 16;
    shipBank = from->turn[1] + mulDiv(turn, demoTime - start, end - start);
    shipBank &= 65535;
    turn = ((to->turn[2] << 16) - (from->turn[2] << 16)) >> 16;
    shipHeading = from->turn[2] + mulDiv(turn, demoTime - start, end - start);
    shipHeading &= 65535;
    setShipMatrix();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
    if (to->turn[3])
        keys[weaponKey] = 1;
    else
        keys[weaponKey] = 0;
    if (demoKeysTo != next) {
        playDemoKeys(demoKeysFrom, demoKeysTo);
        demoKeysFrom = demoKeysTo;
        demoKeysTo = next;
    }
}

void processDemo(void)
{
    if (demoRecording)
        recordDemo();
    if (demoPlaying)
        playDemo();
    demoTime += frameTime;
}
