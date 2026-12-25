; fury3 408080-408110, furyedit 401000-401090
        .386p
        .387
        .model  flat, c

        extrn   joystickActive:dword
        extrn   joystickButtons:dword
        extrn   joystickThrottle:dword
        extrn   joystickX:dword
        extrn   joystickY:dword

        .code

; Counts how long each axis takes to discharge, without Windows' help. The throttle is the second stick's y axis
readJoystickPort proc uses esi edi
        pushad
        mov     ecx, 5000
        xor     ebx, ebx
        mov     edx, 201h
        mov     ah, 3
        cmp     joystickActive, 3
        jb      start
        or      ah, 8
start:
        out     dx, al
        jmp     short again
again:
        in      al, dx
        test    al, 1
        jnz     noX
        test    ah, 1
        jz      noX
        mov     esi, ebx
        and     ah, 0FEh
        jz      done
noX:
        test    al, 2
        jnz     noY
        test    ah, 2
        jz      noY
        mov     edi, ebx
        and     ah, 0FDh
        jz      done
noY:
        test    al, 8
        jnz     noThrottle
        test    ah, 8
        jz      noThrottle
        mov     ebp, ebx
        and     ah, 0F7h
        jz      done
noThrottle:
        inc     ebx
        loop    again
done:
        mov     joystickX, esi
        mov     joystickY, edi
        mov     joystickThrottle, ebp
        xor     eax, eax
        in      al, dx
        shr     eax, 4
        xor     al, 15
        mov     joystickButtons, eax
        popad
        ret
readJoystickPort endp

readPortButtons proc uses esi edi
        pushad
        mov     edx, 201h
        xor     eax, eax
        in      al, dx
        shr     eax, 4
        xor     al, 15
        mov     joystickButtons, eax
        popad
        ret
readPortButtons endp

        end
