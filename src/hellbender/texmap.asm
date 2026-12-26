; hellbender 49ffb0-4a95c7
        .386p
        .387
        .model  flat, c

        extrn   clearBits:byte
        extrn   clearFrame3D:near
        extrn   depthBuffer:byte
        extrn   depthLines:byte
        extrn   direct3DActive:byte
        extrn   faceLight:byte
        extrn   fillWindow3D:near
        extrn   fogLightTable:byte
        extrn   fogTableNear:byte
        extrn   frameBuffer:byte
        extrn   lightTable:byte
        extrn   lineFunction:byte
        extrn   mixedColors:byte
        extrn   modelFog:byte
        extrn   penColor:byte
        extrn   reciprocals:byte
        extrn   rows:byte
        extrn   screenHeight:byte
        extrn   screenWidth:byte
        extrn   shadowPicture:byte
        extrn   texturePage:byte
        extrn   viewBottom:byte
        extrn   viewLeft:byte
        extrn   viewRight:byte
        extrn   viewTop:byte

        .data

        public  pixelsLeft, spanU, spanV, spanScale, nextU, nextV, nextScale, endU, endV, endScale, stepU
        public  stepV, stepScale, spanTextureU, spanTextureV, nextTextureU, nextTextureV, leftDepth, textureStepU
        public  textureStepV, spanFog, nextFog, fogStep, spanStart, depthStart, spanPixels, maskStepU, maskStepV
        public  depthStep, zeroDouble, poppedDouble, spanLight, lightStep, savedEax, savedEbx, savedEcx, savedEdx

                dd      286 dup (0)     ; nothing names these; they lie between tallPage of video.asm and the lines' variables
pixelsLeft      dd      0
spanU           dd      0
spanV           dd      0
spanScale       dd      0
nextU           dd      0
nextV           dd      0
nextScale       dd      0
endU            dd      0
endV            dd      0
endScale        dd      0
stepU           dd      0
stepV           dd      0
stepScale       dd      0
spanTextureU    dd      0
spanTextureV    dd      0
nextTextureU    dd      0
nextTextureV    dd      0
                dd      0               ; not used
leftDepth       dd      0
textureStepU    dd      0
textureStepV    dd      0
                dd      0               ; not used
spanFog         dd      0
nextFog         dd      0
fogStep         dd      0
spanStart       dd      0
depthStart      dd      0
spanPixels      dd      256 dup (0)     ; a row of a picture
maskStepU       dd      0
maskStepV       dd      0
depthStep       dd      0
zeroDouble      dq      0
poppedDouble    dq      0
spanLight       dd      0
lightStep       dd      0
savedEax        dd      0
savedEbx        dd      0
savedEcx        dd      0
savedEdx        dd      0

        .code

        public  clearFrame
clearFrame:
        push    esi
        push    edi
        cmp     dword ptr direct3DActive, 0
        je      short L49ffc3
        call    clearFrame3D
        pop     edi
        pop     esi
        ret
L49ffc3:
        pushad
        cld
        push    ds
        pop     es
        mov     eax, 0
        mov     ebx, 0
        cmp     dword ptr clearBits, 40h
        je      short L49fff9
L49ffda:
        mov     edi, dword ptr rows[ebx*4]
        mov     ecx, dword ptr screenWidth
        sar     ecx, 2
        rep stosd
        inc     ebx
        cmp     ebx, dword ptr screenHeight
        jl      short L49ffda
        popad
        pop     edi
        pop     esi
        ret
L49fff9:
        mov     edi, dword ptr rows[ebx*4]
        mov     ecx, dword ptr screenWidth
        fld     qword ptr zeroDouble
L4a000c:
        fst     qword ptr [edi]
        fst     qword ptr [edi + 8]
        fst     qword ptr [edi + 10h]
        fst     qword ptr [edi + 18h]
        add     edi, 20h
        sub     ecx, 20h
        jg      short L4a000c
        fstp    qword ptr poppedDouble
        inc     ebx
        cmp     ebx, dword ptr screenHeight
        jl      short L49fff9
        popad
        pop     edi
        pop     esi
        ret

        public  clearZbuffer
clearZbuffer:
        push    esi
        push    edi
        pushad
        cmp     dword ptr clearBits, 40h
        je      short L4a007a
        cld
        push    ds
        pop     es
        mov     edi, dword ptr depthBuffer
        mov     eax, dword ptr viewTop
        mov     ecx, dword ptr screenWidth
        mul     ecx
        shl     eax, 2
        add     edi, eax
        mov     eax, dword ptr viewBottom
        sub     eax, dword ptr viewTop
        inc     eax
        mov     ecx, dword ptr screenWidth
        mul     ecx
        mov     ecx, eax
        mov     eax, 0
        rep stosd
        popad
        pop     edi
        pop     esi
        ret
L4a007a:
        cld
        push    ds
        pop     es
        mov     edi, dword ptr depthBuffer
        mov     eax, dword ptr viewTop
        mov     ecx, dword ptr screenWidth
        mul     ecx
        shl     eax, 2
        add     edi, eax
        mov     eax, dword ptr viewBottom
        sub     eax, dword ptr viewTop
        inc     eax
        mov     ecx, dword ptr screenWidth
        mul     ecx
        mov     ecx, eax
        fld     qword ptr zeroDouble
L4a00b1:
        fst     qword ptr [edi]
        fst     qword ptr [edi + 8]
        fst     qword ptr [edi + 10h]
        fst     qword ptr [edi + 18h]
        fst     qword ptr [edi + 20h]
        fst     qword ptr [edi + 28h]
        fst     qword ptr [edi + 30h]
        fst     qword ptr [edi + 38h]
        add     edi, 40h
        sub     ecx, 10h
        jg      short L4a00b1
        fstp    qword ptr poppedDouble
        popad
        pop     edi
        pop     esi
        ret

        public  clearWindow
clearWindow proc    uses esi edi, color:dword
        cmp     dword ptr direct3DActive, 0
        je      short L4a00f5
        push    dword ptr color
        call    fillWindow3D
        pop     eax
        ret
L4a00f5:
        pushad
        cld
        push    ds
        pop     es
        mov     ecx, dword ptr viewRight
        mov     eax, dword ptr color
        sub     ecx, dword ptr viewLeft
        mov     ebx, dword ptr viewTop
        inc     ecx
        and     eax, 0ffh
        mov     al, byte ptr lightTable[eax]
        mov     ah, al
        shl     eax, 8
        mov     al, ah
        shl     eax, 8
        mov     al, ah
L4a0126:
        push    ebx
        push    ecx
        mov     edi, dword ptr rows[ebx*4]
        add     edi, dword ptr viewLeft
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L4a0151
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a0151:
        rep stosb
        pop     ecx
        pop     ebx
        inc     ebx
        cmp     ebx, dword ptr viewBottom
        jbe     short L4a0126
        popad
        ret
clearWindow endp

        public  clearDepthRectangle
clearDepthRectangle proc    uses esi edi, left:dword, right:dword, top:dword, bottom:dword
        pushad
        cmp     dword ptr clearBits, 40h
        je      short L4a01a2
        cld
        push    ds
        pop     es
        mov     ecx, dword ptr right
        mov     ebx, dword ptr top
        sub     ecx, dword ptr left
        mov     eax, 0
        inc     ecx
        mov     edx, dword ptr left
        shl     edx, 2
L4a018a:
        push    ecx
        mov     edi, dword ptr depthLines[ebx*4]
        add     edi, edx
        rep stosd
        pop     ecx
        inc     ebx
        cmp     ebx, dword ptr bottom
        jbe     short L4a018a
        popad
        ret
L4a01a2:
        cld
        push    ds
        pop     es
        mov     ecx, dword ptr right
        mov     ebx, dword ptr top
        sub     ecx, dword ptr left
        mov     eax, 0
        inc     ecx
        mov     edx, dword ptr left
        shl     edx, 2
        fld     qword ptr zeroDouble
L4a01c0:
        push    ecx
        mov     edi, dword ptr depthLines[ebx*4]
        add     edi, edx
        and     edi, 0fffffff8h
        shr     ecx, 1
L4a01cf:
        fst     qword ptr [edi]
        add     edi, 8
        dec     ecx
        jge     short L4a01cf
        pop     ecx
        inc     ebx
        cmp     ebx, dword ptr bottom
        jbe     short L4a01c0
        fstp    qword ptr poppedDouble
        popad
        ret
