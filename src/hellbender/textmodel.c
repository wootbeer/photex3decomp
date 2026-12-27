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

extern int spansShown;
void turnPart(TEXTMODEL *m, int n, int angle), pitchPart(TEXTMODEL *m, int n, int angle);
int *setColor(int *p);
BLAST *newExplosion(VEC *p, int size, int kind, int flags);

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
void setPartNormals(BODYPART *p)
{
    int i;
    VERTEX *a, *b, *c;
    float ax, ay, az, bx, by, bz, x, y, z, length;

    for (i = 0; i < p->faceCount; i++) {
        PARTFACE *f = &p->faces[i];

        b = &p->vertices[f->corners[1].vertex];
        a = &p->vertices[f->corners[0].vertex];
        ax = b->x - a->x;
        ay = b->y - a->y;
        az = b->z - a->z;
        c = &p->vertices[f->corners[2].vertex];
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
    int got;

    do {
        got = fscanf(f, "%s", s);
        if (got != 1) {
            sprintf(t, "Hit end looking for : %s", word);
            fatalError(t);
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
            fatalError(t);
        }
        s[n] = 0;
    } while (strcmp(word, s));
    strcpy(rest, &s[n + 1]);
}

/* Each corner of a face gets the place in the texture that the file has for its vertex */
void setTextureCorners(BODYPART *p)
{
    int i, j;

    for (i = 0; i < p->faceCount; i++) {
        PARTFACE *f = &p->faces[i];

        for (j = 0; j < f->count; j++) {
            f->corners[j].u = textureCorners[f->corners[j].vertex].u;
            f->corners[j].v = textureCorners[f->corners[j].vertex].v;
        }
    }
}

/* Faces with the same texture together */
void sortPartFaces(BODYPART *p)
{
    int i, j, material;
    PARTFACE f;

    for (i = 0; i < p->faceCount - 1; i++)
        for (j = i + 1; j < p->faceCount; j++)
            if (p->materials[j] < p->materials[i]) {
                f = p->faces[i];
                material = p->materials[i];
                p->materials[i] = p->materials[j];
                p->faces[i] = p->faces[j];
                p->materials[j] = material;
                p->faces[j] = f;
            }
}

void sortFaces(TEXTMODEL *m)
{
    int i;

    for (i = 0; i < m->partCount; i++)
        sortPartFaces(&m->parts[i]);
}

/* So big that the farthest corner has 32767 */
void scaleTextModel(TEXTMODEL *m)
{
    int i, j, most = 0x80000000;

    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        for (j = 0; j < p->vertexCount; j++) {
            if (abs(p->vertices[j].x) > most)
                most = abs(p->vertices[j].x);
            if (abs(p->vertices[j].y) > most)
                most = abs(p->vertices[j].y);
            if (abs(p->vertices[j].z) > most)
                most = abs(p->vertices[j].z);
        }
    }
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        for (j = 0; j < p->vertexCount; j++) {
            p->vertices[j].x = mulDiv(p->vertices[j].x, 32767, most);
            p->vertices[j].y = mulDiv(p->vertices[j].y, 32767, most);
            p->vertices[j].z = mulDiv(p->vertices[j].z, 32767, most);
        }
        for (j = 0; j < m->frameCount; j++) {
            p->centers[j].x = mulDiv(p->centers[j].x, 32767, most);
            p->centers[j].y = mulDiv(p->centers[j].y, 32767, most);
            p->centers[j].z = mulDiv(p->centers[j].z, 32767, most);
        }
    }
    m->magnification = 65536;
}

void widenBounds(int *a, int *low, int *high)
{
    if (*high < *a)
        *high = *a;
    if (*low > *a)
        *low = *a;
}

/* The box around each part */
void findBounds(TEXTMODEL *m)
{
    int i, j;
    VEC low, high;

    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        low.x = 0x7fffffff;
        low.y = 0x7fffffff;
        low.z = 0x7fffffff;
        high.x = 0x80000000;
        high.y = 0x80000000;
        high.z = 0x80000000;
        for (j = 0; j < p->vertexCount; j++) {
            widenBounds(&p->vertices[j].x, &low.x, &high.x);
            widenBounds(&p->vertices[j].y, &low.y, &high.y);
            widenBounds(&p->vertices[j].z, &low.z, &high.z);
        }
        p->low = low;
        p->high = high;
    }
}

void emptyTextModel(TEXTMODEL *m)
{
    int i;

    if (!m)
        fatalError("Null model!");
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        free(p->angles);
        free(p->centers);
        free(p->vertices);
        free(p->faces);
        free(p->materials);
    }
    memset(m, 0, sizeof(TEXTMODEL));
}

void findChildren(TEXTMODEL *m)
{
    int i, j;

    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        p->childCount = 0;
        for (j = 0; j < m->partCount; j++)
            if (m->parts[j].parent == i) {
                p->children[p->childCount] = j;
                p->childCount++;
            }
    }
}

