; 42fa0-4986d
        .386p
        .387

        extrn   depthBuffer:byte
        extrn   depthLines:byte
        extrn   faceLight:byte
        extrn   fogTableEnd:byte
        extrn   fogTableNear:byte
        extrn   frameBuffer:byte
        extrn   lightTable:byte
        extrn   lineFunction:byte
        extrn   mixedColors:byte
        extrn   penColor:byte
        extrn   rows:byte
        extrn   screenHeight:byte
        extrn   screenWidth:byte
        extrn   shadowPicture:byte
        extrn   texturePage:byte
        extrn   viewBottom:byte
        extrn   viewLeft:byte
        extrn   viewRight:byte
        extrn   viewTop:byte

_DATA   segment dword public use32 'DATA'
        public  pixelsLeft
pixelsLeft      dd      0
        public  spanU
spanU           dd      0
        public  spanV
spanV           dd      0
        public  spanScale
spanScale       dd      0
        public  nextU
nextU           dd      0
        public  nextV
nextV           dd      0
        public  nextScale
nextScale       dd      0
        public  endU
endU            dd      0
        public  endV
endV            dd      0
        public  endScale
endScale        dd      0
        public  stepU
stepU           dd      0
        public  stepV
stepV           dd      0
        public  stepScale
stepScale       dd      0
        public  spanTextureU
spanTextureU    dd      0
        public  spanTextureV
spanTextureV    dd      0
        public  nextTextureU
nextTextureU    dd      0
        public  nextTextureV
nextTextureV    dd      2 dup (0)
        public  leftDepth
leftDepth       dd      0
        public  textureStepU
textureStepU    dd      0
        public  textureStepV
textureStepV    dd      2 dup (0)
        public  spanFog
spanFog         dd      0
        public  nextFog
nextFog         dd      0
        public  fogStep
fogStep         dd      0
        public  spanStart
spanStart       dd      0
        public  depthStart
depthStart      dd      0
        public  spanPixels
spanPixels      dd      256 dup (0)
        public  maskStepU
maskStepU       dd      0
        public  maskStepV
maskStepV       dd      0
        public  depthStep
depthStep       dd      0
_DATA   ends
DGROUP  group   _DATA

_TEXT   segment para public use32 'CODE'
        assume  cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT

        public  clearFrame
clearFrame:
        push    esi
        push    edi
        cld
        push    ds
        pop     es
        mov     edi, dword ptr frameBuffer
        mov     eax, dword ptr screenWidth
        mov     ecx, dword ptr screenHeight
        mul     ecx
        shr     eax, 2
        mov     ecx, eax
        xor     eax, eax
        rep stosd
        pop     edi
        pop     esi
        ret

        public  clearDepthBuffer
clearDepthBuffer:
        push    esi
        push    edi
        cld
        push    ds
        pop     es
        xor     eax, eax
        mov     edi, dword ptr depthBuffer
        mov     eax, dword ptr screenWidth
        mov     ecx, dword ptr screenHeight
        mul     ecx
        mov     ecx, eax
        rep stosd
        pop     edi
        pop     esi
        ret

        public  fillWindow
fillWindow:
        push    ebp
        mov     ebp, esp
        push    esi
        push    edi
        cld
        push    ds
        pop     es
        mov     ecx, dword ptr viewRight
        mov     eax, dword ptr [ebp + 8]
        sub     ecx, dword ptr viewLeft
        mov     ebx, dword ptr viewTop
        inc     ecx
L43003:
        push    ebx
        push    ecx
        mov     edi, dword ptr rows[ebx*4]
        add     edi, dword ptr viewLeft
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L4302e
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4302e:
        rep stosb
        pop     ecx
        pop     ebx
        inc     ebx
        cmp     ebx, dword ptr viewBottom
        jbe     short L43003
        pop     edi
        pop     esi
        leave
        ret

        public  clearDepthRectangle
clearDepthRectangle:
        push    ebp
        mov     ebp, esp
        push    esi
        push    edi
        cld
        push    ds
        pop     es
        mov     ecx, dword ptr [ebp + 0ch]
        mov     ebx, dword ptr [ebp + 10h]
        sub     ecx, dword ptr [ebp + 8]
        mov     eax, 0
        inc     ecx
        mov     edx, dword ptr [ebp + 8]
        shl     edx, 2
L4305c:
        push    ecx
        mov     edi, dword ptr depthLines[ebx*4]
        add     edi, edx
        rep stosd
        pop     ecx
        inc     ebx
        cmp     ebx, dword ptr [ebp + 14h]
        jbe     short L4305c
        pop     edi
        pop     esi
        leave
        ret

        public  lineNothing
lineNothing:
        push    esi
        push    edi
        pop     edi
        pop     esi
        ret

        public  lineLit
lineLit:
        push    ebp
        mov     ebp, esp
        add     esp, -28h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4308e
        xchg    ecx, eax
        xchg    esi, edi
