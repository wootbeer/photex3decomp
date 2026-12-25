; 1efd0-1f63c
        .386p
        .387

        extrn   currentPalette:byte
        extrn   frameBuffer:byte
        extrn   screenWidth:byte

_DATA   segment dword public use32 'DATA'
        public  screenSelector
screenSelector  dd      2 dup (0)
        public  screenBank
screenBank      dd      0
        public  vesaFlag
vesaFlag        dd      0
        public  bankSize
bankSize        dd      0
        public  vesaInfoSegment
vesaInfoSegment dd      0
        public  vesaInfoSelector
vesaInfoSelector dd      0
        public  bankShift
bankShift       dd      0
        public  realRegisters           ; what int 31h/300h gives an interrupt of real mode: edi, esi, ebp, 0, ebx, edx
realRegisters   dd      6 dup (0)
        public  realECX
realECX         dd      0
        public  realEAX
realEAX         dd      0
                dw      0               ; flags
        public  realES
realES          dw      9 dup (0)       ; es, ds, fs, gs, ip, cs, sp, ss
_DATA   ends
DGROUP  group   _DATA

_TEXT   segment para public use32 'CODE'
        assume  cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT

        public  findVideoMode
findVideoMode:
        push    esi
        push    edi
        mov     ax, 100h
        mov     bx, 40h
        int     31h
        jb      near ptr L1f074
        mov     word ptr vesaInfoSegment, ax
        mov     word ptr vesaInfoSelector, dx
        mov     dword ptr realEAX, 4f01h
        mov     dword ptr realECX, 101h
        mov     word ptr realES, ax
        mov     dword ptr realRegisters, 0
        mov     ax, 300h
        mov     bx, 10h
        mov     cx, 0
        push    ds
        pop     es
        mov     edi, offset realRegisters
        int     31h
        mov     eax, dword ptr realEAX
        cmp     ax, 4fh
        jne     short L1f067
        mov     dword ptr vesaFlag, 1
        xor     eax, eax
        mov     ax, word ptr vesaInfoSegment
        shl     eax, 4
        xor     ebx, ebx
        mov     bx, word ptr [eax + 4]
        mov     dword ptr bankSize, ebx
        mov     byte ptr bankShift, 0
        cmp     ebx, 40h
        je      short L1f067
        mov     byte ptr bankShift, 4
L1f067:
        mov     ax, 101h
        mov     dx, word ptr vesaInfoSelector
        int     31h
L1f074:
        xor     ax, ax
        mov     cx, 1
        int     31h
        jb      short L1f0b9
        mov     word ptr screenSelector, ax
        mov     bx, ax
        mov     ax, 7
        mov     cx, 0ah
        mov     dx, 0
        int     31h
        jb      short L1f0b9
        mov     bx, word ptr screenSelector
        mov     ax, 8
        mov     cx, 1
        mov     dx, 0
        int     31h
        jb      short L1f0b9
        call    setVideoMode
        xor     eax, eax
        pop     edi
        pop     esi
        ret
L1f0b9:
        mov     eax, 0ffffffffh
        pop     edi
        pop     esi
        ret

        public  textMode
textMode:
        push    esi
        push    edi
        mov     ax, 1
        mov     bx, word ptr screenSelector
        int     31h
        mov     ax, 3
        int     10h
        pop     edi
        pop     esi
        ret

        public  setVideoMode
setVideoMode:
        push    esi
        push    edi
        cmp     dword ptr screenWidth, 140h
        jne     short L1f0f4
        call    setMode320
        call    setPalette
        pop     edi
        pop     esi
        ret
L1f0f4:
        cmp     dword ptr vesaFlag, 0
        jne     short L1f100
        pop     edi
        pop     esi
        ret
L1f100:
        cmp     dword ptr screenWidth, 280h
        jne     short L1f119
        call    setMode640
        call    setPalette
        pop     edi
        pop     esi
        ret
L1f119:
        cmp     dword ptr screenWidth, 320h
        jne     short L1f132
        call    setMode800
        call    setPalette
        pop     edi
        pop     esi
        ret
L1f132:
        cmp     dword ptr screenWidth, 400h
        jne     short L1f14b
        call    setMode1024
        call    setPalette
        pop     edi
        pop     esi
        ret
L1f14b:
        pop     edi
        pop     esi
        ret

        public  setMode320
setMode320:
        mov     ax, 13h
        int     10h
        ret

        public  setMode640
setMode640:
        mov     ax, 4f02h
        mov     bx, 101h
        int     10h
        ret

        public  setMode800
setMode800:
        mov     ax, 4f02h
        mov     bx, 103h
        int     10h
        ret

        public  setMode1024
setMode1024:
        mov     ax, 4f02h
        mov     bx, 105h
        int     10h
        ret

        public  setPalette
setPalette:
        push    esi
        push    edi
        mov     esi, offset currentPalette
        sub     ebx, ebx
        mov     ecx, 100h
L1f184:
        mov     al, bl
        mov     dx, 3c8h
        out     dx, al
        lodsb
        shr     al, 2
        mov     dx, 3c9h
        out     dx, al
        mov     dx, 3c7h
        in      al, dx
        lodsb
        shr     al, 2
        mov     dx, 3c9h
        out     dx, al
        mov     dx, 3c7h
        in      al, dx
        lodsb
        shr     al, 2
        mov     dx, 3c9h
        out     dx, al
        mov     dx, 3c7h
        in      al, dx
        inc     bl
        loop    L1f184
        pop     edi
        pop     esi
        ret

        public  flipFrame
