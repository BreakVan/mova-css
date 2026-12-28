/* Mova Source | standalone x64 Windows installer. Compile with 16-bit wchar_t. */
#include "win32.h"
#define PATH_CAPACITY 1024
#define BUFFER_CAPACITY 4194304
#define READ_ERROR ((DWORD) - 1)
enum {
    GAME_TEXT,
    MENU_TEXT,
    SERVER_TEXT,
    PLATFORM_SERVER,
    VGUI,
    PLATFORM,
    HL_MENU,
    VALVE,
    CHAT,
    MOTD,
    MOTD_TEXT,
    OPTIONS,
    TITLES,
    STARTUP_TEXTURE,
    MAPS,
    FILE_COUNT = MAPS + 18
};

#define APP L"Mova Source"
#include "bundle.h"

enum GameScript { CYRILLIC, LACINKA, SCRIPT_COUNT };
static enum GameScript gameScript = CYRILLIC;
static HANDLE win;
static wchar_t root[PATH_CAPACITY], path[PATH_CAPACITY], game[PATH_CAPACITY], lib[PATH_CAPACITY];
static wchar_t msg[4096];
static wchar_t targetPaths[FILE_COUNT][PATH_CAPACITY], backupPaths[FILE_COUNT][PATH_CAPACITY];
static wchar_t stagingPaths[FILE_COUNT][PATH_CAPACITY], absenceMarkers[FILE_COUNT][PATH_CAPACITY];
static wchar_t folder[PATH_CAPACITY], manual[PATH_CAPACITY];
static char fileBuffer[BUFFER_CAPACITY + 1], list[BUFFER_CAPACITY + 1], key[512];
static char value[4096];
static const BYTE *payload[FILE_COUNT];
static DWORD payloadSize[FILE_COUNT];

static int textLength(const wchar_t *s) {
    int i = 0;
    while (s[i]) {
        i++;
    }
    return i;
}

static int joinPath(wchar_t *d, const wchar_t *a, const wchar_t *b) {
    if (textLength(a) + textLength(b) >= PATH_CAPACITY) {
        d[0] = 0;
        return 0;
    }
    while (*a) {
        *d++ = *a++;
    }
    while (*b) {
        *d++ = *b++;
    }
    *d = 0;
    return 1;
}

static int asciiEqual(const char *a, const char *b) {
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

#include "messages.h"
#include "notice.h"
static int confirmChange(int undo) {
    const wchar_t *prompt = tr(undo ? MSG_CONFIRM_REMOVE : MSG_CONFIRM_INSTALL);
    if (textLength(prompt) + textLength(game) >= sizeof msg / sizeof *msg) {
        return 0;
    }
    wchar_t *d = msg;
    while (*prompt) {
        *d++ = *prompt++;
    }
    for (const wchar_t *p = game; *p; ++p) {
        *d++ = *p;
    }
    *d = 0;
    return notice(win, msg, 1) == 6;
}

static void stop(const wchar_t *t) {
    notice(0, t, 0);
    ExitProcess(1);
}

#include "files.h"
#include "steam.h"

static HANDLE instance, logo;

static HANDLE appIcon(int size) {
    return LoadImageW(instance, (const wchar_t *)1, 1, size, size, 0);
}

static HANDLE controls[48], normal, bold, big;
static wchar_t servers[PATH_CAPACITY], base[PATH_CAPACITY], resource[PATH_CAPACITY];
static wchar_t custom[PATH_CAPACITY];
static wchar_t temp[PATH_CAPACITY], candidate[PATH_CAPACITY], backupGame[PATH_CAPACITY];
static wchar_t report[32768];
static size_t reportLength;

static int gameFound, verifiedFiles, hasConflict, managedFiles, otherTranslations;

#define PICK tr(MSG_BROWSE)
#define FAIL tr(MSG_ERROR)
#define TARGET L"MovaSource"
typedef struct {
    const wchar_t *filename;
    const BYTE *start;
    const BYTE *end;
} TranslationResource;

static const TranslationResource resources[3] = {
    [GAME_TEXT] =
        {
            L"\\cstrike_english.txt",
            data0,
            data0 + sizeof(data0) - 2,
        },
    [MENU_TEXT] =
        {
            L"\\gameui_english.txt",
            data1,
            data1 + sizeof(data1) - 2,
        },
    [SERVER_TEXT] =
        {
            L"\\serverbrowser_english.txt",
            data2,
            data2 + sizeof(data2) - 2,
        },
};

static void resetReport(void) {
    reportLength = 0;
    report[0] = 0;
}

static void appendReport(const wchar_t *text) {
    size_t length = textLength(text);
    if (length >= sizeof report / sizeof *report - reportLength) {
        return;
    }
    while (*text) {
        report[reportLength++] = *text++;
    }
    report[reportLength] = 0;
}

static void reportLine(const wchar_t *t) {
    appendReport(t);
    appendReport(L"\r\n");
}

#include "discover.h"
#include "extras.h"
#include "install.h"
#include "ui.h"

#ifdef _MSC_VER
// Use the standard MSVC runtime startup, including security cookie initialization.
int __stdcall wWinMain(void *module, void *previous, wchar_t *command, int show) {
    (void)module;
    (void)previous;
    (void)command;
    (void)show;
#else
void start(void) {
#endif
    HANDLE mutex = CreateMutexW(0, 0, L"Local\\CSS_BY_Setup_240");
    if (!mutex || GetLastError() == 183) {
        stop(tr(MSG_RUNNING));
    }
    OleInitialize(0);
    instance = GetModuleHandleW(0);
    static DWORD dlg[8] = {0x80000800, 0x80000, 0, 0, 0, 0, 0, 0};
    if (DialogBoxIndirectParamW(instance, dlg, 0, dialogProc, 0) == -1) {
        stop(tr(MSG_WINDOW_ERROR));
    }
    ExitProcess(0);
#ifdef _MSC_VER
    return 0;
#endif
}
