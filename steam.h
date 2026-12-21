#pragma once

/* Read quoted VDF tokens, including escaped drive paths. */
static char *readToken(char *s, char *out, int cap) {
    while (*s && *s != '"') {
        if (s[0] == '/' && s[1] == '/') {
            while (*s && *s != '\n')
                s++;
        } else s++;
    }
    if (!*s)
        return 0;
    s++;
    int i = 0;
    while (*s && *s != '"') {
        if (*s == '\\' && (s[1] == '\\' || s[1] == '"'))
            s++;
        if (i < cap - 1)
            out[i++] = *s;
        else return 0;
        s++;
    }
    if (!*s)
        return 0;
    out[i] = 0;
    return s + 1;
}

static char *findField(char *s, const char *k) {
    while ((s = readToken(s, key, sizeof key)))
        if (asciiEqual(key, k)) return readToken(s, value, sizeof value);
    return 0;
}

static int decodeUtf8(const char *v, wchar_t *d) {
    return MultiByteToWideChar(65001, 8, v, -1, d, PATH_CAPACITY) > 0;
}

static int checkLibrary(const wchar_t *library) {
    if (!joinPath(path, library, L"\\steamapps\\appmanifest_240.acf") || readFile(path,
        fileBuffer) == READ_ERROR) return 0;
    if (!findField(fileBuffer, "appid") || !asciiEqual(value, "240") || !findField(fileBuffer,
        "installdir") || !value[0]) return 0;
    for (char *s = value; *s; s++)
        if (*s == '/' || *s == '\\' || *s == ':' || *s == '.') return 0;
    if (!decodeUtf8(value, folder) || !joinPath(path, library, L"\\steamapps\\common\\")
        || !joinPath(game, path, folder) || textLength(game) > 170) return 0;
    return joinPath(path, game, L"\\cstrike\\gameinfo.txt") && isFile(path);
}

static int searchLibraries(void) {
    if (!root[0] || textLength(root) > 190)
        return 0;
    if (checkLibrary(root))
        return 1;
    if (!joinPath(path, root, L"\\steamapps\\libraryfolders.vdf") || readFile(path,
        list) == READ_ERROR) return 0;
    char *s = list;
    while ((s = findField(s, "path")))
        if (decodeUtf8(value, lib) && checkLibrary(lib)) return 1;
    return 0;
}

static int findGame(void) {
    DWORD n = sizeof root;
    if (!RegGetValueW((HANDLE) (long long) - 2147483647, L"Software\\Valve\\Steam",
        L"SteamPath", 2, 0, root, &n) && searchLibraries()) return 1;
    n = sizeof root;
    if (!RegGetValueW((HANDLE) (long long) - 2147483646, L"SOFTWARE\\WOW6432Node\\Valve\\Steam",
        L"InstallPath", 2, 0, root, &n) && searchLibraries()) return 1;
    DWORD z = GetEnvironmentVariableW(L"ProgramFiles(x86)", folder, PATH_CAPACITY);
    if (z && z < PATH_CAPACITY && joinPath(root, folder, L"\\Steam") && searchLibraries())
        return 1;
    return 0;
}
