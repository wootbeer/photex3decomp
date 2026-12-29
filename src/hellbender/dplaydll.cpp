/* What is DPLAY.DLL elsewhere: the DirectPlay object that the game talks to. It checks what it gets, and hands each call on to the
   object of a service (DPWSOCK.DLL, DPSERIAL.DLL, DPSOCKET.DLL), which lie in the game's folder "system".
   Microsoft's own code, it seems, that was compiled into the game with these places changed; written again here from the program */
#include "dplaydll.h"

extern "C" {
KNOWNSERVICE knownServices[32];

int knownServiceCount = 0;
GUID networkService = { 0x8cab4650, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID ipxService = { 0x8cab4651, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID modemService = { 0x8cab4652, 0xb1b6, 0x11ce, { 0x92, 0x0c, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };
GUID internetService = { 0x67f75620, 0x575e, 0x11cf, { 0xaa, 0xf9, 0x00, 0xaa, 0x00, 0x6c, 0x49, 0x72 } };

HRESULT WINAPI DirectPlayCreate(GUID *service, IDirectPlay **object, void *outer)
{
    int i;
    HRESULT result;

    if (outer)
        return CLASS_E_NOAGGREGATION;
    if (!CAN_WRITE(object, 4) || !CAN_WRITE(service, sizeof(GUID)))
        return E_INVALIDARG;
    if (!knownServiceCount)
        DirectPlayEnumerate(0, 0);
    for (i = 0;; i++) {
        if (i >= knownServiceCount)
            return DPERR_UNAVAILABLE;
        if (!memcmp(&knownServices[i].id, service, sizeof(GUID)))
            break;
    }
    __try {
        result = createDirectPlay(service, object, knownServices[i].file);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        result = DPERR_EXCEPTION;
        *object = 0;
    }
    return result;
}

int hexDigit(char *digit)
{
    if (*digit >= '0' && *digit <= '9')
        return *digit - '0';
    if (*digit >= 'a' && *digit <= 'f')
        return *digit - 'a' + 10;
    if (*digit >= 'A' && *digit <= 'F')
        return *digit - 'A' + 10;
    return 0;
}

/* "{", then 32 digits, the bytes as they lie in memory */
void textToGuid(char *text, GUID *id)
{
    unsigned i, j;

    for (i = 0, j = 1; i < sizeof(GUID); i++, j += 2)
        ((BYTE *)id)[i] = hexDigit(&text[j + 1]) + (hexDigit(&text[j]) << 4);
}

void guidToText(GUID *id, char *text)
{
    unsigned i;
    char *at;

    at = text;
    *at++ = '{';
    for (i = 0; i < sizeof(GUID); i++) {
        wsprintf(at, "%2x", ((BYTE *)id)[i]);
        if (at[0] == ' ')
            at[0] = '0';
        if (at[1] == ' ')
            at[1] = '0';
        at += 2;
    }
    text[33] = '}';
    text[34] = 0;
}

/* The services whose DLL is there, and those that the file names */
HRESULT WINAPI DirectPlayEnumerate(LPDPENUMDPCALLBACK callback, void *context)
{
    BOOL more = TRUE;
    HRESULT result = 0;
    FILE *f;
    int i, count;
    char *newline;

    knownServiceCount = 0;
    if (!callback)
        return E_FAIL;
    if (f = fopen(".\\system\\dpwsock.dll", "r")) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5046ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpwsock.dll");
        lstrcpy(knownServices[knownServiceCount].name, "WinSock TCP Connection");
        knownServices[knownServiceCount].id = networkService;
        __try {
            more = callback(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = DPERR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpserial.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5246ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpserial.dll");
        lstrcpy(knownServices[knownServiceCount].name, "Modem Connection");
        knownServices[knownServiceCount].id = modemService;
        __try {
            more = callback(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = DPERR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpwsock.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "5146ab8cb6b1ce11920c00aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpwsock.dll");
        lstrcpy(knownServices[knownServiceCount].name, "WinSock IPX Connection");
        knownServices[knownServiceCount].id = ipxService;
        __try {
            more = callback(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = DPERR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpsocket.dll", "r"))) {
        fclose(f);
        lstrcpy(knownServices[knownServiceCount].idText, "2056f7675e57cf11aaf900aa006c4972");
        lstrcpy(knownServices[knownServiceCount].file, ".\\system\\dpsocket.dll");
        lstrcpy(knownServices[knownServiceCount].name, "Internet (TCP/IP) Connection");
        knownServices[knownServiceCount].id = internetService;
        __try {
            more = callback(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            more = FALSE;
            result = DPERR_EXCEPTION;
        }
        knownServiceCount++;
    }
    if (more && (f = fopen(".\\system\\dpspinfo.txt", "r"))) {
        fscanf(f, "%d\n", &count);
        for (i = 0; i < count && more; i++) {
            fgets(knownServices[knownServiceCount].idText, MAX_PATH, f);
            if (newline = strchr(knownServices[knownServiceCount].idText, '\n'))
                *newline = 0;
            textToGuid(knownServices[knownServiceCount].idText, &knownServices[knownServiceCount].id);
            fgets(knownServices[knownServiceCount].name, MAX_PATH, f);
            if (newline = strchr(knownServices[knownServiceCount].name, '\n'))
                *newline = 0;
            fgets(knownServices[knownServiceCount].file, MAX_PATH, f);
            if (newline = strchr(knownServices[knownServiceCount].file, '\n'))
                *newline = 0;
            __try {
                more = callback(&knownServices[knownServiceCount].id, knownServices[knownServiceCount].name, 1, 1, context);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                more = FALSE;
                result = DPERR_EXCEPTION;
            }
            knownServiceCount++;
        }
        fclose(f);
    }
    return result;
}
}
