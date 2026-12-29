/* As in Fury3, but the editor writes every model that it loads and frees into model.mr */
#include "game.h"

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;

FILE *modelResponse;

void openModelResponse(void)
{
    modelResponse = fopen("model.mr", "wt");
    if (!modelResponse)
        error("Unable to do model response");
}

void closeModelResponse(void)
{
    fclose(modelResponse);
}

int *loadModel(char *name)
{
    char *model;
    FILE *f;
    char s[80];
    int size;

    size = fileSize("models", name);
    if (!size) {
        sprintf(s, "Unable to get lnth of: %s", name);
        error(s);
    }
    f = openFile("models", name, "rb");
    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        error(s);
    }
    model = malloc(size);
    if (!model) {
        lowMemoryNoMusic();
        model = malloc(size);
        if (!model) {
            sprintf(s, "Your computer is out of memory.   If you are using Windows for Workgroups 3.11, see README for information on creating a swap file.", name);
            error(s);
        }
    }
    if (size != fread(model, 1, size, f))
        error("Model read hose");
    fclose(f);
    if (*model != 20 && *model != 32)
        error("Bad model!");
    fprintf(modelResponse, "Load Model : %s,%d\n", name, model);
    return (int *)model;
}

void freeModel(int *model)
{
    int i, *command;

    if (model) {
        command = model;
        if (model[0] == 32) {
            freeModel((int *)model[5]);
            for (i = 0; i < command[2]; i++)
                freeModel((int *)command[70 + i]);
            fprintf(modelResponse, "Freeing model : %d\n", model);
            free(model);
        } else {
            fprintf(modelResponse, "Freeing model : %d\n", model);
            free(model);
        }
    }
}

BOX computeModelSize(int *model)
{
    int scale;
    float halfZ;
    int minZ, maxY;
    float x;
    int maxX, i;
    BOX box;
    float halfY;
    int *part;
    float y;
    VEC *corner;
    float halfX;
    int *command, maxZ;
    float z;
    int minX, minY;

    if (model[0] == 32) {
        part = loadModel((char *)(model + 6));
        box = computeModelSize(part);
        freeModel(part);
        return box;
    }
    command = model + 2;
    corner = (VEC *)(model + 5);
    if (model[0] != 20)
        error("Unable to read magnify!");
    scale = 0x7fffffff / model[1] * 2;
    if (command[0] != 2) {
        char s[80];

        sprintf(s, "Unable to read verticies in model!");
        error(s);
    }
    maxZ = 0x80000000;
    maxY = 0x80000000;
    maxX = 0x80000000;
    minZ = 0x7fffffff;
    minY = 0x7fffffff;
    minX = 0x7fffffff;
    z = 0;
    y = 0;
    x = 0;
    for (i = 0; i < command[2]; i++) {
        if (corner[i].x > maxX)
            maxX = corner[i].x;
        if (corner[i].y > maxY)
            maxY = corner[i].y;
        if (corner[i].z > maxZ)
            maxZ = corner[i].z;
        if (corner[i].x < minX)
            minX = corner[i].x;
        if (corner[i].y < minY)
            minY = corner[i].y;
        if (corner[i].z < minZ)
            minZ = corner[i].z;
        x += corner[i].x;
        y += corner[i].y;
        z += corner[i].z;
    }
    box.high.x = fixMul(maxX, scale);
    box.high.y = fixMul(maxY, scale);
    box.high.z = fixMul(maxZ, scale);
    box.low.x = fixMul(minX, scale);
    box.low.y = fixMul(minY, scale);
    box.low.z = fixMul(minZ, scale);
    x /= command[2];
    y /= command[2];
    z /= command[2];
    box.middle.x = fixMul(x, scale);
    box.middle.y = fixMul(y, scale);
    box.middle.z = fixMul(z, scale);
    box.half.x = abs(box.high.x);
    if (box.half.x < abs(box.low.x))
        box.half.x = abs(box.low.x);
    box.half.y = abs(box.high.y);
    if (box.half.y < abs(box.low.y))
        box.half.y = abs(box.low.y);
    box.half.z = abs(box.high.z);
    if (box.half.z < abs(box.low.z))
        box.half.z = abs(box.low.z);
    halfX = box.half.x;
    halfY = box.half.y;
    halfZ = box.half.z;
    box.size = sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
    return box;
}

/* How long a command of a model is */
unsigned modelStructSize(int *command)
{
    switch (command[0]) {
    case 0:
        return 4;
    case 1:
        return 16;
    case 2:
        return command[2] * 12 + 12;
    case 3:
        return command[2] * 4 + 12;
    case 4:
        return command[2] * 8 + 12;
    case 5:
    case 6:
    case 7:
    case 8:
    case 15:
    case 21:
    case 25:
    case 26:
    case 27:
    case 33:
        return command[1] * 4 + 24;
    case 9:
        return 32;
    case 10:
        return 8;
    case 11:
        return 8;
    case 12:
        return 28;
    case 13:
        return 24;
    case 14:
    case 17:
    case 24:
    case 30:
    case 34:
        return command[1] * 12 + 24;
    case 16:
        return 20;
    case 18:
        return 8;
    case 20:
        return 8;
    case 22:
        return command[1] * 4 + 8;
    case 23:
        return 12;
    case 29:
        return command[2] * 32 + 28;
    case 31:
        return command[2] * 4 + 12;
    case 32:
        return 344;
    default:
        error("Bad MRGL type");
        return 4;
    }
}

/* Draws a model alone, from a distance that suits its size */
void drawModelSimple(int *model)
{
    int at[4];
    BOX box, measured;

    measured = computeModelSize(model);
    box = measured;
    setCameraMatrix(0, 0, 0);
    zoom = 65536;
    eyeX = 0;
    eyeY = 0;
    eyeZ = -box.size * 16;
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setPlace(at);
    drawModel(model);
}

/* The first bytes of a model: enough to show it */
int *loadPartialModel(char *name, int size)
{
    char *model;
    char s[80];
    FILE *f = openFile("models", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        error(s);
    }
    model = malloc(size + 4);
    if (!model) {
        lowMemoryNoMusic();
        model = malloc(size + 4);
        if (!model) {
            sprintf(s, "Out of partial model mem : %s", name);
            error(s);
        }
    }
    if (size != fread(model, 1, size, f))
        error("Model read hose");
    fclose(f);
    if (*model != 20 && *model != 32)
        error("Bad model!");
    fprintf(modelResponse, "Load Partial Model : %s,%d\n", name, model);
    *(int *)(model + size) = 0;
    return (int *)model;
}
