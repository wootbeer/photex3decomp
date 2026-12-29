#include "game.h"
#include <ctype.h>
#include <direct.h>
#undef toupper

/* The File Manager, a tool of the makers without an item in the menu: puts levels into a .POD, unpacks one, lists a mission */
#define POD_NAMES 4096

typedef struct { int count; char title[80]; } PODHEADER;
typedef struct { char name[32]; int size, offset; } PODENTRY;

int podNameCount;
char podNames[POD_NAMES][32];
PODENTRY podEntries[POD_NAMES];
FILE *podList;

/* What the game needs without any level */
char *startupModels[] = {
    "sphere.bin", "rectangl.bin", "jaw1.bin", "jaw2.bin", "beam.bin", "cube.bin", "ship.bin", "target.bin",
    "cockmdl.bin", "cocksimp.bin", "missile.bin", "smoke.bin", "power1.bin", "laser.bin", "laser3.bin", "laser4.bin",
    "laser5.bin", "laser6.bin", "laser7.bin", "laser8.bin", "laser9.bin", "powerant.bin", "powervis.bin",
    "powershe.bin", "powermis.bin", "powercan.bin", "fireball.bin", "globe.bin", "iris.bin", "blade.bin",
    "fanbody.bin", "powerpla.bin", "powerfir.bin", "powergmi.bin", "powerinv.bin", "powerlas.bin", "powersup.bin",
    "powerzap.bin", "navtarg.bin", "frag1.bin", "frag2.bin", "frag3.bin", "chunk.bin", "pipe.bin", "aliensh.bin",
    "bullet.bin", "jump-pnt.bin", "wboss1.bin", "wboss2.bin", "wboss3.bin", "wboss4.bin", "wboss5.bin", "wboss6.bin",
    "wboss7.bin", "wboss8.bin", "bradmis.bin", "shell.bin"
};
char *startupPictures[] = {
    "lasr1.raw", "pulse1.raw", "pball1.raw", "pball2.raw", "pball3.raw", "pball4.raw", "miss.raw", "gidmis.raw",
    "tripmis1.raw", "shld.raw", "invis.raw", "shld1.raw", "infobar.raw", "sheild0.raw", "sheild1.raw", "sheild2.raw",
    "sheild3.raw", "title.raw", "mapback.raw", "electri3.raw", "electri2.raw", "electri1.raw", "electri0.raw",
    "miswing.raw", "exp1.raw", "exp2.raw", "vel2.raw", "trilogo.raw", "trilogo.act", "brief.raw", "bigex1.raw",
    "bigex2.raw", "bigex3.raw", "bigex4.raw", "bigex5.raw", "bigex6.raw", "bigex7.raw", "bigex8.raw", "bigex9.raw",
    "bigex10.raw", "bigex11.raw", "bigex12.raw", "bigex13.raw", "bigex14.raw", "bigex15.raw", "bigex16.raw",
    "blast1.raw", "blast2.raw", "blast3.raw", "blast4.raw", "blast5.raw", "blast6.raw", "blast7.raw", "blast8.raw",
    "blast9.raw", "blast10.raw", "blast11.raw", "blast12.raw", "blast13.raw", "blast14.raw", "blast15.raw",
    "blast16.raw", "credits.raw", "boss0.raw", "boss1.raw", "check0.raw", "check1.raw", "entun0.raw", "entun1.raw",
    "extun0.raw", "extun1.raw", "jump0.raw", "jump1.raw", "targ0.raw", "targ1.raw", "puff1.raw", "puff2.raw",
    "puff3.raw", "puff4.raw", "shadow.raw", "savesc.raw", "bfirj0.raw", "bfirj1.raw", "bfirj2.raw", "bfirj3.raw",
    "firbal0.raw", "firbal1.raw", "firbal2.raw", "firbal3.raw", "atm0.raw", "atm1.raw", "atm2.raw", "atm3.raw",
    "inst.raw", "billow1.raw", "billow2.raw", "billow3.raw", "billow4.raw", "billow5.raw", "billow6.raw",
    "billow7.raw", "billow8.raw", "billow9.raw", "billow10.raw", "billow11.raw", "billow12.raw", "billow13.raw",
    "billow14.raw", "billow15.raw", "billow16.raw", "publish.raw", "statbar.raw", "mplanet.raw", "order1.raw",
    "order2.raw", "order3.raw", "order4.raw", "order5.raw", "order6.raw", "order7.raw", "help1.raw", "help2.raw",
    "help3.raw", "help4.raw", "help5.raw", "help6.raw", "help7.raw", "svga1.raw", "planet.raw", "reg1.raw",
    "reg2.raw"
};
char *startupPalettes[] = {
    "publish.act", "vga.act", "reg1.act", "reg2.act"
};
char *startupTables[] = {
    "vga.lte", "vga.mix", "vga.map"
};
char *startupFonts[] = {
    "font.bin", "font.ndx", "tvsw.bin", "tvreg.bin"
};
char *startupSounds[] = {
    "EXP1.WAV", "EXP2.WAV", "EXP3.WAV", "EXP4.WAV", "EXP5.WAV", "GROUND.WAV", "INTRO.WAV", "LASER.WAV", "MISSILE.WAV",
    "SCRAPE.WAV", "POWER-1.WAV", "ELECTRIC.WAV", "KNOCK.WAV", "SCREAM1.WAV", "SCREAM2.WAV", "SCREAM3.WAV",
    "FLYBY56.WAV", "FLYBY60.WAV", "FLYBY80.WAV", "FLYBY81.WAV", "LASER2.WAV", "LASER3.WAV", "LASER4.WAV",
    "LASER5.WAV", "LASER6.WAV", "LASER7.WAV", "LASER8.WAV", "BLAST4.WAV", "WARNING.WAV", "WHIZ3.WAV", "BLAST7.WAV",
    "ENGINE4.WAV", "SHUT-DN7.WAV"
};
char *startupMusic[] = {
    "sex.mod"
};
char *startupDemos[] = {
    "demo1.dmo", "demo2.dmo", "demo3.dmo"
};