clearDepthRectangle endp

        public  lineLit
lineLit:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a01f9
        xchg    eax, ecx
        xchg    esi, edi
L4a01f9:
        shr     ecx, 10h
        shr     eax, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a02ac
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepV, edx
        mov     ebp, ebx
        mov     esi, dword ptr maskStepU
        mov     ebx, dword ptr texturePage
        shl     esi, 10h
        mov     ecx, dword ptr nextTextureU
        or      esi, dword ptr pixelsLeft
        mov     edx, dword ptr nextTextureV
        rol     esi, 10h
        mov     edi, dword ptr maskStepV
        mov     eax, dword ptr faceLight
        dec     ebp
L4a0290:
        mov     bl, ch
        inc     ebp
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     bl, byte ptr lightTable[eax]
        sub     esi, 10000h
        mov     byte ptr [ebp], bl
        jns     short L4a0290
L4a02ac:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineLitMasked
lineLitMasked:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a02c0
        xchg    eax, ecx
        xchg    esi, edi
L4a02c0:
        shr     ecx, 10h
        shr     eax, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a0377
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepV, edx
        mov     ebp, ebx
        mov     esi, dword ptr maskStepU
        mov     ebx, dword ptr texturePage
        shl     esi, 10h
        mov     ecx, dword ptr nextTextureU
        or      esi, dword ptr pixelsLeft
        mov     edx, dword ptr nextTextureV
        rol     esi, 10h
        mov     edi, dword ptr maskStepV
        mov     eax, 0
        dec     ebp
L4a0357:
        mov     bl, ch
        inc     ebp
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        test    al, 0ffh
        je      short L4a037b
        mov     bl, byte ptr lightTable[eax]
        sub     esi, 10000h
        mov     byte ptr [ebp], bl
        jns     short L4a0357
L4a0377:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a037b:
        sub     esi, 10000h
        jns     short L4a0357
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineLitMaskedFine
lineLitMaskedFine:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a0397
        xchg    eax, ecx
        xchg    esi, edi
L4a0397:
        shr     ecx, 10h
        shr     eax, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a0441
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        mov     dword ptr nextTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        mov     dword ptr nextTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepV, edx
        mov     ebp, ebx
        mov     esi, dword ptr maskStepU
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr nextTextureU
        mov     edx, dword ptr nextTextureV
        mov     edi, dword ptr pixelsLeft
        mov     eax, 0
        dec     ebp
L4a0416:
        ror     ecx, 8
        ror     edx, 8
        mov     bl, ch
        mov     bh, dh
        rol     ecx, 8
        rol     edx, 8
        mov     al, byte ptr [ebx]
        inc     ebp
        add     ecx, esi
        add     edx, dword ptr maskStepV
        test    al, 0ffh
        je      short L4a0445
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [ebp], bl
        dec     edi
        jg      short L4a0416
L4a0441:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a0445:
        dec     edi
        jg      short L4a0416
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  linePerspective16
linePerspective16:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a045c
        xchg    eax, ecx
        xchg    esi, edi
L4a045c:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a099a
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        dec     ecx
        pop     edi
L4a0514:
        sub     ecx, 10h
        js      near ptr L4a072b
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
        jmp     near ptr L4a0514
L4a072b:
        add     ecx, 10h
        je      near ptr L4a099a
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     esi, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     ebp, edx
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
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      short L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      short L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      short L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      short L4a099a
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      short L4a099a
L4a099a:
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
        jbe     short L4a09ae
        xchg    eax, ecx
        xchg    esi, edi
L4a09ae:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a120c
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepScale, edx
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
        dec     ecx
        pop     edi
L4a0a66:
        sub     ecx, 20h
        js      near ptr L4a0dad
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
        jmp     near ptr L4a0a66
L4a0dad:
        add     ecx, 20h
        je      near ptr L4a120c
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     esi, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     ebp, edx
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
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 10h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 11h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 12h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 13h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 14h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 15h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 16h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 17h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 18h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 19h], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ah], al
        sub     esi, 10000h
        js      near ptr L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1bh], al
        sub     esi, 10000h
        js      short L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1ch], al
        sub     esi, 10000h
        js      short L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1dh], al
        sub     esi, 10000h
        js      short L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1eh], al
        sub     esi, 10000h
        js      short L4a120c
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1fh], al
        sub     esi, 10000h
        js      short L4a120c
L4a120c:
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
        jbe     short L4a1220
        xchg    eax, ecx
        xchg    esi, edi
L4a1220:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a17de
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        dec     ecx
        pop     edi
L4a12d8:
        sub     ecx, 10h
        js      near ptr L4a152f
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
        je      short L4a1393
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a1393:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a13aa
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a13aa:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a13c1
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a13c1:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a13d8
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a13d8:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a13ef
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
L4a13ef:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1406
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
L4a1406:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a141d
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
L4a141d:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1434
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
L4a1434:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a144b
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
L4a144b:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1462
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
L4a1462:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1479
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
L4a1479:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1490
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
L4a1490:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a14a7
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
L4a14a7:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a14be
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
L4a14be:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a14d5
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
L4a14d5:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a14ec
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
L4a14ec:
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
        jmp     near ptr L4a12d8
L4a152f:
        add     ecx, 10h
        je      near ptr L4a17de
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     esi, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     ebp, edx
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
        je      short L4a15d9
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a15d9:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a15fc
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a15fc:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a161f
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a161f:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1642
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a1642:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1665
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
L4a1665:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1688
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
L4a1688:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a16ab
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
L4a16ab:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a16ce
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
L4a16ce:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a16f1
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
L4a16f1:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1714
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
L4a1714:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1737
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
L4a1737:
        sub     esi, 10000h
        js      near ptr L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a175a
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
L4a175a:
        sub     esi, 10000h
        js      short L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1779
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
L4a1779:
        sub     esi, 10000h
        js      short L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a1798
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
L4a1798:
        sub     esi, 10000h
        js      short L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a17b7
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
L4a17b7:
        sub     esi, 10000h
        js      short L4a17de
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        or      al, al
        je      short L4a17d6
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
L4a17d6:
        sub     esi, 10000h
        js      short L4a17de
L4a17de:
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
        jbe     short L4a17f2
        xchg    eax, ecx
        xchg    esi, edi
L4a17f2:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a1fc1
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0ffffh
        jbe     short L4a18bc
        mov     eax, 0ffffh
L4a18bc:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a18d0
        mov     eax, 0fffh
L4a18d0:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
        mov     eax, dword ptr spanFog
        cmp     eax, 100h
        jne     short L4a18f4
        cmp     eax, dword ptr nextFog
        je      near ptr L4a1fc5
L4a18f4:
        sub     ecx, 10h
        js      near ptr L4a1c35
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
        cmp     eax, 0ffffh
        jbe     short L4a1979
        mov     eax, 0ffffh
L4a1979:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a198d
        mov     eax, 0fffh
L4a198d:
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
        jmp     near ptr L4a18f4
L4a1c35:
        add     ecx, 10h
        je      near ptr L4a1fc1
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
        cmp     eax, 0ffffh
        jbe     short L4a1c86
        mov     eax, 0ffffh
L4a1c86:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a1c9a
        mov     eax, 0fffh
L4a1c9a:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      near ptr L4a1fc1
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
        js      short L4a1fc1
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
        js      short L4a1fc1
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
        js      short L4a1fc1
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
        js      short L4a1fc1
L4a1fc1:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a1fc5:
        sub     ecx, 10h
        js      near ptr L4a21ef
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
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sar     eax, 0ch
        sar     ebx, 0ch
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 4], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 5], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 6], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 7], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 8], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 9], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0ah], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0bh], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0ch], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0dh], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0eh], al
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0fh], al
        pop     ecx
        add     edi, 10h
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4a1fc5
L4a21ef:
        add     ecx, 10h
        je      near ptr L4a2467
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        dec     ecx
        mov     edx, dword ptr spanTextureV
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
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
        mov     byte ptr [edi], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      short L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      short L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      short L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      short L4a2467
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      short L4a2467
L4a2467:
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
        jbe     short L4a247b
        xchg    eax, ecx
        xchg    esi, edi
L4a247b:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a30d2
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0ffffh
        jbe     short L4a2545
        mov     eax, 0ffffh
