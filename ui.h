#pragma once

enum {
    CONTROL_BASE = 100, UI_TITLE = 1, UI_LANGUAGE_LABEL = 2, UI_LANGUAGE = 3, UI_FOLDER_LABEL = 4,
    UI_GAME_PATH = 5, UI_BROWSE = 6, UI_STATUS = 8, UI_HINT = 9, UI_VERIFY = 10,
    UI_NOTICE = 11, UI_INSTALL = 12, UI_REMOVE = 13, UI_SUBTITLE = 15, UI_DIVIDER = 16,
    UI_LOGO = 18
};

#include "theme.h"

static void setLabel(int id, const wchar_t *t) {
    SetWindowTextW(controls[id], t);
}

static const wchar_t *translationStatus(void) {
    if (!gameFound)
        return tr(MSG_NO_PATH);
    if (hasConflict)
        return tr(MSG_CONFLICT);
    if (verifiedFiles == FILE_COUNT)
        return tr(MSG_INSTALLED);
    if (managedFiles)
        return tr(MSG_INCOMPLETE);
    return tr(MSG_NOT_INSTALLED);
}

static const wchar_t *installationHint(void) {
    if (hasConflict)
        return tr(MSG_PROTECTED);
    if (otherTranslations)
        return tr(MSG_OTHER_PACK);
    return tr(MSG_ENGLISH);
}

static void refreshWindow(void) {
    inspectInstallation();
    SetWindowTextW(win, APP);
    setLabel(UI_TITLE, APP);
    setLabel(UI_LANGUAGE_LABEL, tr(MSG_LANGUAGE));
    setLabel(UI_FOLDER_LABEL, tr(MSG_FOLDER));
    setLabel(UI_GAME_PATH, gameFound ? game : tr(MSG_MISSING));
    setLabel(UI_BROWSE, tr(MSG_SELECT));
    setLabel(UI_STATUS, translationStatus());
    setLabel(UI_HINT, installationHint());
    setLabel(UI_VERIFY, tr(MSG_VERIFY));
    setLabel(UI_NOTICE, tr(MSG_CLOSE_GAME));
    setLabel(UI_INSTALL, tr(MSG_INSTALL));
    setLabel(UI_REMOVE, tr(MSG_REMOVE));

    EnableWindow(controls[UI_INSTALL], gameFound && !managedFiles && !hasConflict);
    InvalidateRect(win, 0, 1);
    EnableWindow(controls[UI_REMOVE], managedFiles && !hasConflict);
    EnableWindow(controls[UI_VERIFY], gameFound);
}

static void createControl(int id, const wchar_t *cls, DWORD style, int x, int y,
    int w, int h, HANDLE controlFont) {
    controls[id] = CreateWindowExW(0, cls, L"", 0x50000000 | style, x, y, w, h,
        win, (HANDLE) (INT_PTR) (CONTROL_BASE + id), instance, 0);
    if (!controls[id])
        stop(tr(MSG_WINDOW_ERROR));
    SendMessageW(controls[id], 48, (INT_PTR) controlFont, 1);
}

