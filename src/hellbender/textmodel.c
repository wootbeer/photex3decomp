#include "game.h"
#include <string.h>
#include <float.h>
#include <ctype.h>

/* Models as text, made of parts that move and break off: the bosses. The game reads them from the models folder.
   Here is also the makers' editor, that made them from the .ASC files of 3D Studio */

typedef struct { int vertex, u, v; } CORNER;
typedef struct { int command, count; VEC normal; int distance; CORNER corners[4]; } PARTFACE;

/* Whether the part can be shot off is legFlag; the model has only the health of its first part if that has no such flag */
typedef struct {
    char name[16];
    VEC pivot, *angles, *centers;               /* one of each for a frame */
    int parent, health, legFlag;
    VEC low, high, turn, at;
    int m[9];
    int vertexCount, faceCount;
    VERTEX *vertices;
    PARTFACE *faces;
    int *materials;                             /* one for a face, 255 is none */
    int childCount, children[16];
} BODYPART;

struct TEXTMODEL {
    int command, frameCount, position, time, timePerFrame, lastTime, materialCount;
    TEXTURENAME materials[64];
    VEC turn, at;
    int m[9];
    int magnification, partCount;
    BODYPART parts[64];
};

/* Three rows of four, and what matrixAngles makes of it */
typedef struct { float m[3][4]; VEC turn, at; } MATRIX;
typedef struct { int command, first, count; } WIPE;
typedef struct { int command, color; } COLOR;

extern int spanCount;
void turnPart(TEXTMODEL *model, int number, int angle), pitchPart(TEXTMODEL *model, int number, int angle);
int *color(int *command);
BLAST *newExplosion(VEC *point, int size, int kind, int flags);

char *partLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
int shownFaceCount = 0;

MATRIX readMatrix;
TEXTMODEL editedModel;
struct { VEC at; int u, v; } textureCorners[256];

/* The face commands made from the parts */
static PARTFACE shownFaces[500];

/* The angles and the place that a matrix stands for: ship.c's matrixToAngle with floats */
void matrixAngles(MATRIX *m)
{
    float pitch, cosP, cosB, sinB, sinH, bank, cosH, sinP;
    float heading;

    sinP = -m->m[1][2];
    cosP = sqrt(1.0 - sinP * sinP);
    if (sinP > -1.0 && sinP < 1.0)
        pitch = asin(sinP);
    else if (sinP <= -1.0)
        pitch = -16383.0;               /* a slip: 90 degrees, but taken for radians */
    else
        pitch = 16383.0;
    sinH = m->m[0][2] / cosP;
    cosH = m->m[2][2] / cosP;
    if (cosH > 1.0)
        cosH = 1.0;
    if (cosH < -1.0)
        cosH = -1.0;
    if (sinH < 0.707 && sinH > -0.707) {
        heading = asin(sinH);
        if (cosH < 0)
            heading = PI - heading;
    } else {
        heading = acos(cosH);
        if (sinH < 0)
            heading = -heading;
    }
    sinB = m->m[1][0] / cosP;
    cosB = m->m[1][1] / cosP;
    if (cosB > 1.0)
        cosB = 1.0;
    if (cosB < -1.0)
        cosB = -1.0;
    if (sinB < 0.707 && sinB > -0.707) {
        bank = asin(sinB);
        if (cosB < 0)
            bank = PI - bank;
    } else {
        bank = acos(cosB);
        if (sinB < 0)
            bank = -bank;
    }
    m->turn.x = (int)(pitch * (32768 / PI)) & 65535;
    m->turn.x = m->turn.x << 16 >> 16;
    m->turn.y = (int)(bank * (32768 / PI)) & 65535;
    m->turn.z = (int)(heading * (32767 / PI)) & 65535;
    m->at.x = m->m[0][3] * 256.0;
    m->at.y = m->m[1][3] * 256.0;
    m->at.z = m->m[2][3] * 256.0;
}

/* The direction and the distance of each face, from its first three corners */
void setPartNormals(BODYPART *part)
{
    int i;

    for (i = 0; i < part->faceCount; i++) {
        VERTEX *a, *b, *c;
        float ax, ay, az, bx, by, bz, x, y, z, length;
        PARTFACE *f = &part->faces[i];

        b = &part->vertices[f->corners[1].vertex];
        a = &part->vertices[f->corners[0].vertex];
        ax = b->x - a->x;
        ay = b->y - a->y;
        az = b->z - a->z;
        c = &part->vertices[f->corners[2].vertex];
        bx = c->x - b->x;
        by = c->y - b->y;
        bz = c->z - b->z;
        x = ay * bz - by * az;
        y = bx * az - ax * bz;
        z = ax * by - bx * ay;
        length = sqrt(x * x + y * y + z * z);
        if (length == 0)
            length = 1;
        x = x / length * 65535.0;
        y = y / length * 65535.0;
        z = z / length * 65535.0;
        f->normal.x = x;
        f->normal.y = y;
        f->normal.z = z;
        f->distance = a->x * x + a->y * y + a->z * z;
    }
}

/* Reads until this word comes */
void scanFor(FILE *f, char *word)
{
    char s[80], t[80];

    do {
        if (fscanf(f, "%s", s) != 1) {
            sprintf(t, "Hit end looking for : %s", word);
            error(t);
        }
    } while (strcmp(word, s));
}

/* Until a word that begins like this, and gives what follows after one more letter */
void scanForPartial(FILE *f, char *word, char *rest)
{
    char s[80], t[80];
    int n = strlen(word);

    do {
        if (fscanf(f, "%s", s) != 1) {
            sprintf(t, "Hit end looking for partial : %s", word);
            error(t);
        }
        s[n] = 0;
    } while (strcmp(word, s));
    strcpy(rest, &s[n + 1]);
}

/* Each corner of a face gets the place in the texture that the file has for its vertex */
void setTextureCorners(BODYPART *part)
{
    int i, j;

    for (i = 0; i < part->faceCount; i++) {
        PARTFACE *f = &part->faces[i];

        for (j = 0; j < f->count; j++) {
            f->corners[j].u = textureCorners[f->corners[j].vertex].u;
            f->corners[j].v = textureCorners[f->corners[j].vertex].v;
        }
    }
}

/* Faces with the same texture together */
void sortPartFaces(BODYPART *part)
{
    int i, j, material;
    PARTFACE f;

    for (i = 0; i < part->faceCount - 1; i++)
        for (j = i + 1; j < part->faceCount; j++)
            if (part->materials[j] < part->materials[i]) {
                f = part->faces[i];
                material = part->materials[i];
                part->materials[i] = part->materials[j];
                part->faces[i] = part->faces[j];
                part->materials[j] = material;
                part->faces[j] = f;
            }
}

void sortFaces(TEXTMODEL *model)
{
    int i;

    for (i = 0; i < model->partCount; i++)
        sortPartFaces(&model->parts[i]);
}

/* So big that the farthest corner has 32767 */
void scaleTextModel(TEXTMODEL *model)
{
    int i, j, most = 0x80000000;

    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        for (j = 0; j < part->vertexCount; j++) {
            if (abs(part->vertices[j].x) > most)
                most = abs(part->vertices[j].x);
            if (abs(part->vertices[j].y) > most)
                most = abs(part->vertices[j].y);
            if (abs(part->vertices[j].z) > most)
                most = abs(part->vertices[j].z);
        }
    }
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        for (j = 0; j < part->vertexCount; j++) {
            part->vertices[j].x = mulDiv(part->vertices[j].x, 32767, most);
            part->vertices[j].y = mulDiv(part->vertices[j].y, 32767, most);
            part->vertices[j].z = mulDiv(part->vertices[j].z, 32767, most);
        }
        for (j = 0; j < model->frameCount; j++) {
            part->centers[j].x = mulDiv(part->centers[j].x, 32767, most);
            part->centers[j].y = mulDiv(part->centers[j].y, 32767, most);
            part->centers[j].z = mulDiv(part->centers[j].z, 32767, most);
        }
    }
    model->magnification = 65536;
}

void widenBounds(int *a, int *low, int *high)
{
    if (*high < *a)
        *high = *a;
    if (*low > *a)
        *low = *a;
}

/* The box around each part */
void findBounds(TEXTMODEL *model)
{
    int i, j;
    VEC low, high;

    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        low.x = 0x7fffffff;
        low.y = 0x7fffffff;
        low.z = 0x7fffffff;
        high.x = 0x80000000;
        high.y = 0x80000000;
        high.z = 0x80000000;
        for (j = 0; j < part->vertexCount; j++) {
            widenBounds(&part->vertices[j].x, &low.x, &high.x);
            widenBounds(&part->vertices[j].y, &low.y, &high.y);
            widenBounds(&part->vertices[j].z, &low.z, &high.z);
        }
        part->low = low;
        part->high = high;
    }
}

void emptyTextModel(TEXTMODEL *model)
{
    int i;

    if (!model)
        error("Null model!");
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        free(part->angles);
        free(part->centers);
        free(part->vertices);
        free(part->faces);
        free(part->materials);
    }
    memset(model, 0, sizeof(TEXTMODEL));
}