L4a2545:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a2559
        mov     eax, 0fffh
L4a2559:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
L4a2565:
        sub     ecx, 20h
        js      near ptr L4a2a96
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
        cmp     eax, 0ffffh
        jbe     short L4a25ea
        mov     eax, 0ffffh
L4a25ea:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a25fe
        mov     eax, 0fffh
L4a25fe:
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
        jmp     near ptr L4a2565
L4a2a96:
        add     ecx, 20h
        je      near ptr L4a30d2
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
        cmp     eax, 0ffffh
        jbe     short L4a2ae7
        mov     eax, 0ffffh
L4a2ae7:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a2afb
        mov     eax, 0fffh
L4a2afb:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      near ptr L4a30d2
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
        js      short L4a30d2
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
        js      short L4a30d2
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
        js      short L4a30d2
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
        js      short L4a30d2
L4a30d2:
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
        jbe     short L4a30e6
        xchg    eax, ecx
        xchg    esi, edi
L4a30e6:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a3921
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0ffffh
        jbe     short L4a31b0
        mov     eax, 0ffffh
L4a31b0:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a31c4
        mov     eax, 0fffh
L4a31c4:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
L4a31d0:
        sub     ecx, 10h
        js      near ptr L4a3551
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
        cmp     eax, 0ffffh
        jbe     short L4a3255
        mov     eax, 0ffffh
L4a3255:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a3269
        mov     eax, 0fffh
L4a3269:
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
        je      short L4a32f1
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
L4a32f1:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3314
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
L4a3314:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3337
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
L4a3337:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a335a
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
L4a335a:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a337d
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
L4a337d:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a33a0
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
L4a33a0:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a33c3
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
L4a33c3:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a33e6
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
L4a33e6:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3409
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
L4a3409:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a342c
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
L4a342c:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a344f
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
L4a344f:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3472
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
L4a3472:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3495
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
L4a3495:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a34b8
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
L4a34b8:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a34db
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
L4a34db:
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a34fe
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
L4a34fe:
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
        jmp     near ptr L4a31d0
L4a3551:
        add     ecx, 10h
        je      near ptr L4a3921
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
        cmp     eax, 0ffffh
        jbe     short L4a35a2
        mov     eax, 0ffffh
L4a35a2:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a35b6
        mov     eax, 0fffh
L4a35b6:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        je      short L4a365a
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
L4a365a:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3689
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
L4a3689:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a36b8
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
L4a36b8:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a36e7
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
L4a36e7:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3716
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
L4a3716:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3745
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
L4a3745:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3774
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
L4a3774:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a37a3
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
L4a37a3:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a37d2
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
L4a37d2:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3801
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
L4a3801:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3830
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
L4a3830:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a385f
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
L4a385f:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a388e
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
L4a388e:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      near ptr L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a38bd
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
L4a38bd:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a38e8
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
L4a38e8:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L4a3921
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        or      al, al
        je      short L4a3913
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
L4a3913:
        add     ebp, dword ptr fogStep
        sub     esi, 10000h
        js      short L4a3921
L4a3921:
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
        jbe     short L4a3935
        xchg    eax, ecx
        xchg    esi, edi
L4a3935:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a3d87
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 28h]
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
        mov     ebx, dword ptr [edi + 28h]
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
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        mov     edx, dword ptr spanTextureV
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepV, edx
        mov     edi, ebx
        xor     edx, edx
        mov     eax, dword ptr spanScale
        shl     eax, 2
        cmp     eax, 0ffffh
        jbe     short L4a3a0f
        mov     eax, 0ffffh
L4a3a0f:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a3a24
        mov     eax, 0fffh
        inc     edx
L4a3a24:
        add     eax, 100h
        mov     dword ptr spanFog, eax
        mov     eax, dword ptr nextScale
        shl     eax, 2
        cmp     eax, 0ffffh
        jbe     short L4a3a42
        mov     eax, 0ffffh
L4a3a42:
        xor     eax, 0ffffh
        sar     eax, 3
        cmp     eax, 0fffh
        jbe     short L4a3a57
        mov     eax, 0fffh
        inc     edx
L4a3a57:
        add     eax, 100h
        mov     dword ptr nextFog, eax
        cmp     edx, 2
        je      near ptr L4a3d8b
        mov     eax, dword ptr nextFog
        cmp     eax, 100h
        jne     short L4a3a82
        cmp     eax, dword ptr spanFog
        je      near ptr L4a3db3
L4a3a82:
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
        sub     ecx, 2
        shl     ecx, 10h
        mov     esi, dword ptr textureStepU
        mov     edx, dword ptr spanTextureV
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr spanTextureU
        mov     ebp, dword ptr spanFog
        test    edi, 1
        je      short L4a3af4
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
        js      near ptr L4a3d87
L4a3af4:
        sub     esi, 40000h
        js      near ptr L4a3d21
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
        js      near ptr L4a3d21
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
        js      near ptr L4a3d21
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
        js      near ptr L4a3d21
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
        jmp     near ptr L4a3af4
L4a3d21:
        add     esi, 40000h
        js      short L4a3d87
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
        js      short L4a3d87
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
        js      short L4a3d87
        mov     bl, ch
        mov     bh, dh
        mov     eax, ebp
        mov     al, byte ptr [ebx]
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a3d87:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a3d8b:
        dec     ecx
        mov     eax, dword ptr fogTableNear[17 * 256]
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L4a3dad
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a3dad:
        rep stosb
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a3db3:
        mov     ebp, ecx
        mov     esi, dword ptr textureStepU
        dec     ebp
        mov     edx, dword ptr spanTextureV
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
L4a3dce:
        sub     ebp, 4
        jl      near ptr L4a3f0b
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     ebp, 4
        jl      near ptr L4a3f0b
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     ebp, 4
        jl      near ptr L4a3f0b
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        add     edi, 4
        sub     ebp, 4
        jl      short L4a3f0b
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 1], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        mov     byte ptr [edi + 3], al
        add     edi, 4
        jmp     near ptr L4a3dce
L4a3f0b:
        add     ebp, 4
        jle     short L4a3f40
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        dec     ebp
        mov     byte ptr [edi], al
        jle     short L4a3f40
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, dword ptr textureStepV
        dec     ebp
        mov     byte ptr [edi + 1], al
        jle     short L4a3f40
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        mov     byte ptr [edi + 2], al
L4a3f40:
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
        jbe     short L4a3f54
        xchg    eax, ecx
        xchg    esi, edi
L4a3f54:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a47a2
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0fffffh
        jbe     short L4a401b
        mov     eax, 0fffffh
L4a401b:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
L4a402f:
        sub     ecx, 10h
        js      near ptr L4a43c1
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
        cmp     eax, 0fffffh
        jbe     short L4a40b1
        mov     eax, 0fffffh
L4a40b1:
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
        jmp     near ptr L4a402f
L4a43c1:
        add     ecx, 10h
        je      near ptr L4a47a2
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
        cmp     eax, 0fffffh
        jbe     short L4a440f
        mov     eax, 0fffffh
L4a440f:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      near ptr L4a47a2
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
        js      short L4a47a2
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
        js      short L4a47a2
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
        js      short L4a47a2
L4a47a2:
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
        jbe     short L4a47b6
        xchg    eax, ecx
        xchg    esi, edi
L4a47b6:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a4d54
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 3
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 3
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 3
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0fffffh
        jbe     short L4a487d
        mov     eax, 0fffffh
L4a487d:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
L4a4891:
        sub     ecx, 8
        js      near ptr L4a4afb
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
        cmp     eax, 0fffffh
        jbe     short L4a4913
        mov     eax, 0fffffh
L4a4913:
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
        jmp     near ptr L4a4891
L4a4afb:
        add     ecx, 8
        je      near ptr L4a4d54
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
        cmp     eax, 0fffffh
        jbe     short L4a4b49
        mov     eax, 0fffffh
L4a4b49:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        js      near ptr L4a4d54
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
        js      near ptr L4a4d54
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
        js      near ptr L4a4d54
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
        js      near ptr L4a4d54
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
        js      near ptr L4a4d54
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
        js      short L4a4d54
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
        js      short L4a4d54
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
        js      short L4a4d54
L4a4d54:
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
        jbe     short L4a4d68
        xchg    eax, ecx
        xchg    esi, edi
