#pragma once

static int exists(const wchar_t *f) {
    return GetFileAttributesW(f) != READ_ERROR;
}

static int regularFileAttributes(DWORD a) {
    return a != READ_ERROR && !(a & 0x410);
}

static int isFile(const wchar_t *f) {
    return regularFileAttributes(GetFileAttributesW(f));
}

static int isDirectory(const wchar_t *f) {
    DWORD a = GetFileAttributesW(f);
    return a != READ_ERROR && (a & 0x410) == 16;
}

static DWORD readFile(const wchar_t *f, char *buf) {
    HANDLE h = CreateFileW(f, 0x80000000, 7, 0, 3, 128, 0);
    if (h == (HANDLE)-1) {
        return READ_ERROR;
    }
    DWORD hi = 0, n = GetFileSize(h, &hi), r = 0;
    int ok = !hi && n <= BUFFER_CAPACITY && ReadFile(h, buf, n, &r, 0) && r == n;
    CloseHandle(h);
    if (!ok) {
        return READ_ERROR;
    }
    buf[n] = 0;
    return n;
}

static int writeFile(const wchar_t *f, const BYTE *b, DWORD n) {
    HANDLE h = CreateFileW(f, 0x40000000, 0, 0, 1, 128, 0);
    if (h == (HANDLE)-1) {
        return 0;
    }
    DWORD r = 0;
    int ok = WriteFile(h, b, n, &r, 0) && n == r && FlushFileBuffers(h);
    CloseHandle(h);
    if (!ok) {
        DeleteFileW(f);
    }
    return ok;
}

static int matchesPayload(int i, const wchar_t *f) {
    if (!isFile(f) || readFile(f, fileBuffer) != payloadSize[i]) {
        return 0;
    }
    for (DWORD j = 0; j < payloadSize[i]; j++) {
        if ((BYTE)fileBuffer[j] != payload[i][j]) {
            return 0;
        }
    }
    return 1;
}
