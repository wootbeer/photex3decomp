#include "win.h"
#include "game.h"
#include <io.h>

/* The editor's tools: map, textures, enemies, ground, tunnels, navigation points */

enum { LIST = 1013 };
/* Where the menu "Tools" of a tool is */
enum { MAIN_MENU = 128, ENEMY_MENU = 178 };

extern VERTEX vertices[];
extern HWND window;
extern HINSTANCE instance;
extern HMENU menu;
extern char fury3Directory[256];
extern int *powerUpModels[12];
extern int mouseX, mouseY, mouseQueueStart, mouseQueueEnd, closeLevel;

extern char missionTitle[40];
int textureListCount;
char selectedModel[40];
char textureList[3072][16];
char routeMap[256][256];
unsigned char blockHeights[5][5], blockTextures[5][5];     /* what makeCityBlock makes */
char listedLevel[40];
int currentTexture;
int editX, editY, editZ;

int currentEnemyType = 0;
int previewPitch = 0, previewHeading = 0;
int newEnemyHealth = 4096;
int outlineColor = 0;
int toolCommand = 0;
int toolMenu = 0;
int editView = 1;
int bigTexture = 0;
int unusedFlag = 0;

char *logicNames[] = {
    "Ground/Static", "Ground/Targeting (Smart)", "Flying (Dumb)", "Ground/Targeting (Dumb)", "Flying (Smart)", "Spin Bank for Drill",
    "Sphere Boss (Smart)", "Flying Attack/Retreat (Smart)", "CISHIP split (Smart)", "Ground/Static/Ruin", "Target heading (Smart)",
    "Target pitch (Smart)", "Core Boss (Smart)", "City Boss (Smart)", "Static Firing (Smart)", "Sitting Duck", "Tunnel Attack",
    "Takeoff and escape", "Falling Astroid", "C-Nome", "C-Nome Legs", "C-Nome Factory", "Geiger Boss", "Volcano Boss", "Volcano", "Missile",
    "Bob", "Alien Boss", "Canyon Boss 1", "Canyon Boss 2", "Lava Man", "Artic Boss", "Helicopter", "Tree", "Ceiling Static", "Bob and attack",
    "Forward drive", "Falling stalag", "Attack/Retreat below sky", "Attack/Retreat above sky", "Bob above sky",
    "Factory (fireSpeed=time,thrust=type)", "Anubis (thrustSpeed = frame #)", 0
};
char *fireSpreadNames[] = { "Forward", "3 horiz", "5 horiz/vert", 0 };
char *enemyTemplateNames[] = { "Air Enemy", "Bunker", "Ground Enemy", "Ground Other", "None", 0 };
char *obstacleNames[] = {
    "None", "Doorway", "Red closed door", "Red blown open door", "Beam on top", "Beam on bot", "Beam on left", "Beam on right",
    "Sliding door right", "Sliding door left", "Sliding door top", "Sliding door bot", "Half beam on top", "Half beam on bot",
    "Half beam on left", "Half beam on right", "Rotating bot half beam", "Rotating quarter beam (Q1 open)", "Fan (Heh, heh, heh...)",
    "Jaws top and bot", "Jaws left and right", "Twisted beam on top", "Twisted beam on bot", "Twisted beam on left", "Twisted beam on right",
    "Electric Field", "Crystal top", "Crystal bop", "Crystal left", "Crystal right", "Iris (heh, heh, heh...)"
};
char *obstacleKeys = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
int newPowerUpKind = 0;

BOOL CALLBACK selectModelDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND listBox = GetDlgItem(dialog, LIST);
    char name[32];
    unsigned place;
    int chosen;

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        place = 0;
        while (nextPodFile(name, "MODELS", "BIN", &place))
            SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)name);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            chosen = SendMessage(listBox, LB_GETCURSEL, 0, 0);
            SendMessage(listBox, LB_GETTEXT, chosen, (LPARAM)selectedModel);
            EndDialog(dialog, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        }
    }
    return FALSE;
}

int selectModel(void)
{
    return DialogBox(instance, MAKEINTRESOURCE(182), window, selectModelDialog);
}

/* The current texture as a square of size * size points. The colours above 127 take their light from before the table */
void drawMapSquare(int x, int y, int size)
{
    int x2 = x + size, y2 = y + size, from;
    unsigned char *to;
    int step = 0x400000 / size, textureX, n, textureY = textureV;

    for (; y < y2; y++) {
        n = x2 - x;
        to = rows[y] + x;
        textureX = textureU;
        from = (textureY & ~0xff00) >> 8;
        do {
            *to++ = lightTable[((char *)texturePage)[(textureX >> 16) + from]];
            textureX += step;
            n--;
        } while (n > 0);
        textureY += step;
    }
}

void drawNavLegend(void)
{
    int i, y;

    drawBox(5, 30, 80, 140, 0, shadesLight[4]);
    drawBox(6, 31, 79, 139, 0, shadesLight[4]);
    for (i = 0, y = 38; y <= 128; y += 15, i++) {
        switch (i) {
        case 0:
            penColor = shadesLight[6];
            break;
        case 1:
            penColor = shadesLight[4];
            break;
        case 2:
            penColor = shadesLight[13];
            break;
        case 3:
            penColor = shadesLight[1];
            break;
        case 4:
            penColor = shadesLight[9];
            break;
        case 5:
            penColor = shadesLight[7];
            break;
        case 6:
            penColor = shadesLight[5];
            break;
        }
        drawLine(10, y - 3, 20, y - 3);
        drawLine(20, y - 3, 20, y + 7);
        drawLine(20, y + 7, 10, y + 7);
        drawLine(10, y + 7, 10, y - 3);
        drawLine(10, y - 3, 20, y + 7);
        drawLine(20, y - 3, 10, y + 7);
        switch (i) {
        case 0:
            drawText("Target", 25, y);
            break;
        case 1:
            drawText("Tunnel In", 25, y);
            break;
        case 2:
            drawText("Checkpoint", 25, y);
            break;
        case 3:
            drawText("Jump", 25, y);
            break;
        case 4:
            drawText("Tunnel Out", 25, y);
            break;
        case 5:
            drawText("Boss", 25, y);
            break;
        case 6:
            drawText("Start", 25, y);
            break;
        }
    }
}

/* The ground from above from square x0, z0 on, with size * size points for each; marks: also the navigation points */
void drawTextureMap(int x0, int z0, int size, int marks)
{
    int saved = currentTexture, lines, i, j, k, x, z, columns, goalX, goalZ, left, top, bottom;

    columns = screenWidth / size;
    lines = screenHeight / size;
    for (i = 0; i < columns; i++)
        for (j = 0; j < lines; j++) {
            left = i * size;
            top = (lines - 1 - j) * size;
            x = x0 + i;
            z = z0 + j;
            if (x < 0)
                x += 256;
            if (x >= 256)
                x -= 256;
            if (z < 0)
                z += 256;
            if (z >= 256)
                z -= 256;
            setTex((int *)&groundTextureTable[groundTextures[(z & 255) * 256 + (x & 255)]]);
            drawMapSquare(left, top, size);
            for (k = 0; k < goalCount; k++) {
                goalX = computeGridX(goals[k].at.x);
                goalZ = computeGridZ(goals[k].at.z);
                if (marks && goalX == x && goalZ == z) {
                    switch (goals[k].kind) {
                    case GOAL_TARGET:
                        penColor = shadesLight[6];
                        break;
                    case GOAL_TUNNEL:
                        penColor = shadesLight[4];
                        break;
                    case GOAL_CHECKPOINT:
                        penColor = shadesLight[13];
                        break;
                    case GOAL_JUMP_ZONE:
                        penColor = shadesLight[1];
                        break;
                    case GOAL_EXIT:
                        penColor = shadesLight[9];
                        break;
                    case GOAL_BOSS:
                        penColor = shadesLight[7];
                        break;
                    case GOAL_START:
                        penColor = shadesLight[5];
                        break;
                    }
                    drawLine(left, top, left + size - 1, top + 1);
                    bottom = top + size - 1;
                    drawLine(left + size - 1, top, left + size - 1, bottom);
                    drawLine(left + size - 1, bottom, left, bottom);
                    drawLine(left, bottom, left, top);
                    drawLine(left, top, left + size - 1, bottom);
                    drawLine(left, bottom, left + size - 1, top);
                }
            }
        }
    currentTexture = saved;
}

/* Looks about on the map until a square is clicked, and gives its middle; with Escape or beside the map 0, 0.
   message: shown first, and emptied */
VEC pickOnMap(char *message, int atShip, int legend)
{
    VEC at;
    char s[40];
    int x0, z0, size, columns, lines, x, z, mapX, mapZ, jumpZ, jumpX, marks, infoShown, showLegend, flash, now, time, blinkTime;

    infoShown = 1;
    flash = 0;
    waitNoKey();
    size = 8;
    showLegend = legend;
    blinkTime = time = getTime();
    marks = 0;
    clearMouseButtons();
    if (atShip) {
        x0 = computeGridX(ship.at.x) - screenWidth / 8 / 2 & 255;
        z0 = computeGridZ(ship.at.z) - screenHeight / 8 / 2 & 255;
    } else
        x0 = z0 = 0;
    do {
        waitIdle();
        columns = screenWidth / size;
        lines = screenHeight / size;
        initKeyBuffer();
        readMouse();
        clearFrame();
        drawTextureMap(x0, z0, size, marks);
        if (flash > 0) {
            int i, dx, dy, right, bottom;   /* the frame's other corner is jumpX, jumpZ: two variables for both, as in the program */

            for (i = 0; i < 4; i++) {
                if (flash + i > 32)
                    break;
                dx = screenWidth / 2 / 32 * (flash + i);
                dy = screenHeight / 2 / 32 * (flash + i);
                jumpX = screenWidth / 2 - dx;
                right = screenWidth / 2 + dx;
                jumpZ = screenHeight / 2 - dy;
                bottom = screenHeight / 2 + dy;
                penColor = nearestColor(255, 0, 0, 0, 255);
                drawLine(jumpX, jumpZ, right, jumpZ);
                drawLine(right, jumpZ, right, bottom);
                drawLine(right, bottom, jumpX, bottom);
                drawLine(jumpX, bottom, jumpX, jumpZ);
            }
            flash--;
        }
        if (infoShown) {
            drawBox(1, 1, 318, 22, 0, shadesLight[5]);
            sprintf(s, "Upper Left (X,Z): %d,%d", x0, z0);
            drawText(s, 5, 9);
            mapX = x0 + columns & 255;
            mapZ = z0 + lines & 255;
            sprintf(s, "Lower Right (X,Z): %d,%d", mapX, mapZ);
            drawText(s, 5, 16);
            sprintf(s, "View: %d x %d", columns, lines);
            drawText(s, screenWidth - 90, 2);
            sprintf(s, "Scale: 1/%d", 64 / size);
            drawText(s, screenWidth - 90, 9);
            mapX = x0 + mouseX / size & 255;
            mapZ = z0 + lines - mouseY / size - 1 & 255;
            if (columns * size >= mouseX && lines * size >= mouseY && mouseY > 23)
                sprintf(s, "Mouse (X,Z): %d,%d", mapX, mapZ);
            else
                sprintf(s, "Mouse (X,Z): N/A");
            drawText(s, screenWidth - 90, 16);
        }
        if (showLegend)
            drawNavLegend();
        x = x0 + mouseX / size & 255;
        z = z0 + lines - mouseY / size - 1 & 255;
        if (columns * size < mouseX || lines * size < mouseY || mouseY <= 23)
            z = x = -1;
        if (strlen(message)) {
            drawBox(78, 78, 242, 104, 0, shadesLight[6]);
            drawBox(80, 80, 240, 102, 0, shadesLight[6]);
            drawText(message, 85, 84);
            drawBrightText("Press any key...", 85, 94);
            flipFrame();
            waitNoKey();
            while (!keyPressed())
                waitIdle();
            waitNoKey();
            clearMouseButtons();
            message[0] = 0;
        }
        displayMouse();
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        if (now - blinkTime > 0x20000) {
            blinkTime = now;
            marks = 1 - marks;
        }
        if (keys[72]) {                 /* up */
            keys[72] = 0;
            z0++;
            z0 &= 255;
        }
        if (keys[80]) {                 /* down */
            keys[80] = 0;
            z0--;
            z0 &= 255;
        }
        if (keys[77]) {                 /* right */
            keys[77] = 0;
            x0++;
            x0 &= 255;
        }
        if (keys[75]) {                 /* left */
            keys[75] = 0;
            x0--;
            x0 &= 255;
        }
        if (keys[78] || keys[13]) {     /* + */
            keys[78] = 0;
            keys[13] = 0;
            size++;
            if (size > 64)
                size = 64;
        }
        if (keys[74] || keys[12]) {     /* - */
            keys[74] = 0;
            keys[12] = 0;
            size--;
            if (size < 3)
                size = 3;
        }
        if (keys[23]) {                 /* I */
            keys[23] = 0;
            infoShown = 1 - infoShown;
        }
        if (keys[38]) {                 /* L */
            keys[38] = 0;
            showLegend = 1 - showLegend;
        }
        if (keys[36]) {                 /* J */
            keys[36] = 0;
            drawBox(95, 98, 225, 112, 0, nearestColor(255, 255, 255, 0, 255));
            getString(s, 7, 105, 103, "Jump to (x,z): ");
            if (strlen(s)) {
                sscanf(s, "%d,%d", &jumpX, &jumpZ);
                if (jumpX >= 0 && jumpX < 256 && jumpZ >= 0 && jumpZ < 256) {
                    x0 = jumpX - columns / 2 & 255;
                    z0 = jumpZ - lines / 2 & 255;
                    flash = 32;
                }
            }
        }
    } while (!keys[1] && mouseQueueEnd == mouseQueueStart);
    keys[1] = 0;
    waitNoKey();
    clearMouseButtons();
    if (x >= 0 && z >= 0) {
        at.x = (x << 24) + 0x800000 >> 4;
        at.z = (z << 24) + 0x800000 >> 4;
    } else
        at.z = at.x = 0;
    at.y = groundHeight(at.z, at.x);
    return at;
}

/* The heights, squares and texture names of one level into the files of another */
void copyTerrain(char *from, char *to)
{
    char fromName[32], toName[32];
    LEVEL fromLevel, toLevel;
    FILE *f, *out;
    char c;

    strcpy(fromName, strrchr(from, '\\') + 1);
    strcpy(toName, strrchr(to, '\\') + 1);
    loadLevel(fromName);
    fromLevel = currentLevel;
    loadLevel(toName);
    toLevel = currentLevel;
    f = openFile("data", fromLevel.files[0], "rb");
    out = openFile("data", toLevel.files[0], "wb");
    fread(groundHeights, 65536, 1, f);
    fwrite(groundHeights, 65536, 1, out);
    fclose(f);
    fclose(out);
    f = openFile("data", fromLevel.files[1], "rb");
    out = openFile("data", toLevel.files[1], "wb");
    fread(groundTextures, 65536, 1, f);
    fwrite(groundTextures, 65536, 1, out);
    fclose(f);
    fclose(out);
    f = openFile("data", fromLevel.files[3], "rt");
    out = openFile("data", toLevel.files[3], "wt");
    while (!feof(f)) {
        c = getc(f);
        if (!feof(f))
            putc(c, out);
    }
    fclose(f);
    fclose(out);
}

/* The levels on planets, to choose from; the chosen ones into podtemp.lst */
BOOL CALLBACK buildCustomPodDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND listBox = GetDlgItem(dialog, LIST);
    struct _finddata_t file;
    int items[32], kind, i, item, count, planet;
    char name[32];
    long find;
    FILE *f;

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        find = _findfirst("levels\\*.lvl", &file);
        if (find != -1)
            do {
                planet = 0;
                f = openFile("levels", file.name, "rt");
                if (f) {
                    fscanf(f, "%d\n", &kind);
                    fclose(f);
                    if (kind == 4)
                        planet = 1;
                }
                if (planet)
                    SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)file.name);
            } while (!_findnext(find, &file));
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            count = SendMessage(listBox, LB_GETSELITEMS, 32, (LPARAM)items);
            f = fopen("podtemp.lst", "wt");
            if (!f) {
                EndDialog(dialog, 2);
                return TRUE;
            }
            fprintf(f, "%d\n", count);
            for (i = 0; i < count; i++) {
                item = items[i];
                SendMessage(listBox, LB_GETTEXT, item, (LPARAM)name);
                fprintf(f, "%s\n", name);
            }
            fclose(f);
            EndDialog(dialog, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 2);
            return TRUE;
        }
    }
    return FALSE;
}

