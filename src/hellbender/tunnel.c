/* wcc386 /4s /oatx /oe=22 /fpi87 /fp3 /zq */
#include "game.h"
#define PI 3.1415926535

int mouthTextureCount, exactTexture;
int *jaw1Model, *beamModel, *jaw2Model, *irisModel, *bladeModel, *fanBodyModel;
GROUNDTEXTURE mouthTextures[128];
SECTION barrierSection;

GROUNDTEXTURE tunnelTextureList[1024];
int tunnelsFound[10], tunnelTextureCount, tunnelCount;
TUNNEL tunnelFiles[10];
SECTION tunnelSections[90];

/* The direction a wall faces */
VEC wallNormal(VEC *a, VEC *b, VEC *c)
{
    int dx;
    float ax, ay, az, bx, by, bz, x, y, z, length;
    VEC out;

    dx = b->x - a->x;
    ax = dx;
    ay = b->y - a->y;
    az = b->z - a->z;
    bx = c->x - b->x;
    by = c->y - b->y;
    bz = c->z - b->z;
    x = ay * bz - by * az;
    y = bx * az - bz * ax;
    z = ax * by - ay * bx;
    length = sqrt(x * x + y * y + z * z);
    if (length == 0)
        length = 1;
    x = -x / length * 65535.0;
    y = -y / length * 65535.0;
    z = -z / length * 65535.0;
    out.x = x;
    out.y = y;
    out.z = z;
    return out;
}

/* Works out the shape of a section */
void computeTunnelSectionPoints(SECTION *section)
{
    int sideAngle;
    int i, j, first, angle, step, c, d, x, y;

    angle = 0;
    step = (section->endAngle1 - section->startAngle1) / (section->sideCount - section->wedge);
    first = section->startAngle1;
    for (i = 0; i < section->sideCount - section->wedge; i++) {
        d = sine(angle + first);
        c = cosine(angle + first);
        x = fixMul(section->radiusX1, c);
        y = fixMul(section->radiusY1, d);
        section->corners[i].x = x;
        section->corners[i].y = y;
        section->corners[i].z = 0;
        angle += step;
    }
    angle = 0;
    sideAngle = (section->endAngle2 - section->startAngle2) / (section->sideCount - section->wedge);
    step = sideAngle;
    first = section->startAngle2;
    for (i = 0; i < section->sideCount - section->wedge; i++) {
        d = sine(angle + first);
        c = cosine(angle + first);
        x = fixMul(section->radiusX2, c);
        y = fixMul(section->radiusY2, d);
        section->outer[i].x = section->x2 + x - section->x;
        section->outer[i].y = section->y2 + y - section->y;
        section->outer[i].z = 0x1000;
        angle += step;
    }
    if (section->wedge) {
        i = section->sideCount - section->wedge;
        section->corners[i].x = 0;
        section->corners[i].y = 0;
        section->corners[i].z = 0;
        section->outer[i].x = 0;
        section->outer[i].y = 0;
        section->outer[i].z = 0x1000;
    }
    for (i = 0; i < section->sideCount; i++) {
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        section->normal[i] = wallNormal(&section->corners[i], &section->corners[j], &section->outer[j]);
        section->distance[i] = section->normal[i].x * section->corners[i].x + section->normal[i].y
            * section->corners[i].y + section->normal[i].z * section->corners[i].z;
    }
    for (i = 0; i < section->sideCount; i++) {
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        section->normal2[i] = wallNormal(&section->outer[j], &section->outer[i], &section->corners[i]);
        section->distance2[i] = section->normal2[i].x * section->corners[i].x + section->normal[i].y
            * section->corners[i].y + section->normal[i].z * section->corners[i].z;
    }
}

void initTunnel(void)
{
}

void killTunnel(void)
{
}

