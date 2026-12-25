#pragma once

#include "words.h"

extern int SetFilePointerEx(HANDLE, INT_PTR, INT_PTR *, DWORD);
#define OUTPUT_CAPACITY 400000
static wchar_t out[3][OUTPUT_CAPACITY];
static wchar_t source[1100000], matchedKeys[512][128];
static wchar_t item[256], val[512];
static const wchar_t *matchedValues[512];
static int matchCount, textFilesRead, archivesRead, serverHits;
static wchar_t cachedGamePath[PATH_CAPACITY], vpath[PATH_CAPACITY], chunk[PATH_CAPACITY];
static wchar_t loc[PATH_CAPACITY];
static BYTE tree[16777216], raw[2100000];

static int asciiLower(int x) {
    return x >= 'A' && x <= 'Z' ? x + 32 : x;
}

static int textEqual(const wchar_t *a, const wchar_t *b) {
    while (*a && asciiLower(*a) == asciiLower(*b)) {
        a++;
        b++;
    }
    return !*a && !*b;
}

static int validTokenName(wchar_t *s) {
    if (!*s || textLength(s) > 125)
        return 0;
    for (; *s; s++) {
        int ch = asciiLower(*s);
        if ((ch < '0' || ch > '9') && (ch < 'a' || ch > 'z') && ch != '_' && ch != '-')
            return 0;
    }
    return 1;
}

static wchar_t *readQuotedString(wchar_t *s, wchar_t *dst, int cap) {
    while (*s && *s != '"') {
        if (s[0] == '/' && s[1] == '/') {
            while (*s && *s != '\n')
                s++;
        } else s++;
    }
    if (!*s)
        return 0;
    s++;
    int n = 0;
    while (*s && *s != '"') {
        if (*s == '\\' && s[1]) {
            if (n < cap - 1) {
                dst[n++] = *s;
            }
            s++;
        }
        if (n < cap - 1) {
            dst[n++] = *s;
        }
        s++;
    }
    if (!*s)
        return 0;
    if (n >= cap - 1)
        n = 0;
    dst[n] = 0;
    return s + 1;
}

static wchar_t *appendText(wchar_t *d, const wchar_t *s) {
    while (*s)
        *d++ = *s++;
    return d;
}

static wchar_t serverKeys[512][128], serverValues[512][512];
static int serverKeyCount;

// Аднаму ключу адпавядае першае супадзенне ў слоўніку.
static void matchTranslation(const wchar_t *token, const wchar_t *english, int server) {
    for (DWORD i = 0; i < sizeof words / sizeof words[0]; i++) {
        if (!textEqual(english, words[i][0]))
            continue;

        if (server)
            serverHits++;
        for (int j = 0; j < matchCount; j++) {
            if (textEqual(matchedKeys[j], token))
                return;
        }
        if (matchCount < 512) {
            *appendText(matchedKeys[matchCount], token) = 0;
            matchedValues[matchCount++] = words[i][1];
        }
        return;
    }
}

static void parseText(DWORD n, int server) {
    if (n < 4 || n > 2097152)
        return;
    int m = 0;
    if (raw[0] == 255 && raw[1] == 254) {
        for (DWORD i = 2; i + 1 < n; i += 2)
            source[m++] = raw[i] | (raw[i + 1] << 8);
    } else m = MultiByteToWideChar(65001, 8, (char *) raw, n, source, 1099999);
    if (m < 1 || m > 1050000)
        return;
    source[m] = 0;
    wchar_t *s = source;
    while ((s = readQuotedString(s, item, 256)))
        if (textEqual(item, L"Tokens")) break;
    if (!s)
        return;
    textFilesRead++;
    while ((s = readQuotedString(s, item, 256)) &&
           (s = readQuotedString(s, val, 512))) {
        if (!validTokenName(item) || !val[0])
            continue;
        if (server && serverKeyCount < 512 && val[textLength(val) - 1] != '\\') {
            appendText(serverKeys[serverKeyCount], item)[0] = 0;
            appendText(serverValues[serverKeyCount++], val)[0] = 0;
        }
        int l = textLength(val);
        while (l && (val[l - 1] == '.' || val[l - 1] == ':' || val[l - 1] == ' '))
            val[--l] = 0;
        wchar_t *v = val;
        while (*v == ' ' || *v == '&')
            v++;
        matchTranslation(item, v, server);
    }
}