/* Packs levels and all they need into a .POD in the folder custom, and writes the .VOX that lists them */
void buildCustomPod(void)
{
    char base[256], path[256], name[256], title[32], *lineEnd;
    FILE *f, *out;
    int count, i, j;

    if (DialogBox(instance, MAKEINTRESOURCE(175), window, buildCustomPodDialog) != 1)
        return;
    f = fopen("podtemp.lst", "rt");
    if (!f)
        return;
    podList = fopen("level.lst", "wt");
    if (!podList)
        error("Error while attempting to create custom .POD file.");
    fscanf(f, "%d\n", &count);
    for (i = 0; i < count; i++) {
        fscanf(f, "%s\n", listedLevel);
        lineEnd = strchr(listedLevel, '\n');
        if (lineEnd)
            *lineEnd = 0;
        loadLevel(listedLevel);
        listLevel();
        for (j = 0; j < tunnelCount; j++) {
            strcpy(listedLevel, tunnelFiles[j].name);
            loadLevel(tunnelFiles[j].name);
            listLevel();
            listTexture(tunnelFiles[j].startOpenTexture);
            listTexture(tunnelFiles[j].finishOpenTexture);
        }
    }
    fclose(podList);
    fclose(f);
    getString(name, 12, 0, 0, "Enter new .POD file name");
    if (!strrchr(name, '.'))
        strcat(name, ".pod");
    if (!strstr(name, ".pod")) {
        MessageBox(window, "Invalid .POD file name.", programName, 0);
        return;
    }
    strcpy(base, name);
    lineEnd = strchr(base, '.');
    if (lineEnd)
        *lineEnd = 0;
    strcat(base, ".vox");
    missionTitle[0] = 0;
    while (!strlen(missionTitle)) {
        getString(missionTitle, 40, 0, 0, "Enter name of your mission");
        if (!strlen(missionTitle))
            MessageBox(window, "You must enter in a mission name.", programName, 0);
    }
    strcpy(title, name);
    strcpy(path, fury3Directory);
    strcat(path, "\\custom\\");
    strcat(path, name);
    strcpy(name, path);
    buildPod(name, title, 0);
    strcpy(path, fury3Directory);
    strcat(path, "\\custom\\");
    strcat(path, base);
    out = fopen(path, "wt");
    if (out) {
        fprintf(out, "%d\n", count);
        fprintf(out, "%s\n", missionTitle);
        f = fopen("podtemp.lst", "rt");
        fscanf(f, "%d\n", &count);
        for (i = 0; i < count; i++) {
            fscanf(f, "%s\n", listedLevel);
            lineEnd = strchr(listedLevel, '\n');
            if (lineEnd)
                *lineEnd = 0;
            fprintf(out, "%d,%d,%s\n", 1, i + 1, listedLevel);
        }
        fclose(f);
        fclose(out);
    }
    remove("podtemp.lst");
    remove("mark.bat");
    remove("level.lst");
}

/* The files of a new level; kind 4: a planet, else a tunnel */
void createLevelFiles(char *name, int kind)
{
    char file[32], path[32], base[32], *part;
    FILE *f;
    int i, j;

    part = strrchr(name, '\\');
    if (part)
        strcpy(base, part + 1);
    else
        strcpy(base, name);
    part = strchr(base, '.');
    if (part)
        *part = 0;
    strcpy(file, base);
    strcat(file, ".lvl");
    sprintf(path, "levels\\%s", file);
    f = fopen(path, "wt");
    if (f) {
        fprintf(f, "%d\n", kind);
        if (kind == 4) {
            fprintf(f, "%s.txt\n", base);
            fprintf(f, "%s.raw\n", base);
            fprintf(f, "%s.clr\n", base);
        } else {
            fprintf(f, "null.txt\n");
            fprintf(f, "%s.tnl\n", base);
            fprintf(f, "null.raw\n");
        }
        fprintf(f, "vga.act\n");
        fprintf(f, "%s.tex\n", base);
        fprintf(f, "%s.qke\n", base);
        fprintf(f, "%s.pup\n", base);
        fprintf(f, "%s.ani\n", base);
        fprintf(f, "%s.tdf\n", base);
        if (kind == 4) {
            fprintf(f, "sky.raw\n");
            fprintf(f, "vga.act\n");
        } else {
            fprintf(f, "null.map\n");
            fprintf(f, "null.act\n");
        }
        fprintf(f, "%s.def\n", base);
        if (kind == 4)
            fprintf(f, "%s.nav\n", base);
        else
            fprintf(f, "null.nav\n", base);
        fprintf(f, "sex.mod\n");
        fprintf(f, "%s.fog\n", base);
        fprintf(f, "%s.lte\n", base);
        fprintf(f, "%d,%d,%d\n", -46333, -46333, 0);
        fprintf(f, "%d\n", 0x8000);
        fprintf(f, "%d,%d,%d\n", -46333, -46333, 0);
        fprintf(f, "%d\n", 0x8000);
        fprintf(f, "%d\n", 255);
        fclose(f);
        if (kind == 4) {
            sprintf(path, "data\\%s.txt", base);
            f = fopen(path, "wt");
            if (f) {
                fprintf(f, "globe.bin\n");
                fprintf(f, "rustplat.raw\n");
                fclose(f);
            }
            sprintf(path, "data\\%s.raw", base);
            f = fopen(path, "wb");
            if (f) {
                fwrite(groundHeights, 65536, 1, f);
                fclose(f);
            }
            sprintf(path, "data\\%s.clr", base);
            f = fopen(path, "wb");
            if (f) {
                fwrite(groundTextures, 65536, 1, f);
                fclose(f);
            }
            sprintf(path, "data\\%s.nav", base);
            f = fopen(path, "wt");
            if (f) {
                fprintf(f, "%d\n", 0);
                fclose(f);
            }
            sprintf(path, "data\\%s.tex", base);
            f = fopen(path, "wt");
            if (f) {
                fprintf(f, "%d\n", 1);
                fprintf(f, "%s\n", "egypt32.raw");
                fclose(f);
            }
        } else {
            sprintf(path, "data\\%s.tnl", base);
            f = fopen(path, "wt");
            if (f) {
                fprintf(f, "%d\n", 5);
                for (i = 0; i < 5; i++) {
                    fprintf(f, "%d,%d,%d,%d,%d\n", 0x2000, 0x1000, 0x2000, 0x1000, 6);
                    fprintf(f, "%d,%d,%d\n", 0, 65536, 0);
                    fprintf(f, "%d,%d\n", 1024, 1024);
                    fprintf(f, "%d,%d\n", 0, 65536);
                    fprintf(f, "%d,%d\n", 1024, 1024);
                    fprintf(f, "%d\n", 65535);
                    fprintf(f, "%d\n", -1);
                    fprintf(f, "%d\n", 0);
                    fprintf(f, "%d\n", 0);
                    fprintf(f, "%d\n", 1);
                    for (j = 0; j < 6; j++)
                        fprintf(f, "%d\n", 0);
                    fprintf(f, "%d\n", 0);
                    fprintf(f, "%d\n", 65535);
                    fprintf(f, "%d\n", 0x6000);
                }
                fclose(f);
            }
            sprintf(path, "data\\%s.tex", base);
            f = fopen(path, "wt");
            if (f) {
                fprintf(f, "%d\n", 1);
                fprintf(f, "%s\n", "tunnel1.raw");
                fclose(f);
            }
        }
        sprintf(path, "data\\%s.qke", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.pup", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.ani", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.tdf", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.def", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.fog", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
        sprintf(path, "data\\%s.lte", base);
        f = fopen(path, "wt");
        if (f) {
            fprintf(f, "%d\n", 0);
            fclose(f);
        }
    }
}

/* The names of all textures, once: from the .PODs, then from the folder ART; sorted */
void buildTextureList(void)
{
    struct _finddata_t file;
    char name[80], s[80];
    int i, j, size;
    unsigned place;
    long find;

    if (textureListCount)
        return;
    textureListCount = 0;
    currentTexture = 0;
    place = 0;
    while (nextPodFile(name, "ART", "RAW", &place)) {
        size = fileSize("art", name);
        if (size == 4096 || size == 65536) {
            strcpy(textureList[textureListCount], name);
            if (!(textureListCount & 15)) {
                clearFrame();
                drawBox(68, 88, 252, 114, 0, shadesLight[6]);
                drawBox(70, 90, 250, 112, 0, shadesLight[6]);
                drawText("Please wait... Building texture list.", 75, 95);
                sprintf(s, "[%4d] %s", textureListCount, name);
                drawText(s, 75, 102);
                flipFrame();
                waitIdle();
            }
            textureListCount++;
        } else
            sprintf(s, "Bad file size.");
    }
    find = _findfirst("art\\*.raw", &file);
    if (find != -1) {
        do {
            strcpy(name, file.name);
            size = fileSize("art", name);
            if (size == 4096 || size == 65536) {
                strcpy(textureList[textureListCount], name);
                if (!(textureListCount & 15)) {
                    clearFrame();
                    drawBox(68, 88, 252, 114, 0, shadesLight[6]);
                    drawBox(70, 90, 250, 112, 0, shadesLight[6]);
                    drawText("Please wait... Building texture list.", 75, 95);
                    sprintf(s, "[%4d] %s", textureListCount, name);
                    drawText(s, 75, 102);
                    flipFrame();
                    waitIdle();
                }
                textureListCount++;
            }
        } while (!_findnext(find, &file));
    }
    _findclose(find);
    for (i = 0; i < textureListCount - 1; i++)
        for (j = i + 1; j < textureListCount; j++)
            if (strcmp(textureList[i], textureList[j]) > 0) {
                strcpy(s, textureList[i]);
                strcpy(textureList[i], textureList[j]);
                strcpy(textureList[j], s);
            }
}

/* The texture to be placed and its name, in the corner or, after W, over all; [ and ] take another, with Shift the tenth */
void drawCurrentTexture(void)
{
    int oldScaleX = scaleX, oldScaleY = scaleY, oldCenterX = centerX, oldCenterY = centerY, oldZoom = zoom;
    char s[40];
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC corner;

    if (!bigTexture) {
        scaleX = screenWidth / 8 - 1 << 16;
        scaleY = 1 - screenHeight / 8 << 16;
        centerX = screenWidth - screenWidth / 8 << 16;
        centerY = screenHeight - screenHeight / 8 << 16;
    }
    if (keys[17]) {                     /* W */
        keys[17] = 0;
        bigTexture = 1 - bigTexture;
    }
    zoom = 0x8000;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    setCameraMatrix(0, 0, 0);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    eyeX = 0;
    eyeY = 0;
    eyeZ = -65536;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace((int *)&camera);
    corner.x = 0x8000;
    corner.y = -0x8000;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -corner.x;
    worldToView(3, &corner);
    vertices[0].texture[0] = 0xff0000;
    vertices[0].texture[1] = 0xff0000;
    vertices[1].texture[0] = 65536;
    vertices[1].texture[1] = 0xff0000;
    vertices[2].texture[0] = 65536;
    vertices[2].texture[1] = 65536;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 65536;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    texture.id = 0;
    strcpy(texture.name, textureList[currentTexture]);
    setTex((int *)&texture);
    litFace((int *)&face);
    sprintf(s, "%s", texture.name);
    drawText(s, screenWidth - screenWidth / 4, screenHeight - 7);
    if (keys[27]) {
        keys[27] = 0;
        currentTexture += keys[42] * 9 + 1;
        if (currentTexture >= textureListCount)
            currentTexture = 0;
    }
    if (keys[26]) {
        keys[26] = 0;
        currentTexture -= keys[42] * 9 + 1;
        if (currentTexture < 0)
            currentTexture = textureListCount - 1;
    }
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
}

/* The current texture's number in the level's own list, where it is added if it's new */
int addTexture(void)
{
    GROUNDTEXTURE *textures;
    int *count, i;

    if (levelKind != 1) {
        textures = groundTextureTable;
        count = &groundTextureCount;
    } else {
        textures = tunnelTextureList;
        count = &tunnelTextureCount;
    }
    if (*count >= 256) {
        clearFrame();
        waitNoKey();
        drawText("Too many textures! Please see Mark!", 0, 0);
        getKey();
        return 0;
    }
    for (i = 0; i < *count; i++)
        if (!strcmp(textureList[currentTexture], textures[i].name))
            return i;
    strcpy(textures[*count].name, textureList[currentTexture]);
    textures[*count].changed = 0;
    return (*count)++;
}

/* Makes the texture of this name the current one */
void findListTexture(char *name)
{
    int i, found;

    for (i = 0; i < strlen(name); i++)
        name[i] = toupper(name[i]);
    found = -1;
    for (i = 0; i < textureListCount; i++)
        if (!strcmp(name, textureList[i])) {
            found = i;
            break;
        }
    if (found == -1)
        error("Invalid texture index (texture not found.)");
    currentTexture = found;
}

void removeUnusedTunnelTextures(void)
{
    int i, j, k, used;

    for (i = 0; i < tunnelTextureCount; i++) {
        used = 0;
        for (j = 0; j < tunnelLength; j++) {
            for (k = 0; k < tunnelSections[j].sideCount; k++)
                if (tunnelSections[j].textures[k] == i)
                    used++;
            if (tunnelSections[j].obstacle && tunnelSections[j].obstacleTexture == i)
                used++;
        }
        if (!used) {
            for (j = 0; j < tunnelLength; j++) {
                for (k = 0; k < tunnelSections[j].sideCount; k++)
                    if (tunnelSections[j].textures[k] > i)
                        tunnelSections[j].textures[k]--;
                if (tunnelSections[j].obstacle && tunnelSections[j].obstacleTexture > i)
                    tunnelSections[j].obstacleTexture--;
            }
            for (j = i; j < tunnelTextureCount - 1; j++)
                tunnelTextureList[j] = tunnelTextureList[j + 1];
            tunnelTextureCount--;
            i--;
        }
    }
}

void removeUnusedGroundTextures(void)
{
    int i, j, used;

    for (i = 0; i < groundTextureCount; i++) {
        used = 0;
        for (j = 0; j < 65536; j++)
            if (groundTextures[j] == i)
                used++;
        if (!used) {
            for (j = 0; j < 65536; j++)
                if (groundTextures[j] > i)
                    groundTextures[j]--;
            for (j = i; j < groundTextureCount - 1; j++)
                groundTextureTable[j] = groundTextureTable[j + 1];
            groundTextureCount--;
            i--;
        }
    }
}

void markRoutePoint(int x, int z)
{
    routeMap[z & 255][x & 255] = -1;
}

void markRouteLine(int x1, int z1, int x2, int z2)
{
    float x, z, stepX, stepZ;
    int i;

    x = x1;
    z = z1;
    stepX = (x2 - x1 << 24 >> 24) * 0.01;
    stepZ = (z2 - z1 << 24 >> 24) * 0.01;
    for (i = 0; i < 100; i++) {
        markRoutePoint(x, z);
        x += stepX;
        z += stepZ;
    }
}

void markRoute(void)
{
    int i, j, x1, z1, x2, z2;

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++)
            routeMap[i][j] = 0;
    if (goalCount) {
        if (goals[0].kind != GOAL_START) {
            x2 = computeGridX(goals[0].at.x);
            z2 = computeGridZ(goals[0].at.z);
            markRouteLine(0, 0, x2, z2);
        }
        for (i = 0; i < goalCount - 1; i++) {
            x1 = computeGridX(goals[i].at.x);
            z1 = computeGridZ(goals[i].at.z);
            x2 = computeGridX(goals[i + 1].at.x);
            z2 = computeGridZ(goals[i + 1].at.z);
            markRouteLine(x1, z1, x2, z2);
        }
    }
}

/* The ground as a picture, with the way that the navigation points take */
void saveFlightPath(void)
{
    char name[80];
    FILE *f;
    int i, j, c;

    clearFrame();
    getString(name, 60, 0, 0, "Enter Flight Path Filename to save: ");
    if (strlen(name)) {
        f = fopen(name, "wb");
        if (!f)
            error("Unable to create file!");
        for (i = 255; i >= 0; i--)
            for (j = 0; j < 256; j++) {
                c = groundHeights[i * 256 + j] ^ routeMap[i][j];
                putc(c, f);
            }
        fclose(f);
    }
}

BOOL CALLBACK addEnemyDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(dialog, 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        }
    }
    return FALSE;
}

/* Gives the chosen template's number, from 1 on; 0: cancelled */
BOOL CALLBACK selectEnemyTemplateDialog(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    HWND listBox = GetDlgItem(dialog, LIST);
    int i;

    switch (message) {
    case WM_INITDIALOG:
        centerDialog(dialog);
        for (i = 0; i < 5; i++)
            SendMessage(listBox, LB_ADDSTRING, 0, (LPARAM)enemyTemplateNames[i]);
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK:
            EndDialog(dialog, SendMessage(listBox, LB_GETCURSEL, 0, 0) + 1);
            return TRUE;
        case IDCANCEL:
            EndDialog(dialog, 0);
            return TRUE;
        }
    }
    return FALSE;
}

/* There are no enemies yet: add one? */
int askAddEnemy(void)
{
    return DialogBox(instance, MAKEINTRESOURCE(181), window, addEnemyDialog);
}