L4308e:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [esi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 1ch], eax
        mov     eax, dword ptr [esi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 20h], eax
        pop     ebx
        push    ebx
        mov     ebx, dword ptr [edi + 10h]
        mov     eax, dword ptr [edi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 24h], eax
        mov     eax, dword ptr [edi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 28h], eax
        pop     ebx
        mov     eax, dword ptr [ebp - 24h]
        mov     edx, dword ptr [ebp - 1ch]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr [ebp - 8], edx
        cdq
        idiv    ecx
        mov     dword ptr [ebp - 14h], eax
        mov     eax, dword ptr [ebp - 28h]
        mov     edx, dword ptr [ebp - 20h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr [ebp - 4], edx
        cdq
        idiv    ecx
        mov     dword ptr [ebp - 10h], eax
        dec     ecx
        mov     edi, ebx
        shl     ecx, 10h
        mov     esi, dword ptr [ebp - 14h]
        mov     edx, dword ptr [ebp - 4]
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr [ebp - 8]
        mov     ebp, dword ptr [ebp - 10h]
        mov     eax, dword ptr faceLight
        test    edi, 1
        je      short L43164
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        inc     edi
        sub     esi, 10000h
        js      near ptr L43319
L43164:
        sub     esi, 40000h
        js      near ptr L432cd
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L432cd
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L432cd
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      short L432cd
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        jmp     near ptr L43164
L432cd:
        add     esi, 40000h
        js      short L43319
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        sub     esi, 10000h
        mov     byte ptr [edi], al
        js      short L43319
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        sub     esi, 10000h
        mov     byte ptr [edi + 1], al
        js      short L43319
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L43319:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  linePerspective16
linePerspective16:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4332e
        xchg    ecx, eax
        xchg    esi, edi
L4332e:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        pop     edi
L433d0:
        sub     ecx, 10h
        js      near ptr L435e7
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        push    ecx
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        sub     esi, ecx
        sub     ebp, edx
        sar     ecx, 8
        sar     edx, 8
        sar     esi, 0ch
        sar     ebp, 0ch
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L433d0
L435e7:
        add     ecx, 10h
        je      near ptr L4384e
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     esi, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     ebp, eax
        dec     ecx
        mov     ebx, dword ptr texturePage
        shl     ecx, 10h
        and     esi, 0ffffh
        mov     edx, dword ptr spanTextureV
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     ecx, 8
        sar     edx, 8
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      short L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      short L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      short L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      short L4384e
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      short L4384e
L4384e:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  linePerspective32
linePerspective32:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L43862
        xchg    ecx, eax
        xchg    esi, edi
L43862:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        pop     edi
L43904:
        sub     ecx, 20h
        js      near ptr L43c4b
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        push    ecx
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        sub     esi, ecx
        sub     ebp, edx
        sar     ecx, 8
        sar     edx, 8
        sar     esi, 0dh
        sar     ebp, 0dh
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 10h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 11h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 12h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 13h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 14h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 15h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 16h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 17h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 18h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 19h], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ah], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1bh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ch], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1dh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1eh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1fh], al
        pop     ecx
        add     edi, 20h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L43904
L43c4b:
        add     ecx, 20h
        je      near ptr L440a2
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     esi, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     ebp, eax
        dec     ecx
        mov     ebx, dword ptr texturePage
        shl     ecx, 10h
        and     esi, 0ffffh
        mov     edx, dword ptr spanTextureV
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     ecx, 8
        sar     edx, 8
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 10h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 11h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 12h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 13h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 14h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 15h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 16h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 17h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 18h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 19h], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ah], al
        sub     esi, 10000h
        js      near ptr L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1bh], al
        sub     esi, 10000h
        js      short L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ch], al
        sub     esi, 10000h
        js      short L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1dh], al
        sub     esi, 10000h
        js      short L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1eh], al
        sub     esi, 10000h
        js      short L440a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1fh], al
        sub     esi, 10000h
        js      short L440a2
L440a2:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineMaskedPerspective
lineMaskedPerspective:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L440b6
        xchg    ecx, eax
        xchg    esi, edi
L440b6:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        pop     edi
L44158:
        sub     ecx, 10h
        js      near ptr L443af
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        push    ecx
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        sub     esi, ecx
        sub     ebp, edx
        sar     ecx, 8
        sar     edx, 8
        sar     esi, 0ch
        sar     ebp, 0ch
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44213
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L44213:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4422a
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4422a:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44241
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L44241:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44258
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L44258:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4426f
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
L4426f:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44286
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
L44286:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4429d
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
L4429d:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L442b4
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
L442b4:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L442cb
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
L442cb:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L442e2
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
L442e2:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L442f9
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
L442f9:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44310
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
L44310:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44327
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
L44327:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4433e
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
L4433e:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44355
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
L44355:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4436c
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
L4436c:
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L44158
L443af:
        add     ecx, 10h
        je      near ptr L44656
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     esi, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     ebp, eax
        dec     ecx
        mov     ebx, dword ptr texturePage
        shl     ecx, 10h
        and     esi, 0ffffh
        mov     edx, dword ptr spanTextureV
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     ecx, 8
        sar     edx, 8
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44451
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L44451:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44474
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L44474:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44497
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L44497:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L444ba
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L444ba:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L444dd
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
L444dd:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44500
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
L44500:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44523
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
L44523:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44546
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
L44546:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44569
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
L44569:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4458c
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
L4458c:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L445af
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
L445af:
        sub     esi, 10000h
        js      near ptr L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L445d2
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
L445d2:
        sub     esi, 10000h
        js      short L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L445f1
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
L445f1:
        sub     esi, 10000h
        js      short L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L44610
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
L44610:
        sub     esi, 10000h
        js      short L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4462f
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
L4462f:
        sub     esi, 10000h
        js      short L44656
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4464e
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
L4464e:
        sub     esi, 10000h
        js      short L44656
