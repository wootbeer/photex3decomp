/* The game's use of DirectDraw for the whole screen, and of the first Direct3D, with its lists of commands */
#include <windows.h>
#include "direct3d.h"
#include "game.h"
#include <conio.h>

enum { TEXTURES = 1024, FEWEST_TEXTURES = 96, NAME = 20, VERTEX_BYTES = sizeof(D3DTLVERTEX), COMMAND_BYTES = 0x14000 };
/* Places in lacking */
enum { NO_CULLING = 1, NO_VERTEX_FOG = 2, NO_FLAT = 4, NO_GOURAUD = 8, NO_FLAT_FOG = 16, NO_GOURAUD_FOG = 32, NO_PERSPECTIVE = 64 };
/* How drawFace3D is to draw a face */
enum { FACE_TEXTURE = 1, FACE_MASK = 2, FACE_SHADED = 4, FACE_FILL = 16 };

/* One command of the list and its data; the list goes on behind them */
#define COMMAND(p, op, size, count) \
    (((D3DINSTRUCTION *)(p))->bOpcode = (op), ((D3DINSTRUCTION *)(p))->bSize = (size), ((D3DINSTRUCTION *)(p))->wCount = (count), (p) += 4)
#define STATE(p, t, v) (((D3DSTATE *)(p))->type = (t), ((D3DSTATE *)(p))->value = (v), (p) += 8)
#define COLOR(r, g, b, a) (((a) << 24) | ((r) << 16) | ((g) << 8) | (b))
#define FREE(x) if (x) { (x)->lpVtbl->Release(x); (x) = 0; }

