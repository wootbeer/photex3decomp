; hellbender 49fc70-49ff20
; For a screen of 320 x 400 in 256 colors without DirectDraw: four planes, 32000 bytes to a page, and two pages. showFrame calls both
        .386p
        .387
        .model  flat, c

        extrn   frameBuffer:dword

        .data
        public  tallPage
        dd      3 dup (0)               ; unused
tallPage dd     0                       ; the page that isn't shown: 0 or 8000h

        .code

SEQUENCER equ   3C4h                    ; register 2: the planes that are written
CRTC      equ   3D4h                    ; register 12: the high byte of the start of the picture

planes  macro   mask
        mov     edx, SEQUENCER
        mov     al, 2
        mov     ah, mask
        out     dx, ax
        endm

; every fourth pixel of the picture to one plane
fourPixels macro
        mov     bl, [esi]
        mov     bh, [esi + 4]
        mov     al, [esi + 8]
        mov     ah, [esi + 12]
        shl     eax, 16
        or      eax, ebx
        mov     [edi], eax
        add     esi, 16
        add     edi, 4
        endm

tallPlane macro mask
        local   next
        push    esi
        push    edi
        planes  mask
        mov     ebx, 0
        mov     ecx, 32000
next:
        fourPixels
        sub     ecx, 4
        jg      next
        pop     edi
        pop     esi
        inc     esi
        endm

; the film has 240 lines: 3 of 5 lines of the screen are new ones
filmPlane macro mask
        local   nextLine, next, again
        push    esi
        push    edi
        planes  mask
        mov     ebx, 0
        mov     ecx, 400
        mov     eax, 0
nextLine:
        push    eax
        push    ecx
        push    esi
        mov     ecx, 320
next:
        fourPixels
        sub     ecx, 16
        jg      next
        pop     esi
        pop     ecx
        pop     eax
        add     eax, 99999999h
        jnc     again
        add     esi, 320
again:
        dec     ecx
        jg      nextLine
        pop     edi
        pop     esi
        inc     esi
        endm

showPage macro
        mov     dx, CRTC
        mov     al, 12
        out     dx, al
        inc     dx
        mov     al, byte ptr tallPage + 1
        out     dx, al
        xor     tallPage, 8000h
        planes  15
        endm

; the frame to the screen
copyTall proc uses esi edi
        pushad
        mov     esi, frameBuffer
        mov     edi, 0A0000h
        add     edi, tallPage
        tallPlane 1
        tallPlane 2
        tallPlane 4
        tallPlane 8
        showPage
        popad
        ret
copyTall endp

; a picture of a film, 320 x 240, to the whole screen
showFilmTall proc uses esi edi
        pushad
        mov     esi, frameBuffer
        mov     edi, 0A0000h
        add     edi, tallPage
        filmPlane 1
        filmPlane 2
        filmPlane 4
        filmPlane 8
        showPage
        popad
        ret
showFilmTall endp

        end