L44656:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineFog16
lineFog16:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4466a
        xchg    ecx, eax
        xchg    esi, edi
L4466a:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        cmp     eax, 0ffffh
        jbe     short L4471c
        mov     eax, 0ffffh
L4471c:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L44730
        mov     eax, 0fffh
L44730:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L4473b:
        sub     ecx, 10h
        js      near ptr L44a79
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        cmp     eax, 0ffffh
        jbe     short L447bd
        mov     eax, 0ffffh
L447bd:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L447d1
        mov     eax, 0fffh
L447d1:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0ch
        sar     ebx, 0ch
        sar     edx, 4
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4473b
L44a79:
        add     ecx, 10h
        je      near ptr L44df3
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        cmp     eax, 0ffffh
        jbe     short L44ac7
        mov     eax, 0ffffh
L44ac7:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L44adb
        mov     eax, 0fffh
L44adb:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        sub     esi, 10000h
        js      near ptr L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        sub     esi, 10000h
        js      short L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        sub     esi, 10000h
        js      short L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        sub     esi, 10000h
        js      short L44df3
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        sub     esi, 10000h
        js      short L44df3
L44df3:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineFog32
lineFog32:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L44e07
        xchg    ecx, eax
        xchg    esi, edi
L44e07:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        cmp     eax, 0ffffh
        jbe     short L44eb9
        mov     eax, 0ffffh
L44eb9:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L44ecd
        mov     eax, 0fffh
L44ecd:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L44ed8:
        sub     ecx, 20h
        js      near ptr L45406
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        cmp     eax, 0ffffh
        jbe     short L44f5a
        mov     eax, 0ffffh
L44f5a:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L44f6e
        mov     eax, 0fffh
L44f6e:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0dh
        sar     ebx, 0dh
        sar     edx, 5
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 10h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 11h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 12h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 13h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 14h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 15h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 16h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 17h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 18h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 19h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1fh], bl
        pop     ecx
        add     edi, 20h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L44ed8
L45406:
        add     ecx, 20h
        je      near ptr L45a30
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        cmp     eax, 0ffffh
        jbe     short L45454
        mov     eax, 0ffffh
L45454:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L45468
        mov     eax, 0fffh
L45468:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 10h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 11h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 12h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 13h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 14h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 15h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 16h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 17h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 18h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 19h], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ah], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1bh], bl
        sub     esi, 10000h
        js      near ptr L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ch], bl
        sub     esi, 10000h
        js      short L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1dh], bl
        sub     esi, 10000h
        js      short L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1eh], bl
        sub     esi, 10000h
        js      short L45a30
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1fh], bl
        sub     esi, 10000h
        js      short L45a30
L45a30:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineFogMasked
lineFogMasked:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L45a44
        xchg    ecx, eax
        xchg    esi, edi
L45a44:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        cmp     eax, 0ffffh
        jbe     short L45af6
        mov     eax, 0ffffh
L45af6:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L45b0a
        mov     eax, 0fffh
L45b0a:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L45b15:
        sub     ecx, 10h
        js      near ptr L45e93
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        cmp     eax, 0ffffh
        jbe     short L45b97
        mov     eax, 0ffffh
L45b97:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L45bab
        mov     eax, 0fffh
L45bab:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0ch
        sar     ebx, 0ch
        sar     edx, 4
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45c33
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
L45c33:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45c56
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
L45c56:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45c79
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
L45c79:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45c9c
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
L45c9c:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45cbf
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
L45cbf:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45ce2
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
L45ce2:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45d05
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
L45d05:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45d28
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
L45d28:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45d4b
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
L45d4b:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45d6e
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
L45d6e:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45d91
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
L45d91:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45db4
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
L45db4:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45dd7
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
L45dd7:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45dfa
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
L45dfa:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45e1d
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
L45e1d:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45e40
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
L45e40:
        add     ebp, dword ptr fogStep
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L45b15
L45e93:
        add     ecx, 10h
        je      near ptr L46251
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        cmp     eax, 0ffffh
        jbe     short L45ee1
        mov     eax, 0ffffh
L45ee1:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L45ef5
        mov     eax, 0fffh
L45ef5:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45f8a
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
L45f8a:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45fb9
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
L45fb9:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L45fe8
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
L45fe8:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46017
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
L46017:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46046
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
L46046:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46075
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
L46075:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L460a4
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
L460a4:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L460d3
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
L460d3:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46102
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
L46102:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46131
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
L46131:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46160
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
L46160:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4618f
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
L4618f:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L461be
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
L461be:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L461ed
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
L461ed:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46218
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
L46218:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L46251
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L46243
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
L46243:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L46251
L46251:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineFogFlat
lineFogFlat:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L46265
        xchg    ecx, eax
        xchg    esi, edi
