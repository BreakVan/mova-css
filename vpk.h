#pragma once

static int readAt(const wchar_t *f, INT_PTR pos, BYTE *dst, DWORD n) {
    if (!isFile(f)) {
        return 0;
    }
    HANDLE h = CreateFileW(f, 0x80000000, 7, 0, 3, 128, 0);
    if (h == (HANDLE)-1) {
        return 0;
    }
    DWORD r = 0;
    int ok = SetFilePointerEx(h, pos, 0, 0) && ReadFile(h, dst, n, &r, 0) && r == n;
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
    while (*s < end && **s) {
        (*s)++;
    }
    if (*s >= end) {
        return 0;
    }
    (*s)++;
    return (char *)b;
}

static const char *const filenames[] = {
    "serverbrowser_english", "valve_english",         "gameui_english", "vgui_english",
    "platform_english",      "cstrike_english",       "vgui2_english",  "sourceengine_english",
    "servers_english",       "vgui_controls_english", "engine_english", "steamui_english",
    "gameui_english_base"};
#define RESOURCE_NAME_COUNT (sizeof filenames / sizeof filenames[0])

static int serverResource(DWORD index) {
    return asciiEqual(filenames[index], "serverbrowser_english") ||
           asciiEqual(filenames[index], "servers_english");
}

// Пачатак файла можа знаходзіцца ў індэксе, а рэшта — у асобным архіве.
static void loadEntry(const wchar_t *indexPath, const BYTE *prefix, DWORD preload, DWORD archive,
                      DWORD offset, DWORD bytes, DWORD dataStart, DWORD resourceIndex) {
    for (DWORD i = 0; i < preload; i++) {
        raw[i] = prefix[i];
    }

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

    if (!bytes || readAt(chunk, position, raw + preload, bytes)) {
        parseText(bytes + preload, serverResource(resourceIndex));
    }
}

static void readVpk(const wchar_t *indexPath) {
    BYTE header[12];
    if (!readAt(indexPath, 0, header, 12) || u32(header) != 0x55aa1234) {
        return;
    }
    DWORD version = u32(header + 4), treeSize = u32(header + 8), head = version == 1 ? 12 : 28;
    if ((version != 1 && version != 2) || treeSize > sizeof tree) {
        return;
    }
    if (!readAt(indexPath, head, tree, treeSize)) {
        return;
    }

    archivesRead++;
    BYTE *cursor = tree, *end = cursor + treeSize;
    char *extension, *directory, *filename;
    while ((extension = readVpkString(&cursor, end)) && *extension) {
        while ((directory = readVpkString(&cursor, end)) && *directory) {
            int use = asciiEqual(extension, "txt") &&
                      (asciiEqual(directory, "resource") || asciiEqual(directory, "servers"));
            while ((filename = readVpkString(&cursor, end)) && *filename) {
                if (end - cursor < 18 || u16(cursor + 16) != 65535) {
                    return;
                }
                DWORD pre = u16(cursor + 4), id = u16(cursor + 6);
                DWORD off = u32(cursor + 8), bytes = u32(cursor + 12);
                cursor += 18;
                if (end - cursor < pre) {
                    return;
                }
                BYTE *prefix = cursor;
                cursor += pre;
                if (!use || bytes > 2097152 - pre) {
                    continue;
                }
                for (DWORD j = 0; j < RESOURCE_NAME_COUNT; j++) {
                    if (asciiEqual(filename, filenames[j])) {
                        loadEntry(indexPath, prefix, pre, id, off, bytes, head + treeSize, j);
                    }
                }
            }
        }
    }
}
