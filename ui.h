#pragma once

enum {
    CONTROL_BASE = 100,
    UI_TITLE = 1,
    UI_LANGUAGE_LABEL = 2,
    UI_LANGUAGE = 3,
    UI_FOLDER_LABEL = 4,
    UI_GAME_PATH = 5,
    UI_BROWSE = 6,
    UI_STATUS = 8,
    UI_HINT = 9,
    UI_VERIFY = 10,
    UI_NOTICE = 11,
    UI_INSTALL = 12,
    UI_REMOVE = 13,
    UI_DEVELOPER = 14,
    UI_SCRIPT_LABEL = 15,
    UI_DIVIDER = 16,
    UI_SCRIPT = 17,
    UI_LOGO = 18,
    UI_MAIN,
    UI_SETTINGS,
    UI_ABOUT,
    UI_CLOSE,
    UI_ORNAMENT,
    UI_LINE,
    UI_DETECT,
    UI_PREFS,
    UI_INFO,
    UI_CONTENT,
    UI_HELP,
    UI_LINK,
    UI_MARK
};

#include "theme.h"

static void setLabel(int id, const wchar_t *t) {
    SetWindowTextW(controls[id], t);
}

static const wchar_t *translationStatus(void) {
    if (!gameFound) {
        return tr(MSG_NO_PATH);
    }
    if (hasConflict) {
        return tr(MSG_CONFLICT);
    }
    if (missingDictionary) {
        return tr(MSG_INCOMPLETE);
    }
    if (requiredFiles && verifiedFiles == requiredFiles) {
        return tr(MSG_INSTALLED);
    }
    if (managedFiles) {
        return tr(MSG_INCOMPLETE);
    }
    return tr(MSG_NOT_INSTALLED);
}

static const wchar_t *installationHint(void) {
    if (hasConflict) {
        return tr(MSG_PROTECTED);
    }
    if (missingDictionary) {
        return tr(MSG_DICT_ERROR);
    }
    if (managedFiles) {
        return tr(MSG_SWITCH);
    }
    if (otherTranslations) {
        return tr(MSG_OTHER_PACK);
    }
    return tr(MSG_ENGLISH);
}

static void showPage(int selected) {
    page = selected;
    for (int i = 1; i <= UI_MARK; i++) {
        if (!controls[i]) {
            continue;
        }
        int visible = 1;
        switch (i) {
        case UI_SCRIPT:
        case UI_SCRIPT_LABEL:
        case UI_LANGUAGE:
        case UI_LANGUAGE_LABEL:
        case UI_GAME_PATH:
        case UI_BROWSE:
        case UI_FOLDER_LABEL:
            visible = page != UI_ABOUT;
            break;
        case UI_INSTALL:
        case UI_VERIFY:
        case UI_REMOVE:
        case UI_STATUS:
        case UI_HINT:
            visible = page == UI_MAIN;
            break;
        case UI_NOTICE:
        case UI_DETECT:
        case UI_PREFS:
            visible = page == UI_SETTINGS;
            break;
        case UI_DEVELOPER:
        case UI_INFO:
        case UI_CONTENT:
        case UI_HELP:
        case UI_LINK:
        case UI_MARK:
            visible = page == UI_ABOUT;
            break;
        }
        ShowWindow(controls[i], visible ? 5 : 0);
        InvalidateRect(controls[i], 0, 1);
    }
}
static void createControl(int, const wchar_t *, DWORD, int, int, int, int, HANDLE);
static void rule(int slot, int x, int y, int w, int h) {
    createControl(UI_LINE, L"STATIC", 13, x, y, w, h, normal);
    controls[slot] = controls[UI_LINE];
    controls[UI_LINE] = 0;
}