/* Writes the .RAW of a texture down with its palette, and the texture's own palette if it has one */
void listTexture(char *name)
{
    char s[80], *extension;
    FILE *f;

    fprintf(podList, "ART\\%s,%s\n", name, currentLevel.files[2]);
    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("Invalid texture name (texture not found.)");
    sprintf(extension, ".ACT");
    f = openFile("art", s, "rb");
    if (f) {
        fclose(f);
        fprintf(podList, "ART\\%s\n", s);
    }
}

/* The textures of a model, or the models of an animated one and theirs */
void listModel(int *command)
{
    int i, *model;
    char *name;

    if (command[0] == 32) {
        for (i = 0; i < command[2]; i++) {
            name = (char *)(command + 6 + i * 4);
            model = loadModel(name);
            fprintf(podList, "MODELS\\%s\n", name);
            listModel(model);
            freeModel(model);
        }
        return;
    }
    while (command[0]) {
        if (command[0] == 13)
            listTexture((char *)(command + 2));
        if (command[0] == 29) {
            name = (char *)(command + 7);
            for (i = 0; i < command[2]; i++) {
                listTexture(name);
                name += 32;
            }
        }
        command += modelStructSize(command) / 4;
    }
}

/* Everything the loaded level needs */
void listLevel(void)
{
    char s[80], *extension;
    int i, j;

    fprintf(podList, "LEVELS\\%s\n", listedLevel);
    if (strcmp(currentLevel.briefingFile, "null.txt"))
        fprintf(podList, "DATA\\%s\n", currentLevel.briefingFile);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[0]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[1]);
    fprintf(podList, "ART\\%s\n", currentLevel.files[2]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[3]);
    fprintf(podList, "ART\\%s\n", currentLevel.files[4]);
    fprintf(podList, "ART\\%s\n", currentLevel.files[5]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[6]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[7]);
    fprintf(podList, "MUSIC\\%s\n", currentLevel.files[8]);
    fprintf(podList, "FOG\\%s\n", currentLevel.files[9]);
    fprintf(podList, "FOG\\%s\n", currentLevel.files[10]);
    fprintf(podList, "DATA\\%s\n", currentLevel.storyText);
    fprintf(podList, "DATA\\%s\n", currentLevel.endStoryText);
    strcpy(s, currentLevel.files[2]);
    extension = strchr(s, '.');
    if (!extension)
        error("Invalid .ACT file specified in .LVL file.");
    sprintf(extension, ".mix");
    fprintf(podList, "FOG\\%s\n", s);
    strcpy(s, currentLevel.files[2]);
    extension = strchr(s, '.');
    if (!extension)
        error("Invalid .MAP file specified in .LVL file.");
    sprintf(extension, ".map");
    fprintf(podList, "FOG\\%s\n", s);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[11]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[12]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[13]);
    fprintf(podList, "DATA\\%s\n", currentLevel.files[14]);
    for (i = 0; i < goalCount; i++)
        if (goals[i].kind == GOAL_BOSS)
            fprintf(podList, "MUSIC\\%s\n", (char *)goals[i].goal.list);
    for (i = 0; i < enemyTypeCount; i++) {
        fprintf(podList, "MODELS\\%s\n", enemyTypes[i].simpleName);
        fprintf(podList, "MODELS\\%s\n", enemyTypes[i].complexName);
        listModel(enemyTypes[i].simpleModel);
        listModel(enemyTypes[i].complexModel);
        if (enemyTypes[i].fireSound[0])
            fprintf(podList, "SOUND\\%s\n", enemyTypes[i].fireSound);
        if (enemyTypes[i].yellSound[0])
            fprintf(podList, "SOUND\\%s\n", enemyTypes[i].yellSound);
    }
    if (levelKind != 1)
        for (i = 0; i < groundTextureCount; i++)
            listTexture(groundTextureTable[i].name);
    else
        for (i = 0; i < tunnelTextureCount; i++)
            listTexture(tunnelTextureList[i].name);
    for (i = 0; i < textureAnimCount; i++)
        for (j = 0; j < textureAnims[i].count; j++)
            listTexture(textureAnims[i].frames[j]);
}