L46265:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [esi + 18h]
        mov     dword ptr spanScale, ebx
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr [esi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        pop     ebx
        push    ebx
        mov     ebx, dword ptr [edi + 10h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr nextScale, ebx
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr [edi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        pop     ebx
        mov     eax, dword ptr nextTextureU
        mov     edx, dword ptr spanTextureU
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureU, edx
        cdq
        idiv    ecx
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        mov     edx, dword ptr spanTextureV
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureV, edx
        cdq
        idiv    ecx
        mov     dword ptr textureStepV, eax
        mov     edi, ebx
        xor     edx, edx
        mov     eax, dword ptr spanScale
        cmp     eax, 0ffffh
        jbe     short L4632c
        mov     eax, 0ffffh
L4632c:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L46341
        mov     eax, 0fffh
        inc     edx
L46341:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        mov     eax, dword ptr nextScale
        cmp     eax, 0ffffh
        jbe     short L4635c
        mov     eax, 0ffffh
L4635c:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L46371
        mov     eax, 0fffh
        inc     edx
L46371:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        cmp     edx, 2
        je      near ptr L4668b
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     edx, dword ptr spanTextureV
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        mov     ebp, dword ptr spanFog
        test    edi, 1
        je      short L463f4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], al
        inc     edi
        sub     esi, 10000h
        js      near ptr L46687
L463f4:
        sub     esi, 40000h
        js      near ptr L46621
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L46621
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L46621
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L46621
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], al
        add     edi, 4
        jmp     near ptr L463f4
L46621:
        add     esi, 40000h
        js      short L46687
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        mov     byte ptr [edi], al
        js      short L46687
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     al, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        mov     byte ptr [edi + 1], al
        js      short L46687
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        mov     al, byte ptr [ebx]
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L46687:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4668b:
        mov     eax, dword ptr fogTableEnd
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L466ac
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L466ac:
        rep stosb
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineSky16
lineSky16:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L466c2
        xchg    ecx, eax
        xchg    esi, edi
L466c2:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L46777
        mov     eax, 0fffffh
L46777:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L4678a:
        sub     ecx, 10h
        js      near ptr L46b1f
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L4680f
        mov     eax, 0fffffh
L4680f:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0ch
        sar     ebx, 0ch
        sar     edx, 4
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4678a
L46b1f:
        add     ecx, 10h
        je      near ptr L46ef4
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L46b70
        mov     eax, 0fffffh
L46b70:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        sub     esi, 10000h
        js      near ptr L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        sub     esi, 10000h
        js      short L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        sub     esi, 10000h
        js      short L46ef4
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        sub     esi, 10000h
        js      short L46ef4
L46ef4:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineSky8
lineSky8:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L46f08
        xchg    ecx, eax
        xchg    esi, edi
L46f08:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 3
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 3
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 3
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L46fbd
        mov     eax, 0fffffh
L46fbd:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L46fd0:
        sub     ecx, 8
        js      near ptr L4723d
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L47055
        mov     eax, 0fffffh
L47055:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0bh
        sar     ebx, 0bh
        sar     edx, 3
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        pop     ecx
        add     edi, 8
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L46fd0
L4723d:
        add     ecx, 8
        je      near ptr L4748a
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L4728e
        mov     eax, 0fffffh
L4728e:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        sub     esi, 10000h
        js      near ptr L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        sub     esi, 10000h
        js      near ptr L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        sub     esi, 10000h
        js      near ptr L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        sub     esi, 10000h
        js      near ptr L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        sub     esi, 10000h
        js      near ptr L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        sub     esi, 10000h
        js      short L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        sub     esi, 10000h
        js      short L4748a
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        sub     esi, 10000h
        js      short L4748a
L4748a:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineSky32
lineSky32:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4749e
        xchg    ecx, eax
        xchg    esi, edi
L4749e:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 5
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        mov     eax, dword ptr spanScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L47553
        mov     eax, 0fffffh
L47553:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        pop     edi
L47566:
        sub     ecx, 20h
        js      near ptr L47b4b
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L475eb
        mov     eax, 0fffffh
L475eb:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        mov     edx, dword ptr nextFog
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sub     edx, dword ptr spanFog
        sar     eax, 0dh
        sar     ebx, 0dh
        sar     edx, 5
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        mov     dword ptr fogStep, edx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 10h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 11h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 12h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 13h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 14h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 15h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 16h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 17h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 18h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 19h], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ah], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1bh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ch], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1dh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1eh], bl
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1fh], bl
        pop     ecx
        add     edi, 20h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     eax, dword ptr nextFog
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanFog, eax
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L47566
L47b4b:
        add     ecx, 20h
        je      near ptr L48230
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr endScale
        shl     eax, 2
        cmp     eax, 0fffffh
        jbe     short L47b9c
        mov     eax, 0fffffh
L47b9c:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepU, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     dword ptr textureStepV, eax
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        cdq
        idiv    ecx
        mov     dword ptr fogStep, eax
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     ebp, dword ptr spanFog
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     edx, 8
        sar     ecx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 2], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 3], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 4], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 5], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 6], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 7], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 8], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 9], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ah], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0bh], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0ch], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0dh], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0eh], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 0fh], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 10h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 11h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 12h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 13h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 14h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 15h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 16h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 17h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 18h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 19h], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ah], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1bh], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1ch], bl
        sub     esi, 10000h
        js      near ptr L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1dh], bl
        sub     esi, 10000h
        js      short L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1eh], bl
        sub     esi, 10000h
        js      short L48230
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        and     ebx, 0ffff3f3fh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     bl, byte ptr fogTableNear[eax]
        add     ebp, dword ptr fogStep
        mov     byte ptr [edi + 1fh], bl
        sub     esi, 10000h
        js      short L48230
