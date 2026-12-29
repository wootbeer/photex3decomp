#include <ctype.h>
#include "game.h"
#include <string.h>

/* The cockpit: a picture with holes, the player's hand on the stick, the horizon and the display of the weapon or of
   messages. Places are for a screen of 640 by 480 */

typedef struct { int count, start[8], end[8]; } SPANS;

void pushWindow3D(), popWindow3D(), solidBox(), buildSpans(), drawSpanPicture(), drawFullPicture(), drawPictureOverView();
void fillPictureHoles(), grabPicture(), drawWeaponStatus();
int speechPlaying(void);
unsigned char *loadSpanPicture();
extern int weaponBefore;
void loadCockpitPictures(void), clearCockpitMessages(void), drawWeaponIcon(void), showWeaponDisplay(void), drawMessages(void);
void placeDisplay(void), addDisplayLine(char *text), breakMessage(char *text, int width), redrawCockpitPicture(void);

/* How many pictures the cockpit and the display are still drawn as a whole */
int cockpitRedraws = 4, displayRedraws = 5;
/* hn: the hand fires, hp: it does not, ht: it changes the weapon; back, middle, front and left, middle, right */
char *handNames[28] = {
    "hnbl", "hnbm", "hnbr", "hnml", "hnmm", "hnmr", "hnfl", "hnfm", "hnfr", "hpbl", "hpbm", "hpbr", "hpml", "hpmm", "hpmr",
    "hpfl", "hpfm", "hpfr", "htbl", "htbm", "htbr", "html", "htmm", "htmr", "htfl", "htfm", "htfr"
};
char *iconNames[12] = { "valk", "d4s", "skl", "f6rfl1", "dom4s", "c4s", "vip4s", "cls4s", "m4s", "mg4s", "f6mine1", "f6super" };
int weaponIcons[32] = { 0, 2, 1, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0, 0, 0, 0, 5, 7, 8, 9, 10, 0, 11, 0 };
int handShown = 0;
char *welcomeText = "Welcome to Hellbender, Councilor.";         /* longer in the game, and not used */
int headingShown = 0;

int messagesShown, newGameStarted, lineTime, displayTime;
static char *knobPicture;
static int displayScreenHeight, knobWidth, knobHeight;
static SPANS horizonSpans[101];
static int displayLineCount;
static char *horizonPicture;
static int horizonLeft, horizonTop;
static char *cockpitPicture;
static int messageLineCount, iconWidth, iconHeight;
static char messageCopy[2048];
static int horizonHeight, horizonWidth, displayLeft, displayTop, knobTop, knobLeft, knobRight, handHeight, handWidth;
static char *messageLines[20], displayLines[20][80], *handPictures[27];
static int displayWidth, displayHeight, handTop, handLeft, iconLeft, iconTop;
static SPANS cockpitSpans[480];

void loadCockpitPictures(void)
{
    char s[80];
    int i;
    char *p;

    sprintf(s, "ckpt%d.raw", gamePIXY);
    loadSpanPicture(s, gamePIXX, gamePIXY, cockpitSpans, cockpitPicture);
    iconWidth = gamePIXX * 63 / 640;
    iconHeight = gamePIXY * 56 / 480;
    iconLeft = gamePIXX * 14 / 640;
    iconTop = gamePIXY * 3 / 480;
    handWidth = gamePIXX * 280 / 640;
    handHeight = gamePIXY * 110 / 480;
    handLeft = gamePIXX * 180 / 640;
    handTop = gamePIXY - handHeight;
    for (i = 0; i < 27; i++)
        if (handPictures[i]) {
            sprintf(s, "%s%d.raw", handNames[i], gamePIXY);
            loadSpanPicture(s, handWidth, handHeight, 0, handPictures[i]);
            fillPictureHoles(handPictures[i], handWidth, handHeight, cockpitPicture, handLeft, handTop);
        }
    horizonWidth = gamePIXX * 101 / 640;
    horizonHeight = gamePIXY * 101 / 480;
    horizonLeft = gamePIXX * 507 / 640;
    horizonTop = gamePIXY * 6 / 480;
    grabPicture(horizonPicture, cockpitPicture, horizonLeft, horizonTop, horizonWidth, horizonHeight);
    p = horizonPicture;
    for (i = 0; i < horizonWidth * horizonHeight; i++)
        if (p[i] == (char)lightTable[1])
            p[i] = 0;
    buildSpans(p, horizonSpans, horizonWidth, horizonHeight);
    knobWidth = gamePIXX * 12 / 640;
    knobHeight = gamePIXY * 17 / 480;
    knobLeft = gamePIXX * 542 / 640;
    knobRight = gamePIXX * 629 / 640;
    knobTop = gamePIXY * 462 / 480;
    sprintf(s, "knob%d.raw", gamePIXY);
    loadSpanPicture(s, knobWidth, knobHeight, 0, knobPicture);
    radarSpace = gamePIXY * 10 / 200;
    redrawCockpitPicture();
}