/* A new kind of enemy, from a template; gives its number, or the one before if it was cancelled */
int addEnemyDefinition(int before)
{
    int template;

    template = DialogBox(instance, MAKEINTRESOURCE(176), window, selectEnemyTemplateDialog);
    if (template) {
        currentEnemyType = enemyTypeCount;
        enemyTypeCount++;
        memset(&enemyTypes[currentEnemyType], 0, sizeof(ENEMYTYPE));
        enemyTypes[currentEnemyType].hitRadius = 65536;
        sprintf(enemyTypes[currentEnemyType].description, "Empty Description");
        switch (template) {
        default:
            enemyTypes[currentEnemyType].complexModel = loadModel("cube.bin");
            sprintf(enemyTypes[currentEnemyType].complexName, "cube.bin");
            enemyTypes[currentEnemyType].simpleModel = loadModel("cube.bin");
            sprintf(enemyTypes[currentEnemyType].simpleName, "cube.bin");
            break;
        case 1:
            enemyTypes[currentEnemyType].complexModel = loadModel("fogshp.bin");
            sprintf(enemyTypes[currentEnemyType].complexName, "fogshp.bin");
            enemyTypes[currentEnemyType].simpleModel = loadModel("cube.bin");
            sprintf(enemyTypes[currentEnemyType].simpleName, "cube.bin");
            enemyTypes[currentEnemyType].logic = 7;
            enemyTypes[currentEnemyType].hitRadius = 243125;
            enemyTypes[currentEnemyType].thrustSpeed = 1200000;
            enemyTypes[currentEnemyType].rotationSpeed = 100000;
            enemyTypes[currentEnemyType].fireSpeed = 65536;
            enemyTypes[currentEnemyType].fireStrength = 4096;
            enemyTypes[currentEnemyType].weaponType = 5;
            enemyTypes[currentEnemyType].randomGenerate = 1;
            enemyTypes[currentEnemyType].powerUpChance = 10;
            enemyTypes[currentEnemyType].powerUpType = 10;
            enemyTypes[currentEnemyType].attackDistance = 32;
            enemyTypes[currentEnemyType].retreatDistance = 24;
            enemyTypes[currentEnemyType].fireSpread = 2;
            enemyTypes[currentEnemyType].fireVelocity = 2000000;
            break;
        case 2:
            enemyTypes[currentEnemyType].complexModel = loadModel("wbunker.bin");
            sprintf(enemyTypes[currentEnemyType].complexName, "wbunker.bin");
            enemyTypes[currentEnemyType].simpleModel = loadModel("wbnkruin.bin");
            sprintf(enemyTypes[currentEnemyType].simpleName, "wbnkruin.bin");
            enemyTypes[currentEnemyType].logic = 9;
            enemyTypes[currentEnemyType].hitRadius = 499044;
            enemyTypes[currentEnemyType].powerUpChance = 100;
            enemyTypes[currentEnemyType].powerUpType = 6;
            break;
        case 3:
            enemyTypes[currentEnemyType].complexModel = loadModel("raygun.bin");
            sprintf(enemyTypes[currentEnemyType].complexName, "raygun.bin");
            enemyTypes[currentEnemyType].simpleModel = loadModel("cube.bin");
            sprintf(enemyTypes[currentEnemyType].simpleName, "cube.bin");
            enemyTypes[currentEnemyType].logic = 1;
            enemyTypes[currentEnemyType].hitRadius = 525227;
            enemyTypes[currentEnemyType].rotationSpeed = 65536;
            enemyTypes[currentEnemyType].fireSpeed = 32768;
            enemyTypes[currentEnemyType].fireStrength = 8192;
            enemyTypes[currentEnemyType].weaponType = 5;
            enemyTypes[currentEnemyType].powerUpChance = 4;
            enemyTypes[currentEnemyType].powerUpType = 0;
            enemyTypes[currentEnemyType].attackDistance = 32;
            enemyTypes[currentEnemyType].retreatDistance = 16;
            enemyTypes[currentEnemyType].fireSpread = 0;
            enemyTypes[currentEnemyType].fireVelocity = 1500000;
            break;
        case 4:
            enemyTypes[currentEnemyType].complexModel = loadModel("ventmod2.bin");
            sprintf(enemyTypes[currentEnemyType].complexName, "ventmod2.bin");
            enemyTypes[currentEnemyType].simpleModel = loadModel("cube.bin");
            sprintf(enemyTypes[currentEnemyType].simpleName, "cube.bin");
            enemyTypes[currentEnemyType].logic = 0;
            enemyTypes[currentEnemyType].hitRadius = 2450360;
            break;
        }
        return enemyTypeCount - 1;
    }
    return before;
}

/* The kinds of enemies: all that a .DEF file has of one, on one page; letters change it */
void enemyEditor(void)
{
    char s[160];
    char *yesNo[2] = { "No", "Yes" };
    int i, n, now, time, key;
    FILE *f;
    ENEMYTYPE *type;
    HMENU newMenu;

    briefing = 1;
    toolMenu = 6;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(ENEMY_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    currentEnemyType = 0;
    time = getTime();
    if (!enemyTypeCount) {
        if (askAddEnemy())
            currentEnemyType = addEnemyDefinition(currentEnemyType);
        if (!enemyTypeCount) {
            briefing = 0;
            toolMenu = 0;
            newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
            SetMenu(window, newMenu);
            DestroyMenu(menu);
            menu = newMenu;
            return;
        }
    }
    do {
        waitIdle();
        clearFrame();
        initKeyBuffer();
        type = &enemyTypes[currentEnemyType];
        sprintf(s, "B. Hit radius : %d", type->hitRadius);
        drawText(s, 0, 0);
        sprintf(s, "C. Ground position from centroid : %d,%d,%d", type->groundX, type->groundY, type->groundZ);
        drawText(s, 0, 7);
        sprintf(s, "D. Complex model file : %s", type->complexName);
        drawText(s, 0, 14);
        sprintf(s, "E. Simple model file : %s", type->simpleName);
        drawText(s, 0, 21);
        sprintf(s, "F. Logic : %d (%s)", type->logic, logicNames[type->logic]);
        drawText(s, 0, 28);
        sprintf(s, "G. Thrust Speed : %d", type->thrustSpeed);
        drawText(s, 0, 35);
        sprintf(s, "H. Rotation Speed : %d", type->rotationSpeed);
        drawText(s, 0, 42);
        sprintf(s, "J. Fire Speed : %d", type->fireSpeed);
        drawText(s, 0, 49);
        sprintf(s, "K. Fire Strength : %d", type->fireStrength);
        drawText(s, 0, 56);
        sprintf(s, "L. Weapon Type : %s", weaponNames[type->weaponType]);
        drawText(s, 0, 63);
        sprintf(s, "M. Show on briefing : %s", yesNo[type->showOnBriefing]);
        drawText(s, 0, 70);
        sprintf(s, "R. Random generate : %s", yesNo[type->randomGenerate]);
        drawText(s, 0, 77);
        sprintf(s, "O. Powerup prob (0-100) : %d", type->powerUpChance);
        drawText(s, 0, 84);
        if (type->powerUpType == -1)
            sprintf(s, "P. Powerup type : Random");
        else
            sprintf(s, "P. Powerup type : %s", powerUpNames[type->powerUpType]);
        drawText(s, 0, 91);
        sprintf(s, "Q. Description : %s", type->description);
        drawText(s, 0, 98);
        sprintf(s, "S. Attack distance : %d", type->attackDistance);
        drawText(s, 0, 105);
        sprintf(s, "T. Retreat distance : %d", type->retreatDistance);
        drawText(s, 0, 112);
        sprintf(s, "U. Am I the Boss? : %s", yesNo[type->isBoss]);
        drawText(s, 0, 119);
        sprintf(s, "V. Fire spread : %s", fireSpreadNames[type->fireSpread]);
        drawText(s, 0, 126);
        if (type->secondWeapon)
            sprintf(s, "W. Secondary weapon : %s", weaponNames[type->secondWeapon]);
        else
            sprintf(s, "W. Secondary weapon : NONE");
        drawText(s, 0, 133);
        sprintf(s, "X. Secondary weapon dist : %d", type->secondWeaponDistance);
        drawText(s, 0, 140);
        sprintf(s, "Y. Fire velocity : %d", type->fireVelocity);
        drawText(s, 0, 147);
        sprintf(s, "Z. Boss Fire F/X : %s", type->fireSound);
        drawText(s, 0, 154);
        sprintf(s, "0. Boss Yell F/X : %s", type->yellSound);
        drawText(s, 0, 161);
        drawEnemyPreview();
        n = 0;
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == currentEnemyType)
                n++;
        sprintf(s, "Number in database : %d", n);
        drawText(s, 0, 168);
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        if (keys[48]) {                 /* B */
            keys[48] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new radius: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n > 0)
                    enemyTypes[currentEnemyType].hitRadius = n;
            }
        }
        if (keys[46]) {                 /* C */
            keys[46] = 0;
            clearFrame();
            getString(s, 40, 0, 0, "Enter new centroid: ");
            if (strlen(s))
                sscanf(s, "%d,%d,%d", &type->groundX, &type->groundY, &type->groundZ);
        }
        if (keys[33]) {                 /* F */
            keys[33] = 0;
            n = enemyTypes[currentEnemyType].logic + 1;
            if (n >= 43)
                n = 0;
            enemyTypes[currentEnemyType].logic = n;
        }
        switch (toolCommand) {
        case 100:
            currentEnemyType = addEnemyDefinition(currentEnemyType);
            break;
        case 101:
            currentEnemyType++;
            if (currentEnemyType >= enemyTypeCount)
                currentEnemyType = 0;
            break;
        case 102:
            currentEnemyType--;
            if (currentEnemyType < 0)
                currentEnemyType = enemyTypeCount - 1;
            break;
        case 103:
            keys[32] = 1;
            break;
        case 104:
            keys[18] = 1;
            break;
        }
        toolCommand = 0;
        if (keys[32]) {                 /* D */
            keys[32] = 0;
            if (selectModel() && strlen(selectedModel)) {
                f = openFile("models", selectedModel, "rb");
                if (!f) {
                    waitNoKey();
                    drawText("ERROR! File not found!", 0, 7);
                    flipFrame();
                    getKey();
                    waitNoKey();
                } else {
                    strcpy(enemyTypes[currentEnemyType].complexName, selectedModel);
                    enemyTypes[currentEnemyType].complexModel = loadEnemyModel(selectedModel);
                    computeEnemySizes();
                    fclose(f);
                }
            }
        }
        if (keys[18]) {                 /* E */
            keys[18] = 0;
            if (selectModel() && strlen(selectedModel)) {
                f = openFile("models", selectedModel, "rb");
                if (!f) {
                    waitNoKey();
                    drawText("ERROR! File not found!", 0, 7);
                    flipFrame();
                    getKey();
                    waitNoKey();
                } else {
                    strcpy(enemyTypes[currentEnemyType].simpleName, selectedModel);
                    enemyTypes[currentEnemyType].simpleModel = loadEnemyModel(selectedModel);
                    computeEnemySizes();
                    fclose(f);
                }
            }
        }
        if (keys[49]) {                 /* N */
            keys[49] = 0;
            clearFrame();
            getString(s, 1, 0, 0, "Create new enemy (Y/N)? ");
            if (toupper(s[0]) == 'Y') {
                currentEnemyType = enemyTypeCount;
                enemyTypeCount++;
                enemyTypes[currentEnemyType].unused1c = 0;
                enemyTypes[currentEnemyType].groundX = 0;
                enemyTypes[currentEnemyType].groundY = 0;
                enemyTypes[currentEnemyType].groundZ = 0;
                enemyTypes[currentEnemyType].hitRadius = 65536;
                enemyTypes[currentEnemyType].logic = 0;
                sprintf(enemyTypes[currentEnemyType].description, "Data not available");
                enemyTypes[currentEnemyType].complexModel = loadModel("cube.bin");
                sprintf(enemyTypes[currentEnemyType].complexName, "cube.bin");
                enemyTypes[currentEnemyType].simpleModel = loadModel("cube.bin");
                sprintf(enemyTypes[currentEnemyType].simpleName, "cube.bin");
            }
        }
        if (keys[34]) {                 /* G */
            keys[34] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new thrust speed: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n > 0)
                    enemyTypes[currentEnemyType].thrustSpeed = n;
            }
        }
        if (keys[35]) {                 /* H */
            keys[35] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new rotation speed: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n > 0)
                    enemyTypes[currentEnemyType].rotationSpeed = n;
            }
        }
        if (keys[36]) {                 /* J */
            keys[36] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new fire speed: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n > 0)
                    enemyTypes[currentEnemyType].fireSpeed = n;
            }
        }
        if (keys[37]) {                 /* K */
            keys[37] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new fire strength: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n > 0)
                    enemyTypes[currentEnemyType].fireStrength = n;
            }
        }
        if (keys[38]) {                 /* L */
            keys[38] = 0;
            n = enemyTypes[currentEnemyType].weaponType + 1;
            if (n > 18)
                n = 0;
            enemyTypes[currentEnemyType].weaponType = n;
        }
        key = -1;
        if (keyPressed())
            key = toupper((char)getKey());
        switch (key) {
        case 'M':
            type->showOnBriefing = 1 - type->showOnBriefing;
            break;
        case 'O':
            clearFrame();
            getString(s, 10, 0, 0, "Powerup probability: ");
            if (strlen(s)) {
                n = atoi(s);
                if (n >= 0 && n <= 100)
                    type->powerUpChance = n;
            }
            break;
        case 'P':
            type->powerUpType++;
            if (type->powerUpType >= 12)
                type->powerUpType = -1;
            break;
        case 'Q':
            clearFrame();
            getString(s, 158, 0, 0, "Description: ");
            if (strlen(s))
                strcpy(type->description, s);
            break;
        case 'R':
            type->randomGenerate = 1 - type->randomGenerate;
            break;
        case 'S':
            clearFrame();
            getString(s, 10, 0, 0, "New attack distance: ");
            if (strlen(s))
                type->attackDistance = atoi(s);
            break;
        case 'T':
            clearFrame();
            getString(s, 10, 0, 0, "New retreat distance: ");
            if (strlen(s))
                type->retreatDistance = atoi(s);
            break;
        case 'U':
            type->isBoss = 1 - type->isBoss;
            break;
        case 'V':
            type->fireSpread++;
            if (type->fireSpread >= 3)
                type->fireSpread = 0;
            break;
        case 'W':
            type->secondWeapon++;
            if (type->secondWeapon > 18)
                type->secondWeapon = 0;
            break;
        case 'X':
            clearFrame();
            getString(s, 10, 0, 0, "Enter secondary weapon distance: ");
            if (strlen(s))
                type->secondWeaponDistance = atoi(s);
            break;
        case 'Y':
            clearFrame();
            getString(s, 10, 0, 0, "Enter in fire velocity: ");
            if (strlen(s))
                type->fireVelocity = atoi(s);
            break;
        case 'Z':
            clearFrame();
            getString(type->fireSound, 20, 0, 0, ".WAV file for fire sound, enter for none: ");
            break;
        case '0':
            clearFrame();
            getString(type->yellSound, 20, 0, 0, ".WAV file for yell, enter for none: ");
            break;
        }
        if (keys[1]) {
            n = askSaveChanges();
            if (n == 1)
                saveEnemy(currentLevel.files[6]);
            keys[1] = n != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
    toolMenu = 0;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
}

/* The current kind of enemy, turning, in the corner below on the right, with its middle and its high corner */
void drawEnemyPreview(void)
{
    int oldScaleX = scaleX, oldScaleY = scaleY, oldCenterX = centerX, oldCenterY = centerY, oldZoom = zoom;
    int width, height, x, y, left, top, right, bottom;
    char s[40];
    CAMERA camera;

    width = screenWidth / 8;
    scaleX = width - 1 << 16;
    height = screenHeight / 8;
    scaleY = 1 - height << 16;
    x = screenWidth - width;
    y = screenHeight - height;
    centerX = x << 16;
    centerY = y << 16;
    right = x + width - 1;
    bottom = y + height - 1;
    left = x - width;
    top = y - height;
    zoom = 65536;
    penColor = 16;
    drawLine(left, top, right, top);
    drawLine(left, bottom, right, bottom);
    drawLine(left, top, left, bottom);
    drawLine(right, top, right, bottom);
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    setCameraMatrix(0, 0, 0);
    eyeX = 0;
    eyeY = 0;
    eyeZ = -enemyTypes[currentEnemyType].hitRadius;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace((int *)&camera);
    pushTurnedMatrix(previewPitch, 0, previewHeading, 0, 0, 0);
    drawModel(enemyTypes[currentEnemyType].complexModel);
    popMatrix();
    sprintf(s, "Enemy type : %d", currentEnemyType);
    drawText(s, left, top - 7);
    sprintf(s, "xc : %d", enemyTypes[currentEnemyType].middle.x);
    drawText(s, left, top - 35);
    sprintf(s, "yc : %d", enemyTypes[currentEnemyType].middle.y);
    drawText(s, left, top - 28);
    sprintf(s, "zc : %d", enemyTypes[currentEnemyType].middle.z);
    drawText(s, left, top - 21);
    sprintf(s, "xm : %d", enemyTypes[currentEnemyType].high.x);
    drawText(s, left, top - 63);
    sprintf(s, "ym : %d", enemyTypes[currentEnemyType].high.y);
    drawText(s, left, top - 56);
    sprintf(s, "zm : %d", enemyTypes[currentEnemyType].high.z);
    drawText(s, left, top - 49);
    previewPitch += frameTime / 8;
    previewHeading += frameTime / 4;
    if (keys[27]) {                     /* ] */
        keys[27] = 0;
        currentEnemyType++;
        if (currentEnemyType >= enemyTypeCount)
            currentEnemyType = 0;
    }
    if (keys[26]) {                     /* [ */
        keys[26] = 0;
        currentEnemyType--;
        if (currentEnemyType < 0)
            currentEnemyType = enemyTypeCount - 1;
    }
    sprintf(s, "Enemy count : %d of %d", enemyCount, 500);
    drawText(s, 0, screenHeight - 7);
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
}

