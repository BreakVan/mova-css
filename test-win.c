// Run from the repository with a disposable copy of the game resources in qa/.
#include "setup.c"
#include <stdio.h>
#include <time.h>
#include <assert.h>
extern int DestroyWindow(HANDLE), IsWindowEnabled(HANDLE);
extern long GetWindowLongW(HANDLE, int);

static void checkIndex(void) {
    wchar_t sample[256] = L"\"Test\" \"Value\"";
    resetIndex(sample);
    assert(containsToken(sample, L"test"));
    assert(!containsToken(sample, L"tes"));
    assert(!containsToken(sample, L"missing"));
    wchar_t *row = sample + textLength(sample);
    appendToken(row, L"Extra_KEY", L"Translation");
    indexFields(row);
    assert(containsToken(sample, L"extra_key"));
    indexFull = 1;
    assert(containsToken(sample, L"extra_key"));
    assert(!containsToken(sample, L"miss"));
    resetIndex(L"");
    assert(!containsToken(sample, L"test"));
}

static void checkDictionary(void) {
    // An embedded NUL must not turn a damaged dictionary into a shorter translation.
    const BYTE broken[] = {0xff, 0xfe, 'a', 0, 0, 0, 'b', 0};
    for (size_t i = 0; i < sizeof broken; ++i) {
        fileBuffer[i] = (char)broken[i];
    }
    payload[VGUI] = NULL;
    mergeText(VGUI, sizeof broken);
    assert(!payload[VGUI]);
}

static void checkUI(void) {
    instance = GetModuleHandleW(0);
    HANDLE h = CreateWindowExW(0, L"STATIC", L"", 0x80000000, 0, 0, 750, 344, 0, 0, instance, 0);
    assert(h && initWindow(h, 0));
    assert(IsWindowEnabled(controls[UI_INSTALL]));
    assert(!IsWindowEnabled(controls[UI_REMOVE]));
    assert(!(GetWindowLongW(controls[UI_DEVELOPER], -16) & 0x10000000));
    for (int i = 0; i < LANG_COUNT; i++) {
        showPage(UI_MAIN);
        SendMessageW(controls[UI_LANGUAGE], 334, i, 0);
        dialogProc(h, WM_COMMAND, 65536 + CONTROL_BASE + UI_LANGUAGE, 0);
        assert(language == i);
        dialogProc(h, WM_COMMAND, CONTROL_BASE + UI_ABOUT, 0);
        assert(page == UI_ABOUT && (GetWindowLongW(controls[UI_DEVELOPER], -16) & 0x10000000));
        wchar_t label[128];
        assert(GetWindowTextW(controls[UI_DEVELOPER], label, 128) > 0);
        assert(textEqual(label, tr(MSG_DEVELOPER)));
    }

    assert(SendMessageW(controls[UI_LANGUAGE], 326, 0, 0) == LANG_COUNT);
    assert(SendMessageW(controls[UI_SCRIPT], 326, 0, 0) == SCRIPT_COUNT);
    assert(language == LANG_LATIN && gameScript == CYRILLIC);
    assert(textEqual(tr(MSG_SETTINGS), L"Nałady"));
    showPage(UI_MAIN);
    SendMessageW(controls[UI_SCRIPT], 334, LACINKA, 0);
    dialogProc(h, WM_COMMAND, 65536 + CONTROL_BASE + UI_SCRIPT, 0);
    assert(language == LANG_LATIN && gameScript == LACINKA);
    SendMessageW(controls[UI_LANGUAGE], 334, LANG_BE, 0);
    dialogProc(h, WM_COMMAND, 65536 + CONTROL_BASE + UI_LANGUAGE, 0);
    assert(language == LANG_BE && gameScript == LACINKA);
    assert(hasKey(out[SERVER_TEXT], L"Sierviery"));
    assert(hasKey(out[MENU_TEXT], L"NAŁADY"));
    assert(hasKey(merged[0], L"Kapijavać"));
    assert(hasKey(merged[4], L"Filtry"));
    assert(applyChanges(0));
    refreshWindow();
    assert(!IsWindowEnabled(controls[UI_SCRIPT]));
    gameScript = CYRILLIC;
    cachedGamePath[0] = 0;
    inspectInstallation();
    assert(gameScript == LACINKA && verifiedFiles == 27 && !hasConflict);
    assert(applyChanges(1));
    refreshWindow();
    assert(IsWindowEnabled(controls[UI_SCRIPT]));
    SendMessageW(controls[UI_SCRIPT], 334, CYRILLIC, 0);
    dialogProc(h, WM_COMMAND, 65536 + CONTROL_BASE + UI_SCRIPT, 0);
    assert(gameScript == CYRILLIC && hasKey(out[SERVER_TEXT], L"Серверы"));
    puts("PASS Latin install, detection after restart, restore and script switching");

    // A read lock must disable installation instead of silently skipping a dictionary.
    HANDLE held = CreateFileW(targetPaths[CHAT], 0x80000000, 0, 0, 3, 128, 0);
    assert(held != (HANDLE)-1);
    dialogProc(h, WM_COMMAND, 65536 + CONTROL_BASE + UI_LANGUAGE, 0);
    assert(!missingDictionary); // Language selection must not read game files.
    language = LANG_BE;
    refreshWindow();
    assert(missingDictionary && !IsWindowEnabled(controls[UI_INSTALL]));
    assert(!applyChanges(0) && !exists(targetPaths[0]));
    CloseHandle(held);
    refreshWindow();
    assert(!missingDictionary && IsWindowEnabled(controls[UI_INSTALL]));
    assert(DestroyWindow(h));
    puts("PASS native controls, developer link, 4 languages and locked dictionary");
}