void initCockpit(void)
{
    int i;

    loadLightTable("vga.lte");
    if (!cockpitPicture) {
        if (svgaFlag) {
            cockpitPicture = malloc(640 * 480);
            for (i = 0; i < 27; i++)
                handPictures[i] = malloc(280 * 110);
            horizonPicture = malloc(101 * 101);
            knobPicture = malloc(12 * 17);
        } else {
            cockpitPicture = malloc(320 * 200);
            for (i = 0; i < 27; i++)
                handPictures[i] = malloc(6415);
            horizonPicture = malloc(2125);
            knobPicture = malloc(40);
        }
        if (!cockpitPicture)
            error("No room for cockpit");
    }
    loadCockpitPictures();
    clearCockpitMessages();
}

void clearCockpitMessages(void)
{
    int i;

    for (i = 0; i < 8; i++)
        displayLines[i][0] = 0;
    if (!netGame) {
        for (i = 0; i < 20; i++)
            messageLines[i] = 0;
        messageLineCount = 0;
    }
    displayTime = 0x140000;
    messagesShown = 0;
}

void closeModelsCockpit(void)
{
    int i;

    free(cockpitPicture);
    cockpitPicture = 0;
    free(horizonPicture);
    horizonPicture = 0;
    free(knobPicture);
    knobPicture = 0;
    for (i = 0; i < 27; i++) {
        if (handPictures[i])
            free(handPictures[i]);
        handPictures[i] = 0;
    }
}

/* Which picture of the hand fits the stick */
void moveHand(int x, int y)
{
    if (!typingMessage) {
        x = x < -64 ? -1 : x > 64;
        y = y < -64 ? -1 : y > 64;
        handShown = y * 3 + x + 4;
        if (keys[weaponKey] || weaponButton == 1)
            handShown += 18;
        else if (!keys[fireKey] && fireButton != 1)
            handShown += 9;
    }
}

/* The ground as a flat face, turned as the ship is */
void drawHorizon(void)
{
    VEC v;
    FACE face;
    CAMERA camera;

    pushWindow3D(horizonLeft + 1, horizonTop + 1, horizonWidth - 2, horizonHeight - 2);
    setLightVector(0, 0, 65535);
    setEye(0, 0, 0);
    setCameraTurn(ship.pitch, ship.bank, 0);
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace((int *)&camera);
    solidBox(horizonLeft + 1, horizonTop + 1, horizonLeft + horizonWidth - 2, horizonTop + horizonHeight - 2, 24);
    v.x = 32767;
    v.y = -255;
    v.z = 32767;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.z = -v.z;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    flatColor = -12;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[3] = 0;
    face.v[2] = 1;
    face.v[1] = 2;
    face.v[0] = 3;
    flatFace((int *)&face);
    popWindow3D();
    unlockFrame();
    if (directDrawFlag)
        lockFrame();
}

void emptyHorizon(void)
{
}

void placeDisplay(void)
{
    displayLeft = screenWidth * 16 / 640;
    displayTop = screenHeight * 3 / 480;
    displayWidth = screenWidth * 236 / 640;
    displayHeight = screenHeight * 56 / 480;
    displayLineCount = displayHeight / 7;
}

