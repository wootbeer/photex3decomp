#include "game.h"

/* declared by address */
extern int D_1134e4, D_64cd0, D_67770, D_68a14, D_7cf18, D_7cf1c, D_7cf20, D_db060, D_db064;
void drawText();
void popMatrix();
void showTitle();
int sub_1371a();
void sub_14910();
void sub_14c90();
void sub_15650();
int sub_157c0();
void sub_17270();
void sub_18420();
void sub_1cd00();
int sub_1d220();
int sub_4aef0(void);
void sub_4b930();
int sub_4c2b0();
void waitKey();

extern unsigned char *D_7cfd0, D_95d24[256];
extern char D_dc394[], D_e3814[], D_e3864[], D_e388c[];

typedef struct { int unknown[38], size, unknown2[17], briefing, unknown3[3]; char text[340]; } TYPE;
extern TYPE *D_68154;
typedef struct { VEC at; int unknown[3], type, unknown2[38]; } ENEMY;
extern ENEMY *D_68158;

typedef struct { int unknown[9], size, unknown2[3]; } BOX;
BOX readModelVertices(int *);
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
extern char D_dc3bc[], D_dc394[];
extern int *D_7cf50;
void sub_4b5e0(void);

/* what sub_15c20 draws; the model's address counts from here */
typedef struct { int unknown, model, pitch, bank, heading; VEC at; } NODE;
typedef struct { void *data; int changed; char name[16]; } TEXTURE;
extern int D_101360, D_64cdc, D_64ce4, D_64ce8, D_64cfc, D_64d00, D_64d40, D_64d48, D_64d8c, D_64d94, D_64db8, D_64e08,
    D_67888, D_7cb10, D_7cb14, D_7cedc, D_7cef4, D_7cef8, D_7cf30, D_7cf40, D_7cf4c, D_7cf64, D_7cfd8, D_7cfdc, D_7cfe0,
    D_e44b4[];
extern char D_7ce44[128], D_e3548[];
void clearObjects();
void drawTargetView();
int playSoundAt();
void processPowerup();
void screenShot();
int sub_107a0();
int sub_110e0();
void sub_12570();
void sub_12fe0();
void sub_131d0();
int sub_15c20();
void sub_18a90();
void sub_18d30();
void sub_1c020();
int sub_1f23e();
void sub_22c70();
void sub_241c0();
int sub_2af10();
void sub_339a0();
void sub_3c5b0();
int sub_3c940();
void sub_3fa50();
void sub_3fad0();
void sub_40550();
void sub_41820();
int textWidth();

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

