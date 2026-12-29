/* The first version of Direct3D and DirectDraw as far as the game uses it, in our own words: the places of the functions
   and of the numbers come from the program, the names from Microsoft's documentation */
#include <objbase.h>

typedef struct { DWORD dwSize, dwFlags, dwFourCC, dwRGBBitCount, dwRBitMask, dwGBitMask, dwBBitMask, dwRGBAlphaBitMask; } DDPIXELFORMAT;
typedef struct { DWORD dwCaps; } DDSCAPS;
typedef struct {
    DWORD dwSize, dwFlags, dwHeight, dwWidth, lPitch, dwBackBufferCount, dwMipMapCount, dwAlphaBitDepth, dwReserved;
    void *lpSurface;
    DWORD ddckCKDestOverlay[2], ddckCKDestBlt[2], ddckCKSrcOverlay[2], ddckCKSrcBlt[2];
    DDPIXELFORMAT ddpfPixelFormat;
    DDSCAPS ddsCaps;
} DDSURFACEDESC;
typedef struct { DWORD dwColorSpaceLowValue, dwColorSpaceHighValue; } DDCOLORKEY;
typedef struct { DWORD dwSize, others[24]; } DDBLTFX;
typedef struct { DWORD dwSize, dwCaps, others[77]; } DDCAPS;

typedef struct {
    DWORD dwSize, dwMiscCaps, dwRasterCaps, dwZCmpCaps, dwSrcBlendCaps, dwDestBlendCaps, dwAlphaCmpCaps, dwShadeCaps, dwTextureCaps,
        dwTextureFilterCaps, dwTextureBlendCaps, dwTextureAddressCaps, dwStippleWidth, dwStippleHeight;
} D3DPRIMCAPS;
typedef struct {
    DWORD dwSize, dwFlags, dcmColorModel, dwDevCaps, dtcTransformCaps[2], bClipping, dlcLightingCaps[4];
    D3DPRIMCAPS dpcLineCaps, dpcTriCaps;
    DWORD dwDeviceRenderBitDepth, dwDeviceZBufferBitDepth, dwMaxBufferSize, dwMaxVertexCount;
} D3DDEVICEDESC;
typedef struct { DWORD dwSize, dwFlags, dwCaps, dwBufferSize; void *lpData; } D3DEXECUTEBUFFERDESC;
typedef struct { DWORD dwFlags, dwStatus; RECT drExtent; } D3DSTATUS;
typedef struct {
    DWORD dwSize, dwVertexOffset, dwVertexCount, dwInstructionOffset, dwInstructionLength, dwHVertexOffset;
    D3DSTATUS dsStatus;
} D3DEXECUTEDATA;
typedef struct { DWORD dwSize, dwX, dwY, dwWidth, dwHeight; float dvScaleX, dvScaleY, dvMaxX, dvMaxY, dvMinZ, dvMaxZ; } D3DVIEWPORT;
typedef struct { BYTE bOpcode, bSize; WORD wCount; } D3DINSTRUCTION;
typedef struct { DWORD type, value; } D3DSTATE;
typedef struct { WORD v1, v2, v3, wFlags; } D3DTRIANGLE;
typedef struct { DWORD dwFlags; WORD wStart, wDest; DWORD dwCount, dwReserved; } D3DPROCESSVERTICES;
typedef struct { float sx, sy, sz, rhw; DWORD color, specular; float tu, tv; } D3DTLVERTEX;