/* Puts the ship at a navigation point, or at a square; gives the point's number, else -1 */
int askJumpToNav(void)
{
    char s[80], line[80];
    int i, n, x, z;

    clearFrame();
    drawText("Current Mission : ", 0, 0);
    for (i = 0; i < goalCount; i++) {
        switch (goals[i].kind) {
        case GOAL_TARGET:
            sprintf(line, "Strike %d target(s)", goals[i].goal.count);
            break;
        case GOAL_TUNNEL:
            sprintf(line, "Tunnel entrance : %s", (char *)&goals[i].goal);
            break;
        case GOAL_CHECKPOINT:
            sprintf(line, "Check point");
            break;
        case GOAL_JUMP_ZONE:
            sprintf(line, "Jump zone");
            break;
        case GOAL_EXIT:
            sprintf(line, "Tunnel exit");
            break;
        case GOAL_BOSS:
            sprintf(line, "Boss");
            break;
        case GOAL_START:
            sprintf(line, "Start");
            break;
        }
        sprintf(s, "Nav %d : Sector %d,%d : %s", i + 1, computeGridX(goals[i].at.x), computeGridZ(goals[i].at.z), line);
        drawText(s, 0, 14 + i * 7);
    }
    getString(line, 3, 0, 126, "Enter nav point to jump to ('G' to specify coords)");
    if (toupper(line[0]) == 'G') {
        clearFrame();
        getString(line, 20, 0, 0, "Enter in coordinate pair (x,z): ");
        if (!strlen(line))
            return -1;
        sscanf(line, "%d,%d", &x, &z);
        ship.at.x = x << 24 >> 4;
        ship.at.z = z << 24 >> 4;
        return -1;
    }
    if (strlen(line)) {
        n = atoi(line) - 1;
        if (n >= 0 && n < goalCount) {
            ship.at.x = goals[n].at.x;
            ship.at.z = goals[n].at.z;
            ship.at.y = groundHeight(ship.at.z, ship.at.x);
            return n;
        }
        return -1;
    }
    return -1;
}

/* Where the ship's place is seen from: above, behind or far behind. The height is taken at x - z's distance, not at x */
void setEditView(void)
{
    if (keys[59]) {                     /* F1 */
        keys[59] = 0;
        editView++;
        if (editView > 2)
            editView = 0;
    }
    if (editView == 0) {
        ship.pitch = 0x4000;
        ship.bank = 0;
        ship.heading = 0;
        ship.at.y = groundHeight(ship.at.z, ship.at.x) + skyHeight / 2;
        editX = 0;
        editY = 0;
        editZ = 0;
    } else if (editView == 1) {
        ship.pitch = 0x2000;
        ship.bank = 0;
        editX = fixMul(0x80000, -sine(-ship.heading));
        editY = -0x80000;
        editZ = fixMul(0x80000, cosine(-ship.heading));
        ship.at.y = groundHeight(ship.at.z - editZ, ship.at.x - editZ) + 0x80000;
    } else if (editView == 2) {
        ship.pitch = 0x2000;
        ship.bank = 0;
        editX = fixMul(0x200000, -sine(-ship.heading));
        editY = -0x200000;
        editZ = fixMul(0x200000, cosine(-ship.heading));
        ship.at.y = groundHeight(ship.at.z - editZ, ship.at.x - editZ) + 0x200000;
    }
}

/* Flies about; the space bar places the current kind of enemy at the ship's place */
void placeEnemies(void)
{
    int i, x, y, z, now, time, answer, turn = 0;
    char s[80];
    NODE node;
    CAMERA camera;
    HMENU newMenu;
    ENEMYTYPE *type;

    briefing = 1;
    toolMenu = 6;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(179));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    if (levelKind != 1) {
        ship.at.x = 0;
        ship.at.y = skyHeight - 4096;
        ship.at.z = 0;
    } else {
        ship.at.x = 0;
        ship.at.y = 0;
        ship.at.z = 0;
        for (i = 0; i < tunnelSections[0].sideCount; i++) {
            ship.at.x += tunnelSections[0].corners[i].x << 8;
            ship.at.y += tunnelSections[0].corners[i].y << 8;
        }
        ship.at.x = ship.at.x / tunnelSections[0].sideCount + (tunnelSections[0].x << 8);
        ship.at.y = ship.at.y / tunnelSections[0].sideCount + (tunnelSections[0].y << 8);
    }
    currentEnemyType = 0;
    time = getTime();
    do {
        waitIdle();
        viewB = -65535;
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewC = 0;
        if (levelKind != 1)
            setEditView();
        else {
            ship.pitch = 0;
            ship.bank = 0;
            ship.heading = 0;
            editX = 0;
            editY = 0;
            editZ = enemyTypes[currentEnemyType].hitRadius * 4;
        }
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        x = computeGridX(ship.at.x);
        z = computeGridZ(ship.at.z);
        sprintf(s, "XP : %d, ZP : %d", x, z);
        drawText(s, 0, screenHeight - 21);
        camera.at.x = ship.at.x;
        camera.at.z = ship.at.z;
        if (levelKind != 1)
            camera.at.y = groundHeight(camera.at.z, camera.at.x);
        else
            camera.at.y = ship.at.y;
        setPlace((int *)&camera);
        node.pitch = 0;
        node.bank = 0;
        if (levelKind != 1)
            node.heading = ship.heading;
        else
            node.heading = turn;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        node.model = (int)enemyTypes[currentEnemyType].complexModel - (int)&node;
        subModel((int *)&node);
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        drawEnemyPreview();
        sprintf(s, "X: %d Y: %d Z: %d A: %d", ship.at.x, ship.at.y, ship.at.z, groundHeight(ship.at.z, ship.at.x));
        drawText(s, 0, 0);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, screenWidth - 90, 0);
        type = &enemyTypes[currentEnemyType];
        if (type->powerUpChance) {
            if (type->powerUpType == -1)
                sprintf(s, "PowerUp : Random");
            else
                sprintf(s, "PowerUp : %s", powerUpNames[type->powerUpType]);
            drawText(s, 0, 7);
        }
        flipFrame();
        now = getTime();
        shipFlies = 0;
        frameTime = (now - time) / 18;
        time = now;
        gameTime += frameTime;
        processPlayerShip();
        switch (toolCommand) {
        case 101:
            currentEnemyType++;
            if (currentEnemyType >= enemyTypeCount)
                currentEnemyType = 0;
            break;
        case 102:
            currentEnemyType--;
            if (currentEnemyType < 0)
                currentEnemyType = enemyTypeCount - 1;
            break;
        }
        toolCommand = 0;
        if (keys[57]) {                 /* space */
            keys[57] = 0;
            x = ship.at.x;
            z = ship.at.z;
            if (levelKind != 1)
                y = groundHeight(z, x);
            else
                y = ship.at.y;
            x = x << 4 >> 4;
            y = y << 4 >> 4;
            z = z << 4 >> 4;
            enemies[enemyCount].at.x = x;
            enemies[enemyCount].at.y = y;
            enemies[enemyCount].at.z = z;
            enemies[enemyCount].pitch = 0;
            enemies[enemyCount].bank = 0;
            if (levelKind != 1)
                enemies[enemyCount].heading = ship.heading;
            else
                enemies[enemyCount].heading = turn;
            enemies[enemyCount].health = newEnemyHealth;
            enemies[enemyCount].type = currentEnemyType;
            enemies[enemyCount].showComplex = 1;
            enemyCount++;
            saveEnemy("temp.mr");
            loadEnemy("temp.mr");
        }
        if (keys[34]) {                 /* G */
            keys[34] = 0;
            askJumpToNav();
        }
        if (keys[79])                   /* End */
            turn -= fixMul(0x4000, frameTime);
        if (keys[81])                   /* Page Down */
            turn += fixMul(0x4000, frameTime);
        if (keys[60]) {                 /* F2 */
            keys[60] = 0;
            turn = 0;
        }
        if (keys[1]) {
            answer = askSaveChanges();
            if (answer == 1)
                saveEnemy(currentLevel.files[6]);
            keys[1] = answer != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
    toolMenu = 0;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
}

/* The editor's main loop: the menu's commands and the keys start the tools until the level is closed.
   A digit starts a tool, a letter changes something that the .LVL file says */
void editLevel(void)
{
    char s[80], *fileName, *setting;
    FILE *f;
    int key;

    difficulty = 1;
    toolCommand = 0;
    closeLevel = 0;
    buildTextureList();
    setWindowSize(0, 0, screenWidth, screenHeight);
    waitNoKey();
    clearFrame();
    if (strlen(openFileName)) {
        fileName = strrchr(openFileName, '\\');
        if (!fileName)
            fileName = openFileName;
        else
            fileName++;
        strcpy(listedLevel, fileName);
    } else
        getString(listedLevel, 39, 0, 0, "Enter level name to edit: ");
    if (strlen(listedLevel)) {
        if (!strchr(listedLevel, '.'))
            sprintf(listedLevel + strlen(listedLevel), ".lvl");
        f = openFile("levels", listedLevel, "rt");
        if (f) {
            fclose(f);
            briefing = 1;
            loadLevel(listedLevel);
            briefing = 0;
            do {
                setting = 0;
                waitIdle();
                editX = 0;
                editY = 0;
                editZ = 0;
                markRoute();
                clearFrame();
                drawBox(2, 2, 317, 197, 0, shadesLight[6]);
                sprintf(s, "Fury3 Level Editor");
                drawText(s, screenWidth / 2 - strlen(s) * 6 / 2, 7);
                sprintf(s, "Currently editing: %s", listedLevel);
                drawText(s, 12, 35);
                sprintf(s, "Select an edit function from the Tools menu, or press the ESC key");
                drawText(s, 12, 49);
                sprintf(s, "to close and save changes to the current level.");
                drawText(s, 12, 56);
                flipFrame();
                switch (toolCommand) {
                case 1:
                    key = '4';
                    break;
                case 2:
                    key = '3';
                    break;
                case 4:
                    key = 'R';
                    break;
                case 5:
                    key = '5';
                    break;
                case 6:
                    key = '2';
                    break;
                case 7:
                    key = '1';
                    break;
                case 8:
                    key = '8';
                    break;
                case 9:
                    key = '9';
                    break;
                case 10:
                    key = '6';
                    break;
                case 11:
                    key = '7';
                    break;
                }
                toolCommand = 0;
                switch (key) {
                case '0':
                    menuChoice = 4;
                    textureAnimEditor();
                    menuChoice = 3;
                    break;
                case '1':
                    menuChoice = 4;
                    placeEnemies();
                    menuChoice = 3;
                    break;
                case '2':
                    menuChoice = 4;
                    enemyEditor();
                    menuChoice = 3;
                    break;
                case '3':
                    if (levelKind == 4) {
                        menuChoice = 4;
                        texturePlacementEditor();
                        menuChoice = 3;
                    }
                    break;
                case '4':
                    if (levelKind == 4) {
                        menuChoice = 4;
                        groundAltitudeEditor();
                        menuChoice = 3;
                    }
                    break;
                case '5':
                    if (levelKind == 1) {
                        menuChoice = 4;
                        tunnelSegmentEditor();
                        menuChoice = 3;
                    }
                    break;
                case '6':
                    menuChoice = 4;
                    placePowerUps();
                    menuChoice = 3;
                    break;
                case '7':
                    if (levelKind != 1) {
                        menuChoice = 4;
                        navEditor();
                        menuChoice = 3;
                    }
                    break;
                case '8':
                    menuChoice = 4;
                    editEnemies(1);
                    menuChoice = 3;
                    break;
                case '9':
                    menuChoice = 4;
                    editPowerUps();
                    menuChoice = 3;
                    break;
                case 'A':
                    setting = currentLevel.briefingFile;
                    break;
                case 'B':
                    setting = currentLevel.files[0];
                    break;
                case 'C':
                    setting = currentLevel.files[1];
                    break;
                case 'D':
                    setting = currentLevel.files[2];
                    break;
                case 'E':
                    if (levelKind != 1)
                        setting = currentLevel.files[3];
                    break;
                case 'F':
                    if (levelKind != 1)
                        setting = currentLevel.files[4];
                    break;
                case 'G':
                    if (levelKind != 1)
                        setting = currentLevel.files[5];
                    break;
                case 'H':
                    setting = currentLevel.files[6];
                    break;
                case 'I':
                    if (levelKind != 1)
                        setting = currentLevel.files[7];
                    break;
                case 'J':
                    setting = currentLevel.files[8];
                    break;
                case 'K':
                    if (levelKind != 1) {
                        clearFrame();
                        getString(s, 5, 0, 0, "Enter new fog color: ");
                        if (strlen(s))
                            currentLevel.fogColor = atoi(s);
                    }
                    break;
                case 'M':
                    setting = currentLevel.files[11];
                    break;
                case 'N':
                    setting = currentLevel.files[13];
                    break;
                case 'O':
                    clearFrame();
                    getString(s, 5, 0, 0, "Enter new ambient light: ");
                    if (strlen(s)) {
                        currentLevel.ambientLight = atoi(s);
                        setAmbientLight(currentLevel.ambientLight);
                    }
                    break;
                case 'P':
                    clearFrame();
                    getString(s, 25, 0, 0, "Enter new boss light vector: ");
                    if (strlen(s))
                        sscanf(s, "%d,%d,%d", &currentLevel.bossLightVector.x, &currentLevel.bossLightVector.y,
                            &currentLevel.bossLightVector.z);
                    break;
                case 'Q':
                    clearFrame();
                    getString(s, 5, 0, 0, "Enter new boss ambient light  ");
                    if (strlen(s)) {
                        currentLevel.bossAmbientLight = atoi(s);
                        setAmbientLight(currentLevel.bossAmbientLight);
                    }
                    break;
                case 'R':
                    if (levelKind != 1) {
                        menuChoice = 4;
                        tunnelEditor();
                        menuChoice = 3;
                    }
                    break;
                case 'S':
                    saveFlightPath();
                    break;
                case 'T':
                    if (levelKind != 1)
                        emptyTunnelTool();
                    break;
                }
                if (closeLevel) {
                    closeLevel = 0;
                    key = 27;
                } else
                    key = 0;
                if (setting) {
                    sprintf(s, "Old value : %s", setting);
                    drawText(s, 0, 126);
                    getString(s, 39, 0, 133, "Enter new value: ");
                    if (strlen(s))
                        strcpy(setting, s);
                }
                if (key == 27)
                    saveLevel(listedLevel);
            } while (key != 27);
        } else {
            drawText("Level not found!", 0, 7);
            flipFrame();
            waitNoKey();
            toupper((char)getKey());
        }
    }
    waitNoKey();
}

/* The outline of a square of the ground */
void drawTextureTile(int x, int z)
{
    CAMERA camera;
    VEC corner;
    SCALE scale;
    int height, height1, height2, height3;

    camera.at.x = x << 20;
    camera.at.z = z << 20;
    camera.at.y = 0;
    setPlace((int *)&camera);
    x &= 255;
    z &= 255;
    scale.scale = 0x4000;
    resize((int *)&scale);
    height = groundHeights[z * 256 + x];
    height1 = groundHeights[z * 256 + (x + 1 & 255)];
    height2 = groundHeights[(z + 1 & 255) * 256 + (x + 1 & 255)];
    height3 = groundHeights[(z + 1 & 255) * 256 + x];
    corner.x = 0;
    corner.y = (height << 15) / 4;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0x40000;
    corner.y = (height1 << 15) / 4;
    corner.z = 0;
    worldToView(1, &corner);
    corner.x = 0x40000;
    corner.y = (height2 << 15) / 4;
    corner.z = 0x40000;
    worldToView(2, &corner);
    corner.x = 0;
    corner.y = (height3 << 15) / 4;
    corner.z = 0x40000;
    worldToView(3, &corner);
    penColor = outlineColor;
    outlineColor = 31 - outlineColor;
    drawLine3D(vertices[0], vertices[1]);
    drawLine3D(vertices[1], vertices[2]);
    drawLine3D(vertices[2], vertices[3]);
    drawLine3D(vertices[3], vertices[0]);
}

/* Textures by height, for the whole ground. Of a base name there are 16 textures for each step: 0 to 15 say at which
   sides (1 right, 2 left, 4 above, 8 below) the next step begins. Blending factor: how much chance is in the height */
void textureGround(void)
{
    char s[80];
    char base[80];
    int x, count, left, blend;
    int kind, i, right;
    int below, above, n, level, edges, z, transitions, altitudes[10];
    char question[80];

    clearFrame();
    getString(s, 1, 0, 0, "Create fractal landscape (Y/N)? ");
    if (toupper(s[0]) != 'Y')
        return;
    getString(s, 1, 0, 7, "Number of transitions: ");
    if (!strlen(s))
        return;
    transitions = atoi(s);
    if (transitions < 2 || transitions > 9)
        return;
    getString(s, 2, 0, 14, "Blending factor: ");
    if (!strlen(s))
        return;
    blend = atoi(s);
    if (blend < 0)
        return;
    getString(base, 6, 0, 21, "Enter in base texture name: ");
    if (!strlen(base))
        return;
    for (i = 0; i < transitions - 1; i++) {
        sprintf(question, "Enter in transition altitude #%d (0-255): ", i + 1);
        getString(s, 3, 0, 35 + i * 7, question);
        if (!strlen(s))
            return;
        n = atoi(s);
        if (n < 0 || n > 255)
            return;
        altitudes[i] = n;
    }
    count = (transitions - 1) * 16 + 1;
    for (i = 0; i < count; i++) {
        sprintf(s, "%s%d.RAW", base, i);
        if (!fileExists("art", s)) {
            if (i < 10) {
                sprintf(s, "%s0%d.RAW", base, i);
                if (!fileExists("art", s)) {
                    sprintf(question, "The texture %s could not be located.", s);
                    MessageBox(window, question, programName, 0);
                    return;
                }
            } else {
                sprintf(question, "The texture %s could not be located.", s);
                MessageBox(window, question, programName, 0);
                return;
            }
        }
    }
    groundTextureCount = count;
    for (i = 0; i < groundTextureCount; i++) {
        sprintf(groundTextureTable[i].name, "%s%d.RAW", base, i);
        if (!fileExists("art", groundTextureTable[i].name)) {
            sprintf(groundTextureTable[i].name, "%s0%d.RAW", base, i);
            for (n = 0; n < strlen(groundTextureTable[i].name); n++)
                groundTextureTable[i].name[n] = toupper(groundTextureTable[i].name[n]);
        }
    }
    for (z = 0; z < 256; z++)
        for (x = 0; x < 256; x++) {
            n = (groundHeights[z * 256 + x] + groundHeights[z * 256 + (x + 1 & 255)] + groundHeights[(z + 1 & 255) * 256 + (x + 1 & 255)]
                + groundHeights[(z + 1 & 255) * 256 + x]) / 4;
            n += fixMul(rand() * 2 - 32768, blend);
            level = -1;
            for (i = 0; i < transitions - 1; i++)
                if (altitudes[i] > n) {
                    level = i;
                    break;
                }
            if (level == -1)
                level = transitions - 1;
            groundTextures[z * 256 + x] = level << 4;
        }
    for (z = 0; z < 256; z++)
        for (x = 0; x < 256; x++) {
            edges = groundTextures[z * 256 + x];
            kind = edges >> 4;
            right = groundTextures[z * 256 + (x + 1 & 255)] >> 4;
            above = groundTextures[(z + 1 & 255) * 256 + x] >> 4;
            below = groundTextures[(z - 1 & 255) * 256 + x] >> 4;
            left = groundTextures[z * 256 + (x - 1 & 255)] >> 4;
            if (left > kind)
                edges |= 2;
            if (right > kind)
                edges |= 1;
            if (above > kind)
                edges |= 4;
            if (below > kind)
                edges |= 8;
            groundTextures[z * 256 + x] = edges;
        }
}