/* Reads a model of 3D Studio: the parts and how they move from KEYFRAME.TXT, the textures from the .ASC file */
void loadKeyframedAscModel(TEXTMODEL *m)
{
    char s[80], file[80], keyFile[80];
    FILE *f;
    int i, j;

    clearFrame();
    editLine(file, 79, 0, 0, "Enter in .ASC file : ");
    if (!strlen(file))
        return;
    editLine(keyFile, 79, 0, 0, "Enter in KEYFRAME.TXT file : ");
    if (!strlen(keyFile))
        return;
    f = fopen(keyFile, "rt");
    if (!f)
        fatalError("Unable to open keyframe.txt");
    emptyTextModel(m);
    fscanf(f, "%d\n", &m->partCount);
    if (m->partCount > 64)
        fatalError("Too many parts!");
    for (i = 0; i < m->partCount; i++) {
        fscanf(f, "%s\n", m->parts[i].name);
        fscanf(f, "%d\n", &m->parts[i].parent);
    }
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];
        float x, y, z;

        fgets(s, 80, f);
        fscanf(f, "%f %f %f\n", &x, &y, &z);
        p->pivot.x = x * 256.0;
        p->pivot.y = y * 256.0;
        p->pivot.z = z * 256.0;
        fscanf(f, "%d\n", &p->vertexCount);
        if (p->vertexCount > 256)
            fatalError("Too many verticies!");
        p->vertices = malloc(p->vertexCount * sizeof(VERTEX));
        for (j = 0; j < p->vertexCount; j++) {
            float x, y, z, u, v;

            fscanf(f, "%f %f %f %f %f\n", &x, &y, &z, &u, &v);
            p->vertices[j].x = x * 256.0;
            p->vertices[j].y = y * 256.0;
            p->vertices[j].z = z * 256.0;
        }
        fscanf(f, "%d\n", &p->faceCount);
        p->faces = malloc(p->faceCount * sizeof(PARTFACE));
        p->materials = malloc(p->faceCount * sizeof(int));
        for (j = 0; j < p->faceCount; j++) {
            int a, b, c, material;

            p->faces[j].count = 3;
            fscanf(f, "%d %d %d %d\n", &a, &b, &c, &material);
            p->faces[j].corners[0].vertex = a;
            p->faces[j].corners[1].vertex = b;
            p->faces[j].corners[2].vertex = c;
            p->materials[j] = material;
        }
    }
    fscanf(f, "%d\n", &m->frameCount);
    m->frameCount++;
    for (i = 0; i < m->partCount; i++) {
        m->parts[i].angles = malloc(m->frameCount * sizeof(VEC));
        m->parts[i].centers = malloc(m->frameCount * sizeof(VEC));
    }
    for (j = 0; j < m->frameCount; j++)
        for (i = 0; i < m->partCount; i++) {
            fgets(s, 80, f);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[0][0], &readMatrix.m[0][1], &readMatrix.m[0][2], &readMatrix.m[0][3]);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[1][0], &readMatrix.m[1][1], &readMatrix.m[1][2], &readMatrix.m[1][3]);
            fscanf(f, "%f %f %f %f\n", &readMatrix.m[2][0], &readMatrix.m[2][1], &readMatrix.m[2][2], &readMatrix.m[2][3]);
            matrixAngles(&readMatrix);
            m->parts[i].angles[j].x = readMatrix.turn.x;
            m->parts[i].angles[j].y = readMatrix.turn.y;
            m->parts[i].angles[j].z = readMatrix.turn.z;
            m->parts[i].centers[j].x = readMatrix.at.x;
            m->parts[i].centers[j].y = readMatrix.at.y;
            m->parts[i].centers[j].z = readMatrix.at.z;
        }
    fclose(f);
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];
        float u, v;

        if (p->faceCount && p->vertexCount) {
            f = fopen(file, "rt");
            sprintf(s, "\"%s\"", p->name);
            scanFor(f, s);
            scanFor(f, "Mapped");
            scanFor(f, "Vertex");
            scanFor(f, "list:");
            for (j = 0; j < p->vertexCount; j++) {
                scanForPartial(f, "U", s);
                u = atof(s);
                scanForPartial(f, "V", s);
                v = 1.0 - atof(s);
                textureCorners[j].u = u * 16777216.0;
                textureCorners[j].v = v * 16777216.0;
            }
            setTextureCorners(p);
            scanFor(f, "Face");
            scanFor(f, "list:");
            for (j = 0; j < p->faceCount; j++)
                if (p->materials[j] != 255) {
                    char *name = m->materials[p->materials[j]].name;

                    if (!*name) {
                        sprintf(s, "%d:", j);
                        scanFor(f, s);
                        scanForPartial(f, "Material:", s);
                        sprintf(&s[strlen(s) - 1], ".RAW");
                        strcpy(name, s);
                    }
                }
            fclose(f);
        }
    }
    scaleTextModel(m);
    findBounds(m);
    for (i = 0; i < m->partCount; i++) {
        setPartNormals(&m->parts[i]);
        m->parts[i].health = 65535;
    }
    sortFaces(m);
    while (*m->materials[m->materialCount].name) {
        m->materialCount++;
        if (m->materialCount > 64)
            fatalError("Too many materials!");
    }
    m->timePerFrame = 0x4000;
    findChildren(m);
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
void viewPart(BODYPART *p, TEXTMODEL *m, int first)
{
    int i;
    VEC v;

    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, p->at.x, p->at.y, p->at.z);
    for (i = 0; i < p->vertexCount; i++) {
        v.x = p->vertices[i].x;
        v.y = p->vertices[i].y;
        v.z = p->vertices[i].z;
        worldToView(first + i, &v);
    }
    popMatrix();
}

void drawPart(BODYPART *p, TEXTMODEL *m, int first)
{
    int i;
    PARTFACE *f;

    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, p->at.x, p->at.y, p->at.z);
    for (i = 0; i < p->faceCount; i++)
        if (faceSeen((int *)&p->faces[i].normal)) {
            f = &shownFaces[shownFaceCount];
            shownFaceCount++;
            if (shownFaceCount >= 500) {
                popMatrix();
                return;
            }
            *f = p->faces[i];
            f->corners[0].vertex += first;
            f->corners[1].vertex += first;
            f->corners[2].vertex += first;
            f->corners[3].vertex += first;
            if (useZFlag) {
                if (p->materials[i] == 255) {
                    flatShadeFlag = 1;
                    drawDepthFaceUV((int *)f);
                    flatShadeFlag = 0;
                } else {
                    setTex((int *)&m->materials[p->materials[i]]);
                    drawDepthFaceUV((int *)f);
                }
            } else if (p->materials[i] != 255) {
                f->command = 24;
                addFace((int *)f, (int *)&m->materials[p->materials[i]], 0);
            }
        }
    popMatrix();
}

void drawPartName(BODYPART *p)
{
    VEC v;
    int x, y;

    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, p->at.x, p->at.y, p->at.z);
    v.x = 0;
    v.y = 0;
    v.z = 0;
    worldToView(0, &v);
    if (!(vertices[0].sx & 0x80000000)) {
        x = vertices[0].sx / 65536;
        y = vertices[0].sy / 65536;
        drawText(p->name, x - textWidth(p->name) / 2, y);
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

void drawPartBox(BODYPART *p)
{
    VEC v;
    COLOR color;

    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, p->at.x, p->at.y, p->at.z);
    v.x = p->high.x;
    v.y = p->high.y;
    v.z = p->low.z;
    worldToView(0, &v);
    v.z = p->high.z;
    worldToView(1, &v);
    v.x = p->low.x;
    worldToView(2, &v);
    v.z = p->low.z;
    worldToView(3, &v);
    v.x = p->high.x;
    v.y = p->low.y;
    v.z = p->low.z;
    worldToView(4, &v);
    v.z = p->high.z;
    worldToView(5, &v);
    v.x = p->low.x;
    worldToView(6, &v);
    v.z = p->low.z;
    worldToView(7, &v);
    color.color = 0;
    setColor((int *)&color);
    drawBoxSide(0, 1, 5, 4);
    drawBoxSide(1, 2, 6, 5);
    drawBoxSide(2, 3, 7, 6);
    drawBoxSide(0, 3, 7, 4);
    drawBoxSide(0, 1, 2, 3);
    drawBoxSide(4, 5, 6, 7);
    popMatrix();
}

void setPartMatrix(BODYPART *p)
{
    int sinP, cosP, sinB, cosB, sinH, cosH;

    sinP = sine(p->turn.x);
    cosP = cosine(p->turn.x);
    sinB = sine(p->turn.y);
    cosB = cosine(p->turn.y);
    sinH = sine(p->turn.z);
    cosH = cosine(p->turn.z);
    p->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    p->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    p->m[2] = fixMul(sinH, cosP);
    p->m[3] = fixMul(sinB, cosP);
    p->m[4] = fixMul(cosB, cosP);
    p->m[5] = -sinP;
    p->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    p->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    p->m[8] = fixMul(cosH, cosP);
}