void findChildren(TEXTMODEL *model)
{
    int i, j;

    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        part->childCount = 0;
        for (j = 0; j < model->partCount; j++)
            if (model->parts[j].parent == i) {
                part->children[part->childCount] = j;
                part->childCount++;
            }
    }
}

/* Reads a model of 3D Studio: the parts and how they move from KEYFRAME.TXT, the textures from the .ASC file */
void loadKeyframedAscModel(TEXTMODEL *model)
{
    char s[80], file[80], keyFile[80];
    FILE *f;
    int i, j, n;

    clearFrame();
    getString(file, 79, 0, 0, "Enter in .ASC file : ");
    if (!strlen(file))
        return;
    getString(keyFile, 79, 0, 0, "Enter in KEYFRAME.TXT file : ");
    if (!strlen(keyFile))
        return;
    f = fopen(keyFile, "rt");
    if (!f)
        error("Unable to open keyframe.txt");
    emptyTextModel(model);
    fscanf(f, "%d\n", &model->partCount);
    if (model->partCount > 64)
        error("Too many parts!");
    for (i = 0; i < model->partCount; i++) {
        fscanf(f, "%s\n", model->parts[i].name);
        fscanf(f, "%d\n", &model->parts[i].parent);
    }
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];
        float x, y, z;

        fgets(s, 80, f);
        fscanf(f, "%f %f %f\n", &x, &y, &z);
        part->pivot.x = x * 256.0;
        part->pivot.y = y * 256.0;
        part->pivot.z = z * 256.0;
        fscanf(f, "%d\n", &part->vertexCount);
        if (part->vertexCount > 256)
            error("Too many verticies!");
        part->vertices = malloc(part->vertexCount * sizeof(VERTEX));
        for (j = 0; j < part->vertexCount; j++) {
            float x, y, z, u, v;

            fscanf(f, "%f %f %f %f %f\n", &x, &y, &z, &u, &v);
            part->vertices[j].x = x * 256.0;
            part->vertices[j].y = y * 256.0;
            part->vertices[j].z = z * 256.0;
        }
        fscanf(f, "%d\n", &part->faceCount);
        part->faces = malloc(part->faceCount * sizeof(PARTFACE));
        part->materials = malloc(part->faceCount * sizeof(int));
        for (j = 0; j < part->faceCount; j++) {
            int a, b, c, material;

            part->faces[j].count = 3;
            fscanf(f, "%d %d %d %d\n", &a, &b, &c, &material);
            part->faces[j].corners[0].vertex = a;
            part->faces[j].corners[1].vertex = b;
            part->faces[j].corners[2].vertex = c;
            part->materials[j] = material;
        }
    }
    fscanf(f, "%d\n", &model->frameCount);
    model->frameCount++;
    for (i = 0; i < model->partCount; i++) {
        model->parts[i].angles = malloc(model->frameCount * sizeof(VEC));
        model->parts[i].centers = malloc(model->frameCount * sizeof(VEC));
    }
    for (j = 0; j < model->frameCount; j++)
        for (i = 0; i < model->partCount; i++) {
            fgets(s, 80, f);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[0][0], &readMatrix.m[0][1], &readMatrix.m[0][2], &readMatrix.m[0][3]);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[1][0], &readMatrix.m[1][1], &readMatrix.m[1][2], &readMatrix.m[1][3]);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[2][0], &readMatrix.m[2][1], &readMatrix.m[2][2], &readMatrix.m[2][3]);
            matrixAngles(&readMatrix);
            model->parts[i].angles[j].x = readMatrix.turn.x;
            model->parts[i].angles[j].y = readMatrix.turn.y;
            model->parts[i].angles[j].z = readMatrix.turn.z;
            model->parts[i].centers[j].x = readMatrix.at.x;
            model->parts[i].centers[j].y = readMatrix.at.y;
            model->parts[i].centers[j].z = readMatrix.at.z;
        }
    fclose(f);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];
        float u, v;

        if (part->faceCount && part->vertexCount) {
            f = fopen(file, "rt");
            sprintf(s, "\"%s\"", part->name);
            scanFor(f, s);
            scanFor(f, "Mapped");
            scanFor(f, "Vertex");
            scanFor(f, "list:");
            for (j = 0; j < part->vertexCount; j++) {
                scanForPartial(f, "U", s);
                u = atof(s);
                scanForPartial(f, "V", s);
                v = 1.0 - atof(s);
                textureCorners[j].u = u * 16777216.0;
                textureCorners[j].v = v * 16777216.0;
            }
            setTextureCorners(part);
            scanFor(f, "Face");
            scanFor(f, "list:");
            for (j = 0; j < part->faceCount; j++)
                if (part->materials[j] != 255) {
                    char *name = model->materials[part->materials[j]].name;

                    if (!*name) {
                        sprintf(s, "%d:", j);
                        scanFor(f, s);
                        scanForPartial(f, "Material:", s);
                        n = strlen(s);
                        sprintf(&s[n - 1], ".RAW");
                        strcpy(name, s);
                    }
                }
            fclose(f);
        }
    }
    scaleTextModel(model);
    findBounds(model);
    for (i = 0; i < model->partCount; i++) {
        setPartNormals(&model->parts[i]);
        model->parts[i].health = 65535;
    }
    sortFaces(model);
    while (*model->materials[model->materialCount].name) {
        model->materialCount++;
        if (model->materialCount > 64)
            error("Too many materials!");
    }
    model->timePerFrame = 0x4000;
    findChildren(model);
}

/* Turned by pitch, bank and heading, moved to x, y, z */
MATRIX makeMatrix(float pitch, float bank, float heading, float x, float y, float z)
{
    MATRIX m;
    float sinP, cosP, sinB, cosB, sinH, cosH;

    sinP = sin(pitch * (PI / 32768));
    cosP = cos(pitch * (PI / 32768));
    sinB = sin(bank * (PI / 32768));
    cosB = cos(bank * (PI / 32768));
    sinH = sin(heading * (PI / 32768));
    cosH = cos(heading * (PI / 32768));
    m.m[0][0] = cosH * cosB + sinH * sinB * sinP;
    m.m[0][1] = sinH * cosB * sinP - cosH * sinB;
    m.m[0][2] = sinH * cosP;
    m.m[1][0] = sinB * cosP;
    m.m[1][1] = cosB * cosP;
    m.m[1][2] = -sinP;
    m.m[2][0] = cosH * sinB * sinP - sinH * cosB;
    m.m[2][1] = sinH * sinB + cosH * cosB * sinP;
    m.m[2][2] = cosH * cosP;
    m.m[0][3] = x / 256.0;
    m.m[1][3] = y / 256.0;
    m.m[2][3] = z / 256.0;
    return m;
}

/* The corners of a part get the numbers from first on */
void viewPart(BODYPART *part, TEXTMODEL *model, int first)
{
    int i;
    VEC v;

    pushTurnedMatrix(part->turn.x, part->turn.y, part->turn.z, part->at.x, part->at.y, part->at.z);
    for (i = 0; i < part->vertexCount; i++) {
        v.x = part->vertices[i].x;
        v.y = part->vertices[i].y;
        v.z = part->vertices[i].z;
        worldToView(first + i, &v);
    }
    popMatrix();
}

void drawPart(BODYPART *part, TEXTMODEL *model, int first)
{
    int i;
    PARTFACE *f;

    pushTurnedMatrix(part->turn.x, part->turn.y, part->turn.z, part->at.x, part->at.y, part->at.z);
    for (i = 0; i < part->faceCount; i++)
        if (faceSeen((int *)&part->faces[i].normal)) {
            f = &shownFaces[shownFaceCount];
            shownFaceCount++;
            if (shownFaceCount >= 500) {
                popMatrix();
                return;
            }
            *f = part->faces[i];
            f->corners[0].vertex += first;
            f->corners[1].vertex += first;
            f->corners[2].vertex += first;
            f->corners[3].vertex += first;
            if (useZFlag) {
                if (part->materials[i] == 255) {
                    flatShadeFlag = 1;
                    drawDepthFaceUV((int *)f);
                    flatShadeFlag = 0;
                } else {
                    setTex((int *)&model->materials[part->materials[i]]);
                    drawDepthFaceUV((int *)f);
                }
            } else if (part->materials[i] != 255) {
                f->command = 24;
                addFace((int *)f, (int *)&model->materials[part->materials[i]], 0);
            }
        }
    popMatrix();
}

void drawPartName(BODYPART *part)
{
    VEC v;
    int x, y;

    pushTurnedMatrix(part->turn.x, part->turn.y, part->turn.z, part->at.x, part->at.y, part->at.z);
    v.x = 0;
    v.y = 0;
    v.z = 0;
    worldToView(0, &v);
    if (!(vertices[0].sx & 0x80000000)) {
        x = vertices[0].sx / 65536;
        y = vertices[0].sy / 65536;
        drawText(part->name, x - textWidth(part->name) / 2, y);
    }
    popMatrix();
}

