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

static int recoveryNeeded;

static int editedOptions(void) {
    DWORD n=readFile(targetPaths[OPTIONS],fileBuffer);
    return n!=READ_ERROR && n>=16 && changeLabel(n,"\"#Mova_ClanTag\"","\"Clan Tag\"");
}

// Keep every translated file until all originals are back in place.
static int restoreSet(const int *selected) {
    int staged[FILE_COUNT]={0}, restored[FILE_COUNT]={0};
    int owner[FILE_COUNT]={0}, edited=0;
    for (int i=0;i<FILE_COUNT;i++) {
        if (!selected[i]) continue;
        owner[i]=fileOwnership(i);
        if (owner[i]<=UNMANAGED || exists(stagingPaths[i])) goto rollback;
        if (!exists(targetPaths[i])) continue;
        if (!matchesPayload(i,targetPaths[i])) {
            if (i!=OPTIONS || owner[i]!=HAS_BACKUP || !isFile(targetPaths[i]) ||
                !editedOptions()) goto rollback;
            edited=1;
        }
        if (!MoveFileW(targetPaths[i],stagingPaths[i])) goto rollback;
        staged[i]=1;
    }
    for (int i=0;i<FILE_COUNT;i++) {
        if (owner[i]!=HAS_BACKUP || (i==OPTIONS && edited)) continue;
        if (!MoveFileW(backupPaths[i],targetPaths[i])) goto rollback;
        restored[i]=1;
    }
    // Preserve user edits when removing an older installation.
    if (edited) {
        DWORD n=readFile(stagingPaths[OPTIONS],fileBuffer);
        if (n==READ_ERROR) goto rollback;
        DWORD size=changeLabel(n,"\"#Mova_ClanTag\"","\"Clan Tag\"");
        if (!size || !writeFile(targetPaths[OPTIONS],(const BYTE*)options,size)) goto rollback;
    }
    for (int i=0;i<FILE_COUNT;i++) {
        if (owner[i]==NEW_FILE && !DeleteFileW(absenceMarkers[i])) recoveryNeeded=1;
        if (staged[i] && !DeleteFileW(stagingPaths[i])) recoveryNeeded=1;
    }
    if (edited && !DeleteFileW(backupPaths[OPTIONS])) recoveryNeeded=1;
    return !recoveryNeeded;
rollback:
    for (int i=FILE_COUNT-1;i>=0;i--) {
        if (restored[i] && !MoveFileW(targetPaths[i],backupPaths[i])) recoveryNeeded=1;
        if (staged[i] && !MoveFileW(stagingPaths[i],targetPaths[i])) recoveryNeeded=1;
    }
    return 0;
}

static int installFile(int i,int *owned) {
    if (!writeFile(stagingPaths[i], payload[i], payloadSize[i])) return 0;
    if (matchesPayload(i,stagingPaths[i])) {
        int had=exists(targetPaths[i]);
        if (had ? (sharedFile(i) && isFile(targetPaths[i]) && MoveFileW(targetPaths[i],backupPaths[i]))
                : writeFile(absenceMarkers[i],(const BYTE*)"CSSBY",5)) {
            *owned=1;
            if (MoveFileW(stagingPaths[i],targetPaths[i])) return matchesPayload(i,targetPaths[i]);
        }
    }
    if (!DeleteFileW(stagingPaths[i])) recoveryNeeded=1;
    return 0;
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
            if (exists(candidate) || exists(folder))
                appendReport(L"[+] ");
            reportLine(temp);
        }
    }
}

// Refuse a missing game root or redirected output folders before writing.
static int checkFolders(void) {
    static const wchar_t *const dirs[] = {
        L"\\cstrike", L"\\platform", L"\\platform\\servers", L"\\platform\\resource",
        L"\\hl2", L"\\hl2\\resource", L"\\cstrike\\cfg", L"\\cstrike\\custom",
        L"\\cstrike\\custom\\" TARGET,
        L"\\cstrike\\custom\\" TARGET L"\\resource",
        L"\\cstrike\\custom\\" TARGET L"\\servers",
        L"\\cstrike\\custom\\" TARGET L"\\maps",
        L"\\cstrike\\custom\\" TARGET L"\\scripts",
        L"\\cstrike\\custom\\" TARGET L"\\materials",
        L"\\cstrike\\custom\\" TARGET L"\\materials\\console"
    };
    if (!isDirectory(game)) { reportLine(game); return 0; }
    for (unsigned j=0;j<sizeof dirs/sizeof dirs[0];j++) {
        if (!joinPath(path,game,dirs[j]) || ((j<6 || exists(path)) && !isDirectory(path))) {
            reportLine(path);
            return 0;
        }
    }
    joinPath(path,game,L"\\cstrike\\gameinfo.txt");
    if (!isFile(path)) { reportLine(path); return 0; }
    return 1;
}

static int missingDictionary;