/* A name that is there already, with another palette or not, doesn't come twice */
void addToPodList(char *name)
{
    char s[80], before[80], *comma;
    int i;

    strcpy(s, name);
    comma = strchr(s, ',');
    if (comma)
        *comma = 0;
    for (i = 0; i < podNameCount; i++) {
        strcpy(before, podNames[i]);
        comma = strchr(before, ',');
        if (comma)
            *comma = 0;
        if (strcmp(s, before) == 0)
            return;
    }
    strcpy(podNames[podNameCount], name);
    podNameCount++;
    if (podNameCount > POD_NAMES)
        error("Too many files in a single .POD.");
}

/* Copies a file into the .POD and gives its size. With small textures one of 256 * 256 is made into 64 * 64 */
int writeIntoPod(char *name, FILE *to)
{
    TEXTURENAME texture;
    char *palette;
    int size, i;
    FILE *f;

    palette = strchr(name, ',');
    if (palette) {
        *palette = 0;
        palette++;
    }
    size = fileSize(0, name);
    if (size == -1)
        return 0;
    if (textureResolution == 0 && size == 65536 && name[0] == 'A' && name[1] == 'R' && name[2] == 'T') {
        if (!palette)
            error("Invalid palette name for texture.");
        loadPalette(palette);
        loadQuickColorMap(palette);
        texture.id = 0;
        strcpy(texture.name, name + 4);
        setTex((int *)&texture);
        textureU /= 65536;
        textureV /= 65536;
        for (i = 0; i < 64; i++)
            fwrite(texturePage + ((textureV + i) << 8) + textureU, 1, 64, to);
        return 4096;
    }
    f = fopen(name, "rb");
    if (!f) {
        f = openFile("", name, "rb");
        if (!f)
            return 0;
    }
    for (i = 0; i < size; i++)
        putc(getc(f), to);
    fclose(f);
    return size;
}

