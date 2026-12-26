#pragma once

// Індэкс патрэбны толькі падчас зборкі аднаго слоўніка.
// Параўноўваем поўны тэкст, каб супадзенне хэшаў не згубіла пераклад.
enum { INDEX_SIZE = 16384, INDEX_MASK = INDEX_SIZE - 1 };
typedef struct {
    const wchar_t *text;
    int length;
} QuotedField;

static QuotedField fields[INDEX_SIZE];
static int indexFull;

static DWORD fieldHash(const wchar_t *text, int length) {
    DWORD hash = 2166136261u;
    for (int i = 0; i < length; ++i) {
        hash = (hash ^ asciiLower(text[i])) * 16777619u;
    }
    return hash;
}

static QuotedField *findFieldSlot(const wchar_t *text, int length) {
    DWORD slot = fieldHash(text, length) & INDEX_MASK;
    for (int probe = 0; probe < INDEX_SIZE; ++probe) {
        QuotedField *field = &fields[slot];
        if (!field->text) {
            return field;
        }
        if (field->length == length) {
            int i = 0;
            while (i < length && asciiLower(text[i]) == asciiLower(field->text[i])) {
                ++i;
            }
            if (i == length) {
                return field;
            }
        }
        slot = (slot + 1) & INDEX_MASK;
    }
    return NULL;
}

// Захоўваем ранейшыя правілы пошуку ў двукоссі, у тым ліку для старых усталяванняў.
static void indexFields(const wchar_t *text) {
    const wchar_t *start = NULL;
    for (; *text && !indexFull; ++text) {
        if (*text != '"') {
            continue;
        }
        if (start && text > start && text - start <= 125) {
            int length = (int)(text - start);
            QuotedField *field = findFieldSlot(start, length);
            if (!field) {
                indexFull = 1;
                return;
            }
            field->text = start;
            field->length = length;
        }
        start = text + 1;
    }
}

static void resetIndex(const wchar_t *text) {
    for (int i = 0; i < INDEX_SIZE; ++i) {
        fields[i].text = NULL;
    }
    indexFull = 0;
    indexFields(text);
}

static int containsToken(wchar_t *buffer, const wchar_t *key) {
    int length = textLength(key);
    if (indexFull || length > 125) {
        return hasKey(buffer, key);
    }
    QuotedField *field = findFieldSlot(key, length);
    return field ? field->text != NULL : hasKey(buffer, key);
}