L48230:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineMasked
lineMasked:
        push    ebp
        mov     ebp, esp
        add     esp, -28h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4824a
        xchg    ecx, eax
        xchg    esi, edi
L4824a:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [esi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 1ch], eax
        mov     eax, dword ptr [esi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 20h], eax
        pop     ebx
        push    ebx
        mov     ebx, dword ptr [edi + 10h]
        mov     eax, dword ptr [edi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 24h], eax
        mov     eax, dword ptr [edi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 28h], eax
        pop     ebx
        mov     eax, dword ptr [ebp - 24h]
        mov     edx, dword ptr [ebp - 1ch]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 8], edx
        cdq
        idiv    ecx
        shl     eax, 8
        mov     dword ptr [ebp - 14h], eax
        mov     eax, dword ptr [ebp - 28h]
        mov     edx, dword ptr [ebp - 20h]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 4], edx
        mov     dword ptr [ebp - 0ch], edx
        cdq
        idiv    ecx
        shl     eax, 8
        mov     dword ptr [ebp - 10h], eax
        mov     dword ptr [ebp - 18h], eax
        mov     edi, ebx
        mov     eax, ecx
        mov     ecx, dword ptr [ebp - 9]
        mov     edx, dword ptr [ebp - 5]
        mov     esi, dword ptr [ebp - 15h]
        mov     ebp, dword ptr [ebp - 11h]
        dec     eax
        mov     ebx, dword ptr texturePage
        shl     eax, 10h
        test    edi, 1
        je      short L4831b
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L4830f
        mov     byte ptr [edi], al
L4830f:
        inc     edi
        sub     eax, 10000h
        js      near ptr L484d4
L4831b:
        sub     eax, 40000h
        js      near ptr L48490
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48339
        mov     byte ptr [edi], al
L48339:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L4834d
        mov     byte ptr [edi + 1], al
L4834d:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48361
        mov     byte ptr [edi + 2], al
L48361:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48375
        mov     byte ptr [edi + 3], al
L48375:
        add     edi, 4
        sub     eax, 40000h
        js      near ptr L48490
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48396
        mov     byte ptr [edi], al
L48396:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L483aa
        mov     byte ptr [edi + 1], al
L483aa:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L483be
        mov     byte ptr [edi + 2], al
L483be:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L483d2
        mov     byte ptr [edi + 3], al
L483d2:
        add     edi, 4
        sub     eax, 40000h
        js      near ptr L48490
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L483f3
        mov     byte ptr [edi], al
L483f3:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48407
        mov     byte ptr [edi + 1], al
L48407:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L4841b
        mov     byte ptr [edi + 2], al
L4841b:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L4842f
        mov     byte ptr [edi + 3], al
L4842f:
        add     edi, 4
        sub     eax, 40000h
        js      short L48490
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L4844c
        mov     byte ptr [edi], al
L4844c:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48460
        mov     byte ptr [edi + 1], al
L48460:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48474
        mov     byte ptr [edi + 2], al
L48474:
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L48488
        mov     byte ptr [edi + 3], al
L48488:
        add     edi, 4
        jmp     near ptr L4831b
L48490:
        shr     eax, 8
        add     ah, 5
        jle     short L484d4
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L484ab
        mov     byte ptr [edi], al
L484ab:
        dec     ah
        jle     short L484d4
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        or      al, al
        je      short L484c3
        mov     byte ptr [edi + 1], al
L484c3:
        dec     ah
        jle     short L484d4
        mov     bl, dl
        mov     bh, cl
        mov     al, byte ptr [ebx]
        or      al, al
        je      short L484d4
        mov     byte ptr [edi + 2], al
L484d4:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineMixed
lineMixed:
        push    ebp
        mov     ebp, esp
        add     esp, -28h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L484ef
        xchg    ecx, eax
        xchg    esi, edi
L484ef:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [esi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 1ch], eax
        mov     eax, dword ptr [esi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 20h], eax
        pop     ebx
        push    ebx
        mov     ebx, dword ptr [edi + 10h]
        mov     eax, dword ptr [edi + 18h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 24h], eax
        mov     eax, dword ptr [edi + 20h]
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr [ebp - 28h], eax
        pop     ebx
        mov     eax, dword ptr [ebp - 24h]
        mov     edx, dword ptr [ebp - 1ch]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 8], edx
        cdq
        idiv    ecx
        shl     eax, 8
        mov     dword ptr [ebp - 14h], eax
        mov     eax, dword ptr [ebp - 28h]
        mov     edx, dword ptr [ebp - 20h]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 4], edx
        mov     dword ptr [ebp - 0ch], edx
        cdq
        idiv    ecx
        shl     eax, 8
        mov     dword ptr [ebp - 10h], eax
        mov     dword ptr [ebp - 18h], eax
        mov     edi, ebx
        mov     dword ptr pixelsLeft, ecx
        mov     ecx, dword ptr [ebp - 9]
        mov     edx, dword ptr [ebp - 5]
        mov     esi, dword ptr [ebp - 15h]
        mov     ebp, dword ptr [ebp - 11h]
        mov     ebx, dword ptr texturePage
        mov     eax, 0
        test    edi, 1
        je      short L485ca
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        inc     edi
        dec     dword ptr pixelsLeft
        jle     near ptr L487ee