L4a4d68:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a5b16
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 5
        mov     dword ptr stepScale, edx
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
        cmp     eax, 0fffffh
        jbe     short L4a4e2f
        mov     eax, 0fffffh
L4a4e2f:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr spanFog, eax
        dec     ecx
        pop     edi
L4a4e43:
        sub     ecx, 20h
        js      near ptr L4a5425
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
        cmp     eax, 0fffffh
        jbe     short L4a4ec5
        mov     eax, 0fffffh
L4a4ec5:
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
        jmp     near ptr L4a4e43
L4a5425:
        add     ecx, 20h
        je      near ptr L4a5b16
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
        cmp     eax, 0fffffh
        jbe     short L4a5473
        mov     eax, 0fffffh
L4a5473:
        xor     eax, 0fffffh
        sar     eax, 8
        add     eax, 100h
        mov     dword ptr nextFog, eax
        mov     eax, dword ptr nextTextureU
        sub     eax, dword ptr spanTextureU
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr nextFog
        sub     eax, dword ptr spanFog
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      near ptr L4a5b16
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
        js      short L4a5b16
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
        js      short L4a5b16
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
        js      short L4a5b16
L4a5b16:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineMasked
lineMasked:
        push    ebp
        mov     ebp, esp
        add     esp, -028h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a5b30
        xchg    eax, ecx
        xchg    esi, edi
L4a5b30:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a5e0f
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 28h]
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
        mov     ebx, dword ptr [edi + 28h]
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
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 14h], edx
        mov     eax, dword ptr [ebp - 28h]
        mov     edx, dword ptr [ebp - 20h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr [ebp - 4], edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 10h], edx
        sub     ecx, 2
        mov     edi, ebx
        shl     ecx, 10h
        mov     esi, dword ptr [ebp - 14h]
        mov     edx, dword ptr [ebp - 4]
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr [ebp - 8]
        mov     ebp, dword ptr [ebp - 10h]
        mov     eax, 0
L4a5bef:
        sub     esi, 40000h
        js      near ptr L4a5d98
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c11
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a5c11:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c28
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a5c28:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c3f
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a5c3f:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c56
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a5c56:
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L4a5d98
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c7b
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a5c7b:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5c92
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a5c92:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5ca9
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a5ca9:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5cc0
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a5cc0:
        add     edi, 4
        sub     esi, 40000h
        js      near ptr L4a5d98
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5ce5
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a5ce5:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5cfc
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a5cfc:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d13
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a5d13:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d2a
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a5d2a:
        add     edi, 4
        sub     esi, 40000h
        js      short L4a5d98
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d4b
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a5d4b:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d62
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a5d62:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d79
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a5d79:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5d90
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a5d90:
        add     edi, 4
        jmp     near ptr L4a5bef
L4a5d98:
        add     esi, 40000h
        js      short L4a5e0f
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5db6
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a5db6:
        sub     esi, 10000h
        js      short L4a5e0f
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5dd5
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a5dd5:
        sub     esi, 10000h
        js      short L4a5e0f
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        test    al, 0ffh
        je      short L4a5df4
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a5df4:
        sub     esi, 10000h
        js      short L4a5e0f
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        test    al, 0ffh
        je      short L4a5e0f
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a5e0f:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineMixed
lineMixed:
        push    ebp
        mov     ebp, esp
        add     esp, -030h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a5e2a
        xchg    eax, ecx
        xchg    esi, edi
L4a5e2a:
        shr     eax, 10h
        shr     ecx, 10h
        mov     dword ptr [ebp - 2ch], eax
        mov     dword ptr [ebp - 30h], ebx
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a5f0c
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 28h]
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
        mov     ebx, dword ptr [edi + 28h]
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
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 14h], edx
        mov     eax, dword ptr [ebp - 28h]
        mov     edx, dword ptr [ebp - 20h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr [ebp - 4], edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 10h], edx
        sub     ecx, 2
        mov     edi, ebx
        shl     ecx, 10h
        mov     esi, dword ptr [ebp - 14h]
        mov     edx, dword ptr [ebp - 4]
        and     esi, 0ffffh
        mov     ebx, dword ptr texturePage
        or      esi, ecx
        mov     ecx, dword ptr [ebp - 8]
        mov     ebp, dword ptr [ebp - 10h]
        mov     eax, 0
L4a5eef:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        add     edx, ebp
        mov     al, byte ptr [ebx]
        mov     ah, byte ptr [edi]
        mov     bl, byte ptr mixedColors[eax]
        mov     byte ptr [edi], bl
        inc     edi
        sub     esi, 10000h
        jns     short L4a5eef
L4a5f0c:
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
        jbe     short L4a5f21
        xchg    eax, ecx
        xchg    esi, edi
L4a5f21:
        shr     ecx, 10h
        shr     eax, 10h
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a635c
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 28h]
        sub     eax, dword ptr [esi + 28h]
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr depthStep, edx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepV, edx
        mov     eax, dword ptr [esi + 28h]
        mov     dword ptr spanStart, ebx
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
L4a5fe0:
        sub     eax, 40000h
        js      near ptr L4a60e5
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      near ptr L4a60e5
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      short L4a60e5
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      short L4a60e5
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        jmp     near ptr L4a5fe0
L4a60e5:
        add     eax, 40000h
        js      short L4a6131
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        sub     eax, 10000h
        js      short L4a6131
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], al
        sub     eax, 10000h
        js      short L4a6131
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        sub     eax, 10000h
        js      short L4a6131
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        mov     byte ptr [ebp + 3], al
L4a6131:
        mov     eax, dword ptr faceLight
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     edx, dword ptr depthStep
        mov     esi, dword ptr leftDepth
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L4a6159:
        sub     ecx, 4
        jle     near ptr L4a62fa
        cmp     esi, dword ptr [ebp]
        jle     short L4a6174
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a6174:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a618a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a618a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a61a0
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a61a0:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a61b6
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a61b6:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a62fa
        cmp     esi, dword ptr [ebp]
        jle     short L4a61dc
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a61dc:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a61f2
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a61f2:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6208
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a6208:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a621e
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a621e:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a62fa
        cmp     esi, dword ptr [ebp]
        jle     short L4a6244
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a6244:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a625a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a625a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6270
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a6270:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a6286
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a6286:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     short L4a62fa
        cmp     esi, dword ptr [ebp]
        jle     short L4a62a8
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a62a8:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a62be
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a62be:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a62d4
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a62d4:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a62ea
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a62ea:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L4a6159
L4a62fa:
        add     ecx, 4
        jle     short L4a635c
        cmp     esi, dword ptr [ebp]
        jle     short L4a6311
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a6311:
        add     esi, edx
        dec     ecx
        jle     short L4a635c
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a632a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a632a:
        add     esi, edx
        dec     ecx
        jle     short L4a635c
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6343
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a6343:
        add     esi, edx
        dec     ecx
        jle     short L4a635c
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a635c
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a635c:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineDepthFog
lineDepthFog:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a6370
        xchg    eax, ecx
        xchg    esi, edi
L4a6370:
        shr     ecx, 10h
        shr     eax, 10h
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a67b8
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 28h]
        sub     eax, dword ptr [esi + 28h]
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr depthStep, edx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sub     eax, edx
        sar     edx, 8
        sar     eax, 8
        mov     dword ptr nextTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr maskStepV, edx
        mov     eax, dword ptr [esi + 28h]
        mov     dword ptr spanStart, ebx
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
L4a642f:
        sub     eax, 40000h
        js      near ptr L4a6534
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      near ptr L4a6534
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      short L4a6534
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        sub     eax, 40000h
        js      short L4a6534
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], ah
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     ah, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 3], ah
        add     ebp, 4
        jmp     near ptr L4a642f
L4a6534:
        add     eax, 40000h
        js      short L4a6580
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp], al
        sub     eax, 10000h
        js      short L4a6580
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 1], al
        sub     eax, 10000h
        js      short L4a6580
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, edi
        mov     byte ptr [ebp + 2], al
        sub     eax, 10000h
        js      short L4a6580
        mov     bl, ch
        mov     bh, dh
        mov     al, byte ptr [ebx]
        mov     byte ptr [ebp + 3], al