/* The messages come up line by line, faster while nobody speaks. After 10 seconds without a new one the weapon is shown */
void drawDisplay(void)
{
    int i, wait;

    placeDisplay();
    if (!frameTime) {
        displayTime = 0;
        messagesShown = 1;
        lineTime = 0x20000;
        solidBox(displayLeft, displayTop, displayLeft + displayWidth, displayTop + displayHeight, 0);
    }
    if (displayScreenHeight != screenHeight)
        clearCockpitMessages();
    displayScreenHeight = screenHeight;
    if (newGameStarted == 1) {
        newGameStarted = 0;
        sayPhrase(128, 0);
    }
    displayTime += frameTime;
    if (displayTime > 0x140000)
        displayTime = 0x140000;
    wait = speechPlaying() ? 0x20000 : 0xc000;
    lineTime += frameTime;
    if (lineTime >= wait) {
        lineTime -= wait;
        if (messageLineCount > 0) {
            addDisplayLine(messageLines[0]);
            for (i = 0; i < messageLineCount - 1; i++)
                messageLines[i] = messageLines[i + 1];
            messageLineCount--;
        }
    }
    if (displayRedraws > 0) {
        displayRedraws--;
        if (cockpitMode == 2 && !lookHeading)
            solidBox(displayLeft, displayTop, displayLeft + displayWidth, displayTop + displayHeight, 0);
    }
    switch (messagesShown) {
    case 0:
        drawWeaponIcon();
        if (displayTime <= 0xa0000) {
            messagesShown = 1;
            displayRedraws = 9;
        }
        break;
    case 1:
        drawMessages();
        if (displayTime > 0xa0000) {
            messagesShown = 0;
            displayRedraws = 9;
        }
        break;
    default:
        showWeaponDisplay();
        break;
    }
}

void showWeaponDisplay(void)
{
    displayTime = 0x140000;
    messagesShown = 0;
    displayRedraws = 9;
}

void drawMessages(void)
{
    int i;
    int y;

    placeDisplay();
    solidBox(displayLeft, displayTop, displayLeft + displayWidth, displayTop + displayHeight, 0);
    y = displayTop;
    for (i = 0; i < displayLineCount; i++) {
        drawTextInside(displayLines[i], displayLeft, y, displayLeft + displayWidth, displayTop + displayHeight, 47);
        y += 7;
    }
}

void drawCockpit(void)
{
    if (cockpitMode == 2 && !chaseView) {
        if (cockpitRedraws > 0) {
            drawFullPicture(cockpitPicture, cockpitSpans);
            cockpitRedraws--;
        } else
            drawPictureOverView(cockpitPicture, cockpitSpans);
        if (lookHeading)
            return;
        if (cockpitHandFlag == 1)
            drawSpanPicture(handPictures[handShown], 0, handLeft, handTop, handWidth, handHeight);
    }
    if (chaseView || !lookHeading && !lookPitch) {
        drawHorizon();
        drawSpanPicture(horizonPicture, horizonSpans, horizonLeft, horizonTop, horizonWidth, horizonHeight);
        drawDisplay();
        drawNavCode();
    }
}

/* Without a cockpit the view turns while the keys or the stick's hat ask for it, and comes back */
void turnHead(void)
{
    if (!typingMessage) {
        if (joystickButtons == 15 || keys[keyViewForward] || hatUp)
            if (lookPitch >= 0) {
                lookPitch += fixMul(0x8000, frameTime);
                if (lookPitch > 0x4000)
                    lookPitch = 0x4000;
            }
        if (joystickButtons == 7 || keys[keyViewBack] || hatDown)
            if (lookPitch <= 0) {
                lookPitch -= fixMul(0x8000, frameTime);
                if (lookPitch < -0x4000)
                    lookPitch = -0x4000;
            }
        if (joystickButtons == 11 || keys[keyViewRight] || hatRight)
            if (lookHeading >= 0) {
                lookHeading += fixMul(0x8000, frameTime);
                if (lookHeading > 0x4000)
                    lookHeading = 0x4000;
            }
        if (joystickButtons == 3 || keys[keyViewLeft] || hatLeft)
            if (lookHeading <= 0) {
                lookHeading -= fixMul(0x8000, frameTime);
                if (lookHeading < -0x4000)
                    lookHeading = -0x4000;
            }
        if (lookPitch > 0) {
            lookPitch -= fixMul(0x4000, frameTime);
            if (lookPitch < 0)
                lookPitch = 0;
        }
        if (lookPitch < 0) {
            lookPitch += fixMul(0x4000, frameTime);
            if (lookPitch > 0)
                lookPitch = 0;
        }
        if (lookHeading > 0) {
            lookHeading -= fixMul(0x4000, frameTime);
            if (lookHeading < 0)
                lookHeading = 0;
        }
        if (lookHeading < 0) {
            lookHeading += fixMul(0x4000, frameTime);
            if (lookHeading > 0)
                lookHeading = 0;
        }
    }
}