L485ca:
        sub     dword ptr pixelsLeft, 4
        jl      near ptr L48793
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 1]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 2]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 3]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     dword ptr pixelsLeft, 4
        jl      near ptr L48793
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 1]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 2]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 3]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     dword ptr pixelsLeft, 4
        jl      near ptr L48793
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 1]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 2]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 3]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     dword ptr pixelsLeft, 4
        jl      short L48793
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 1]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 2]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 3]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 3], al
        add     edi, 4
        jmp     near ptr L485ca
L48793:
        add     dword ptr pixelsLeft, 4
        jle     short L487ee
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi], al
        dec     dword ptr pixelsLeft
        jle     short L487ee
        mov     bl, dl
        add     edx, ebp
        mov     bh, cl
        adc     ecx, esi
        mov     al, byte ptr [ebx]
        adc     edx, 0
        mov     ah, byte ptr [edi + 1]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 1], al
        dec     dword ptr pixelsLeft
        jle     short L487ee
        mov     bl, dl
        mov     bh, cl
        mov     al, byte ptr [ebx]
        mov     ah, byte ptr [edi + 2]
        mov     al, byte ptr mixedColors[eax]
        mov     byte ptr [edi + 2], al
L487ee:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineDepth
lineDepth:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L48803
        xchg    ecx, eax
        xchg    esi, edi
L48803:
        shr     eax, 10h
        shr     ecx, 10h
        sub     ecx, eax
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        inc     ecx
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     eax, dword ptr [edi + 10h]
        sub     eax, dword ptr [esi + 10h]
        cdq
        idiv    ecx
        mov     dword ptr depthStep, eax
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureU, edx
        cdq
        idiv    ecx
        mov     dword ptr maskStepU, eax
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureV, edx
        cdq
        idiv    ecx
        mov     dword ptr maskStepV, eax
        mov     eax, dword ptr [esi + 10h]
        mov     dword ptr spanStart, ebx
        mov     dword ptr pixelsLeft, ecx
        mov     dword ptr leftDepth, eax
        mov     dword ptr depthStart, ebp
        mov     eax, dword ptr pixelsLeft
        mov     ebx, dword ptr texturePage
        dec     eax
        mov     ecx, dword ptr nextTextureU
        shl     eax, 10h
        mov     edx, dword ptr nextTextureV
        mov     esi, dword ptr maskStepU
        mov     edi, dword ptr maskStepV
        mov     ebp, offset spanPixels
L488ad:
        sub     eax, 40000h
        js      near ptr L489a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp], ax
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp + 2], ax
        add     ebp, 4
        sub     eax, 40000h
        js      near ptr L489a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp], ax
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp + 2], ax
        add     ebp, 4
        sub     eax, 40000h
        js      short L489a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp], ax
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp + 2], ax
        add     ebp, 4
        sub     eax, 40000h
        js      short L489a2
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp], ax
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     word ptr [ebp + 2], ax
        add     ebp, 4
        jmp     near ptr L488ad
L489a2:
        add     eax, 40000h
        js      short L489da
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        sub     eax, 10000h
        js      short L489da
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], al
        sub     eax, 10000h
        js      short L489da
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        mov     byte ptr [ebp + 2], al
L489da:
        mov     eax, dword ptr faceLight
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     edx, dword ptr depthStep
        mov     esi, dword ptr leftDepth
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L48a02:
        sub     ecx, 4
        jle     near ptr L48ba3
        cmp     esi, dword ptr [ebp]
        jle     short L48a1d
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L48a1d:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L48a33
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L48a33:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L48a49
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L48a49:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L48a5f
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L48a5f:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L48ba3
        cmp     esi, dword ptr [ebp]
        jle     short L48a85
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L48a85:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L48a9b
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L48a9b:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L48ab1
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L48ab1:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L48ac7
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L48ac7:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L48ba3
        cmp     esi, dword ptr [ebp]
        jle     short L48aed
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L48aed:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L48b03
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L48b03:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L48b19
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L48b19:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L48b2f
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L48b2f:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     short L48ba3
        cmp     esi, dword ptr [ebp]
        jle     short L48b51
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L48b51:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L48b67
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L48b67:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L48b7d
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L48b7d:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L48b93
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L48b93:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L48a02
L48ba3:
        add     ecx, 4
        jle     short L48bec
        cmp     esi, dword ptr [ebp]
        jle     short L48bba
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L48bba:
        add     esi, edx
        dec     ecx
        jle     short L48bec
        cmp     esi, dword ptr [ebp + 4]
        jle     short L48bd3
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L48bd3:
        add     esi, edx
        dec     ecx
        jle     short L48bec
        cmp     esi, dword ptr [ebp + 8]
        jle     short L48bec
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L48bec:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineDepthPerspective
lineDepthPerspective:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L48c00
        xchg    ecx, eax
        xchg    esi, edi