/* Makes up a tunnel */
void randomTunnel(void)
{
    int turn, n, y, kind, k, x, i;
    int texture;
    int j;

    kind = 0;
    tunnelTextureCount = 8;
    turn = 0;
    sprintf(tunnelTextureList[0].name, "DOOR1X.RAW");
    for (i = 1; i < 8; i++)
        sprintf(tunnelTextureList[i].name, "TUNNEL%d.RAW", i);
    tunnelLength = 127;
    tunnelSections[0].x = 0x2000;
    tunnelSections[0].y = 0x1000;
    tunnelSections[0].x2 = 0x2000;
    tunnelSections[0].y2 = 0x1000;
    tunnelSections[0].sideCount = 4;
    tunnelSections[0].radiusX1 = 0x1000;
    tunnelSections[0].radiusY1 = 0x1000;
    tunnelSections[0].startAngle1 = 0x2000;
    tunnelSections[0].endAngle1 = tunnelSections[0].startAngle1 + 0x10000;
    tunnelSections[0].rotationSpeed = 0;
    tunnelSections[0].wedge = 0;
    for (j = 0; j < 4; j++)
        tunnelSections[0].textures[j] = 0;
    for (i = 1; i < tunnelLength; i++) {
        tunnelSections[i].obstacle = 0;
        tunnelSections[i].obstacleHealth = 65535;
        tunnelSections[i].rotationSpeed = 0;
        tunnelSections[i].wedge = 0;
        tunnelSections[i].ambient = 0x8000;
        tunnelSections[i].intensity = 65535;
        tunnelSections[i].flicker = 0;
        tunnelSections[i].lightSide = 0;
    }
    for (k = 1; k < tunnelLength; k++) {
        x = fixMul(0x400, rand() - 0x4000);
        y = fixMul(0x400, rand() - 0x4000);
        if (!kind) {
            x = 0;
            y = 0;
        }
        tunnelSections[k].x = tunnelSections[k - 1].x2;
        tunnelSections[k].y = tunnelSections[k - 1].y2;
        tunnelSections[k].x2 = tunnelSections[k].x + x * 2;
        tunnelSections[k].y2 = tunnelSections[k].y + y * 2;
        if (!(k & 15)) {
            kind = rand() / 0x2000;
            tunnelSections[k].obstacle = 2;
            turn = 0x2000;
        }
        if (!tunnelSections[k].obstacle) {
            n = rand() / 0x800;
            if (n == 1 && k < tunnelLength - 4) {
                tunnelSections[k].obstacle = 4;
                tunnelSections[k + 1].obstacle = 5;
                tunnelSections[k + 2].obstacle = 4;
                tunnelSections[k + 3].obstacle = 5;
            }
            if (n == 2 && k < tunnelLength - 4) {
                tunnelSections[k].obstacle = 6;
                tunnelSections[k + 1].obstacle = 7;
                tunnelSections[k + 2].obstacle = 6;
                tunnelSections[k + 3].obstacle = 7;
            }
            if (n == 3)
                tunnelSections[k].obstacle = 9;
            if (n == 4)
                tunnelSections[k].obstacle = 8;
            if (n == 5)
                tunnelSections[k].obstacle = 10;
            if (n == 6)
                tunnelSections[k].obstacle = 11;
        }
        switch ((unsigned)kind) {
        case 0:
            tunnelSections[k].sideCount = 4;
            turn += 0x1000;
            break;
        case 1:
            tunnelSections[k].sideCount = 4;
            turn = 0x2000;
            break;
        case 2:
            tunnelSections[k].sideCount = 6;
            turn = 0;
            break;
        case 3:
            tunnelSections[k].sideCount = 8;
            turn = 0x1000;
            break;
        }
        tunnelSections[k].startAngle1 = turn;
        tunnelSections[k].endAngle1 = turn + 0x10000;
    }
    for (i = 0; i < tunnelLength; i++) {
        tunnelSections[i].radiusX1 = 0x400;
        tunnelSections[i].radiusY1 = 0x400;
        tunnelSections[i].radiusX2 = tunnelSections[i].radiusX1;
        tunnelSections[i].radiusY2 = tunnelSections[i].radiusY1;
        tunnelSections[i].startAngle2 = tunnelSections[i].startAngle1;
        tunnelSections[i].endAngle2 = tunnelSections[i].endAngle1;
        if (!(i & 15))
            texture = rand() * 7 / 32768 + 1;
        for (j = 0; j < tunnelSections[i].sideCount; j++)
            tunnelSections[i].textures[j] = texture;
        computeTunnelSectionPoints(&tunnelSections[i]);
    }
}

void readTunnel(char *name, char *textures, int unused)
{
    int j, i;
    SECTION *section;
    FILE *list;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open save tunnel file");
    fscanf(f, "%d\n", &tunnelLength);
    if (tunnelLength > 90)
        error("Tunnel is too big!");
    for (i = 0; i < tunnelLength; i++) {
        section = &tunnelSections[i];
        fscanf(f, "%d,%d,%d,%d,%d\n", &section->x, &section->y, &section->x2, &section->y2, &section->sideCount);
        fscanf(f, "%d,%d,%d\n", &section->startAngle1, &section->endAngle1, &section->rotationSpeed);
        fscanf(f, "%d,%d\n", &section->radiusX1, &section->radiusY1);
        fscanf(f, "%d,%d\n", &section->startAngle2, &section->endAngle2);
        fscanf(f, "%d,%d\n", &section->radiusX2, &section->radiusY2);
        fscanf(f, "%d\n", &section->obstacleHealth);
        fscanf(f, "%d\n", &section->lightSide);
        fscanf(f, "%d\n", &section->wedge);
        fscanf(f, "%d\n", &section->obstacle);
        fscanf(f, "%d\n", &section->obstacleTexture);
        for (j = 0; j < section->sideCount; j++)
            fscanf(f, "%d\n", &section->textures[j]);
        fscanf(f, "%d\n", &section->flicker);
        fscanf(f, "%d\n", &section->intensity);
        fscanf(f, "%d\n", &section->ambient);
        computeTunnelSectionPoints(section);
        section->phase = rand() & 0xffff;
        section->open = rand() & 0xffff;
    }
    fclose(f);
    if (tunnelLength < 89)
        tunnelSections[tunnelLength] = tunnelSections[tunnelLength - 1];
    list = openFile("data", textures, "rt");
    if (!list)
        error("Unable to open tunnel texture");
    fscanf(list, "%d\n", &tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        tunnelTextureList[i].changed = 0;
        fscanf(list, "%s\n", tunnelTextureList[i].name);
        for (j = 0; j < strlen(tunnelTextureList[i].name); j++)
            tunnelTextureList[i].name[j] = toupper(tunnelTextureList[i].name[j]);
    }
    fclose(list);
}