static void renderWindow(void) {
    SetWindowTextW(win, APP);
    setLabel(UI_TITLE, APP);
    setLabel(UI_MAIN, tr(MSG_MAIN));
    setLabel(UI_SETTINGS, tr(MSG_SETTINGS));
    setLabel(UI_ABOUT, tr(MSG_ABOUT));
    setLabel(UI_CLOSE, L"×");
    setLabel(UI_DETECT, tr(MSG_DETECT));
    setLabel(UI_PREFS, tr(MSG_PREFS));
    setLabel(UI_INFO, tr(MSG_INFO));
    setLabel(UI_CONTENT, tr(MSG_CONTENT));
    setLabel(UI_HELP, tr(MSG_HELP));
    setLabel(UI_DEVELOPER, tr(MSG_DEVELOPER));
    setLabel(UI_LANGUAGE_LABEL, tr(MSG_LANGUAGE));
    setLabel(UI_SCRIPT_LABEL, tr(MSG_SCRIPT));
    SendMessageW(controls[UI_SCRIPT], 334, gameScript, 0);
    EnableWindow(controls[UI_SCRIPT], !managedFiles);
    setLabel(UI_FOLDER_LABEL, tr(MSG_FOLDER));
    wchar_t shown[PATH_CAPACITY];
    joinPath(shown, game, L"");
    for (int i = 0; shown[i]; i++) {
        if (shown[i] == '/') {
            shown[i] = '\\';
        }
    }
    if (shown[1] == ':' && shown[0] >= 'a' && shown[0] <= 'z') {
        shown[0] -= 32;
    }
    setLabel(UI_GAME_PATH, gameFound ? shown : tr(MSG_MISSING));
    setLabel(UI_BROWSE, tr(MSG_SELECT));
    setLabel(UI_STATUS, translationStatus());
    setLabel(UI_HINT, installationHint());
    setLabel(UI_VERIFY, tr(MSG_VERIFY));
    setLabel(UI_NOTICE, tr(MSG_CLOSE_GAME));
    setLabel(UI_INSTALL, tr(MSG_INSTALL));
    setLabel(UI_REMOVE, tr(MSG_REMOVE));

    EnableWindow(controls[UI_INSTALL],
                 gameFound && !managedFiles && !hasConflict && !missingDictionary);
    InvalidateRect(win, 0, 1);
    EnableWindow(controls[UI_REMOVE], managedFiles && !hasConflict);
    EnableWindow(controls[UI_VERIFY], gameFound);
    showPage(page);
}

static void refreshWindow(void) {
    inspectInstallation();
    renderWindow();
}

static void createControl(int id, const wchar_t *cls, DWORD style, int x, int y, int w, int h,
                          HANDLE controlFont) {
    controls[id] = CreateWindowExW(0, cls, L"", 0x50000000 | style, x, y, w, h, win,
                                   (HANDLE)(INT_PTR)(CONTROL_BASE + id), instance, 0);
    if (!controls[id]) {
        stop(tr(MSG_WINDOW_ERROR));
    }
    SendMessageW(controls[id], 48, (INT_PTR)controlFont, 1);
}

static HANDLE createFont(int n, int weight) {
    return CreateFontW(-n, 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 5, 0, L"Tahoma");
}

static void createButton(int id, int x, int y, int w) {
    createControl(id, L"BUTTON", 0x1000b, x, y, w, 30, normal);
}

static void createLabel(int id, int x, int y, int w, int h, HANDLE f) {
    createControl(id, L"STATIC", 128, x, y, w, h, f);
}

static void chooseLibrary(void) {
    struct {
        HANDLE owner, base;
        wchar_t *displayName;
        const wchar_t *title;
        DWORD flags;
        HANDLE callback, param;
        int image;
    } options = {win, 0, folder, PICK, 0x51, 0, 0, 0};
    HANDLE id = SHBrowseForFolderW(&options);
    if (!id) {
        return;
    }
    int ok = SHGetPathFromIDListW(id, manual);
    CoTaskMemFree(id);
    joinPath(backupGame, game, L"");
    if (ok && joinPath(root, manual, L"") && searchLibraries()) {
        gameFound = 1;
    } else {
        joinPath(game, backupGame, L"");
        notice(win, PICK, 0);
    }
}

