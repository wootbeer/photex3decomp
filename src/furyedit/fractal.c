#include "game.h"

/* Ground from chance: the middle of each side of a square is that of its ends and a random part, then its four quarters */
float fractal[256][256];

/* value, low and high aren't used */
float fractalNoise(float size, float value, float low, float high)
{
    return size * (rand() / 32767.0);
}

void fractalize(int x1, int z1, int x2, int z2, float low, float high)
{
    int x, z;
    float middle, top, bottom, right, left, corner1, corner2, corner3, corner4;

    if (abs(x1 - x2) < 2 || abs(z1 - z2) < 2)
        return;
    x = (x1 + x2) / 2 & 255;
    z = (z1 + z2) / 2 & 255;
    middle = fractal[z][x];
    left = fractal[z][x1 & 255];
    right = fractal[z][x2 & 255];
    bottom = fractal[z2 & 255][x];
    top = fractal[z1 & 255][x];
    corner4 = fractal[z2 & 255][x1 & 255];
    corner3 = fractal[z2 & 255][x2 & 255];
    corner1 = fractal[z1 & 255][x1 & 255];
    corner2 = fractal[z1 & 255][x2 & 255];
    if (top == 0)
        top = (corner2 + corner1) * 0.5f;
    top += fractalNoise(abs(corner2 - corner1), top, low, high);
    if (right == 0)
        right = (corner3 + corner2) * 0.5f;
    right += fractalNoise(abs(corner3 - corner2), right, low, high);
    if (bottom == 0)
        bottom = (corner4 + corner3) * 0.5f;
    bottom += fractalNoise(abs(corner4 - corner3), bottom, low, high);
    if (left == 0)
        left = (corner4 + corner1) * 0.5f;
    left += fractalNoise(abs(corner1 - corner4), left, low, high);
    if (middle == 0)
        middle = (corner4 + corner3 + corner2 + corner1) * 0.25f;
    middle += fractalNoise(middle, middle, low, high);
    if (top < low)
        top = low;
    if (top > high)
        top = high;
    if (right < low)
        right = low;
    if (right > high)
        right = high;
    if (bottom < low)
        bottom = low;
    if (bottom > high)
        bottom = high;
    if (left < low)
        left = low;
    if (left > high)
        left = high;
    if (middle < low)
        middle = low;
    if (middle > high)
        middle = high;
    fractal[z][x1 & 255] = left;
    fractal[z][x2 & 255] = right;
    fractal[z2 & 255][x] = bottom;
    fractal[z1 & 255][x] = top;
    fractal[z][x] = middle;
    fractalize(x1, z1, x, z, low, high);
    fractalize(x, z1, x2, z, low, high);
    fractalize(x1, z, x, z2, low, high);
    fractalize(x, z, x2, z2, low, high);
}

/* Each point becomes the mean of itself and its neighbour, to the right and below; then into the ground at x0, z0 */
void smoothGround(int width, int depth, int x0, int z0, int times)
{
    char s[40];
    int i, x, z, height;
    float *p;

    for (i = 0; i < times; i++) {
        drawBox(58, 58, 262, 122, 0, shadesLight[6]);
        drawBox(60, 60, 260, 120, 0, shadesLight[6]);
        sprintf(s, "Please wait... Smoothing (%d).", i);
        drawText(s, 100, 80);
        flipFrame();
        for (z = 0; z < depth; z++)
            for (x = 0; x < width; x++)
                p = &fractal[z][x], *p = (fractal[z][x + 1 & 255] + *p) * 0.5f;
        for (z = 0; z < depth; z++)
            for (x = 0; x < width; x++)
                p = &fractal[z][x], *p = (fractal[z + 1 & 255][x] + *p) * 0.5f;
    }
    for (z = 0; z < depth; z++)
        for (x = 0; x < width; x++) {
            height = fractal[z][x];
            if (height < 0)
                height = 0;
            if (height > 255)
                height = 255;
            groundHeights[(z0 + z & 255) * 256 + (x0 + x & 255)] = height;
        }
}

void makeFractalGround(int width, int depth, int x0, int z0)
{
    float corner, center;
    char s[40];
    int x, z, times;
    float *p;

    editLine(s, 5, 65, 85, "Seed (0-32767): ");
    if (!strlen(s))
        return;
    srand(atoi(s));
    editLine(s, 3, 65, 92, "Corner Alt (0-255): ");
    if (!strlen(s))
        return;
    corner = atof(s);
    editLine(s, 3, 65, 99, "Center Alt (0-255): ");
    if (!strlen(s))
        return;
    center = atof(s);
    editLine(s, 3, 65, 106, "Smoothing (0-255): ");
    if (!strlen(s))
        return;
    times = atoi(s);
    for (x = 0; x < width; x++) {
        p = &fractal[0][x];
        for (z = 0; z < depth; z++) {
            *p = 0;
            p += 256;
        }
    }
    drawBox(58, 58, 262, 122, 0, shadesLight[6]);
    drawBox(60, 60, 260, 120, 0, shadesLight[6]);
    drawText("Please wait... Fractalizing.", 100, 80);
    flipFrame();
    fractal[depth / 2][width / 2] = center;
    fractal[0][0] = corner;
    fractalize(0, 0, width, depth, corner, center);
    smoothGround(width, depth, x0, z0, times);
}