void saveTunnel(char *name, char *textures)
{
    FILE *f;
    SECTION *section;
    int i, j;

    f = openFile("data", name, "wt");
    if (!f)
        error("Unable to open save tunnel file");
    fprintf(f, "%d\n", tunnelLength);
    for (i = 0; i < tunnelLength; i++) {
        section = &tunnelSections[i];
        fprintf(f, "%d,%d,%d,%d,%d\n", section->x, section->y, section->x2, section->y2, section->sideCount);
        fprintf(f, "%d,%d,%d\n", section->startAngle1, section->endAngle1, section->rotationSpeed);
        fprintf(f, "%d,%d\n", section->radiusX1, section->radiusY1);
        fprintf(f, "%d,%d\n", section->startAngle2, section->endAngle2);
        fprintf(f, "%d,%d\n", section->radiusX2, section->radiusY2);
        fprintf(f, "%d\n", section->obstacleHealth);
        fprintf(f, "%d\n", section->lightSide);
        fprintf(f, "%d\n", section->wedge);
        fprintf(f, "%d\n", section->obstacle);
        fprintf(f, "%d\n", section->obstacleTexture);
        for (j = 0; j < section->sideCount; j++)
            fprintf(f, "%d\n", section->textures[j]);
        fprintf(f, "%d\n", section->flicker);
        fprintf(f, "%d\n", section->intensity);
        fprintf(f, "%d\n", section->ambient);
    }
    fclose(f);
    f = openFile("data", textures, "wt");
    if (!f)
        error("Unable to open tunnel texture write");
    fprintf(f, "%d\n", tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        tunnelTextureList[i].changed = 0;
        fprintf(f, "%s\n", tunnelTextureList[i].name);
    }
    fclose(f);
}

/* The middle of a tunnel's section */
VEC sectionMiddle(SECTION *section)
{
    VEC v;
    int i;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    for (i = 0; i < section->sideCount; i++) {
        v.x += section->corners[i].x << 8;
        v.y += section->corners[i].y << 8;
    }
    v.x = v.x / section->sideCount + (section->x << 8);
    v.y = v.y / section->sideCount + (section->y << 8);
    return v;
}

void moveShipToTunnelStart(void)
{
    VEC v;

    v = sectionMiddle(tunnelSections);
    ship.at.x = v.x;
    ship.at.y = v.y;
    ship.at.z = v.z;
}

/* An end that sticks out */
void drawDoorway(SECTION *section)
{
    FACE face;
    VEC p;
    SCALE scale;

    p.x = section->radiusX1 / 2;
    p.y = section->radiusY1 / 2;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y * 2;
    p.x = p.x * 2;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    scale.scale = 1;
    color(&scale);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    flatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    flatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    flatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    flatFace(&face);
}

/* The rim between two sections of different sizes */
void drawRim(SECTION *sections, int section)
{
    int i;
    FACE face;
    VEC p;
    SCALE scale;

    for (i = 0; i < 4; i++) {
        p.x = sections[section].corners[i].x;
        p.y = sections[section].corners[i].y;
        p.z = 0;
        worldToView(i, &p);
    }
    for (i = 0; i < 4; i++) {
        p.x = fixMul(sections[section].corners[i].x, 0x14000);
        p.y = fixMul(sections[section].corners[i].y, 0x14000);
        p.z = 0;
        worldToView(4 + i, &p);
    }
    scale.scale = 1;
    color(&scale);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    flatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    flatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    flatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    flatFace(&face);
}

/* A wall across the tunnel */
void drawClosedDoor(SECTION *section, int clear)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = section->radiusY1;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x7f0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x7f0000;
    vertices[2].texture[1] = 0x7f0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0x7f0000;
    if (clear) {
        vertices[0].texture[0] = 0x810000;
        vertices[1].texture[0] = 0xff0000;
        vertices[2].texture[0] = 0xff0000;
        vertices[3].texture[0] = 0x810000;
    }
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (!clear) {
        if (exactTexture)
            persp(&face);
        else
            litFace(&face);
    } else
        maskFace(&face);
}