/* Makes a .POD of what is in level.lst. smallTextures: 'Y', but askPodName gives a 1 for it, so they are never made small */
void buildPod(char *name, char *title, int smallTextures)
{
    char s[80];
    PODHEADER header;
    FILE *f;
    int i, j, n;
    FILE *listFile;
    int offset, size;

    if (smallTextures == 'Y') {
        if (textureResolution) {
            textureResolution = 0;
            killTexture();
            initTexture();
        }
    } else if (!textureResolution) {
        textureResolution = 1;
        killTexture();
        initTexture();
    }
    podNameCount = 0;
    listFile = fopen("level.lst", "rt");
    if (!listFile)
        error("Error while attempting to create .POD file.");
    do {
        n = fscanf(listFile, "%s\n", s);
        if (n != -1) {
            for (i = 0; i < strlen(s); i++)
                s[i] = toupper(s[i]);
            addToPodList(s);
        }
    } while (n != -1);
    fclose(listFile);
    for (i = 0; i < podNameCount - 1; i++)
        for (j = i + 1; j < podNameCount; j++)
            if (strcmp(podNames[i], podNames[j]) > 0) {
                strcpy(s, podNames[i]);
                strcpy(podNames[i], podNames[j]);
                strcpy(podNames[j], s);
            }
    listFile = fopen("mark.bat", "wt");
    if (!listFile)
        error("Error while attempting to create .POD file.");
    for (i = 0; i < podNameCount; i++)
        fprintf(listFile, "copy /y \\vox\\vox\\test\\%s %s\n", podNames[i], podNames[i]);
    fclose(listFile);
    memset(&header, 0, sizeof(header));
    memset(podEntries, 0, sizeof(podEntries));
    f = fopen(name, "wb");
    if (f) {
        header.count = podNameCount;
        strcpy(header.title, title);
        fwrite(&header, 1, sizeof(header), f);
        for (i = 0; i < podNameCount; i++) {
            char *comma;

            strcpy(podEntries[i].name, podNames[i]);
            comma = strchr(podEntries[i].name, ',');
            if (comma)
                *comma = 0;
        }
        fwrite(podEntries, podNameCount, sizeof(PODENTRY), f);
        offset = podNameCount * sizeof(PODENTRY) + sizeof(header);
        for (i = 0; i < podNameCount; i++) {
            clearFrame();
            drawText(podNames[i], 0, 0);
            flipFrame();
            size = writeIntoPod(podNames[i], f);
            podEntries[i].size = size;
            podEntries[i].offset = offset;
            offset += size;
        }
        fclose(f);
        f = fopen(name, "rb+");
        if (!f)
            error("Error while attempting to create .POD file.");
        fwrite(&header, 1, sizeof(header), f);
        fwrite(podEntries, podNameCount, sizeof(PODENTRY), f);
        fclose(f);
    }
}

void askPodName(void)
{
    char small[2], name[80], title[80];

    clearFrame();
    getString(name, 20, 0, 0, "Enter name of .POD to build : ");
    getString(title, 79, 0, 14, "Enter volume name : ");
    getString(small, 1, 0, 21, "Compress textures (Y/N) ? ");
    small[0] = toupper(small[0]);
    buildPod(name, title, small[0] == 'Y');
}

/* A level with its tunnels */
void moveLevelIntoPod(void)
{
    char s[80];
    int i;

    clearFrame();
    getString(s, 20, 0, 0, "Enter planet level file : ");
    if (!strchr(s, '.'))
        sprintf(s + strlen(s), ".lvl");
    podList = fopen("level.lst", "wt");
    if (!podList)
        error("Error while attempting to create .POD file.");
    strcpy(listedLevel, s);
    loadLevel(s);
    listLevel();
    for (i = 0; i < tunnelCount; i++) {
        strcpy(listedLevel, tunnelFiles[i].name);
        loadLevel(tunnelFiles[i].name);
        listLevel();
        listTexture(tunnelFiles[i].startOpenTexture);
        listTexture(tunnelFiles[i].finishOpenTexture);
    }
    fclose(podList);
    askPodName();
}