void drawBoxSide(int a, int b, int c, int d)
{
    FACE f;

    f.count = 4;
    f.normalX = 0;
    f.normalY = 0;
    f.normalZ = 0;
    f.distance = 0;
    f.v[0] = a;
    f.v[1] = b;
    f.v[2] = c;
    f.v[3] = d;
    flatFace((int *)&f);
}

void drawPartBox(BODYPART *part)
{
    VEC v;
    COLOR command;

    pushTurnedMatrix(part->turn.x, part->turn.y, part->turn.z, part->at.x, part->at.y, part->at.z);
    v.x = part->high.x;
    v.y = part->high.y;
    v.z = part->low.z;
    worldToView(0, &v);
    v.z = part->high.z;
    worldToView(1, &v);
    v.x = part->low.x;
    worldToView(2, &v);
    v.z = part->low.z;
    worldToView(3, &v);
    v.x = part->high.x;
    v.y = part->low.y;
    v.z = part->low.z;
    worldToView(4, &v);
    v.z = part->high.z;
    worldToView(5, &v);
    v.x = part->low.x;
    worldToView(6, &v);
    v.z = part->low.z;
    worldToView(7, &v);
    command.color = 0;
    color((int *)&command);
    drawBoxSide(0, 1, 5, 4);
    drawBoxSide(1, 2, 6, 5);
    drawBoxSide(2, 3, 7, 6);
    drawBoxSide(0, 3, 7, 4);
    drawBoxSide(0, 1, 2, 3);
    drawBoxSide(4, 5, 6, 7);
    popMatrix();
}

void setPartMatrix(BODYPART *part)
{
    int sinP, cosP, sinB, cosB, sinH, cosH;

    sinP = sine(part->turn.x);
    cosP = cosine(part->turn.x);
    sinB = sine(part->turn.y);
    cosB = cosine(part->turn.y);
    sinH = sine(part->turn.z);
    cosH = cosine(part->turn.z);
    part->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    part->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    part->m[2] = fixMul(sinH, cosP);
    part->m[3] = fixMul(sinB, cosP);
    part->m[4] = fixMul(cosB, cosP);
    part->m[5] = -sinP;
    part->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    part->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    part->m[8] = fixMul(cosH, cosP);
}

void setModelMatrix(TEXTMODEL *model)
{
    int sinP, cosP, sinB, cosB, sinH, cosH;

    sinP = sine(model->turn.x);
    cosP = cosine(model->turn.x);
    sinB = sine(model->turn.y);
    cosB = cosine(model->turn.y);
    sinH = sine(model->turn.z);
    cosH = cosine(model->turn.z);
    model->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    model->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    model->m[2] = fixMul(sinH, cosP);
    model->m[3] = fixMul(sinB, cosP);
    model->m[4] = fixMul(cosB, cosP);
    model->m[5] = -sinP;
    model->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    model->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    model->m[8] = fixMul(cosH, cosP);
}

int angleBetween(int a, int b)
{
    return (a - b) << 16 >> 16;
}

/* Once in a frame: the parts are between the places of this moment and those of the next */
void moveTextModel(TEXTMODEL *model)
{
    int length, n, next, part, i;

    if (model->lastTime != gameTime) {
        model->lastTime = gameTime;
        length = model->frameCount * model->timePerFrame;
        model->time = gameTime % length;
        if (model->time >= length)
            model->time -= length;
        model->position = mulDiv(model->time, 65536, model->timePerFrame);
        n = model->position / 65536;
        next = n + 1;
        if (next >= model->frameCount)
            next = 0;
        part = model->position & 0xffff;
        for (i = 0; i < model->partCount; i++) {
            BODYPART *p = &model->parts[i];

            p->turn.x = p->angles[n].x + fixMul(angleBetween(p->angles[next].x, p->angles[n].x), part);
            p->turn.y = p->angles[n].y + fixMul(angleBetween(p->angles[next].y, p->angles[n].y), part);
            p->turn.z = p->angles[n].z + fixMul(angleBetween(p->angles[next].z, p->angles[n].z), part);
            p->at.x = p->centers[n].x + fixMul(p->centers[next].x - p->centers[n].x, part);
            p->at.y = p->centers[n].y + fixMul(p->centers[next].y - p->centers[n].y, part);
            p->at.z = p->centers[n].z + fixMul(p->centers[next].z - p->centers[n].z, part);
            setPartMatrix(p);
        }
        setModelMatrix(model);
    }
}

void drawTextModel(TEXTMODEL *model)
{
    int i, first;
    SCALE scale;
    WIPE all;

    scale.scale = model->magnification;
    resize((int *)&scale);
    pushTurnedMatrix(model->turn.x, model->turn.y, model->turn.z, model->at.x, model->at.y, model->at.z);
    shownFaceCount = 0;
    first = 0;
    for (i = 0; i < model->partCount; i++) {
        viewPart(&model->parts[i], model, first);
        first += model->parts[i].vertexCount;
    }
    if (useZFlag) {
        all.first = 0;
        all.count = first;
        wipe((int *)&all);
    } else
        forgetFaces();
    first = 0;
    for (i = 0; i < model->partCount; i++) {
        if (model->parts[i].health > 0)
            drawPart(&model->parts[i], model, first);
        first += model->parts[i].vertexCount;
    }
    if (!useZFlag)
        drawAddedFaces();
    moveTextModel(model);
    popMatrix();
}

/* First b, then a */
MATRIX joinMatrices(MATRIX *a, MATRIX *b)
{
    MATRIX m;

    m.m[0][0] = a->m[0][0] * b->m[0][0] + a->m[0][1] * b->m[1][0] + a->m[0][2] * b->m[2][0];
    m.m[0][1] = a->m[0][0] * b->m[0][1] + a->m[0][1] * b->m[1][1] + a->m[0][2] * b->m[2][1];
    m.m[0][2] = a->m[0][0] * b->m[0][2] + a->m[0][1] * b->m[1][2] + a->m[0][2] * b->m[2][2];
    m.m[1][0] = a->m[1][0] * b->m[0][0] + a->m[1][1] * b->m[1][0] + a->m[1][2] * b->m[2][0];
    m.m[1][1] = a->m[1][0] * b->m[0][1] + a->m[1][1] * b->m[1][1] + a->m[1][2] * b->m[2][1];
    m.m[1][2] = a->m[1][0] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[1][2] * b->m[2][2];
    m.m[2][0] = a->m[2][0] * b->m[0][0] + a->m[2][1] * b->m[1][0] + a->m[2][2] * b->m[2][0];
    m.m[2][1] = a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1] + a->m[2][2] * b->m[2][1];
    m.m[2][2] = a->m[2][0] * b->m[0][2] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2];
    m.m[0][3] = a->m[0][0] * b->m[0][3] + a->m[0][1] * b->m[1][3] + a->m[0][2] * b->m[2][3] + a->m[0][3];
    m.m[1][3] = a->m[1][0] * b->m[0][3] + a->m[1][1] * b->m[1][3] + a->m[1][2] * b->m[2][3] + a->m[1][3];
    m.m[2][3] = a->m[2][0] * b->m[0][3] + a->m[2][1] * b->m[1][3] + a->m[2][2] * b->m[2][3] + a->m[2][3];
    return m;
}

/* A pitch of just 90 degrees would lose the heading */
void avoidUpright(TEXTMODEL *model)
{
    if (model->turn.x == 0xc000)
        model->turn.x = 0xc200;
    if (model->turn.x == 0x4000)
        model->turn.x = 0x3e00;
}

