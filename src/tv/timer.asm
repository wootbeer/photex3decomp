; 13530-137d7
        .386p
        .387

        extrn   keys:byte
        extrn   soundTick:near
        extrn   windowsFlag:byte

_DATA   segment dword public use32 'DATA'
        public  oldDivideError
oldDivideError  dd      0
        public  oldDivideErrorSelector
oldDivideErrorSelector dd      0
        public  oldTimer
oldTimer        dd      0
        public  oldTimerSelector
oldTimerSelector dd      0
        public  oldKey
oldKey          dd      0
        public  oldKeySelector
oldKeySelector  dd      0
        public  timerRunning
timerRunning    dd      0
        public  timerTicks
timerTicks      dd      0
        public  biosTicks
biosTicks       dd      0
        public  interruptedSS
interruptedSS   dd      0
        public  interruptedESP
interruptedESP  dd      0
        public  inTimer
inTimer         dd      0
                dd      1023 dup (0)        ; the stack of the interrupt
        public  timerStackEnd
timerStackEnd   dd      0
_DATA   ends
DGROUP  group   _DATA

_TEXT   segment para public use32 'CODE'
        assume  cs:FLAT, ds:FLAT, es:FLAT, ss:FLAT

        public  startTimer
startTimer:
        push    esi
        push    edi
        mov     al, 34h
        out     43h, al
        xor     al, al
        out     40h, al
        out     40h, al
        mov     ax, 202h
        mov     bl, 0
        int     31h
        mov     dword ptr oldDivideError, edx
        mov     word ptr oldDivideErrorSelector, cx
        push    es
        mov     ax, 3508h
        int     21h
        mov     dword ptr oldTimer, ebx
        mov     word ptr oldTimerSelector, es
        pop     es
        push    es
        mov     ax, 3509h
        int     21h
        mov     dword ptr oldKey, ebx
        mov     word ptr oldKeySelector, es
        pop     es
        mov     edx, offset divideError
        mov     cx, cs
        mov     ax, 203h
        mov     bl, 0
        int     31h
        push    ds
        mov     edx, offset timerInterrupt
        mov     ax, cs
        mov     ds, ax
        mov     ax, 2508h
        int     21h
        pop     ds
        push    ds
        mov     edx, offset keyInterrupt
        mov     ax, cs
        mov     ds, ax
        mov     ax, 2509h
        int     21h
        pop     ds
        cmp     dword ptr windowsFlag, 0
        je      short L135c6
        mov     al, 34h
        out     43h, al
        xor     al, al
        out     40h, al
        mov     al, 8
        out     40h, al
L135c6:
        mov     dword ptr timerRunning, 1
        pop     edi
        pop     esi
        ret

        public  stopTimer
stopTimer:
        push    esi
        push    edi
        mov     al, 34h
        out     43h, al
        xor     al, al
        out     40h, al
        out     40h, al
        test    dword ptr timerRunning, 0ffffffffh
        je      short L1362e
        mov     edx, dword ptr oldDivideError
        mov     cx, word ptr oldDivideErrorSelector
        mov     ax, 203h
        mov     bl, 0
        int     31h
        push    ds
        mov     edx, dword ptr oldTimer
        mov     ax, word ptr oldTimerSelector
        mov     ds, ax
        mov     ax, 2508h
        int     21h
        pop     ds
        push    ds
        mov     edx, dword ptr oldKey
        mov     ax, word ptr oldKeySelector
        mov     ds, ax
        mov     ax, 2509h
        int     21h
        pop     ds
L1362e:
        pop     edi
        pop     esi
        ret

        public  divideError
divideError:
        push    eax
        mov     eax, dword ptr [esp + 10h]
        cmp     word ptr [eax], 0fbf7h
        pop     eax
        je      short L13652
        mov     ax, DGROUP
        mov     ds, ax
        push    dword ptr oldDivideErrorSelector
        push    dword ptr oldDivideError
        retf
