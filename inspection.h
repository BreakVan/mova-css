#pragma once

static void scanCustomFolders(const wchar_t *where) {
    struct {
        DWORD fields[11];
        wchar_t file[260], shortname[14];
    } fd;
    joinPath(temp, where, L"\\*");
    HANDLE h = FindFirstFileW(temp, &fd);
    if (h == (HANDLE)-1) {
        return;
    }
    do {
        if (!(fd.fields[0] & 16) || fd.file[0] == '.' || !lstrcmpiW(fd.file, TARGET)) {
            continue;
        }
        joinPath(path, where, L"\\");
        joinPath(candidate, path, fd.file);
        joinPath(path, candidate, L"\\resource");
        for (int i = 0; i < 3; i++) {
            joinPath(temp, path, resources[i].filename);
            if (isFile(temp)) {
                otherTranslations++;
                reportLine(temp);
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void inspectResourceFolder(const wchar_t *sub) {
    joinPath(path, game, sub);
    for (int i = 0; i < 3; i++) {
        joinPath(temp, path, resources[i].filename);
        joinPath(candidate, temp, L".cssby-original");
        joinPath(folder, temp, L".cssby-absent");
        if (isFile(temp)) {
            if (exists(candidate) || exists(folder)) {
                appendReport(L"[+] ");
            }
            reportLine(temp);
        }
    }
}

// Refuse a missing game root or redirected output folders before writing.
static int checkFolders(void) {
    static const wchar_t *const dirs[] = {L"\\cstrike",
                                          L"\\platform",
                                          L"\\platform\\servers",
                                          L"\\platform\\resource",
                                          L"\\hl2",
                                          L"\\hl2\\resource",
                                          L"\\cstrike\\cfg",
                                          L"\\cstrike\\custom",
                                          L"\\cstrike\\custom\\" TARGET,
                                          L"\\cstrike\\custom\\" TARGET L"\\resource",
                                          L"\\cstrike\\custom\\" TARGET L"\\servers",
                                          L"\\cstrike\\custom\\" TARGET L"\\maps",
                                          L"\\cstrike\\custom\\" TARGET L"\\scripts",
                                          L"\\cstrike\\custom\\" TARGET L"\\materials",
                                          L"\\cstrike\\custom\\" TARGET L"\\materials\\console"};
    if (!isDirectory(game)) {
        reportLine(game);
        return 0;
    }
    for (unsigned j = 0; j < sizeof dirs / sizeof dirs[0]; j++) {
        if (!joinPath(path, game, dirs[j]) || ((j < 6 || exists(path)) && !isDirectory(path))) {
            reportLine(path);
            return 0;
        }
    }
    joinPath(path, game, L"\\cstrike\\gameinfo.txt");
    if (!isFile(path)) {
        reportLine(path);
        return 0;
    }
    return 1;
}

static int missingDictionary;

static void buildTargetPaths(int i) {
    if (i >= MAPS) {
        joinPath(folder, base, L"\\maps");
        joinPath(targetPaths[i], folder, mapNames[i - MAPS]);
    } else if (i == STARTUP_TEXTURE) {
        joinPath(targetPaths[i], base, L"\\materials\\console\\startup_loading.vtf");
    } else if (i == TITLES) {
        joinPath(targetPaths[i], base, L"\\scripts\\titles.txt");
    } else if (i >= PLATFORM_SERVER) {
        joinPath(targetPaths[i], game, extraPaths[i - PLATFORM_SERVER]);
    } else {
        joinPath(targetPaths[i], i == SERVER_TEXT ? servers : resource, resources[i].filename);
    }
    joinPath(backupPaths[i], targetPaths[i], L".cssby-original");
    joinPath(stagingPaths[i], targetPaths[i], L".cssby-new");
    joinPath(absenceMarkers[i], targetPaths[i], L".cssby-absent");
}

// Вызначаем алфавіт паводле ўсталяваных файлаў. Дадатковыя налады на дыску не патрэбныя.
static void detectGameScript(void) {
    for (int i = TITLES; i <= STARTUP_TEXTURE; ++i) {
        buildTargetPaths(i);
        if (fileOwnership(i) <= UNMANAGED || !isFile(targetPaths[i])) {
            continue;
        }
        int index = 7 + i - TITLES;
        DWORD bytes = readFile(targetPaths[i], fileBuffer);
        if (bytes == READ_ERROR) {
            continue;
        }
        int latin = bytes == latinSizes[index];
        int cyrillic = bytes == sizes[index];
        for (DWORD k = 0; k < bytes && (latin || cyrillic); ++k) {
            latin = latin && (BYTE)fileBuffer[k] == latinPacked[index][k];
            cyrillic = cyrillic && (BYTE)fileBuffer[k] == packed[index][k];
        }
        if (latin != cyrillic) {
            gameScript = latin ? LACINKA : CYRILLIC;
            return;
        }
    }
}

static void inspectTarget(int i) {
    buildTargetPaths(i);
    enum Ownership ownership = fileOwnership(i);
    if (exists(stagingPaths[i])) {
        hasConflict = 1;
        reportLine(stagingPaths[i]);
    }
    // Only manage these files during removal of older installations.
    if (ownership == UNMANAGED && (i == HL_MENU || i == VALVE || (i >= MOTD && i <= OPTIONS))) {
        payload[i] = 0;
        payloadSize[i] = 0;
        return;
    }
    DWORD attributes = GetFileAttributesW(targetPaths[i]);
    int present = attributes != READ_ERROR;
    if (present && !regularFileAttributes(attributes)) {
        hasConflict = 1;
        reportLine(targetPaths[i]);
        return;
    }
    if (i >= PLATFORM_SERVER) {
        prepareExtra(i);
    }
    if (!payload[i]) {
        if (ownership != UNMANAGED) {
            hasConflict = 1;
        }
        if (i == VGUI || i == PLATFORM || i == CHAT) {
            missingDictionary = 1;
            reportLine(tr(MSG_DICT_ERROR));
            reportLine(targetPaths[i]);
        }
        return;
    }
    requiredFiles++;
    int ok = present && matchesPayload(i, targetPaths[i]);
    if (i == OPTIONS && ownership == HAS_BACKUP && !ok && isFile(targetPaths[i])) {
        ok = editedOptions();
    }
    if (ownership > UNMANAGED) {
        managedFiles++;
    }
    if (ownership > UNMANAGED && ok) {
        verifiedFiles++;
    }
    int conflict = ownership == UNMANAGED ? !sharedFile(i) : !ok;
    if (ownership == INVALID_MARKER || (present && conflict)) {
        hasConflict = 1;
    }
    const wchar_t *mark = present ? L"[!] " : L"[-] ";
    if (ok) {
        mark = L"[✓] ";
    } else if (ownership == UNMANAGED && sharedFile(i)) {
        mark = L"[+] ";
    }
    appendReport(mark);
    reportLine(targetPaths[i]);
}

static void reportDiagnostics(void) {
    reportLine(L"");
    reportLine(tr(MSG_CONFLICTS));
    scanCustomFolders(custom);
    joinPath(candidate, game, L"\\hl2\\custom");
    joinPath(manual, candidate, L"");
    scanCustomFolders(manual);
    if (!otherTranslations) {
        reportLine(L"—");
    }
    reportLine(L"");
    reportLine(tr(MSG_RESOURCES));
    inspectResourceFolder(L"\\cstrike\\resource");
    inspectResourceFolder(L"\\hl2\\resource");
    inspectResourceFolder(L"\\platform\\resource");
    reportLine(L"");
    appendReport(tr(MSG_ARCHIVES));
    appendReport(L": ");
    reportNumber(archivesRead);
    appendReport(tr(MSG_TEXT));
    appendReport(L": ");
    reportNumber(textFilesRead);
    appendReport(tr(MSG_MATCHED));
    reportNumber(matchCount);
    appendReport(tr(MSG_BROWSER));
    appendReport(L": ");
    reportNumber(serverHits);
}

static void inspectInstallation(void) {
    verifiedFiles = hasConflict = managedFiles = otherTranslations = 0;
    resetReport();
    requiredFiles = missingDictionary = 0;
    if (!gameFound) {
        return;
    }
    if (!checkFolders()) {
        hasConflict = 1;
        reportLine(tr(MSG_PATH_ERROR));
        return;
    }
    joinPath(custom, game, L"\\cstrike\\custom");
    joinPath(base, custom, L"\\" TARGET);
    joinPath(resource, base, L"\\resource");
    if ((exists(custom) && !isDirectory(custom)) || (exists(base) && !isDirectory(base)) ||
        (exists(resource) && !isDirectory(resource))) {
        hasConflict = 1;
    }
    joinPath(servers, base, L"\\servers");
    if (exists(servers) && !isDirectory(servers)) {
        hasConflict = 1;
    }
    detectGameScript();
    prepareTranslations();
    reportLine(game);
    reportLine(L"");
    reportLine(tr(MSG_PACKAGE));
    for (int i = 0; i < FILE_COUNT; i++) {
        inspectTarget(i);
    }
    reportDiagnostics();
}