void setModelMatrix(TEXTMODEL *m)
{
    int sinP, cosP, sinB, cosB, sinH, cosH;

    sinP = sine(m->turn.x);
    cosP = cosine(m->turn.x);
    sinB = sine(m->turn.y);
    cosB = cosine(m->turn.y);
    sinH = sine(m->turn.z);
    cosH = cosine(m->turn.z);
    m->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m->m[2] = fixMul(sinH, cosP);
    m->m[3] = fixMul(sinB, cosP);
    m->m[4] = fixMul(cosB, cosP);
    m->m[5] = -sinP;
    m->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m->m[8] = fixMul(cosH, cosP);
}

int angleBetween(int a, int b)
{
    return (a - b) << 16 >> 16;
}

/* Once in a frame: the parts are between the places of this moment and those of the next */
void moveTextModel(TEXTMODEL *m)
{
    int i, n, next, part, length;

    if (m->lastTime != gameTime) {
        m->lastTime = gameTime;
        length = m->frameCount * m->timePerFrame;
        m->time = gameTime % length;
        if (m->time >= length)
            m->time -= length;
        m->position = mulDiv(m->time, 65536, m->timePerFrame);
        n = m->position / 65536;
        next = n + 1;
        if (next >= m->frameCount)
            next = 0;
        part = m->position & 0xffff;
        for (i = 0; i < m->partCount; i++) {
            BODYPART *p = &m->parts[i];

            p->turn.x = p->angles[n].x + fixMul(angleBetween(p->angles[next].x, p->angles[n].x), part);
            p->turn.y = p->angles[n].y + fixMul(angleBetween(p->angles[next].y, p->angles[n].y), part);
            p->turn.z = p->angles[n].z + fixMul(angleBetween(p->angles[next].z, p->angles[n].z), part);
            p->at.x = p->centers[n].x + fixMul(p->centers[next].x - p->centers[n].x, part);
            p->at.y = p->centers[n].y + fixMul(p->centers[next].y - p->centers[n].y, part);
            p->at.z = p->centers[n].z + fixMul(p->centers[next].z - p->centers[n].z, part);
            setPartMatrix(p);
        }
        setModelMatrix(m);
    }
}

