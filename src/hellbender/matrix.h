/* matrix.c: the camera's matrix, its stack, and fixed-point (16.16) arithmetic. */

typedef struct { int x, y, z; } VEC;

typedef struct {
    int x, y, z;            /* seen from the camera */
    int texture[3];
    int sx, sy;             /* on the screen */
    int fog;
} VERTEX;

#ifdef __WATCOMC__
int fixMul(int a, int b);
#pragma aux fixMul = "imul edx" "shrd eax,edx,16" parm [edx] [eax] value [eax] modify [edx];

/* a * 65536 / b, for a's sign and a positive b */
int fixDiv(int a, int b);
#pragma aux fixDiv = "cdq" "mov ecx,edx" "xor eax,edx" "xor edx,edx" "div ebx" "cmp eax,7fffh" "jb small" "mov eax,7fffh" \
    "small: push eax" "xor eax,eax" "div ebx" "pop edx" "shrd eax,edx,16" "xor eax,ecx" parm [eax] [ebx] value [eax] modify [ecx edx];
int mulDiv(int a, int b, int c);
#pragma aux mulDiv = "imul edx" "idiv ebx" parm [eax] [edx] [ebx] value [eax] modify [edx];
#else                               /* the Windows games' own */
__inline int fixMul(int a, int b)
{
    __asm {
        mov eax, a
        mov edx, b
        imul edx
        shrd eax, edx, 16
    }
}
__inline int fixDiv(int a, int b)
{
    __asm {
        mov eax, a
        mov ebx, b
        cdq
        mov ecx, edx
        xor eax, edx
        xor edx, edx
        div ebx
        cmp eax, 7fffh
        jb small_
        mov eax, 7fffh
    small_:
        push eax
        xor eax, eax
        div ebx
        pop edx
        shrd eax, edx, 16
        xor eax, ecx
    }
}
__inline int mulDiv(int a, int b, int c)
{
    __asm {
        mov eax, a
        mov edx, b
        mov ebx, c
        imul edx
        idiv ebx
    }
}
#endif

void fatalError(char *format, ...);

extern int cosTable[257], sinTable[257];
extern int matrixDepth;
extern int m00, m01, m02, m10, m11, m12, m20, m21, m22;
extern int viewX, viewY, viewZ, viewA, viewB, viewC;
extern int s00[10], s01[10], s02[10], s10[10], s11[10], s12[10], s20[10], s21[10], s22[10];
extern int sViewX[10], sViewY[10], sViewZ[10], sViewA[10], sViewB[10], sViewC[10];
extern int viewShift, scaleX, scaleY, centerX, centerY;
extern VERTEX vertices[];

int fixSin(int angle);
int fixCos(int angle);
int fixSqrt(int n);
VEC viewPoint(VEC *p);

/* Written with inline assembly, and they change ebx */
#pragma aux clobbers "*" parm caller [] value [eax] modify [eax ebx ecx edx];
#pragma aux (clobbers) setVideoMode;
#pragma aux (clobbers) fillWindow;
#pragma aux (clobbers) textMode;
#pragma aux (clobbers) readTimer;
#pragma aux (clobbers) readKey;
#pragma aux (clobbers) clearFrame;
#pragma aux (clobbers) keyWaiting;
#pragma aux (clobbers) flipFrame;
#pragma aux (clobbers) setPalette;
