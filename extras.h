static const DWORD defaultHash[] = {1973636943u, 1432527967u};
#pragma once
// Файлы Source могуць змяшчаць новыя ключы. Замяняем толькі вядомыя значэнні.
static wchar_t merged[5][OUTPUT_CAPACITY];
static char options[BUFFER_CAPACITY + 1];
static int requiredFiles;
static const wchar_t *const extraPaths[] = {L"\\platform\\servers\\serverbrowser_english.txt",
                                            L"\\platform\\resource\\vgui_english.txt",
                                            L"\\platform\\resource\\platform_english.txt",
                                            L"\\hl2\\resource\\gameui_english.txt",
                                            L"\\hl2\\resource\\valve_english.txt",
                                            L"\\hl2\\resource\\chat_english.txt",
                                            L"\\cstrike\\cfg\\motd_default.txt",
                                            L"\\cstrike\\cfg\\motd_text_default.txt",
                                            L"\\cstrike\\cfg\\user.scr"};
static int sharedFile(int i) {
    return i >= PLATFORM_SERVER && i <= OPTIONS;
}
static int sameFormat(const wchar_t *a, const wchar_t *b) {
    for (;;) {
        while (*a && *a != '%') {
            a++;
        }
        while (*b && *b != '%') {
            b++;
        }
        if (!*a || !*b) {
            return *a == *b;
        }
        a++;
        b++;
        while ((*a >= 'a' && *a <= 'z') || (*a >= 'A' && *a <= 'Z') || (*a >= '0' && *a <= '9') ||
               *a == '_') {
            if (*a++ != *b++) {
                return 0;
            }
        }
        if ((*b >= 'a' && *b <= 'z') || (*b >= 'A' && *b <= 'Z') || (*b >= '0' && *b <= '9') ||
            *b == '_') {
            return 0;
        }
    }
}
static const wchar_t *lookupToken(const wchar_t *name, const wchar_t *old) {
    // У старых версіях Source замест %s1 выкарыстоўваецца %name%.
    if (old[0] == '%' && old[1] == 'n') {
        if (textEqual(name, L"GameUI_FriendAddedToList") && sameFormat(old, L"%name%")) {
            if (gameScript == LACINKA) {
                return L"Vy dadali %name% u spis siabroŭ. Karystalnik zjavicca ŭ sietcy pasla "
                       L"pacviardžennia zapytu.";
            }
            return L"Вы дадалі %name% у спіс сяброў. Карыстальнік з’явіцца ў сетцы пасля "
                   L"пацвярджэння запыту.";
        }
        if (textEqual(name, L"GameUI_AddFriendFailed") && sameFormat(old, L"%name%")) {
            if (gameScript == LACINKA) {
                return L"Nie ŭdałosia dadać %name% u spis siabroŭ. Praviercie złučennie i słužbu "
                       L"siabroŭ.";
            }
            return L"Не ўдалося дадаць %name% у спіс сяброў. Праверце злучэнне і службу сяброў.";
        }
    }
    int lo = 0, hi = sizeof(tokens) / sizeof(tokens[0]);
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        const wchar_t *a = name, *b = tokens[mid][0];
        while (*a && asciiLower(*a) == asciiLower(*b)) {
            a++;
            b++;
        }
        int cmp = asciiLower(*a) - asciiLower(*b);
        if (!cmp) {
            const wchar_t *translated = tokens[mid][1 + gameScript];
            return sameFormat(old, translated) ? translated : 0;
        }
        if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return 0;
}
static void mergeText(int i, DWORD n) {
    if (n < 2 || n % 2 || n > 600000 || u16((BYTE *)fileBuffer) != 0xfeff) {
        return;
    }
    wchar_t *dst = merged[i - VGUI], *outp = dst;
    for (DWORD j = 0; j < n / 2; j++) {
        source[j] = u16((BYTE *)fileBuffer + 2 * j);
    }
    source[n / 2] = 0;
    // An embedded terminator would silently discard the rest of the dictionary.
    for (DWORD k = 0; k + 1 < n / 2; ++k) {
        if (!source[k]) {
            return;
        }
    }
    for (wchar_t *p = source; *p;) {
        wchar_t *end = p;
        while (*end && *end != '\n') {
            end++;
        }
        wchar_t save = *end;
        *end = 0;
        wchar_t *keyStart = p;
        while (*keyStart == ' ' || *keyStart == '\t') {
            keyStart++;
        }
        wchar_t *valStart = *keyStart == '"' ? readQuotedString(keyStart, item, 256) : 0;
        if (valStart) {
            while (*valStart == ' ' || *valStart == '\t') {
                valStart++;
            }
        }
        wchar_t *after = valStart && *valStart == '"' ? readQuotedString(valStart, val, 512) : 0;
        const wchar_t *t =
            after && *val && !textEqual(item, L"Language") ? lookupToken(item, val) : 0;
        *end = save;
        if (save) {
            end++;
        }
        if (outp - dst + (end - p) + (t ? textLength(t) : 0) + 2 >= OUTPUT_CAPACITY) {
            return;
        }
        if (t) {
            while (p <= valStart) {
                *outp++ = *p++;
            }
            outp = appendText(outp, t);
            p = after - 1;
        }
        while (p < end) {
            *outp++ = *p++;
        }
    }
    payload[i] = (BYTE *)dst;
    payloadSize[i] = (DWORD)(outp - dst) * 2;
}
static DWORD changeLabel(DWORD n, const char *from, const char *to) {
    DWORD a = 0, b = 0;
    while (from[a]) {
        a++;
    }
    while (to[b]) {
        b++;
    }
    if (n > BUFFER_CAPACITY - b || n < a) {
        return 0;
    }
    for (DWORD j = 0; j <= n - a; j++) {
        DWORD k = 0;
        while (k < a && fileBuffer[j + k] == from[k]) {
            k++;
        }
        if (k != a) {
            continue;
        }
        for (k = 0; k < j; k++) {
            options[k] = fileBuffer[k];
        }
        for (k = 0; k < b; k++) {
            options[j + k] = to[k];
        }
        for (k = j + a; k < n; k++) {
            options[k - a + b] = fileBuffer[k];
        }
        return n - a + b;
    }
    return 0;
}
static void prepareExtra(int i) {
    payload[i] = 0;
    payloadSize[i] = 0;
    if (i >= TITLES) {
        int index = 7 + i - TITLES;
        payload[i] = gameScript == LACINKA ? latinPacked[index] : packed[index];
        payloadSize[i] = gameScript == LACINKA ? latinSizes[index] : sizes[index];
        return;
    }
    if (i == PLATFORM_SERVER) {
        payload[i] = payload[SERVER_TEXT];
        payloadSize[i] = payloadSize[SERVER_TEXT];
        return;
    }
    const wchar_t *original = exists(backupPaths[i]) ? backupPaths[i] : targetPaths[i];
    DWORD n = readFile(original, fileBuffer);
    if (n == READ_ERROR) {
        return;
    }
    if (i <= CHAT) {
        mergeText(i, n);
    } else if (i == OPTIONS) {
        payloadSize[i] = changeLabel(n, "\"Clan Tag\"", "\"#Mova_ClanTag\"");
        if (payloadSize[i]) {
            payload[i] = (BYTE *)options;
        }
    } else {
        // Не замяняем уласныя прывітанні сервераў.
        DWORD hash = 2166136261u;
        for (DWORD j = 0; j < n; j++) {
            hash = (hash ^ (BYTE)fileBuffer[j]) * 16777619u;
        }
        if (hash == defaultHash[i - MOTD]) {
            payload[i] = packed[5 + i - MOTD];
            payloadSize[i] = sizes[5 + i - MOTD];
        }
    }
}