const GUID IID_Direct3D = { 0x3bba0080, 0x2421, 0x11cf, { 0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };
const GUID IID_Texture3D = { 0x2cdcd9e0, 0x25a0, 0x11cf, { 0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };

__inline int sameGuid(const GUID *a, const GUID *b)
{
    return !memcmp(a, b, sizeof(GUID));
}

int screenWidth3D = 640, screenHeight3D = 480, screenBits = 8, useDirect3D = 0, ditherFlag = 1, maxD3DTextures = 240;
DIRECTDRAW *directDraw = 0;
SURFACE *frontBuffer = 0, *backBuffer = 0;
ANYOBJECT *screenPalette = 0;
GUID noGuid = { 0 };
int lacking = 0, fogRed = 255, fogGreen = 255, fogBlue = 255;
int cornersUsed = 0, maskOn = 0, flatOn = 0, fogOn = 0, lastTexture = -1, textureWrap = 0x3fffff;
DIRECT3D *direct3D = 0;
DEVICE *device = 0;
VIEWPORT *viewport = 0;
TEXTURE3D *loadTexture3D = 0;
EXECUTEBUFFER *commandBuffer = 0;
SURFACE *loadSurface = 0;
int softwareDevice = 0, newTriangles = 1, loadDirectly = 0, backBufferLocked = 0, frameLocked = 0;
int textureOn = 0, alphaTextures = 0, texture3D = -1, nextTexture3D = 0, textureCount3D = 0, noFog = 0, noFogTold = 0;

int redShiftWide, redStepWide, greenShiftWide, greenStepWide, blueShiftWide, blueStepWide;
D3DPROCESSVERTICES *cornerCommand;
int redShift, redStep, greenShift, greenStep, blueShift, blueStep, alphaBits, textureBits;
char adapterName[256], adapterText[256], adapterMessage[512];
D3DEXECUTEDATA executeData;
DWORD textureHandles[TEXTURES];
GUID adapterId, deviceId;
D3DTLVERTEX *nextCorner;
D3DDEVICEDESC deviceDescription;
char *nextCommand, *cornerData, *firstCommand;
char textureNames3D[TEXTURES][NAME];
int commandBytes, commandStart, maxCorners, instructionBytes;
TEXTURE3D *textures3D[TEXTURES];
SURFACE *textureSurfaces[TEXTURES];
unsigned char *ownRows[480];
DDSURFACEDESC textureFormat, frontDescription;
D3DINSTRUCTION *triangleCommand;
unsigned char texels[64][64];

extern unsigned short wideColorsMapped[256];
extern HWND mainWindow;
extern int useZFlag, fullScreen, faceLight, windowsVersion;
extern int brightRed, brightGreen, brightBlue;
int brightened(unsigned char value, int bright);
int lockBackBuffer(void);
void unlockBackBuffer(void);
int flipDirect3D(void);
void closeDirect3D(void);
int checkDirect3DFeatures(void);
void executeFaces(void);
int loadDirect3DTexture(void);
void copyToBackBuffer(void);
void releaseScreen(void);
void releaseTextures3D(void);
int hasDirect3D(GUID *adapter);
int lockBack(void);
int unlockBack(void);
int lockSurface(SURFACE *surface, DDSURFACEDESC *description);
int unlockSurface(SURFACE *surface);
BOOL CALLBACK chooseAdapter(GUID *id, char *text, char *name, void *context);
BOOL CALLBACK chooseDevice(GUID *id, char *text, char *name, D3DDEVICEDESC *hard, D3DDEVICEDESC *soft, void *context);
BOOL CALLBACK chooseTextureFormat(DDSURFACEDESC *format, void *context);
void endFrame3D(void);
int startDirect3D(void);
int makeDevice(void);
int makeTextures3D(void);
int setFirstStates(void);
void lockExecuteBuffer(void);
void copyTexels(void);
int drawFace3D(VERTEX *v, int count, int flags);
int setScreenPalette(void);

void forgetAdapter(void)
{
    adapterId = noGuid;
}

int findDirect3D(void)
{
    GUID *adapter = 0;

    closeDirect3D();
    if (useDirect3D) {
        DirectDrawEnumerateA(chooseAdapter, &adapterId);
        useDirect3D = !sameGuid(&adapterId, &noGuid);
        if (!useDirect3D)
            useDirect3D = hasDirect3D(0);
        else
            adapter = &adapterId;
    }
    if (DirectDrawCreate(adapter, &directDraw, 0)) {
        closeDirect3D();
        return 0;
    }
    releaseTextures3D();
    if (useDirect3D) {
        if (!checkDirect3DFeatures()) {
            useDirect3D = 0;
            screenBits = 8;
        }
        releaseScreen();
    }
    return 1;
}

void closeDirect3D(void)
{
    releaseScreen();
    if (directDraw) {
        directDraw->lpVtbl->RestoreDisplayMode(directDraw);
        directDraw->lpVtbl->SetCooperativeLevel(directDraw, mainWindow, DDSCL_NORMAL);
        FREE(directDraw)
    }
}

int flipDirect3D(void)
{
    if (frontBuffer && !frameLocked)
        if (frontBuffer->lpVtbl->Flip(frontBuffer, 0, DDFLIP_WAIT))
            fatalError("Toggle failed: Could not flip");
    return 1;
}

/* The screen with one or two pictures behind it. Where Direct3D does not start, once more without it */
int startDirectDraw(void)
{
    DDSCAPS caps;
    DDBLTFX fill;
    int i, bits;

    for (;;) {
        useZFlag = 0;
        if (!useDirect3D)
            useZFlag = 1;
        for (i = 0; i < screenHeight3D; i++)
            ownRows[i] = rows[i];
        bits = useDirect3D ? 16 : 8;
        colorBits = bits;
        releaseScreen();
        if (directDraw->lpVtbl->SetCooperativeLevel(directDraw, mainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))
            return 0;
        if (directDraw->lpVtbl->SetDisplayMode(directDraw, screenWidth3D, screenHeight3D, bits))
            return 0;
        memset(&frontDescription, 0, sizeof frontDescription);
        frontDescription.dwSize = sizeof frontDescription;
        frontDescription.dwBackBufferCount = 1;
        frontDescription.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        if (!useDirect3D)
            frontDescription.dwBackBufferCount = 2;
        frontDescription.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
        if (directDraw->lpVtbl->CreateSurface(directDraw, &frontDescription, &frontBuffer, 0)) {
            frontDescription.dwBackBufferCount = 1;
            if (directDraw->lpVtbl->CreateSurface(directDraw, &frontDescription, &frontBuffer, 0)) {
                if (useDirect3D) {
                    directDraw->lpVtbl->RestoreDisplayMode(directDraw);
                    return 0;
                }
                frontDescription.ddsCaps.dwCaps &= ~DDSCAPS_VIDEOMEMORY;
                if (directDraw->lpVtbl->CreateSurface(directDraw, &frontDescription, &frontBuffer, 0)) {
                    directDraw->lpVtbl->RestoreDisplayMode(directDraw);
                    return 0;
                }
            }
        }
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        if (frontBuffer->lpVtbl->GetAttachedSurface(frontBuffer, &caps, &backBuffer)) {
            directDraw->lpVtbl->RestoreDisplayMode(directDraw);
            return 0;
        }
        memset(&fill, 0, sizeof fill);
        fill.dwSize = sizeof fill;
        frontBuffer->lpVtbl->Blt(frontBuffer, 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
        backBuffer->lpVtbl->Blt(backBuffer, 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
        setScreenPalette();
        if (!useDirect3D)
            break;
        if (!textureSize)
            textureSize = 32;
        textureWrap = 0x1fffff;
        if (textureSize != 32)
            textureWrap = 0x3fffff;
        for (i = 0; i < TEXTURES; i++)
            textureNames3D[i][0] = 0;
        nextTexture3D = 0;
        useDirect3D = startDirect3D();
        if (useDirect3D)
            break;
    }
    while (ShowCursor(0) > 0)
        ;
    for (i = 3; i; i--) {
        lockBackBuffer();
        clearFrame();
        unlockBackBuffer();
        flipDirect3D();
    }
    return 1;
}

void stopDirectDraw(void)
{
    useZFlag = 1;
    if (frameLocked && !unlockBack())
        fatalError("Cannot unlock back buffer");
    releaseScreen();
    directDraw->lpVtbl->RestoreDisplayMode(directDraw);
    directDraw->lpVtbl->SetCooperativeLevel(directDraw, mainWindow, DDSCL_NORMAL);
    colorBits = 8;
    direct3DActive = 0;
    while (ShowCursor(1) < 1)
        ;
}

int lockBackBuffer(void)
{
    if (!lockBack())
        fatalError("Cannot lock back buffer");
    colorBits = 16;
    if (!useDirect3D)
        colorBits = 8;
    frameLocked = 1;
    return 1;
}

void unlockBackBuffer(void)
{
    frameLocked = 0;
    if (useDirect3D)
        endFrame3D();
    if (!unlockBack())
        fatalError("Cannot unlock back buffer");
    colorBits = 8;
}

/* If there is no Direct3D, the object is let go; if there is, it is forgotten */
int hasDirect3D(GUID *adapter)
{
    DIRECTDRAW *draw;
    DDCAPS hard, soft;

    if (!DirectDrawCreate(adapter, &draw, 0)) {
        memset(&hard, 0, sizeof hard);
        hard.dwSize = sizeof hard;
        memset(&soft, 0, sizeof soft);
        soft.dwSize = sizeof soft;
        if (!draw->lpVtbl->GetCaps(draw, &hard, &soft) && (hard.dwCaps & DDCAPS_3D))
            return 1;
    }
    if (draw)
        draw->lpVtbl->Release(draw);
    return 0;
}

void releaseScreen(void)
{
    releaseTextures3D();
    if (commandBuffer) {
        commandBuffer->lpVtbl->Unlock(commandBuffer);
        FREE(commandBuffer)
    }
    FREE(viewport)
    FREE(device)
    FREE(direct3D)
    FREE(frontBuffer)
    FREE(screenPalette)
}

int lockBack(void)
{
    int i;
    unsigned char *line;

    if (backBufferLocked)
        return 1;
    if (!lockSurface(backBuffer, &frontDescription))
        return 0;
    line = frontDescription.lpSurface;
    for (i = 0; i < screenHeight3D; i++) {
        rows[i] = line;
        line += frontDescription.lPitch;
    }
    backBufferLocked = 1;
    return 1;
}

int lockSurface(SURFACE *surface, DDSURFACEDESC *description)
{
    HRESULT error;

    memset(description, 0, sizeof *description);
    description->dwSize = sizeof *description;
    error = surface->lpVtbl->Lock(surface, 0, description, DDLOCK_WAIT, 0);
    return error == 0;
}

int unlockBack(void)
{
    int i;

    if (!backBufferLocked)
        return 1;
    for (i = 0; i < screenHeight3D; i++)
        rows[i] = ownRows[i];
    if (!unlockSurface(backBuffer))
        return 0;
    backBufferLocked = 0;
    return 1;
}

int unlockSurface(SURFACE *surface)
{
    HRESULT error;

    error = surface->lpVtbl->Unlock(surface, 0);
    return error == DDERR_NOTLOCKED || error == 0;
}

void releaseTextures3D(void)
{
    int i;

    FREE(loadTexture3D)
    FREE(loadSurface)
    for (i = 0; i < TEXTURES; i++) {
        FREE(textures3D[i])
        FREE(textureSurfaces[i])
        textureHandles[i] = 0;
        textureNames3D[i][0] = 0;
    }
    nextTexture3D = 0;
    textureCount3D = 0;
    texture3D = -1;
}

/* Takes the first adapter that draws in three dimensions; the one of the screen itself has no number */
BOOL CALLBACK chooseAdapter(GUID *id, char *text, char *name, void *context)
{
    int length;

    if (id) {
        if (hasDirect3D(id)) {
            *(GUID *)context = *id;
            length = lstrlen(text) + lstrlen(name) + 1;
            memcpy(adapterText, text, lstrlen(text) + 1);
            memcpy(adapterName, name, lstrlen(name) + 1);
            return 0;
        }
    } else {
        length = lstrlen(text) + lstrlen(name) + 1;
        memcpy(adapterText, text, lstrlen(text) + 1);
        memcpy(adapterName, name, lstrlen(name) + 1);
    }
    return 1;
}

void endFrame3D(void)
{
    if (useDirect3D && commandBuffer && cornersUsed) {
        COMMAND(nextCommand, D3DOP_EXIT, 0, 0);
        executeFaces();
    }
}

int startDirect3D(void)
{
    D3DEXECUTEBUFFERDESC description;

    if (!checkDirect3DFeatures())
        return 0;
    if (!makeDevice())
        return 0;
    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    description.dwFlags = D3DDEB_BUFSIZE;
    description.dwBufferSize = commandBytes;
    if (device->lpVtbl->CreateExecuteBuffer(device, &description, &commandBuffer, 0))
        return 0;
    lockExecuteBuffer();
    direct3DActive = 1;
    return 1;
}

/* An empty list: the command for the corners, whose number is not known yet, and the states that each list starts from */
void lockExecuteBuffer(void)
{
    D3DEXECUTEBUFFERDESC description;
    char *p, *base;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    if (commandBuffer->lpVtbl->Lock(commandBuffer, &description))
        fatalError("Cannot lock execute buffer");
    base = description.lpData;
    cornerData = base;
    p = base + commandStart;
    firstCommand = p;
    memset(base, 0, commandBytes);
    nextCorner = (D3DTLVERTEX *)base;
    COMMAND(p, D3DOP_PROCESSVERTICES, sizeof(D3DPROCESSVERTICES), 1);
    cornerCommand = (D3DPROCESSVERTICES *)p;
    cornerCommand->dwFlags = D3DPROCESSVERTICES_COPY;
    cornerCommand->wStart = 0;
    cornerCommand->wDest = 0;
    cornerCommand->dwCount = 0;
    cornerCommand->dwReserved = 0;
    p += sizeof(D3DPROCESSVERTICES);
    cornersUsed = 0;
    maskOn = 0;
    fogOn = 0;
    flatOn = 0;
    textureOn = 0;
    lastTexture = -1;
    COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 5);
    STATE(p, RS_BLENDENABLE, 0);
    STATE(p, RS_FOGENABLE, 0);
    STATE(p, RS_SHADEMODE, 2);
    STATE(p, RS_MONOENABLE, 0);
    STATE(p, RS_TEXTUREHANDLE, 0);
    nextCommand = p;
    newTriangles = 1;
}

int checkDirect3DFeatures(void)
{
    int found;

    if (directDraw->lpVtbl->QueryInterface(directDraw, &IID_Direct3D, &direct3D))
        return 0;
    found = 0;
    lacking = 0;
    if (direct3D->lpVtbl->EnumDevices(direct3D, chooseDevice, &found))
        return 0;
    if (!found) {
        if (lacking) {
            lstrcpy(adapterMessage, adapterText);
            lstrcat(adapterMessage, "\n\nYour 3D adapter does not support these\n");
            lstrcat(adapterMessage, "required Direct3D features:\n\n");
            if (lacking & NO_CULLING)
                lstrcat(adapterMessage, "    -  Disable triangle culling\n");
            if (lacking & NO_VERTEX_FOG)
                lstrcat(adapterMessage, "    -  Vertex fog\n");
            if (lacking & NO_FLAT)
                lstrcat(adapterMessage, "    -  Flat shading model\n");
            if (lacking & NO_GOURAUD)
                lstrcat(adapterMessage, "    -  Gouraud shading model\n");
            if (lacking & NO_FLAT_FOG)
                lstrcat(adapterMessage, "    -  Flat shaded fog\n");
            if (lacking & NO_GOURAUD_FOG)
                lstrcat(adapterMessage, "    -  Gouraud shaded fog\n");
            if (lacking & NO_PERSPECTIVE)
                lstrcat(adapterMessage, "    -  Perspective correction\n");
            lstrcat(adapterMessage, "\nPlease contact the manufacturer for an updated\n");
            lstrcat(adapterMessage, "driver or for more information.");
            MessageBox(mainWindow, adapterMessage, "3D Adapter Error", MB_ICONHAND);
        }
        return 0;
    }
    if (noFog && !noFogTold) {
        MessageBox(mainWindow, "Your 3D adapter will not allow you to see fog in Hellbender, but the game will still run.  "
            "Please contact the manufacturer for an updated driver or for more information.", "3D Adapter Warning", 0);
        noFogTold = 1;
    }
    return 1;
}

/* Takes the first device in hardware that can do what the game needs */
BOOL CALLBACK chooseDevice(GUID *id, char *text, char *name, D3DDEVICEDESC *hard, D3DDEVICEDESC *soft, void *context)
{
    int *found = context;

    if (!softwareDevice) {
        if (hard->dcmColorModel) {
            noFog = 0;
            lacking |= hard->dpcTriCaps.dwMiscCaps & 16 ? 0 : NO_CULLING;
            if (!(hard->dpcTriCaps.dwRasterCaps & 128))
                noFog = 1;
            if (!(hard->dpcTriCaps.dwShadeCaps & 0x40000))
                noFog = 1;
            if (!(hard->dpcTriCaps.dwShadeCaps & 0x80000))
                noFog = 1;
            lacking |= hard->dpcTriCaps.dwShadeCaps & 2 ? 0 : NO_FLAT;
            lacking |= hard->dpcTriCaps.dwShadeCaps & 8 ? 0 : NO_GOURAUD;
            lacking |= hard->dpcTriCaps.dwTextureCaps & 1 ? 0 : NO_PERSPECTIVE;
            if (!lacking)
                *found = 1;
        }
    } else if (soft->dcmColorModel == 2)
        *found = 1;
    if (*found) {
        deviceId = *id;
        deviceDescription = softwareDevice ? *soft : *hard;
        ditherFlag &= deviceDescription.dpcTriCaps.dwRasterCaps & 1;
        return 0;
    }
    return 1;
}

int makeDevice(void)
{
    D3DVIEWPORT view;
    int found;

    if (backBuffer->lpVtbl->QueryInterface(backBuffer, &deviceId, &device))
        return 0;
    if (deviceDescription.dwFlags & 0x800)
        maxCorners = deviceDescription.dwMaxVertexCount;
    else
        maxCorners = 2048;
    commandStart = maxCorners * VERTEX_BYTES;
    instructionBytes = COMMAND_BYTES;
    commandBytes = commandStart + COMMAND_BYTES;
    if ((deviceDescription.dwFlags & 0x200) && deviceDescription.dwMaxBufferSize
            && (DWORD)commandBytes > deviceDescription.dwMaxBufferSize) {
        commandBytes = deviceDescription.dwMaxBufferSize;
        commandStart = commandBytes - COMMAND_BYTES;
        maxCorners = (DWORD)commandStart / VERTEX_BYTES;
    }
    found = 0;
    if (device->lpVtbl->EnumTextureFormats(device, chooseTextureFormat, &found))
        return 0;
    if (!found)
        return 0;
    if (direct3D->lpVtbl->CreateViewport(direct3D, &viewport, 0))
        return 0;
    if (device->lpVtbl->AddViewport(device, viewport))
        return 0;
    memset(&view, 0, sizeof view);
    view.dwSize = sizeof view;
    view.dwX = view.dwY = 0;
    view.dwWidth = screenWidth3D;
    view.dwHeight = screenHeight3D;
    view.dvScaleX = view.dwWidth * 0.5f;
    view.dvScaleY = view.dwHeight * 0.5f;
    view.dvMaxX = view.dwWidth / (view.dvScaleX * 2.0f);
    view.dvMaxY = view.dwHeight / (view.dvScaleY * 2.0f);
    if (viewport->lpVtbl->SetViewport(viewport, &view))
        return 0;
    if (!makeTextures3D()) {
        if (textureSize > 32) {
            textureSize = 32;
            textureResolution = 0;
            killTexture();
            initTexture();
            if (!makeTextures3D())
                return 0;
        } else
            return 0;
    }
    return setFirstStates() != 0;
}

/* 16 bits, best with one of them for what can be seen through */
BOOL CALLBACK chooseTextureFormat(DDSURFACEDESC *format, void *context)
{
    int *found = context;

    if (format->ddpfPixelFormat.dwRGBBitCount == 16) {
        if (format->ddpfPixelFormat.dwRGBAlphaBitMask == 0x8000) {
            alphaTextures = 1;
            *found = 1;
            textureFormat = *format;
            return 0;
        }
        if (!*found) {
            *found = 1;
            textureFormat = *format;
            return 1;
        }
    }
    return 1;
}

int makeTextures3D(void)
{
    DDSURFACEDESC description;
    int i;
    DWORD mask;

    releaseTextures3D();
    textureSize = textureResolution ? 64 : 32;
    description = textureFormat;
    description.dwWidth = textureSize;
    description.dwHeight = textureSize;
    description.dwSize = sizeof description;
    description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    description.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
    if (directDraw->lpVtbl->CreateSurface(directDraw, &description, &loadSurface, 0))
        return 0;
    if (loadSurface->lpVtbl->QueryInterface(loadSurface, &IID_Texture3D, &loadTexture3D))
        return 0;
    if (maxD3DTextures < FEWEST_TEXTURES)
        maxD3DTextures = FEWEST_TEXTURES;
    if (maxD3DTextures > TEXTURES)
        maxD3DTextures = TEXTURES;
    for (i = 0; i < maxD3DTextures; i++) {
        description = textureFormat;
        description.dwSize = sizeof description;
        description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
        description.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY | DDSCAPS_ALLOCONLOAD;
        if (softwareDevice)
            description.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY | DDSCAPS_ALLOCONLOAD;
        description.dwWidth = textureSize;
        description.dwHeight = textureSize;
        if (directDraw->lpVtbl->CreateSurface(directDraw, &description, &textureSurfaces[i], 0)) {
            if (i < FEWEST_TEXTURES)
                return 0;
            break;
        }
        if (textureSurfaces[i]->lpVtbl->QueryInterface(textureSurfaces[i], &IID_Texture3D, &textures3D[i])) {
            if (i < FEWEST_TEXTURES)
                return 0;
            break;
        }
        if (textures3D[i]->lpVtbl->GetHandle(textures3D[i], device, &textureHandles[i])) {
            if (i < FEWEST_TEXTURES)
                return 0;
            break;
        }
    }
    textureCount3D = i - 1;
    for (redShift = 0, mask = description.ddpfPixelFormat.dwRBitMask; !(mask & 1); mask >>= 1)
        redShift++;
    redStep = 255 / (description.ddpfPixelFormat.dwRBitMask >> redShift);
    for (greenShift = 0, mask = description.ddpfPixelFormat.dwGBitMask; !(mask & 1); mask >>= 1)
        greenShift++;
    greenStep = 255 / (description.ddpfPixelFormat.dwGBitMask >> greenShift);
    for (blueShift = 0, mask = description.ddpfPixelFormat.dwBBitMask; !(mask & 1); mask >>= 1)
        blueShift++;
    blueStep = 255 / (description.ddpfPixelFormat.dwBBitMask >> blueShift);
    alphaBits = description.ddpfPixelFormat.dwRGBAlphaBitMask;
    textureBits = description.ddpfPixelFormat.dwRGBBitCount;
    return 1;
}

/* The states that do not change later, in a list of their own */
int setFirstStates(void)
{
    EXECUTEBUFFER *buffer;
    D3DEXECUTEDATA data;
    D3DEXECUTEBUFFERDESC description;
    char *p, *start;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    description.dwFlags = D3DDEB_BUFSIZE;
    description.dwBufferSize = 240;
    if (device->lpVtbl->CreateExecuteBuffer(device, &description, &buffer, 0))
        return 0;
    if (buffer->lpVtbl->Lock(buffer, &description))
        return 0;
    memset(description.lpData, 0, 240);
    start = description.lpData;
    p = start;
    COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 29);
    STATE(p, RS_TEXTUREHANDLE, 0);
    STATE(p, RS_ANTIALIAS, 0);
    STATE(p, RS_TEXTUREADDRESS, 3);
    STATE(p, RS_TEXTUREPERSPECTIVE, 1);
    STATE(p, RS_WRAPU, 0);
    STATE(p, RS_WRAPV, 0);
    STATE(p, RS_ZENABLE, 0);
    STATE(p, RS_FILLMODE, 3);
    STATE(p, RS_SHADEMODE, 2);
    STATE(p, RS_MONOENABLE, 0);
    STATE(p, RS_ZWRITEENABLE, 0);
    STATE(p, RS_ALPHATESTENABLE, 0);
    STATE(p, RS_LASTPIXEL, 0);
    STATE(p, RS_TEXTUREMAG, filterFlag ? 2 : 1);
    STATE(p, RS_TEXTUREMIN, filterFlag ? 2 : 1);
    STATE(p, RS_SRCBLEND, 2);
    STATE(p, RS_DESTBLEND, 6);
    STATE(p, RS_TEXTUREMAPBLEND, 4);
    STATE(p, RS_CULLMODE, 1);
    STATE(p, RS_DITHERENABLE, ditherFlag);
    STATE(p, RS_BLENDENABLE, 0);
    STATE(p, RS_FOGENABLE, 0);
    STATE(p, RS_FOGCOLOR, (fogRed << 16) | (fogGreen << 8) | fogBlue);
    STATE(p, RS_FOGTABLEMODE, 0);
    STATE(p, RS_SPECULARENABLE, 0);
    STATE(p, RS_ZVISIBLE, 0);
    STATE(p, RS_SUBPIXEL, 1);
    STATE(p, RS_STIPPLEDALPHA, 0);
    STATE(p, RS_STIPPLEENABLE, 0);
    COMMAND(p, D3DOP_EXIT, 0, 0);
    if (buffer->lpVtbl->Unlock(buffer))
        return 0;
    memset(&data, 0, sizeof data);
    data.dwSize = sizeof data;
    data.dwInstructionOffset = 0;
    data.dwInstructionLength = p - start;
    buffer->lpVtbl->SetExecuteData(buffer, &data);
    if (device->lpVtbl->BeginScene(device))
        return 0;
    if (device->lpVtbl->Execute(device, buffer, viewport, D3DEXECUTE_UNCLIPPED))
        return 0;
    if (device->lpVtbl->EndScene(device))
        return 0;
    buffer->lpVtbl->Release(buffer);
    return 1;
}

void executeFaces(void)
{
    if (!unlockBack())
        fatalError("Cannot unlock back buffer");
    if (commandBuffer->lpVtbl->Unlock(commandBuffer))
        fatalError("Cannot unlock execute buffer");
    cornerCommand->dwCount = cornersUsed;
    memset(&executeData, 0, sizeof executeData);
    executeData.dwSize = sizeof executeData;
    executeData.dwVertexCount = cornersUsed;
    executeData.dwInstructionOffset = firstCommand - cornerData;
    executeData.dwInstructionLength = nextCommand - firstCommand;
    if (commandBuffer->lpVtbl->SetExecuteData(commandBuffer, &executeData))
        fatalError("Cannot set execute data");
    if (device->lpVtbl->BeginScene(device))
        fatalError("Bad begin scene");
    if (device->lpVtbl->Execute(device, commandBuffer, viewport, D3DEXECUTE_UNCLIPPED))
        fatalError("Bad execute");
    if (device->lpVtbl->EndScene(device))
        fatalError("Bad end scene");
    if (frameLocked && !lockBack())
        fatalError("Cannot lock back buffer");
    lockExecuteBuffer();
}

/* A command of a model that names a texture. Behind the name it keeps where the texture was last time */
typedef struct { int command, number; char name[14]; unsigned short place; } TEXTURECOMMAND;

int useTexture3D(TEXTURECOMMAND *p)
{
    int i;

    if (!direct3DActive)
        return 1;
    newTriangles = 1;
    if (textureCount3D > p->place && !strcmp(textureNames3D[p->place], p->name)) {
        texture3D = p->place;
        return 1;
    }
    for (i = 0; i < textureCount3D; i++)
        if (!strcmp(textureNames3D[i], p->name)) {
            p->place = i;
            texture3D = i;
            return 1;
        }
    p->place = nextTexture3D;
    texture3D = nextTexture3D;
    strcpy(textureNames3D[nextTexture3D], p->name);
    nextTexture3D++;
    if (nextTexture3D >= textureCount3D)
        nextTexture3D = 0;
    return loadDirect3DTexture();
}

int loadDirect3DTexture(void)
{
    DDSURFACEDESC description;
    int n;
    SURFACE *surface;
    unsigned short *to;
    int y;
    unsigned short color;
    int x;

    if (loadDirectly)
        surface = textureSurfaces[texture3D];
    else
        surface = loadSurface;
    copyTexels();
    if (!lockSurface(surface, &description))
        fatalError("Texture load failed: Could not lock texture buffer");
    to = description.lpSurface;
    if (alphaTextures) {
        for (y = 0; y < textureSize; y++)
            for (x = 0; x < textureSize; x++) {
                n = texels[y][x];
                if (n) {
                    color = (unsigned)currentPalette[n][2] / blueStep << blueShift;
                    color |= (unsigned)currentPalette[n][1] / greenStep << greenShift;
                    color |= (unsigned)currentPalette[n][0] / redStep << redShift;
                    color |= alphaBits;
                    *to = color;
                } else
                    *to = 0;
                to++;
            }
    } else
        for (y = 0; y < textureSize; y++)
            for (x = 0; x < textureSize; x++) {
                n = texels[y][x];
                color = (unsigned)currentPalette[n][1] / greenStep << greenShift;
                color |= (unsigned)currentPalette[n][0] / redStep << redShift;
                color |= (unsigned)currentPalette[n][2] / blueStep << blueShift;
                *to++ = color;
            }
    if (!unlockSurface(surface))
        fatalError("Texture load failed: Texture buffer unlock failed");
    if (!alphaTextures) {
        DDCOLORKEY key;

        key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = -1;
        if (textureSurfaces[texture3D]->lpVtbl->SetColorKey(textureSurfaces[texture3D], DDCKEY_SRCBLT, &key))
            return 0;
    }
    if (!loadDirectly) {
        if (frameLocked && !unlockBack())
            fatalError("Texture load failed: Cannot unlock back buffer");
        if (textures3D[texture3D]->lpVtbl->Load(textures3D[texture3D], loadTexture3D))
            fatalError("Texture load failed: Load failed");
        if (frameLocked && !lockBack())
            fatalError("Texture load failed: Cannot lock back buffer");
    }
    return 1;
}

/* Out of the page of textures, whose lines are 256 long */
void copyTexels(void)
{
    unsigned char *to;
    int x, y;

    for (y = 0; y < textureSize; y++) {
        to = &texels[0][y * 64];
        for (x = 0; x < textureSize; x++)
            *to++ = texturePage[((textureV >> 16) + y) * 256 + (textureU >> 16) + x];
    }
}

/* As useTexture3D, but the picture has changed and is loaded anyway */
int reloadTexture3D(TEXTURECOMMAND *p)
{
    int i, found = 0;

    if (!direct3DActive)
        return 1;
    if (textureCount3D > p->place && !strcmp(textureNames3D[p->place], p->name)) {
        found = 1;
        texture3D = p->place;
    }
    if (!found)
        for (i = 0; i < textureCount3D; i++)
            if (!strcmp(textureNames3D[i], p->name)) {
                p->place = i;
                found = 1;
                texture3D = i;
            }
    if (!found) {
        p->place = nextTexture3D;
        texture3D = nextTexture3D;
        strcpy(textureNames3D[nextTexture3D], p->name);
        nextTexture3D++;
        if (nextTexture3D >= textureCount3D)
            nextTexture3D = 0;
    }
    return loadDirect3DTexture();
}

int startColors3D(void)
{
    if (gamePIXX == 640 && gamePIXY == 480 && fullScreen && useDirect3D) {
        colorBits = 16;
        direct3DActive = 1;
        useZFlag = 0;
        return 1;
    }
    useZFlag = 1;
    return 0;
}

int endColors3D(void)
{
    if (useDirect3D)
        colorBits = 8;
    direct3DActive = 0;
    return 1;
}

/* Puts a face into the list, as a fan of triangles. Before it stand the states that it changes */
int drawFace3D(VERTEX *v, int count, int flags)
{
    D3DTLVERTEX *to;
    D3DTRIANGLE *t;
    char *p;
    float nearest;
    int i, first, fogged, textured, light, n, c;
    int u;

    if (!direct3DActive)
        return 1;
    p = nextCommand;
    if ((DWORD)(count + cornersUsed) > (DWORD)maxCorners) {
        COMMAND(p, D3DOP_EXIT, 0, 0);
        nextCommand = p;
        executeFaces();
        p = nextCommand;
    }
    if (alphaTextures) {
        if (maskOn != (flags & FACE_MASK) >> 1) {
            COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
            maskOn = !maskOn;
            STATE(p, RS_BLENDENABLE, maskOn);
            newTriangles = 1;
        }
    } else if (flags & FACE_MASK) {
        DDCOLORKEY key;

        key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = 0;
        if (textureSurfaces[texture3D]->lpVtbl->SetColorKey(textureSurfaces[texture3D], DDCKEY_SRCBLT, &key))
            return 0;
    }
    fogged = 0;
    for (i = 0; i < count && !fogged; i++)
        fogged = v[i].fog > 0;
    if (fogged != fogOn) {
        COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
        STATE(p, RS_FOGENABLE, fogged);
        fogOn = !fogOn;
        newTriangles = 1;
    }
    if (!(flags & FACE_SHADED) != flatOn) {
        COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
        flatOn = !flatOn;
        STATE(p, RS_SHADEMODE, flatOn ? 1 : 2);
        newTriangles = 1;
    }
    textured = flags & FACE_TEXTURE;
    if (textured || textureOn) {
        textureOn = textured;
        if (!textured || texture3D != lastTexture) {
            COMMAND(p, D3DOP_STATERENDER, sizeof(D3DSTATE), 2);
            STATE(p, RS_MONOENABLE, textured);
            STATE(p, RS_TEXTUREHANDLE, textured ? textureHandles[texture3D] : 0);
            lastTexture = texture3D;
            if (!textured)
                lastTexture = -1;
            newTriangles = 1;
        }
    }
    if (newTriangles) {
        if (!((int)p & 7))
            COMMAND(p, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), 0);
        triangleCommand = (D3DINSTRUCTION *)p;
        COMMAND(p, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), 0);
        newTriangles = 0;
    }
    nearest = (float)v[0].z;
    for (i = 1; i < count; i++)
        nearest = min(nearest, (float)v[i].z);
    nextCommand = p;
    first = cornersUsed;
    light = ((faceLight - 256) ^ 0xff0) >> 4;
    for (i = 0; i < count; i++) {
        to = nextCorner;
        to->sx = v[i].sx * (1 / 65536.0);
        to->sy = v[i].sy * (1 / 65536.0);
        to->rhw = nearest / v[i].z;
        to->specular = (255 - (v[i].fog >> 8)) << 24;
        u = v[i].texture[0] & textureWrap;
        to->tu = u / (double)textureSize * (1 / 65536.0);
        u = v[i].texture[1] & textureWrap;
        to->tv = u / (double)textureSize * (1 / 65536.0);
        if (textured) {
            if (flags & FACE_MASK)
                c = 255;
            else if (flags & FACE_SHADED) {
                c = (v[i].texture[2] - 4096) >> 8;
                if (c > 255)
                    c = 255;
            } else
                c = light;
            to->color = COLOR(c, c, c, 255);
        } else {
            if (flags & FACE_SHADED)
                n = (v[i].fog & 0xff0000) >> 16;
            else
                n = penColor & 255;
            to->color = COLOR(currentPalette[n][0], currentPalette[n][1], currentPalette[n][2], 255);
        }
        nextCorner++;
        cornersUsed++;
        if (i >= 2) {
            t = (D3DTRIANGLE *)p;
            t->v1 = first;
            t->v2 = first + i - 1;
            t->v3 = first + i;
            t->wFlags = i == 2 ? count - 1 : 31;
            p += sizeof(D3DTRIANGLE);
            triangleCommand->wCount++;
        }
        nextCommand = p;
    }
    return 1;
}