flipFrame:
        push    esi
        push    edi
        cmp     dword ptr screenWidth, 140h
        jne     short L1f1d2
        call    copyFrame320
        pop     edi
        pop     esi
        ret
L1f1d2:
        cmp     dword ptr vesaFlag, 0
        jne     short L1f1de
        pop     edi
        pop     esi
        ret
L1f1de:
        cmp     dword ptr screenWidth, 280h
        jne     short L1f1f2
        call    copyFrame640
        pop     edi
        pop     esi
        ret
L1f1f2:
        cmp     dword ptr screenWidth, 320h
        jne     short L1f206
        call    copyFrame800
        pop     edi
        pop     esi
        ret
L1f206:
        cmp     dword ptr screenWidth, 400h
        jne     short L1f21a
        call    copyFrame1024
        pop     edi
        pop     esi
        ret
L1f21a:
        pop     edi
        pop     esi
        ret

        public  copyFrame320
copyFrame320:
        push    esi
        push    edi
        cld
        push    es
        mov     es, word ptr screenSelector
        mov     esi, dword ptr frameBuffer
        mov     edi, 0
        mov     ecx, 3e80h
        rep movsd
        pop     es
        pop     edi
        pop     esi
        ret

        public  showFrame
showFrame:
        push    esi
        push    edi
        call    flipFrame
        pop     edi
        pop     esi
        ret

        public  copyFrameLines
copyFrameLines:
        push    esi
        push    edi
        cld
        push    es
        mov     es, word ptr screenSelector
        mov     esi, dword ptr frameBuffer
        mov     ebx, 0
        mov     eax, dword ptr screenWidth
        mul     ebx
        add     esi, eax
        shl     eax, 1
L1f269:
        push    esi
        mov     edx, eax
        shr     edx, 10h
        mov     edi, eax
        and     edi, 0ffffh
        cmp     edi, 0fd7fh
        jae     short L1f2aa
        cmp     edx, dword ptr screenBank
        je      short L1f2a1
        mov     dword ptr screenBank, edx
        pushad
        mov     cl, byte ptr bankShift
        shl     dx, cl
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        popad
L1f2a1:
        mov     ecx, 0a0h
        rep movsd
        jmp     short L1f2e5
L1f2aa:
        mov     ecx, 280h
L1f2af:
        movsb
        dec     ecx
        je      short L1f2e5
        cmp     edi, 10000h
        jb      short L1f2af
        mov     edi, 0
        inc     edx
        cmp     edx, dword ptr screenBank
        je      short L1f2e3
        mov     dword ptr screenBank, edx
        pushad
        mov     cl, byte ptr bankShift
        shl     dx, cl
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        popad
L1f2e3:
        rep movsb
L1f2e5:
        add     eax, 280h
        pop     esi
        mov     edx, eax
        shr     edx, 10h
        mov     edi, eax
        and     edi, 0ffffh
        cmp     edi, 0fd7fh
        jae     short L1f32b
        cmp     edx, dword ptr screenBank
        je      short L1f322
        mov     dword ptr screenBank, edx
        pushad
        mov     cl, byte ptr bankShift
        shl     dx, cl
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        popad
L1f322:
        mov     ecx, 0a0h
        rep movsd
        jmp     short L1f366
L1f32b:
        mov     ecx, 280h
L1f330:
        movsb
        dec     ecx
        je      short L1f366
        cmp     edi, 10000h
        jb      short L1f330
        mov     edi, 0
        inc     edx
        cmp     edx, dword ptr screenBank
        je      short L1f364
        mov     dword ptr screenBank, edx
        pushad
        mov     cl, byte ptr bankShift
        shl     dx, cl
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        popad
L1f364:
        rep movsb
L1f366:
        add     eax, 280h
        inc     ebx
        cmp     ebx, 0efh
        jbe     near ptr L1f269
        pop     es
        pop     edi
        pop     esi
        ret

        public  copyFrame640
copyFrame640:
        push    esi
        push    edi
        call    copyFrameLines
        pop     edi
        pop     esi
        ret

        public  copyFrame800
copyFrame800:
        cld
        push    es
        mov     es, word ptr screenSelector
        mov     esi, dword ptr frameBuffer
        mov     dx, 0
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 1
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 2
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 3
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 4
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 5
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 6
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 7
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 14c0h
        xor     edi, edi
        rep movsd
        pop     es
        ret

        public  copyFrame1024
copyFrame1024:
        cld
        push    es
        mov     es, word ptr screenSelector
        mov     esi, dword ptr frameBuffer
        mov     dx, 0
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 1
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 2
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 3
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 4
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 5
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 6
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 7
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 8
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 9
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 0ah
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        mov     dx, 0bh
        push    ecx
        mov     cl, byte ptr bankShift
        shl     dx, cl
        pop     ecx
        mov     ax, 4f05h
        xor     bx, bx
        int     10h
        mov     ecx, 4000h
        xor     edi, edi
        rep movsd
        pop     es
        ret
_TEXT   ends
        end
