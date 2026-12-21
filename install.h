#pragma once

/* Маркер адрознівае новы файл ад файла з рэзервовай копіяй. */
enum Ownership { INVALID_MARKER = -1, UNMANAGED, HAS_BACKUP, NEW_FILE };

static enum Ownership fileOwnership(int i) {
    if (exists(backupPaths[i]) && exists(absenceMarkers[i]))
        return INVALID_MARKER;
    if (exists(backupPaths[i]))
        return isFile(backupPaths[i]) ? HAS_BACKUP : INVALID_MARKER;
    if (!exists(absenceMarkers[i]))
        return UNMANAGED;

    int valid = isFile(absenceMarkers[i]) &&
                readFile(absenceMarkers[i], fileBuffer) == 5 &&
                asciiEqual(fileBuffer, "CSSBY");
    return valid ? NEW_FILE : INVALID_MARKER;
}

static int restoreFile(int i) {
    enum Ownership ownership = fileOwnership(i);
    if (ownership <= UNMANAGED)
        return 0;
    if (exists(targetPaths[i])) {
        if (!matchesPayload(i, targetPaths[i]) || !MoveFileW(targetPaths[i], stagingPaths[i]))
            return 0;
    }
    int ok = ownership == HAS_BACKUP ? MoveFileW(backupPaths[i], targetPaths[i]) : DeleteFileW(absenceMarkers[i]);
    if (exists(stagingPaths[i])) {
        if (!ok)
            MoveFileW(stagingPaths[i], targetPaths[i]);
        else if (!DeleteFileW(stagingPaths[i]))
            return 0;
    }
    return ok;
}

static int installFile(int i) {
    if (!writeFile(stagingPaths[i], payload[i], payloadSize[i]))
        return 0;
    if (!matchesPayload(i, stagingPaths[i])) {
        DeleteFileW(stagingPaths[i]);
        return 0;
    }
    int had = exists(targetPaths[i]);
    int saved = had ? MoveFileW(targetPaths[i], backupPaths[i])
                    : writeFile(absenceMarkers[i], (const BYTE *) "CSSBY", 5);
    if (!saved) {
        DeleteFileW(stagingPaths[i]);
        return 0;
    }
    if (!MoveFileW(stagingPaths[i], targetPaths[i])) {
        DeleteFileW(stagingPaths[i]);
        if (had)
            MoveFileW(backupPaths[i], targetPaths[i]);
        else DeleteFileW(absenceMarkers[i]);
        return 0;
    }
    return matchesPayload(i, targetPaths[i]);
}

static void scanCustomFolders(const wchar_t *where) {
    struct {
        DWORD fields[11];
        wchar_t file[260], shortname[14];
    } fd;
    joinPath(temp, where, L"\\*");
    HANDLE h = FindFirstFileW(temp, &fd);
    if (h == (HANDLE) -1)
        return;
    do {
        if (!(fd.fields[0] & 16) || fd.file[0] == '.' || !lstrcmpiW(fd.file, TARGET))
            continue;
        joinPath(path, where, L"\\");
        joinPath(candidate, path, fd.file);
        joinPath(path, candidate, L"\\resource");
        for (int i = 0; i < FILE_COUNT; i++) {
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
    for (int i = 0; i < FILE_COUNT; i++) {
        joinPath(temp, path, resources[i].filename);
        joinPath(candidate, temp, L".cssby-original");
        joinPath(folder, temp, L".cssby-absent");
        if (isFile(temp)) {
            if (exists(candidate) || exists(folder))
                appendReport(L"[+] ");
            reportLine(temp);
        }
    }
}

static void inspectInstallation(void) {
    verifiedFiles = hasConflict = managedFiles = otherTranslations = 0;
    report[0] = 0;
    if (!gameFound)
        return;
    prepareTranslations();
    joinPath(custom, game, L"\\cstrike\\custom");
    joinPath(base, custom, L"\\" TARGET);
    joinPath(resource, base, L"\\resource");
    if ((exists(custom) && !isDirectory(custom)) || (exists(base) && !isDirectory(base))
        || (exists(resource) && !isDirectory(resource))) hasConflict = 1;
    joinPath(servers, base, L"\\servers");
    if (exists(servers) && !isDirectory(servers))
        hasConflict = 1;
    reportLine(game);
    reportLine(L"");
    reportLine(tr(MSG_PACKAGE));
    for (int i = 0; i < FILE_COUNT; i++) {
        joinPath(targetPaths[i], i == SERVER_TEXT ? servers : resource, resources[i].filename);
        joinPath(backupPaths[i], targetPaths[i], L".cssby-original");
        joinPath(stagingPaths[i], targetPaths[i], L".cssby-new");
        joinPath(absenceMarkers[i], targetPaths[i], L".cssby-absent");
        enum Ownership ownership = fileOwnership(i);
        int ok = matchesPayload(i, targetPaths[i]);
        if (ownership > UNMANAGED)
            managedFiles++;
        if (ownership > UNMANAGED && ok)
            verifiedFiles++;
        if (ownership == INVALID_MARKER || exists(stagingPaths[i]) ||
            (exists(targetPaths[i]) && (ownership == UNMANAGED || !ok)))
            hasConflict = 1;
        appendReport(ok ? L"[OK] " : exists(targetPaths[i]) ? L"[!] " : L"[-] ");
        reportLine(targetPaths[i]);
    }
    reportLine(L"");
    reportLine(tr(MSG_CONFLICTS));
    scanCustomFolders(custom);
    joinPath(candidate, game, L"\\hl2\\custom");
    joinPath(manual, candidate, L"");
    scanCustomFolders(manual);
    if (!otherTranslations)
        reportLine(L"—");
    reportLine(L"");
    reportLine(tr(MSG_RESOURCES));
    inspectResourceFolder(L"\\cstrike\\resource");
    inspectResourceFolder(L"\\hl2\\resource");
    inspectResourceFolder(L"\\platform\\resource");
    reportLine(L"");
    appendReport(L"VPK: ");
    reportNumber(archivesRead);
    appendReport(L"TXT: ");
    reportNumber(textFilesRead);
    appendReport(tr(MSG_MATCHED));
    reportNumber(matchCount);
    appendReport(L"ServerBrowser: ");
    reportNumber(serverHits);
}

static int ensureDirectory(const wchar_t *p) {
    return isDirectory(p) || (!exists(p) && CreateDirectoryW(p, 0) && isDirectory(p));
}

static int applyChanges(int undo) {
    inspectInstallation();
    if (!gameFound || hasConflict)
        return 0;
    if (undo) {
        for (int i = 0; i < FILE_COUNT; i++)
            if (fileOwnership(i) && !restoreFile(i)) return 0;
        return 1;
    }
    if (managedFiles || !ensureDirectory(custom) || !ensureDirectory(base)
        || !ensureDirectory(resource) || !ensureDirectory(servers)) return 0;
    for (int i = 0; i < FILE_COUNT; i++) {
        if (exists(targetPaths[i]) || !installFile(i)) {
            /* Адкат у адваротным парадку, уключна з бягучым файлам. */
            for (int j = i; j >= 0; j--)
                if (fileOwnership(j) > 0) restoreFile(j);
            return 0;
        }
    }
    inspectInstallation();
    return verifiedFiles == FILE_COUNT;
}
