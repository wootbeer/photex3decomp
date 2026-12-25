; 22af0-22c59
        .386p
        .387

        extrn   joystickActive:byte
        extrn   joystickButtons:byte
        extrn   joystickThrottle:byte
        extrn   joystickX:byte
        extrn   joystickY:byte
        extrn   notebookStickFlag:byte

_DATA   segment dword public use32 'DATA'
        public  notebookStick
notebookStick   dd      0
_DATA   ends
DGROUP  group   _DATA

_TEXT   segment para public use32 'CODE'
        assume  cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT

        public  readJoystick
readJoystick:
        push    esi
        push    edi
        cmp     dword ptr notebookStickFlag, 0
        je      short L22b03
        call    readNotebookStick
        pop     edi
        pop     esi
        ret
L22b03:
        push    ebp
        mov     ecx, 1388h
        xor     ebx, ebx
        mov     edx, 201h
        mov     ah, 3
        cmp     dword ptr joystickActive, 3
        jb      short L22b1e
        or      ah, 8
L22b1e:
        pushf
        cli
        out     dx, al
        jmp     short L22b24
L22b24:
        in      al, dx
        test    al, 1
        jne     short L22b35
        test    ah, 1
        je      short L22b35
        mov     esi, ebx
        and     ah, 0feh
        je      short L22b58
L22b35:
        test    al, 2
        jne     short L22b45
        test    ah, 2
        je      short L22b45
        mov     edi, ebx
        and     ah, 0fdh
        je      short L22b58
L22b45:
        test    al, 8
        jne     short L22b55
        test    ah, 8
        je      short L22b55
        mov     ebp, ebx
        and     ah, 0f7h
        je      short L22b58
L22b55:
        inc     ebx
        loop    L22b24
L22b58:
        popf
        mov     dword ptr joystickX, esi
        mov     dword ptr joystickY, edi
        mov     dword ptr joystickThrottle, ebp
        xor     eax, eax
        in      al, dx
        shr     eax, 4
        xor     al, 0fh
        mov     dword ptr joystickButtons, eax
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  readJoystickBits
readJoystickBits:
        push    esi
        push    edi
        cmp     dword ptr notebookStickFlag, 0
        je      short L22b90
        call    readNotebookButtons
        pop     edi
        pop     esi
        ret
L22b90:
        push    ebp
        mov     edx, 201h
        xor     eax, eax
        in      al, dx
        shr     eax, 4
        xor     al, 0fh
        mov     dword ptr joystickButtons, eax
        pop     ebp
        pop     edi
        pop     esi
        ret

        public  findNotebookStick
findNotebookStick:
        push    esi
        push    edi
        pushad
        cmp     dword ptr notebookStickFlag, 0
        je      short L22bc7
        mov     ah, 84h
        mov     dx, 0f0h
        int     15h
        cmp     ax, 5347h
        jne     short L22bc7
        mov     word ptr notebookStick, ax
L22bc7:
        popad
        pop     edi
        pop     esi
        ret

        public  freeNotebookStick
freeNotebookStick:
        push    esi
        push    edi
        pop     edi
        pop     esi
        ret

        public  readNotebookStick
readNotebookStick:
        pushad
        cmp     dword ptr joystickActive, 3
        jae     short L22c03
        mov     ah, 84h
        mov     al, 1
        mov     bx, word ptr notebookStick
        mov     dx, 1
        int     15h
        and     eax, 0ffffh
        and     ebx, 0ffffh
        mov     dword ptr joystickX, eax
        mov     dword ptr joystickY, ebx
        jmp     short L22c36
L22c03:
        mov     ah, 84h
        mov     al, 3
        mov     bx, word ptr notebookStick
        mov     dx, 1
        int     15h
        and     eax, 0ffffh
        and     ebx, 0ffffh
        and     edx, 0ffffh
        mov     dword ptr joystickX, eax
        mov     dword ptr joystickY, ebx
        mov     dword ptr joystickThrottle, edx
L22c36:
        popad
        call    readNotebookButtons
        ret

        public  readNotebookButtons
readNotebookButtons:
        pushad
        mov     ah, 84h
        mov     bx, word ptr notebookStick
        mov     dx, 0
        int     15h
        shr     eax, 4
        xor     al, 0fh
        mov     dword ptr joystickButtons, eax
        popad
        ret
_TEXT   ends
        end