/* All levels of a mission */
void moveMissionIntoPod(void)
{
    char name[80], s[80];
    int i, j, count, planet, stage;
    FILE *f;

    clearFrame();
    getString(name, 20, 0, 0, "Enter mission filename : ");
    podList = fopen("level.lst", "wt");
    if (!podList)
        error("Error while attempting to create .POD file.");
    f = fopen(name, "rt");
    if (!f)
        error("Unable to open specified mission file.");
    fscanf(f, "%d\n", &count);
    fgets(s, 80, f);
    for (i = 0; i < count; i++) {
        fscanf(f, "%d,%d,%s\n", &planet, &stage, name);
        strcpy(listedLevel, name);
        loadLevel(name);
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
    askPodName();
}

/* Unpacks a .POD, or only the folders with the levels, into the folders of this one */
void extractPod(void)
{
    int j;
    FILE *to;
    char levelsOnly[12], path[80];
    FILE *f;
    int i;
    PODHEADER header;
    char directory[20];
    PODENTRY entry;
    char s[80];
    int place, y;

    clearFrame();
    waitNoKey();
    getString(s, 20, 0, 0, "Enter .POD file : ");
    getString(levelsOnly, 1, 0, 7, "Copy only level files? (Y/N) ");
    levelsOnly[0] = toupper(levelsOnly[0]);
    if (!strchr(s, '.'))
        strcat(s, ".POD");
    f = fopen(s, "rb");
    if (!f) {
        strcpy(path, "system\\");
        strcat(path, s);
        strcpy(s, path);
        f = fopen(s, "rb");
        if (!f)
            return;
    }
    fread(&header, 1, sizeof(header), f);
    y = 0;
    mkdir("art");
    mkdir("data");
    mkdir("demo");
    mkdir("fog");
    mkdir("help");
    mkdir("levels");
    mkdir("models");
    mkdir("music");
    mkdir("sound");
    mkdir("startup");
    clearFrame();
    for (i = 0; i < header.count; i++) {
        fread(&entry, 1, sizeof(entry), f);
        sprintf(s, "%s", entry.name);
        drawText(s, 0, y);
        sprintf(s, "%d", entry.size);
        drawText(s, screenWidth / 2, y);
        sprintf(s, "%d", entry.offset);
        drawText(s, screenWidth / 2 + screenWidth / 4, y);
        y += 7;
        flipFrame();
        if (y >= screenHeight - 14) {
            drawText("More...", 0, screenHeight - 8);
            flipFrame();
            y = 0;
            clearFrame();
        }
        for (j = 0; entry.name[j] != '\\'; j++)
            directory[j] = toupper(entry.name[j]);
        directory[j] = 0;
        if (levelsOnly[0] != 'Y' || strcmp(directory, "LEVELS") == 0 || strcmp(directory, "DATA") == 0 || strcmp(directory, "MODELS") == 0) {
            place = ftell(f);
            fseek(f, entry.offset, SEEK_SET);
            to = fopen(entry.name, "wb");
            if (!to) {
                sprintf(s, "Unable to extract file: %s.", entry.name);
                error(s);
            }
            for (j = 0; j < entry.size; j++)
                putc(getc(f), to);
            fclose(to);
            fseek(f, place, SEEK_SET);
        }
    }
    fclose(f);
    drawText("End.", 0, screenHeight - 8);
    flipFrame();
    getKey();
    waitNoKey();
}

/* What the game has without a level */
void moveStartupIntoPod(void)
{
    int i, *model;

    sprintf(currentLevel.files[2], "vga.act");
    podList = fopen("level.lst", "wt");
    if (!podList)
        error("Error while attempting to create .POD file.");
    for (i = 0; i < sizeof(startupModels) / sizeof(startupModels[0]); i++) {
        fprintf(podList, "models\\%s\n", startupModels[i]);
        model = loadModel(startupModels[i]);
        listModel(model);
        freeModel(model);
    }
    for (i = 0; i < sizeof(startupPictures) / sizeof(startupPictures[0]); i++)
        fprintf(podList, "art\\%s\n", startupPictures[i]);
    for (i = 0; i < sizeof(startupPalettes) / sizeof(startupPalettes[0]); i++)
        fprintf(podList, "art\\%s\n", startupPalettes[i]);
    for (i = 0; i < sizeof(startupTables) / sizeof(startupTables[0]); i++)
        fprintf(podList, "fog\\%s\n", startupTables[i]);
    for (i = 0; i < sizeof(startupFonts) / sizeof(startupFonts[0]); i++)
        fprintf(podList, "startup\\%s\n", startupFonts[i]);
    for (i = 0; i < sizeof(startupSounds) / sizeof(startupSounds[0]); i++)
        fprintf(podList, "sound\\%s\n", startupSounds[i]);
    for (i = 0; i < sizeof(startupMusic) / sizeof(startupMusic[0]); i++)
        fprintf(podList, "music\\%s\n", startupMusic[i]);
    for (i = 0; i < sizeof(startupDemos) / sizeof(startupDemos[0]); i++)
        fprintf(podList, "demo\\%s\n", startupDemos[i]);
    fclose(podList);
    askPodName();
}

/* Shows what is in a .POD */
void catalogPod(void)
{
    char s[80];
    PODENTRY entry;
    PODHEADER header;
    FILE *f;
    int y;

    y = 0;
    clearFrame();
    waitNoKey();
    getString(s, 20, 0, 0, "Enter .POD file : ");
    f = fopen(s, "rb");
    if (f) {
        int i;

        fread(&header, 1, sizeof(header), f);
        clearFrame();
        for (i = 0; i < header.count; i++) {
            fread(&entry, 1, sizeof(entry), f);
            sprintf(s, "%s", entry.name);
            drawText(s, 0, y);
            sprintf(s, "%d", entry.size);
            drawText(s, screenWidth / 2, y);
            sprintf(s, "%d", entry.offset);
            drawText(s, screenWidth / 2 + screenWidth / 4, y);
            y += 7;
            if (y >= screenHeight - 14) {
                drawText("More...", 0, screenHeight - 8);
                y = 0;
                flipFrame();
                getKey();
                clearFrame();
            }
        }
        fclose(f);
        drawText("End.", 0, screenHeight - 8);
        flipFrame();
        getKey();
        waitNoKey();
    }
}

/* The enemies, goals, tunnels and power-ups of the loaded level, as text */
void describeLevel(char *name, FILE *f)
{
    int i, j, n;
    ENEMYTYPE *type;
    ENEMY *enemy;

    fprintf(f, "Level Name : %s\n", name);
    fprintf(f, "Background Music : %s\n\n", currentLevel.files[8]);
    fprintf(f, "Enemy Logic Listing for Jamee\n\n");
    for (i = 0; i < enemyTypeCount; i++) {
        n = 0;
        for (j = 0; j < enemyCount; j++)
            if (enemies[j].type == i)
                n++;
        fprintf(f, "Enemy %d :\tCount : %d\tModel : %s\tLogic : %s\n", i, n, enemyTypes[i].complexName, logicNames[enemyTypes[i].logic]);
    }
    fprintf(f, "\n");
    fprintf(f, "Enemy position listing for Jamee\n\n");
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        type = &enemyTypes[enemy->type];
        fprintf(f, "Enemy: %d\tName : %s\tLogic : %s\tLocation : %d,%d\n", i, type->complexName, logicNames[type->logic], computeGridX(enemy->at.x),
            computeGridZ(enemy->at.z));
    }
    fprintf(f, "\n");
    for (i = 0; i < goalCount; i++) {
        fprintf(f, "Nav %d, Sector %d,%d, ", i + 1, computeGridX(goals[i].at.x), computeGridZ(goals[i].at.z));
        switch (goals[i].kind) {
        case GOAL_TARGET:
            fprintf(f, "Strike %d target(s)\n", goals[i].goal.count);
            for (j = 0; j < goals[i].goal.count; j++) {
                n = goals[i].goal.list[j];
                type = &enemyTypes[enemies[n].type];
                fprintf(f, "Target %d : Logic : %s Model : %s\n", n, logicNames[type->logic], type->complexName);
                fprintf(f, "Descr : %s\n", type->description);
            }
            break;
        case GOAL_TUNNEL:
            fprintf(f, "Tunnel entrance : %s\n", (char *)&goals[i].goal);
            break;
        case GOAL_CHECKPOINT:
            fprintf(f, "Check point\n");
            break;
        case GOAL_JUMP_ZONE:
            fprintf(f, "Jump zone\n");
            break;
        case GOAL_EXIT:
            fprintf(f, "Tunnel exit\n");
            break;
        case GOAL_BOSS:
            fprintf(f, "Boss\n");
            fprintf(f, "BGM : %s\n", (char *)goals[i].goal.list);
            n = goals[i].goal.count;
            type = &enemyTypes[enemies[n].type];
            fprintf(f, "Target %d : Logic : %s Model : %s\n", n, logicNames[type->logic], type->complexName);
            fprintf(f, "Descr : %s\n", type->description);
            for (j = 0; j < goals[i].goal.guardCount; j++) {
                n = goals[i].goal.guards[j];
                type = &enemyTypes[enemies[n].type];
                fprintf(f, "Sub boss %d : Logic : %s Model : %s\n", n, logicNames[type->logic], type->complexName);
                fprintf(f, "Descr : %s\n", type->description);
            }
            break;
        case GOAL_START:
            fprintf(f, "Start\n");
            fprintf(f, "Orientation : %d,%d,%d\n", goals[i].goal.count, goals[i].goal.list[0], goals[i].goal.list[1]);
            break;
        }
        fprintf(f, "\n");
    }
    fprintf(f, "Planet has %d tunnels\n\n", tunnelCount);
    for (i = 0; i < tunnelCount; i++) {
        fprintf(f, "Tunnel %d : %s\n", i + 1, tunnelFiles[i].name);
        fprintf(f, "Entrance : %d,%d\n", computeGridX(tunnelFiles[i].from.x), computeGridZ(tunnelFiles[i].from.z));
        fprintf(f, "Exit : %d,%d\n", computeGridX(tunnelFiles[i].to.x), computeGridZ(tunnelFiles[i].to.z));
        if (tunnelFiles[i].toChamber)
            fprintf(f, "This tunnel exits into a chamber\n");
    }
    fprintf(f, "\n");
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        type = &enemyTypes[enemy->type];
        if (type->powerUpChance == 100) {
            char s[80];

            if (type->powerUpType == -1)
                sprintf(s, "Random");
            else
                sprintf(s, "%s", powerUpNames[type->powerUpType]);
            fprintf(f, "Powerup %s : %d,%d of %s\n", type->complexName, computeGridX(enemy->at.x), computeGridZ(enemy->at.z), s);
        }
    }
    fprintf(f, "%c", 12);
}