static INT_PTR initWindow(HANDLE h, int detect) {
    win = h;
    createPalette();
    normal = createFont(15, 400);
    bold = createFont(15, 700);
    big = createFont(21, 700);
    logo = appIcon(32);
    SendMessageW(h, 128, 0, (INT_PTR)appIcon(GetSystemMetrics(49)));
    SendMessageW(h, 128, 1, (INT_PTR)appIcon(GetSystemMetrics(11)));
    SetWindowPos(h, 0, (GetSystemMetrics(0) - 750) / 2, (GetSystemMetrics(1) - 344) / 2, 750, 344,
                 4);
    SetWindowRgn(h, CreateRoundRectRgn(0, 0, 751, 345, 12, 12), 1);
    SetLayeredWindowAttributes(h, 0, 249, 2);

    createControl(UI_LOGO, L"STATIC", 13, 16, 9, 32, 32, normal);
    createLabel(UI_TITLE, 57, 12, 220, 30, big);
    createControl(UI_ORNAMENT, L"STATIC", 13, 593, 10, 106, 30, normal);
    createControl(UI_CLOSE, L"BUTTON", 0x1000b, 704, 8, 35, 32, big);
    rule(32, 0, 0, 750, 1);
    rule(33, 0, 343, 750, 1);
    rule(34, 0, 0, 1, 344);
    rule(35, 749, 0, 1, 344);
    rule(36, 12, 80, 726, 1);
    rule(37, 12, 80, 1, 251);
    rule(38, 737, 80, 1, 251);
    rule(39, 12, 330, 726, 1);
    createControl(UI_MAIN, L"BUTTON", 0x1000b, 12, 49, 114, 32, normal);
    createControl(UI_SETTINGS, L"BUTTON", 0x1000b, 126, 49, 106, 32, normal);
    createControl(UI_ABOUT, L"BUTTON", 0x1000b, 232, 49, 146, 32, normal);

    createLabel(UI_LANGUAGE_LABEL, 28, 110, 134, 23, normal);
    createControl(UI_LANGUAGE, L"COMBOBOX", 0x10213, 164, 105, 210, 155, normal);
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR)L"Русский");
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR)L"Беларуская");
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR)L"English");
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR)L"Biełaruskaja łacinka");
    SendMessageW(controls[UI_LANGUAGE], 334, language, 0);
    SendMessageW(controls[UI_LANGUAGE], 339, -1, 22);
    createLabel(UI_SCRIPT_LABEL, 392, 110, 120, 23, normal);
    createControl(UI_SCRIPT, L"COMBOBOX", 0x10213, 514, 105, 209, 120, normal);
    SendMessageW(controls[UI_SCRIPT], 323, 0, (INT_PTR)L"Беларуская (кірыліца)");
    SendMessageW(controls[UI_SCRIPT], 323, 0, (INT_PTR)L"Biełaruskaja łacinka");
    SendMessageW(controls[UI_SCRIPT], 339, -1, 22);
    createLabel(UI_FOLDER_LABEL, 28, 163, 153, 24, normal);
    createControl(UI_GAME_PATH, L"EDIT", 0x10880 | 0x800000, 187, 159, 418, 26, normal);
    createButton(UI_BROWSE, 615, 156, 108);
    createControl(UI_DIVIDER, L"STATIC", 13, 28, 201, 695, 22, normal);
    createLabel(UI_STATUS, 28, 233, 685, 22, bold);
    createLabel(UI_HINT, 28, 257, 685, 22, normal);
    createButton(UI_INSTALL, 321, 286, 118);
    createButton(UI_VERIFY, 448, 286, 163);
    createButton(UI_REMOVE, 620, 286, 103);
    createLabel(UI_PREFS, 28, 233, 681, 24, normal);
    createLabel(UI_NOTICE, 28, 260, 681, 22, normal);
    createButton(UI_DETECT, 460, 286, 263);
    createControl(UI_MARK, L"STATIC", 13, 34, 107, 80, 80, normal);
    createLabel(UI_INFO, 134, 115, 580, 40, bold);
    createLabel(UI_CONTENT, 134, 158, 580, 34, normal);
    createButton(UI_DEVELOPER, 28, 230, 340);
    createLabel(UI_HELP, 28, 267, 685, 21, normal);
    createControl(UI_LINK, L"EDIT", 0x10880 | 0x800000, 28, 293, 695, 25, normal);
    setLabel(UI_LINK, L"https://github.com/BreakVan/mova-css");
    if (detect) {
        gameFound = findGame();
    }
    refreshWindow();
    return 1;
}