static void inspectInstallation(void) {
    verifiedFiles = hasConflict = managedFiles = otherTranslations = 0;
    report[0] = 0;
    if (!gameFound)
        return;
    requiredFiles=missingDictionary=0;
    if (!checkFolders()) {
        hasConflict=1;
        reportLine(tr(MSG_PATH_ERROR));
        return;
    }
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
        if(i>=MAPS){
            joinPath(folder,base,L"\\maps");
            joinPath(targetPaths[i],folder,mapNames[i-MAPS]);
        } else if(i==STARTUP_TEXTURE)joinPath(targetPaths[i],base,L"\\materials\\console\\startup_loading.vtf");
        else if(i==TITLES)joinPath(targetPaths[i],base,L"\\scripts\\titles.txt");
        else if(i>=3)joinPath(targetPaths[i],game,extraPaths[i-3]);
        else joinPath(targetPaths[i], i == SERVER_TEXT ? servers : resource, resources[i].filename);
        joinPath(backupPaths[i], targetPaths[i], L".cssby-original");
        joinPath(stagingPaths[i], targetPaths[i], L".cssby-new");
        joinPath(absenceMarkers[i], targetPaths[i], L".cssby-absent");
        enum Ownership ownership = fileOwnership(i);
        if (exists(stagingPaths[i])) hasConflict=1;
        // Only manage these files during removal of older installations.
        if (ownership==UNMANAGED && (i==HL_MENU || i==VALVE || (i>=MOTD && i<=OPTIONS))) {
            payload[i]=0; payloadSize[i]=0;
            continue;
        }
        if (sharedFile(i) && exists(targetPaths[i]) && !isFile(targetPaths[i])) {
            hasConflict=1;
            reportLine(targetPaths[i]);
            continue;
        }
        if(i>=3)prepareExtra(i);
        if(!payload[i]) {
            if(ownership!=UNMANAGED)hasConflict=1;
            if (i==VGUI || i==PLATFORM || i==CHAT) {
                missingDictionary=1;
                reportLine(tr(MSG_DICT_ERROR));
                reportLine(targetPaths[i]);
            }
            continue;
        }
        requiredFiles++;
        int ok = matchesPayload(i, targetPaths[i]);
        if(i==OPTIONS && ownership==HAS_BACKUP && !ok && isFile(targetPaths[i]))ok=editedOptions();
        if (ownership > UNMANAGED)
            managedFiles++;
        if (ownership > UNMANAGED && ok)
            verifiedFiles++;
        if (ownership == INVALID_MARKER || exists(stagingPaths[i]) ||
            (exists(targetPaths[i]) && (ownership == UNMANAGED ? (!sharedFile(i) || !isFile(targetPaths[i])) : !ok)))
            hasConflict = 1;
        appendReport(ok ? L"[✓] " : ownership==UNMANAGED && sharedFile(i) ? L"[+] " : exists(targetPaths[i]) ? L"[!] " : L"[-] ");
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
    appendReport(tr(MSG_ARCHIVES)); appendReport(L": ");
    reportNumber(archivesRead);
    appendReport(tr(MSG_TEXT)); appendReport(L": ");
    reportNumber(textFilesRead);
    appendReport(tr(MSG_MATCHED));
    reportNumber(matchCount);
    appendReport(tr(MSG_BROWSER)); appendReport(L": ");
    reportNumber(serverHits);
}

static int ensureDirectory(const wchar_t *p) {
    return isDirectory(p) || (!exists(p) && CreateDirectoryW(p, 0) && isDirectory(p));
}

static int applyChanges(int undo) {
    int owned[FILE_COUNT]={0};
    recoveryNeeded=0;
    inspectInstallation();
    if (!gameFound || hasConflict)
        return 0;
    if (undo) {
        for (int i = 0; i < FILE_COUNT; i++)
            owned[i]=fileOwnership(i)>0;
        return restoreSet(owned);
    }
    joinPath(folder,base,L"\\maps");
    joinPath(candidate,base,L"\\scripts");
    if (missingDictionary || managedFiles || !ensureDirectory(custom) || !ensureDirectory(base)
        || !ensureDirectory(resource) || !ensureDirectory(servers) || !ensureDirectory(folder) || !ensureDirectory(candidate)) return 0;
    if (!joinPath(folder,base,L"\\materials") || !ensureDirectory(folder)
        || !joinPath(folder,base,L"\\materials\\console") || !ensureDirectory(folder)) return 0;
    for (int i = 0; i < FILE_COUNT; i++) {
        if(!payload[i])continue;
        if ((!sharedFile(i) && exists(targetPaths[i])) || !installFile(i,&owned[i]))
            goto failed;
    }
    inspectInstallation();
    if (!hasConflict && !missingDictionary && verifiedFiles==requiredFiles) return 1;
failed:
    if (!restoreSet(owned)) recoveryNeeded=1;
    return 0;
}