int clearBack(void)
{
    if (!direct3DActive)
        return 1;
    if (frameLocked) {
        VERTEX v[4];

        memset(v, 0, sizeof v);
        v[0].sx = 0;
        v[0].sy = 0;
        v[1].sx = 640 << 16;
        v[1].sy = 0;
        v[2].sx = 640 << 16;
        v[2].sy = 479 << 16;
        v[3].sx = 0;
        v[3].sy = 479 << 16;
        penColor = 0;
        drawFace3D(v, 4, FACE_FILL);
    } else {
        DDBLTFX fill;

        memset(&fill, 0, sizeof fill);
        fill.dwSize = sizeof fill;
        backBuffer->lpVtbl->Blt(backBuffer, 0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
    }
    return 1;
}

int fillBack(int color)
{
    VERTEX v[4];

    if (!direct3DActive)
        return 1;
    memset(v, 0, sizeof v);
    v[0].sx = viewLeft << 16;
    v[0].sy = viewTop << 16;
    v[1].sx = viewRight << 16;
    v[1].sy = viewTop << 16;
    v[2].sx = viewRight << 16;
    v[2].sy = viewBottom << 16;
    v[3].sx = viewLeft << 16;
    v[3].sy = viewBottom << 16;
    penColor = color;
    drawFace3D(v, 4, FACE_FILL);
    return 1;
}

int setFog3D(int color)
{
    fogRed = currentPalette[color][0];
    fogGreen = currentPalette[color][1];
    fogBlue = currentPalette[color][2];
    return 1;
}

int nothing3D(void)
{
    return 1;
}

/* With 256 colours the game's own go into the palette of the screen, between those of Windows */
int setScreenPalette(void)
{
    PALETTEENTRY colors[256];
    HDC dc;
    int i, n;

    if (colorBits == 8) {
        dc = GetDC(0);
        if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) {
            GetSystemPaletteEntries(dc, 0, 256, colors);
            if (paletteMap[0])
                for (i = 0; i < 256; i++) {
                    n = paletteMap[i];
                    colors[n].peRed = brightened(currentPalette[i][0], brightRed);
                    colors[n].peGreen = brightened(currentPalette[i][1], brightGreen);
                    colors[n].peBlue = brightened(currentPalette[i][2], brightBlue);
                    colors[n].peFlags = PC_RESERVED;
                }
            if (directDraw->lpVtbl->CreatePalette(directDraw, DDPCAPS_8BIT, colors, &screenPalette, 0))
                return 0;
            if (frontBuffer->lpVtbl->SetPalette(frontBuffer, screenPalette))
                return 0;
        }
        ReleaseDC(0, dc);
    } else
        copyToBackBuffer();
    return 1;
}