static HANDLE createFont(int n, int weight) {
    return CreateFontW(-n, 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
}

static void createButton(int id, int x, int y, int w) {
    createControl(id, L"BUTTON", 0x1000b, x, y, w, 40, normal);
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
    if (!id)
        return;
    int ok = SHGetPathFromIDListW(id, manual);
    CoTaskMemFree(id);
    joinPath(backupGame, game, L"");
    if (ok && joinPath(root, manual, L"") && searchLibraries())
        gameFound = 1;
    else {
        joinPath(game, backupGame, L"");
        MessageBoxW(win, PICK, APP, 48);
    }
}

static INT_PTR initWindow(HANDLE h) {
    win = h;
    createPalette();
    normal = createFont(16, 400);
    big = createFont(32, 700);
    bold = createFont(19, 600);
    logo = appIcon(56);
    SendMessageW(h, 128, 0, (INT_PTR) appIcon(GetSystemMetrics(49)));
    SendMessageW(h, 128, 1, (INT_PTR) appIcon(GetSystemMetrics(11)));
    SetWindowPos(h, 0, (GetSystemMetrics(0) - 750) / 2, (GetSystemMetrics(1) - 464) / 2,
        750, 464, 4);

    createControl(UI_LOGO, L"STATIC", 13, 32, 28, 56, 56, normal);
    createLabel(UI_TITLE, 106, 21, 380, 42, big);
    createLabel(UI_SUBTITLE, 108, 65, 370, 24, normal);
    setLabel(UI_SUBTITLE, L"Counter-Strike: Source    •    Steam");

    createLabel(UI_LANGUAGE_LABEL, 510, 24, 191, 22, normal);
    createControl(UI_LANGUAGE, L"COMBOBOX", 0x10203, 510, 51, 190, 158, normal);
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR) L"Русский");
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR) L"Беларуская");
    SendMessageW(controls[UI_LANGUAGE], 323, 0, (INT_PTR) L"English");
    SendMessageW(controls[UI_LANGUAGE], 334, LANG_BE, 0);

    createControl(UI_DIVIDER, L"STATIC", 13, 32, 104, 668, 8, normal);
    createLabel(UI_FOLDER_LABEL, 32, 135, 305, 26, bold);
    createControl(UI_GAME_PATH, L"EDIT", 0x10880, 32, 171, 493, 28, normal);
    createButton(UI_BROWSE, 542, 161, 158);

    createLabel(UI_STATUS, 32, 232, 455, 28, bold);
    createLabel(UI_HINT, 32, 267, 660, 25, normal);
    createLabel(UI_NOTICE, 32, 294, 660, 25, normal);

    createButton(UI_INSTALL, 32, 346, 244);
    createButton(UI_VERIFY, 288, 346, 196);
    createButton(UI_REMOVE, 496, 346, 204);

    gameFound = findGame();
    refreshWindow();
    return 1;
}

static INT_PTR dialogProc(HANDLE h, DWORD m, INT_PTR wp, INT_PTR lp) {
    if (m == WM_DRAWITEM)
        return drawControl((Paint *) lp);
    if (m == WM_CTLCOLORDLG)
        return (INT_PTR) bg;
    if (m == WM_CTLCOLORSTATIC || m == WM_CTLCOLOREDIT) {
        HANDLE dc = (HANDLE) wp, c = (HANDLE) lp;
        SetBkColor(dc, 0x211510);
        DWORD color = 0xcac0b7;
        if (c == controls[UI_STATUS])
            color = hasConflict ? 0x82bdff : 0x8293ff;
        else if (c == controls[UI_TITLE] || c == controls[UI_FOLDER_LABEL] || c == controls[UI_GAME_PATH])
            color = 0xf9f6f1;
        SetTextColor(dc, color);
        return (INT_PTR) bg;
    }
    if (m == WM_INITDIALOG)
        return initWindow(h);
    if (m == WM_CLOSE || (m == WM_COMMAND && (wp & 65535) == 2)) {
        EndDialog(h, 0);
        return 1;
    }
    if (m != WM_COMMAND)
        return 0;
    int id = (wp & 65535) - CONTROL_BASE;
    if (id == UI_LANGUAGE && (wp >> 16) == 1) {
        language = SendMessageW(controls[UI_LANGUAGE], 327, 0, 0);
        refreshWindow();
        return 1;
    }
    if ((wp >> 16) != 0)
        return 0;
    if (id == UI_BROWSE)
        chooseLibrary();
    else if (id == UI_VERIFY) {
        inspectInstallation();
        MessageBoxW(h, report, APP, 64);
    } else if (id == UI_INSTALL || id == UI_REMOVE) {
        int undo = id == UI_REMOVE;
        if (dialog(undo ? tr(MSG_CONFIRM_REMOVE) : tr(MSG_CONFIRM_INSTALL), game,
            L"\\cstrike\\custom\\" TARGET, 0x124) == 6) {
            int ok = applyChanges(undo);
            MessageBoxW(h, !ok ? FAIL : undo ? tr(MSG_REMOVED) : tr(MSG_SUCCESS),
                APP, ok ? 64 : 16);
        }
    } else {
        return 0;
    }
    refreshWindow();
    return 1;
}