L13652:
        add     dword ptr [esp + 0ch], 2
        or      eax, edx
        je      short L1366b
        xor     edx, ebx
        js      short L13666
        mov     eax, 7fffffffh
        jmp     short L1366b
L13666:
        mov     eax, 80000000h
L1366b:
        retf

        public  timerInterrupt
timerInterrupt:
        cld
        push    ds
        push    eax
        mov     ax, DGROUP
        mov     ds, ax
        pushad
        push    es
        push    fs
        push    gs
        mov     eax, 418h
        test    byte ptr [eax], 8
        je      short L1368d
        mov     byte ptr keys[19h], 1
L1368d:
        and     byte ptr [eax], 0f7h
        cmp     dword ptr inTimer, 0
        jne     short L136de
        mov     dword ptr inTimer, 1
        mov     word ptr interruptedSS, ss
        mov     dword ptr interruptedESP, esp
        mov     ax, ds
        mov     es, ax
        cli
        mov     ss, ax
        mov     esp, offset timerStackEnd
        sti
        call    soundTick
        cli
        mov     ss, word ptr interruptedSS
        mov     esp, dword ptr interruptedESP
        sti
        mov     dword ptr inTimer, 0
L136de:
        pop     gs
        pop     fs
        pop     es
        popad
        cmp     dword ptr windowsFlag, 0
        je      short L13710
        inc     dword ptr timerTicks
        mov     al, 20h
        out     20h, al
        inc     dword ptr biosTicks
        cmp     dword ptr biosTicks, 10h
        jb      short L13717
        mov     dword ptr biosTicks, 0
L13710:
        pushfd
        call    fword ptr oldTimer
L13717:
        pop     eax
        pop     ds
        iretd

        public  readTimer
readTimer:
        push    esi
        push    edi
        cmp     dword ptr windowsFlag, 0
        je      short L1373b
        mov     eax, dword ptr timerTicks
        mov     ebx, 120000h
        imul    ebx
        mov     ebx, 240h
        idiv    ebx
        pop     edi
        pop     esi
        ret
L1373b:
        pushf
        cli
        mov     eax, 46ch
        mov     eax, dword ptr [eax]
        shl     eax, 10h
        mov     al, 0d2h
        out     43h, al
        in      al, 40h
        mov     ah, al
        in      al, 40h
        xchg    al, ah
        not     ax
        popf
        pop     edi
        pop     esi
        ret

        public  keyInterrupt
keyInterrupt:
        push    ds
        push    eax
        push    ebx
        mov     ax, DGROUP
        mov     ds, ax
        in      al, 60h
        mov     ah, al
        cmp     al, 0ffh
        je      short L13787
        and     al, 7fh
        je      short L13787
        cmp     al, 53h
        ja      short L13787
        movzx   ebx, al
        rol     ah, 1
        and     ah, 1
        xor     ah, 1
        mov     byte ptr keys[ebx], ah
L13787:
        pushfd
        call    fword ptr oldKey
        pop     ebx
        pop     eax
        pop     ds
        iretd

        public  clearKeyBuffer
clearKeyBuffer:
        push    esi
        push    edi
L13794:
        mov     ah, 1
        int     16h
        je      short L137a0
        xor     ah, ah
        int     16h
        jmp     short L13794
L137a0:
        mov     eax, 417h
        and     byte ptr [eax], 0dfh
        pop     edi
        pop     esi
        ret

        public  readKey
readKey:
        xor     eax, eax
        int     16h
        and     eax, 0ffh
        ret

        public  readScanCode
readScanCode:
        xor     eax, eax
        int     16h
        mov     al, ah
        and     eax, 0ffh
        ret

        public  keyWaiting
keyWaiting:
        push    esi
        push    edi
        mov     ah, 1
        int     16h
        setne   al
        and     eax, 0ffh
        pop     edi
        pop     esi
        ret

; The timer goes on by itself: nothing to do while waiting
        public  waitIdle
waitIdle:
        push    esi
        push    edi
        pop     edi
        pop     esi
        ret
_TEXT   ends
        end