/* The makers' window to look at a model and turn it */
void viewKeyframedModel(TEXTMODEL *model)
{
    int spins = 0, names = 0, part = 0, pitch = 0, bank = 0, heading = 0, x = 0, y = 0, z = -0x40000;
    int before, now, keptZoom, i;
    char s[80];
    CAMERA camera;

    keptZoom = zoom;
    zoom = 32768;
    setLightVector(-32767, 46333, 32767);
    before = getTime();
    for (;;) {
        if (spins) {
            pitch = 0x1000;
            heading += frameTime / 4;
        }
        clearWindow(0x1f1f1f1f);
        initKeyBuffer();
        clearZbuffer();
        if (keys[13]) {
            zoom >>= 1;
            if (zoom < 256)
                zoom = 256;
            keys[13] = 0;
        }
        if (keys[12]) {
            zoom *= 2;
            if (zoom > 0x1000000)
                zoom = 0x1000000;
            keys[12] = 0;
        }
        if (!keys[42]) {
            if (keys[75]) {
                x -= frameTime;
                spins = 0;
            }
            if (keys[77]) {
                x += frameTime;
                spins = 0;
            }
            if (keys[72]) {
                z += frameTime;
                spins = 0;
            }
            if (keys[80]) {
                z -= frameTime;
                spins = 0;
            }
            if (keys[16]) {
                y += frameTime;
                spins = 0;
            }
            if (keys[30]) {
                y -= frameTime;
                spins = 0;
            }
        } else {
            if (keys[72]) {
                pitch += frameTime / 2;
                spins = 0;
            }
            if (keys[80]) {
                pitch -= frameTime / 2;
                spins = 0;
            }
            if (keys[75]) {
                heading -= frameTime / 2;
                spins = 0;
            }
            if (keys[77]) {
                heading += frameTime / 2;
                spins = 0;
            }
            if (keys[71]) {
                bank -= frameTime / 2;
                spins = 0;
            }
            if (keys[73]) {
                bank += frameTime / 2;
                spins = 0;
            }
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        setCameraMatrix(0, 0, 0);
        eyeX = x;
        eyeY = y;
        eyeZ = z;
        camera.at.x = 0;
        camera.at.y = 0;
        camera.at.z = 0;
        setPlace((int *)&camera);
        pushTurnedMatrix(pitch, bank, heading, 0, 0, 0);
        if (keys[48]) {
            keys[48] = 0;
            part++;
            if (part >= model->partCount)
                part = 0;
        }
        if (part) {
            pushTurnedMatrix(model->turn.x, model->turn.y, model->turn.z, model->at.x, model->at.y, model->at.z);
            drawPartBox(&model->parts[part]);
            popMatrix();
        }
        if (model->frameCount == 1) {
            turnPart(model, 7, gameTime / 8);
            pitchPart(model, 8, gameTime / 8);
        }
        drawTextModel(model);
        if (keys[25]) {
            keys[25] = 0;
            names = 1 - names;
        }
        if (names) {
            pushTurnedMatrix(model->turn.x, model->turn.y, model->turn.z, model->at.x, model->at.y, model->at.z);
            for (i = 0; i < model->partCount; i++)
                drawPartName(&model->parts[i]);
            popMatrix();
        }
        popMatrix();
        if (keys[45]) {
            keys[45] = 0;
            pitch = (pitch + 0x2000) & 0xc000;
            bank = (bank + 0x2000) & 0xc000;
            heading = (heading + 0x2000) & 0xc000;
            model->turn.x += pitch;
            model->turn.y += bank;
            model->turn.z += heading;
            avoidUpright(model);
            heading = 0;
            bank = 0;
            pitch = 0;
        }
        if (keys[19]) {
            keys[19] = 0;
            pitch = 0;
            bank = 0;
            heading = 0;
            x = 0;
            y = 0;
            z = -0x20000;
            zoom = 65536;
        }
        sprintf(s, "%f", 65536.0 / frameTime);
        drawText(s, viewRight - 60, viewBottom - 7);
        sprintf(s, "SC : %d PC : %d", spanCount, polygonCount);
        drawText(s, viewTop, viewBottom - 7);
        sprintf(s, "Frame : %d", model->position / 65536);
        drawText(s, 0, 0);
        sprintf(s, "Current part : %s", model->parts[part].name);
        drawText(s, 0, viewBottom - 14);
        spanCount = 0;
        polygonCount = 0;
        flipFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        before = now;
        gameTime += frameTime;
        if (quitFlag)
            return;
        if (keys[61]) {
            keys[61] = 0;
            endOfLogoFilms();
        }
        if (keys[57] || keys[1]) {
            keys[57] = 0;
            zoom = keptZoom;
            return;
        }
    }
}

/* Its middle becomes the middle of all corners */
void centerModel(TEXTMODEL *model)
{
    MATRIX b, a;
    double lowest, sumX, sumY, sumZ, x, y, z, x1, y1, z1;
    int n, i, j;

    lowest = FLT_MAX;
    sumX = 0;
    sumY = 0;
    sumZ = 0;
    n = 0;
    a = makeMatrix(model->turn.x, model->turn.y, model->turn.z, 0, 0, 0);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        b = makeMatrix(part->angles[0].x, part->angles[0].y, part->angles[0].z, part->centers[0].x, part->centers[0].y,
            part->centers[0].z);
        for (j = 0; j < part->vertexCount; j++) {
            x1 = part->vertices[j].x / 256.0;
            y1 = part->vertices[j].y / 256.0;
            z1 = part->vertices[j].z / 256.0;
            x = b.m[0][0] * x1 + b.m[0][1] * y1 + b.m[0][2] * z1 + b.m[0][3];
            y = b.m[1][0] * x1 + b.m[1][1] * y1 + b.m[1][2] * z1 + b.m[1][3];
            z = b.m[2][0] * x1 + b.m[2][1] * y1 + b.m[2][2] * z1 + b.m[2][3];
            x1 = x;
            y1 = y;
            z1 = z;
            x = a.m[0][0] * x1 + a.m[0][1] * y1 + a.m[0][2] * z1;
            y = a.m[1][0] * x1 + a.m[1][1] * y1 + a.m[1][2] * z1;
            z = a.m[2][0] * x1 + a.m[2][1] * y1 + a.m[2][2] * z1;
            if (y < lowest)
                lowest = y;
            sumX += x;
            sumY += y;
            sumZ += z;
            n++;
        }
    }
    sumX /= n;
    sumY /= n;
    sumZ /= n;
    model->at.y = sumY * -256.0;
    model->at.x = sumX * -256.0;
    model->at.z = sumZ * -256.0;
}

/* The same, but its lowest corner is on the ground */
void groundModel(TEXTMODEL *model)
{
    MATRIX b, a;
    double sumX, sumY, sumZ, lowest, x, y, z, x1, y1, z1;
    int i, j, n;

    lowest = FLT_MAX;
    sumX = 0;
    sumY = 0;
    sumZ = 0;

    n = 0;

    a = makeMatrix(model->turn.x, model->turn.y, model->turn.z, 0, 0, 0);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        b = makeMatrix(part->angles[0].x, part->angles[0].y, part->angles[0].z, part->centers[0].x, part->centers[0].y,
            part->centers[0].z);
        for (j = 0; j < part->vertexCount; j++) {
            x1 = part->vertices[j].x / 256.0;
            y1 = part->vertices[j].y / 256.0;
            z1 = part->vertices[j].z / 256.0;
            x = b.m[0][0] * x1 + b.m[0][1] * y1 + b.m[0][2] * z1 + b.m[0][3];
            y = b.m[1][0] * x1 + b.m[1][1] * y1 + b.m[1][2] * z1 + b.m[1][3];
            z = b.m[2][0] * x1 + b.m[2][1] * y1 + b.m[2][2] * z1 + b.m[2][3];
            x1 = x;
            y1 = y;
            z1 = z;
            x = a.m[0][0] * x1 + a.m[0][1] * y1 + a.m[0][2] * z1;
            y = a.m[1][0] * x1 + a.m[1][1] * y1 + a.m[1][2] * z1;
            z = a.m[2][0] * x1 + a.m[2][1] * y1 + a.m[2][2] * z1;
            if (y < lowest)
                lowest = y;
            sumX += x;
            sumY += y;
            sumZ += z;
            n++;
        }
    }
    sumX /= n;
    sumZ /= n;
    model->at.y = lowest * -256.0;
    model->at.x = sumX * -256.0;
    model->at.z = sumZ * -256.0;
}

/* As scanFor, but the end of the file is no error */
int findWord(FILE *f, char *word)
{
    char s[80];

    do {
        if (fscanf(f, "%s", s) != 1)
            return 0;
    } while (strcmp(word, s));
    return 1;
}

/* The number of a texture, a new one if the model does not have it */
int findMaterial(TEXTMODEL *model, char *name)
{
    int i;

    for (i = 0; i < model->materialCount; i++)
        if (!strcmp(model->materials[i].name, name))
            return i;
    strcpy(model->materials[model->materialCount].name, name);
    model->materialCount++;
    if (model->materialCount > 64)
        error("Too many materials!");
    return model->materialCount - 1;
}