void describeMission(void)
{
    char out[40], name[40], s[80];
    int i, count, planet, stage;
    FILE *f, *to;

    clearFrame();
    getString(name, 20, 0, 0, "Enter mission name to dump description : ");
    getString(out, 20, 0, 7, "Enter in output filename : ");
    f = fopen(name, "rt");
    if (f) {
        to = fopen(out, "wt");
        if (!to) {
            fclose(f);
            return;
        }
        fscanf(f, "%d\n", &count);
        fgets(s, 79, f);
        for (i = 0; i < count; i++) {
            fscanf(f, "%d,%d,%s\n", &planet, &stage, s);
            loadLevel(s);
            describeLevel(s, to);
        }
        fclose(f);
        fclose(to);
    }
}

void fileManager(void)
{
    int key, sound = soundFlag, music = musicFlag;

    musicFlag = 0;
    soundFlag = 0;
    do {
        clearFrame();
        waitNoKey();
        drawText("File Manager", 0, 0);
        drawText("1. Move level files into a .POD", 0, 14);
        drawText("2. Extract files from .POD", 0, 21);
        drawText("3. Move startup files into a .POD", 0, 28);
        drawText("5. Catalog a .POD file", 0, 42);
        drawText("6. Move mission into a .POD", 0, 49);
        drawText("7. Create a description of a mission", 0, 56);
        flipFrame();
        key = toupper(getKey());
        switch (key) {
        case '1':
            moveLevelIntoPod();
            break;
        case '2':
            extractPod();
            break;
        case '3':
            moveStartupIntoPod();
            break;
        case '5':
            catalogPod();
            break;
        case '6':
            moveMissionIntoPod();
            break;
        case '7':
            describeMission();
            break;
        }
    } while (key != 27);
    waitNoKey();
    soundFlag = sound;
    musicFlag = music;
}