void drawTextModel(TEXTMODEL *m)
{
    int i, first;
    SCALE scale;
    WIPE all;

    scale.scale = m->magnification;
    resize((int *)&scale);
    pushTurnedMatrix(m->turn.x, m->turn.y, m->turn.z, m->at.x, m->at.y, m->at.z);
    shownFaceCount = 0;
    first = 0;
    for (i = 0; i < m->partCount; i++) {
        viewPart(&m->parts[i], m, first);
        first += m->parts[i].vertexCount;
    }
    if (useZFlag) {
        all.first = 0;
        all.count = first;
        wipe((int *)&all);
    } else
        forgetFaces();
    first = 0;
    for (i = 0; i < m->partCount; i++) {
        if (m->parts[i].health > 0)
            drawPart(&m->parts[i], m, first);
        first += m->parts[i].vertexCount;
    }
    if (!useZFlag)
        drawAddedFaces();
    moveTextModel(m);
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
void avoidUpright(TEXTMODEL *m)
{
    if (m->turn.x == 0xc000)
        m->turn.x = 0xc200;
    if (m->turn.x == 0x4000)
        m->turn.x = 0x3e00;
}

/* The makers' window to look at a model and turn it */
void viewKeyframedModel(TEXTMODEL *m)
{
    int spins = 0, x = 0, bank = 0, pitch = 0, part = 0, heading = 0, names = 0;
    int y = 0, z = -0x40000, before, now, keptZoom, i;
    char s[80];
    CAMERA at;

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
        clearKeyBuffer();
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
        at.at.x = 0;
        at.at.y = 0;
        at.at.z = 0;
        setPlace((int *)&at);
        pushTurnedMatrix(pitch, bank, heading, 0, 0, 0);
        if (keys[48]) {
            keys[48] = 0;
            part++;
            if (part >= m->partCount)
                part = 0;
        }
        if (part) {
            pushTurnedMatrix(m->turn.x, m->turn.y, m->turn.z, m->at.x, m->at.y, m->at.z);
            drawPartBox(&m->parts[part]);
            popMatrix();
        }
        if (m->frameCount == 1) {
            turnPart(m, 7, gameTime / 8);
            pitchPart(m, 8, gameTime / 8);
        }
        drawTextModel(m);
        if (keys[25]) {
            keys[25] = 0;
            names = 1 - names;
        }
        if (names) {
            pushTurnedMatrix(m->turn.x, m->turn.y, m->turn.z, m->at.x, m->at.y, m->at.z);
            for (i = 0; i < m->partCount; i++)
                drawPartName(&m->parts[i]);
            popMatrix();
        }
        popMatrix();
        if (keys[45]) {
            keys[45] = 0;
            pitch = (pitch + 0x2000) & 0xc000;
            bank = (bank + 0x2000) & 0xc000;
            heading = (heading + 0x2000) & 0xc000;
            m->turn.x += pitch;
            m->turn.y += bank;
            m->turn.z += heading;
            avoidUpright(m);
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
        sprintf(s, "SC : %d PC : %d", spansShown, polygonCount);
        drawText(s, viewTop, viewBottom - 7);
        sprintf(s, "Frame : %d", m->position / 65536);
        drawText(s, 0, 0);
        sprintf(s, "Current part : %s", m->parts[part].name);
        drawText(s, 0, viewBottom - 14);
        spansShown = 0;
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
void centerModel(TEXTMODEL *m)
{
    MATRIX b, a;
    double lowest = FLT_MAX, x, y, z, y1, z1, x1, sumX = 0, sumY = 0, sumZ = 0;
    int i, n, j;

    n = 0;

    a = makeMatrix(m->turn.x, m->turn.y, m->turn.z, 0, 0, 0);
    for (i = 0; m->partCount > i; i++) {
        BODYPART *p = &m->parts[i];

        b = makeMatrix(p->angles[0].x, p->angles[0].y, p->angles[0].z, p->centers[0].x, p->centers[0].y, p->centers[0].z);
        for (j = 0; j < p->vertexCount; j++) {
            x = p->vertices[j].x / 256.0;
            y = p->vertices[j].y / 256.0;
            z = p->vertices[j].z / 256.0;
            y1 = b.m[1][0] * x + b.m[1][1] * y + b.m[1][2] * z + b.m[1][3];
            z1 = b.m[2][0] * x + b.m[2][1] * y + b.m[2][2] * z + b.m[2][3];
            x1 = b.m[0][0] * x + b.m[0][1] * y + b.m[0][2] * z + b.m[0][3];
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
    m->at.y = sumY * -256.0;
    m->at.x = sumX * -256.0;
    m->at.z = sumZ * -256.0;
}

/* The same, but its lowest corner is on the ground */
void groundModel(TEXTMODEL *m)
{
    MATRIX b, a;
    double lowest, x, y, z, x1, y1, z1, sumX, sumY, sumZ;
    int i, j, n;

    lowest = FLT_MAX;
    sumX = 0;
    sumY = 0;
    sumZ = 0;

    n = 0;

    a = makeMatrix(m->turn.x, m->turn.y, m->turn.z, 0, 0, 0);
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        b = makeMatrix(p->angles[0].x, p->angles[0].y, p->angles[0].z, p->centers[0].x, p->centers[0].y, p->centers[0].z);
        for (j = 0; j < p->vertexCount; j++) {
            x = p->vertices[j].x / 256.0;
            y = p->vertices[j].y / 256.0;
            z = p->vertices[j].z / 256.0;
            x1 = b.m[0][0] * x + b.m[0][1] * y + b.m[0][2] * z + b.m[0][3];
            y1 = b.m[1][0] * x + b.m[1][1] * y + b.m[1][2] * z + b.m[1][3];
            z1 = b.m[2][0] * x + b.m[2][1] * y + b.m[2][2] * z + b.m[2][3];
            x = a.m[0][0] * x1 + a.m[0][1] * y1 + a.m[0][2] * z1;
            y = a.m[1][0] * x1 + a.m[1][1] * y1 + a.m[1][2] * z1;
            z = a.m[2][0] * x1 + a.m[2][1] * y1 + a.m[2][2] * z1;
            if (y < lowest)
                lowest = y;
            sumX += x;
            sumY += y;
            sumZ = z + sumZ;
            n++;
        }
    }
    sumX /= n;
    sumZ /= n;
    m->at.y = lowest * -256.0;
    m->at.x = sumX * -256.0;
    m->at.z = sumZ * -256.0;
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
int findMaterial(TEXTMODEL *m, char *name)
{
    int i;

    for (i = 0; i < m->materialCount; i++)
        if (!strcmp(m->materials[i].name, name))
            return i;
    strcpy(m->materials[m->materialCount].name, name);
    m->materialCount++;
    if (m->materialCount > 64)
        fatalError("Too many materials!");
    return m->materialCount - 1;
}

VEC partMiddle(BODYPART *p)
{
    double x, y, z;
    int i;
    VEC v;

    x = y = z = 0;
    for (i = 0; i < p->vertexCount; i++) {
        x += p->vertices[i].x;
        y += p->vertices[i].y;
        z += p->vertices[i].z;
    }
    if (p->vertexCount) {
        x /= p->vertexCount;
        y /= p->vertexCount;
        z /= p->vertexCount;
    }
    v.x = x;
    v.y = y;
    v.z = z;
    return v;
}

/* The same without KEYFRAME.TXT: each object of the .ASC file is a part, and nothing moves */
void loadAscModel(TEXTMODEL *m)
{
    char file[80], s[80];
    FILE *f;
    int j, i, mapped, n;
    BODYPART *p;
    VEC v;

    clearFrame();
    editLine(file, 79, 0, 0, "Enter in .ASC file : ");
    if (!strlen(file))
        return;
    f = fopen(file, "rt");
    emptyTextModel(m);
    for (;;) {
        n = findWord(f, "object:");
        if (!n)
            break;
        p = &m->parts[m->partCount];
        m->partCount++;
        if (m->partCount > 64)
            fatalError("Too many parts!");
        fscanf(f, "%s", s);
        s[strlen(s) - 1] = 0;
        strcpy(p->name, &s[1]);
        scanFor(f, "Vertices:");
        fscanf(f, "%d", &p->vertexCount);
        if (p->vertexCount > 256)
            fatalError("Too many verticies!");
        p->vertices = malloc(p->vertexCount * sizeof(VERTEX));
        scanFor(f, "Faces:");
        fscanf(f, "%d", &p->faceCount);
        p->faces = malloc(p->faceCount * sizeof(PARTFACE));
        p->materials = malloc(p->faceCount * sizeof(int));
        p->angles = malloc(2 * sizeof(VEC));
        p->centers = malloc(2 * sizeof(VEC));
        mapped = 0;
        do {
            if (fscanf(f, "%s", s) != 1)
                fatalError("Bad parse 1");
            if (!memcmp(s, "Mapped", 7))
                mapped = 1;
        } while (memcmp(s, "Vertex", 7));
        scanFor(f, "list:");
        for (i = 0; i < p->vertexCount; i++) {
            scanForPartial(f, "X", s);
            p->vertices[i].x = atof(s) * 256.0;
            scanForPartial(f, "Y", s);
            p->vertices[i].y = atof(s) * 256.0;
            scanForPartial(f, "Z", s);
            p->vertices[i].z = atof(s) * 256.0;
            if (mapped) {
                scanForPartial(f, "U", s);
                textureCorners[i].u = atof(s) * 16777216.0;
                scanForPartial(f, "V", s);
                textureCorners[i].v = (1.0 - atof(s)) * 16777216.0;
            }
        }
        scanFor(f, "Face");
        scanFor(f, "list:");
        for (i = 0; i < p->faceCount; i++) {
            scanFor(f, "Face");
            scanForPartial(f, "A", s);
            p->faces[i].corners[0].vertex = atoi(s);
            scanForPartial(f, "B", s);
            p->faces[i].corners[1].vertex = atoi(s);
            scanForPartial(f, "C", s);
            p->faces[i].corners[2].vertex = atoi(s);
            p->faces[i].count = 3;
            scanForPartial(f, "AB:", s);
            scanForPartial(f, "BC:", s);
            scanForPartial(f, "CA:", s);
            if (mapped) {
                p->materials[i] = 255;
                for (;;) {
                    if (fscanf(f, "%s", s) != 1)
                        fatalError("Bad parse 2");
                    n = strlen(s);
                    s[8] = 0;
                    if (!memcmp(s, "Material", 9)) {
                        sprintf(&s[n - 1], ".RAW");
                        p->materials[i] = findMaterial(m, &s[10]);
                        break;
                    }
                    if (!memcmp(s, "Smoothin", 9))
                        break;
                }
            }
        }
        setTextureCorners(p);
    }
    for (i = 0; i < m->partCount; i++) {
        p = &m->parts[i];
        p->health = 65535;
        v = partMiddle(p);
        for (j = 0; j < p->vertexCount; j++) {
            p->vertices[j].y -= v.y;
            p->vertices[j].z -= v.z;
            p->vertices[j].x -= v.x;
        }
        p->centers[0] = v;
        p->angles[0].x = 0;
        p->angles[0].y = 0;
        p->angles[0].z = 0;
        p->angles[1].x = 32768;
        p->angles[1].y = 32768;
        p->angles[1].z = 32768;
        p->centers[1] = v;
    }
    m->frameCount = 1;
    m->parts[0].parent = -1;
    scaleTextModel(m);
    findBounds(m);
    for (i = 0; m->partCount > i; i++)
        setPartNormals(&m->parts[i]);
    sortFaces(m);
    m->timePerFrame = 0;
    findChildren(m);
}

void editPart(BODYPART *p, TEXTMODEL *m)
{
    char s[80];
    int c, n;

    do {
        clearFrame();
        drawText("Demented part editor II", 0, 0);
        sprintf(s, "1. Part Name : %s", p->name);
        drawText(s, 0, 14);
        if (p->parent != -1)
            sprintf(s, "2. Parent : %s", m->parts[p->parent].name);
        else
            sprintf(s, "2. Parent : root");
        drawText(s, 0, 21);
        sprintf(s, "3. Hit points : %d", p->health);
        drawText(s, 0, 28);
        if (p->legFlag)
            sprintf(s, "4. Blow off part : Yes!");
        else
            sprintf(s, "4. Blow off part : No");
        drawText(s, 0, 35);
        flipFrame();
        c = toupper(getKey());
        switch (c) {
        case '1':
            editLine(s, 15, 0, 70, "Enter in new part name : ");
            if (strlen(s))
                strcpy(p->name, s);
            break;
        case '2':
            editLine(s, 15, 0, 70, "Enter in parent node, or -1 for root : ");
            if (strlen(s)) {
                n = atoi(s);
                if (n >= -1 && n < m->partCount)
                    p->parent = n;
            }
            break;
        case '3':
            editLine(s, 15, 0, 70, "Enter in HP : ");
            if (strlen(s)) {
                n = atoi(s);
                if (n >= 1)
                    p->health = n;
            }
            break;
        case '4':
            p->legFlag = 1 - p->legFlag;
            break;
        }
    } while (c != 27);
}

void partEditor(TEXTMODEL *m)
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
        for (i = 0; i < m->partCount; i++) {
            BODYPART *p = &m->parts[i];

            if (p->parent == -1)
                sprintf(parent, "Root");
            else
                sprintf(parent, "%s (%c)", m->parts[p->parent].name, partLetters[p->parent]);
            sprintf(s, "%c. %s", partLetters[i], p->name);
            drawText(s, 0, y);
            drawText(parent, screenWidth / 4, y);
            sprintf(s, "%d", p->health);
            drawText(s, screenWidth / 2, y);
            if (p->legFlag)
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
            editPart(&m->parts[n], m);
    } while (c != 27);
}

int areNear(float a, float b, float tolerance)
{
    if ((float)fabs(a - b) < tolerance)
        return 1;
    return 0;
}

/* Corners at nearly the same place become one, until there are no more */
void mergeVertices(BODYPART *p, float tolerance)
{
    int i, j, k, l, before, used;
    char s[80];

    do {
        before = p->vertexCount;
        for (i = 0; i < p->vertexCount - 1; i++) {
            clearFrame();
            sprintf(s, "Working on vertex : %d of %d", i, p->vertexCount);
            drawText(s, 0, 0);
            flipFrame();
            for (j = i + 1; j < p->vertexCount; j++)
                if (areNear(p->vertices[i].x, p->vertices[j].x, tolerance) && areNear(p->vertices[i].y, p->vertices[j].y, tolerance)
                    && areNear(p->vertices[i].z, p->vertices[j].z, tolerance))
                    for (k = 0; k < p->faceCount; k++) {
                        PARTFACE *f = &p->faces[k];

                        for (l = 0; l < f->count; l++)
                            if (f->corners[l].vertex == j)
                                f->corners[l].vertex = i;
                    }
        }
        for (i = 0; i < p->vertexCount; i++) {
            used = -1;
            for (k = 0; k < p->faceCount; k++) {
                PARTFACE *f = &p->faces[k];

                for (l = 0; l < f->count; l++)
                    if (f->corners[l].vertex == i)
                        used = 1;
            }
            if (used == -1) {
                for (k = 0; k < p->faceCount; k++) {
                    PARTFACE *f = &p->faces[k];

                    for (l = 0; l < f->count; l++)
                        if (f->corners[l].vertex > i)
                            f->corners[l].vertex--;
                }
                for (k = i; k < p->vertexCount - 1; k++)
                    p->vertices[k] = p->vertices[k + 1];
                p->vertexCount--;
            }
        }
    } while (p->vertexCount != before);
}

void askMergeVertices(TEXTMODEL *m)
{
    char s[80];
    float tolerance;
    int i;

    clearFrame();
    editLine(s, 20, 0, 0, "Enter tolerance [.1] : ");
    tolerance = 0.1;
    if (strlen(s))
        tolerance = atof(s);
    for (i = 0; i < m->partCount; i++)
        mergeVertices(&m->parts[i], tolerance);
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
int haveSameNormal(PARTFACE *a, PARTFACE *b)
{
    int ax, ay, az, bx, by, bz;

    ax = a->normal.x / 256;
    ay = a->normal.y / 256;
    az = a->normal.z / 256;
    bx = b->normal.x / 256;
    by = b->normal.y / 256;
    bz = b->normal.z / 256;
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
void joinTriangles(BODYPART *p, int a, int b)
{
    int i, j, k, n = 0, vertex[4], v[4], common[2], u[4];

    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            if (p->faces[a].corners[i].vertex == p->faces[b].corners[j].vertex) {
                common[n] = p->faces[a].corners[i].vertex;
                n++;
            }
    for (i = 0; i < 3; i++) {
        vertex[i] = p->faces[a].corners[i].vertex;
        u[i] = p->faces[a].corners[i].u;
        v[i] = p->faces[a].corners[i].v;
    }
    for (i = 0; i < 3; i++)
        if (p->faces[b].corners[i].vertex != common[0] && p->faces[b].corners[i].vertex != common[1]) {
            vertex[3] = p->faces[b].corners[i].vertex;
            u[3] = p->faces[b].corners[i].u;
            v[3] = p->faces[b].corners[i].v;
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
    p->faces[a].count = 4;
    for (i = 0; i < 4; i++) {
        p->faces[a].corners[i].vertex = vertex[i];
        p->faces[a].corners[i].u = u[i];
        p->faces[a].corners[i].v = v[i];
    }
    for (i = a + 1; i < p->faceCount - 1; i++)
        p->faces[i] = p->faces[i + 1];
    p->faceCount--;
}

void removeDoubleFaces(BODYPART *p)
{
    int i, j, k, n;

again:
    for (i = 0; i < p->faceCount - 1; i++)
        for (j = i + 1; j < p->faceCount; j++)
            if (p->faces[j].count == p->faces[i].count) {
                n = 0;
                for (k = 0; k < p->faces[i].count; k++)
                    if (p->faces[i].corners[k].vertex == p->faces[j].corners[k].vertex)
                        n++;
                if (n == p->faces[i].count) {
                    for (k = j; k < p->faceCount - 1; k++)
                        p->faces[k] = p->faces[k + 1];
                    p->faceCount--;
                    goto again;
                }
            }
}

/* A vertex that a face has twice; with less than three corners there is no face */
void removeDoubleCorners(BODYPART *p)
{
    int count;
    int j, n, twice, i, k;

again:
    for (i = 0; p->faceCount > i; i++) {
        count = p->faces[i].count;
        n = count;
        twice = -1;
        for (j = 0; j < n - 1; j++)
            for (k = j + 1; k < n; k++)
                if (p->faces[i].corners[k].vertex == p->faces[i].corners[j].vertex)
                    twice = p->faces[i].corners[j].vertex;
        if (twice != -1)
            for (j = 0; j < n; j++)
                if (p->faces[i].corners[j].vertex == twice) {
                    for (k = j; k < n - 1; k++)
                        p->faces[i].corners[k].vertex = p->faces[i].corners[k + 1].vertex;
                    p->faces[i].count--;
                    if (p->faces[i].count < 3) {
                        for (k = i; k < p->faceCount - 1; k++)
                            p->faces[k] = p->faces[1 + k];
                        p->faceCount--;
                    }
                    goto again;
                }
    }
}

void joinPartTriangles(BODYPART *p)
{
    int i, j;

    for (i = 0; i < p->faceCount - 1; i++) {
        j = i + 1;
        if (p->faces[i].count == 3 && p->faces[j].count == 3 && haveSameNormal(&p->faces[i], &p->faces[j])
            && haveSameSide(p->faces[i].corners, p->faces[j].corners))
            joinTriangles(p, i, j);
    }
    removeDoubleFaces(p);
    removeDoubleCorners(p);
}

void joinModelTriangles(TEXTMODEL *m)
{
    int i;

    for (i = 0; i < m->partCount; i++)
        joinPartTriangles(&m->parts[i]);
}

void writeTextModel(TEXTMODEL *m, char *name)
{
    int i, j, k;
    FILE *f;

    f = openFile("models", name, "wt");
    if (!f)
        fatalError("Bad save model filename");
    fprintf(f, "frameCount,timePerFrame\n");
    fprintf(f, "%d,%d\n", m->frameCount, m->timePerFrame);
    fprintf(f, "materialCount\n");
    fprintf(f, "%d\n", m->materialCount);
    fprintf(f, "materialList\n");
    for (i = 0; i < m->materialCount; i++)
        fprintf(f, "%s\n", m->materials[i].name);
    fprintf(f, "angle\n");
    fprintf(f, "%d,%d,%d\n", m->turn.x, m->turn.y, m->turn.z);
    fprintf(f, "center\n");
    fprintf(f, "%d,%d,%d\n", m->at.x, m->at.y, m->at.z);
    fprintf(f, "magPower\n");
    fprintf(f, "%d\n", m->magnification);
    fprintf(f, "partCount\n");
    fprintf(f, "%d\n", m->partCount);
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        fprintf(f, "partName\n");
        fprintf(f, "%s\n", p->name);
        fprintf(f, "pivot\n");
        fprintf(f, "%d,%d,%d\n", p->pivot.x, p->pivot.y, p->pivot.z);
        fprintf(f, "angleList\n");
        for (j = 0; j < m->frameCount; j++)
            fprintf(f, "%d,%d,%d\n", p->angles[j].x, p->angles[j].y, p->angles[j].z);
        fprintf(f, "centerList\n");
        for (j = 0; j < m->frameCount; j++)
            fprintf(f, "%d,%d,%d\n", p->centers[j].x, p->centers[j].y, p->centers[j].z);
        fprintf(f, "parent,partHP,legFlag\n");
        fprintf(f, "%d,%d,%d\n", p->parent, p->health, p->legFlag);
        fprintf(f, "min\n");
        fprintf(f, "%d,%d,%d\n", p->low.x, p->low.y, p->low.z);
        fprintf(f, "max\n");
        fprintf(f, "%d,%d,%d\n", p->high.x, p->high.y, p->high.z);
        fprintf(f, "vertexCount,faceCount\n");
        fprintf(f, "%d,%d\n", p->vertexCount, p->faceCount);
        fprintf(f, "vertexList\n");
        for (j = 0; j < p->vertexCount; j++)
            fprintf(f, "%d,%d,%d\n", p->vertices[j].x, p->vertices[j].y, p->vertices[j].z);
        fprintf(f, "material and faceList\n");
        for (j = 0; j < p->faceCount; j++) {
            fprintf(f, "%d\n", p->materials[j]);
            fprintf(f, "%d,%d,%d,%d,%d", p->faces[j].count, p->faces[j].normal.x, p->faces[j].normal.y, p->faces[j].normal.z,
                p->faces[j].distance);
            for (k = 0; k < p->faces[j].count; k++)
                fprintf(f, ",%d,%d,%d", p->faces[j].corners[k].vertex, p->faces[j].corners[k].u, p->faces[j].corners[k].v);
            fprintf(f, "\n");
        }
    }
    fclose(f);
}

void readTextModel(TEXTMODEL *m, char *name)
{
    FILE *f;
    int k, j, i;
    char s[80];

    emptyTextModel(m);
    f = openFile("models", name, "rt");
    if (!f)
        fatalError("Bad load model filename");
    fgets(s, 80, f);
    fscanf(f, "%d,%d\n", &m->frameCount, &m->timePerFrame);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &m->materialCount);
    fgets(s, 80, f);
    for (i = 0; i < m->materialCount; i++) {
        fscanf(f, "%s\n", m->materials[i].name);
        m->materials[i].id = 0;
    }
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d\n", &m->turn.x, &m->turn.y, &m->turn.z);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d\n", &m->at.x, &m->at.y, &m->at.z);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &m->magnification);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &m->partCount);
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        fgets(s, 80, f);
        fscanf(f, "%s\n", p->name);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &p->pivot.x, &p->pivot.y, &p->pivot.z);
        p->angles = malloc(m->frameCount * sizeof(VEC));
        p->centers = malloc(m->frameCount * sizeof(VEC));
        fgets(s, 80, f);
        for (j = 0; j < m->frameCount; j++)
            fscanf(f, "%d,%d,%d\n", &p->angles[j].x, &p->angles[j].y, &p->angles[j].z);
        fgets(s, 80, f);
        for (j = 0; j < m->frameCount; j++)
            fscanf(f, "%d,%d,%d\n", &p->centers[j].x, &p->centers[j].y, &p->centers[j].z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &p->parent, &p->health, &p->legFlag);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &p->low.x, &p->low.y, &p->low.z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d,%d\n", &p->high.x, &p->high.y, &p->high.z);
        fgets(s, 80, f);
        fscanf(f, "%d,%d\n", &p->vertexCount, &p->faceCount);
        p->vertices = malloc(p->vertexCount * sizeof(VERTEX));
        p->faces = malloc(p->faceCount * sizeof(PARTFACE));
        p->materials = malloc(p->faceCount * sizeof(int));
        fgets(s, 80, f);
        for (j = 0; j < p->vertexCount; j++)
            fscanf(f, "%d,%d,%d\n", &p->vertices[j].x, &p->vertices[j].y, &p->vertices[j].z);
        fgets(s, 80, f);
        for (j = 0; j < p->faceCount; j++) {
            fscanf(f, "%d\n", &p->materials[j]);
            fscanf(f, "%d,%d,%d,%d,%d", &p->faces[j].count, &p->faces[j].normal.x, &p->faces[j].normal.y,
                &p->faces[j].normal.z, &p->faces[j].distance);
            for (k = 0; k < p->faces[j].count; k++) {
                fscanf(f, ",%d,%d,%d", &p->faces[j].corners[k].vertex, &p->faces[j].corners[k].u, &p->faces[j].corners[k].v);
                if (p->faces[j].corners[k].u > 0xfa0000)
                    p->faces[j].corners[k].u = 0xfa0000;
                if (p->faces[j].corners[k].v > 0xfa0000)
                    p->faces[j].corners[k].v = 0xfa0000;
                if (p->faces[j].corners[k].u < 0x50000)
                    p->faces[j].corners[k].u = 0x50000;
                if (p->faces[j].corners[k].v < 0x50000)
                    p->faces[j].corners[k].v = 0x50000;
            }
            fscanf(f, "\n");
        }
    }
    fclose(f);
    findChildren(m);
}

