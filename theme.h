#pragma once
typedef struct {
    int l, t, r, b;
} Rect;
typedef struct {
    DWORD type, id, idx, action, state;
    HANDLE child, dc;
    Rect rect;
    INT_PTR payload;
} Paint;
extern HANDLE CreateSolidBrush(DWORD), SelectObject(HANDLE, HANDLE);
extern DWORD SetTextColor(HANDLE, DWORD), SetBkColor(HANDLE, DWORD);
extern int FillRect(HANDLE, const Rect *, HANDLE),
    DrawTextW(HANDLE, const wchar_t *, int, Rect *, DWORD);
extern int GetWindowTextW(HANDLE, wchar_t *, int), DrawFocusRect(HANDLE, const Rect *);
extern int InvalidateRect(HANDLE, HANDLE, int), ShowWindow(HANDLE, int), ReleaseCapture(void);
extern int SetLayeredWindowAttributes(HANDLE, DWORD, BYTE, DWORD);
extern HANDLE CreateRoundRectRgn(int, int, int, int, int, int);
extern int SetWindowRgn(HANDLE, HANDLE, int);
enum { PANEL = 0x504e4c, FIELD = 0x2d2b29, KEY = 0x464442, DARK = 0x353330, INK = 0xf5f5f5 };
static HANDLE bg, field, button, shadow, edge, thread, linen;
static int page = UI_MAIN;
static void createPalette(void) {
    bg = CreateSolidBrush(PANEL);
    field = CreateSolidBrush(FIELD);
    button = CreateSolidBrush(KEY);
    shadow = CreateSolidBrush(DARK);
    edge = CreateSolidBrush(0xbbb9b6);
    thread = CreateSolidBrush(0x383699);
    linen = CreateSolidBrush(0xd0e6f4);
}
static void box(HANDLE dc, HANDLE brush, int x, int y, int w, int h) {
    Rect r = {x, y, x + w, y + h};
    FillRect(dc, &r, brush);
}
static void diamond(HANDLE dc, int x, int y, int radius, int step) {
    for (int i = -radius; i <= radius; i++) {
        for (int j = -radius; j <= radius; j++) {
            int d = (i < 0 ? -i : i) + (j < 0 ? -j : j);
            if (d == radius || d <= radius - 2) {
                box(dc, d == radius ? linen : thread, x + i * step, y + j * step, step, step);
            }
        }
    }
}
static void rim(HANDLE dc, int w, int h, HANDLE first, HANDLE last) {
    box(dc, first, 0, 0, w, 1);
    box(dc, first, 0, 0, 1, h);
    box(dc, last, w - 1, 0, 1, h);
    box(dc, last, 0, h - 1, w, 1);
}
static INT_PTR drawControl(Paint *p) {
    HANDLE dc = p->dc;
    Rect r = p->rect;
    int id = (int)p->id - CONTROL_BASE, w = r.r, h = r.b;
    if (id == UI_LANGUAGE || id == UI_SCRIPT) {
        int selected = (p->state & 1) && !(p->state & 4096);
        FillRect(dc, &r, selected ? bg : field);
        if (p->idx >= (id == UI_LANGUAGE ? LANG_COUNT : SCRIPT_COUNT)) {
            return 1;
        }
        wchar_t value[32];
        if (SendMessageW(p->child, 328, p->idx, (INT_PTR)value) < 0) {
            return 1;
        }
        HANDLE previous = SelectObject(dc, normal);
        SetBkColor(dc, selected ? PANEL : FIELD);
        SetTextColor(dc, INK);
        r.l += 5;
        DrawTextW(dc, value, -1, &r, 0x824);
        SelectObject(dc, previous);
        if (p->state & 16) {
            DrawFocusRect(dc, &p->rect);
        }
        return 1;
    }
    int down = p->state & 1, off = p->state & 4;
    int tab = id >= UI_MAIN && id <= UI_ABOUT;
    int active = tab && page == id;
    FillRect(dc, &r, bg);
    if (id == UI_LOGO) {
        DrawIconEx(dc, 0, 0, logo, w, h, 0, 0, 3);
        return 1;
    }
    if (id == UI_ORNAMENT) {
        for (int i = 0; i < 5; i++) {
            diamond(dc, 10 + i * 20, 13, i == 2 ? 4 : 2, 3);
        }
        return 1;
    }
    if (id == UI_DIVIDER) {
        box(dc, edge, 0, h / 2, w / 2 - 14, 1);
        box(dc, edge, w / 2 + 14, h / 2, w / 2 - 14, 1);
        diamond(dc, w / 2 - 1, h / 2 - 1, 3, 2);
        return 1;
    }
    if (id == UI_LINE) {
        FillRect(dc, &r, edge);
        return 1;
    }
    if (id == UI_MARK) {
        diamond(dc, w / 2 - 2, h / 2 - 2, 6, 5);
        return 1;
    }
    int flat = id == UI_CLOSE;
    HANDLE face = down ? shadow : active || flat || off ? bg : button;
    FillRect(dc, &r, face);
    if (!flat) {
        rim(dc, w, h, down ? shadow : edge, down ? edge : shadow);
    }
    if (active) {
        box(dc, bg, 1, h - 2, w - 2, 2);
    }
    SetBkColor(dc, face == bg ? PANEL : down ? DARK : KEY);
    SetTextColor(dc, off ? 0xaaa9a8 : INK);
    HANDLE old = SelectObject(dc, flat ? big : normal);
    wchar_t text[160];
    GetWindowTextW(p->child, text, 160);
    if (down) {
        r.l++;
        r.t++;
    }
    DrawTextW(dc, text, -1, &r, 0x825);
    SelectObject(dc, old);
    if (p->state & 16) {
        r.l += 3;
        r.r -= 3;
        r.t += 3;
        r.b -= 3;
        DrawFocusRect(dc, &r);
    }
    return 1;
}