L48c00:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        shl     eax, 2
        inc     ecx
        add     ebp, eax
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepU, eax
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepV, eax
        mov     ebx, dword ptr [esi + 10h]
        mov     eax, dword ptr [edi + 10h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        cdq
        idiv    ecx
        shl     eax, 4
        mov     dword ptr stepScale, eax
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureU, eax
        mov     eax, dword ptr spanV
        mov     ebx, dword ptr spanScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr spanTextureV, eax
        pop     edi
        mov     dword ptr pixelsLeft, ecx
        mov     dword ptr spanStart, edi
        mov     dword ptr depthStart, ebp
        push    dword ptr spanScale
        mov     edi, offset spanPixels
L48ccb:
        sub     ecx, 10h
        js      near ptr L48ee2
        mov     eax, dword ptr spanU
        mov     ebx, dword ptr spanV
        mov     edx, dword ptr spanScale
        add     eax, dword ptr stepU
        add     ebx, dword ptr stepV
        add     edx, dword ptr stepScale
        mov     dword ptr nextU, eax
        mov     dword ptr nextV, ebx
        mov     dword ptr nextScale, edx
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr nextV
        mov     ebx, dword ptr nextScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        push    ecx
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        sub     esi, ecx
        sub     ebp, edx
        sar     ecx, 8
        sar     edx, 8
        sar     esi, 0ch
        sar     ebp, 0ch
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L48ccb
L48ee2:
        add     ecx, 10h
        je      near ptr L49149
        mov     eax, dword ptr endU
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureU, eax
        mov     eax, dword ptr endV
        mov     ebx, dword ptr endScale
        cdq
        shld    edx, eax, 18h
        shl     eax, 18h
        idiv    ebx
        mov     dword ptr nextTextureV, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        cdq
        idiv    ecx
        sar     eax, 8
        mov     esi, eax
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        cdq
        idiv    ecx
        sar     eax, 8
        mov     ebp, eax
        dec     ecx
        mov     ebx, dword ptr texturePage
        shl     ecx, 10h
        and     esi, 0ffffh
        mov     edx, dword ptr spanTextureV
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        sar     ecx, 8
        sar     edx, 8
        mov     eax, dword ptr faceLight
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      short L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      short L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      short L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      short L49149
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      short L49149
L49149:
        pop     dword ptr spanScale
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     edx, dword ptr stepScale
        sar     edx, 4
        mov     esi, dword ptr spanScale
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L49175:
        sub     ecx, 4
        jle     near ptr L492b6
        cmp     esi, dword ptr [ebp]
        jle     short L4918a
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4918a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4919a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4919a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L491aa
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L491aa:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L491ba
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L491ba:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L492b6
        cmp     esi, dword ptr [ebp]
        jle     short L491da
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L491da:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L491ea
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L491ea:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L491fa
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L491fa:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4920a
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4920a:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L492b6
        cmp     esi, dword ptr [ebp]
        jle     short L4922a
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4922a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4923a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4923a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4924a
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4924a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4925a
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4925a:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     short L492b6
        cmp     esi, dword ptr [ebp]
        jle     short L49276
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L49276:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L49286
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L49286:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L49296
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L49296:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L492a6
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L492a6:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L49175
L492b6:
        add     ecx, 4
        jle     short L492ed
        cmp     esi, dword ptr [ebp]
        jle     short L492c7
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L492c7:
        add     esi, edx
        dec     ecx
        jle     short L492ed
        cmp     esi, dword ptr [ebp + 4]
        jle     short L492da
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L492da:
        add     esi, edx
        dec     ecx
        jle     short L492ed
        cmp     esi, dword ptr [ebp + 8]
        jle     short L492ed
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L492ed:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineShaded
lineShaded:
        push    ebp
        mov     ebp, esp
        add     esp, -8
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L49307
        xchg    ecx, eax
        xchg    esi, edi
L49307:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 4], edx
        cdq
        idiv    ecx
        shl     eax, 8
        mov     dword ptr [ebp - 8], eax
        mov     edi, ebx
        mov     esi, dword ptr [ebp - 4]
        mov     ebp, dword ptr [ebp - 8]
        shld    ebx, esi, 8
        shl     esi, 8
        shld    edx, ebp, 8
        shl     ebp, 8
        test    edi, 1
        je      short L4935e
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        dec     ecx
        je      near ptr L49428
        inc     edi
L4935e:
        sub     ecx, 4
        jl      near ptr L49403
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi], ax
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi + 2], ax
        add     edi, 4
        sub     ecx, 4
        jl      short L49403
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi], ax
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi + 2], ax
        add     edi, 4
        sub     ecx, 4
        jl      short L49403
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi], ax
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi + 2], ax
        add     edi, 4
        sub     ecx, 4
        jl      short L49403
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi], ax
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     ah, bl
        add     esi, ebp
        adc     ebx, edx
        mov     word ptr [edi + 2], ax
        add     edi, 4
        jmp     near ptr L4935e
L49403:
        add     ecx, 4
        je      short L49428
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        dec     ecx
        mov     byte ptr [edi], al
        jle     short L49428
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        dec     ecx
        mov     byte ptr [edi + 1], al
        jle     short L49428
        mov     al, bl
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
L49428:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineDepthShaded
lineDepthShaded:
        push    ebp
        mov     ebp, esp
        add     esp, -10h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L49443
        xchg    ecx, eax
        xchg    esi, edi