/* A text model is a list of commands with only one: 38 */
int *loadTextModel(char *name)
{
    TEXTMODEL *m;

    m = calloc(sizeof(TEXTMODEL), 4);
    if (!m)
        fatalError("Out of model struct mem 1");
    readTextModel(m, name);
    *(int *)(m + 1) = 0;
    m->command = 38;
    return (int *)m;
}

void freeTextModel(TEXTMODEL *m)
{
    if (!m)
        fatalError("free model struct null");
    emptyTextModel(m);
    free(m);
}

void changeMagnification(TEXTMODEL *m)
{
    char s[80];
    BOX b;

    clearFrame();
    sprintf(s, "Current magnification : %f", 65536.0 / m->magnification);
    drawText(s, 0, 0);
    b = measureTextModel(m);
    sprintf(s, "Current radius : %d", b.size);
    drawText(s, 0, 7);
    editLine(s, 10, 0, 21, "Enter in new magnification : ");
    if (strlen(s))
        m->magnification = 65536.0 / atof(s);
}

/* Turns the corners as the parts are turned in the first frame, so that no angles are left */
void removeKeyFrames(TEXTMODEL *m)
{
    int tmp;
    int j, x, y, i, z;

    gameTime = 0;
    m->frameCount = 1;
    m->lastTime = -1;
    moveTextModel(m);
    for (i = 0; m->partCount > i; i++) {
        BODYPART *p = &m->parts[i];

        for (j = 0; j < p->vertexCount; j++) {
            VEC v;

            x = p->vertices[j].x;
            y = p->vertices[j].y;
            tmp = p->vertices[j].z;
            z = tmp;
            v.x = fixMul(x, p->m[0]) + fixMul(y, p->m[1]) + fixMul(z, p->m[2]);
            v.y = fixMul(x, p->m[3]) + fixMul(y, p->m[4]) + fixMul(z, p->m[5]);
            v.z = fixMul(x, p->m[6]) + fixMul(y, p->m[7]) + fixMul(z, p->m[8]);
            p->vertices[j].x = v.x;
            p->vertices[j].y = v.y;
            p->vertices[j].z = v.z;
        }
        p->angles[0].x = 0;
        p->angles[0].y = 0;
        p->angles[0].z = 0;
    }
    for (i = 0; i < m->partCount; i++) {
        setPartNormals(&m->parts[i]);
        m->parts[i].health = 65535;
    }
}

