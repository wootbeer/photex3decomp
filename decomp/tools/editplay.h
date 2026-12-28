/* What is done with F!Zone's editor in samerun.c. editrun.py says which files are opened, and how */

KNOWN(window) KNOWN(pressedKey) KNOWN(menuChoice) KNOWN(toolCommand) KNOWN(closeLevel) KNOWN(openFileName)
KNOWN(saveFileName) KNOWN(selectedModel) KNOWN(levelKind) KNOWN(mouseX) KNOWN(mouseY) KNOWN(mouseQueueEnd) KNOWN(groundHeights)
KNOWN(groundTextures) KNOWN(enemies) KNOWN(enemyCount) KNOWN(levelRunning) KNOWN(frameBuffer) KNOWN(frameTime)

int tool, inTool, calls, keysAsked, onTitle;
static int groundTools[] = { 6, 7, 4, 1, 2, 11, 10, 9, 8 }, tunnelTools[] = { 6, 7, 5, 8, 9, 10 };    /* toolCommand of each */

unsigned ground(void)
{
    unsigned h = 0;

    if (get(V(groundHeights))) {
        read(get(V(groundHeights)), 65536);
        h = number(memory, 65536);
    }
    if (get(V(groundTextures))) {
        read(get(V(groundTextures)), 65536);
        h ^= number(memory, 65536) * 3;
    }
    return h;
}

char *oneOf(char *list)                 /* of words with | between */
{
    static char word[80];
    char *p;
    int i, n = 1;

    for (p = list; *p; p++)
        n += *p == '|';
    for (n = roll() % n, p = list; n; p++)
        n -= *p == '|';
    for (i = 0; *p && *p != '|'; i++)
        word[i] = *p++;
    word[i] = 0;
    return word;
}

/* An answer that fits the question, most of the time */
char *answerTo(char *question)
{
    static struct { char *part, *answers; } known[] = {
        { "Compress", "N|Y" }, { "Copy only level", "Y" }, { "(Y/N)", "Y|Y|Y|N" }, { "(x,z)", "100,100|17,230|128,0|255,255" },
        { "specify coords", "1|2|3|G|" }, { "transitions", "3|4|2" }, { "transition alt", "20|60|120" }, { "Blending", "4|10|0" },
        { "base texture", "vol|egypt|fract" }, { "cells", "3|6|12" }, { "Size", "512|1024|1536" }, { "Waviness", "1|4|8" },
        { "altitude", "30|100|7|" }, { "Entrance or", "1|2" }, { "open texture", "tunnel1.raw|egypt32.raw|none.raw|" },
        { "tunnel level", "hole.lvl|hole2" }, { "tunnel name", "hole|hole2" }, { "tunnel section", "5|1|10|99" },
        { ".MOD", "sex.mod" }, { "pitch,bank", "10,20,30|0,0,90" }, { "centroid", "10,2000,300" }, { "F/X", "" }, { ".WAV", "boss.wav|" },
        { "Description", "Something new" }, { "name of .POD", "made.pod" }, { "volume name", "Made here" },
        { "planet level", "terran|egypt.lvl" }, { "ission filename", "furyse.vox" }, { "mission name", "furyse.vox" },
        { "output filename", "said.txt" }, { ".POD file name", "mine" }, { "name of your", "My mission" },
        { ".POD file", "system\\startup.pod" }, { "level name", "terran.lvl" }, { "of targets", "2|1|3" }, { "secondary targets", "1|2|0" },
        { "sections", "8|20" }, { "", "1|2|3|0|5|12|100|1500|" } };
    int i;

    for (i = 0; !strstr(question, known[i].part); i++)
        ;
    return oneOf(known[i].answers);
}

BOOL CALLBACK choose(HWND child, LPARAM which)
{
    char name[40];

    GetClassName(child, name, 40);
    if (!stricmp(name, "ListBox"))
        if (GetWindowLong(child, GWL_STYLE) & (LBS_MULTIPLESEL | LBS_EXTENDEDSEL)) {
            PostMessage(child, LB_SETSEL, TRUE, 0);
            PostMessage(child, LB_SETSEL, TRUE, 1);
        } else
            PostMessage(child, LB_SETCURSEL, which, 0);
    return TRUE;
}

/* A dialog of the menu waits: what is set in it depends on the way, then OK */
void answerDialog(HWND dialog)
{
    char way = level < 0 || level >= levelCount ? 0 : levels[level].way;

    if (way == 'n')                     /* a new level: another kind of ground each time */
        PostMessage(dialog, WM_COMMAND, 1069 + level % 3, 0);
    if (way == 'g')                     /* play: which levels */
        PostMessage(dialog, WM_COMMAND, 1071 + 2 * (levels[level].name[0] == '3'), 0);
    EnumChildWindows(dialog, choose, level > 0 ? level % 4 : 0);
    PostMessage(dialog, WM_COMMAND, IDOK, 0);
}