/* The colours of the palette as the back buffer has them */
void copyToBackBuffer(void)
{
    DDSURFACEDESC description;
    unsigned short color;
    int i;
    DWORD mask;
    unsigned short red, blue, green;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    if (!lockSurface(backBuffer, &description))
        fatalError("Could not lock back buffer");
    if (!unlockSurface(backBuffer))
        fatalError("Could not unlock back buffer");
    for (redShiftWide = 0, mask = description.ddpfPixelFormat.dwRBitMask; !(mask & 1); mask >>= 1)
        redShiftWide++;
    redStepWide = 255 / (description.ddpfPixelFormat.dwRBitMask >> redShiftWide);
    for (greenShiftWide = 0, mask = description.ddpfPixelFormat.dwGBitMask; !(mask & 1); mask >>= 1)
        greenShiftWide++;
    greenStepWide = 255 / (description.ddpfPixelFormat.dwGBitMask >> greenShiftWide);
    for (blueShiftWide = 0, mask = description.ddpfPixelFormat.dwBBitMask; !(mask & 1); mask >>= 1)
        blueShiftWide++;
    blueStepWide = 255 / (description.ddpfPixelFormat.dwBBitMask >> blueShiftWide);
    for (i = 0; i < 256; i++) {
        red = (unsigned)currentPalette[i][0] / redStepWide;
        green = (unsigned)currentPalette[i][1] / greenStepWide;
        blue = (unsigned)currentPalette[i][2] / blueStepWide;
        color = (green << greenShiftWide) | (red << redShiftWide) | (blue << blueShiftWide);
        wideColors[i] = color;
        wideColorsMapped[paletteMap[i]] = color;
    }
}