/* A wall over the upper part */
void drawBeamTop(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = section->radiusY1 / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = section->radiusY1;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = section->radiusY1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 0;
    face.normalY = -32767;
    face.normalZ = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The lower part */
void drawBeamBot(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = -section->radiusY1 / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = section->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = -section->radiusY1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 32767;
    face.normalZ = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The right part */
void drawBeamRight(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1 / 8;
    p.y = section->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = section->radiusX1;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = section->radiusX1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = -32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = -(section->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The left part */
void drawBeamLeft(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = -section->radiusX1 / 8;
    p.y = section->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = section->radiusX1;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -section->radiusX1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = -(section->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The upper half */
void drawHalfBeamTop(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = section->radiusY1;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 0;
    face.normalY = -32767;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The lower half */
void drawHalfBeamBot(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = section->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 32767;
    face.normalZ = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The right half */
void drawHalfBeamRight(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = section->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = section->radiusX1;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = -32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The left half */
void drawHalfBeamLeft(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = section->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = section->radiusX1;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normalX = 32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* A half that turns */
void drawRotatingHalfBeam(SECTION *section)
{
    FACE face;
    VEC p;

    pushTurnedMatrix(0, section->startAngle1, 0, 0, 0, 0);
    p.x = section->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = section->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    popMatrix();
}

/* Three quarters that turn */
void drawRotatingQuarterBeam(SECTION *section)
{
    FACE face;
    VEC p;

    pushTurnedMatrix(0, section->startAngle1, 0, 0, 0, 0);
    p.x = section->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0;
    worldToView(1, &p);
    p.y = section->radiusY1;
    worldToView(2, &p);
    p.x = section->radiusX1;
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.x = -p.x;
    p.y = 0;
    worldToView(6, &p);
    p.x = section->radiusX1;
    p.y = 0;
    p.z = 0x200;
    worldToView(7, &p);
    p.x = 0;
    worldToView(8, &p);
    p.y = section->radiusY1;
    worldToView(9, &p);
    vertices[0].texture[0] = 0xff0000;
    vertices[0].texture[1] = 0x7f0000;
    vertices[1].texture[0] = 0x7f0000;
    vertices[1].texture[1] = 0x7f0000;
    vertices[2].texture[0] = 0x7f0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x10000;
    vertices[4].texture[1] = 0x10000;
    vertices[5].texture[0] = 0xff0000;
    vertices[5].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x10000;
    vertices[6].texture[1] = 0x7f0000;
    vertices[7].texture[0] = 0xff0000;
    vertices[7].texture[1] = 0x7f0000;
    vertices[8].texture[0] = 0x7f0000;
    vertices[8].texture[1] = 0x7f0000;
    vertices[9].texture[0] = 0x7f0000;
    vertices[9].texture[1] = 0xff0000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 32767;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 7;
    face.v[2] = 8;
    face.v[3] = 1;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = 32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 1;
    face.v[1] = 8;
    face.v[2] = 9;
    face.v[3] = 2;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 6;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 3;
    face.v[3] = 6;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    popMatrix();
}

/* A box across the whole tunnel */
void drawSlideDoor(SECTION *section)
{
    FACE face;
    VEC p;

    p.x = section->radiusX1;
    p.y = section->radiusY1;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.x = section->radiusX1;
    p.y = section->radiusY1;
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0xff0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = 32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = section->radiusX1 * 32767;
    face.v[0] = 0;
    face.v[1] = 4;
    face.v[2] = 7;
    face.v[3] = 3;
    vertices[0].texture[0] = -0x100000;
    vertices[0].texture[1] = 0x10000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0x10000;
    vertices[7].texture[0] = 0x100000;
    vertices[7].texture[1] = 0xff0000;
    vertices[3].texture[0] = -0x100000;
    vertices[3].texture[1] = 0xff0000;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = -32767;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = section->radiusX1 * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 6;
    face.v[3] = 2;
    vertices[1].texture[0] = -0x100000;
    vertices[1].texture[1] = 0x10000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x100000;
    vertices[6].texture[1] = 0xff0000;
    vertices[2].texture[0] = -0x100000;
    vertices[2].texture[1] = 0xff0000;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = 0;
    face.normalY = 32767;
    face.normalZ = 0;
    face.distance = section->radiusY1 * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 4;
    face.v[3] = 0;
    vertices[1].texture[0] = -0x100000;
    vertices[1].texture[1] = 0x10000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[0].texture[0] = -0x100000;
    vertices[0].texture[1] = 0xff0000;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normalX = 0;
    face.normalY = -32767;
    face.normalZ = 0;
    face.distance = section->radiusY1 * 32767;
    face.v[0] = 2;
    face.v[1] = 6;
    face.v[2] = 7;
    face.v[3] = 3;
    vertices[2].texture[0] = -0x100000;
    vertices[2].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x100000;
    vertices[6].texture[1] = 0x10000;
    vertices[7].texture[0] = 0x100000;
    vertices[7].texture[1] = 0xff0000;
    vertices[3].texture[0] = -0x100000;
    vertices[3].texture[1] = 0xff0000;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

void slideDoorRight(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusX1);
    viewX += section->open;
    drawSlideDoor(section);
}

void slideDoorLeft(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusX1);
    viewX -= section->open;
    drawSlideDoor(section);
}

void slideDoorTop(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusY1);
    viewY += section->open;
    drawSlideDoor(section);
}

void slideDoorBottom(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusY1);
    viewY -= section->open;
    drawSlideDoor(section);
}

/* A fan */
void drawFan(SECTION *section)
{
    SCALE scale;

    section->phase += frameTime / 4;
    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    scale.scale = fixMul(scale.scale, 0x12000);
    resize(&scale);
    drawModel(fanBodyModel);
    scale.scale = 0x14000;
    resize(&scale);
    pushTurnedMatrix(0, section->phase, 0, 0, 0, 0);
    drawModel(bladeModel);
    popMatrix();
}

/* Jaws that close from above and below */
void drawJawsTopBot(SECTION *section)
{
    int opened, x, y, z;
    SCALE scale;

    clearZbuffer();
    section->phase += frameTime / 4;
    opened = section->phase & 65535;
    if (opened > 32768)
        opened = 65536 - opened;
    y = section->radiusY1;
    section->open = fixMul(opened * 2, y);
    y = section->radiusY1 << 8;
    scale.scale = 0x7fffffff / y * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewY += section->open;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw2Model);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
    viewY -= section->open;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw1Model);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
}

/* The two jaws of a door */
void drawJawsLeftRight(SECTION *section)
{
    int opened, x, y, z;
    SCALE scale;

    clearZbuffer();
    section->phase += frameTime / 4;
    opened = section->phase & 65535;
    if (opened > 32768)
        opened = 65536 - opened;
    x = section->radiusX1;
    section->open = fixMul(opened * 2, x);
    x = section->radiusX1 << 8;
    scale.scale = 0x7fffffff / x * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewX += section->open;
    resize(&scale);
    drawModel(jaw2Model);
    viewX = x;
    viewY = y;
    viewZ = z;
    viewX -= section->open;
    resize(&scale);
    drawModel(jaw1Model);
    viewX = x;
    viewY = y;
    viewZ = z;
}

void drawTwistedBeamTop(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
    drawModel(beamModel);
}

void drawTwistedBeamBot(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawTwistedBeamLeft(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawTwistedBeamRight(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

/* The electric barrier across a tunnel */
void drawElectricField(SECTION *section)
{
    int n;
    FACE face;
    GROUNDTEXTURE texture;
    VEC v;

    section->phase += frameTime;
    if (section->phase > 0x10000) {
        section->phase &= 0xffff;
        playSFX("electric.wav");
    }
    n = section->phase / 0x2000 & 7;
    texture.changed = 0;
    switch ((unsigned)n) {
    case 0:
        strcpy(texture.name, "electri3.raw");
        break;
    case 1:
        strcpy(texture.name, "electri2.raw");
        break;
    case 2:
        strcpy(texture.name, "electri1.raw");
        break;
    case 3:
        strcpy(texture.name, "electri0.raw");
        break;
    default:
        return;
    }
    setTex(&texture);
    v.x = section->radiusX1;
    v.y = section->radiusY1;
    v.z = 0;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.y = -v.y;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0xff0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    drawMixedFace(&face);
}

void drawCrystalTop(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
}

void drawCrystalBot(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void drawCrystalLeft(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void drawCrystalRight(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

/* The iris */
void drawIris(SECTION *section)
{
    SCALE scale;

    section->phase = fixDiv(irisModel[4], irisModel[2] * irisModel[3]);
    scale.scale = mulDiv(0x10000, 0x400, section->radiusX1);
    resize(&scale);
    drawModel(irisModel);
}

/* What is at the end of a section */
void drawObstruction(SECTION *section)
{
    switch (section->obstacle) {
    case 1:
        drawDoorway(section);
        break;
    case 2:
        drawClosedDoor(section, 0);
        break;
    case 3:
        drawClosedDoor(section, 1);
        break;
    case 4:
        drawBeamTop(section);
        break;
    case 5:
        drawBeamBot(section);
        break;
    case 6:
        drawBeamLeft(section);
        break;
    case 7:
        drawBeamRight(section);
        break;
    case 8:
        slideDoorRight(section);
        break;
    case 9:
        slideDoorLeft(section);
        break;
    case 10:
        slideDoorTop(section);
        break;
    case 11:
        slideDoorBottom(section);
        break;
    case 12:
        drawHalfBeamTop(section);
        break;
    case 13:
        drawHalfBeamBot(section);
        break;
    case 14:
        drawHalfBeamLeft(section);
        break;
    case 15:
        drawHalfBeamRight(section);
        break;
    case 16:
        drawRotatingHalfBeam(section);
        break;
    case 17:
        drawRotatingQuarterBeam(section);
        break;
    case 18:
        drawFan(section);
        break;
    case 19:
        drawJawsTopBot(section);
        break;
    case 20:
        drawJawsLeftRight(section);
        break;
    case 21:
        drawTwistedBeamTop(section);
        break;
    case 22:
        drawTwistedBeamBot(section);
        break;
    case 23:
        drawTwistedBeamLeft(section);
        break;
    case 24:
        drawTwistedBeamRight(section);
        break;
    case 25:
        drawElectricField(section);
        break;
    case 26:
        drawCrystalTop(section);
        break;
    case 27:
        drawCrystalBot(section);
        break;
    case 28:
        drawCrystalLeft(section);
        break;
    case 29:
        drawCrystalRight(section);
        break;
    case 30:
        drawIris(section);
        break;
    }
}

/* The walls of a section */
void drawSectionWalls(SECTION *section, int number, GROUNDTEXTURE *textures)
{
    int j, flash, i;
    SECTION *next;
    int light;
    FACE face;

    flash = 0;
    light = section->ambient + tunnelShotLight(number);
    if (section->obstacle == 25 && section->phase < 0x8000)
        light += rand() & 0x1fff;
    if (number < 127) {
        next = section + 1;
        if (next->obstacle == 25 && next->phase < 0x8000)
            light += rand() & 0x1fff;
    }
    if (light > 65535)
        light = 65535;
    setAmbientLight(light);
    if (section->lightSide != -1) {
        viewA = fixMul((section->normal + section->lightSide)->x, section->intensity);
        viewB = fixMul((section->normal + section->lightSide)->y, section->intensity);
        viewC = fixMul((section->normal + section->lightSide)->z, section->intensity);
    } else {
        viewA = 0;
        viewB = 0;
        viewC = 0;
    }
    if (section->flicker) {
        section->clock = frameTime + section->clock;
        flash = 1;
        switch (section->flicker) {
        case 1:
            if (section->clock & 0x10000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 2:
            if (!(section->clock & 0x18000)) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 3:
            if (section->clock & 0x18000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 4:
            section->clock ^= 0x100000;
            if (section->clock & 0x100000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        }
    }
    if (section->rotationSpeed && !briefing) {
        section->startAngle1 += fixMul(section->rotationSpeed, frameTime);
        section->endAngle1 += fixMul(section->rotationSpeed, frameTime);
        section->startAngle2 += fixMul(section->rotationSpeed, frameTime);
        section->endAngle2 += fixMul(section->rotationSpeed, frameTime);
        computeTunnelSectionPoints(section);
    }
    for (i = 0; i < section->sideCount; i++) {
        worldToView(i, &section->corners[i]);
        worldToView(100 + i, &section->outer[i]);
    }
    for (i = 0; i < section->sideCount; i++) {
        setTex(&textures[section->textures[i]]);
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        if (!flash || i != section->lightSide) {
            vertices[i].texture[0] = 0x10000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0xff0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0xff0000;
            vertices[100 + j].texture[1] = 0xff0000;
            vertices[100 + i].texture[0] = 0x10000;
            vertices[100 + i].texture[1] = 0xff0000;
        } else if (flash == 1) {
            vertices[i].texture[0] = 0x10000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0x7f0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0x7f0000;
            vertices[100 + j].texture[1] = 0x7f0000;
            vertices[100 + i].texture[0] = 0x10000;
            vertices[100 + i].texture[1] = 0x7f0000;
        } else {
            vertices[i].texture[0] = 0x810000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0xff0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0xff0000;
            vertices[100 + j].texture[1] = 0x7f0000;
            vertices[100 + i].texture[0] = 0x810000;
            vertices[100 + i].texture[1] = 0x7f0000;
        }
        if (section->normal[i].x == section->normal2[i].x && section->normal[i].y == section->normal2[i].y) {
            face.count = 4;
            face.normalX = section->normal[i].x;
            face.normalY = section->normal[i].y;
            face.normalZ = section->normal[i].z;
            face.distance = section->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            face.v[3] = 100 + i;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
        } else {
            face.count = 3;
            face.normalX = section->normal[i].x;
            face.normalY = section->normal[i].y;
            face.normalZ = section->normal[i].z;
            face.distance = section->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
            face.normalX = section->normal2[i].x;
            face.normalY = section->normal2[i].y;
            face.normalZ = section->normal2[i].z;
            face.distance = section->distance2[i];
            face.v[0] = 100 + j;
            face.v[1] = 100 + i;
            face.v[2] = i;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
        }
    }
}

void drawTunnelObjects(int section)
{
    int i, from = section << 20, to = (section + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].low.z > from && objects[i].at.z + objects[i].low.z <= to)
            drawObject(&objects[i]);
}

/* Draws a section of a tunnel */
void drawTunnelSection(int number)
{
    int at[4];
    SCALE scale;

    if (number < 0 || number > 127)
        error("Bad tunnel draw");
    at[1] = tunnelSections[number].x << 8;
    at[2] = tunnelSections[number].y << 8;
    at[3] = number << 20;
    setPlace(at);
    scale.scale = 256;
    resize(&scale);
    if (tunnelSections[number].obstacle != 2)
        drawSectionWalls(&tunnelSections[number], number, tunnelTextureList);
    if (number > 0 && tunnelSections[number].sideCount == tunnelSections[number - 1].sideCount
        && tunnelSections[number].startAngle1 != tunnelSections[number - 1].endAngle1
        && tunnelSections[number].sideCount == 4 && tunnelSections[number - 1].sideCount == 4)
        drawRim(tunnelSections, number);
    drawTunnelObjects(number);
    if (tunnelSections[number].obstacle) {
        setPlace(at);
        resize(&scale);
        setTex(&tunnelTextureList[tunnelSections[number].obstacleTexture]);
        drawObstruction(&tunnelSections[number]);
    }
}

/* How far a point is outside the tunnel's walls */
VEC outsideWalls(VEC *point)
{
    SECTION *section;
    int e, nz, y;
    int n, outside, x, i;
    VEC out;
    int nx, z;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    n = point->z / 0x100000;
    if (n >= tunnelLength)
        return out;
    if (n < 0)
        return out;
    {
        section = &tunnelSections[n];
        x = point->x / 256 - section->x;
        y = point->y / 256 - section->y;
        z = point->z / 256 - (n << 12);
        for (i = 0; i < section->sideCount; i++) {
            int ny;
            int edge;

            nx = section->normal[i].x;
            ny = section->normal[i].y;
            nz = section->normal[i].z;
            edge = section->distance[i];
            outside = x * nx + y * ny + z * nz;
            if (edge > outside) {
                e = edge - outside;
                out.x += fixMul(e, nx) / 256;
                out.y += fixMul(e, ny) / 256;
                out.z += fixMul(e, nz) / 256;
            }
        }
    }
    return out;
}

void drawFarEnd(int number)
{
    int i;
    SCALE scale;
    SCALE big;
    int at[4];
    int face[22];
    SECTION *section;

    at[1] = tunnelSections[number].x << 8;
    at[2] = tunnelSections[number].y << 8;
    at[3] = number << 20;
    setPlace(at);
    big.scale = 256;
    resize(&big);
    section = &tunnelSections[number];
    for (i = 0; i < section->sideCount; i++)
        worldToView(100 + i, &section->outer[i]);
    scale.scale = 14;
    color(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = section->sideCount;
    for (i = 0; i < section->sideCount; i++)
        face[6 + i] = 100 + i;
    flatFace(face);
}

/* Draws the tunnel, the farthest sections first */
void drawTunnel(void)
{
    int n, from, i, to, found;

    n = eyeZ / 0x100000;
    from = n;
    if (from < 0)
        from = 0;
    to = n + 5;
    if (to > tunnelLength - 1) {
        to = tunnelLength - 1;
        drawTunnelExit();
    } else {
        found = 0;
        for (i = to; i > from; i--)
            if (tunnelSections[i].obstacle == 2) {
                to = i;
                found = 1;
            }
        if (!found)
            drawFarEnd(to);
    }
    if (n < 0 || n > 127 || from >= tunnelLength)
        return;
    sortObjects();
    for (i = to; i > from; i--) {
        if (perspectiveFlag)
            exactTexture = 1;
        else if (i <= from + 2)
            exactTexture = 1;
        else
            exactTexture = 0;
        squareDistance = 0;
        drawTunnelSection(i);
    }
    i = from - 1;
    if (i >= 0) {
        if (perspectiveFlag)
            exactTexture = 1;
        else if (i <= from + 2)
            exactTexture = 1;
        else
            exactTexture = 0;
        squareDistance = 0;
        drawTunnelSection(i);
    }
    i = from;
    if (perspectiveFlag)
        exactTexture = 1;
    else if (i <= from + 2)
        exactTexture = 1;
    else
        exactTexture = 0;
    squareDistance = 0;
    drawTunnelSection(i);
}

int length2d(float x, float y)
{
    return sqrt(x * x + y * y);
}

/* How far what blocks the tunnel pushes something back */
VEC hitObstacle(VEC *point, int damage)
{
    VEC at;
    BODY v;
    int sinA, cosA;
    SECTION *section;
    int d, side, a, t, dy, dx, r, along, z, y, x, middleY, middleX, n;

    n = point->z / 0x100000;
    if (n >= tunnelLength) {
        at.x = at.y = at.z = 0;
        return at;
    }
    at = *point;
    z = at.z / 256 - (n << 12);
    if (z > 0 && z < 0x200) {
        section = &tunnelSections[n];
        middleX = section->x;
        middleY = section->y;
        x = middleX << 8;
        dx = x - at.x;
        y = middleY << 8;
        dy = y - at.y;
        switch (section->obstacle) {
        case 2:
            at.x = point->x + 1;
            at.y = 1 + point->y;
            section->obstacleHealth -= damage * 4;
            if (section->obstacleHealth <= 0) {
                section->obstacle = 3;
                v.at.x = at.x;
                v.at.y = at.y;
                v.at.z = at.z;
                newExplosion(&v, section->radiusX1 << 8, 1, 1);
            }
            break;
        case 4:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = section->y << 8;
            break;
        case 5:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = section->y << 8;
            break;
        case 6:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = section->x << 8;
            break;
        case 7:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = section->x << 8;
            break;
        case 8:
            t = (section->x - section->open + section->radiusX1) << 8;
            if (t > at.x)
                at.x = t;
            break;
        case 9:
            t = (section->x + section->open - section->radiusX1) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 10:
            t = (section->y - section->open + section->radiusY1) << 8;
            if (t > at.y)
                at.y = t;
            break;
        case 11:
            t = (section->y + section->open - section->radiusY1) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 12:
            if (dy < 0)
                at.y = section->y << 8;
            break;
        case 13:
            if (dy > 0)
                at.y = section->y << 8;
            break;
        case 14:
            if (dx > 0)
                at.x = section->x << 8;
            break;
        case 15:
            if (dx < 0)
                at.x = section->x << 8;
            break;
        case 1:
        case 3:
        case 16:
        case 17:
            break;
        case 18:
            sinA = sine(-section->phase);
            cosA = cosine(-section->phase);
            side = -dx;
            a = fixMul(cosA, side) - fixMul(sinA, -dy);
            along = fixMul(sinA, side) + fixMul(cosA, -dy);
            if (a >= 0 && a < section->radiusX1 / 16 * 256)
                a = section->radiusX1 / 16 * 256;
            if (a < 0 && a > -section->radiusX1 / 16 * 256)
                a = -section->radiusX1 / 16 * 256;
            sinA = sine(section->phase);
            cosA = cosine(section->phase);
            t = (section->x << 8) + (fixMul(cosA, a) - fixMul(sinA, along));
            r = (section->y << 8) + (fixMul(sinA, a) + fixMul(cosA, along));
            at.x = t;
            at.y = r;
            break;
        case 19:
            t = (section->y - section->open) << 8;
            if (t > at.y)
                at.y = t;
            t = (section->y + section->open) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 20:
            t = (section->x - section->open) << 8;
            if (t > at.x)
                at.x = t;
            t = (section->x + section->open) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 21:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 22:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 23:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 24:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 25:
            if (section->phase < 0x8000) {
                at.x = x;
                at.y = y;
            }
            break;
        case 26:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 27:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 28:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 29:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 30:
            d = length2d(dx, dy);
            a = section->phase & 0xffff;
            if (a > 0x8000)
                a = 0x10000 - a;
            side = fixMul(section->radiusX1 << 8, a);
            if (d > side) {
                at.x = (section->x << 8) - mulDiv(dx, side, d);
                at.y = (section->y << 8) - mulDiv(dy, side, d);
            }
            break;
        }
    }
    at.x -= point->x;
    at.y -= point->y;
    at.z -= point->z;
    return at;
}

VEC tunnelCollision(VEC *point, int damage)
{
    VEC byWalls, byObstacle;

    byObstacle = hitObstacle(point, damage);
    byWalls = outsideWalls(point);
    byWalls.x += byObstacle.x;
    byWalls.y += byObstacle.y;
    byWalls.z += byObstacle.z;
    return byWalls;
}

/* Keeps the player's ship inside the tunnel */
int keepShipInTunnel(void)
{
    VEC at;
    int hit = 0;

    at.x = ship.at.x + 0x10000;
    at.y = ship.at.y + 0x10000;
    at.z = ship.at.z - 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x - 0x10000;
    at.y = ship.at.y + 0x10000;
    at.z = ship.at.z - 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x - 0x10000;
    at.y = ship.at.y - 0x10000;
    at.z = ship.at.z - 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x + 0x10000;
    at.y = ship.at.y - 0x10000;
    at.z = ship.at.z - 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x + 0x10000;
    at.y = ship.at.y + 0x10000;
    at.z = ship.at.z + 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x - 0x10000;
    at.y = ship.at.y + 0x10000;
    at.z = ship.at.z + 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x - 0x10000;
    at.y = ship.at.y - 0x10000;
    at.z = ship.at.z + 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.at.x + 0x10000;
    at.y = ship.at.y - 0x10000;
    at.z = ship.at.z + 0x10000;
    at = tunnelCollision(&at, 0x10000);
    ship.at.x += at.x;
    ship.at.y += at.y;
    ship.at.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    return hit;
}

/* Whether it touches the wall of the tunnel */
int touchesTunnel(VEC *point, int damage)
{
    VEC push;

    push = tunnelCollision(point, damage);
    if (push.x || push.y || push.z)
        return 1;
    return 0;
}

/* Draws the end of a tunnel */
void drawMouthEnd(SECTION *sections, int section, GROUNDTEXTURE *textures)
{
    int i, i2, face[22];
    SCALE scale;
    SECTION *p = &sections[section];

    for (i = 0; i < p->sideCount; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
    color(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->sideCount;
    for (i2 = 0; i2 < p->sideCount; i2++)
        face[6 + i2] = 100 + i2;
    flatFace(face);
}

void drawMouthSection(SECTION *sections, int section, GROUNDTEXTURE *textures)
{
    SECTION *a, *b;

    if (section < 0 || section > 127)
        error("Bad tunnel draw");
    if (sections[section].obstacle != 2)
        drawSectionWalls(&sections[section], section, textures);
    if (section > 0) {
        if (sections[section].sideCount == sections[section - 1].sideCount
            && sections[section].startAngle1 != sections[section - 1].endAngle1 && sections[section].sideCount == 4
                && sections[section - 1].sideCount == 4)
            drawRim(sections, section);
    }
    b = &sections[section];
    if (b->obstacle) {
        setTex(&textures[b->obstacleTexture]);
        drawObstruction(b);
    }
}

/* The mouth of a tunnel in the ground */
void drawTunnelMouth(VEC *point, SECTION *sections, GROUNDTEXTURE *textures)
{
    CAMERA camera;
    SCALE scale;
    VEC v;
    int i, away, heading, pitch;
    float length;

    v = groundNormal(point->z, point->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    for (i = 4; i >= 0; i--) {
        away = i << 20;
        if (away == 0)
            exactTexture = 1;
        else
            exactTexture = 0;
        camera.at.x = point->x + fixMul(v.x, away);
        camera.at.y = point->y + fixMul(v.y, away);
        camera.at.z = point->z + fixMul(v.z, away);
        setPlace(&camera);
        scale.scale = 256;
        resize(&scale);
        pushTurnedMatrix(pitch, 0, heading, 0, 0, 0);
        viewX += sections->x - sections[i].x;
        viewY += sections->y - sections[i].y;
        if (away == 0x400000)
            drawMouthEnd(sections, i, textures);
        drawMouthSection(sections, i, textures);
        popMatrix();
    }
}

/* The number of a texture of the tunnel among those that are loaded */
int findTunnelTexture(int texture)
{
    int i, found;

    if (texture < 0 || texture >= tunnelTextureCount)
        error("Bad texture index");
    found = -1;
    for (i = 0; i < mouthTextureCount; i++)
        if (!strcmp(mouthTextures[i].name, tunnelTextureList[texture].name)) {
            found = i;
            break;
        }
    if (found == -1) {
        found = mouthTextureCount;
        strcpy(mouthTextures[found].name, tunnelTextureList[texture].name);
        mouthTextures[found].changed = 0;
        setTex(&mouthTextures[found]);
        mouthTextureCount++;
        if (mouthTextureCount > 128)
            error("tltc too big!");
    }
    return found;
}

void swapNumbers(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

/* The game no longer reads a list of tunnels: there are none */
void forgetTunnels(char *name)
{
    tunnelCount = 0;
}

void writeTunnelList(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        error("Unable to open tunnel list");
    fprintf(f, "%d\n", tunnelCount);
    for (i = 0; i < tunnelCount; i++) {
        fprintf(f, "%s\n", tunnelFiles[i].name);
        fprintf(f, "%d,%d,%d\n", tunnelFiles[i].from.x, tunnelFiles[i].from.y, tunnelFiles[i].from.z);
        fprintf(f, "%d,%d,%d\n", tunnelFiles[i].to.x, tunnelFiles[i].to.y, tunnelFiles[i].to.z);
        fprintf(f, "%d\n", tunnelFiles[i].startLogic);
        fprintf(f, "%s\n", tunnelFiles[i].startClosedTexture);
        fprintf(f, "%s\n", tunnelFiles[i].startOpenTexture);
        fprintf(f, "%d\n", tunnelFiles[i].finishLogic);
        fprintf(f, "%s\n", tunnelFiles[i].finishClosedTexture);
        fprintf(f, "%s\n", tunnelFiles[i].finishOpenTexture);
        fprintf(f, "%d\n", tunnelFiles[i].toChamber);
    }
    fclose(f);
}

void drawMouthBarrier(VEC *point, SECTION *section)
{
    int heading, pitch;
    VEC v;
    CAMERA camera;
    float length;
    SCALE scale;

    v = groundNormal(point->z, point->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    camera.at.x = point->x;
    camera.at.y = point->y;
    camera.at.z = point->z;
    setPlace(&camera);
    scale.scale = 256;
    resize(&scale);
    pushTurnedMatrix(pitch, 0, heading, 0, 0, 0);
    barrierSection = *section;
    barrierSection.phase = (gameTime & 0x7fff) - frameTime;
    drawElectricField(&barrierSection);
    popMatrix();
}

/* Empty in the program, and nothing calls it; the name is ours */
void emptyMouth(int x, int z)
{
}