static INT_PTR dialogProc(HANDLE h, DWORD m, INT_PTR wp, INT_PTR lp) {
    if (m == 44 &&
        (wp == CONTROL_BASE + UI_LANGUAGE || wp == CONTROL_BASE + UI_SCRIPT)) { // WM_MEASUREITEM
        ((DWORD *)lp)[4] = 22;
        return 1;
    }
    if (m == WM_DRAWITEM) {
        return drawControl((Paint *)lp);
    }
    if (m == WM_CTLCOLORDLG) {
        return (INT_PTR)bg;
    }
    if (m == WM_CTLCOLORSTATIC || m == WM_CTLCOLOREDIT) {
        HANDLE dc = (HANDLE)wp, c = (HANDLE)lp;
        int dark = c == controls[UI_GAME_PATH] || c == controls[UI_LANGUAGE] ||
                   c == controls[UI_SCRIPT] || c == controls[UI_LINK];
        SetBkColor(dc, dark ? FIELD : PANEL);
        SetTextColor(dc, c == controls[UI_STATUS] && hasConflict ? 0x96bdff : INK);
        return (INT_PTR)(dark ? field : bg);
    }
    if (m == WM_INITDIALOG) {
        return initWindow(h, 1);
    }
    if (m == WM_CLOSE || (m == WM_COMMAND && (wp & 65535) == 2)) {
        EndDialog(h, 0);
        return 1;
    }
    if (m == 513 && ((lp >> 16) & 65535) < 47) {
        ReleaseCapture();
        SendMessageW(h, 161, 2, 0);
        return 1;
    }
    if (m == 308 /* WM_CTLCOLORLISTBOX */) {
        SetBkColor((HANDLE)wp, FIELD);
        SetTextColor((HANDLE)wp, INK);
        return (INT_PTR)field;
    }
    if (m != WM_COMMAND) {
        return 0;
    }
    int id = (wp & 65535) - CONTROL_BASE;
    if (id == UI_SCRIPT && (wp >> 16) == 1) {
        int selected = (int)SendMessageW(controls[UI_SCRIPT], 327, 0, 0);
        if (!managedFiles && selected >= 0 && selected < SCRIPT_COUNT &&
            selected != (int)gameScript) {
            gameScript = (enum GameScript)selected;
            refreshWindow();
        } else {
            renderWindow();
        }
        return 1;
    }
    if (id == UI_LANGUAGE && (wp >> 16) == 1) {
        int selected = (int)SendMessageW(controls[UI_LANGUAGE], 327, 0, 0);
        if (selected >= 0 && selected < LANG_COUNT) {
            language = selected;
        }
        renderWindow();
        return 1;
    }
    if ((wp >> 16) != 0) {
        return 0;
    }
    if (id == UI_DEVELOPER && page == UI_ABOUT) {
        const wchar_t *profile = L"https://github.com/BreakVan";
        if ((INT_PTR)ShellExecuteW(h, L"open", profile, 0, 0, 1) <= 32) {
            MessageBoxW(h, profile, tr(MSG_DEVELOPER), 0);
        }
        return 1;
    }
    if (id == UI_CLOSE) {
        EndDialog(h, 0);
        return 1;
    }
    if (id >= UI_MAIN && id <= UI_ABOUT) {
        showPage(id);
        return 1;
    }
    if (id == UI_DETECT) {
        joinPath(backupGame, game, L"");
        if (findGame()) {
            gameFound = 1;
            cachedGamePath[0] = 0;
            page = UI_MAIN;
        } else {
            joinPath(game, backupGame, L"");
            notice(win, tr(MSG_MISSING), 0);
        }
    } else if (id == UI_BROWSE) {
        chooseLibrary();
        cachedGamePath[0] = 0;
    } else if (id == UI_VERIFY) {
        cachedGamePath[0] = 0;
        refreshWindow();
        notice(h, report, 0);
        return 1;
    } else if (id == UI_INSTALL || id == UI_REMOVE) {
        int undo = id == UI_REMOVE;
        if (confirmChange(undo)) {
            int ok = applyChanges(undo);
            if (undo || !ok) {
                inspectInstallation();
            }
            renderWindow();
            notice(h,
                   !ok    ? (recoveryNeeded ? tr(MSG_RECOVERY) : FAIL)
                   : undo ? tr(MSG_REMOVED)
                          : tr(MSG_SUCCESS),
                   0);
        }
        return 1;
    } else {
        return 0;
    }
    refreshWindow();
    return 1;
}