VEC partMiddle(BODYPART *part)
{
    double x, y, z;
    int i;
    VEC v;

    x = y = z = 0;
    for (i = 0; i < part->vertexCount; i++) {
        x += part->vertices[i].x;
        y += part->vertices[i].y;
        z += part->vertices[i].z;
    }
    if (part->vertexCount) {
        x /= part->vertexCount;
        y /= part->vertexCount;
        z /= part->vertexCount;
    }
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

/* The same without KEYFRAME.TXT: each object of the .ASC file is a part, and nothing moves */
void loadAscModel(TEXTMODEL *model)
{
    char file[80], s[80];
    FILE *f;
    int j, i, mapped, n;
    BODYPART *part;
    VEC v;

    clearFrame();
    getString(file, 79, 0, 0, "Enter in .ASC file : ");
    if (!strlen(file))
        return;
    f = fopen(file, "rt");
    emptyTextModel(model);
    for (;;) {
        n = findWord(f, "object:");
        if (!n)
            break;
        part = &model->parts[model->partCount];
        model->partCount++;
        if (model->partCount > 64)
            error("Too many parts!");
        fscanf(f, "%s", s);
        s[strlen(s) - 1] = 0;
        strcpy(part->name, &s[1]);
        scanFor(f, "Vertices:");
        fscanf(f, "%d", &part->vertexCount);
        if (part->vertexCount > 256)
            error("Too many verticies!");
        part->vertices = malloc(part->vertexCount * sizeof(VERTEX));
        scanFor(f, "Faces:");
        fscanf(f, "%d", &part->faceCount);
        part->faces = malloc(part->faceCount * sizeof(PARTFACE));
        part->materials = malloc(part->faceCount * sizeof(int));
        part->angles = malloc(2 * sizeof(VEC));
        part->centers = malloc(2 * sizeof(VEC));
        mapped = 0;
        do {
            if (fscanf(f, "%s", s) != 1)
                error("Bad parse 1");
            if (!memcmp(s, "Mapped", 7))
                mapped = 1;
        } while (memcmp(s, "Vertex", 7));
        scanFor(f, "list:");
        for (i = 0; i < part->vertexCount; i++) {
            scanForPartial(f, "X", s);
            part->vertices[i].x = atof(s) * 256.0;
            scanForPartial(f, "Y", s);
            part->vertices[i].y = atof(s) * 256.0;
            scanForPartial(f, "Z", s);
            part->vertices[i].z = atof(s) * 256.0;
            if (mapped) {
                scanForPartial(f, "U", s);
                textureCorners[i].u = atof(s) * 16777216.0;
                scanForPartial(f, "V", s);
                textureCorners[i].v = (1.0 - atof(s)) * 16777216.0;
            }
        }
        scanFor(f, "Face");
        scanFor(f, "list:");
        for (i = 0; i < part->faceCount; i++) {
            scanFor(f, "Face");
            scanForPartial(f, "A", s);
            part->faces[i].corners[0].vertex = atoi(s);
            scanForPartial(f, "B", s);
            part->faces[i].corners[1].vertex = atoi(s);
            scanForPartial(f, "C", s);
            part->faces[i].corners[2].vertex = atoi(s);
            part->faces[i].count = 3;
            scanForPartial(f, "AB:", s);
            scanForPartial(f, "BC:", s);
            scanForPartial(f, "CA:", s);
            if (mapped) {
                part->materials[i] = 255;
                for (;;) {
                    if (fscanf(f, "%s", s) != 1)
                        error("Bad parse 2");
                    n = strlen(s);
                    s[8] = 0;
                    if (!memcmp(s, "Material", 9)) {
                        sprintf(&s[n - 1], ".RAW");
                        part->materials[i] = findMaterial(model, &s[10]);
                        break;
                    }
                    if (!memcmp(s, "Smoothin", 9))
                        break;
                }
            }
        }
        setTextureCorners(part);
    }
    for (i = 0; i < model->partCount; i++) {
        part = &model->parts[i];
        part->health = 65535;
        v = partMiddle(part);
        for (j = 0; j < part->vertexCount; j++) {
            part->vertices[j].x -= v.x;
            part->vertices[j].y -= v.y;
            part->vertices[j].z -= v.z;
        }
        part->centers[0] = v;
        part->angles[0].x = 0;
        part->angles[0].y = 0;
        part->angles[0].z = 0;
        part->angles[1].x = 32768;
        part->angles[1].y = 32768;
        part->angles[1].z = 32768;
        part->centers[1] = v;
    }
    model->frameCount = 1;
    model->parts[0].parent = -1;
    scaleTextModel(model);
    findBounds(model);
    for (i = 0; model->partCount > i; i++)
        setPartNormals(&model->parts[i]);
    sortFaces(model);
    model->timePerFrame = 0;
    findChildren(model);
}

void editPart(BODYPART *part, TEXTMODEL *model)
{
    char s[80];
    int c, n;

    do {
        clearFrame();
        drawText("Demented part editor II", 0, 0);
        sprintf(s, "1. Part Name : %s", part->name);
        drawText(s, 0, 14);
        if (part->parent != -1)
            sprintf(s, "2. Parent : %s", model->parts[part->parent].name);
        else
            sprintf(s, "2. Parent : root");
        drawText(s, 0, 21);
        sprintf(s, "3. Hit points : %d", part->health);
        drawText(s, 0, 28);
        if (part->legFlag)
            sprintf(s, "4. Blow off part : Yes!");
        else
            sprintf(s, "4. Blow off part : No");
        drawText(s, 0, 35);
        flipFrame();
        c = toupper(getKey());
        switch (c) {
        case '1':
            getString(s, 15, 0, 70, "Enter in new part name : ");
            if (strlen(s))
                strcpy(part->name, s);
            break;
        case '2':
            getString(s, 15, 0, 70, "Enter in parent node, or -1 for root : ");
            if (strlen(s)) {
                n = atoi(s);
                if (n >= -1 && n < model->partCount)
                    part->parent = n;
            }
            break;
        case '3':
            getString(s, 15, 0, 70, "Enter in HP : ");
            if (strlen(s)) {
                n = atoi(s);
                if (n >= 1)
                    part->health = n;
            }
            break;
        case '4':
            part->legFlag = 1 - part->legFlag;
            break;
        }
    } while (c != 27);
}

void partEditor(TEXTMODEL *model)
{
    char s[80], parent[80];
    int i, y, c, n;

    do {
        clearFrame();
        drawText("Demented Part Editor", 0, 0);
        drawText("Part Name", 0, 14);
        drawText("Parent", screenWidth / 4, 14);
        drawText("HP", screenWidth / 2, 14);
        drawText("Leg", screenWidth * 3 / 4, 14);
        y = 28;
        for (i = 0; i < model->partCount; i++) {
            BODYPART *part = &model->parts[i];

            if (part->parent == -1)
                sprintf(parent, "Root");
            else
                sprintf(parent, "%s (%c)", model->parts[part->parent].name, partLetters[part->parent]);
            sprintf(s, "%c. %s", partLetters[i], part->name);
            drawText(s, 0, y);
            drawText(parent, screenWidth / 4, y);
            sprintf(s, "%d", part->health);
            drawText(s, screenWidth / 2, y);
            if (part->legFlag)
                sprintf(s, "Yes");
            else
                sprintf(s, "No");
            drawText(s, screenWidth * 3 / 4, y);
            y += 7;
        }
        y += 7;
        drawText("Press letter to edit this part", 0, y);
        flipFrame();
        waitNoKey();
        c = toupper(getKey());
        n = -1;
        for (i = 0; i < strlen(partLetters); i++)
            if (partLetters[i] == c) {
                n = i;
                break;
            }
        if (n != -1)
            editPart(&model->parts[n], model);
    } while (c != 27);
}

int areNear(float a, float b, float tolerance)
{
    if ((float)fabs(a - b) < tolerance)
        return 1;
    return 0;
}

/* Corners at nearly the same place become one, until there are no more */
void mergeVertices(BODYPART *part, float tolerance)
{
    int i, j, k, l, before, used;
    char s[80];

    do {
        before = part->vertexCount;
        for (i = 0; i < part->vertexCount - 1; i++) {
            clearFrame();
            sprintf(s, "Working on vertex : %d of %d", i, part->vertexCount);
            drawText(s, 0, 0);
            flipFrame();
            for (j = i + 1; j < part->vertexCount; j++)
                if (areNear(part->vertices[i].x, part->vertices[j].x, tolerance) && areNear(part->vertices[i].y,
                    part->vertices[j].y, tolerance)
                    && areNear(part->vertices[i].z, part->vertices[j].z, tolerance))
                    for (k = 0; k < part->faceCount; k++) {
                        PARTFACE *f = &part->faces[k];

                        for (l = 0; l < f->count; l++)
                            if (f->corners[l].vertex == j)
                                f->corners[l].vertex = i;
                    }
        }
        for (i = 0; i < part->vertexCount; i++) {
            used = -1;
            for (k = 0; k < part->faceCount; k++) {
                PARTFACE *f = &part->faces[k];

                for (l = 0; l < f->count; l++)
                    if (f->corners[l].vertex == i)
                        used = 1;
            }
            if (used == -1) {
                for (k = 0; k < part->faceCount; k++) {
                    PARTFACE *f = &part->faces[k];

                    for (l = 0; l < f->count; l++)
                        if (f->corners[l].vertex > i)
                            f->corners[l].vertex--;
                }
                for (k = i; k < part->vertexCount - 1; k++)
                    part->vertices[k] = part->vertices[k + 1];
                part->vertexCount--;
            }
        }
    } while (part->vertexCount != before);
}

void askMergeVertices(TEXTMODEL *model)
{
    char s[80];
    float tolerance;
    int i;

    clearFrame();
    getString(s, 20, 0, 0, "Enter tolerance [.1] : ");
    tolerance = 0.1;
    if (strlen(s))
        tolerance = atof(s);
    for (i = 0; i < model->partCount; i++)
        mergeVertices(&model->parts[i], tolerance);
}

int haveSameSide(CORNER *a, CORNER *b)
{
    int i, j, n = 0;

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++) {
            CORNER *p = &a[i], *q = &b[j];

            if (p->vertex == q->vertex)
                n++;
        }
    return n == 2;
}

/* Whether two faces are flat enough to be one */
int haveSameNormal(PARTFACE *first, PARTFACE *second)
{
    int ax, ay, az, bx, by, bz;

    ax = first->normal.x / 256;
    ay = first->normal.y / 256;
    az = first->normal.z / 256;
    bx = second->normal.x / 256;
    by = second->normal.y / 256;
    bz = second->normal.z / 256;
    if (abs(ax - bx) < 8 && abs(ay - by) < 8 && abs(az - bz) < 8)
        return 1;
    return 0;
}