/* In the cockpit it goes to the side at once, and each side has its picture */
void lookToSide(void)
{
    char s[80];

    if (!typingMessage) {
        lookPitch = 0;
        lookHeading = 0;
        if (joystickButtons == 7 || keys[keyViewBack] || hatDown)
            lookHeading = 0x8000;
        if (joystickButtons == 11 || keys[keyViewRight] || hatRight)
            lookHeading = 0x4000;
        if (joystickButtons == 3 || keys[keyViewLeft] || hatLeft)
            lookHeading = 0xc000;
        if (lookHeading != headingShown) {
            switch (lookHeading) {
            case 0:
                sprintf(s, "ckpt%d.raw", gamePIXY);
                break;
            case 0x4000:
                sprintf(s, "ckpt%dr.raw", gamePIXY);
                break;
            case 0x8000:
                sprintf(s, "ckpt%db.raw", gamePIXY);
                break;
            case 0xc000:
                sprintf(s, "ckpt%dl.raw", gamePIXY);
                break;
            default:
                error("Bad vview!");
                break;
            }
            loadSpanPicture(s, gamePIXX, gamePIXY, cockpitSpans, cockpitPicture);
            redrawCockpit();
        }
        headingShown = lookHeading;
    }
}

void lookAround(void)
{
    if (cockpitMode)
        drawCockpit();
    if (chaseView) {
        lookHeading = 0;
        lookPitch = 0;
        return;
    }
    if (!cockpitMode)
        turnHead();
    else
        lookToSide();
}

void redrawCockpitPicture(void)
{
    cockpitRedraws = 8;
    displayRedraws = 9;
}

/* A new line at the bottom of the display */
void addDisplayLine(char *text)
{
    int i;

    for (i = 0; i < displayLineCount - 1; i++)
        strcpy(displayLines[i], displayLines[i + 1]);
    strcpy(displayLines[displayLineCount - 1], text);
    displayTime = 0;
}

void showCockpitMessage(char *text, int time)
{
    strcpy(messageCopy, text);
    placeDisplay();
    breakMessage(text, displayWidth);
}

/* Breaks a message into lines that fit the display */
void breakMessage(char *text, int width)
{
    char c, *p, *lastSpace, *last;
    int n = 0, length;

    strcpy(messageCopy, text);
    p = messageCopy;
    last = messageCopy;
    lastSpace = messageCopy;
    messageLines[0] = messageCopy;
    if (strlen(text))
        messageLineCount = 1;
    else
        messageLineCount = 0;
    while (*p) {
        c = *p;
        *p = 0;
        length = textWidth(messageLines[n]);
        *p = c;
        if (length >= width) {
            messageLineCount++;
            if (messageLineCount >= 2) {
                n++;
                *lastSpace = 0;
                messageLines[n] = lastSpace + 1;
            }
            if (n == 20)
                break;
        }
        if (*p == '\n') {
            messageLineCount++;
            n++;
            *p = 0;
            messageLines[n] = p + 1;
            if (n == 20)
                break;
        }
        if (!isspace(*p) && isspace(*last))
            lastSpace = last;
        last = p;
        p++;
    }
}

/* A picture of the weapon, drawn as a face with a texture */
void drawWeaponIcon(void)
{
    int n;
    VEC v;
    FACE face;
    CAMERA camera;
    TEXTURENAME texture;

    n = currentWeapon;
    if (n == 22)
        n = weaponBefore;
    n = weaponIcons[n];
    if (n < 0 || n >= 12)
        error("drawWeaponIcon: bad selected weapon");
    solidBox(iconLeft + 1, iconTop + 1, iconLeft + iconWidth - 2, iconTop + iconHeight - 2, 0);
    texture.id = 0;
    sprintf(texture.name, "%s.raw", iconNames[n]);
    setTex((int *)&texture);
    setTextureDetail(65535);
    pushWindow3D(iconLeft + 1, iconTop + 1, iconWidth - 2, iconHeight - 2);
    setLightVector(0, 0, 65535);
    setEye(0, 0, -65536);
    setCameraTurn(0, 0, 0);
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace((int *)&camera);
    v.x = -65536;
    v.y = 65536;
    v.z = 0;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.y = -v.y;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[3] = 0;
    face.v[2] = 1;
    face.v[1] = 2;
    face.v[0] = 3;
    drawMixedFace((int *)&face);
    popWindow3D();
    unlockFrame();
    if (directDrawFlag)
        lockFrame();
    drawWeaponStatus();
}

void loadCockpitTextures(void)
{
    int i;
    TEXTURENAME texture;

    for (i = 0; i < 12; i++) {
        texture.id = 0;
        sprintf(texture.name, "%s.raw", iconNames[i]);
        setTex((int *)&texture);
    }
}