/* The makers' menu for the bosses */
void bossEditor(void)
{
    int tmp;
    int c;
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
        c = toupper(getKey());
        switch (c) {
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
            editLine(s, 20, 0, 0, "Enter time per frame in seconds : ");
            if (strlen(s))
                editedModel.timePerFrame = atof(s) * 65536.0;
            break;
        case '9':
            loadAscModel(&editedModel);
            break;
        case 'A':
            clearFrame();
            editLine(s, 20, 0, 0, "Enter save name : ");
            tmp = strlen(s);
            if (tmp)
                writeTextModel(&editedModel, s);
            break;
        case 'B':
            clearFrame();
            editLine(s, 20, 0, 0, "Enter load name : ");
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
    } while (c != 27);
    setMenuMode();
}

/* The command of a list of commands */
int *drawSmoothModel(TEXTMODEL *m)
{
    drawTextModel(m);
    return (int *)(m + 1);
}

/* The size of the whole model as it stands in the first frame */
BOX measureTextModel(TEXTMODEL *m)
{
    MATRIX a;
    BOX box;
    int i, j, x, y, z, n = 0, sumX = 0, sumY = 0, sumZ = 0;
    VEC v;
    double dx, dy, dz;

    box.low.x = 0x7fffffff;
    box.low.y = 0x7fffffff;
    box.low.z = 0x7fffffff;
    box.high.x = 0x80000000;
    box.high.y = 0x80000000;
    box.high.z = 0x80000000;
    setModelMatrix(m);
    for (i = 0; i < m->partCount; i++) {
        BODYPART *p = &m->parts[i];

        a = makeMatrix(p->angles[0].x, p->angles[0].y, p->angles[0].z, p->centers[0].x, p->centers[0].y, p->centers[0].z);
        for (j = 0; j < p->vertexCount; j++) {
            dx = p->vertices[j].x / 256.0;
            dy = p->vertices[j].y / 256.0;
            dz = p->vertices[j].z / 256.0;
            x = (a.m[0][0] * dx + a.m[0][1] * dy + a.m[0][2] * dz + a.m[0][3]) * 256.0;
            y = (a.m[1][0] * dx + a.m[1][1] * dy + a.m[1][2] * dz + a.m[1][3]) * 256.0;
            z = (a.m[2][0] * dx + a.m[2][1] * dy + a.m[2][2] * dz + a.m[2][3]) * 256.0;
            v.x = fixMul(x, m->m[0]) + fixMul(y, m->m[1]) + fixMul(z, m->m[2]) + m->at.x;
            v.y = fixMul(x, m->m[3]) + fixMul(y, m->m[4]) + fixMul(z, m->m[5]) + m->at.y;
            v.z = fixMul(x, m->m[6]) + fixMul(y, m->m[7]) + fixMul(z, m->m[8]) + m->at.z;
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
            n++;
        }
    }
    dx = box.high.x;
    dy = box.high.y;
    dz = box.high.z;
    box.size = sqrt(dx * dx + dy * dy + dz * dz);
    box.half.x = abs(box.high.x);
    box.half.y = abs(box.high.y);
    box.half.z = abs(box.high.z);
    box.middle.x = sumX / n;
    box.middle.y = sumY / n;
    box.middle.z = sumZ / n;
    box.low.x = mulDiv(box.low.x, 65536, m->magnification);
    box.low.y = mulDiv(box.low.y, 65536, m->magnification);
    box.low.z = mulDiv(box.low.z, 65536, m->magnification);
    box.high.x = mulDiv(box.high.x, 65536, m->magnification);
    box.high.y = mulDiv(box.high.y, 65536, m->magnification);
    box.high.z = mulDiv(box.high.z, 65536, m->magnification);
    box.middle.x = mulDiv(box.middle.x, 65536, m->magnification);
    box.middle.y = mulDiv(box.middle.y, 65536, m->magnification);
    box.middle.z = mulDiv(box.middle.z, 65536, m->magnification);
    box.half.x = mulDiv(box.half.x, 65536, m->magnification);
    box.half.y = mulDiv(box.half.y, 65536, m->magnification);
    box.half.z = mulDiv(box.half.z, 65536, m->magnification);
    box.size = mulDiv(box.size, 65536, m->magnification);
    return box;
}

