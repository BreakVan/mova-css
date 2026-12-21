#pragma once

/* Win32 colour values use BGR. */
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
extern int FillRect(HANDLE, const Rect *, HANDLE), DrawTextW(HANDLE, const wchar_t *,
    int, Rect *, DWORD), GetWindowTextW(HANDLE, wchar_t *, int), DrawFocusRect(HANDLE,
    const Rect *), InvalidateRect(HANDLE, HANDLE, int);
static HANDLE bg, muted, pressed, accent, dim;

static void createPalette(void) {
    bg = CreateSolidBrush(0x211510);
    muted = CreateSolidBrush(0x433125);
    pressed = CreateSolidBrush(0x614a39);
    accent = CreateSolidBrush(0x8293ff);
    dim = CreateSolidBrush(0x32221a);
}

static INT_PTR drawControl(Paint *p) {
    HANDLE dc = p->dc;
    Rect r = p->rect;
    wchar_t buf[160];
    int primary = p->id == CONTROL_BASE + UI_INSTALL, off = p->state & 4, down = p->state & 1;
    if (p->id == CONTROL_BASE + UI_DIVIDER) {
        FillRect(dc, &r, bg);
        for (int i = 0; i < 83; i++) {
            int y = i % 2 ? 3 : 1;
            Rect q = {i * 8, y, i * 8 + 5, 8 - y};
            FillRect(dc, &q, i % 6 == 0 ? accent : muted);
        }
        return 1;
    }
    if (p->id == CONTROL_BASE + UI_LOGO) {
        FillRect(dc, &r, bg);
        DrawIconEx(dc, 0, 0, logo, 56, 56, 0, 0, 3);
        return 1;
    }
    FillRect(dc, &r, off ? dim : down ? pressed : primary ? accent : muted);
    SetBkColor(dc, off ? 0x32221a : down ? 0x614a39 : primary ? 0x8293ff : 0x433125);
    SetTextColor(dc, off ? 0x968d83 : primary && !down ? 0x211510 : 0xf9f6f1);
    HANDLE old = SelectObject(dc, primary ? bold : normal);
    GetWindowTextW(p->child, buf, 160);
    DrawTextW(dc, buf, -1, &r, 0x825);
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