L4a6580:
        cmp     dword ptr modelFog, 0
        jne     near ptr L4a67bc
        mov     eax, dword ptr faceLight
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     edx, dword ptr depthStep
        mov     esi, dword ptr leftDepth
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L4a65b5:
        sub     ecx, 4
        jle     near ptr L4a6756
        cmp     esi, dword ptr [ebp]
        jle     short L4a65d0
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a65d0:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a65e6
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a65e6:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a65fc
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a65fc:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a6612
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a6612:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a6756
        cmp     esi, dword ptr [ebp]
        jle     short L4a6638
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a6638:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a664e
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a664e:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6664
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a6664:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a667a
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a667a:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a6756
        cmp     esi, dword ptr [ebp]
        jle     short L4a66a0
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a66a0:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a66b6
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a66b6:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a66cc
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a66cc:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a66e2
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a66e2:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     short L4a6756
        cmp     esi, dword ptr [ebp]
        jle     short L4a6704
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a6704:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a671a
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a671a:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6730
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a6730:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a6746
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a6746:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L4a65b5
L4a6756:
        add     ecx, 4
        jle     short L4a67b8
        cmp     esi, dword ptr [ebp]
        jle     short L4a676d
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
L4a676d:
        add     esi, edx
        dec     ecx
        jle     short L4a67b8
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a6786
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
L4a6786:
        add     esi, edx
        dec     ecx
        jle     short L4a67b8
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a679f
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
L4a679f:
        add     esi, edx
        dec     ecx
        jle     short L4a67b8
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a67b8
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
L4a67b8:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a67bc:
        mov     eax, 0
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     dl, byte ptr faceLight[1]
        mov     dh, byte ptr modelFog[1]
        mov     esi, dword ptr leftDepth
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L4a67ea:
        sub     ecx, 4
        jle     near ptr L4a6a6f
        cmp     esi, dword ptr [ebp]
        jle     short L4a680f
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
L4a680f:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a6833
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], al
L4a6833:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6857
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a6857:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a687b
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], al
L4a687b:
        add     esi, dword ptr depthStep
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a6a6f
        cmp     esi, dword ptr [ebp]
        jle     short L4a68af
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
L4a68af:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a68d3
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], al
L4a68d3:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a68f7
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a68f7:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a691b
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], al
L4a691b:
        add     esi, dword ptr depthStep
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a6a6f
        cmp     esi, dword ptr [ebp]
        jle     short L4a694f
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
L4a694f:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a6973
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], al
L4a6973:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6997
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a6997:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a69bb
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], al
L4a69bb:
        add     esi, dword ptr depthStep
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a6a6f
        cmp     esi, dword ptr [ebp]
        jle     short L4a69ef
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
L4a69ef:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a6a13
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], al
L4a6a13:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6a37
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a6a37:
        add     esi, dword ptr depthStep
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a6a5b
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], al
L4a6a5b:
        add     esi, dword ptr depthStep
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L4a67ea
L4a6a6f:
        add     ecx, 4
        jle     near ptr L4a6b09
        cmp     esi, dword ptr [ebp]
        jle     short L4a6a94
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
L4a6a94:
        add     esi, dword ptr depthStep
        dec     ecx
        jle     short L4a6b09
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a6abb
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], al
L4a6abb:
        add     esi, dword ptr depthStep
        dec     ecx
        jle     short L4a6b09
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a6ae2
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], al
L4a6ae2:
        add     esi, dword ptr depthStep
        dec     ecx
        jle     short L4a6b09
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a6b09
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     ah, dl
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], al
L4a6b09:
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
        jbe     short L4a6b1d
        xchg    eax, ecx
        xchg    esi, edi
L4a6b1d:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a723b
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
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        dec     ecx
        pop     edi
        mov     dword ptr pixelsLeft, ecx
        mov     dword ptr spanStart, edi
        mov     dword ptr depthStart, ebp
        push    dword ptr spanScale
        mov     edi, offset spanPixels
L4a6bfe:
        sub     ecx, 10h
        js      near ptr L4a6e15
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
        jmp     near ptr L4a6bfe
L4a6e15:
        add     ecx, 10h
        je      near ptr L4a7084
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     esi, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     ebp, edx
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
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], al
        sub     esi, 10000h
        js      near ptr L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], al
        sub     esi, 10000h
        js      short L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], al
        sub     esi, 10000h
        js      short L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], al
        sub     esi, 10000h
        js      short L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], al
        sub     esi, 10000h
        js      short L4a7084
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        mov     al, byte ptr [ebx]
        add     edx, ebp
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], al
        sub     esi, 10000h
        js      short L4a7084
L4a7084:
        pop     dword ptr spanScale
        mov     ebx, offset spanPixels
        mov     ecx, dword ptr pixelsLeft
        mov     edx, dword ptr stepScale
        sar     edx, 4
        mov     esi, dword ptr spanScale
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr depthStart
L4a70b0:
        sub     ecx, 4
        jle     near ptr L4a71f1
        cmp     esi, dword ptr [ebp]
        jle     short L4a70c5
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4a70c5:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a70d5
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4a70d5:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a70e5
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4a70e5:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a70f5
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a70f5:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a71f1
        cmp     esi, dword ptr [ebp]
        jle     short L4a7115
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4a7115:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a7125
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4a7125:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a7135
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4a7135:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a7145
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a7145:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     near ptr L4a71f1
        cmp     esi, dword ptr [ebp]
        jle     short L4a7165
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4a7165:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a7175
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4a7175:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a7185
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4a7185:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a7195
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a7195:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        sub     ecx, 4
        jle     short L4a71f1
        cmp     esi, dword ptr [ebp]
        jle     short L4a71b1
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4a71b1:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a71c1
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4a71c1:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a71d1
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4a71d1:
        add     esi, edx
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a71e1
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a71e1:
        add     esi, edx
        add     ebx, 4
        add     edi, 4
        add     ebp, 10h
        jmp     near ptr L4a70b0
L4a71f1:
        add     ecx, 4
        jle     short L4a723b
        cmp     esi, dword ptr [ebp]
        jle     short L4a7202
        mov     al, byte ptr [ebx]
        mov     dword ptr [ebp], esi
        mov     byte ptr [edi], al
L4a7202:
        add     esi, edx
        dec     ecx
        jle     short L4a723b
        cmp     esi, dword ptr [ebp + 4]
        jle     short L4a7215
        mov     al, byte ptr [ebx + 1]
        mov     dword ptr [ebp + 4], esi
        mov     byte ptr [edi + 1], al
L4a7215:
        add     esi, edx
        dec     ecx
        jle     short L4a723b
        cmp     esi, dword ptr [ebp + 8]
        jle     short L4a7228
        mov     al, byte ptr [ebx + 2]
        mov     dword ptr [ebp + 8], esi
        mov     byte ptr [edi + 2], al
L4a7228:
        add     esi, edx
        dec     ecx
        jle     short L4a723b
        cmp     esi, dword ptr [ebp + 0ch]
        jle     short L4a723b
        mov     al, byte ptr [ebx + 3]
        mov     dword ptr [ebp + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a723b:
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
        jbe     short L4a7255
        xchg    eax, ecx
        xchg    esi, edi
L4a7255:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a7462
        add     ebx, eax
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        shl     edx, 8
        mov     dword ptr [ebp - 4], edx
        imul    dword ptr reciprocals[ecx*4]
        inc     edx
        shl     edx, 8
        mov     dword ptr [ebp - 8], edx
        dec     ecx
        mov     edi, ebx
        mov     esi, dword ptr [ebp - 4]
        mov     ebp, dword ptr [ebp - 8]
        shld    ebx, esi, 8
        shl     esi, 8
        shld    edx, ebp, 8
        shl     ebp, 8
        test    edi, 1
        je      short L4a72c2
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        dec     ecx
        je      near ptr L4a7462
        inc     edi
L4a72c2:
        sub     ecx, 4
        jl      near ptr L4a741f
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 1], ah
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 3], ah
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L4a741f
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 1], ah
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 3], ah
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L4a741f
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 1], ah
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 3], ah
        add     edi, 4
        sub     ecx, 4
        jl      short L4a741f
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 1], ah
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
        and     ebx, 0ffh
        mov     ah, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 3], ah
        add     edi, 4
        jmp     near ptr L4a72c2