L49443:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        mov     dword ptr [ebp - 4], edx
        cdq
        idiv    ecx
        mov     dword ptr [ebp - 8], eax
        mov     eax, dword ptr [edi + 10h]
        mov     edx, dword ptr [esi + 10h]
        sub     eax, edx
        mov     dword ptr [ebp - 0ch], edx
        cdq
        idiv    ecx
        mov     dword ptr [ebp - 10h], eax
        mov     edi, ebx
        sub     ebx, dword ptr frameBuffer
        shl     ebx, 2
        add     ebx, dword ptr depthBuffer
        mov     esi, ebx
        mov     eax, dword ptr [ebp - 4]
        mov     ebx, dword ptr [ebp - 8]
        mov     edx, dword ptr [ebp - 0ch]
        mov     ebp, dword ptr [ebp - 10h]
L49496:
        sub     ecx, 4
        jl      near ptr L49617
        cmp     edx, dword ptr [esi]
        jl      short L494ad
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L494ad:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L494c2
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L494c2:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L494d7
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L494d7:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L494ec
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L494ec:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L49617
        cmp     edx, dword ptr [esi]
        jl      short L4950d
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4950d:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L49522
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L49522:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L49537
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L49537:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L4954c
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L4954c:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L49617
        cmp     edx, dword ptr [esi]
        jl      short L4956d
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4956d:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L49582
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L49582:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L49597
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L49597:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L495ac
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L495ac:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L49617
        cmp     edx, dword ptr [esi]
        jl      short L495c9
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L495c9:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L495de
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L495de:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L495f3
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L495f3:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L49608
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L49608:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        jmp     near ptr L49496
L49617:
        add     ecx, 4
        je      short L4965e
        cmp     edx, dword ptr [esi]
        jl      short L4962a
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4962a:
        add     edx, ebp
        add     eax, ebx
        dec     ecx
        jle     short L4965e
        cmp     edx, dword ptr [esi + 4]
        jl      short L49642
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L49642:
        add     edx, ebp
        add     eax, ebx
        dec     ecx
        jle     short L4965e
        cmp     edx, dword ptr [esi + 8]
        jl      short L4965a
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4965a:
        add     edx, ebp
        add     eax, ebx
L4965e:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineFlat
lineFlat:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L49672
        xchg    ecx, eax
        xchg    esi, edi
L49672:
        shr     eax, 10h
        shr     ecx, 10h
        mov     edi, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     edi, eax
        inc     ecx
        mov     eax, dword ptr penColor
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L496a5
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L496a5:
        rep stosb
        pop     edi
        pop     esi
        ret

        public  lineDepthFlat
lineDepthFlat:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L496b9
        xchg    ecx, eax
        xchg    esi, edi
L496b9:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        add     ebx, eax
        inc     ecx
        mov     eax, dword ptr [edi + 10h]
        sub     eax, dword ptr [esi + 10h]
        cdq
        idiv    ecx
        mov     edx, eax
        mov     edi, ebx
        sub     ebx, dword ptr frameBuffer
        shl     ebx, 2
        add     ebx, dword ptr depthBuffer
        mov     esi, dword ptr [esi + 10h]
        mov     al, byte ptr penColor
L496ef:
        sub     ecx, 4
        jl      near ptr L497ec
        cmp     esi, dword ptr [ebx]
        jl      short L49700
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L49700:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4970d
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4970d:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4971a
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4971a:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L49727
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L49727:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L497ec
        cmp     esi, dword ptr [ebx]
        jl      short L49740
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L49740:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4974d
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4974d:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4975a
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4975a:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L49767
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L49767:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L497ec
        cmp     esi, dword ptr [ebx]
        jl      short L4977c
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4977c:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L49789
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L49789:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L49796
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L49796:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L497a3
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L497a3:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L497ec
        cmp     esi, dword ptr [ebx]
        jl      short L497b8
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L497b8:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L497c5
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L497c5:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L497d2
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L497d2:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L497df
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L497df:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        jmp     near ptr L496ef
L497ec:
        add     ecx, 4
        jle     short L49819
        cmp     esi, dword ptr [ebx]
        jl      short L497f9
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L497f9:
        add     esi, edx
        dec     ecx
        jle     short L49819
        cmp     esi, dword ptr [ebx + 4]
        jl      short L49809
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L49809:
        add     esi, edx
        dec     ecx
        jle     short L49819
        cmp     esi, dword ptr [ebx + 8]
        jl      short L49819
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L49819:
        pop     edi
        pop     esi
        ret

        public  lineShadow
lineShadow:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4982b
        xchg    ecx, eax
        xchg    esi, edi
L4982b:
        shr     eax, 10h
        shr     ecx, 10h
        mov     edi, ebx
        shl     edi, 6
        add     edi, offset shadowPicture
        sub     ecx, eax
        add     edi, eax
        inc     ecx
        mov     eax, 1010101h
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L49862
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L49862:
        rep stosb
        pop     edi
        pop     esi
        ret

        public  drawSpan
drawSpan:
        jmp     dword ptr lineFunction
_TEXT   ends
        end