static int readAt(const wchar_t *f, INT_PTR pos, BYTE *dst, DWORD n) {
    if (!isFile(f))
        return 0;
    HANDLE h = CreateFileW(f, 0x80000000, 7, 0, 3, 128, 0);
    if (h == (HANDLE) -1)
        return 0;
    DWORD r = 0;
    int ok = SetFilePointerEx(h, pos, 0, 0) && ReadFile(h, dst, n, &r, 0)
        && r == n;
    CloseHandle(h);
    return ok;
}

static DWORD u16(const BYTE *p) {
    return p[0] + 256u * p[1];
}

static DWORD u32(const BYTE *p) {
    return u16(p) + 65536u * u16(p + 2);
}

static char *readVpkString(BYTE **s, BYTE *end) {
    BYTE *b = *s;
    while (*s < end && **s)
        (*s)++;
    if (*s >= end)
        return 0;
    (*s)++;
    return (char *) b;
}

static const char *const filenames[] = {
    "serverbrowser_english",
    "valve_english",
    "gameui_english",
    "vgui_english",
    "platform_english",
    "cstrike_english",
    "vgui2_english",
    "sourceengine_english",
    "servers_english",
    "vgui_controls_english",
    "engine_english",
    "steamui_english",
    "gameui_english_base"
};
#define RESOURCE_NAME_COUNT (sizeof filenames / sizeof filenames[0])

static int serverResource(DWORD index) {
    return asciiEqual(filenames[index], "serverbrowser_english") ||
           asciiEqual(filenames[index], "servers_english");
}

// Пачатак файла можа знаходзіцца ў індэксе, а рэшта — у асобным архіве.
static void loadEntry(const wchar_t *indexPath, const BYTE *prefix, DWORD preload,
                      DWORD archive, DWORD offset, DWORD bytes, DWORD dataStart,
                          DWORD resourceIndex) {
    for (DWORD i = 0; i < preload; i++)
        raw[i] = prefix[i];

    INT_PTR position = offset;
    joinPath(chunk, indexPath, L"");
    if (archive == 0x7fff) {
        position += dataStart;
    } else if (archive < 1000) {
        // Замяняем суфікс _dir.vpk на _NNN.vpk.
        int k = textLength(chunk) - 7;
        chunk[k] = '0' + archive / 100;
        chunk[k + 1] = '0' + archive / 10 % 10;
        chunk[k + 2] = '0' + archive % 10;
    } else {
        return;
    }

    if (!bytes || readAt(chunk, position, raw + preload, bytes))
        parseText(bytes + preload, serverResource(resourceIndex));
}

static void readVpk(const wchar_t *indexPath) {
    BYTE header[12];
    if (!readAt(indexPath, 0, header, 12) || u32(header) != 0x55aa1234)
        return;
    DWORD version = u32(header + 4), treeSize = u32(header + 8), head = version == 1 ? 12 : 28;
    if ((version != 1 && version != 2) || treeSize > sizeof tree)
        return;
    if (!readAt(indexPath, head, tree, treeSize))
        return;

    archivesRead++;
    BYTE *cursor = tree, *end = cursor + treeSize;
    char *extension, *directory, *filename;
    while ((extension = readVpkString(&cursor, end)) && *extension) {
        while ((directory = readVpkString(&cursor, end)) && *directory) {
            int use = asciiEqual(extension, "txt") && (asciiEqual(directory, "resource")
                       || asciiEqual(directory, "servers"));
            while ((filename = readVpkString(&cursor, end)) && *filename) {
                if (end - cursor < 18 || u16(cursor + 16) != 65535)
                    return;
                DWORD pre = u16(cursor + 4), id = u16(cursor + 6);
                DWORD off = u32(cursor + 8), bytes = u32(cursor + 12);
                cursor += 18;
                if (end - cursor < pre)
                    return;
                BYTE *prefix = cursor;
                cursor += pre;
                if (!use || bytes > 2097152 - pre)
                    continue;
                for (DWORD j = 0; j < RESOURCE_NAME_COUNT; j++) {
                    if (asciiEqual(filename, filenames[j]))
                        loadEntry(indexPath, prefix, pre, id, off, bytes, head + treeSize, j);
                }
            }
        }
    }
}