// test-win.exe bench: read-only inspection of the same disposable fixture.
static void measureInspection(int rebuild, int iterations) {
    clock_t start = clock();
    for (int i = 0; i < iterations; ++i) {
        if (rebuild) {
            cachedGamePath[0] = 0;
        }
        inspectInstallation();
        assert(!hasConflict && !missingDictionary && requiredFiles == 27);
    }
    double ms = 1000.0 * (clock() - start) / CLOCKS_PER_SEC;
    printf("%s: %.2f ms (%d runs)\n", rebuild ? "Rebuild" : "Cached", ms / iterations, iterations);
}

int main(int argc, char **argv) {
    checkIndex();
    checkDictionary();
    assert(language == LANG_BE);
    joinPath(game, L"qa", L"");
    gameFound = 1;
    if (argc == 2 && asciiEqual(argv[1], "bench")) {
        measureInspection(1, 10);
        measureInspection(0, 50);
        return 0;
    }
    assert(isFile(L"qa\\cstrike\\gameinfo.txt"));
    inspectInstallation();
    printf("required=%d verified=%d conflict=%d\n", requiredFiles, verifiedFiles, hasConflict);
    for (language = 0; language < LANG_COUNT; language++) {
        for (int i = 0; i <= MSG_SUCCESS; i++) {
            assert(tr(i) && *tr(i));
        }
        inspectInstallation();
        assert(textLength(report) > 100);
    }
    language = LANG_BE;
    if (argc == 2 && asciiEqual(argv[1], "undo")) {
        assert(verifiedFiles == requiredFiles);
        assert(applyChanges(1));
        inspectInstallation();
        assert(!managedFiles && !hasConflict);
        puts("PASS restore");
        return 0;
    }
    assert(!managedFiles && !hasConflict);
    checkUI();
    // A locked shared file must roll back earlier writes.
    HANDLE locked = CreateFileW(targetPaths[VGUI], 0x80000000, 1, 0, 3, 128, 0);
    assert(locked != (HANDLE)-1);
    assert(!applyChanges(0) && !recoveryNeeded);
    CloseHandle(locked);
    inspectInstallation();
    assert(!managedFiles && !hasConflict && !exists(targetPaths[0]));
    assert(applyChanges(0));
    for (int i = HL_MENU; i <= OPTIONS; i++) {
        if (i != CHAT) {
            assert(!payload[i] && !fileOwnership(i));
        }
    }
    // Fail after restoring earlier originals, then retry with a clean state.
    locked = CreateFileW(backupPaths[CHAT], 0x80000000, 1, 0, 3, 128, 0);
    assert(locked != (HANDLE)-1);
    assert(!applyChanges(1) && !recoveryNeeded);
    CloseHandle(locked);
    inspectInstallation();
    assert(!hasConflict && verifiedFiles == requiredFiles);
    if (argc == 2 && asciiEqual(argv[1], "legacy")) {
        // Simulate a legacy installation and a user preference change.
        prepareExtra(OPTIONS);
        assert(payload[OPTIONS]);
        int legacy = 0;
        assert(installFile(OPTIONS, &legacy) && legacy);
        assert(DeleteFileW(targetPaths[OPTIONS]));
        const char changed[] = "\"#Mova_ClanTag\" \"player edited\"";
        assert(writeFile(targetPaths[OPTIONS], (const BYTE *)changed, sizeof changed - 1));
        int selected[FILE_COUNT] = {0};
        selected[OPTIONS] = 1;
        assert(restoreSet(selected));
        assert(readFile(targetPaths[OPTIONS], fileBuffer) != READ_ERROR);
        assert(asciiEqual(fileBuffer, "\"Clan Tag\" \"player edited\""));
        inspectInstallation();
    }
    assert(requiredFiles == 27 && verifiedFiles == 27);
    assert(!applyChanges(0));
    assert(hasKey(out[2], L"Серверы"));
    assert(hasKey(merged[0], L"Капіяваць"));
    assert(hasKey(merged[4], L"Фільтры"));
    cachedGamePath[0] = 0;
    inspectInstallation();
    assert(!hasConflict && verifiedFiles == 27);
    puts("PASS install, restart, server browser, VGUI, chat, rollback and 4 languages");
    return 0;
}