/* The arrow keys, a square at a time; half: to a square's middle, not its corner */
void moveCursor(int half)
{
    int x, z;

    x = computeGridX(ship.at.x);
    z = computeGridZ(ship.at.z);
    if (keys[72])
        z = z + 1 & 255;
    if (keys[80])
        z = z - 1 & 255;
    if (keys[75])
        x = x - 1 & 255;
    if (keys[77])
        x = x + 1 & 255;
    ship.at.x = x * 2 + half << 19;
    ship.at.z = z * 2 + half << 19;
}

/* The space bar puts the current texture on the squares about the ship, F6 takes more of them; Ctrl and space takes up
   the texture that is there. R textures the whole ground, C builds cities */
void texturePlacementEditor(void)
{
    int time, now, j, i, radius, answer;
    char s[80];
    int x, x1, z;

    briefing = 2;
    ship.at.x = 0;
    radius = 0;
    ship.at.y = skyHeight - 4096;
    ship.at.z = 0;
    time = getTime();
    do {
        waitIdle();
        setEditView();
        if (editView == 1) {
            editView = 2;
            setEditView();
        }
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 1;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        initKeyBuffer();
        setCamera();
        clearFrame();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        x = computeGridX(ship.at.x);
        z = computeGridZ(ship.at.z);
        x1 = x - radius;
        for (i = x1; i <= x + radius; i++)
            for (j = z - radius; j <= z + radius; j++)
                drawTextureTile(i & 255, j & 255);
        drawCurrentTexture();
        sprintf(s, "XP: %d, ZP: %d", x, z);
        drawText(s, 0, screenHeight - 7);
        sprintf(s, "Alt: %d", groundHeight(ship.at.z, ship.at.x) / 0x8000);
        drawText(s, 0, 0);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, screenWidth - 90, 0);
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        shipFlies = 0;
        if (editView)
            processPlayerShip();
        else
            moveCursor(1);
        if (keys[19]) {                 /* R */
            keys[19] = 0;
            textureGround();
        }
        if (keys[46]) {                 /* C */
            keys[46] = 0;
            makeRandomCity();
        }
        if (keys[57]) {                 /* space */
            keys[57] = 0;
            if (!keys[29]) {
                for (i = x1; i <= x + radius; i++)
                    for (j = z - radius; j <= z + radius; j++)
                        groundTextures[(j & 255) * 256 + (i & 255)] = addTexture();
            } else
                findListTexture(groundTextureTable[groundTextures[(z & 255) * 256 + (x & 255)]].name);
        }
        if (keys[34]) {                 /* G */
            keys[34] = 0;
            askJumpToNav();
        }
        if (keys[64]) {                 /* F6 */
            keys[64] = 0;
            radius++;
            if (radius > 5)
                radius = 0;
        }
        if (keys[1]) {
            answer = askSaveChanges();
            if (answer == 1) {
                removeUnusedGroundTextures();
                saveGround(currentLevel.files[0], currentLevel.files[1], currentLevel.files[3]);
            }
            keys[1] = answer != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
}

/* A cross at a corner of the ground's squares */
void drawAltitudeCorner(int x, int z)
{
    CAMERA camera;
    VEC corner;
    SCALE scale;
    int height;

    camera.at.x = x << 20;
    camera.at.z = z << 20;
    camera.at.y = 0;
    setPlace((int *)&camera);
    x &= 255;
    z &= 255;
    scale.scale = 0x4000;
    resize((int *)&scale);
    height = (groundHeights[z * 256 + x] << 15) / 4;
    corner.x = 0;
    corner.y = height;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0x20000;
    corner.y = height;
    corner.z = 0;
    worldToView(1, &corner);
    corner.x = -0x20000;
    corner.y = height;
    corner.z = 0;
    worldToView(2, &corner);
    corner.x = 0;
    corner.y = height;
    corner.z = 0x20000;
    worldToView(3, &corner);
    corner.x = 0;
    corner.y = height;
    corner.z = -0x20000;
    worldToView(4, &corner);
    penColor = outlineColor;
    outlineColor = 31 - outlineColor;
    drawLine3D(vertices[0], vertices[1]);
    drawLine3D(vertices[0], vertices[2]);
    drawLine3D(vertices[0], vertices[3]);
    drawLine3D(vertices[0], vertices[4]);
}

/* [ and ] lower and raise the corners about the ship, with Shift ten steps; the space bar asks for their height,
   F6 takes more of them, R raises all that is too low */
void groundAltitudeEditor(void)
{
    char s[80];
    int x, z, i, j, radius, now, time, answer;

    briefing = 3;
    ship.at.x = 0;
    radius = 0;
    ship.at.y = skyHeight - 4096;
    ship.at.z = 0;
    time = getTime();
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 1;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        setEditView();
        if (editView == 1) {
            editView = 2;
            setEditView();
        }
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        x = computeGridX(ship.at.x);
        z = computeGridZ(ship.at.z);
        for (i = x - radius; i <= x + radius; i++)
            for (j = z - radius; j <= z + radius; j++)
                drawAltitudeCorner(i & 255, j & 255);
        sprintf(s, "XP: %d, ZP: %d", x, z);
        drawText(s, 0, screenHeight - 7);
        sprintf(s, "Alt: %d", groundHeight(ship.at.z, ship.at.x) / 0x8000);
        drawText(s, 0, 0);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, screenWidth - 90, 0);
        if (keys[27]) {
            keys[27] = 0;
            for (i = x - radius; i <= x + radius; i++)
                for (j = z - radius; j <= z + radius; j++)
                    groundHeights[(j & 255) * 256 + (i & 255)] += keys[42] * 9 + 1;
        }
        if (keys[26]) {
            keys[26] = 0;
            for (i = x - radius; i <= x + radius; i++)
                for (j = z - radius; j <= z + radius; j++)
                    groundHeights[(j & 255) * 256 + (i & 255)] -= keys[42] * 9 + 1;
        }
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        shipFlies = 0;
        if (editView)
            processPlayerShip();
        else
            moveCursor(1);
        if (keys[34]) {                 /* G */
            keys[34] = 0;
            askJumpToNav();
        }
        if (keys[57]) {                 /* space */
            keys[57] = 0;
            getString(s, 4, 0, screenHeight / 2, "Enter altitude: ");
            if (strlen(s))
                for (i = x - radius; i <= x + radius; i++)
                    for (j = z - radius; j <= z + radius; j++)
                        groundHeights[(j & 255) * 256 + (i & 255)] = atoi(s);
        }
        if (keys[64]) {                 /* F6 */
            keys[64] = 0;
            radius++;
            if (radius > 5)
                radius = 0;
        }
        if (keys[19]) {                 /* R */
            keys[19] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter lowest altitude: ");
            if (strlen(s)) {
                j = atoi(s);
                for (i = 0; i < 65536; i++)
                    if (groundHeights[i] < j)
                        groundHeights[i] = j;
            }
        }
        if (keys[1]) {
            answer = askSaveChanges();
            if (answer == 1)
                saveGround(currentLevel.files[0], currentLevel.files[1], currentLevel.files[3]);
            keys[1] = answer != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
}

/* Moves all sections behind number n */
void moveTunnelRest(int n, int x, int y)
{
    int i;

    for (i = n + 1; i < tunnelLength; i++) {
        tunnelSections[i].x += x;
        tunnelSections[i].y += y;
        tunnelSections[i].x2 += x;
        tunnelSections[i].y2 += y;
    }
}

/* Asks for an obstacle; -1: none of the letters */
int pickObstacle(void)
{
    char s[80];
    int i, x, y, key, found;

    y = 0;
    x = 0;
    clearFrame();
    waitNoKey();
    for (i = 0; i < 31; i++) {
        sprintf(s, "%c. %s", obstacleKeys[i], obstacleNames[i]);
        drawText(s, x, y);
        y += 7;
        if (y > screenHeight - 7) {
            y = 0;
            x = screenWidth / 2;
        }
    }
    flipFrame();
    key = toupper((char)getKey());
    found = -1;
    for (i = 0; i < 31; i++)
        if (obstacleKeys[i] == key) {
            found = i;
            break;
        }
    return found;
}

/* A stretch of tunnel from section from on, all of one shape */
void createTunnelShape(int from)
{
    int start, finish, n, end, width, height, waviness, setTexture, shape, i, x, y, texture, j;
    char s[80];

    start = 0x2000;
    finish = 0x12000;
    clearFrame();
    waitNoKey();
    getString(s, 79, 0, 0, "Number of standard cells: ");
    if (!strlen(s))
        return;
    n = atoi(s);
    if (n < 1)
        return;
    end = n + from;
    if (end > 90)
        end = 90;
    getString(s, 4, 0, 14, "X-Size (512 small, 1024 med, 1536 large): ");
    if (!strlen(s))
        return;
    width = atoi(s);
    if (width < 256 || width > 3200)
        return;
    getString(s, 4, 0, 28, "Y-Size (512 small, 1024 med, 1536 large): ");
    if (!strlen(s))
        return;
    height = atoi(s);
    if (height < 256 || height > 3200)
        return;
    getString(s, 4, 0, 42, "Waviness (1-8): ");
    if (!strlen(s))
        return;
    waviness = atoi(s);
    if (waviness < 1 || waviness > 4)
        return;
    getString(s, 1, 0, 56, "Set texture to current (Y/N)? ");
    setTexture = toupper(s[0]);
    drawText("A. Twisty", 0, 14);
    drawText("B. Square", 0, 21);
    drawText("C. Hexogonal", 0, 28);
    drawText("D. Octagonal", 0, 35);
    drawText("E. Open top", 0, 42);
    drawText("F. Open bot", 0, 49);
    drawText("G. Open left", 0, 56);
    drawText("H. Open right", 0, 63);
    drawText("I. Quadrant 1", 0, 70);
    drawText("J. Quadrant 2", 0, 77);
    drawText("K. Quadrant 3", 0, 84);
    drawText("L. Quadrant 4", 0, 91);
    drawText("M. Straight Square", 0, 98);
    drawText("N. Straight Hex", 0, 105);
    drawText("O. Straight Oct", 0, 112);
    drawText("P. Open top 6 sided", 0, 119);
    flipFrame();
    shape = toupper((char)getKey()) - 'A';
    if (shape < 0 || shape > 15)
        return;
    if (setTexture == 'Y')
        for (i = from; i < end; i++) {
            tunnelSections[i].obstacle = 0;
            tunnelSections[i].lightSide = 0;
            tunnelSections[i].rotationSpeed = 0;
            tunnelSections[i].wedge = 0;
        }
    for (i = from; i < end; i++) {
        x = fixMul(waviness * 1024, rand() - 0x4000);
        y = fixMul(waviness * 1024, rand() - 0x4000);
        if (shape == 0 || shape > 3)
            x = y = 0;
        if (i) {
            tunnelSections[i].x = tunnelSections[i - 1].x2;
            tunnelSections[i].y = tunnelSections[i - 1].y2;
            tunnelSections[i].x2 = tunnelSections[i].x + x * 2;
            tunnelSections[i].y2 = tunnelSections[i].y + y * 2;
        } else {
            tunnelSections[0].x = 0x2000;
            tunnelSections[0].y = 0x1000;
            tunnelSections[0].x2 = 0x2000;
            tunnelSections[0].y2 = 0x1000;
        }
        switch (shape) {
        case 0:
            start += 0x1000;
            finish = start + 0x10000;
            tunnelSections[i].sideCount = 4;
            break;
        case 1:
            start = 0x2000;
            finish = 0x12000;
            tunnelSections[i].sideCount = 4;
            break;
        case 2:
            start = 0;
            finish = 0x10000;
            tunnelSections[i].sideCount = 6;
            break;
        case 3:
            start = 0x1000;
            finish = 0x11000;
            tunnelSections[i].sideCount = 8;
            break;
        case 4:
            start = 0;
            finish = 0x9000;
            tunnelSections[i].sideCount = 8;
            break;
        case 5:
            start = 0x8000;
            finish = 0x11000;
            tunnelSections[i].sideCount = 8;
            break;
        case 6:
            start = 0x4000;
            finish = 0xd000;
            tunnelSections[i].sideCount = 8;
            break;
        case 7:
            start = 0xc000;
            finish = 0x15000;
            tunnelSections[i].sideCount = 8;
            break;
        case 8:
            start = 0;
            finish = 0x5000;
            tunnelSections[i].sideCount = 5;
            tunnelSections[i].wedge = 1;
            break;
        case 9:
            start = 0x4000;
            finish = 0x9000;
            tunnelSections[i].sideCount = 5;
            tunnelSections[i].wedge = 1;
            break;
        case 10:
            start = 0x8000;
            finish = 0xd000;
            tunnelSections[i].sideCount = 5;
            tunnelSections[i].wedge = 1;
            break;
        case 11:
            start = 0xc000;
            finish = 0x11000;
            tunnelSections[i].sideCount = 5;
            tunnelSections[i].wedge = 1;
            break;
        case 12:
            start = 0x2000;
            finish = 0x12000;
            tunnelSections[i].sideCount = 4;
            break;
        case 13:
            start = 0;
            finish = 0x10000;
            tunnelSections[i].sideCount = 6;
            break;
        case 14:
            start = 0x1000;
            finish = 0x11000;
            tunnelSections[i].sideCount = 8;
            break;
        case 15:
            tunnelSections[i].sideCount = 6;
            start = 0;
            finish = 0x9555;
            break;
        }
        tunnelSections[i].startAngle1 = start;
        tunnelSections[i].endAngle1 = finish;
    }
    if (setTexture == 'Y')
        texture = addTexture();
    for (i = from; i < end; i++) {
        tunnelSections[i].radiusX1 = width;
        tunnelSections[i].radiusY1 = height;
        tunnelSections[i].radiusX2 = tunnelSections[i].radiusX1;
        tunnelSections[i].radiusY2 = tunnelSections[i].radiusY1;
        tunnelSections[i].startAngle2 = tunnelSections[i].startAngle1;
        tunnelSections[i].endAngle2 = tunnelSections[i].endAngle1;
        for (j = 0; j < tunnelSections[i].sideCount; j++)
            if (setTexture == 'Y')
                tunnelSections[i].textures[j] = texture;
        computeTunnelSectionPoints(&tunnelSections[i]);
    }
    if (end < tunnelLength - 1) {
        x = tunnelSections[end - 1].x2 - tunnelSections[end].x;
        y = tunnelSections[end - 1].y2 - tunnelSections[end].y;
        for (i = end; i < tunnelLength; i++) {
            tunnelSections[i].x += x;
            tunnelSections[i].y += y;
            tunnelSections[i].x2 += x;
            tunnelSections[i].y2 += y;
        }
    }
}

/* Goes through the tunnel's sections and changes them. Arrows: the far end's place, with Shift its size, with Ctrl the
   size of the near end; Home and Page Up turn it. 1 to 8 choose a side, 0 all */
void tunnelSegmentEditor(void)
{
    char s[80];
    int n, side, infoShown, time, now, key, i, count, from;

    infoShown = 1;
    side = 0;
    n = 0;
    briefing = 4;
    time = getTime();
    initKeyBuffer();
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        ship.pitch = 0;
        ship.bank = 0;
        ship.heading = 0;
        ship.at.x = 0;
        ship.at.y = 0;
        ship.at.z = n << 20;
        for (i = 0; i < tunnelSections[n].sideCount; i++) {
            ship.at.x += tunnelSections[n].corners[i].x << 8;
            ship.at.y += tunnelSections[n].corners[i].y << 8;
        }
        ship.at.x = ship.at.x / tunnelSections[n].sideCount + (tunnelSections[n].x << 8);
        ship.at.y = ship.at.y / tunnelSections[n].sideCount + (tunnelSections[n].y << 8);
        clearFrame();
        setCamera();
        drawTunnel();
        drawCurrentTexture();
        if (infoShown) {
            sprintf(s, "Section %d of %d", n + 1, tunnelLength);
            drawText(s, 0, 0);
            sprintf(s, "Number of sides : %d", tunnelSections[n].sideCount);
            drawText(s, 0, 7);
            sprintf(s, "Starting angle 1 : %d, Ending Angle 1 : %d", fixMul(tunnelSections[n].startAngle1, 360),
                fixMul(tunnelSections[n].endAngle1, 360));
            drawText(s, 0, 14);
            sprintf(s, "Starting angle 2 : %d, Ending Angle 2 : %d", fixMul(tunnelSections[n].startAngle2, 360),
                fixMul(tunnelSections[n].endAngle2, 360));
            drawText(s, 0, 21);
            sprintf(s, "Obstacle : %d", tunnelSections[n + 1].obstacle);
            drawText(s, 0, 28);
            sprintf(s, "Rotation speed : %d", fixMul(tunnelSections[n].rotationSpeed, 360));
            drawText(s, 0, 35);
            sprintf(s, "RadiusX1 : %d, RadiusY1 : %d", tunnelSections[n].radiusX1, tunnelSections[n].radiusY1);
            drawText(s, 0, 42);
            sprintf(s, "RadiusX2 : %d, RadiusY2 : %d", tunnelSections[n].radiusX2, tunnelSections[n].radiusY2);
            drawText(s, 0, 49);
            sprintf(s, "Light side : %d  Flicker : %d", tunnelSections[n].lightSide + 1, tunnelSections[n].flicker);
            drawText(s, 0, 56);
            sprintf(s, "Ambient : %d Intensity : %d", tunnelSections[n].ambient, tunnelSections[n].intensity);
            drawText(s, 0, 63);
            for (i = 0; i < tunnelSections[n].sideCount; i++) {
                sprintf(s, "Texture %d : %d,%s", i, tunnelSections[n].textures[i], tunnelTextureList[tunnelSections[n].textures[i]].name);
                drawText(s, 0, 77 + i * 7);
            }
        }
        if (keys[15]) {                     /* Tab */
            keys[15] = 0;
            infoShown = 1 - infoShown;
        }
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        gameTime += frameTime;
        key = 0;
        if (keyPressed()) {
            key = toupper((char)getKey());
            switch (key) {
            case 4:                     /* Ctrl and D */
                if (keys[29] && tunnelLength > 1) {
                    for (i = n; i < tunnelLength - 1; i++)
                        tunnelSections[i] = tunnelSections[i + 1];
                    tunnelLength--;
                }
                break;
            case 'C':                   /* the light of the section behind, with Shift the one before */
                if (keys[42])
                    from = n + 1;
                else
                    from = n - 1;
                tunnelSections[n].lightSide = tunnelSections[from].lightSide;
                tunnelSections[n].flicker = tunnelSections[from].flicker;
                tunnelSections[n].ambient = tunnelSections[from].ambient;
                tunnelSections[n].intensity = tunnelSections[from].intensity;
                for (i = 0; i < 8; i++)
                    tunnelSections[n].textures[i] = tunnelSections[from].textures[i];
                break;
            case 'F':
                tunnelSections[n].flicker++;
                if (tunnelSections[n].flicker > 4)
                    tunnelSections[n].flicker = 0;
                break;
            case 'G':
                clearFrame();
                getString(s, 3, 0, 0, "Goto which tunnel section: ");
                if (strlen(s)) {
                    i = atoi(s);
                    if (i >= 0 && i < tunnelLength)
                        n = i;
                }
                break;
            case 'I':
                if (keys[42])
                    tunnelSections[n].intensity = tunnelSections[n].intensity + 0x2000 & 65535;
                else
                    tunnelSections[n].ambient = tunnelSections[n].ambient + 0x2000 & 65535;
                break;
            case 'L':
                tunnelSections[n].lightSide = side;
                break;
            }
            if (!keys[29] && !keys[42]) {
                if (keys[80]) {         /* down */
                    n--;
                    keys[80] = 0;
                    if (n < 0)
                        n = 0;
                }
                if (keys[72]) {         /* up */
                    keys[72] = 0;
                    n++;
                    if (n >= tunnelLength)
                        n = tunnelLength - 1;
                }
                if (keys[75]) {         /* left */
                    keys[75] = 0;
                    tunnelSections[n].x2 -= 256;
                    moveTunnelRest(n, -256, 0);
                }
                if (keys[77]) {         /* right */
                    keys[77] = 0;
                    tunnelSections[n].x2 += 256;
                    moveTunnelRest(n, 256, 0);
                }
            }
            if (!keys[29] && keys[42]) {
                if (keys[80]) {
                    tunnelSections[n].radiusY2 -= 64;
                    if (tunnelSections[n].radiusY2 < 128)
                        tunnelSections[n].radiusY2 = 128;
                    tunnelSections[n + 1].radiusY1 = tunnelSections[n].radiusY2;
                }
                if (keys[72]) {
                    tunnelSections[n].radiusY2 += 64;
                    tunnelSections[n + 1].radiusY1 = tunnelSections[n].radiusY2;
                }
                if (keys[75]) {
                    tunnelSections[n].radiusX2 -= 64;
                    if (tunnelSections[n].radiusX2 < 128)
                        tunnelSections[n].radiusX2 = 128;
                    tunnelSections[n + 1].radiusX1 = tunnelSections[n].radiusX2;
                }
                if (keys[77]) {
                    tunnelSections[n].radiusX2 += 64;
                    tunnelSections[n + 1].radiusX1 = tunnelSections[n].radiusX2;
                }
            }
            if (keys[29] && !keys[42]) {
                if (keys[80]) {
                    tunnelSections[n].radiusY1 -= 64;
                    if (tunnelSections[n].radiusY1 < 128)
                        tunnelSections[n].radiusY1 = 128;
                    if (n > 0)
                        tunnelSections[n - 1].radiusY2 = tunnelSections[n].radiusY1;
                }
                if (keys[72]) {
                    tunnelSections[n].radiusY1 += 64;
                    if (n > 0)
                        tunnelSections[n - 1].radiusY2 = tunnelSections[n].radiusY1;
                }
                if (keys[75]) {
                    tunnelSections[n].radiusX1 -= 64;
                    if (tunnelSections[n].radiusX1 < 128)
                        tunnelSections[n].radiusX1 = 128;
                    if (n > 0)
                        tunnelSections[n - 1].radiusX2 = tunnelSections[n].radiusX1;
                }
                if (keys[77]) {
                    tunnelSections[n].radiusX1 += 64;
                    if (n > 0)
                        tunnelSections[n - 1].radiusX2 = tunnelSections[n].radiusX1;
                }
            }
            if (key == 'Q') {
                tunnelSections[n].y2 += 256;
                moveTunnelRest(n, 0, 256);
            }
            if (key == 'A') {
                tunnelSections[n].y2 -= 256;
                moveTunnelRest(n, 0, -256);
            }
            if (keys[71]) {             /* Home */
                keys[71] = 0;
                tunnelSections[n].startAngle1 += 0x1000;
                tunnelSections[n].endAngle1 += 0x1000;
            }
            if (keys[73]) {             /* Page Up */
                keys[73] = 0;
                tunnelSections[n].startAngle1 -= 0x1000;
                tunnelSections[n].endAngle1 -= 0x1000;
            }
            if (key == 'U' && n > 0) {
                tunnelSections[n].startAngle1 = tunnelSections[n - 1].startAngle1;
                tunnelSections[n].endAngle1 = tunnelSections[n - 1].endAngle1;
                tunnelSections[n].sideCount = tunnelSections[n - 1].sideCount;
                for (i = 0; i < tunnelSections[n].sideCount; i++)
                    tunnelSections[n].textures[i] = tunnelSections[n - 1].textures[i];
            }
            if (key == 'O' && n < tunnelLength - 1) {
                i = pickObstacle();
                if (i != -1) {
                    tunnelSections[n + 1].obstacle = i;
                    tunnelSections[n + 1].obstacleTexture = addTexture();
                }
            }
            if (key == 'N') {
                clearFrame();
                getString(s, 3, 0, 0, "Number of sections: ");
                if (strlen(s)) {
                    count = atoi(s);
                    if (count > 5 && count <= 90)
                        tunnelLength = count;
                    if (n >= tunnelLength)
                        n = tunnelLength - 1;
                }
            }
            if (key == 'R' && !keys[42]) {
                clearFrame();
                waitNoKey();
                getString(s, 1, 0, 0, "Random tunnel (Y/N)? ");
                if (toupper(s[0]) == 'Y')
                    randomTunnel();
            }
            if (key == 'R' && keys[42]) {
                clearFrame();
                waitNoKey();
                getString(s, 10, 0, 0, "Rotation speed (deg/sec): ");
                if (strlen(s))
                    tunnelSections[n].rotationSpeed = atof(s) * (65536.0 / 360.0);
            }
            if (key == 'S')
                createTunnelShape(n);
            if (key >= '1' && key <= '8')
                side = key - '1';
            if (key == '0')
                side = -1;
            if (key == 'T' && !keys[42] && side != -1)
                tunnelSections[n].textures[side] = addTexture();
            if (key == 'T' && keys[42])
                tunnelSections[n + 1].obstacleTexture = addTexture();
            if (key == 'J' && n > 0) {
                tunnelSections[n].startAngle1 = tunnelSections[n - 1].startAngle2;
                tunnelSections[n].endAngle1 = tunnelSections[n - 1].endAngle2;
                tunnelSections[n].radiusX1 = tunnelSections[n - 1].radiusX2;
                tunnelSections[n].radiusY1 = tunnelSections[n - 1].radiusY2;
                tunnelSections[n].x = tunnelSections[n - 1].x2;
                tunnelSections[n].y = tunnelSections[n - 1].y2;
            }
            for (i = 0; i < tunnelLength; i++)
                computeTunnelSectionPoints(&tunnelSections[i]);
            if (key == 27) {
                i = askSaveChanges();
                if (i == 1) {
                    removeUnusedTunnelTextures();
                    saveTunnel(currentLevel.files[0], currentLevel.files[3]);
                }
                if (i == 2)
                    key = 0;
            }
        }
    } while (key != 27);
    waitNoKey();
    briefing = 0;
}

