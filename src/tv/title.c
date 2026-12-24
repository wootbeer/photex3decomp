#include "game.h"

/* declared by address */
extern int D_682bc;
int drawText();
int flipFrame();
int loadPalette();
int setPalette();
int showTitle();
int sub_1371a();
int sub_137d2();
int sub_15220();
int sub_1fbf0();
int sub_22790();
int sub_2c480();
int sub_2c560();
int waitKey();
int writePcx();

void sub_2b040(char *name, int time)
{
    int end;

    sub_22790();
    loadPalette("vga.act");
    sub_15220("vga.lte");
    setPalette();
    showTitle(name);
    flipFrame();
    end = time + sub_1371a();
    sub_13792();
    while (sub_1371a() < end) {
        flipFrame();
        if (sub_137c1())
            break;
        sub_137d2();
    }
    sub_13792();
    waitKey();
}

void sub_2b8b0(int seconds)
{
    int now, end = sub_1371a() / 18 + seconds;

    do {
        flipFrame();
        now = sub_1371a() / 18;
        sub_137d2();
        if (sub_137c1())
            break;
    } while (now < end);
}

void sub_2b9c0(int seconds)
{
    int now, end = sub_1371a() / 18 + seconds;

    do {
        flipFrame();
        sub_137d2();
        now = sub_1371a() / 18;
        if (sub_137c1())
            break;
    } while (now < end);
}

void screenShot(void)
{
    char name[80], number[80];

    D_682bc++;
    sprintf(number, "0000%d", D_682bc);
    sprintf(name, "vel%s.pcx", number + strlen(number) - 4);
    writePcx(name);
}

void showOrderInfo(void)
{
    sub_2c480("order", 7, 1);
}

void showInstructions(void)
{
    sub_2c480("help", 7, 1);
}

void showPublisher(void)
{
    sub_2c560("publish.raw", "publish.act", 131072);
}

void showModifiedWarning(void)
{
    printf("==============================================================================\n");
    printf("ATTENTION: This version of TV has been modified.  If you would like to get\n");
    printf("a copy of the original game, call 1-800-APOGEE1 or run TVHELP.EXE.\n");
    printf("      You will not receive technical support for this modified version.\n");
    printf("                        Press any key to continue\n");
    printf("==============================================================================\n");
    waitKey();
    sub_137ab();
}

void lowMemoryNoMusic(void)
{
    sub_1fbf0();
    if (musicFlag) {
        musicFlag = 0;
        clearFrame();
        drawText("Low on memory.  Turning off music.", 0, 0);
        drawText("Press any key to continue...", 0, 8);
        flipFrame();
        sub_137ab();
    }
}