static int hasKey(wchar_t *d, const wchar_t *k) {
    int n = textLength(k);
    for (; *d; d++) {
        if (*d != '"' || !d[1] || asciiLower(d[1]) != asciiLower(k[0]))
            continue;
        int i = 0;
        while (i < n && asciiLower(d[i + 1]) == asciiLower(k[i]))
            i++;
        if (i == n && d[i + 1] == '"')
            return 1;
    }
    return 0;
}

static void scanGameResources(void) {
    static const wchar_t *const dirs[] = {L"\\platform", L"\\hl2", L"\\cstrike"};
    for (int i = 0; i < 3; i++) {
        joinPath(loc, game, dirs[i]);
        for (int sub = 0; sub < 2; sub++) {
            for (DWORD j = 0; j < RESOURCE_NAME_COUNT; j++) {
                decodeUtf8(filenames[j], folder);
                joinPath(temp, loc, sub ? L"\\servers\\" : L"\\resource\\");
                joinPath(candidate, temp, folder);
                joinPath(vpath, candidate, L".txt");
                joinPath(temp,vpath,L".cssby-original");
                if(isFile(temp))joinPath(vpath,temp,L"");
                if (!isFile(vpath))
                    continue;
                DWORD n = readFile(vpath, fileBuffer);
                if (n > 2097152)
                    continue;
                for (DWORD t = 0; t < n; t++)
                    raw[t] = fileBuffer[t];
                parseText(n, serverResource(j));
            }
        }

        struct {
            DWORD fields[11];
            wchar_t file[260], shortname[14];
        } fd;
        joinPath(temp, loc, L"\\*_dir.vpk");
        HANDLE h = FindFirstFileW(temp, &fd);
        if (h != (HANDLE) -1) {
            do {
                joinPath(temp, loc, L"\\");
                joinPath(vpath, temp, fd.file);
                readVpk(vpath);
            } while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
}

static wchar_t *appendToken(wchar_t *cursor, const wchar_t *key, const wchar_t *value) {
    cursor = appendText(cursor, L"\t\"");
    cursor = appendText(cursor, key);
    cursor = appendText(cursor, L"\"\t\"");
    cursor = appendText(cursor, value);
    cursor = appendText(cursor, L"\"\r\n");
    *cursor = 0;
    return cursor;
}

// Захоўваем зыходны тэкст, калі ў слоўніку няма перакладу.
static const wchar_t *serverTranslation(int index) {
    for (int j = 0; j < matchCount; j++) {
        if (textEqual(matchedKeys[j], serverKeys[index]))
            return matchedValues[j];
    }
    return serverValues[index];
}

static void buildTranslation(int index) {
    const BYTE *sourceStart = resources[index].start;
    const BYTE *sourceEnd = resources[index].end;
    wchar_t *buffer = out[index];
    wchar_t *cursor = buffer;
    for (const BYTE *p = sourceStart; p + 1 < sourceEnd; p += 2)
        *cursor++ = u16(p);

    // Адкрываем блокі lang і Tokens для дадатковых радкоў.
    for (int level = 0; level < 2; level++) {
        while (cursor > buffer && cursor[-1] != '}')
            cursor--;
        if (cursor > buffer)
            cursor--;
    }
    *cursor = 0;

    int server = index == SERVER_TEXT;
    int rows = server ? serverKeyCount : matchCount;
    for (int row = 0; row < rows; row++) {
        const wchar_t *key = server ? serverKeys[row] : matchedKeys[row];
        if (hasKey(buffer, key))
            continue;
        const wchar_t *value = server ? serverTranslation(row) : matchedValues[row];
        if (cursor - buffer + textLength(value) + textLength(key) + 32 >= OUTPUT_CAPACITY)
            break;
        cursor = appendToken(cursor, key, value);
    }

    cursor = appendText(cursor, L"\t}\r\n}\r\n");
    *cursor = 0;
    payload[index] = (const BYTE *)buffer;
    payloadSize[index] = sizeof(wchar_t) * (cursor - buffer);
}

static void prepareTranslations(void) {
    if (!game[0] || textEqual(cachedGamePath, game))
        return;
    joinPath(cachedGamePath, game, L"");
    serverKeyCount = textFilesRead = matchCount = archivesRead = serverHits = 0;
    scanGameResources();
    for (int i = 0; i < 3; i++)
        buildTranslation(i);
}

static void reportNumber(int n) {
    wchar_t z[12];
    int j = 11;
    z[j] = 0;
    do {
        z[--j] = '0' + n % 10;
        n /= 10;
    } while (n);
    reportLine(z + j);
}
