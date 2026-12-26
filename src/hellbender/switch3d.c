/* What the game calls to draw: with Direct3D it goes there, else nothing is done and the answer is 0 */

extern int useDirect3D, useZFlag;

int useTexture3D(void *texture);
int reloadTexture3D(void *texture);
int drawFace3D(void *corners, int count, int flags);
int clearBack(void);
int fillBack(int color);
int startColors3D(void);
int setFog3D(int color);
int nothing3D(void);
void flipFrame(void);

int direct3DActive = 0, filterFlag = 1;

int setTexture3D(void *texture)
{
    if (useDirect3D)
        return useTexture3D(texture);
    return 0;
}

int textureChanged3D(void *texture)
{
    if (useDirect3D)
        return reloadTexture3D(texture);
    return 0;
}

int drawPolygon3D(void *corners, int count, int flags)
{
    if (useDirect3D)
        return drawFace3D(corners, count, flags);
    return 0;
}

int clearFrame3D(void)
{
    if (useDirect3D)
        return clearBack();
    return 0;
}

int fillWindow3D(int color)
{
    if (useDirect3D)
        return fillBack(color);
    return 0;
}

int startGameColors(void)
{
    useZFlag = 1;
    if (useDirect3D)
        return startColors3D();
    return 0;
}

int startMenuColors(void)
{
    return 0;
}

int flipFrame3D(void)
{
    flipFrame();
    return 0;
}

int setFogColor(int color)
{
    return setFog3D(color);
}

/* Not used */
int callNothing3D(void)
{
    if (useDirect3D)
        return nothing3D();
    return 0;
}