/* Goes to enemy n */
void viewEnemy(int n)
{
    if (levelKind != 1) {
        ship.at.x = enemies[n].at.x;
        ship.at.z = enemies[n].at.z;
        ship.at.y = enemies[n].at.y;
        setEditView();
        if (editView)
            ship.heading = enemies[n].heading;
    } else {
        ship.pitch = 0;
        ship.bank = 0;
        ship.heading = 0;
        ship.at.x = enemies[n].at.x;
        ship.at.y = enemies[n].at.y;
        ship.at.z = enemies[n].at.z;
        ship.at.z -= enemyTypes[enemies[n].type].hitRadius * 4;
    }
}

/* Puts enemy n where the ship is */
void moveEnemyToView(int n)
{
    ENEMYTYPE *type;

    type = &enemyTypes[enemies[n].type];
    if (levelKind != 1) {
        enemies[n].at.x = ship.at.x + type->groundX;
        enemies[n].at.z = ship.at.z + type->groundZ;
        enemies[n].at.y = groundHeight(ship.at.z, ship.at.x) + type->groundY;
        if (editView)
            enemies[n].heading = ship.heading;
    }
}

/* [ and ] go to the next enemy, moving the ship moves it, S sets its strength, D deletes it if canDelete.
   Gives the enemy chosen with Enter, or -1 */
int editEnemies(int canDelete)
{
    int j, n;
    HMENU newMenu;
    int time, strength;
    ENEMYTYPE *type;
    int i, now;
    char s[80];

    n = 0;
    briefing = 1;
    toolMenu = 6;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(180));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    time = getTime();
    viewEnemy(0);
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        sprintf(s, "Current enemy : %d", n);
        drawText(s, 0, 0);
        sprintf(s, "Sector : %d,%d", computeGridX(ship.at.x), computeGridZ(ship.at.z));
        drawText(s, 0, 7);
        sprintf(s, "Total number of enemies : %d", enemyCount);
        drawText(s, 0, 14);
        sprintf(s, "Hit points : %d", enemies[n].health);
        drawText(s, 0, 21);
        sprintf(s, "Enemy type number : %d Logic : %s", enemies[n].type, logicNames[enemyTypes[enemies[n].type].logic]);
        drawText(s, 0, 28);
        type = &enemyTypes[enemies[n].type];
        if (type->powerUpChance) {
            if (type->powerUpType == -1)
                sprintf(s, "PowerUp : Random");
            else
                sprintf(s, "PowerUp : %s", powerUpNames[type->powerUpType]);
            drawText(s, 0, 35);
        }
        flipFrame();
        now = getTime();
        shipFlies = 0;
        frameTime = (now - time) / 18;
        time = now;
        processPlayerShip();
        moveEnemyToView(n);
        viewEnemy(n);
        switch (toolCommand) {
        case 101:
            n++;
            if (n >= enemyCount)
                n = 0;
            viewEnemy(n);
            break;
        case 102:
            n--;
            if (n < 0) {
                n = enemyCount - 1;
                if (n < 0)
                    n = 0;
            }
            viewEnemy(n);
            break;
        }
        toolCommand = 0;
        if (keys[27]) {
            n++;
            keys[27] = 0;
            if (n >= enemyCount)
                n = 0;
            viewEnemy(n);
        }
        if (keys[26]) {
            n--;
            keys[26] = 0;
            if (n < 0) {
                n = enemyCount - 1;
                if (n < 0)
                    n = 0;
            }
            viewEnemy(n);
        }
        if (keys[32] && canDelete) {    /* D */
            keys[32] = 0;
            for (i = 0; i < goalCount; i++) {
                if (goals[i].kind == GOAL_TARGET)
                    for (j = 0; j < goals[i].goal.count; j++)
                        if (goals[i].goal.list[j] > n)
                            goals[i].goal.list[j]--;
                if (goals[i].kind == GOAL_BOSS) {
                    if (goals[i].goal.count > n)
                        goals[i].goal.count--;
                    for (j = 0; j < goals[i].goal.guardCount; j++)
                        if (goals[i].goal.guards[j] > n)
                            goals[i].goal.guards[j]--;
                }
            }
            if (enemyCount > 0) {
                for (i = n; i < enemyCount - 1; i++)
                    enemies[i] = enemies[i + 1];
                enemyCount--;
            }
            if (n >= enemyCount)
                n = enemyCount - 1;
            viewEnemy(n);
        }
        if (keys[31]) {                 /* S */
            keys[31] = 0;
            clearFrame();
            getString(s, 10, 0, 0, "Enter new strength: ");
            if (strlen(s)) {
                strength = atoi(s);
                if (strength >= 0)
                    enemies[n].health = strength;
            }
        }
        if (keys[28]) {                 /* Enter */
            keys[28] = 0;
            break;
        }
        if (keys[1]) {
            i = askSaveChanges();
            if (i == 1) {
                saveEnemy(currentLevel.files[6]);
                saveNav(currentLevel.files[7]);
            }
            keys[1] = i != 2;
        }
    } while (!keys[1]);
    if (keys[1])
        n = -1;
    waitNoKey();
    briefing = 0;
    toolMenu = 0;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    return n;
}

/* Asks for a new navigation point and puts it at the list's end; a tunnel's entrance brings its exit with it.
   0: something was wrong */
int editNavPoint(void)
{
    char s[80];
    VEC at;
    int kind, count, i, n;

    at = pickOnMap("Select location of new nav point.", 0, 1);
    clearFrame();
    drawText("Select type of nav point :", 0, 0);
    drawText("0. Target List", 0, 14);
    drawText("1. Tunnel entrance", 0, 21);
    drawText("2. Checkpoint", 0, 28);
    drawText("3. Jump zone", 0, 35);
    drawText("4. Tunnel exit (automatic, must be after tunnel entrance)", 0, 42);
    drawText("5. Boss", 0, 49);
    drawText("6. Start point", 0, 56);
    flipFrame();
    kind = toupper((char)getKey()) - '0';
    if (kind >= 0 && kind <= 6) {
        goals[goalCount].kind = kind;
        goals[goalCount].at.x = at.x;
        goals[goalCount].at.y = at.y;
        goals[goalCount].at.z = at.z;
        sprintf(goals[goalCount].name, "Put descr here");
        if (kind == 0) {
            clearFrame();
            getString(s, 2, 0, 0, "Enter number of targets: ");
            if (!strlen(s))
                return 0;
            count = atoi(s);
            if (count < 1 || count > 16)
                return 0;
            goals[goalCount].goal.count = count;
            for (i = 0; i < count; i++) {
                getString(s, 3, 0, 0, "Enter in object number: ");
                if (!strlen(s))
                    return 0;
                n = atoi(s);
                if (n < 0 || n >= enemyCount)
                    return 0;
                goals[goalCount].goal.list[i] = n;
            }
        }
        if (kind == 1) {
            clearFrame();
            getString(s, 13, 0, 0, "Enter in tunnel level name: ");
            if (!strlen(s))
                return 0;
            if (!strchr(s, '.'))
                strcat(s, ".lvl");
            strcpy((char *)&goals[goalCount].goal, s);
            goalCount++;
            kind = 4;
        }
        if (kind == 4) {
            at = pickOnMap("Select tunnel exit location.", 0, 1);
            clearFrame();
            goals[goalCount].kind = kind;
            goals[goalCount].at.x = at.x;
            goals[goalCount].at.y = at.y;
            goals[goalCount].at.z = at.z;
        }
        if (kind == 5) {
            clearFrame();
            getString(s, 3, 0, 0, "Enter enemy number of the boss: ");
            if (!strlen(s))
                return 0;
            goals[goalCount].goal.count = atoi(s);
            getString(s, 20, 0, 7, "Enter in background music .MOD file: ");
            if (!strlen(s))
                return 0;
            strcpy((char *)goals[goalCount].goal.list, s);
            getString(s, 20, 0, 14, "Enter # of secondary targets: ");
            if (strlen(s)) {
                count = atoi(s);
                if (count < 0 || count > 8)
                    return 0;
                goals[goalCount].goal.guardCount = count;
                for (i = 0; i < count; i++) {
                    getString(s, 20, 0, 21 + i * 7, "Enter target #: ");
                    if (!strlen(s))
                        return 0;
                    goals[goalCount].goal.guards[i] = atoi(s);
                }
            }
        }
        if (kind == 6) {
            float pitch, bank, heading;

            clearFrame();
            getString(s, 40, 0, 0, "Enter in starting pitch,bank,heading in degrees: ");
            if (!strlen(s))
                return 0;
            if (sscanf(s, "%f,%f,%f", &pitch, &bank, &heading) != 3)
                return 0;
            goals[goalCount].goal.count = pitch * (65536.0 / 360.0);
            goals[goalCount].goal.list[0] = bank * (65536.0 / 360.0);
            goals[goalCount].goal.list[1] = heading * (65536.0 / 360.0);
        }
        goalCount++;
        return 1;
    }
    return 0;
}