L4a741f:
        add     ecx, 4
        je      short L4a7462
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        dec     ecx
        mov     byte ptr [edi], al
        jle     short L4a7462
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        dec     ecx
        mov     byte ptr [edi + 1], al
        jle     short L4a7462
        and     ebx, 0ffh
        mov     al, byte ptr lightTable[ebx]
        add     esi, ebp
        adc     ebx, edx
        mov     byte ptr [edi + 2], al
L4a7462:
        pop     ebp
        pop     edi
        pop     esi
        leave
        ret

        public  lineDepthShaded
lineDepthShaded:
        push    ebp
        mov     ebp, esp
        add     esp, -010h
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a747d
        xchg    eax, ecx
        xchg    esi, edi
L4a747d:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a76a7
        add     ebx, eax
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sub     eax, edx
        mov     dword ptr [ebp - 4], edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 8], edx
        mov     eax, dword ptr [edi + 28h]
        mov     edx, dword ptr [esi + 28h]
        sub     eax, edx
        mov     dword ptr [ebp - 0ch], edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr [ebp - 10h], edx
        dec     ecx
        mov     edi, ebx
        sub     ebx, dword ptr frameBuffer
        shl     ebx, 2
        add     ebx, dword ptr depthBuffer
        mov     esi, ebx
        mov     eax, dword ptr [ebp - 4]
        mov     ebx, dword ptr [ebp - 8]
        mov     edx, dword ptr [ebp - 0ch]
        mov     ebp, dword ptr [ebp - 10h]
L4a74df:
        sub     ecx, 4
        jl      near ptr L4a7660
        cmp     edx, dword ptr [esi]
        jl      short L4a74f6
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4a74f6:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L4a750b
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L4a750b:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L4a7520
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4a7520:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L4a7535
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L4a7535:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L4a7660
        cmp     edx, dword ptr [esi]
        jl      short L4a7556
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4a7556:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L4a756b
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L4a756b:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L4a7580
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4a7580:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L4a7595
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L4a7595:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L4a7660
        cmp     edx, dword ptr [esi]
        jl      short L4a75b6
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4a75b6:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L4a75cb
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L4a75cb:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L4a75e0
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4a75e0:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L4a75f5
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L4a75f5:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a7660
        cmp     edx, dword ptr [esi]
        jl      short L4a7612
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4a7612:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 4]
        jl      short L4a7627
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L4a7627:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 8]
        jl      short L4a763c
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4a763c:
        add     edx, ebp
        add     eax, ebx
        cmp     edx, dword ptr [esi + 0ch]
        jl      short L4a7651
        ror     eax, 8
        mov     dword ptr [esi + 0ch], edx
        mov     byte ptr [edi + 3], ah
        rol     eax, 8
L4a7651:
        add     edx, ebp
        add     eax, ebx
        add     esi, 10h
        add     edi, 4
        jmp     near ptr L4a74df
L4a7660:
        add     ecx, 4
        je      short L4a76a7
        cmp     edx, dword ptr [esi]
        jl      short L4a7673
        ror     eax, 8
        mov     dword ptr [esi], edx
        mov     byte ptr [edi], ah
        rol     eax, 8
L4a7673:
        add     edx, ebp
        add     eax, ebx
        dec     ecx
        jle     short L4a76a7
        cmp     edx, dword ptr [esi + 4]
        jl      short L4a768b
        ror     eax, 8
        mov     dword ptr [esi + 4], edx
        mov     byte ptr [edi + 1], ah
        rol     eax, 8
L4a768b:
        add     edx, ebp
        add     eax, ebx
        dec     ecx
        jle     short L4a76a7
        cmp     edx, dword ptr [esi + 8]
        jl      short L4a76a3
        ror     eax, 8
        mov     dword ptr [esi + 8], edx
        mov     byte ptr [edi + 2], ah
        rol     eax, 8
L4a76a3:
        add     edx, ebp
        add     eax, ebx
L4a76a7:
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
        jbe     short L4a76bb
        xchg    eax, ecx
        xchg    esi, edi
L4a76bb:
        shr     eax, 10h
        shr     ecx, 10h
        mov     edi, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     short L4a7708
        add     edi, eax
        mov     eax, dword ptr penColor
        mov     ebx, ecx
        and     eax, 0ffh
        mov     al, byte ptr lightTable[eax]
        mov     ah, al
        shl     eax, 8
        mov     al, ah
        shl     eax, 8
        mov     al, ah
        cmp     ecx, 3
        jb      short L4a7706
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a7706:
        rep stosb
L4a7708:
        pop     edi
        pop     esi
        ret

        public  lineDepthFlat
lineDepthFlat:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a771b
        xchg    eax, ecx
        xchg    esi, edi
L4a771b:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebp, dword ptr depthLines[ebx*4]
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a788e
        add     ebx, eax
        shl     eax, 2
        add     ebp, eax
        inc     ecx
        mov     eax, dword ptr [edi + 28h]
        sub     eax, dword ptr [esi + 28h]
        imul    dword ptr reciprocals[ecx*4]
        mov     edi, ebx
        mov     ebx, ebp
        dec     ecx
        mov     esi, dword ptr [esi + 28h]
        mov     al, byte ptr penColor
        and     eax, 0ffh
        mov     al, byte ptr lightTable[eax]
L4a7764:
        sub     ecx, 4
        jl      near ptr L4a7861
        cmp     esi, dword ptr [ebx]
        jl      short L4a7775
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4a7775:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4a7782
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4a7782:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4a778f
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4a778f:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L4a779c
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a779c:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      near ptr L4a7861
        cmp     esi, dword ptr [ebx]
        jl      short L4a77b5
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4a77b5:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4a77c2
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4a77c2:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4a77cf
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4a77cf:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L4a77dc
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a77dc:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a7861
        cmp     esi, dword ptr [ebx]
        jl      short L4a77f1
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4a77f1:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4a77fe
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4a77fe:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4a780b
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4a780b:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L4a7818
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a7818:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a7861
        cmp     esi, dword ptr [ebx]
        jl      short L4a782d
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4a782d:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4a783a
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4a783a:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4a7847
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4a7847:
        add     esi, edx
        cmp     esi, dword ptr [ebx + 0ch]
        jl      short L4a7854
        mov     dword ptr [ebx + 0ch], esi
        mov     byte ptr [edi + 3], al
L4a7854:
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        jmp     near ptr L4a7764
L4a7861:
        add     ecx, 4
        jle     short L4a788e
        cmp     esi, dword ptr [ebx]
        jl      short L4a786e
        mov     dword ptr [ebx], esi
        mov     byte ptr [edi], al
L4a786e:
        add     esi, edx
        dec     ecx
        jle     short L4a788e
        cmp     esi, dword ptr [ebx + 4]
        jl      short L4a787e
        mov     dword ptr [ebx + 4], esi
        mov     byte ptr [edi + 1], al
L4a787e:
        add     esi, edx
        dec     ecx
        jle     short L4a788e
        cmp     esi, dword ptr [ebx + 8]
        jl      short L4a788e
        mov     dword ptr [ebx + 8], esi
        mov     byte ptr [edi + 2], al
L4a788e:
        pop     ebp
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
        jbe     short L4a78a1
        xchg    eax, ecx
        xchg    esi, edi
L4a78a1:
        shr     eax, 10h
        shr     ecx, 10h
        mov     edi, ebx
        shl     edi, 6
        add     edi, offset shadowPicture
        sub     ecx, eax
        jle     short L4a78db
        add     edi, eax
        mov     eax, 1010101h
        mov     ebx, ecx
        cmp     ecx, 3
        jb      short L4a78d9
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a78d9:
        rep stosb
L4a78db:
        pop     edi
        pop     esi
        ret

        public  lineFogTextureShaded
lineFogTextureShaded:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a78ee
        xchg    eax, ecx
        xchg    esi, edi
