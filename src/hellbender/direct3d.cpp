/* The game's use of DirectDraw for the whole screen, and of the first Direct3D, with its lists of commands */
#include "stdafx.h"
#include "direct3d.h"
#include <conio.h>

extern "C" {
#include "matrix.h"


enum { TEXTURES = 1024, FEWEST_TEXTURES = 96, TEXTURE_NAME = 20, VERTEX_BYTES = sizeof(D3DTLVERTEX), COMMAND_BYTES = 0x14000 };
/* Places in missingFeatures */
enum { NO_CULLING = 1, NO_VERTEX_FOG = 2, NO_FLAT = 4, NO_GOURAUD = 8, NO_FLAT_FOG = 16, NO_GOURAUD_FOG = 32, NO_PERSPECTIVE = 64 };
/* How drawFace3D is to draw a face */
enum { FACE_TEXTURE = 1, FACE_MASK = 2, FACE_SHADED = 4, FACE_FILL = 16 };

/* One command of the list and its data; the list goes on behind them */
#define COMMAND(p, op, size, count) \
    (((D3DINSTRUCTION *)(p))->bOpcode = (op), ((D3DINSTRUCTION *)(p))->bSize = (size), ((D3DINSTRUCTION *)(p))->wCount = (count), (p) += 4)
#define STATE(p, t, v) (((D3DSTATE *)(p))->type = (t), ((D3DSTATE *)(p))->value = (v), (p) += 8)
#define COLOR(r, g, b, a) (((a) << 24) | ((r) << 16) | ((g) << 8) | (b))
#define FREE(x) if (x) { (x)->Release(); (x) = 0; }

/* What ddraw.h and d3d.h put into a file with INITGUID. The program has them all, though it only asks for two */
extern "C" const GUID CLSID_DirectDraw = { 0xd7b70ee0, 0x4340, 0x11cf, { 0xb0, 0x63, 0x00, 0x20, 0xaf, 0xc2, 0xcd, 0x35 } };
extern "C" const GUID CLSID_DirectDrawClipper = { 0x593817a0, 0x7db3, 0x11cf, { 0xa2, 0xde, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirectDraw = { 0x6c14db80, 0xa733, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };
extern "C" const GUID IID_IDirectDraw2 = { 0xb3a6f3e0, 0x2b43, 0x11cf, { 0xa2, 0xde, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirectDrawSurface = { 0x6c14db81, 0xa733, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };
extern "C" const GUID IID_IDirectDrawSurface2 = { 0x57805885, 0x6eec, 0x11cf, { 0x94, 0x41, 0xa8, 0x23, 0x03, 0xc1, 0x0e, 0x27 } };
extern "C" const GUID IID_IDirectDrawPalette = { 0x6c14db84, 0xa733, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };
extern "C" const GUID IID_IDirectDrawClipper = { 0x6c14db85, 0xa733, 0x11ce, { 0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60 } };
extern "C" const GUID IID_IDirect3D = { 0x3bba0080, 0x2421, 0x11cf, { 0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3DTexture = { 0x2cdcd9e0, 0x25a0, 0x11cf, { 0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56 } };
extern "C" const GUID IID_IDirect3DLight = { 0x4417c142, 0x33ad, 0x11cf, { 0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e } };
extern "C" const GUID IID_IDirect3DMaterial = { 0x4417c144, 0x33ad, 0x11cf, { 0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e } };
extern "C" const GUID IID_IDirect3DExecuteBuffer = { 0x4417c145, 0x33ad, 0x11cf, { 0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e } };
extern "C" const GUID IID_IDirect3DViewport = { 0x4417c146, 0x33ad, 0x11cf, { 0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e } };

__inline int sameGuid(const GUID *a, const GUID *b)
{
    return !memcmp(a, b, sizeof(GUID));
}

int screenWidth3D = 640, screenHeight3D = 480, screenBits = 8, useDirect3D = 0, ditherFlag = 1, maxD3DTextures = 240;
IDirectDraw *directDraw = 0;
IDirectDrawSurface *frontBuffer = 0, *backBuffer = 0;
ANYOBJECT *screenPalette = 0;
GUID noGuid = { 0 };
int missingFeatures = 0, fogRed = 255, fogGreen = 255, fogBlue = 255;
int cornersUsed = 0, maskOn = 0, flatOn = 0, fogOn = 0, lastTexture = -1, textureWrap = 0x3fffff;
IDirect3D *direct3D = 0;
IDirect3DDevice *device = 0;
IDirect3DViewport *viewport = 0;
IDirect3DTexture *loadTexture3D = 0;
IDirect3DExecuteBuffer *commandBuffer = 0;
IDirectDrawSurface *loadSurface = 0;
int softwareDevice = 0, newTriangles = 1, loadDirectly = 0, backBufferLocked = 0, frameLocked = 0;
int textureOn = 0, alphaTextures = 0, texture3D = -1, nextTexture3D = 0, textureCount3D = 0, noFog = 0, noFogTold = 0;

int redShiftWide, redStepWide, greenShiftWide, greenStepWide, blueShiftWide, blueStepWide;
D3DPROCESSVERTICES *cornerCommand;
int redShift, redStep, greenShift, greenStep, blueShift, blueStep, alphaBits, textureBits;
char adapterName[256], adapterDescription[256], adapterMessage[2048];
D3DEXECUTEDATA executeData;
DWORD textureHandles[TEXTURES];
GUID adapterId = noGuid;
GUID deviceId;
D3DTLVERTEX *nextCorner;
D3DDEVICEDESC deviceDescription;
char *nextCommand, *cornerData, *firstCommand;
char textureNames3D[TEXTURES][TEXTURE_NAME];
int commandBytes, commandStart, maxCorners, instructionBytes;
IDirect3DTexture *textures3D[TEXTURES];
IDirectDrawSurface *textureSurfaces[TEXTURES];
unsigned char *ownRows[480];
DDSURFACEDESC textureFormat, frontDescription;
D3DINSTRUCTION *triangleCommand;
unsigned char texels[64][64];

extern unsigned short wideColorsMapped[256];
extern HWND mainWindow;
extern int useZFlag, fullScreen, faceLight, windowsVersion;
extern int brightRed, brightGreen, brightBlue, direct3DActive, colorBits, textureSize, textureResolution, filterFlag;
extern int textureU, textureV, penColor, viewLeft, viewTop, viewRight, viewBottom;
extern unsigned char currentPalette[256][3], paletteMap[256], *texturePage, *rows[];
extern unsigned short wideColors[256];
void initTexture(void);
void killTexture(void);
int brightened(unsigned char value, int bright);
int lockBackBuffer(void);
void unlockBackBuffer(void);
int flipDirect3D(void);
void closeDirect3D(void);
int checkDirect3DFeatures(void);
void executeFaces(void);
int loadDirect3DTexture(void);
void makeWideColors(void);
void releaseScreen(void);
void releaseTextures3D(void);
int hasDirect3D(GUID *adapter);
int lockBack(void);
int unlockBack(void);
int lockSurface(IDirectDrawSurface *surface, DDSURFACEDESC *description);
int unlockSurface(IDirectDrawSurface *surface);
BOOL CALLBACK chooseAdapter(GUID *id, char *description, char *name, void *context);
BOOL CALLBACK chooseDevice(GUID *id, char *description, char *name, D3DDEVICEDESC *hardware, D3DDEVICEDESC *software, void *context);
BOOL CALLBACK chooseTextureFormat(DDSURFACEDESC *format, void *context);
void endFrame3D(void);
int startDirect3D(void);
int makeDevice(void);
int makeTextures3D(void);
int setFirstStates(void);
void lockExecuteBuffer(void);
void copyTexels(void);
int drawFace3D(VERTEX *corners, int count, int flags);
int setScreenPalette(void);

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
        directDraw->RestoreDisplayMode();
        directDraw->SetCooperativeLevel(mainWindow, DDSCL_NORMAL);
        FREE(directDraw)
    }
}

int flipDirect3D(void)
{
    if (frontBuffer && !frameLocked)
        if (frontBuffer->Flip(0, DDFLIP_WAIT))
            error("Toggle failed: Could not flip");
    return 1;
}

/* The screen with one or two pictures behind it. Where Direct3D does not start, once more without it */
int startDirectDraw(void)
{
    DDSCAPS caps;
    DDBLTFX fill;
    int i, bits;

    for (;;) {
        if (useDirect3D)
            useZFlag = 0;
        else
            useZFlag = 1;
        for (i = 0; i < screenHeight3D; i++)
            ownRows[i] = rows[i];
        if (useDirect3D)
            bits = 16;
        else
            bits = 8;
        colorBits = bits;
        releaseScreen();
        if (directDraw->SetCooperativeLevel(mainWindow, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))
            return 0;
        if (directDraw->SetDisplayMode(screenWidth3D, screenHeight3D, bits))
            return 0;
        memset(&frontDescription, 0, sizeof frontDescription);
        frontDescription.dwSize = sizeof frontDescription;
        frontDescription.dwBackBufferCount = 1;
        frontDescription.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
        if (!useDirect3D)
            frontDescription.dwBackBufferCount = 2;
        frontDescription.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE | DDSCAPS_VIDEOMEMORY;
        if (directDraw->CreateSurface(&frontDescription, &frontBuffer, 0)) {
            frontDescription.dwBackBufferCount = 1;
            if (directDraw->CreateSurface(&frontDescription, &frontBuffer, 0)) {
                if (!useDirect3D) {
                    frontDescription.ddsCaps.dwCaps &= ~DDSCAPS_VIDEOMEMORY;
                    if (directDraw->CreateSurface(&frontDescription, &frontBuffer, 0)) {
                        directDraw->RestoreDisplayMode();
                        return 0;
                    }
                } else {
                    directDraw->RestoreDisplayMode();
                    return 0;
                }
            }
        }
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        if (frontBuffer->GetAttachedSurface(&caps, &backBuffer)) {
            directDraw->RestoreDisplayMode();
            return 0;
        }
        memset(&fill, 0, sizeof fill);
        fill.dwSize = sizeof fill;
        frontBuffer->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
        backBuffer->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
        setScreenPalette();
        if (!useDirect3D)
            break;
        if (!textureSize)
            textureSize = 32;
        if (textureSize == 32)
            textureWrap = 0x1fffff;
        else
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
        error("Cannot unlock back buffer");
    releaseScreen();
    directDraw->RestoreDisplayMode();
    directDraw->SetCooperativeLevel(mainWindow, DDSCL_NORMAL);
    colorBits = 8;
    direct3DActive = 0;
    while (ShowCursor(1) < 1)
        ;
}

int lockBackBuffer(void)
{
    if (!lockBack())
        error("Cannot lock back buffer");
    if (useDirect3D)
 colorBits = 16;
 else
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
        error("Cannot unlock back buffer");
    colorBits = 8;
}

/* If there is no Direct3D, the object is let go; if there is, it is forgotten */
int hasDirect3D(GUID *adapter)
{
    IDirectDraw *adapterDraw;
    DDCAPS hardware, software;

    if (!DirectDrawCreate(adapter, &adapterDraw, 0)) {
        memset(&hardware, 0, sizeof hardware);
        hardware.dwSize = sizeof hardware;
        memset(&software, 0, sizeof software);
        software.dwSize = sizeof software;
        if (!adapterDraw->GetCaps(&hardware, &software) && (hardware.dwCaps & DDCAPS_3D))
            return 1;
    }
    if (adapterDraw)
        adapterDraw->Release();
    return 0;
}

void releaseScreen(void)
{
    releaseTextures3D();
    if (commandBuffer) {
        commandBuffer->Unlock();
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
    line = (unsigned char *)frontDescription.lpSurface;
    for (i = 0; i < screenHeight3D; i++) {
        rows[i] = line;
        line += frontDescription.lPitch;
    }
    backBufferLocked = 1;
    return 1;
}

int lockSurface(IDirectDrawSurface *surface, DDSURFACEDESC *description)
{
    HRESULT result;

    memset(description, 0, sizeof *description);
    description->dwSize = sizeof *description;
    result = surface->Lock(0, description, DDLOCK_WAIT, 0);
    return result == 0;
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

int unlockSurface(IDirectDrawSurface *surface)
{
    HRESULT result;

    result = surface->Unlock(0);
    return result == DDERR_NOTLOCKED || result == 0;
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
BOOL CALLBACK chooseAdapter(GUID *id, char *description, char *name, void *context)
{
    int length;

    if (id) {
        if (hasDirect3D(id)) {
            *(GUID *)context = *id;
            length = lstrlen(description);
            length += lstrlen(name) + 1;
            memcpy(adapterDescription, description, lstrlen(description) + 1);
            memcpy(adapterName, name, lstrlen(name) + 1);
            return 0;
        }
    } else {
        length = lstrlen(description);
        length += lstrlen(name) + 1;
        memcpy(adapterDescription, description, lstrlen(description) + 1);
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
    if (device->CreateExecuteBuffer(&description, &commandBuffer, 0))
        return 0;
    lockExecuteBuffer();
    direct3DActive = 1;
    return 1;
}

/* An empty list: the command for the corners, whose number is not known yet, and the states that each list starts from */
void lockExecuteBuffer(void)
{
    D3DEXECUTEBUFFERDESC description;
    char *command, *base;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    if (commandBuffer->Lock(&description))
        error("Cannot lock execute buffer");
    base = (char *)description.lpData;
    cornerData = base;
    command = base + commandStart;
    firstCommand = command;
    memset(base, 0, commandBytes);
    nextCorner = (D3DTLVERTEX *)base;
    COMMAND(command, D3DOP_PROCESSVERTICES, sizeof(D3DPROCESSVERTICES), 1);
    cornerCommand = (D3DPROCESSVERTICES *)command;
    cornerCommand->dwFlags = D3DPROCESSVERTICES_COPY;
    cornerCommand->wStart = 0;
    cornerCommand->wDest = 0;
    cornerCommand->dwCount = 0;
    cornerCommand->dwReserved = 0;
    command += sizeof(D3DPROCESSVERTICES);
    cornersUsed = 0;
    maskOn = 0;
    fogOn = 0;
    flatOn = 0;
    textureOn = 0;
    lastTexture = -1;
    COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 5);
    STATE(command, D3DRENDERSTATE_BLENDENABLE, 0);
    STATE(command, D3DRENDERSTATE_FOGENABLE, 0);
    STATE(command, D3DRENDERSTATE_SHADEMODE, 2);
    STATE(command, D3DRENDERSTATE_MONOENABLE, 0);
    STATE(command, D3DRENDERSTATE_TEXTUREHANDLE, 0);
    nextCommand = command;
    newTriangles = 1;
}

int checkDirect3DFeatures(void)
{
    int found;

    if (directDraw->QueryInterface(&IID_IDirect3D, (void **)&direct3D))
        return 0;
    found = 0;
    missingFeatures = 0;
    if (direct3D->EnumDevices(chooseDevice, &found))
        return 0;
    if (!found) {
        if (missingFeatures) {
            lstrcpy(adapterMessage, adapterDescription);
            lstrcat(adapterMessage, "\n\nYour 3D adapter does not support these\n");
            lstrcat(adapterMessage, "required Direct3D features:\n\n");
            if (missingFeatures & NO_CULLING)
                lstrcat(adapterMessage, "    -  Disable triangle culling\n");
            if (missingFeatures & NO_VERTEX_FOG)
                lstrcat(adapterMessage, "    -  Vertex fog\n");
            if (missingFeatures & NO_FLAT)
                lstrcat(adapterMessage, "    -  Flat shading model\n");
            if (missingFeatures & NO_GOURAUD)
                lstrcat(adapterMessage, "    -  Gouraud shading model\n");
            if (missingFeatures & NO_FLAT_FOG)
                lstrcat(adapterMessage, "    -  Flat shaded fog\n");
            if (missingFeatures & NO_GOURAUD_FOG)
                lstrcat(adapterMessage, "    -  Gouraud shaded fog\n");
            if (missingFeatures & NO_PERSPECTIVE)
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
BOOL CALLBACK chooseDevice(GUID *id, char *description, char *name, D3DDEVICEDESC *hardware, D3DDEVICEDESC *software, void *context)
{
    int *found = (int *)context;

    if (!softwareDevice) {
        if (hardware->dcmColorModel) {
            missingFeatures |= hardware->dpcTriCaps.dwMiscCaps & 16 ? 0 : NO_CULLING;
            noFog = 0;
            if (!(hardware->dpcTriCaps.dwRasterCaps & 128))
                noFog = 1;
            if (!(hardware->dpcTriCaps.dwShadeCaps & 0x40000))
                noFog = 1;
            if (!(hardware->dpcTriCaps.dwShadeCaps & 0x80000))
                noFog = 1;
            missingFeatures |= hardware->dpcTriCaps.dwShadeCaps & 2 ? 0 : NO_FLAT;
            missingFeatures |= hardware->dpcTriCaps.dwShadeCaps & 8 ? 0 : NO_GOURAUD;
            missingFeatures |= hardware->dpcTriCaps.dwTextureCaps & 1 ? 0 : NO_PERSPECTIVE;
            if (!missingFeatures)
                *found = 1;
        }
    } else if (software->dcmColorModel == 2)
        *found = 1;
    if (*found) {
        deviceId = *id;
        if (softwareDevice)
            deviceDescription = *software;
        else
            deviceDescription = *hardware;
        ditherFlag &= deviceDescription.dpcTriCaps.dwRasterCaps & 1;
        return 0;
    }
    return 1;
}

int makeDevice(void)
{
    D3DVIEWPORT view;
    int found;

    if (backBuffer->QueryInterface(&deviceId, (void **)&device))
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
        commandStart = deviceDescription.dwMaxBufferSize - COMMAND_BYTES;
        maxCorners = (DWORD)commandStart / VERTEX_BYTES;
    }
    found = 0;
    if (device->EnumTextureFormats(chooseTextureFormat, &found))
        return 0;
    if (!found)
        return 0;
    if (direct3D->CreateViewport(&viewport, 0))
        return 0;
    if (device->AddViewport(viewport))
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
    if (viewport->SetViewport(&view))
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
    int *found = (int *)context;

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
    if (directDraw->CreateSurface(&description, &loadSurface, 0))
        return 0;
    if (loadSurface->QueryInterface(&IID_IDirect3DTexture, (void **)&loadTexture3D))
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
        if (directDraw->CreateSurface(&description, &textureSurfaces[i], 0)) {
            if (i < FEWEST_TEXTURES)
                return 0;
            break;
        }
        if (textureSurfaces[i]->QueryInterface(&IID_IDirect3DTexture, (void **)&textures3D[i])) {
            if (i < FEWEST_TEXTURES)
                return 0;
            break;
        }
        if (textures3D[i]->GetHandle(device, &textureHandles[i])) {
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
    IDirect3DExecuteBuffer *buffer;
    D3DEXECUTEDATA data;
    D3DEXECUTEBUFFERDESC description;
    char *command, *start;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    description.dwFlags = D3DDEB_BUFSIZE;
    description.dwBufferSize = 240;
    if (device->CreateExecuteBuffer(&description, &buffer, 0))
        return 0;
    if (buffer->Lock(&description))
        return 0;
    memset(description.lpData, 0, 240);
    start = (char *)description.lpData;
    command = start;
    COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 29);
    STATE(command, D3DRENDERSTATE_TEXTUREHANDLE, 0);
    STATE(command, D3DRENDERSTATE_ANTIALIAS, 0);
    STATE(command, D3DRENDERSTATE_TEXTUREADDRESS, 3);
    STATE(command, D3DRENDERSTATE_TEXTUREPERSPECTIVE, 1);
    STATE(command, D3DRENDERSTATE_WRAPU, 0);
    STATE(command, D3DRENDERSTATE_WRAPV, 0);
    STATE(command, D3DRENDERSTATE_ZENABLE, 0);
    STATE(command, D3DRENDERSTATE_FILLMODE, 3);
    STATE(command, D3DRENDERSTATE_SHADEMODE, 2);
    STATE(command, D3DRENDERSTATE_MONOENABLE, 0);
    STATE(command, D3DRENDERSTATE_ZWRITEENABLE, 0);
    STATE(command, D3DRENDERSTATE_ALPHATESTENABLE, 0);
    STATE(command, D3DRENDERSTATE_LASTPIXEL, 0);
    STATE(command, D3DRENDERSTATE_TEXTUREMAG, filterFlag ? 2 : 1);
    STATE(command, D3DRENDERSTATE_TEXTUREMIN, filterFlag ? 2 : 1);
    STATE(command, D3DRENDERSTATE_SRCBLEND, 2);
    STATE(command, D3DRENDERSTATE_DESTBLEND, 6);
    STATE(command, D3DRENDERSTATE_TEXTUREMAPBLEND, 4);
    STATE(command, D3DRENDERSTATE_CULLMODE, 1);
    STATE(command, D3DRENDERSTATE_DITHERENABLE, ditherFlag);
    STATE(command, D3DRENDERSTATE_BLENDENABLE, 0);
    STATE(command, D3DRENDERSTATE_FOGENABLE, 0);
    STATE(command, D3DRENDERSTATE_FOGCOLOR, (fogRed << 16) | (fogGreen << 8) | fogBlue);
    STATE(command, D3DRENDERSTATE_FOGTABLEMODE, 0);
    STATE(command, D3DRENDERSTATE_SPECULARENABLE, 0);
    STATE(command, D3DRENDERSTATE_ZVISIBLE, 0);
    STATE(command, D3DRENDERSTATE_SUBPIXEL, 1);
    STATE(command, D3DRENDERSTATE_STIPPLEDALPHA, 0);
    STATE(command, D3DRENDERSTATE_STIPPLEENABLE, 0);
    COMMAND(command, D3DOP_EXIT, 0, 0);
    if (buffer->Unlock())
        return 0;
    memset(&data, 0, sizeof data);
    data.dwSize = sizeof data;
    data.dwInstructionOffset = 0;
    data.dwInstructionLength = command - start;
    buffer->SetExecuteData(&data);
    if (device->BeginScene())
        return 0;
    if (device->Execute(buffer, viewport, D3DEXECUTE_UNCLIPPED))
        return 0;
    if (device->EndScene())
        return 0;
    buffer->Release();
    return 1;
}

void executeFaces(void)
{
    if (!unlockBack())
        error("Cannot unlock back buffer");
    if (commandBuffer->Unlock())
        error("Cannot unlock execute buffer");
    cornerCommand->dwCount = cornersUsed;
    memset(&executeData, 0, sizeof executeData);
    executeData.dwSize = sizeof executeData;
    executeData.dwVertexCount = cornersUsed;
    executeData.dwInstructionOffset = firstCommand - cornerData;
    executeData.dwInstructionLength = nextCommand - firstCommand;
    if (commandBuffer->SetExecuteData(&executeData))
        error("Cannot set execute data");
    if (device->BeginScene())
        error("Bad begin scene");
    if (device->Execute(commandBuffer, viewport, D3DEXECUTE_UNCLIPPED))
        error("Bad execute");
    if (device->EndScene())
        error("Bad end scene");
    if (frameLocked && !lockBack())
        error("Cannot lock back buffer");
    lockExecuteBuffer();
}

/* A command of a model that names a texture. Behind the name it keeps where the texture was last time */
typedef struct { int command, number; char name[14]; unsigned short place; } TEXTURECOMMAND;

int useTexture3D(TEXTURECOMMAND *command)
{
    int i;

    if (!direct3DActive)
        return 1;
    newTriangles = 1;
    if (textureCount3D > command->place && !strcmp(textureNames3D[command->place], command->name)) {
        texture3D = command->place;
        return 1;
    }
    for (i = 0; i < textureCount3D; i++)
        if (!strcmp(textureNames3D[i], command->name)) {
            command->place = i;
            texture3D = i;
            return 1;
        }
    command->place = nextTexture3D;
    texture3D = nextTexture3D;
    strcpy(textureNames3D[nextTexture3D], command->name);
    nextTexture3D++;
    if (nextTexture3D >= textureCount3D)
        nextTexture3D = 0;
    return loadDirect3DTexture();
}

int loadDirect3DTexture(void)
{
    IDirectDrawSurface *surface;
    unsigned short *to;
    int x;
    unsigned short color;
    int y;
    DDSURFACEDESC description;
    int entry;

    if (loadDirectly)
        surface = textureSurfaces[texture3D];
    else
        surface = loadSurface;
    copyTexels();
    if (!lockSurface(surface, &description))
        error("Texture load failed: Could not lock texture buffer");
    to = (unsigned short *)description.lpSurface;
    if (alphaTextures) {
        for (y = 0; y < textureSize; y++)
            for (x = 0; x < textureSize; x++) {
                entry = texels[y][x];
                if (entry) {
                    color = (unsigned)currentPalette[entry][2] / blueStep << blueShift;
                    color |= (unsigned)currentPalette[entry][1] / greenStep << greenShift;
                    color |= (unsigned)currentPalette[entry][0] / redStep << redShift;
                    color |= alphaBits;
                    *to = color;
                } else
                    *to = 0;
                to++;
            }
    } else
        for (y = 0; y < textureSize; y++)
            for (x = 0; x < textureSize; x++) {
                entry = texels[y][x];
                color = (unsigned)currentPalette[entry][1] / greenStep << greenShift;
                color |= (unsigned)currentPalette[entry][0] / redStep << redShift;
                color |= (unsigned)currentPalette[entry][2] / blueStep << blueShift;
                *to++ = color;
            }
    if (!unlockSurface(surface))
        error("Texture load failed: Texture buffer unlock failed");
    if (!alphaTextures) {
        DDCOLORKEY key;

        key.dwColorSpaceLowValue = -1;
        key.dwColorSpaceHighValue = -1;
        if (textureSurfaces[texture3D]->SetColorKey(DDCKEY_SRCBLT, &key))
            return 0;
    }
    if (!loadDirectly) {
        if (frameLocked && !unlockBack())
            error("Texture load failed: Cannot unlock back buffer");
        if (textures3D[texture3D]->Load(loadTexture3D))
            error("Texture load failed: Load failed");
        if (frameLocked && !lockBack())
            error("Texture load failed: Cannot lock back buffer");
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
int reloadTexture3D(TEXTURECOMMAND *command)
{
    int i, found;

    if (!direct3DActive)
        return 1;
    found = 0;
    if (textureCount3D > command->place && !strcmp(textureNames3D[command->place], command->name)) {
        texture3D = command->place;
        found = 1;
    }
    if (!found)
        for (i = 0; i < textureCount3D; i++)
            if (!strcmp(textureNames3D[i], command->name)) {
                texture3D = i;
                command->place = i;
                found = 1;
            }
    if (!found) {
        command->place = nextTexture3D;
        texture3D = nextTexture3D;
        strcpy(textureNames3D[nextTexture3D], command->name);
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
int drawFace3D(VERTEX *corners, int count, int flags)
{
    D3DTLVERTEX *corner;
    D3DTRIANGLE *triangle;
    char *command;
    float farthest;
    int first, i, shaded, textured, fogged, light, shade, entry, coordinate;

    if (!direct3DActive)
        return 1;
    if ((DWORD)(count + cornersUsed) > (DWORD)maxCorners) {
        command = nextCommand;
        COMMAND(command, D3DOP_EXIT, 0, 0);
        nextCommand = command;
        executeFaces();
    }
    if (alphaTextures) {
        command = nextCommand;
        if (maskOn != (flags & FACE_MASK) >> 1) {
            maskOn = !maskOn;
            COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
            STATE(command, D3DRENDERSTATE_BLENDENABLE, maskOn);
            newTriangles = 1;
        }
    } else {
        if (flags & FACE_MASK) {
            DDCOLORKEY key;

            key.dwColorSpaceHighValue = key.dwColorSpaceLowValue = 0;
            if (textureSurfaces[texture3D]->SetColorKey(DDCKEY_SRCBLT, &key))
                return 0;
        }
        command = nextCommand;
    }
    fogged = 0;
    for (i = 0; i < count && !fogged; i++)
        fogged = corners[i].fog > 0;
    if (fogged != fogOn) {
        fogOn = !fogOn;
        COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
        STATE(command, D3DRENDERSTATE_FOGENABLE, fogged);
        newTriangles = 1;
    }
    shaded = flags & FACE_SHADED;
    if (!shaded != flatOn) {
        flatOn = !flatOn;
        COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 1);
        STATE(command, D3DRENDERSTATE_SHADEMODE, flatOn ? 1 : 2);
        newTriangles = 1;
    }
    textured = flags & FACE_TEXTURE;
    if (textured || textureOn) {
        textureOn = textured;
        if (!textured || texture3D != lastTexture) {
            COMMAND(command, D3DOP_STATERENDER, sizeof(D3DSTATE), 2);
            STATE(command, D3DRENDERSTATE_MONOENABLE, textured);
            STATE(command, D3DRENDERSTATE_TEXTUREHANDLE, textured ? textureHandles[texture3D] : 0);
            lastTexture = textured ? texture3D : -1;
            newTriangles = 1;
        }
    }
    if (newTriangles) {
        if (!((int)command & 7))
            COMMAND(command, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), 0);
        triangleCommand = (D3DINSTRUCTION *)command;
        COMMAND(command, D3DOP_TRIANGLE, sizeof(D3DTRIANGLE), 0);
        newTriangles = 0;
    }
    farthest = (float)corners[0].z;
    for (i = 1; i < count; i++) {
        float z = (float)corners[i].z;

        farthest = max(farthest, z);
    }
    nextCommand = command;
    light = ((faceLight - 256) ^ 0xff0) >> 4;
    first = cornersUsed;
    for (i = 0; i < count; i++) {
        corner = nextCorner;
        corner->sx = corners[i].sx * (1 / 65536.0);
        corner->sy = corners[i].sy * (1 / 65536.0);
        corner->rhw = farthest / corners[i].z;
        corner->specular = (255 - (corners[i].fog >> 8)) << 24;
        coordinate = corners[i].texture[0] & textureWrap;
        corner->tu = coordinate / (double)textureSize * (1 / 65536.0);
        coordinate = corners[i].texture[1] & textureWrap;
        corner->tv = coordinate / (double)textureSize * (1 / 65536.0);
        if (textured) {
            if (flags & FACE_MASK)
                shade = 255;
            else if (shaded) {
                shade = (corners[i].texture[2] - 4096) >> 8;
                if (shade > 255)
                    shade = 255;
            } else
                shade = light;
            corner->color = COLOR(shade, shade, shade, 255);
        } else {
            if (shaded)
                entry = ((corners[i].texture[0] & 0xff0000) >> 16) * 3;
            else
                entry = (penColor & 255) * 3;
            corner->color = COLOR(currentPalette[0][entry], currentPalette[0][entry + 1], currentPalette[0][entry + 2], 255);
        }
        nextCorner++;
        cornersUsed++;
        if (i >= 2) {
            triangle = (D3DTRIANGLE *)command;
            triangle->v1 = first;
            triangle->v2 = first + i - 1;
            triangle->v3 = first + i;
            triangle->wFlags = i == 2 ? count - 1 : 31;
            triangleCommand->wCount++;
            command += sizeof(D3DTRIANGLE);
        }
        nextCommand = command;
    }
    return 1;
}

int clearBack(void)
{
    if (!direct3DActive)
        return 1;
    if (frameLocked) {
        VERTEX corners[4];

        memset(corners, 0, sizeof corners);
        corners[0].sx = 0;
        corners[0].sy = 0;
        corners[1].sx = 640 << 16;
        corners[1].sy = 0;
        corners[2].sx = 640 << 16;
        corners[2].sy = 479 << 16;
        corners[3].sx = 0;
        corners[3].sy = 479 << 16;
        penColor = 0;
        drawFace3D(corners, 4, FACE_FILL);
    } else {
        DDBLTFX fill;

        memset(&fill, 0, sizeof fill);
        fill.dwSize = sizeof fill;
        backBuffer->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &fill);
    }
    return 1;
}

int fillBack(int color)
{
    VERTEX corners[4];

    if (!direct3DActive)
        return 1;
    memset(corners, 0, sizeof corners);
    corners[0].sx = viewLeft << 16;
    corners[0].sy = viewTop << 16;
    corners[1].sx = viewRight << 16;
    corners[1].sy = viewTop << 16;
    corners[2].sx = viewRight << 16;
    corners[2].sy = viewBottom << 16;
    corners[3].sx = viewLeft << 16;
    corners[3].sy = viewBottom << 16;
    penColor = color;
    drawFace3D(corners, 4, FACE_FILL);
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
    int i, entry;

    if (colorBits == 8) {
        dc = GetDC(0);
        if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) {
            GetSystemPaletteEntries(dc, 0, 256, colors);
            if (paletteMap[0])
                for (i = 0; i < 256; i++) {
                    entry = paletteMap[i];
                    colors[entry].peRed = brightened(currentPalette[i][0], brightRed);
                    colors[entry].peGreen = brightened(currentPalette[i][1], brightGreen);
                    colors[entry].peBlue = brightened(currentPalette[i][2], brightBlue);
                    colors[entry].peFlags = PC_RESERVED;
                }
            if (directDraw->CreatePalette(DDPCAPS_8BIT, colors, &screenPalette, 0))
                return 0;
            if (frontBuffer->SetPalette(screenPalette))
                return 0;
        }
        ReleaseDC(0, dc);
    } else
        makeWideColors();
    return 1;
}

/* The colours of the palette as the back buffer has them */
void makeWideColors(void)
{
    DDSURFACEDESC description;
    int i;
    DWORD mask, shift;
    int red, green, blue;

    memset(&description, 0, sizeof description);
    description.dwSize = sizeof description;
    if (!lockSurface(backBuffer, &description))
        error("Could not lock back buffer");
    if (!unlockSurface(backBuffer))
        error("Could not unlock back buffer");
    for (shift = 0, mask = description.ddpfPixelFormat.dwRBitMask; !(mask & 1); mask >>= 1)
        shift++;
    redShiftWide = shift;
    redStepWide = 255 / (description.ddpfPixelFormat.dwRBitMask >> redShiftWide);
    for (shift = 0, mask = description.ddpfPixelFormat.dwGBitMask; !(mask & 1); mask >>= 1)
        shift++;
    greenShiftWide = shift;
    greenStepWide = 255 / (description.ddpfPixelFormat.dwGBitMask >> greenShiftWide);
    for (shift = 0, mask = description.ddpfPixelFormat.dwBBitMask; !(mask & 1); mask >>= 1)
        shift++;
    blueShiftWide = shift;
    blueStepWide = 255 / (description.ddpfPixelFormat.dwBBitMask >> blueShiftWide);
    for (i = 0; i < 256; i++) {
        red = (unsigned)currentPalette[i][0] / redStepWide;
        green = (unsigned)currentPalette[i][1] / greenStepWide;
        blue = (unsigned)currentPalette[i][2] / blueStepWide;
        wideColors[i] = (green << greenShiftWide) | (red << redShiftWide) | (blue << blueShiftWide);
        wideColorsMapped[paletteMap[i]] = (green << greenShiftWide) | (red << redShiftWide) | (blue << blueShiftWide);
    }
}

/* Sets other colours, of six bits each. Under Windows 95 the first and the last also go to the VGA card itself */
int setScreenColors(unsigned char *from)
{
    PALETTEENTRY colors[256];
    HDC dc;
    int i, entry;
    unsigned char red, green, blue, *unused;

    if (colorBits == 8) {
        dc = GetDC(0);
        if (GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE) {
            GetSystemPaletteEntries(dc, 0, 256, colors);
            if (paletteMap[0]) {
                for (entry = 0; entry < 256; entry++) {
                    colors[entry].peRed = brightened(from[entry * 3 + 0] << 2, brightRed);
                    colors[entry].peGreen = brightened(from[entry * 3 + 1] << 2, brightGreen);
                    colors[entry].peBlue = brightened(from[entry * 3 + 2] << 2, brightBlue);
                    colors[entry].peFlags = PC_RESERVED;
                }
            }
            if (directDraw->CreatePalette(DDPCAPS_8BIT, colors, &screenPalette, 0))
                return 0;
            if (frontBuffer->SetPalette(screenPalette))
                return 0;
            if (windowsVersion != 0x350)
                for (i = 0; i < 256; i += 255) {
                    red = from[i * 3];
                    green = from[i * 3 + 1];
                    blue = from[i * 3 + 2];
                    __asm {
                        mov al, byte ptr i
                        mov dx, 0x3c8
                        out dx, al
                        mov al, red
                        mov dx, 0x3c9
                        out dx, al
                        mov dx, 0x3c7
                        in al, dx
                        mov al, green
                        mov dx, 0x3c9
                        out dx, al
                        mov dx, 0x3c7
                        in al, dx
                        mov al, blue
                        mov dx, 0x3c9
                        out dx, al
                        mov dx, 0x3c7
                        in al, dx
                    }
                }
        }
        ReleaseDC(0, dc);
    } else
        makeWideColors();
    return 1;
}

}