void exchange(int *a, int *b)
{
    int kept = *a;

    *a = *b;
    *b = kept;
}

/* Two triangles with a common side become a face with four corners. It takes away the face after the first one, so the
   other must be that */
void joinTriangles(BODYPART *part, int a, int b)
{
    int i, j, k, n = 0, vertex[4], v[4], common[2], u[4];

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (part->faces[a].corners[i].vertex == part->faces[b].corners[j].vertex) {
                common[n] = part->faces[a].corners[i].vertex;
                n++;
            }
    for (i = 0; i < 3; i++) {
        vertex[i] = part->faces[a].corners[i].vertex;
        u[i] = part->faces[a].corners[i].u;
        v[i] = part->faces[a].corners[i].v;
    }
    for (i = 0; i < 3; i++)
        if (part->faces[b].corners[i].vertex != common[0] && part->faces[b].corners[i].vertex != common[1]) {
            vertex[3] = part->faces[b].corners[i].vertex;
            u[3] = part->faces[b].corners[i].u;
            v[3] = part->faces[b].corners[i].v;
        }
    for (i = 0; i < 4; i++) {
        j = (i + 1) & 3;
        if (vertex[i] == common[0] && vertex[j] == common[1]) {
            k = (j + 1) & 3;
            exchange(&vertex[j], &vertex[k]);
            exchange(&u[j], &u[k]);
            exchange(&v[j], &v[k]);
            break;
        }
    }
    part->faces[a].count = 4;
    for (i = 0; i < 4; i++) {
        part->faces[a].corners[i].vertex = vertex[i];
        part->faces[a].corners[i].u = u[i];
        part->faces[a].corners[i].v = v[i];
    }
    for (i = a + 1; i < part->faceCount - 1; i++)
        part->faces[i] = part->faces[i + 1];
    part->faceCount--;
}

void removeDoubleFaces(BODYPART *part)
{
    int i, j, k, n;

again:
    for (i = 0; i < part->faceCount - 1; i++)
        for (j = i + 1; j < part->faceCount; j++)
            if (part->faces[j].count == part->faces[i].count) {
                n = 0;
                for (k = 0; k < part->faces[i].count; k++)
                    if (part->faces[i].corners[k].vertex == part->faces[j].corners[k].vertex)
                        n++;
                if (n == part->faces[i].count) {
                    for (k = j; k < part->faceCount - 1; k++)
                        part->faces[k] = part->faces[k + 1];
                    part->faceCount--;
                    goto again;
                }
            }
}

/* A vertex that a face has twice; with less than three corners there is no face */
void removeDoubleCorners(BODYPART *part)
{
    int count;
    int j, n, twice, i, k;

again:
    for (i = 0; part->faceCount > i; i++) {
        count = part->faces[i].count;
        n = count;
        twice = -1;
        for (j = 0; j < n - 1; j++)
            for (k = j + 1; k < n; k++)
                if (part->faces[i].corners[k].vertex == part->faces[i].corners[j].vertex)
                    twice = part->faces[i].corners[j].vertex;
        if (twice != -1)
            for (j = 0; j < n; j++)
                if (part->faces[i].corners[j].vertex == twice) {
                    for (k = j; k < n - 1; k++)
                        part->faces[i].corners[k].vertex = part->faces[i].corners[k + 1].vertex;
                    part->faces[i].count--;
                    if (part->faces[i].count < 3) {
                        for (k = i; k < part->faceCount - 1; k++)
                            part->faces[k] = part->faces[1 + k];
                        part->faceCount--;
                    }
                    goto again;
                }
    }
}

void joinPartTriangles(BODYPART *part)
{
    int i, j;

    for (i = 0; i < part->faceCount - 1; i++) {
        j = i + 1;
        if (part->faces[i].count == 3 && part->faces[j].count == 3) {
            PARTFACE *first = &part->faces[i], *second = &part->faces[j];

            if (haveSameNormal(first, second) && haveSameSide(part->faces[i].corners, part->faces[j].corners))
                joinTriangles(part, i, j);
        }
    }
    removeDoubleFaces(part);
    removeDoubleCorners(part);
}

void joinModelTriangles(TEXTMODEL *model)
{
    int i;

    for (i = 0; i < model->partCount; i++)
        joinPartTriangles(&model->parts[i]);
}

void writeTextModel(TEXTMODEL *model, char *name)
{
    int i, j, k;
    FILE *f;

    f = openFile("models", name, "wt");
    if (!f)
        error("Bad save model filename");
    fprintf(f, "frameCount,timePerFrame\n");
    fprintf(f, "%d,%d\n", model->frameCount, model->timePerFrame);
    fprintf(f, "materialCount\n");
    fprintf(f, "%d\n", model->materialCount);
    fprintf(f, "materialList\n");
    for (i = 0; i < model->materialCount; i++)
        fprintf(f, "%s\n", model->materials[i].name);
    fprintf(f, "angle\n");
    fprintf(f, "%d,%d,%d\n", model->turn.x, model->turn.y, model->turn.z);
    fprintf(f, "center\n");
    fprintf(f, "%d,%d,%d\n", model->at.x, model->at.y, model->at.z);
    fprintf(f, "magPower\n");
    fprintf(f, "%d\n", model->magnification);
    fprintf(f, "partCount\n");
    fprintf(f, "%d\n", model->partCount);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        fprintf(f, "partName\n");
        fprintf(f, "%s\n", part->name);
        fprintf(f, "pivot\n");
        fprintf(f, "%d,%d,%d\n", part->pivot.x, part->pivot.y, part->pivot.z);
        fprintf(f, "angleList\n");
        for (j = 0; j < model->frameCount; j++)
            fprintf(f, "%d,%d,%d\n", part->angles[j].x, part->angles[j].y, part->angles[j].z);
        fprintf(f, "centerList\n");
        for (j = 0; j < model->frameCount; j++)
            fprintf(f, "%d,%d,%d\n", part->centers[j].x, part->centers[j].y, part->centers[j].z);
        fprintf(f, "parent,partHP,legFlag\n");
        fprintf(f, "%d,%d,%d\n", part->parent, part->health, part->legFlag);
        fprintf(f, "min\n");
        fprintf(f, "%d,%d,%d\n", part->low.x, part->low.y, part->low.z);
        fprintf(f, "max\n");
        fprintf(f, "%d,%d,%d\n", part->high.x, part->high.y, part->high.z);
        fprintf(f, "vertexCount,faceCount\n");
        fprintf(f, "%d,%d\n", part->vertexCount, part->faceCount);
        fprintf(f, "vertexList\n");
        for (j = 0; j < part->vertexCount; j++)
            fprintf(f, "%d,%d,%d\n", part->vertices[j].x, part->vertices[j].y, part->vertices[j].z);
        fprintf(f, "material and faceList\n");
        for (j = 0; j < part->faceCount; j++) {
            fprintf(f, "%d\n", part->materials[j]);
            fprintf(f, "%d,%d,%d,%d,%d", part->faces[j].count, part->faces[j].normal.x, part->faces[j].normal.y,
                part->faces[j].normal.z,
                part->faces[j].distance);
            for (k = 0; k < part->faces[j].count; k++)
                fprintf(f, ",%d,%d,%d", part->faces[j].corners[k].vertex, part->faces[j].corners[k].u,
                    part->faces[j].corners[k].v);
            fprintf(f, "\n");
        }
    }
    fclose(f);
}