void deleteNavPoint(void)
{
    char s[80];
    int i, n;

    clearFrame();
    getString(s, 3, 0, 0, "Enter nav point to delete: ");
    if (strlen(s)) {
        n = atoi(s) - 1;
        if (n >= 0 && n < goalCount) {
            for (i = n; i < goalCount - 1; i++)
                goals[i] = goals[i + 1];
            goalCount--;
        }
    }
}

void moveNavPoint(void)
{
    char s[80];
    VEC at;
    int n;

    getString(s, 3, 0, 0, "Enter nav point to move:");
    if (strlen(s)) {
        n = atoi(s) - 1;
        if (n >= 0 && n < goalCount) {
            sprintf(s, "Move nav %d", n + 1);
            at = pickOnMap("Select new nav position.", 0, 1);
            goals[n].at.x = at.x;
            goals[n].at.y = at.y;
            goals[n].at.z = at.z;
        }
    }
}

/* The new point is made at the end, then the others move up for it */
void insertNavPoint(void)
{
    int n, count;

    {
        char s[80];

        clearFrame();
        getString(s, 3, 0, 0, "Enter nav point number: ");
        if (!strlen(s))
            return;
        n = atoi(s) - 1;
    }
    if (n >= 0 && n < goalCount) {
        count = goalCount;
        if (editNavPoint()) {
            int i;
            PLACETOGO second;

            if (goals[count].kind == GOAL_TUNNEL) {
                PLACETOGO goal;

                goal = goals[count];
                second = goals[count + 1];
                for (i = goalCount - 1; i > n; i--)
                    goals[i] = goals[i - 1];
                for (i = goalCount - 1; i > n; i--)
                    goals[i] = goals[i - 1];
                goals[n] = goal;
                goals[n + 1] = second;
            } else {
                PLACETOGO goal;

                goal = goals[goalCount - 1];
                for (i = goalCount - 1; i > n; i--)
                    goals[i] = goals[i - 1];
                goals[n] = goal;
            }
        }
    }
}

/* A checkpoint becomes a list of one target */
void switchCheckpointToTarget(void)
{
    char s[80];
    int n, target;

    clearFrame();
    getString(s, 3, 0, 0, "Switch nav point number: ");
    if (strlen(s)) {
        n = atoi(s) - 1;
        if (n >= 0 && n < goalCount && goals[n].kind == GOAL_CHECKPOINT) {
            getString(s, 3, 0, 7, "Enter target number: ");
            if (strlen(s)) {
                target = atoi(s);
                if (target >= 0 && target < enemyCount) {
                    goals[n].kind = 0;
                    goals[n].goal.count = 1;
                    goals[n].goal.list[0] = target;
                }
            }
        }
    }
}

/* Flies to where a point must be; the space bar puts it there, G chooses the point */
void tuneNavPoint(void)
{
    char s[80];
    CAMERA camera;
    VEC step;
    int n, x, y, z, time, now, i;

    n = 0;
    briefing = 1;
    ship.at.y = skyHeight - 4096;
    ship.at.x = 0;
    ship.at.z = 0;
    time = getTime();
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        setEditView();
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        drawGround();
        camera.at.x = ship.at.x;
        camera.at.z = ship.at.z;
        camera.at.y = groundHeight(camera.at.z, camera.at.x);
        setPlace((int *)&camera);
        step.x = 0x40000;
        step.y = 0;
        step.z = 0;
        worldToView(0, &step);
        step.x = -step.x;
        worldToView(1, &step);
        step.x = 0;
        step.z = 0x40000;
        worldToView(2, &step);
        step.z = -step.z;
        worldToView(3, &step);
        penColor = 31;
        drawLine3D(vertices[0], vertices[1]);
        drawLine3D(vertices[2], vertices[3]);
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        sprintf(s, "X: %d Y: %d Z: %d A: %d", ship.at.x, ship.at.y, ship.at.z, groundHeight(ship.at.z, ship.at.x));
        drawText(s, 0, 0);
        sprintf(s, "X: %x Y: %x Z: %x A: %x", ship.at.x, ship.at.y, ship.at.z, groundHeight(ship.at.z, ship.at.x));
        drawText(s, 0, 7);
        sprintf(s, "Tuning nav point : %d", n + 1);
        drawText(s, 0, 14);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, screenWidth - 90, 0);
        flipFrame();
        now = getTime();
        shipFlies = 0;
        frameTime = (now - time) / 18;
        time = now;
        processPlayerShip();
        if (keys[57]) {                     /* space */
            keys[57] = 0;
            x = ship.at.x;
            z = ship.at.z;
            y = groundHeight(z, x);
            x = x << 4 >> 4;
            y = y << 4 >> 4;
            z = z << 4 >> 4;
            goals[n].at.x = x;
            goals[n].at.y = y;
            goals[n].at.z = z;
        }
        if (keys[34]) {                     /* G */
            keys[34] = 0;
            i = askJumpToNav();
            if (i != -1)
                n = i;
        }
    } while (!keys[1]);
    briefing = 0;
    waitNoKey();
}

/* The list of the navigation points; what a digit does is in the menu */
void navEditor(void)
{
    char s[80], task[80];
    VEC at;
    int i, key, answer, x, z;
    HMENU newMenu;

    waitNoKey();
    briefing = 1;
    toolMenu = 11;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(184));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    do {
        waitIdle();
        markRoute();
        clearFrame();
        drawText("Current Mission : ", 0, 0);
        for (i = 0; i < goalCount; i++) {
            if (!strlen(goals[i].name))
                sprintf(goals[i].name, "No description");
            switch (goals[i].kind) {
            case GOAL_TARGET:
                sprintf(task, "Strike %d target(s)", goals[i].goal.count);
                break;
            case GOAL_TUNNEL:
                sprintf(task, "Tunnel entrance : ", (char *)&goals[i].goal);
                break;
            case GOAL_CHECKPOINT:
                sprintf(task, "Check point");
                break;
            case GOAL_JUMP_ZONE:
                sprintf(task, "Jump zone");
                break;
            case GOAL_EXIT:
                sprintf(task, "Tunnel exit");
                break;
            case GOAL_BOSS:
                sprintf(task, "Boss, Enemy # : %d", goals[i].goal.count);
                break;
            case GOAL_START:
                sprintf(task, "Start");
                break;
            }
            x = computeGridX(goals[i].at.x);
            z = computeGridZ(goals[i].at.z);
            sprintf(s, "Nav %d : Sector %d,%d : %s", i + 1, x, z, task);
            drawText(s, 0, 14 + i * 7);
        }
        flipFrame();
        key = toupper((char)getKey());
        switch (key) {
        case '1':
            editNavPoint();
            break;
        case '2':
            deleteNavPoint();
            break;
        case '3':
            moveNavPoint();
            break;
        case '4':
            insertNavPoint();
            break;
        case '5':
            tuneNavPoint();
            break;
        case '6':
            switchCheckpointToTarget();
            break;
        case 'V':
            pickOnMap("", 0, 1);
            break;
        }
        if (key == 27) {
            answer = askSaveChanges();
            if (answer == 1)
                saveNav(currentLevel.files[7]);
            if (answer == 2)
                key = 0;
        }
    } while (key != 27);
    clearFrame();
    waitNoKey();
    briefing = 0;
    toolMenu = 0;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
}

/* The space bar puts a power-up where the ship is; [ and ] choose its kind */
void placePowerUps(void)
{
    char s[80];
    POWERUP powerUp;
    BOX box;
    int i, size, time, now, x, y, z, answer;

    briefing = 1;
    size = -1;
    newPowerUpKind = 0;
    if (levelKind != 1) {
        ship.at.x = 0;
        ship.at.y = skyHeight - 4096;
        ship.at.z = 0;
    } else {
        ship.at.x = 0;
        ship.at.y = 0;
        ship.at.z = 0;
        for (i = 0; i < tunnelSections[0].sideCount; i++) {
            ship.at.x += tunnelSections[0].corners[i].x << 8;
            ship.at.y += tunnelSections[0].corners[i].y << 8;
        }
        ship.at.x = ship.at.x / tunnelSections[0].sideCount + (tunnelSections[0].x << 8);
        ship.at.y = ship.at.y / tunnelSections[0].sideCount + (tunnelSections[0].y << 8);
    }
    time = getTime();
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        if (size == -1) {
            box = computeModelSize(powerUpModels[newPowerUpKind]);
            size = box.size;
        }
        if (levelKind != 1)
            setEditView();
        else {
            ship.pitch = 0;
            ship.bank = 0;
            ship.heading = 0;
            editX = 0;
            editY = 0;
            editZ = size * 2;
        }
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        x = computeGridX(ship.at.x);
        z = computeGridZ(ship.at.z);
        sprintf(s, "XP : %d, ZP : %d", x, z);
        drawText(s, 0, screenHeight - 7);
        powerUp.at.x = ship.at.x;
        powerUp.at.z = ship.at.z;
        if (levelKind != 1)
            powerUp.at.y = groundHeight(powerUp.at.z, powerUp.at.x);
        else
            powerUp.at.y = ship.at.y;
        powerUp.kind = newPowerUpKind;
        powerUp.size = size;
        drawPowerUp((int *)&powerUp);
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        sprintf(s, "Powerup type : %s", powerUpNames[newPowerUpKind]);
        drawText(s, 0, 0);
        flipFrame();
        now = getTime();
        shipFlies = 0;
        frameTime = (now - time) / 18;
        time = now;
        processPlayerShip();
        if (keys[57]) {                     /* space */
            keys[57] = 0;
            x = ship.at.x;
            z = ship.at.z;
            if (levelKind != 1)
                y = groundHeight(z, x);
            else
                y = ship.at.y;
            x = x << 4 >> 4;
            y = y << 4 >> 4;
            z = z << 4 >> 4;
            powerUps[powerUpCount].at.x = x;
            powerUps[powerUpCount].at.y = y;
            powerUps[powerUpCount].at.z = z;
            powerUps[powerUpCount].kind = newPowerUpKind;
            powerUpCount++;
        }
        if (keys[27]) {
            keys[27] = 0;
            size = -1;
            newPowerUpKind++;
            if (newPowerUpKind >= 12)
                newPowerUpKind = 0;
        }
        if (keys[26]) {
            keys[26] = 0;
            newPowerUpKind--;
            size = -1;
            if (newPowerUpKind < 0)
                newPowerUpKind = 11;
        }
        if (keys[34]) {                     /* G */
            keys[34] = 0;
            askJumpToNav();
        }
        if (keys[1]) {
            answer = askSaveChanges();
            if (answer == 1)
                savePowerUp(currentLevel.files[12]);
            keys[1] = answer != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
}

/* [ and ] go from one power-up to the next, the space bar changes its kind, D deletes it */
void editPowerUps(void)
{
    char s[80];
    int n, i, time, now;

    briefing = 1;
    time = getTime();
    n = 0;
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        if (levelKind != 1) {
            ship.at.x = powerUps[n].at.x;
            ship.at.z = powerUps[n].at.z;
            setEditView();
        } else {
            ship.pitch = 0;
            ship.bank = 0;
            ship.heading = 0;
            ship.at.x = powerUps[n].at.x;
            ship.at.y = powerUps[n].at.y;
            ship.at.z = powerUps[n].at.z - powerUps[n].size * 2;
        }
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        if (levelKind != 1)
            drawGround();
        else
            drawTunnel();
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        sprintf(s, "Current Powerup : %s", powerUpNames[powerUps[n].kind]);
        drawText(s, 0, 0);
        sprintf(s, "Sector : %d,%d", computeGridX(ship.at.x), computeGridZ(ship.at.z));
        drawText(s, 0, 7);
        sprintf(s, "Total number of powerups : %d", powerUpCount);
        drawText(s, 0, 14);
        flipFrame();
        now = getTime();
        frameTime = (now - time) / 18;
        time = now;
        shipFlies = 0;
        processPlayerShip();
        if (keys[27]) {
            n++;
            keys[27] = 0;
            if (n >= powerUpCount)
                n = 0;
        }
        if (keys[26]) {
            n--;
            keys[26] = 0;
            if (n < 0) {
                n = powerUpCount - 1;
                if (n < 0)
                    n = 0;
            }
        }
        if (keys[32]) {                     /* D */
            keys[32] = 0;
            if (powerUpCount > 0) {
                for (i = n; i < powerUpCount - 1; i++)
                    powerUps[i] = powerUps[i + 1];
                powerUpCount--;
            }
            if (n >= powerUpCount)
                n = powerUpCount - 1;
        }
        if (keys[57]) {                     /* space */
            keys[57] = 0;
            powerUps[n].kind++;
            if (powerUps[n].kind >= 12)
                powerUps[n].kind = 0;
        }
        if (keys[1]) {
            i = askSaveChanges();
            if (i == 1)
                savePowerUp(currentLevel.files[12]);
            keys[1] = i != 2;
        }
    } while (!keys[1]);
    waitNoKey();
    briefing = 0;
}

/* The animated textures: each has a name, how many frames, the time of one, and the frames' names */
void textureAnimEditor(void)
{
    char s[80], question[80];
    TEXTUREANIM *anim;
    float seconds;
    int n, i, key, answer, count;

    n = 0;
    do {
        waitIdle();
        clearFrame();
        if (!textureAnimCount)
            drawText("Press N to add an animation", 0, 0);
        else {
            sprintf(s, "Texture animation %d of %d", n + 1, textureAnimCount);
            drawText(s, 0, 0);
            anim = &textureAnims[n];
            sprintf(s, "A. Base name : %s", anim->name);
            drawText(s, 0, 14);
            sprintf(s, "B. Number of frames : %d", anim->count);
            drawText(s, 0, 21);
            sprintf(s, "C. Time per frame : %f", anim->time / 65536.0);
            drawText(s, 0, 28);
            for (i = 0; i < anim->count; i++) {
                sprintf(s, "%c. Frame %d : %s", i + '1', i, anim->frames[i]);
                drawText(s, 0, 35 + i * 7);
            }
        }
        flipFrame();
        key = toupper((char)getKey());
        switch (key) {
        case 'A':
            getString(s, 20, 0, 140, "Enter in base name: ");
            if (strlen(s))
                strcpy(anim->name, s);
            break;
        case 'B':
            getString(s, 10, 0, 140, "Enter in frame count: ");
            count = atoi(s);
            if (count > 1 && count < 9)
                anim->count = count;
            break;
        case 'C':
            getString(s, 10, 0, 140, "Enter in time in seconds: ");
            seconds = atof(s);
            if (seconds >= 0.1 && seconds <= 10.0)
                anim->time = seconds * 65536.0f;
            break;
        case 'N':
            clearFrame();
            getString(s, 1, 0, 0, "Add new record? (Y/N)");
            if (toupper(s[0]) == 'Y') {
                n = textureAnimCount;
                textureAnimCount++;
                textureAnims[n].count = 0;
                sprintf(textureAnims[n].name, "NULL.RAW");
                textureAnims[n].time = 0x4000;
            }
            break;
        case 'D':
            clearFrame();
            getString(s, 1, 0, 0, "Delete Record? (Y/N)");
            if (toupper(s[0]) == 'Y') {
                for (i = n; i < textureAnimCount - 1; i++)
                    textureAnims[i] = textureAnims[i + 1];
                textureAnimCount--;
                if (n >= textureAnimCount)
                    n = textureAnimCount - 1;
                if (n < 0)
                    n = 0;
            }
            break;
        case '[':
            n++;
            if (n >= textureAnimCount)
                n = 0;
            break;
        case ']':
            n--;
            if (n < 0)
                n = textureAnimCount - 1;
            break;
        }
        if (key >= '1' && key <= '8') {
            sprintf(question, "Enter in texture %c : ", key);
            getString(s, 20, 0, 140, question);
            if (strlen(s))
                strcpy(anim->frames[key - '1'], s);
        }
        if (key == 27) {
            answer = askSaveChanges();
            if (answer == 1)
                writeTextureAnim(currentLevel.files[13]);
            if (answer == 2)
                key = 0;
        }
    } while (key != 27);
    clearFrame();
    getString(s, 1, 0, 0, "Save changes (Y/N)?");
    if (toupper(s[0]) == 'Y')
        writeTextureAnim(currentLevel.files[13]);
}

/* The whole ground from above, dark and light by height, with the tunnels' entrances (TS) and exits (TE).
   Gives the place clicked on */