/* Whether a place of the model is in the box of a part. Above and before are compared with x: a slip of the makers */
int isInPart(BODYPART *p, VEC *at)
{
    int dz, dx;
    VEC v;
    int dy;

    dx = at->x - p->at.x;
    dy = at->y - p->at.y;
    dz = at->z - p->at.z;
    v.x = fixMul(dx, p->m[0]) + fixMul(dy, p->m[3]) + fixMul(dz, p->m[6]);
    v.y = fixMul(dx, p->m[1]) + fixMul(dy, p->m[4]) + fixMul(dz, p->m[7]);
    v.z = fixMul(dx, p->m[2]) + fixMul(dy, p->m[5]) + fixMul(dz, p->m[8]);
    if (p->low.x < v.x && p->high.x > v.x && p->low.y < v.y && p->high.y > v.x && p->low.z < v.z && p->high.z > v.x)
        return 1;
    return 0;
}

/* A part falls off, and all that hang on it */
void destroyPart(TEXTMODEL *m, BODYPART *p, VEC *at)
{
    int i;
    BODY b;
    BODYPART *c;

    b.at.x = at->x;
    b.at.y = at->y;
    b.at.z = at->z;
    newExplosion(&b.at, 65536, 1, 1);
    for (i = 0; i < p->childCount; i++) {
        c = &m->parts[p->children[i]];
        if (c->health > 0) {
            c->health = 0;
            destroyPart(m, c, at);
        }
    }
}