/* Shows an enemy from all sides, and its description letter by letter: true if the player wants to see no more */
int sub_49cb0(ENEMY *e)
{
    int start;
    char s[80], *p, *q;
    int x, y, before, now, size, angle = 0, c, d, length;
    unsigned n = 0;
    TYPE *t;
    FILE *f;

    waitKey();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(D_7cfd0, D_64da0, D_64da4, f);
    fclose(f);
    sub_49c40();
    before = sub_1371a();
    sub_14910(80, 22, 239, 99);
    x = 62;
    y = 148;
    viewA = D_7cf20;
    viewB = D_7cf1c;
    viewC = D_7cf18;
    D_64cd0 = 32768;
    do {
        sub_14910(80, 22, 239, 99);
        clearObjects();
        t = &D_68154[e->type];
        size = t->size * 2;
        angle += frameTime / 4;
        c = fixCos(angle);
        d = fixSin(angle);
        D_7cfe4 = fixMul(size, c) + e->at.x;
        D_7cfec = fixMul(size, d) + e->at.z;
        D_7cfe8 = sub_3c940(D_7cfec, D_7cfe4);
        if (D_7cfe8 < e->at.y)
            D_7cfe8 = e->at.y;
        D_7cfe8 += size / 2;
        D_7cfdc = -angle + 0xc000;
        D_7cfd8 = 0;
        D_7cfe0 = atan2(D_7cfe8 - e->at.y, size) / PI * 32768.0;
        sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
        sub_13792();
        sub_339a0();
        D_64d40 = 1;
        sub_1c020();
        sub_241c0();
        sub_3fad0();
        processPowerup();
        D_64d40 = 0;
        sub_41820();
        sub_18a90();
        if (D_64d48 != 1) {
            if (D_64d8c || !D_7cf30 || D_7cfe8 < D_67888)
                sub_3c5b0();
        } else
            fatalError("Cannot brief a tunnel!");
        if (n < strlen(t->text)) {
            sprintf(s, "%c", t->text[n]);
            sub_14c90(s, x, y);
            x += textWidth(s);
            n++;
            if ((int)t->text[n] == ' ') {
                p = t->text + n + 1;
                q = strchr(p, ' ');
                if (q)
                    length = q - p;
                else
                    length = strlen(p);
                if (length * 7 + x > D_64da0 - 62) {
                    x = 62;
                    y += 8;
                    n++;
                }
            }
        }
        sub_18d30();
        sub_14910(0, 0, D_64da0, D_64da4);
        sub_1f23e();
        start = sub_1371a();
        now = start;
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = now;
        D_64e08 += frameTime;
        if (D_7ce44[1])
            break;
        if (D_7ce44[59])
            break;
        if (D_7ce44[57])
            return 0;
        if (angle > 0x20000 && n >= strlen(t->text))
            return 0;
        if (D_7cf40 == 1) {
            D_7cf40 = -1;
            return 0;
        }
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
    } while (!D_64d94);
    return 1;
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

/* The mission is over: the ship is seen from outside, then it blasts away */
void sub_4a1f0(void)
{
    int before;
    VEC at;
    int kept, sounded = 0, started = 0, now;

    if (!cinemaFlag || D_64d48 == 1)
        return;
    before = sub_1371a();
    D_64cdc = 0;
    D_64ce4 = 0;
    D_7cb14 = 0;
    if (D_7cb10 > 0)
        D_7cb10 = 0;
    D_64db8 = 1;
    kept = D_64cfc;
    D_64cfc = 0;
    waitKey();
    clearFrame();
    for (;;) {
        D_7cf64 = 65535;
        clearObjects();
        D_64ce8 = 2;
        D_64ce4 += frameTime / 4;
        if (D_64ce4 < 65536) {
            D_64cdc += frameTime / 8;
            if (D_64cdc > 0x3f00)
                D_64cdc = 0x3f00;
        } else {
            D_64cdc -= frameTime / 4;
            if (D_64cdc < -0x3f00)
                D_64cdc = -0x3f00;
        }
        D_7cb10 -= frameTime / 4;
        if (D_7cb10 < -0x3f00)
            D_7cb10 = -0x3f00;
        sub_12570();
        D_64d00 = 65535;
        drawTargetView();
        sub_13792();
        sub_339a0();
        sub_1c020();
        sub_241c0();
        sub_3fad0();
        processPowerup();
        sub_41820();
        sub_3fa50();
        sub_18a90();
        if (D_64d48 != 1) {
            if (D_64d8c || !D_7cf30 || D_7cfe8 < D_67888)
                sub_3c5b0();
        } else
            fatalError("Cannot finish tunnel");
        sub_12fe0();
        sub_18d30();
        sub_1f23e();
        now = sub_1371a();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        D_64e08 += frameTime;
        before = now;
        D_7cf40 = 0;
        D_7ce44[fireKey] = 0;
        sub_110e0();
        if (D_7ce44[1])
            goto end;
        if (D_7ce44[59])
            goto end;
        if (D_64ce4 > 0x1c000 && !sounded) {
            at.x = D_7cb04.x;
            at.y = D_7cb04.y;
            at.z = D_7cb04.z;
            sounded = 1;
            playSoundAt("blast4.wav", 3, &at);
        }
        if (D_64ce4 > 0x20000)
            break;
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
        if (D_64d94)
            goto end;
    }
    do {
        D_7cf64 = 65535;
        clearObjects();
        D_64ce4 += frameTime / 4;
        D_64d00 = 65535;
        sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
        if (D_64ce4 > 0x22000)
            D_7cfdc += frameTime / 4;
        sub_13792();
        sub_339a0();
        sub_1c020();
        sub_241c0();
        sub_3fad0();
        processPowerup();
        sub_41820();
        sub_18a90();
        if (D_64d48 != 1) {
            if (D_64d8c || !D_7cf30 || D_7cfe8 < D_67888)
                sub_3c5b0();
        } else
            fatalError("Cannot finish tunnel");
        if (D_64ce4 < 0x24000)
            sub_12fe0();
        sub_18d30();
        sub_1f23e();
        now = sub_1371a();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        D_64e08 += frameTime;
        D_7cf40 = 0;
        before = now;
        D_7ce44[fireKey] = 0;
        sub_110e0();
        if (D_7ce44[1])
            break;
        if (D_7ce44[59])
            break;
        if (D_64ce4 > 0x22000 && !started) {
            sub_131d0(1);
            started = 1;
        }
        if (D_64ce4 > 0x2c000)
            break;
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
    } while (!D_64d94);
end:
    D_64db8 = 0;
    D_64cfc = kept;
}

/* The player has died: the camera sinks from high above to the place */
void sub_4a690(void)
{
    int keptB, before, now, keptA;

    if (!cinemaFlag || D_64d48 == 1)
        return;
    before = sub_1371a();
    D_7cfe4 = D_7cb04.x;
    D_7cfec = D_7cb04.z;
    keptA = D_64cfc;
    keptB = D_7cf4c;
    D_64cfc = 0;
    D_7cf4c = 0;
    D_7cfe8 = D_67888 / 2 + sub_3c940(D_7cb04.z, D_7cb04.x);
    D_7cfe0 = 0x3fff;
    D_7cfd8 = 0;
    D_7cfdc = 0;
    waitKey();
    do {
        D_7cf64 = 65535;
        clearObjects();
        D_64ce8 = 2;
        D_7cfdc += frameTime / 4;
        D_7cfe8 -= fixMul(0x100000, frameTime);
        if (D_7cb04.y + 65536 > D_7cfe8)
            break;
        sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
        sub_13792();
        sub_339a0();
        D_64d40 = 1;
        sub_1c020();
        sub_241c0();
        sub_3fad0();
        processPowerup();
        D_64d40 = 0;
        sub_41820();
        sub_18a90();
        if (D_64d48 != 1) {
            if (D_64d8c || !D_7cf30 || D_7cfe8 < D_67888)
                sub_3c5b0();
        } else
            fatalError("Cannot finish tunnel");
        sub_12fe0();
        sub_18d30();
        sub_1f23e();
        now = sub_1371a();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = now;
        D_64e08 += frameTime;
        if (D_7ce44[1])
            break;
        if (D_7ce44[59])
            break;
        if (D_7ce44[57])
            break;
        if (D_7cf40 == 1) {
            D_7cf40 = -1;
            break;
        }
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
    } while (!D_64d94);
    D_64db8 = 0;
    D_64cfc = keptA;
    D_7cf4c = keptB;
    D_64ce8 = 0;
}

/* The mission is won: what was destroyed, and a model that turns */
void sub_4a8f0(void)
{
    BOX b;
    char s[80];
    NODE node;
    TEXTURE t;
    char picture[20], name[20];
    int at[4], kept, *model, before, now, time = 0, i;
    FILE *f;
    int n, y, angle;

    sub_22c70();
    if (!strcmp(D_e3548, "null.txt"))
        return;
    sub_15650();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(D_7cfd0, D_64da0, D_64da4, f);
    fclose(f);
    sub_49c40();
    f = openFile("data", D_e3548, "rt");
    if (!f)
        fatalError("Cannot find descr!");
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", picture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    b = readModelVertices(model);
    fclose(f);
    sprintf(s, "Air targets destroyed : %d", D_7cedc);
    sub_14c90(s, 62, 148);
    sprintf(s, "Ground targets destroyed : %d", D_7cef8);
    sub_14c90(s, 62, 156);
    y = 164;
    if (D_7cef4) {
        sprintf(s, "Organic entities destroyed : %d", D_7cef4);
        sub_14c90(s, 62, y);
        y += 8;
    }
    if (D_101360) {
        n = 0;
        for (i = 0; i < D_101360; i++)
            if (D_e44b4[i])
                n++;
        sprintf(s, "Tunnels found : %d%%", n * 100 / D_101360);
        sub_14c90(s, 62, y);
    }
    waitKey();
    D_7cf1c = -46333;
    D_7cf20 = 0;
    D_7cf18 = 46333;
    kept = D_64cd0;
    D_64cd0 = 65536;
    sub_14910(80, 22, 239, 99);
    angle = 0;
    before = sub_1371a();
    D_7cfd8 = 0;
    D_7cfdc = 0;
    D_7cfe0 = 0;
    do {
        sub_339a0();
        sub_14910(80, 22, 239, 99);
        sub_42fe5(0);
        sub_18420();
        D_7cfe8 = 0;
        D_7cfe0 = 0;
        D_7cfd8 = 0;
        angle += frameTime / 16;
        D_7cfdc = -angle + 0xc000;
        D_7cfe4 = fixMul(b.size, fixCos(angle));
        D_7cfec = fixMul(b.size, fixSin(angle));
        viewA = D_7cf20;
        viewB = D_7cf1c;
        viewC = D_7cf18;
        sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
        at[2] = 0;
        at[1] = 0;
        at[3] = 0;
        sub_157c0(at);
        if (strcmp(picture, "null.raw")) {
            strcpy(t.name, picture);
            t.changed = 0;
            sub_107a0(&t);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        sub_15c20(&node);
        sub_14910(0, 0, D_64da0, D_64da4);
        flipFrame();
        now = sub_1371a();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        D_64e08 += frameTime;
        before = now;
        time += frameTime;
        if (D_7ce44[1])
            break;
        if (D_7ce44[59])
            break;
        if (D_7ce44[57] && time > 0x20000)
            break;
        if (D_7cf40 == 1 && time > 0x20000) {
            D_7cf40 = -1;
            break;
        }
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
    } while (!D_64d94);
    waitKey();
    sub_40550(model);
    D_64cd0 = kept;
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

/* What the mission is: the text rolls by under a model that turns. False if there is none */
int sub_4aef0(void)
{
    char picture[20];
    int kept;
    int x;
    TEXTURE t;
    int *loaded;
    char s[80];
    char name[20];
    int now;
    int *model;
    int lines;
    int angle;
    int done;
    int size;
    NODE node;
    FILE *f;
    int time;
    int at[4];
    BOX b;
    int y;
    char *p;
    int before;

    if (!strcmp(D_e3548, "null.txt"))
        return 0;
    sub_15650();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(D_7cfd0, D_64da0, D_64da4, f);
    fclose(f);
    sub_49c40();
    f = openFile("data", D_e3548, "rt");
    if (!f)
        fatalError("Cannot find descr!");
    size = sub_2af10("data", D_e3548);
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", picture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    loaded = model;
    b = readModelVertices(loaded);
    waitKey();
    D_7cf20 = 0;
    D_7cf1c = -46333;
    kept = D_64cd0;
    D_7cf18 = 46333;
    D_64cd0 = 65536;
    sub_14910(80, 22, 239, 99);
    done = 0;
    lines = 8;
    time = 0;
    before = sub_1371a();
    angle = 0;
    D_7cfdc = 0;
    D_7cfe0 = 0;
    D_7cfd8 = 0;
    do {
        sub_14910(80, 22, 239, 99);
        time += frameTime;
        if (time > 0x2801) {
            sub_4ae60();
            lines++;
            time -= 0x2801;
            if (!done) {
                if (lines >= 8) {
                    lines = 0;
                    x = 62;
                    y = 172;
                    p = fgets(s, 80, f);
                    size -= strlen(s);
                    if (size <= 0)
                        p = 0;
                    if ((int)s[0] == '.') {
                        p = 0;
                        size = 0;
                    }
                    sub_4aeb0(s);
                    if (p)
                        sub_14c90(s, x, y);
                    else
                        done = 1;
                }
            } else {
                done++;
                if (done > 32)
                    break;
            }
        }
        sub_42fe5(0);
        sub_18420();
        D_7cfe8 = 0;
        D_7cfe0 = 0;
        D_7cfd8 = 0;
        angle += frameTime / 16;
        D_7cfdc = -angle + 0xc000;
        D_7cfe4 = fixMul(b.size, fixCos(angle));
        D_7cfec = fixMul(b.size, fixSin(angle));
        viewA = D_7cf20;
        viewB = D_7cf1c;
        viewC = D_7cf18;
        sub_1cd00(D_7cfe0, D_7cfd8, D_7cfdc);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        sub_157c0(at);
        if (strcmp(picture, "null.raw")) {
            strcpy(t.name, picture);
            t.changed = 0;
            sub_107a0(&t);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.heading = 0;
        node.bank = 0;
        node.at.x = 0;
        node.at.z = 0;
        node.at.y = 0;
        sub_15c20(&node);
        sub_14910(0, 0, D_64da0, D_64da4);
        flipFrame();
        sub_13792();
        sub_339a0();
        now = sub_1371a();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = now;
        D_64e08 += frameTime;
        if (D_7ce44[1])
            break;
        if (D_7ce44[59])
            break;
        if (D_7ce44[57])
            break;
        if (D_7cf40 == 1) {
            D_7cf40 = -1;
            break;
        }
        if (D_7ce44[62]) {
            D_7ce44[62] = 0;
            screenShot();
        }
    } while (!D_64d94);
    waitKey();
    sub_40550(loaded);
    D_64cd0 = kept;
    fclose(f);
    return 1;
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