VEC viewTunnelMap(char *message)
{
    char s[80], *map;
    VEC clicked, at;
    int top, showTunnels, i, x, y;

    top = 0;
    showTunnels = 1;
    map = malloc(65536);
    if (!map)
        error("Not enough memory to continue.");
    memcpy(map, groundHeights, 65536);
    for (i = 0; i < 65536; i++)
        map[i] /= (char)8;
    waitNoKey();
    do {
        waitIdle();
        clearFrame();
        x = mouseX;
        if (x > 255)
            x = 255;
        y = mouseY + top;
        if (y > 255)
            y = 255;
        y = 255 - y;
        sprintf(s, "Sect %d,%d", x, y);
        drawText(s, 257, 0);
        drawText("Click on :", 257, 14);
        drawText(message, 257, 21);
        for (i = 0; i < screenHeight; i++)
            memcpy(frameBuffer + screenWidth * i, map + (255 - top - i) * 256, 256);
        if (!mouseY) {
            top--;
            if (top < 0)
                top = 0;
        }
        if (screenHeight - mouseY == 1) {
            top++;
            if (top > 256 - screenHeight)
                top = 256 - screenHeight;
        }
        if (showTunnels)
            for (i = 0; i < tunnelCount; i++) {
                at = getGridSquare(tunnelFiles[i].from.x, tunnelFiles[i].from.z);
                x = at.x & 255;
                y = 255 - (at.z & 255) - top;
                sprintf(s, "TS%d", i + 1);
                if (y >= 0 && y < screenHeight - 7) {
                    drawText(s, x, y);
                    penColor = 48;
                    drawPixel(x, y);
                }
                at = getGridSquare(tunnelFiles[i].to.x, tunnelFiles[i].to.z);
                x = at.x & 255;
                y = 255 - (at.z & 255) - top;
                sprintf(s, "TE%d", i + 1);
                if (y >= 0 && y < screenHeight - 7) {
                    drawText(s, x, y);
                    penColor = 48;
                    drawPixel(x, y);
                }
            }
        if (keys[57]) {                     /* space */
            keys[57] = 0;
            showTunnels = 1 - showTunnels;
        }
        readMouse();
        displayMouse();
        flipFrame();
    } while (!keys[1] && mouseQueueEnd == mouseQueueStart);
    clicked.x = (mouseQueue[mouseQueueStart].x << 20) + 0x80000;
    clicked.y = 0;
    clicked.z = 0xff80000 - (mouseQueue[mouseQueueStart].y + top << 20);
    waitNoKey();
    free(map);
    return clicked;
}

/* Asks for a new tunnel's name and ends, and makes its files */
void createTunnel(void)
{
    char s[80], *part;
    VEC at;
    TUNNEL tunnel;

    clearFrame();
    getString(s, 20, 0, 0, "Enter new tunnel name (8 chars. max)");
    if (!strlen(s))
        return;
    part = strrchr(s, '.');
    if (part)
        *part = 0;
    strcat(s, ".lvl");
    strcpy(tunnel.name, s);
    at = pickOnMap("Choose tunnel entrance", 0, 0);
    tunnel.from.x = at.x;
    tunnel.from.z = at.z;
    at = pickOnMap("Choose tunnel exit", 0, 0);
    tunnel.to.x = at.x;
    tunnel.to.z = at.z;
    sprintf(tunnel.startClosedTexture, "DBROWN.RAW");
    sprintf(tunnel.startOpenTexture, "DENTER.RAW");
    sprintf(tunnel.finishClosedTexture, "DBROWN.RAW");
    sprintf(tunnel.finishOpenTexture, "DENTER.RAW");
    tunnel.startLogic = 0;
    tunnel.finishLogic = 0;
    tunnel.toChamber = 0;
    tunnelFiles[tunnelCount++] = tunnel;
    createLevelFiles(s, 1);
}

void deleteTunnel(void)
{
    char s[80];
    int i, n;

    if (tunnelCount < 1)
        return;
    getString(s, 10, 0, 0, "Enter tunnel # to delete: ");
    if (strlen(s)) {
        n = atoi(s) - 1;
        if (n >= 0 && n < tunnelCount) {
            for (i = n; i < tunnelCount - 1; i++)
                tunnelFiles[i] = tunnelFiles[i + 1];
            tunnelCount--;
        }
    }
}

/* Flies to where a tunnel's entrance or exit must be; the space bar puts it there */
void moveTunnel(void)
{
    char s[80];
    CAMERA camera;
    VEC step;
    int n, end, x, y, z, time, now;

    getString(s, 10, 0, 0, "Move which tunnel: ");
    if (!strlen(s))
        return;
    n = atoi(s) - 1;
    if (n < 0 || n >= tunnelCount)
        return;
    getString(s, 10, 0, 7, "Enter (1) for Entrance or (2) for Exit");
    if (!strlen(s))
        return;
    if (s[0] == '1')
        end = 0;
    else if (s[0] == '2')
        end = 1;
    else
        return;
    ship.at.y = skyHeight - 4096;
    ship.at.x = goals[0].at.x;
    ship.at.z = goals[0].at.z;
    briefing = 1;
    time = getTime();
    do {
        waitIdle();
        cockpitMode = 0;
        chaseView = 0;
        shipFlies = 0;
        crossHairFlag = 0;
        viewA = 0;
        viewB = -65535;
        viewC = 0;
        setEditView();
        initKeyBuffer();
        setCamera();
        drawSky();
        clearObjects();
        moveEnemies();
        processPowerUp();
        drawGround();
        camera.at.x = ship.at.x;
        camera.at.z = ship.at.z;
        camera.at.y = groundHeight(camera.at.z, camera.at.x);
        setPlace((int *)&camera);
        step.x = 0x40000;
        step.y = 0;
        step.z = 0;
        worldToView(0, &step);
        step.x = -step.x;
        worldToView(1, &step);
        step.x = 0;
        step.z = 0x40000;
        worldToView(2, &step);
        step.z = -step.z;
        worldToView(3, &step);
        penColor = 31;
        drawLine3D(vertices[0], vertices[1]);
        drawLine3D(vertices[2], vertices[3]);
        cockpitMode = 0;
        displayMap();
        chaseView = 0;
        drawShip();
        sprintf(s, "X: %d Y: %d Z: %d A: %d", ship.at.x, ship.at.y, ship.at.z, groundHeight(ship.at.z, ship.at.x));
        drawText(s, 0, 0);
        if (!end)
            sprintf(s, "Tunnel : %d, Press space to plunk entrance", n + 1);
        else
            sprintf(s, "Tunnel : %d, Press space to plunk exit", n + 1);
        drawText(s, 0, 7);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, screenWidth - 90, 0);
        flipFrame();
        now = getTime();
        shipFlies = 0;
        frameTime = (now - time) / 18;
        time = now;
        processPlayerShip();
        if (keys[57]) {                     /* space */
            keys[57] = 0;
            x = ship.at.x;
            z = ship.at.z;
            y = groundHeight(z, x);
            x = x << 4 >> 4;
            y = y << 4 >> 4;
            z = z << 4 >> 4;
            if (!end) {
                tunnelFiles[n].from.x = x;
                tunnelFiles[n].from.y = y;
                tunnelFiles[n].from.z = z;
            } else {
                tunnelFiles[n].to.x = x;
                tunnelFiles[n].to.y = y;
                tunnelFiles[n].to.z = z;
            }
            keys[1] = 1;
        }
        if (keys[34]) {                     /* G */
            keys[34] = 0;
            askJumpToNav();
        }
    } while (!keys[1]);
    briefing = 0;
    waitNoKey();
}

/* What the ends of a tunnel look like and when they are open */
void editTunnelAttributes(void)
{
    char *ends[] = { "Use ground texture (hidden)", "Remain open", "Remain open, but close for boss", "Close upon entering/exiting" };
    char *answers[] = { "No", "Yes" };
    char s[80];
    TUNNEL *tunnel;
    int n, key;

    getString(s, 10, 0, 0, "Edit attributes of which tunnel: ");
    if (!strlen(s))
        return;
    n = atoi(s) - 1;
    if (n < 0 || n >= tunnelCount)
        return;
    tunnel = &tunnelFiles[n];
    do {
        waitIdle();
        clearFrame();
        sprintf(s, "2. Entrance open texture : %s", tunnel->startOpenTexture);
        drawText(s, 0, 7);
        sprintf(s, "4. Exit open texture : %s", tunnel->finishOpenTexture);
        drawText(s, 0, 21);
        sprintf(s, "5. Entrance logic : %s", ends[tunnel->startLogic]);
        drawText(s, 0, 35);
        sprintf(s, "6. Exit logic : %s", ends[tunnel->finishLogic]);
        drawText(s, 0, 49);
        sprintf(s, "7. Exit into a chamber : %s", answers[tunnel->toChamber]);
        drawText(s, 0, 63);
        flipFrame();
        key = toupper((char)getKey());
        switch (key) {
        case '2':
            getString(s, 16, 0, 140, "Entrance open texture: ");
            if (strlen(s))
                if (fileExists("art", s))
                    strcpy(tunnel->startOpenTexture, s);
                else
                    MessageBox(window, "Invalid texture name (texture not found.)", programName, 0);
            break;
        case '4':
            getString(s, 16, 0, 140, "Exit open texture: ");
            if (strlen(s))
                if (fileExists("art", s))
                    strcpy(tunnel->finishOpenTexture, s);
                else
                    MessageBox(window, "Invalid texture name (texture not found.)", programName, 0);
            break;
        case '5':
            tunnel->startLogic++;
            if (tunnel->startLogic >= 4)
                tunnel->startLogic = 0;
            break;
        case '6':
            tunnel->finishLogic++;
            if (tunnel->finishLogic >= 4)
                tunnel->finishLogic = 0;
            break;
        case '7':
            tunnel->toChamber++;
            tunnel->toChamber &= 1;
            break;
        }
    } while (key != 27);
    waitNoKey();
}

/* The list of the tunnels; what a digit does is in the menu */
void tunnelEditor(void)
{
    char s[80];
    VEC from, to;
    TUNNEL *tunnel;
    int i, key, answer;
    HMENU newMenu;

    waitNoKey();
    briefing = 1;
    toolMenu = 4;
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(183));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    do {
        waitIdle();
        clearFrame();
        drawText("Available tunnels : ", 0, 0);
        for (i = 0; i < tunnelCount; i++) {
            tunnel = &tunnelFiles[i];
            from = getGridSquare(tunnel->from.x, tunnel->from.z);
            to = getGridSquare(tunnel->to.x, tunnel->to.z);
            sprintf(s, "%d: %s from %d,%d, to %d,%d  ", i + 1, tunnel->name, from.x & 255, from.z & 255, to.x & 255, to.z & 255);
            drawText(s, 0, 14 + i * 7);
        }
        flipFrame();
        key = toupper((char)getKey());
        switch (key) {
        case '1':
            createTunnel();
            break;
        case '2':
            deleteTunnel();
            break;
        case '3':
            moveTunnel();
            break;
        case '4':
            editTunnelAttributes();
            break;
        case 'V':
            viewTunnelMap("View map");
            break;
        }
        if (key == 27) {
            answer = askSaveChanges();
            if (answer == 1)
                writeTunnelList(currentLevel.files[14]);
            if (answer == 2)
                key = 0;
        }
    } while (key != 27);
    loadTunnelList(currentLevel.files[14]);
    waitNoKey();
    newMenu = LoadMenu(instance, MAKEINTRESOURCE(MAIN_MENU));
    SetMenu(window, newMenu);
    DestroyMenu(menu);
    menu = newMenu;
    toolMenu = 0;
    briefing = 0;
}

void emptyTunnelTool(void)
{
}

/* A block of five by five squares: a house, sometimes with a yard, and a street on two sides. Towards the middle
   of the city the houses are taller */
void makeCityBlock(int x, int z)
{
    int i, j, wall, roof, dx, dz, steps, height, place;

    wall = rand() * 15 / 32767 + 10;
    roof = rand() * 13 / 32767 + 25;
    dx = x & 127;
    dz = z & 127;
    if (dx > 64)
        dx = 127 - dx;
    if (dz > 64)
        dz = 127 - dz;
    steps = sqrt(dz * dz + dx * dx) * 2.0;
    height = fixMul(rand() * 2, steps) + 96;
    for (i = 1; i < 4; i++)
        for (j = 1; j < 4; j++)
            blockHeights[i][j] = height;
    if (!(x & 1) && !(z & 1)) {
        if (rand() > 0x3fff)
            blockHeights[2][2] += rand() * 31 / 32767;
    } else {
        blockHeights[0][0] = 0;
        blockHeights[4][0] = 0;
        blockHeights[0][4] = 0;
        blockHeights[4][4] = 0;
    }
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            blockTextures[i][j] = roof;
    blockTextures[0][0] = 0;
    blockTextures[3][0] = 0;
    blockTextures[0][3] = 0;
    blockTextures[3][3] = 0;
    if (!(x & 1) && !(z & 1) && rand() <= 24000) {
        for (i = 0; i < 4; i++) {
            for (j = 0; j < 4; j++)
                blockTextures[i][j] = wall;
            blockTextures[1][1] = 0;
            blockTextures[1][2] = 0;
            blockTextures[2][1] = 0;
            blockTextures[2][2] = 0;
        }
    } else {
        blockTextures[0][1] = wall;
        blockTextures[0][2] = wall;
        blockTextures[1][0] = wall;
        blockTextures[2][0] = wall;
        blockTextures[1][3] = wall;
        blockTextures[2][3] = wall;
        blockTextures[3][1] = wall;
        blockTextures[3][2] = wall;
    }
    blockTextures[0][4] = 3;
    blockTextures[1][4] = 3;
    blockTextures[2][4] = 3;
    blockTextures[3][4] = 3;
    blockTextures[4][0] = 4;
    blockTextures[4][1] = 4;
    blockTextures[4][2] = 4;
    blockTextures[4][3] = 4;
    blockTextures[4][4] = 5;
    if ((x ^ z) & 1) {
        blockTextures[0][0] = 6;
        blockTextures[0][3] = 9;
        blockTextures[3][0] = 7;
        blockTextures[3][3] = 8;
    }
    for (dz = 0; dz < 5; dz++)
        for (dx = 0; dx < 5; dx++) {
            place = (z + dz) * 256 + x + dx;
            groundHeights[place] = blockHeights[dz][dx];
            groundTextures[place] = blockTextures[dz][dx];
        }
}

/* A city over the whole ground */
void makeRandomCity(void)
{
    char s[80];
    int i, x, z;

    clearFrame();
    getString(s, 1, 0, 0, "Make a random city (Y/N)? ");
    if (toupper(s[0]) != 'Y')
        return;
    groundTextureCount = 38;
    for (i = 0; i < 38; i++)
        groundTextureTable[i].changed = 0;
    sprintf(groundTextureTable[0].name, "GIRDER.RAW");
    sprintf(groundTextureTable[1].name, "BSIDE1.RAW");
    sprintf(groundTextureTable[2].name, "BSIDE2.RAW");
    sprintf(groundTextureTable[3].name, "LFTINT.RAW");
    sprintf(groundTextureTable[4].name, "BOTINT.RAW");
    sprintf(groundTextureTable[5].name, "INT.RAW");
    sprintf(groundTextureTable[6].name, "CORNER3.RAW");
    sprintf(groundTextureTable[7].name, "CORNER2.RAW");
    sprintf(groundTextureTable[8].name, "CORNER.RAW");
    sprintf(groundTextureTable[9].name, "CORNER4.RAW");
    sprintf(groundTextureTable[10].name, "bild8.RAW");
    sprintf(groundTextureTable[11].name, "bldbnd3.RAW");
    sprintf(groundTextureTable[12].name, "bldbnda.RAW");
    sprintf(groundTextureTable[13].name, "bldbndb.RAW");
    sprintf(groundTextureTable[14].name, "bldbndc.RAW");
    sprintf(groundTextureTable[15].name, "bldbndx.RAW");
    sprintf(groundTextureTable[16].name, "bldgrvaq.RAW");
    sprintf(groundTextureTable[17].name, "bside.RAW");
    sprintf(groundTextureTable[18].name, "bside2.RAW");
    sprintf(groundTextureTable[19].name, "buildf02.RAW");
    sprintf(groundTextureTable[20].name, "nubld07.RAW");
    sprintf(groundTextureTable[21].name, "nubld11.RAW");
    sprintf(groundTextureTable[22].name, "nubld13.RAW");
    sprintf(groundTextureTable[23].name, "scrape5.RAW");
    sprintf(groundTextureTable[24].name, "scrape6.RAW");
    sprintf(groundTextureTable[25].name, "citop.RAW");
    sprintf(groundTextureTable[26].name, "droof1.RAW");
    sprintf(groundTextureTable[27].name, "droof2.RAW");
    sprintf(groundTextureTable[28].name, "droofp02.RAW");
    sprintf(groundTextureTable[29].name, "droofp04.RAW");
    sprintf(groundTextureTable[30].name, "droofp08.RAW");
    sprintf(groundTextureTable[31].name, "landing5.RAW");
    sprintf(groundTextureTable[32].name, "landing6.RAW");
    sprintf(groundTextureTable[33].name, "landpad4.RAW");
    sprintf(groundTextureTable[34].name, "landrgd.RAW");
    sprintf(groundTextureTable[35].name, "litsky.RAW");
    sprintf(groundTextureTable[36].name, "roof4.RAW");
    sprintf(groundTextureTable[37].name, "roof5.RAW");
    memset(groundHeights, 0, 65536);
    memset(groundTextures, 0, 65536);
    for (z = 0; z < 251; z += 5)
        for (x = 0; x < 251; x += 5)
            makeCityBlock(x, z);
}