/* Sets other colours, of six bits each. Under Windows 95 the first and the last also go to the VGA card itself */
int setScreenColors(unsigned char *from)
{
    PALETTEENTRY colors[256];
    HDC dc;
    int i;
    unsigned char red, green, blue, *p;

    if (colorBits == 8) {
        dc = GetDC(0);
        if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) {
            GetSystemPaletteEntries(dc, 0, 256, colors);
            if (paletteMap[0]) {
                p = from;
                for (i = 0; i < 256; i++) {
                    colors[i].peRed = brightened(p[0] << 2, brightRed);
                    colors[i].peGreen = brightened(p[1] << 2, brightGreen);
                    colors[i].peBlue = brightened(p[2] << 2, brightBlue);
                    colors[i].peFlags = PC_RESERVED;
                    p += 3;
                }
            }
            if (directDraw->lpVtbl->CreatePalette(directDraw, DDPCAPS_8BIT, colors, &screenPalette, 0))
                return 0;
            if (frontBuffer->lpVtbl->SetPalette(frontBuffer, screenPalette))
                return 0;
            if (windowsVersion != 0x350)
                for (i = 0; i < 256; i += 255) {
                    red = from[i * 3];
                    green = from[i * 3 + 1];
                    blue = from[i * 3 + 2];
                    _outp(0x3c8, i);
                    _outp(0x3c9, red);
                    _inp(0x3c7);
                    _outp(0x3c9, green);
                    _inp(0x3c7);
                    _outp(0x3c9, blue);
                    _inp(0x3c7);
                }
        }
        ReleaseDC(0, dc);
    } else
        copyToBackBuffer();
    return 1;
}