/* The next line of LEVELS, from the title screen */
void nextFile(void)
{
    int i;

    level++;
    tool = inTool = keysAsked = 0;
    dice = 777 + level;
    for (i = 0; level < levelCount && levels[level].name[i]; i++)
        dice += 1000 * levels[level].name[i];
    if (level > levelCount)
        return;
    if (level == levelCount) {
        PostMessage((HWND)get(V(window)), WM_CLOSE, 0, 0);
        return;
    }
    fprintf(report, "%c %s from picture %d\n", levels[level].way, levels[level].name, pictures);
    fflush(report);
    switch (levels[level].way) {
    case 'e':
        set(V(menuChoice), 2);
        break;
    case 'n':
        set(V(menuChoice), 1);
        break;
    default:                            /* a line of the menu */
        PostMessage((HWND)get(V(window)), WM_COMMAND, levels[level].way == 'p' ? 32806 : levels[level].way == 'g' ? 32824 :
            levels[level].way == 'b' ? 32791 : atoi(levels[level].name), 0);
        break;
    }
}

/* At each picture */
void edit(char way)
{
    static char *characters = "1234567890 +-VGNRCBMAEFLIUWXYZ\r";
    static int often[] = { 57, 26, 27, 64, 34, 59, 60, 46, 19, 78, 74, 33, 34, 35, 36, 20 };
    int i, where = get(V(menuChoice)), tunnelLevel = get(V(levelKind)) == 1;

    calls = 0;
    for (i = 0; i < 128; i++)
        setByte(V(keys) + i, 0);
    switch (where) {
    case 0:                             /* the title screen, or a menu's line */
        if (!onTitle)                   /* a line of the menu still works: only the title screen asks for keys */
            waiting = 0;
        else if (++waiting > 1) {
            waiting = 0;
            nextFile();
        }
        onTitle = 0;
        break;
    case 3:                             /* the editor asks for a tool */
        waiting = 0;
        if (get(V(toolCommand)) || get(V(closeLevel)))
            break;
        inTool = 0;
        if (tool >= (tunnelLevel ? 6 : 9))
            set(V(closeLevel), 1);
        else
            set(V(toolCommand), tunnelLevel ? tunnelTools[tool++] : groundTools[tool++]);
        break;
    case 4:
        if (++inTool > limit) {
            press(1);
            set(V(pressedKey), 27);
            break;
        }
        if (inTool % 20 == 1) {
            held[0] = roll() % 3;
            held[1] = roll() % 3;
            held[2] = roll() % 4;
        }
        if (held[2]) {
            if (held[0])
                press(held[0] == 1 ? 75 : 77);
            if (held[1])
                press(held[1] == 1 ? 72 : 80);
        }
        if (roll() % 4 == 0)
            press(often[roll() % 16]);
        if (roll() % 6 == 0) {
            i = roll() % 87 + 2;
            if (i != 29 && i != 56)     /* not Ctrl nor Alt by itself */
                press(i);
        }
        if (roll() % 10 == 0)
            press(42);
        if (roll() % 4 == 0)
            set(V(pressedKey), characters[roll() % 31]);
        if (roll() % 5 == 0)
            set(V(toolCommand), 100 + roll() % 5);
        set(V(mouseX), roll() % 320);
        set(V(mouseY), roll() % 200);
        if (roll() % 12 == 0)
            set(V(mouseQueueEnd), 1);
        break;
    }
}

/* What is done at a function that it stops at every time; 1: the function itself is not run */
int special(int i, CONTEXT *c)
{
    static char *tools = "1234567V";
    char text[200], *s;
    int most, at;

    switch (i) {
    case CREATE:                        /* createTunnel writes two numbers that it never set: here they are 0 in both */
        for (at = 4; at < 8192; at += 4)
            set(c->Esp - at, 0);
        return 0;
    case KEY:
        if (!get(V(pressedKey))) {
            most = get(V(menuChoice)) == 4 ? inTool > limit || ++calls > 50 : ++keysAsked > limit;
            if (most)
                set(V(pressedKey), 27);
            else if (get(V(menuChoice)) == 4)
                set(V(pressedKey), tools[roll() % 8]);
            else                        /* the file manager: one of its lines, and out */
                set(V(pressedKey), keysAsked == 1 ? levels[level].name[0] : 27);
        }
        return 0;
    case PRESSED:                       /* it waits for any key */
        onTitle = 1;
        if (get(V(menuChoice)) == 4 && ++calls > 300)
            set(V(pressedKey), 13);
        return 0;
    case OPEN:
        writeText(V(openFileName), levels[level].way == 'n' ? "levels\\terran.lvl" : levels[level].name);
        return 1;
    case NEW:
        sprintf(text, "levels\\%s", levels[level].name);
        writeText(V(saveFileName), text);
        c->Eax = 1;
        return 1;
    case SAVE:
        c->Eax = 1;
        return 1;
    case MODEL:
        writeText(V(selectedModel), oneOf("cube.bin|wbunker.bin|raygun.bin|"));
        c->Eax = 1;
        return 1;
    case ASK:                           /* askUser(s, max, x, y, question) */
        read(get(c->Esp + 20), 199);
        memcpy(text, memory, 199);
        text[199] = 0;
        s = answerTo(text);
        fprintf(report, "asked %s: %s\n", text, s);
        s[min((int)strlen(s), get(c->Esp + 8))] = 0;
        writeText(get(c->Esp + 4), s);
        return 1;
    }
    return 0;
}