void damagePart(TEXTMODEL *m, int n, int power, VEC *at)
{
    BODYPART *p;

    if (!m->parts[0].legFlag) {
        m->parts[0].health -= power;
        if (m->parts[0].health < 0)
            m->parts[0].health = 0;
    }
    p = &m->parts[n];
    if (p->legFlag) {
        p->health -= power;
        if (p->health < 0) {
            p->health = 0;
            destroyPart(m, p, at);
        }
    }
}

/* The model has the health of the enemy that is worked on */
void setPartHealth(int *health, TEXTMODEL *m)
{
    int i;

    for (i = 0; i < m->partCount; i++)
        m->parts[i].health = health[i];
}

/* Gives the health of the whole */
int fillPartHealth(int *health, TEXTMODEL *m)
{
    int i, sum = 0;

    for (i = 0; i < m->partCount; i++) {
        health[i] = m->parts[i].health;
        sum += m->parts[i].health;
    }
    if (!m->parts[0].legFlag)
        sum = m->parts[0].health;
    return sum;
}

/* A shot at an enemy: brings its place into that of the model and looks which part has it */
int hitParts(VEC *at, ENEMY *e, int *m, TEXTMODEL *model, int power)
{
    int i, z, y;
    VEC v;
    int x;

    y = DELTA(at->y, e->at.y);
    x = DELTA(at->x, e->at.x);
    z = DELTA(at->z, e->at.z);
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
void turnPartAround(TEXTMODEL *m, BODYPART *p, VEC turn, VEC at)
{
    int i;
    MATRIX a, b, c;

    a = makeMatrix(p->turn.x, p->turn.y, p->turn.z, p->at.x, p->at.y, p->at.z);
    b = makeMatrix(turn.x, turn.y, turn.z, at.x, at.y, at.z);
    c = joinMatrices(&b, &a);
    matrixAngles(&c);
    p->turn.x = c.turn.x;
    p->turn.y = c.turn.y;
    p->turn.z = c.turn.z;
    p->at.x = c.at.x;
    p->at.y = c.at.y;
    p->at.z = c.at.z;
    for (i = 0; i < p->childCount; i++)
        turnPartAround(m, &m->parts[p->children[i]], turn, at);
}

/* Back to the first frame, with all that hang on it */
void resetPart(TEXTMODEL *m, BODYPART *p)
{
    int i;

    p->turn.x = p->angles[0].x;
    p->turn.y = p->angles[0].y;
    p->turn.z = p->angles[0].z;
    p->at.x = p->centers[0].x;
    p->at.y = p->centers[0].y;
    p->at.z = p->centers[0].z;
    for (i = 0; i < p->childCount; i++)
        resetPart(m, &m->parts[p->children[i]]);
}

/* Turns a part to the side around its own middle, from where it is in the first frame */
void turnPart(TEXTMODEL *m, int n, int angle)
{
    BODYPART *p = &m->parts[n];
    VEC at, turn;

    resetPart(m, p);
    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    turn.x = 0;
    turn.y = 0;
    turn.z = angle;
    turnPartAround(m, p, turn, at);
}

/* and up or down, from where it is */
void pitchPart(TEXTMODEL *m, int n, int angle)
{
    BODYPART *p = &m->parts[n];
    VEC at, turn;

    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    turn.x = angle;
    turn.y = 0;
    turn.z = 0;
    turnPartAround(m, p, turn, at);
}

void loadTextModelTextures(TEXTMODEL *m)
{
    int i;

    for (i = 0; i < m->materialCount; i++)
        setTex((int *)&m->materials[i]);
}

/* Where the middle of a part is, for what the enemy shoots; nowhere if it is gone */
VEC partCorner(TEXTMODEL *m, int n)
{
    VEC v;
    int x, y, z, y1, x1, z1;

    if (m->partCount <= n) {
        fatalError("Part number out of range");
        v.x = v.y = v.z = 0;
        return v;
    }
    if (m->parts[0].legFlag && m->parts[n].health <= 0) {
        v.x = v.y = v.z = 0;
        return v;
    }
    x = m->parts[n].at.x;
    y = m->parts[n].at.y;
    z = m->parts[n].at.z;
    x1 = fixMul(x, m->m[0]) + fixMul(y, m->m[1]) + fixMul(z, m->m[2]) + m->at.x;
    y1 = fixMul(x, m->m[3]) + fixMul(y, m->m[4]) + fixMul(z, m->m[5]) + m->at.y;
    z1 = fixMul(x, m->m[6]) + fixMul(y, m->m[7]) + fixMul(z, m->m[8]) + m->at.z;
    v.x = mulDiv(x1, 65536, m->magnification);
    v.y = mulDiv(y1, 65536, m->magnification);
    v.z = mulDiv(z1, 65536, m->magnification);
    return v;
}