L4a78ee:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a7aab
        add     ebx, eax
        mov     dword ptr spanStart, ebx
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr [edi + 10h]
        mov     edx, dword ptr [esi + 10h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanLight, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr lightStep, edx
        mov     eax, dword ptr [edi + 30h]
        mov     edx, dword ptr [esi + 30h]
        mov     ebx, eax
        or      ebx, edx
        je      near ptr L4a7adc
        sar     eax, 4
        sar     edx, 4
        sub     eax, edx
        jne     short L4a799b
        cmp     edx, 0fffh
        je      near ptr L4a7aaf
L4a799b:
        add     edx, 100h
        mov     dword ptr spanFog, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     edi, dword ptr pixelsLeft
        mov     ebp, offset spanPixels
        mov     edi, dword ptr pixelsLeft
        mov     ebx, dword ptr texturePage
        dec     edi
        mov     ecx, dword ptr spanTextureU
        shl     edi, 10h
        mov     edx, dword ptr spanTextureV
        mov     di, word ptr textureStepV
        mov     esi, dword ptr textureStepU
        mov     ebp, offset spanPixels
L4a7a05:
        sub     edi, 40000h
        js      short L4a7a43
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     ah, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        ror     eax, 10h
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     ah, byte ptr [ebx]
        ror     eax, 10h
        mov     dword ptr [ebp], eax
        add     ebp, 4
        jmp     short L4a7a05
L4a7a43:
        add     edi, 40000h
        js      short L4a7a61
L4a7a4b:
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     byte ptr [ebp], al
        inc     ebp
        sub     edi, 10000h
        jns     short L4a7a4b
L4a7a61:
        mov     ebp, offset spanPixels
        mov     edi, dword ptr spanStart
        mov     eax, 0
        mov     ecx, dword ptr spanLight
        mov     edx, dword ptr spanFog
        mov     esi, dword ptr lightStep
        mov     ebx, dword ptr pixelsLeft
L4a7a89:
        mov     al, byte ptr [ebp]
        mov     ah, ch
        mov     al, byte ptr fogLightTable[eax]
        mov     ah, dh
        mov     al, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], al
        add     ecx, esi
        add     edx, dword ptr fogStep
        inc     edi
        inc     ebp
        dec     ebx
        jg      short L4a7a89
L4a7aab:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a7aaf:
        mov     eax, dword ptr fogTableNear[17 * 256]
        mov     ebx, ecx
        mov     edi, dword ptr spanStart
        cmp     ecx, 3
        jb      short L4a7ad6
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a7ad6:
        rep stosb
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a7adc:
        cmp     dword ptr lightStep, 0
        je      near ptr L4a7bd0
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     edi, dword ptr pixelsLeft
        mov     ebp, offset spanPixels
        mov     edi, dword ptr pixelsLeft
        mov     ebx, dword ptr texturePage
        dec     edi
        mov     ecx, dword ptr spanTextureU
        shl     edi, 10h
        mov     edx, dword ptr spanTextureV
        mov     di, word ptr textureStepV
        mov     esi, dword ptr textureStepU
        mov     ebp, offset spanPixels
L4a7b3a:
        sub     edi, 40000h
        js      short L4a7b78
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     ah, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        ror     eax, 10h
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     ah, byte ptr [ebx]
        ror     eax, 10h
        mov     dword ptr [ebp], eax
        add     ebp, 4
        jmp     short L4a7b3a
L4a7b78:
        add     edi, 40000h
        js      short L4a7b96
L4a7b80:
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, edi
        mov     al, byte ptr [ebx]
        mov     byte ptr [ebp], al
        inc     ebp
        sub     edi, 10000h
        jns     short L4a7b80
L4a7b96:
        mov     ebp, offset spanPixels
        mov     edi, dword ptr spanStart
        mov     eax, 0
        mov     ecx, dword ptr spanLight
        mov     esi, dword ptr lightStep
        mov     ebx, dword ptr pixelsLeft
L4a7bb8:
        mov     al, byte ptr [ebp]
        mov     ah, ch
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        add     ecx, esi
        inc     edi
        inc     ebp
        dec     ebx
        jg      short L4a7bb8
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a7bd0:
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     edi, dword ptr pixelsLeft
        mov     ebp, dword ptr spanStart
        mov     eax, dword ptr spanLight
L4a7bf9:
        mov     bl, ch
        mov     bh, dh
        add     ecx, esi
        add     edx, dword ptr textureStepV
        mov     al, byte ptr [ebx]
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [ebp], al
        inc     ebp
        dec     edi
        jg      short L4a7bf9
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineFogShaded16
lineFogShaded16:
        push    esi
        push    edi
        push    ebp
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a7c28
        xchg    eax, ecx
        xchg    esi, edi
L4a7c28:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a8600
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        mov     eax, dword ptr [edi + 30h]
        mov     edx, dword ptr [esi + 30h]
        mov     ebx, eax
        or      ebx, edx
        je      near ptr L4a862d
        sar     eax, 4
        sar     edx, 4
        sub     eax, edx
        jne     short L4a7d04
        cmp     edx, 0fffh
        je      near ptr L4a8604
L4a7d04:
        add     edx, 100h
        mov     dword ptr spanFog, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr fogStep, edx
        mov     eax, dword ptr [edi + 10h]
        mov     ebx, dword ptr [esi + 10h]
        sar     eax, 8
        sar     ebx, 8
        mov     dword ptr spanLight, ebx
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr lightStep, edx
        dec     ecx
        pop     edi
L4a7d40:
        sub     ecx, 10h
        js      near ptr L4a817c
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
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sar     eax, 0ch
        sar     ebx, 0ch
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        mov     ebp, dword ptr spanFog
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        pop     ecx
        add     edi, 10h
        mov     dword ptr spanLight, esi
        mov     dword ptr spanFog, ebp
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4a7d40
L4a817c:
        add     ecx, 10h
        je      near ptr L4a8600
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     dword ptr pixelsLeft, ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        mov     ebp, dword ptr spanFog
        sar     ecx, 8
        sar     edx, 8
        mov     ebx, dword ptr texturePage
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 1], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 2], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 3], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 4], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 5], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 6], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 7], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 8], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 9], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ah], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0bh], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0ch], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0dh], bl
        dec     dword ptr pixelsLeft
        jle     near ptr L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0eh], bl
        dec     dword ptr pixelsLeft
        jle     short L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr fogLightTable[eax]
        mov     eax, ebp
        mov     al, bl
        mov     bl, byte ptr fogTableNear[eax]
        mov     byte ptr [edi + 0fh], bl
        dec     dword ptr pixelsLeft
        jle     short L4a8600
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        add     ebp, dword ptr fogStep
L4a8600:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a8604:
        dec     ecx
        mov     eax, dword ptr fogTableNear[17 * 256]
        mov     ebx, ecx
        pop     edi
        cmp     ecx, 3
        jb      short L4a8627
        mov     ecx, edi
        and     ecx, 3
        sub     ebx, ecx
        rep stosb
        mov     ecx, ebx
        shr     ecx, 2
        rep stosd
        mov     ecx, ebx
        and     ecx, 3
L4a8627:
        rep stosb
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a862d:
        mov     eax, dword ptr [edi + 10h]
        mov     ebx, dword ptr [esi + 10h]
        sar     eax, 8
        sar     ebx, 8
        mov     dword ptr spanLight, ebx
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr lightStep, edx
        dec     ecx
        pop     edi
L4a8650:
        sub     ecx, 10h
        js      near ptr L4a8946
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
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sar     eax, 0ch
        sar     ebx, 0ch
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        mov     ebp, dword ptr textureStepU
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        pop     ecx
        add     edi, 10h
        mov     dword ptr spanLight, esi
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4a8650
L4a8946:
        add     ecx, 10h
        je      near ptr L4a8c6c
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     ebp, ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        sar     ecx, 8
        sar     edx, 8
        mov     ebx, dword ptr texturePage
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], bl
        dec     ebp
        jle     near ptr L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], bl
        dec     ebp
        jle     short L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], bl
        dec     ebp
        jle     short L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], bl
        dec     ebp
        jle     short L4a8c6c
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
L4a8c6c:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineTextureShaded
lineTextureShaded:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a8c7f
        xchg    eax, ecx
        xchg    esi, edi