enum { D3DOP_TRIANGLE = 3, D3DOP_STATERENDER = 8, D3DOP_PROCESSVERTICES = 9, D3DOP_EXIT = 11 };
enum {
    D3DRENDERSTATE_TEXTUREHANDLE = 1, D3DRENDERSTATE_ANTIALIAS, D3DRENDERSTATE_TEXTUREADDRESS,
    D3DRENDERSTATE_TEXTUREPERSPECTIVE, D3DRENDERSTATE_WRAPU, D3DRENDERSTATE_WRAPV, D3DRENDERSTATE_ZENABLE,
    D3DRENDERSTATE_FILLMODE, D3DRENDERSTATE_SHADEMODE, D3DRENDERSTATE_MONOENABLE = 11, D3DRENDERSTATE_ZWRITEENABLE = 14,
    D3DRENDERSTATE_ALPHATESTENABLE, D3DRENDERSTATE_LASTPIXEL, D3DRENDERSTATE_TEXTUREMAG, D3DRENDERSTATE_TEXTUREMIN,
    D3DRENDERSTATE_SRCBLEND, D3DRENDERSTATE_DESTBLEND, D3DRENDERSTATE_TEXTUREMAPBLEND, D3DRENDERSTATE_CULLMODE,
    D3DRENDERSTATE_DITHERENABLE = 26, D3DRENDERSTATE_BLENDENABLE, D3DRENDERSTATE_FOGENABLE, D3DRENDERSTATE_SPECULARENABLE,
    D3DRENDERSTATE_ZVISIBLE, D3DRENDERSTATE_SUBPIXEL, D3DRENDERSTATE_STIPPLEDALPHA = 33, D3DRENDERSTATE_FOGCOLOR,
    D3DRENDERSTATE_FOGTABLEMODE, D3DRENDERSTATE_STIPPLEENABLE = 39
};
enum {
    DDSCL_FULLSCREEN = 1, DDSCL_NORMAL = 8, DDSCL_EXCLUSIVE = 16,
    DDSD_CAPS = 1, DDSD_HEIGHT = 2, DDSD_WIDTH = 4, DDSD_BACKBUFFERCOUNT = 32, DDSD_PIXELFORMAT = 0x1000,
    DDSCAPS_BACKBUFFER = 4, DDSCAPS_COMPLEX = 8, DDSCAPS_FLIP = 16, DDSCAPS_PRIMARYSURFACE = 0x200, DDSCAPS_SYSTEMMEMORY = 0x800,
    DDSCAPS_TEXTURE = 0x1000, DDSCAPS_3DDEVICE = 0x2000, DDSCAPS_VIDEOMEMORY = 0x4000, DDSCAPS_ALLOCONLOAD = 0x4000000,
    DDBLT_COLORFILL = 0x400, DDBLT_WAIT = 0x1000000, DDLOCK_WAIT = 1, DDFLIP_WAIT = 1, DDCAPS_3D = 1, DDPCAPS_8BIT = 4,
    DDCKEY_SRCBLT = 8, D3DDEB_BUFSIZE = 1, D3DEXECUTE_UNCLIPPED = 2, D3DPROCESSVERTICES_COPY = 2
};
#define DDERR_NOTLOCKED 0x88760248

/* What each of the objects begins with */
#define UNKNOWN \
    virtual HRESULT WINAPI QueryInterface(const GUID *id, void **object) = 0; \
    virtual HRESULT WINAPI AddRef() = 0; \
    virtual HRESULT WINAPI Release() = 0;

struct IDirectDraw {
    UNKNOWN
    virtual void Compact() = 0, CreateClipper() = 0;
    virtual HRESULT WINAPI CreatePalette(DWORD, void *, void *, void *) = 0;
    virtual HRESULT WINAPI CreateSurface(DDSURFACEDESC *, void *, void *) = 0;
    virtual void DuplicateSurface() = 0, EnumDisplayModes() = 0, EnumSurfaces() = 0, FlipToGDISurface() = 0;
    virtual HRESULT WINAPI GetCaps(DDCAPS *, DDCAPS *) = 0;
    virtual void GetDisplayMode() = 0, GetFourCCCodes() = 0, GetGDISurface() = 0, GetMonitorFrequency() = 0, GetScanLine() = 0, GetVerticalBlankStatus() = 0, Initialize() = 0;
    virtual HRESULT WINAPI RestoreDisplayMode() = 0;
    virtual HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) = 0;
    virtual HRESULT WINAPI SetDisplayMode(DWORD, DWORD, DWORD) = 0;
};

