#pragma once

/* Маркер адрознівае новы файл ад файла з рэзервовай копіяй. */
enum Ownership { INVALID_MARKER = -1, UNMANAGED, HAS_BACKUP, NEW_FILE };

static enum Ownership fileOwnership(int i) {
    DWORD backup = GetFileAttributesW(backupPaths[i]);
    DWORD marker = GetFileAttributesW(absenceMarkers[i]);
    if (backup != READ_ERROR) {
        return marker == READ_ERROR && regularFileAttributes(backup) ? HAS_BACKUP : INVALID_MARKER;
    }
    if (marker == READ_ERROR) {
        return UNMANAGED;
    }

    int valid = regularFileAttributes(marker) && readFile(absenceMarkers[i], fileBuffer) == 5 &&
                asciiEqual(fileBuffer, "CSSBY");
    return valid ? NEW_FILE : INVALID_MARKER;
}

static int recoveryNeeded;

static int editedOptions(void) {
    DWORD n = readFile(targetPaths[OPTIONS], fileBuffer);
    return n != READ_ERROR && n >= 16 && changeLabel(n, "\"#Mova_ClanTag\"", "\"Clan Tag\"");
}

// Keep every translated file until all originals are back in place.
static int restoreSet(const int *selected) {
    int staged[FILE_COUNT] = {0}, restored[FILE_COUNT] = {0};
    int owner[FILE_COUNT] = {0}, edited = 0;
    for (int i = 0; i < FILE_COUNT; i++) {
        if (!selected[i]) {
            continue;
        }
        owner[i] = fileOwnership(i);
        if (owner[i] <= UNMANAGED || exists(stagingPaths[i])) {
            goto rollback;
        }
        if (!exists(targetPaths[i])) {
            continue;
        }
        if (!matchesPayload(i, targetPaths[i])) {
            if (i != OPTIONS || owner[i] != HAS_BACKUP || !isFile(targetPaths[i]) ||
                !editedOptions()) {
                goto rollback;
            }
            edited = 1;
        }
        if (!MoveFileW(targetPaths[i], stagingPaths[i])) {
            goto rollback;
        }
        staged[i] = 1;
    }
    for (int i = 0; i < FILE_COUNT; i++) {
        if (owner[i] != HAS_BACKUP || (i == OPTIONS && edited)) {
            continue;
        }
        if (!MoveFileW(backupPaths[i], targetPaths[i])) {
            goto rollback;
        }
        restored[i] = 1;
    }
    // Preserve user edits when removing an older installation.
    if (edited) {
        DWORD n = readFile(stagingPaths[OPTIONS], fileBuffer);
        if (n == READ_ERROR) {
            goto rollback;
        }
        DWORD size = changeLabel(n, "\"#Mova_ClanTag\"", "\"Clan Tag\"");
        if (!size || !writeFile(targetPaths[OPTIONS], (const BYTE *)options, size)) {
            goto rollback;
        }
    }
    for (int i = 0; i < FILE_COUNT; i++) {
        if (owner[i] == NEW_FILE && !DeleteFileW(absenceMarkers[i])) {
            recoveryNeeded = 1;
        }
        if (staged[i] && !DeleteFileW(stagingPaths[i])) {
            recoveryNeeded = 1;
        }
    }
    if (edited && !DeleteFileW(backupPaths[OPTIONS])) {
        recoveryNeeded = 1;
    }
    return !recoveryNeeded;
rollback:
    for (int i = FILE_COUNT - 1; i >= 0; i--) {
        if (restored[i] && !MoveFileW(targetPaths[i], backupPaths[i])) {
            recoveryNeeded = 1;
        }
        if (staged[i] && !MoveFileW(stagingPaths[i], targetPaths[i])) {
            recoveryNeeded = 1;
        }
    }
    return 0;
}

static int installFile(int i, int *owned) {
    if (!writeFile(stagingPaths[i], payload[i], payloadSize[i])) {
        return 0;
    }
    if (matchesPayload(i, stagingPaths[i])) {
        int had = exists(targetPaths[i]);
        if (had ? (sharedFile(i) && isFile(targetPaths[i]) &&
                   MoveFileW(targetPaths[i], backupPaths[i]))
                : writeFile(absenceMarkers[i], (const BYTE *)"CSSBY", 5)) {
            *owned = 1;
            if (MoveFileW(stagingPaths[i], targetPaths[i])) {
                return matchesPayload(i, targetPaths[i]);
            }
        }
    }
    if (!DeleteFileW(stagingPaths[i])) {
        recoveryNeeded = 1;
    }
    return 0;
}

#include "inspection.h"

static int ensureDirectory(const wchar_t *p) {
    return isDirectory(p) || (!exists(p) && CreateDirectoryW(p, 0) && isDirectory(p));
}

static int applyChanges(int undo) {
    int owned[FILE_COUNT] = {0};
    recoveryNeeded = 0;
    inspectInstallation();
    if (!gameFound || hasConflict) {
        return 0;
    }
    if (undo) {
        for (int i = 0; i < FILE_COUNT; i++) {
            owned[i] = fileOwnership(i) > 0;
        }
        return restoreSet(owned);
    }
    joinPath(folder, base, L"\\maps");
    joinPath(candidate, base, L"\\scripts");
    if (missingDictionary || managedFiles || !ensureDirectory(custom) || !ensureDirectory(base) ||
        !ensureDirectory(resource) || !ensureDirectory(servers) || !ensureDirectory(folder) ||
        !ensureDirectory(candidate)) {
        return 0;
    }
    if (!joinPath(folder, base, L"\\materials") || !ensureDirectory(folder) ||
        !joinPath(folder, base, L"\\materials\\console") || !ensureDirectory(folder)) {
        return 0;
    }
    for (int i = 0; i < FILE_COUNT; i++) {
        if (!payload[i]) {
            continue;
        }
        if ((!sharedFile(i) && exists(targetPaths[i])) || !installFile(i, &owned[i])) {
            goto failed;
        }
    }
    inspectInstallation();
    if (!hasConflict && !missingDictionary && verifiedFiles == requiredFiles) {
        return 1;
    }
failed:
    if (!restoreSet(owned)) {
        recoveryNeeded = 1;
    }
    return 0;
}