L4a8c7f:
        shr     eax, 10h
        shr     ecx, 10h
        push    ebp
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a8d5a
        add     ebx, eax
        mov     dword ptr spanStart, ebx
        mov     dword ptr pixelsLeft, ecx
        inc     ecx
        mov     eax, dword ptr [edi + 18h]
        mov     edx, dword ptr [esi + 18h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureU, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr [edi + 20h]
        mov     edx, dword ptr [esi + 20h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanTextureV, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr textureStepV, edx
        mov     eax, dword ptr [edi + 10h]
        mov     edx, dword ptr [esi + 10h]
        sar     eax, 8
        sar     edx, 8
        sub     eax, edx
        mov     dword ptr spanLight, edx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr lightStep, edx
        cmp     dword ptr lightStep, 0
        je      short L4a8d5e
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        mov     edi, dword ptr spanStart
        mov     ebp, dword ptr pixelsLeft
L4a8d34:
        mov     bl, ch
        add     ecx, dword ptr textureStepU
        mov     bh, dh
        add     edx, dword ptr textureStepV
        mov     eax, esi
        add     esi, dword ptr lightStep
        mov     al, byte ptr [ebx]
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [edi], al
        inc     edi
        dec     ebp
        jg      short L4a8d34
L4a8d5a:
        pop     ebp
        pop     edi
        pop     esi
        ret
L4a8d5e:
        mov     ebx, dword ptr texturePage
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr textureStepU
        mov     edi, dword ptr pixelsLeft
        mov     ebp, dword ptr spanStart
        mov     eax, dword ptr spanLight
L4a8d87:
        mov     bl, ch
        add     ecx, esi
        mov     bh, dh
        add     edx, dword ptr textureStepV
        mov     al, byte ptr [ebx]
        mov     al, byte ptr lightTable[eax]
        mov     byte ptr [ebp], al
        inc     ebp
        dec     edi
        jg      short L4a8d87
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  linePerspectiveShaded16
linePerspectiveShaded16:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a8db5
        xchg    eax, ecx
        xchg    esi, edi
L4a8db5:
        shr     eax, 10h
        shr     ecx, 10h
        push    ebp
        mov     ebx, dword ptr rows[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a94ab
        add     ebx, eax
        inc     ecx
        push    ebx
        mov     ebx, dword ptr [esi + 18h]
        mov     eax, dword ptr [edi + 18h]
        mov     dword ptr spanU, ebx
        mov     dword ptr endU, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepU, edx
        mov     ebx, dword ptr [esi + 20h]
        mov     eax, dword ptr [edi + 20h]
        mov     dword ptr spanV, ebx
        mov     dword ptr endV, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepV, edx
        mov     ebx, dword ptr [esi + 28h]
        mov     eax, dword ptr [edi + 28h]
        mov     dword ptr spanScale, ebx
        mov     dword ptr endScale, eax
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        shl     edx, 4
        mov     dword ptr stepScale, edx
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
        mov     eax, dword ptr [edi + 10h]
        mov     ebx, dword ptr [esi + 10h]
        sar     eax, 8
        sar     ebx, 8
        mov     dword ptr spanLight, ebx
        sub     eax, ebx
        imul    dword ptr reciprocals[ecx*4]
        mov     dword ptr lightStep, edx
        dec     ecx
        pop     edi
L4a8e8f:
        sub     ecx, 10h
        js      near ptr L4a9185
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
        mov     eax, dword ptr nextTextureU
        mov     ebx, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureU
        sub     ebx, dword ptr spanTextureV
        sar     eax, 0ch
        sar     ebx, 0ch
        mov     dword ptr textureStepU, eax
        mov     dword ptr textureStepV, ebx
        push    ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        mov     ebp, dword ptr textureStepU
        mov     ebx, dword ptr texturePage
        sar     ecx, 8
        sar     edx, 8
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], bl
        add     ecx, ebp
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        pop     ecx
        add     edi, 10h
        mov     dword ptr spanLight, esi
        mov     eax, dword ptr nextU
        mov     ebx, dword ptr nextV
        mov     edx, dword ptr nextScale
        mov     dword ptr spanU, eax
        mov     dword ptr spanV, ebx
        mov     dword ptr spanScale, edx
        mov     esi, dword ptr nextTextureU
        mov     ebp, dword ptr nextTextureV
        mov     dword ptr spanTextureU, esi
        mov     dword ptr spanTextureV, ebp
        jmp     near ptr L4a8e8f
L4a9185:
        add     ecx, 10h
        je      near ptr L4a94ab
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
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepU, edx
        mov     eax, dword ptr nextTextureV
        sub     eax, dword ptr spanTextureV
        imul    dword ptr reciprocals[ecx*4]
        sar     edx, 8
        mov     dword ptr textureStepV, edx
        mov     ebp, ecx
        mov     ecx, dword ptr spanTextureU
        mov     edx, dword ptr spanTextureV
        mov     esi, dword ptr spanLight
        sar     ecx, 8
        sar     edx, 8
        mov     ebx, dword ptr texturePage
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 1], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 2], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 3], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 4], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 5], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 6], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 7], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 8], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 9], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ah], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0bh], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0ch], bl
        dec     ebp
        jle     near ptr L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0dh], bl
        dec     ebp
        jle     short L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0eh], bl
        dec     ebp
        jle     short L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
        mov     bl, ch
        mov     bh, dh
        mov     eax, esi
        mov     al, byte ptr [ebx]
        mov     bl, byte ptr lightTable[eax]
        mov     byte ptr [edi + 0fh], bl
        dec     ebp
        jle     short L4a94ab
        add     ecx, dword ptr textureStepU
        add     edx, dword ptr textureStepV
        add     esi, dword ptr lightStep
L4a94ab:
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  lineDepthOnly
lineDepthOnly:
        push    esi
        push    edi
        mov     eax, dword ptr [esi + 8]
        mov     ecx, dword ptr [edi + 8]
        cmp     eax, ecx
        jbe     short L4a94be
        xchg    eax, ecx
        xchg    esi, edi
L4a94be:
        shr     eax, 10h
        shr     ecx, 10h
        mov     ebx, dword ptr depthLines[ebx*4]
        sub     ecx, eax
        jle     near ptr L4a9578
        lea     ebx, [ebx + eax*4]
        inc     ecx
        mov     eax, dword ptr [edi + 28h]
        sub     eax, dword ptr [esi + 28h]
        imul    dword ptr reciprocals[ecx*4]
        mov     esi, dword ptr [esi + 28h]
L4a94e7:
        sub     ecx, 4
        jl      short L4a9561
        mov     dword ptr [ebx], esi
        add     esi, edx
        mov     dword ptr [ebx + 4], esi
        add     esi, edx
        mov     dword ptr [ebx + 8], esi
        add     esi, edx
        mov     dword ptr [ebx + 0ch], esi
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a9561
        mov     dword ptr [ebx], esi
        add     esi, edx
        mov     dword ptr [ebx + 4], esi
        add     esi, edx
        mov     dword ptr [ebx + 8], esi
        add     esi, edx
        mov     dword ptr [ebx + 0ch], esi
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a9561
        mov     dword ptr [ebx], esi
        add     esi, edx
        mov     dword ptr [ebx + 4], esi
        add     esi, edx
        mov     dword ptr [ebx + 8], esi
        add     esi, edx
        mov     dword ptr [ebx + 0ch], esi
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        sub     ecx, 4
        jl      short L4a9561
        mov     dword ptr [ebx], esi
        add     esi, edx
        mov     dword ptr [ebx + 4], esi
        add     esi, edx
        mov     dword ptr [ebx + 8], esi
        add     esi, edx
        mov     dword ptr [ebx + 0ch], esi
        add     esi, edx
        add     ebx, 10h
        add     edi, 4
        jmp     short L4a94e7
L4a9561:
        add     ecx, 4
        jle     short L4a9578
        mov     dword ptr [ebx], esi
        add     esi, edx
        dec     ecx
        jle     short L4a9578
        mov     dword ptr [ebx + 4], esi
        add     esi, edx
        dec     ecx
        jle     short L4a9578
        mov     dword ptr [ebx + 8], esi
L4a9578:
        pop     edi
        pop     esi
        ret

        public  jumpToLine
jumpToLine:
        jmp     dword ptr lineFunction

        public  drawSpan
drawSpan proc    uses esi edi, y:dword, left:dword, right:dword
        mov     dword ptr savedEax, eax
        mov     dword ptr savedEbx, ebx
        mov     dword ptr savedEcx, ecx
        mov     dword ptr savedEdx, edx
        mov     ebx, dword ptr y
        mov     esi, dword ptr left
        mov     edi, dword ptr right
        call    dword ptr lineFunction
        mov     eax, dword ptr savedEax
        mov     ebx, dword ptr savedEbx
        mov     ecx, dword ptr savedEcx
        mov     edx, dword ptr savedEdx
        ret
drawSpan endp

        end
