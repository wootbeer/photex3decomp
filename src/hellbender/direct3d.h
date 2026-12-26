/* The first version of Direct3D and DirectDraw as far as the game uses it, in our own words: the places of the functions
   and of the numbers come from the program, the names from Microsoft's documentation */
#include <objbase.h>

typedef struct { DWORD dwSize, dwFlags, dwFourCC, dwRGBBitCount, dwRBitMask, dwGBitMask, dwBBitMask, dwRGBAlphaBitMask; } DDPIXELFORMAT;
typedef struct { DWORD dwCaps; } DDSCAPS;
typedef struct {
    DWORD dwSize, dwFlags, dwHeight, dwWidth, lPitch, dwBackBufferCount, dwMipMapCount, dwAlphaBitDepth, dwReserved;
    void *lpSurface;
    DWORD colorKeys[8];
    DDPIXELFORMAT ddpfPixelFormat;
    DDSCAPS ddsCaps;
} DDSURFACEDESC;
typedef struct { DWORD dwColorSpaceLowValue, dwColorSpaceHighValue; } DDCOLORKEY;
typedef struct { DWORD dwSize, others[24]; } DDBLTFX;
typedef struct { DWORD dwSize, dwCaps, others[77]; } DDCAPS;

typedef struct { DWORD dwSize, dwMiscCaps, dwRasterCaps, others[4], dwShadeCaps, dwTextureCaps, others2[5]; } D3DPRIMCAPS;
typedef struct {
    DWORD dwSize, dwFlags, dcmColorModel, others[8];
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
    RS_TEXTUREHANDLE = 1, RS_ANTIALIAS, RS_TEXTUREADDRESS, RS_TEXTUREPERSPECTIVE, RS_WRAPU, RS_WRAPV, RS_ZENABLE, RS_FILLMODE,
    RS_SHADEMODE, RS_MONOENABLE = 11, RS_ZWRITEENABLE = 14, RS_ALPHATESTENABLE, RS_LASTPIXEL, RS_TEXTUREMAG, RS_TEXTUREMIN,
    RS_SRCBLEND, RS_DESTBLEND, RS_TEXTUREMAPBLEND, RS_CULLMODE, RS_DITHERENABLE = 26, RS_BLENDENABLE, RS_FOGENABLE,
    RS_SPECULARENABLE, RS_ZVISIBLE, RS_SUBPIXEL, RS_STIPPLEDALPHA = 33, RS_FOGCOLOR, RS_FOGTABLEMODE, RS_STIPPLEENABLE = 39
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

#define METHOD(name) HRESULT (WINAPI *name)
#define UNKNOWN METHOD(QueryInterface)(void *, const GUID *, void **); METHOD(AddRef)(void *); METHOD(Release)(void *)

typedef struct { struct {
    UNKNOWN;
    void *unused[2];
    METHOD(CreatePalette)(void *, DWORD, void *, void *, void *);
    METHOD(CreateSurface)(void *, DDSURFACEDESC *, void *, void *);
    void *unused2[4];
    METHOD(GetCaps)(void *, DDCAPS *, DDCAPS *);
    void *unused3[7];
    METHOD(RestoreDisplayMode)(void *);
    METHOD(SetCooperativeLevel)(void *, HWND, DWORD);
    METHOD(SetDisplayMode)(void *, DWORD, DWORD, DWORD);
} *lpVtbl; } DIRECTDRAW;

typedef struct { struct {
    UNKNOWN;
    void *unused[2];
    METHOD(Blt)(void *, RECT *, void *, RECT *, DWORD, DDBLTFX *);
    void *unused2[5];
    METHOD(Flip)(void *, void *, DWORD);
    METHOD(GetAttachedSurface)(void *, DDSCAPS *, void *);
    void *unused3[12];
    METHOD(Lock)(void *, RECT *, DDSURFACEDESC *, DWORD, HANDLE);
    void *unused4[3];
    METHOD(SetColorKey)(void *, DWORD, DDCOLORKEY *);
    void *unused5;
    METHOD(SetPalette)(void *, void *);
    METHOD(Unlock)(void *, void *);
} *lpVtbl; } SURFACE;

typedef BOOL (CALLBACK *DEVICECALLBACK)(GUID *id, char *text, char *name, D3DDEVICEDESC *hard, D3DDEVICEDESC *soft, void *context);
typedef BOOL (CALLBACK *FORMATCALLBACK)(DDSURFACEDESC *format, void *context);
typedef BOOL (CALLBACK *DRAWCALLBACK)(GUID *id, char *text, char *name, void *context);

typedef struct { struct {
    UNKNOWN;
    void *unused;
    METHOD(EnumDevices)(void *, DEVICECALLBACK, void *);
    void *unused2[2];
    METHOD(CreateViewport)(void *, void *, void *);
} *lpVtbl; } DIRECT3D;

typedef struct { struct {
    UNKNOWN;
    void *unused[3];
    METHOD(CreateExecuteBuffer)(void *, D3DEXECUTEBUFFERDESC *, void *, void *);
    void *unused2;
    METHOD(Execute)(void *, void *, void *, DWORD);
    METHOD(AddViewport)(void *, void *);
    void *unused3[4];
    METHOD(EnumTextureFormats)(void *, FORMATCALLBACK, void *);
    void *unused4[4];
    METHOD(BeginScene)(void *);
    METHOD(EndScene)(void *);
} *lpVtbl; } DEVICE;

typedef struct { struct {
    UNKNOWN;
    void *unused;
    METHOD(Lock)(void *, D3DEXECUTEBUFFERDESC *);
    METHOD(Unlock)(void *);
    METHOD(SetExecuteData)(void *, D3DEXECUTEDATA *);
} *lpVtbl; } EXECUTEBUFFER;

typedef struct { struct {
    UNKNOWN;
    void *unused[2];
    METHOD(SetViewport)(void *, D3DVIEWPORT *);
} *lpVtbl; } VIEWPORT;

typedef struct { struct {
    UNKNOWN;
    void *unused;
    METHOD(GetHandle)(void *, void *, DWORD *);
    void *unused2;
    METHOD(Load)(void *, void *);
} *lpVtbl; } TEXTURE3D;

typedef struct { struct { UNKNOWN; } *lpVtbl; } ANYOBJECT;

HRESULT WINAPI DirectDrawCreate(GUID *id, DIRECTDRAW **draw, void *outer);
HRESULT WINAPI DirectDrawEnumerateA(DRAWCALLBACK call, void *context);
