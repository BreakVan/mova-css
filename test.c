#include "setup.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <assert.h>
static char *narrow(const wchar_t *w) {
    static char out[4][4096];
    static int k;
    char *d = out[k++ % 4];
    int i = 0;
    while (*w) {
        d[i++] = *w == '\\' ? '/' : *w;
        w++;
    }
    d[i] = 0;
    return d;
}

DWORD GetFileAttributesW(const wchar_t *w) {
    struct stat s;
    return stat(narrow(w), &s) ? READ_ERROR : S_ISDIR(s.st_mode) ? 16 : 128;
}

int MultiByteToWideChar(DWORD a, DWORD b, const char *s, int c, wchar_t *d, int n) {
    int z = 0;
    while (*s && z < n - 1 && (c < 0 || z < c)) {
        *d++ = *s++;
        z++;
    }
    *d = 0;
    return z;
}

HANDLE CreateFileW(const wchar_t *w, DWORD access, DWORD share, HANDLE a, DWORD mode,
    DWORD flags, HANDLE b) {
    FILE *f = fopen(narrow(w), mode == 1 ? "wbx" : "rb");
    return f ? f : (HANDLE) - 1;
}

DWORD GetFileSize(HANDLE f, DWORD *hi) {
    fseek(f, 0, 2);
    DWORD n = ftell(f);
    rewind(f);
    return n;
}

int ReadFile(HANDLE f, HANDLE b, DWORD n, DWORD *r, HANDLE a) {
    *r = fread(b, 1, n, f);
    return 1;
}

int WriteFile(HANDLE f, const void *b, DWORD n, DWORD *r, HANDLE a) {
    *r = fwrite(b, 1, n, f);
    return 1;
}

int CloseHandle(HANDLE f) {
    return !fclose(f);
}

int FlushFileBuffers(HANDLE f) {
    return !fflush(f);
}

int CreateDirectoryW(const wchar_t *w, HANDLE a) {
    return !mkdir(narrow(w), 0700);
}

int DeleteFileW(const wchar_t *w) {
    return !unlink(narrow(w));
}

int MoveFileW(const wchar_t *a, const wchar_t *b) {
    return !exists(b) && !rename(narrow(a), narrow(b));
}

int MessageBoxW(HANDLE a, const wchar_t *b, const wchar_t *c, DWORD flags) {
    return 1;
}

void ExitProcess(DWORD n) {
    exit(n);
}

HANDLE FindFirstFileW(const wchar_t *path, HANDLE fd) {
    return (HANDLE) - 1;
}

int FindNextFileW(HANDLE h, HANDLE fd) {
    return 0;
}

int FindClose(HANDLE h) {
    return 1;
}

int lstrcmpiW(const wchar_t *a, const wchar_t *b) {
    return strcmp(narrow(a), narrow(b));
}

int main() {
    joinPath(root, L"Steam", L"");
    assert(searchLibraries());
    assert(!strcmp(narrow(game), "D:/Library/steamapps/common/Counter-Strike Source"));
    gameFound = 1;
    wchar_t legacy[PATH_CAPACITY];
    joinPath(legacy, game, L"\\cstrike\\resource");
    assert(ensureDirectory(legacy));
    joinPath(legacy, game, L"\\cstrike\\resource\\cstrike_english.txt");
    assert(writeFile(legacy, (BYTE *) "old", 3));
    inspectInstallation();
    assert(!hasConflict && !verifiedFiles && !managedFiles);
    assert(applyChanges(0));
    assert(verifiedFiles == FILE_COUNT);
    assert(!applyChanges(0));
    assert(applyChanges(1));
    inspectInstallation();
    assert(!managedFiles && !exists(targetPaths[0]) && !exists(targetPaths[1])
    && !exists(targetPaths[2]));

    assert(writeFile(stagingPaths[1], (BYTE *) "blocked", 7));
    assert(!applyChanges(0));
    assert(!exists(targetPaths[0]));
    DeleteFileW(stagingPaths[1]);
    assert(applyChanges(0));
    assert(DeleteFileW(targetPaths[0]) && writeFile(targetPaths[0], (BYTE *) "user",
        4));
    assert(!applyChanges(1));
    assert(textEqual(translationStatus(), tr(MSG_CONFLICT)));
    assert(readFile(targetPaths[0], fileBuffer) == 4);
    assert(readFile(legacy, fileBuffer) == 3 && asciiEqual(fileBuffer, "old"));
    assert(DeleteFileW(targetPaths[0]));
    assert(applyChanges(1));
    assert(!exists(targetPaths[1]) && !exists(targetPaths[2]));
    // Check the status shown by the UI without starting a Windows dialog.
    inspectInstallation();
    for (language = LANG_RU; language <= LANG_EN; language++) {
        assert(textEqual(translationStatus(), tr(MSG_NOT_INSTALLED)));
        assert(applyChanges(0));
        assert(textEqual(translationStatus(), tr(MSG_INSTALLED)));
        assert(applyChanges(1));
        inspectInstallation();
    }
    language = LANG_BE;

    for (language = 0; language < 3; language++) {
        inspectInstallation();
        assert(textLength(report) > 30);
    }

    joinPath(vpath, game, L"\\hl2\\test_dir.vpk");
    readVpk(vpath);
    assert(serverHits == 3 && FILE_COUNT == 3 && matchCount == 3);
    assert(applyChanges(0) && verifiedFiles == 3);
    assert(applyChanges(1));

    joinPath(vpath, game, L"\\hl2\\second_dir.vpk");
    readVpk(vpath);
    assert(matchCount == 4);
    joinPath(loc, game, L"\\\\hl2\\\\servers");
    assert(ensureDirectory(loc));
    joinPath(temp, loc, L"\\\\serverbrowser_english.txt");
    const char sample[] = "\"lang\" { \"Tokens\" { \"s_custom\" \"Unknown value\" \"s_tab\" \"Favorites\" \"s_file\" \"Downloading %s1\" } }";
    assert(writeFile(temp, (const BYTE *) sample, sizeof sample - 1));
    cachedGamePath[0] = 0;
    inspectInstallation();
    assert(hasKey(out[2], L"Unknown value") && hasKey(out[2], L"s_tab")
    && hasKey(out[2], L"Спампоўванне %s1"));
    assert(applyChanges(0) && matchesPayload(2, targetPaths[2]) && applyChanges(1)
    && !exists(targetPaths[2]));
    assert(hasKey(out[0], L"ЗНАЙСЦІ СЕРВЕРЫ"));
    assert(hasKey(out[0], L"Фіксаваць радар"));
    puts("PASS: VPK embedded, numbered archive, preload, untranslated retention, server labels");
    puts("PASS: secondary library, install/uninstall, conflict, modified files, missing file, 3 report languages");
}

int SetFilePointerEx(HANDLE f, INT_PTR pos, INT_PTR *unused, DWORD method) {
    return fseek(f, pos, 0) == 0;
}