void readTextModel(TEXTMODEL *model, char *name)
{
    FILE *f;
    int k, j, i;
    char s[80];

    emptyTextModel(model);
    f = openFile("models", name, "rt");
    if (!f)
        error("Bad load model filename");
    fgets(s, 80, f);
    fscanf(f, "%d,%d\n", &model->frameCount, &model->timePerFrame);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &model->materialCount);
    fgets(s, 80, f);
    for (i = 0; i < model->materialCount; i++) {
        fscanf(f, "%s\n", model->materials[i].name);
        model->materials[i].id = 0;
    }
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d\n", &model->turn.x, &model->turn.y, &model->turn.z);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d\n", &model->at.x, &model->at.y, &model->at.z);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &model->magnification);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &model->partCount);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        fgets(s, 80, f);
        fscanf(f, "%s\n", part->name);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &part->pivot.x, &part->pivot.y, &part->pivot.z);
        part->angles = malloc(model->frameCount * sizeof(VEC));
        part->centers = malloc(model->frameCount * sizeof(VEC));
        fgets(s, 80, f);
        for (j = 0; j < model->frameCount; j++)
            fscanf(f, "%d,%d,%d\n", &part->angles[j].x, &part->angles[j].y, &part->angles[j].z);
        fgets(s, 80, f);
        for (j = 0; j < model->frameCount; j++)
            fscanf(f, "%d,%d,%d\n", &part->centers[j].x, &part->centers[j].y, &part->centers[j].z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &part->parent, &part->health, &part->legFlag);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &part->low.x, &part->low.y, &part->low.z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &part->high.x, &part->high.y, &part->high.z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d\n", &part->vertexCount, &part->faceCount);
        part->vertices = malloc(part->vertexCount * sizeof(VERTEX));
        part->faces = malloc(part->faceCount * sizeof(PARTFACE));
        part->materials = malloc(part->faceCount * sizeof(int));
        fgets(s, 80, f);
        for (j = 0; j < part->vertexCount; j++)
            fscanf(f, "%d,%d,%d\n", &part->vertices[j].x, &part->vertices[j].y, &part->vertices[j].z);
        fgets(s, 80, f);
        for (j = 0; j < part->faceCount; j++) {
            fscanf(f, "%d\n", &part->materials[j]);
            fscanf(f, "%d,%d,%d,%d,%d", &part->faces[j].count, &part->faces[j].normal.x, &part->faces[j].normal.y,
                &part->faces[j].normal.z, &part->faces[j].distance);
            for (k = 0; k < part->faces[j].count; k++) {
                fscanf(f, ",%d,%d,%d", &part->faces[j].corners[k].vertex, &part->faces[j].corners[k].u,
                    &part->faces[j].corners[k].v);
                if (part->faces[j].corners[k].u > 0xfa0000)
                    part->faces[j].corners[k].u = 0xfa0000;
                if (part->faces[j].corners[k].v > 0xfa0000)
                    part->faces[j].corners[k].v = 0xfa0000;
                if (part->faces[j].corners[k].u < 0x50000)
                    part->faces[j].corners[k].u = 0x50000;
                if (part->faces[j].corners[k].v < 0x50000)
                    part->faces[j].corners[k].v = 0x50000;
            }
            fscanf(f, "\n");
        }
    }
    fclose(f);
    findChildren(model);
}

/* A text model is a list of commands with only one: 38 */
int *loadTextModel(char *name)
{
    TEXTMODEL *model;

    model = calloc(sizeof(TEXTMODEL), 4);
    if (!model)
        error("Out of model struct mem 1");
    readTextModel(model, name);
    *(int *)(model + 1) = 0;
    model->command = 38;
    return (int *)model;
}

void freeTextModel(TEXTMODEL *model)
{
    if (!model)
        error("free model struct null");
    emptyTextModel(model);
    free(model);
}

void changeMagnification(TEXTMODEL *model)
{
    char s[80];
    BOX box;

    clearFrame();
    sprintf(s, "Current magnification : %f", 65536.0 / model->magnification);
    drawText(s, 0, 0);
    box = measureTextModel(model);
    sprintf(s, "Current radius : %d", box.size);
    drawText(s, 0, 7);
    getString(s, 10, 0, 21, "Enter in new magnification : ");
    if (strlen(s))
        model->magnification = 65536.0 / atof(s);
}

/* Turns the corners as the parts are turned in the first frame, so that no angles are left */
void removeKeyFrames(TEXTMODEL *model)
{
    int tmp;
    int j, x, y, i, z;

    gameTime = 0;
    model->frameCount = 1;
    model->lastTime = -1;
    moveTextModel(model);
    for (i = 0; model->partCount > i; i++) {
        BODYPART *part = &model->parts[i];

        for (j = 0; j < part->vertexCount; j++) {
            VEC v;

            x = part->vertices[j].x;
            y = part->vertices[j].y;
            tmp = part->vertices[j].z;
            z = tmp;
            v.x = fixMul(x, part->m[0]) + fixMul(y, part->m[1]) + fixMul(z, part->m[2]);
            v.y = fixMul(x, part->m[3]) + fixMul(y, part->m[4]) + fixMul(z, part->m[5]);
            v.z = fixMul(x, part->m[6]) + fixMul(y, part->m[7]) + fixMul(z, part->m[8]);
            part->vertices[j].x = v.x;
            part->vertices[j].y = v.y;
            part->vertices[j].z = v.z;
        }
        part->angles[0].x = 0;
        part->angles[0].y = 0;
        part->angles[0].z = 0;
    }
    for (i = 0; i < model->partCount; i++) {
        setPartNormals(&model->parts[i]);
        model->parts[i].health = 65535;
    }
}

/* The makers' menu for the bosses */
void bossEditor(void)
{
    int tmp;
    int key;
    char s[80];

    setGameMode();
    setWindowSize(0, 0, screenWidth, screenHeight);
    do {
        clearFrame();
        drawText("Demented Boss Editor", 0, 0);
        drawText("1. Load keyscripted model", 0, 14);
        drawText("2. View keyscripted model", 0, 21);
        drawText("3. Center model", 0, 28);
        drawText("4. Ground bias keyscripted model", 0, 35);
        drawText("5. Vertex reduce keyscripted model", 0, 42);
        drawText("6. Polygon reduce keyscripted model", 0, 49);
        drawText("7. Demented Body Part Editor", 0, 56);
        drawText("8. Change time constant", 0, 63);
        drawText("9. Load .ASC only as parts", 0, 70);
        drawText("A. Save text model to disk", 0, 77);
        drawText("B. Load text model from disk", 0, 84);
        drawText("C. Recompute bounding box", 0, 91);
        drawText("D. Change magnification level", 0, 98);
        drawText("E. Remove key frames", 0, 105);
        flipFrame();
        waitNoKey();
        key = toupper(getKey());
        switch (key) {
        case '1':
            loadKeyframedAscModel(&editedModel);
            break;
        case '2':
            viewKeyframedModel(&editedModel);
            break;
        case '3':
            centerModel(&editedModel);
            break;
        case '4':
            groundModel(&editedModel);
            break;
        case '5':
            askMergeVertices(&editedModel);
            break;
        case '6':
            joinModelTriangles(&editedModel);
            break;
        case '7':
            partEditor(&editedModel);
            break;
        case '8':
            clearFrame();
            getString(s, 20, 0, 0, "Enter time per frame in seconds : ");
            if (strlen(s))
                editedModel.timePerFrame = atof(s) * 65536.0;
            break;
        case '9':
            loadAscModel(&editedModel);
            break;
        case 'A':
            clearFrame();
            getString(s, 20, 0, 0, "Enter save name : ");
            tmp = strlen(s);
            if (tmp)
                writeTextModel(&editedModel, s);
            break;
        case 'B':
            clearFrame();
            getString(s, 20, 0, 0, "Enter load name : ");
            if (strlen(s))
                readTextModel(&editedModel, s);
            break;
        case 'C':
            findBounds(&editedModel);
            break;
        case 'D':
            changeMagnification(&editedModel);
            break;
        case 'E':
            removeKeyFrames(&editedModel);
            break;
        }
    } while (key != 27);
    setMenuMode();
}

/* The command of a list of commands */
int *drawSmoothModel(TEXTMODEL *model)
{
    drawTextModel(model);
    return (int *)(model + 1);
}

/* The size of the whole model as it stands in the first frame */
BOX measureTextModel(TEXTMODEL *model)
{
    MATRIX a;
    BOX box;
    int i, j, count, sumX, sumY, sumZ;
    double dx, dy, dz;

    box.low.x = 0x7fffffff;
    box.low.y = 0x7fffffff;
    box.low.z = 0x7fffffff;
    box.high.x = 0x80000000;
    box.high.y = 0x80000000;
    box.high.z = 0x80000000;
    sumX = sumY = sumZ = count = 0;
    setModelMatrix(model);
    for (i = 0; i < model->partCount; i++) {
        BODYPART *part = &model->parts[i];

        a = makeMatrix(part->angles[0].x, part->angles[0].y, part->angles[0].z, part->centers[0].x, part->centers[0].y,
            part->centers[0].z);
        for (j = 0; j < part->vertexCount; j++) {
            int x, y, z;
            VEC v;

            dx = part->vertices[j].x / 256.0;
            dy = part->vertices[j].y / 256.0;
            dz = part->vertices[j].z / 256.0;
            x = (a.m[0][0] * dx + a.m[0][1] * dy + a.m[0][2] * dz + a.m[0][3]) * 256.0;
            y = (a.m[1][0] * dx + a.m[1][1] * dy + a.m[1][2] * dz + a.m[1][3]) * 256.0;
            z = (a.m[2][0] * dx + a.m[2][1] * dy + a.m[2][2] * dz + a.m[2][3]) * 256.0;
            v.x = fixMul(x, model->m[0]) + fixMul(y, model->m[1]) + fixMul(z, model->m[2]) + model->at.x;
            v.y = fixMul(x, model->m[3]) + fixMul(y, model->m[4]) + fixMul(z, model->m[5]) + model->at.y;
            v.z = fixMul(x, model->m[6]) + fixMul(y, model->m[7]) + fixMul(z, model->m[8]) + model->at.z;
            if (v.x > box.high.x)
                box.high.x = v.x;
            if (v.x < box.low.x)
                box.low.x = v.x;
            if (v.y > box.high.y)
                box.high.y = v.y;
            if (v.y < box.low.y)
                box.low.y = v.y;
            if (v.z > box.high.z)
                box.high.z = v.z;
            if (v.z < box.low.z)
                box.low.z = v.z;
            sumX += v.x;
            sumY += v.y;
            sumZ += v.z;
            count++;
        }
    }
    dx = box.high.x;
    dy = box.high.y;
    dz = box.high.z;
    box.size = sqrt(dx * dx + dy * dy + dz * dz);
    box.half.x = abs(box.high.x);
    box.half.y = abs(box.high.y);
    box.half.z = abs(box.high.z);
    box.middle.x = sumX / count;
    box.middle.y = sumY / count;
    box.middle.z = sumZ / count;
    box.low.x = mulDiv(box.low.x, 65536, model->magnification);
    box.low.y = mulDiv(box.low.y, 65536, model->magnification);
    box.low.z = mulDiv(box.low.z, 65536, model->magnification);
    box.high.x = mulDiv(box.high.x, 65536, model->magnification);
    box.high.y = mulDiv(box.high.y, 65536, model->magnification);
    box.high.z = mulDiv(box.high.z, 65536, model->magnification);
    box.middle.x = mulDiv(box.middle.x, 65536, model->magnification);
    box.middle.y = mulDiv(box.middle.y, 65536, model->magnification);
    box.middle.z = mulDiv(box.middle.z, 65536, model->magnification);
    box.half.x = mulDiv(box.half.x, 65536, model->magnification);
    box.half.y = mulDiv(box.half.y, 65536, model->magnification);
    box.half.z = mulDiv(box.half.z, 65536, model->magnification);
    box.size = mulDiv(box.size, 65536, model->magnification);
    return box;
}

