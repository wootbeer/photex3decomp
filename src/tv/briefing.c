#include "game.h"

/* declared by address */
extern int D_1134e4, D_64cd0, D_67770, D_68a14, D_7cf18, D_7cf1c, D_7cf20, D_db060, D_db064;
int drawText();
int popMatrix();
int showTitle();
int sub_1371a();
int sub_14910();
int sub_14c90();
int sub_15650();
int sub_157c0();
int sub_17270();
int sub_18420();
int sub_1cd00();
int sub_1d220();
int sub_49cb0();
int sub_4aef0();
int sub_4b930();
int sub_4c2b0();
int waitKey();

extern int briefingFlag;
extern unsigned char *D_7cfd0, D_95d24[256];
extern char D_dc394[], D_e3814[], D_e3864[], D_e388c[];

extern struct { int unknown[56], briefing, unknown2[88]; } *D_68154;
extern struct { int unknown[6], type, unknown2[38]; } *D_68158;

typedef struct { int unknown[9], size, unknown2[3]; } BOX;
BOX readModelVertices(int *);
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
extern char D_dc3bc[], D_dc394[];
extern int *D_7cf50;
void sub_4b5e0(void);

void sub_49c40(void)
{
    int v791;
    int i;
    unsigned c;

    if (!D_67770) {
        for (i = 0; i < 64000; i++) {
            c = D_7cfd0[i];
            v791 = D_95d24[c];
            c = v791;
            D_7cfd0[i] = D_93574[c];
        }
    } else {
        for (i = 0; 64000 > i; i++) {
            c = D_7cfd0[i];
            D_7cfd0[i] = D_93574[c];
        }
    }
}

void sub_4a130(void)
{
    int i, j, done, shift;

    if (briefingFlag) {
        sub_15650();
        if (sub_4aef0()) {
            shift = D_64cd0;
            sub_1371a();
            for (i = 0; i < D_db064; i++) {
                done = 0;
                if (D_68154[i].briefing)
                    for (j = 0; j < D_db060; j++)
                        if (D_68158[j].type == i) {
                            done = sub_49cb0(&D_68158[j]);
                            break;
                        }
                if (done)
                    break;
            }
            D_64cd0 = shift;
        }
    }
}

void sub_4ae60(void)
{
    int i;

    for (i = 148; i < 180; i++)
        memcpy(rows[i] + 62, rows[i + 1] + 62, 193);
}

void sub_4aeb0(char *s)
{
    s = strchr(s, '$');
    if (s)
        sprintf(s, "%s", D_dc394);
}

/* Lets the player type a line; draw is called for every picture. False after Escape */
int sub_4b4a0(char *s, int max, int x, int y, char *question, void (*draw)())
{
    char t[256];
    int n, c;

    *s = 0;
    waitKey();
    n = 0;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, x, y);
        if (draw)
            draw();
        flipFrame();
        c = sub_137c1();
        if (c)
            c = sub_137ab() & 255;
        if (c == 13)
            break;
        if (c == 27) {
            *s = 0;
            break;
        }
        if ((c == 8) & (n > 0)) {
            n--;
            s[n] = 0;
        }
        if ((c > 31) & (c < 128) & (n < max)) {
            n++;
            s[n - 1] = c;
            s[n] = 0;
        }
    }
    waitKey();
    return c != 27;
}

/* The ship turns while the player types */
void sub_4b5e0(void)
{
    BOX b;
    int at[4], now;

    sub_14910(80, 22, 239, 99);
    sub_42fe5(0);
    viewA = D_7cf20;
    viewB = D_7cf1c;
    viewC = D_7cf18;
    D_64cd0 = 32768;
    sub_1cd00(0, 0, 0);
    b = readModelVertices(D_7cf50);
    D_7cfe4 = 0;
    D_7cfe8 = 0;
    D_7cfec = fixMul(-b.size, 0x18000);
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    sub_157c0(at);
    sub_1d220(4096, 0, D_68a14, 0, 0, 0);
    sub_18420();
    sub_17270(D_7cf50);
    popMatrix();
    now = sub_1371a();
    frameTime = (now - D_1134e4) / 18;
    if (frameTime > 0x4000)
        frameTime = 0x4000;
    D_1134e4 = now;
    D_68a14 += frameTime / 8;
    sub_14910(0, 0, D_64da0, D_64da4);
}

/* Who is playing? */
int sub_4b750(void)
{
    SAVE s;

    waitKey();
    showTitle("brief.raw");
    flipFrame();
    sub_14c90("Enter your name, pilot", 62, 148);
    if (!sub_4b4a0(s.pilot, 9, 62, 156, ": ", sub_4b5e0))
        return 0;
    if (strlen(s.pilot) == 0)
        sprintf(s.pilot, "John Doe");
    sub_14c90("Enter your call sign", 62, 164);
    if (!sub_4b4a0(s.name, 9, 62, 172, ": ", sub_4b5e0))
        return 0;
    if (strlen(s.name) == 0)
        sprintf(s.name, "Ice Man");
    strcpy(D_dc3bc, s.pilot);
    strcpy(D_dc394, s.name);
    return 1;
}

void sub_4bbb0(void)
{
    if (cinemaFlag && strcmp(D_e3814, "null"))
        sub_4c2b0("", D_e3814);
}

void sub_4bbf0(void)
{
    if (cinemaFlag && strcmp(D_e3864, "null"))
        sub_4b930(D_e3864, "vel2.raw", 0);
}

void sub_4bc30(void)
{
    if (cinemaFlag && strcmp(D_e388c, "null"))
        sub_4b930(D_e388c, "planet.raw", 1);
}