struct IDirectDrawSurface {
    UNKNOWN
    virtual void AddAttachedSurface() = 0, AddOverlayDirtyRect() = 0;
    virtual HRESULT WINAPI Blt(RECT *, void *, RECT *, DWORD, DDBLTFX *) = 0;
    virtual void BltBatch() = 0, BltFast() = 0, DeleteAttachedSurface() = 0, EnumAttachedSurfaces() = 0, EnumOverlayZOrders() = 0;
    virtual HRESULT WINAPI Flip(void *, DWORD) = 0;
    virtual HRESULT WINAPI GetAttachedSurface(DDSCAPS *, void *) = 0;
    virtual void GetBltStatus() = 0, GetCaps() = 0, GetClipper() = 0, GetColorKey() = 0, GetDC() = 0, GetFlipStatus() = 0, GetOverlayPosition() = 0, GetPalette() = 0, GetPixelFormat() = 0, GetSurfaceDesc() = 0, Initialize() = 0, IsLost() = 0;
    virtual HRESULT WINAPI Lock(RECT *, DDSURFACEDESC *, DWORD, HANDLE) = 0;
    virtual void ReleaseDC() = 0, Restore() = 0, SetClipper() = 0;
    virtual HRESULT WINAPI SetColorKey(DWORD, DDCOLORKEY *) = 0;
    virtual void SetOverlayPosition() = 0;
    virtual HRESULT WINAPI SetPalette(void *) = 0;
    virtual HRESULT WINAPI Unlock(void *) = 0;
};

typedef BOOL (CALLBACK *LPD3DENUMDEVICESCALLBACK)(GUID *id, char *description, char *name, D3DDEVICEDESC *hardware, D3DDEVICEDESC *software, void *context);
typedef BOOL (CALLBACK *LPD3DENUMTEXTUREFORMATSCALLBACK)(DDSURFACEDESC *format, void *context);
typedef BOOL (CALLBACK *LPDDENUMCALLBACK)(GUID *id, char *description, char *name, void *context);

struct IDirect3D {
    UNKNOWN
    virtual void Initialize() = 0;
    virtual HRESULT WINAPI EnumDevices(LPD3DENUMDEVICESCALLBACK, void *) = 0;
    virtual void CreateLight() = 0, CreateMaterial() = 0;
    virtual HRESULT WINAPI CreateViewport(void *, void *) = 0;
};

struct IDirect3DDevice {
    UNKNOWN
    virtual void Initialize() = 0, GetCaps() = 0, SwapTextureHandles() = 0;
    virtual HRESULT WINAPI CreateExecuteBuffer(D3DEXECUTEBUFFERDESC *, void *, void *) = 0;
    virtual void GetStats() = 0;
    virtual HRESULT WINAPI Execute(void *, void *, DWORD) = 0;
    virtual HRESULT WINAPI AddViewport(void *) = 0;
    virtual void DeleteViewport() = 0, NextViewport() = 0, Pick() = 0, GetPickRecords() = 0;
    virtual HRESULT WINAPI EnumTextureFormats(LPD3DENUMTEXTUREFORMATSCALLBACK, void *) = 0;
    virtual void CreateMatrix() = 0, SetMatrix() = 0, GetMatrix() = 0, DeleteMatrix() = 0;
    virtual HRESULT WINAPI BeginScene() = 0;
    virtual HRESULT WINAPI EndScene() = 0;
};

struct IDirect3DExecuteBuffer {
    UNKNOWN
    virtual void Initialize() = 0;
    virtual HRESULT WINAPI Lock(D3DEXECUTEBUFFERDESC *) = 0;
    virtual HRESULT WINAPI Unlock() = 0;
    virtual HRESULT WINAPI SetExecuteData(D3DEXECUTEDATA *) = 0;
};

struct IDirect3DViewport {
    UNKNOWN
    virtual void Initialize() = 0, GetViewport() = 0;
    virtual HRESULT WINAPI SetViewport(D3DVIEWPORT *) = 0;
};

struct IDirect3DTexture {
    UNKNOWN
    virtual void Initialize() = 0;
    virtual HRESULT WINAPI GetHandle(void *, DWORD *) = 0;
    virtual void PaletteChanged() = 0;
    virtual HRESULT WINAPI Load(void *) = 0;
};

struct ANYOBJECT {
    UNKNOWN
};

extern "C" {
HRESULT WINAPI DirectDrawCreate(GUID *id, IDirectDraw **draw, void *outer);
HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACK callback, void *context);
}