/* Whether a place of the model is in the box of a part. Above and before are compared with x: a slip of the makers */
int isInPart(BODYPART *part, VEC *at)
{
    int dz, dx;
    VEC v;
    int dy;

    dx = at->x - part->at.x;
    dy = at->y - part->at.y;
    dz = at->z - part->at.z;
    v.x = fixMul(dx, part->m[0]) + fixMul(dy, part->m[3]) + fixMul(dz, part->m[6]);
    v.y = fixMul(dx, part->m[1]) + fixMul(dy, part->m[4]) + fixMul(dz, part->m[7]);
    v.z = fixMul(dx, part->m[2]) + fixMul(dy, part->m[5]) + fixMul(dz, part->m[8]);
    if (part->low.x < v.x && part->high.x > v.x && part->low.y < v.y && part->high.y > v.x && part->low.z < v.z
        && part->high.z > v.x)
        return 1;
    return 0;
}

/* A part falls off, and all that hang on it */
void destroyPart(TEXTMODEL *model, BODYPART *part, VEC *at)
{
    int i;
    BODY body;
    BODYPART *c;

    body.at.x = at->x;
    body.at.y = at->y;
    body.at.z = at->z;
    newExplosion(&body.at, 65536, 1, 1);
    for (i = 0; i < part->childCount; i++) {
        c = &model->parts[part->children[i]];
        if (c->health > 0) {
            c->health = 0;
            destroyPart(model, c, at);
        }
    }
}

void damagePart(TEXTMODEL *model, int number, int power, VEC *at)
{
    BODYPART *part;

    if (!model->parts[0].legFlag) {
        model->parts[0].health -= power;
        if (model->parts[0].health < 0)
            model->parts[0].health = 0;
    }
    part = &model->parts[number];
    if (part->legFlag) {
        part->health -= power;
        if (part->health < 0) {
            part->health = 0;
            destroyPart(model, part, at);
        }
    }
}

/* The model has the health of the enemy that is worked on */
void setPartHealth(int *health, TEXTMODEL *model)
{
    int i;

    for (i = 0; i < model->partCount; i++)
        model->parts[i].health = health[i];
}

/* Gives the health of the whole */
int fillPartHealth(int *health, TEXTMODEL *model)
{
    int i, sum = 0;

    for (i = 0; i < model->partCount; i++) {
        health[i] = model->parts[i].health;
        sum += model->parts[i].health;
    }
    if (!model->parts[0].legFlag)
        sum = model->parts[0].health;
    return sum;
}

/* A shot at an enemy: brings its place into that of the model and looks which part has it */
int hitParts(VEC *at, ENEMY *enemy, int *m, TEXTMODEL *model, int power)
{
    int i, z, y;
    VEC v;
    int x;

    y = DELTA(at->y, enemy->at.y);
    x = DELTA(at->x, enemy->at.x);
    z = DELTA(at->z, enemy->at.z);
    x = fixMul(x, model->magnification);
    y = fixMul(y, model->magnification);
    z = fixMul(z, model->magnification);
    v.x = fixMul(x, m[0]) + fixMul(y, m[3]) + fixMul(z, m[6]);
    v.y = fixMul(x, m[1]) + fixMul(y, m[4]) + fixMul(z, m[7]);
    v.z = fixMul(x, m[2]) + fixMul(y, m[5]) + fixMul(z, m[8]);
    x = v.x;
    x -= model->at.x;
    y = v.y - model->at.y;
    z = v.z - model->at.z;
    v.x = fixMul(x, model->m[0]) + fixMul(y, model->m[3]) + fixMul(z, model->m[6]);
    v.y = fixMul(x, model->m[1]) + fixMul(y, model->m[4]) + fixMul(z, model->m[7]);
    v.z = fixMul(x, model->m[2]) + fixMul(y, model->m[5]) + fixMul(z, model->m[8]);
    for (i = 0; model->partCount > i; i++)
        if (model->parts[i].health > 0 && isInPart(&model->parts[i], &v)) {
            damagePart(model, i, power, at);
            return 1;
        }
    return 0;
}

/* Turns a part and all that hang on it around a place */
void turnPartAround(TEXTMODEL *model, BODYPART *part, VEC turn, VEC at)
{
    MATRIX a, b, c;
    int i;

    a = makeMatrix(part->turn.x, part->turn.y, part->turn.z, part->at.x, part->at.y, part->at.z);
    b = makeMatrix(turn.x, turn.y, turn.z, at.x, at.y, at.z);
    c = joinMatrices(&b, &a);
    matrixAngles(&c);
    part->turn.x = c.turn.x;
    part->turn.y = c.turn.y;
    part->turn.z = c.turn.z;
    part->at.x = c.at.x;
    part->at.y = c.at.y;
    part->at.z = c.at.z;
    for (i = 0; i < part->childCount; i++)
        turnPartAround(model, &model->parts[part->children[i]], turn, at);
}

/* Back to the first frame, with all that hang on it */
void resetPart(TEXTMODEL *model, BODYPART *part)
{
    int i;

    part->turn.x = part->angles[0].x;
    part->turn.y = part->angles[0].y;
    part->turn.z = part->angles[0].z;
    part->at.x = part->centers[0].x;
    part->at.y = part->centers[0].y;
    part->at.z = part->centers[0].z;
    for (i = 0; i < part->childCount; i++)
        resetPart(model, &model->parts[part->children[i]]);
}

/* Turns a part to the side around its own middle, from where it is in the first frame */
void turnPart(TEXTMODEL *model, int number, int angle)
{
    BODYPART *part = &model->parts[number];
    VEC at, turn;

    resetPart(model, part);
    at.x = part->at.x;
    at.y = part->at.y;
    at.z = part->at.z;
    turn.x = 0;
    turn.y = 0;
    turn.z = angle;
    turnPartAround(model, part, turn, at);
}

/* and up or down, from where it is */
void pitchPart(TEXTMODEL *model, int number, int angle)
{
    BODYPART *part = &model->parts[number];
    VEC at, turn;

    at.x = part->at.x;
    at.y = part->at.y;
    at.z = part->at.z;
    turn.x = angle;
    turn.y = 0;
    turn.z = 0;
    turnPartAround(model, part, turn, at);
}

void loadTextModelTextures(TEXTMODEL *model)
{
    int i;

    for (i = 0; i < model->materialCount; i++)
        setTex((int *)&model->materials[i]);
}

/* Where the middle of a part is, for what the enemy shoots; nowhere if it is gone */
VEC partCorner(TEXTMODEL *model, int number)
{
    VEC v;
    int x, y, z, x1, y1, z1;

    if (model->partCount <= number) {
        error("Part number out of range");
        v.x = v.y = v.z = 0;
        return v;
    }
    if (model->parts[0].legFlag && model->parts[number].health <= 0) {
        v.x = v.y = v.z = 0;
        return v;
    }
    x = model->parts[number].at.x;
    y = model->parts[number].at.y;
    z = model->parts[number].at.z;
    x1 = fixMul(x, model->m[0]) + fixMul(y, model->m[1]) + fixMul(z, model->m[2]) + model->at.x;
    y1 = fixMul(x, model->m[3]) + fixMul(y, model->m[4]) + fixMul(z, model->m[5]) + model->at.y;
    z1 = fixMul(x, model->m[6]) + fixMul(y, model->m[7]) + fixMul(z, model->m[8]) + model->at.z;
    v.x = mulDiv(x1, 65536, model->magnification);
    v.y = mulDiv(y1, 65536, model->magnification);
    v.z = mulDiv(z1, 65536, model->magnification);
    return v;
}
