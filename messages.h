#pragma once

// Парадак моў той жа, што і ў спісе выбару мовы.
enum { LANG_RU, LANG_BE, LANG_EN };
static int language = LANG_BE;
enum Message {
    MSG_CANCEL, MSG_CLOSE, MSG_YES, MSG_BROWSER, MSG_ARCHIVES, MSG_TEXT, MSG_RUNNING,
    MSG_BROWSE,
    MSG_ERROR, MSG_RECOVERY, MSG_DICT_ERROR, MSG_PATH_ERROR,
    MSG_PACKAGE,
    MSG_CONFLICTS,
    MSG_RESOURCES,
    MSG_MATCHED,
    MSG_LANGUAGE,
    MSG_FOLDER,
    MSG_MISSING,
    MSG_SELECT,
    MSG_NO_PATH,
    MSG_CONFLICT,
    MSG_INSTALLED,
    MSG_INCOMPLETE,
    MSG_NOT_INSTALLED,
    MSG_PROTECTED,
    MSG_OTHER_PACK,
    MSG_ENGLISH,
    MSG_VERIFY,
    MSG_CLOSE_GAME,
    MSG_INSTALL,
    MSG_REMOVE,
    MSG_WINDOW_ERROR,
    MSG_CONFIRM_REMOVE,
    MSG_CONFIRM_INSTALL,
    MSG_REMOVED,
    MSG_MAIN, MSG_SETTINGS, MSG_ABOUT, MSG_DETECT, MSG_PREFS, MSG_INFO, MSG_CONTENT, MSG_HELP, MSG_DEVELOPER,
    MSG_SUCCESS,
};

static const wchar_t *const messages[][3] = {
    [MSG_CANCEL] = {L"Отмена", L"Скасаваць", L"Cancel"},
    [MSG_CLOSE] = {L"Закрыть", L"Закрыць", L"Close"},
    [MSG_YES] = {L"Подтвердить", L"Пацвердзіць", L"Confirm"},
    [MSG_BROWSER] = {L"Браузер серверов", L"Браўзер сервераў", L"Server browser"},
    [MSG_ARCHIVES] = {L"Архивов VPK", L"Архіваў VPK", L"VPK archives"},
    [MSG_TEXT] = {L"Файлов TXT", L"Файлаў TXT", L"TXT files"},
    [MSG_RUNNING] = {L"Mova Source уже запущена", L"Mova Source ужо запушчана", L"Mova Source is already running"},
    [MSG_BROWSE] = {
        L"Выберите библиотеку Steam с папкой steamapps",
        L"Выберыце бібліятэку Steam з папкай steamapps",
        L"Choose the Steam library containing steamapps",
    },
    [MSG_DICT_ERROR] = {
        L"Словарь не читается. Проверьте файлы игры в Steam.",
        L"Не ўдалося прачытаць слоўнік. Праверце файлы гульні ў Steam.",
        L"Cannot read a dictionary. Verify game files in Steam.",
    },
    [MSG_PATH_ERROR] = {
        L"Проверьте папку игры и вложенные каталоги.",
        L"Праверце папку гульні і ўкладзеныя каталогі.",
        L"Check the game folder and its subdirectories.",
    },
    [MSG_RECOVERY] = {
        L"Восстановление не завершено. Сохраните файлы .cssby-* и проверьте пути в отчёте.",
        L"Аднаўленне не завершана. Захавайце файлы .cssby-* і праверце шляхі ў справаздачы.",
        L"Recovery incomplete. Keep all .cssby-* files and check the paths in the report.",
    },
    [MSG_ERROR] = {
        L"Операция не завершена. Закройте игру, проверьте доступ к файлам и откройте отчёт.",
        L"Аперацыя не завершана. Закрыйце гульню, праверце доступ да файлаў і адкрыйце справаздачу.",
        L"Operation incomplete. Close the game, check file access and open the report.",
    },
    [MSG_PACKAGE] = {
        L"Пакет",
        L"Пакет",
        L"Pack",
    },
    [MSG_CONFLICTS] = {
        L"Другие файлы в custom (возможен конфликт)",
        L"Іншыя файлы ў custom (магчымы канфлікт)",
        L"Other files in custom (possible conflict)",
    },
    [MSG_RESOURCES] = {
        L"Обычные каталоги ресурсов",
        L"Звычайныя каталогі рэсурсаў",
        L"Standard resource folders",
    },
    [MSG_MATCHED] = {
        L"Найдено ключей: ",
        L"Знойдзена ключоў: ",
        L"Matched keys: ",
    },
    [MSG_LANGUAGE] = {
        L"Язык программы",
        L"Мова праграмы",
        L"App language",
    },
    [MSG_FOLDER] = {
        L"Папка игры",
        L"Папка гульні",
        L"Game folder",
    },
    [MSG_MISSING] = {
        L"Игра не найдена. Выберите библиотеку Steam.",
        L"Гульня не знойдзена. Выберыце бібліятэку Steam.",
        L"Game not found. Select your Steam library.",
    },
    [MSG_SELECT] = {
        L"Выбрать…",
        L"Выбраць…",
        L"Browse…",
    },
    [MSG_NO_PATH] = {
        L"Нет пути к игре",
        L"Няма шляху да гульні",
        L"Game not located",
    },
    [MSG_CONFLICT] = {
        L"Конфликт файлов",
        L"Канфлікт файлаў",
        L"Conflicting files",
    },
    [MSG_INSTALLED] = {
        L"Перевод установлен",
        L"Пераклад усталяваны",
        L"Translation installed",
    },
    [MSG_INCOMPLETE] = {
        L"Неполная установка",
        L"Няпоўная ўсталёўка",
        L"Incomplete installation",
    },
    [MSG_NOT_INSTALLED] = {
        L"Перевод не установлен",
        L"Пераклад не ўсталяваны",
        L"Translation not installed",
    },
    [MSG_PROTECTED] = {
        L"Проверьте файлы. Изменённые данные защищены.",
        L"Праверце файлы. Змененыя даныя абаронены.",
        L"Check files. Modified data is protected.",
    },
    [MSG_OTHER_PACK] = {
        L"Другие переводы в custom могут мешать установке.",
        L"Іншыя пераклады ў custom могуць замінаць усталяванню.",
        L"Other translations in custom may interfere.",
    },
    [MSG_ENGLISH] = {
        L"Язык игры в Steam должен быть English.",
        L"У Steam выберыце англійскую мову гульні.",
        L"Set the game language to English in Steam.",
    },
    [MSG_VERIFY] = {
        L"Проверить файлы",
        L"Праверыць файлы",
        L"Check files",
    },
    [MSG_CLOSE_GAME] = {
        L"Закройте игру перед установкой или удалением.",
        L"Перад усталяваннем ці выдаленнем закрыйце гульню.",
        L"Close the game before installing or removing the translation.",
    },
    [MSG_INSTALL] = {
        L"Установить",
        L"Усталяваць",
        L"Install",
    },
    [MSG_REMOVE] = {
        L"Удалить",
        L"Выдаліць",
        L"Remove",
    },
    [MSG_WINDOW_ERROR] = {
        L"Ошибка окна",
        L"Памылка акна",
        L"Window error",
    },
    [MSG_CONFIRM_REMOVE] = {
        L"Удалить только перевод?\n\n",
        L"Выдаліць пераклад і аднавіць арыгіналы?\n\n",
        L"Remove only the translation?\n\n",
    },
    [MSG_CONFIRM_INSTALL] = {
        L"Установить белорусский перевод?\n\n",
        L"Усталяваць беларускі пераклад? Праграма захавае копіі файлаў перад заменай.\n\n",
        L"Install the Belarusian translation?\n\n",
    },
    [MSG_REMOVED] = {
        L"Пакет удалён.",
        L"Пакет выдалены.",
        L"Pack removed.",
    },
    [MSG_MAIN] = {L"Перевод", L"Пераклад", L"Translation"},
    [MSG_SETTINGS] = {L"Настройки", L"Налады", L"Settings"},
    [MSG_ABOUT] = {L"О программе", L"Пра праграму", L"About"},
    [MSG_DETECT] = {L"Найти игру автоматически", L"Знайсці гульню аўтаматычна", L"Detect game automatically"},
    [MSG_PREFS] = {L"Выберите папку библиотеки Steam вручную или повторите автоматический поиск.", L"Выберыце папку бібліятэкі Steam уручную або паўтарыце аўтаматычны пошук.", L"Select your Steam library manually or search again."},
    [MSG_INFO] = {L"Неофициальный белорусский перевод для Counter-Strike: Source.", L"Неафіцыйны беларускі пераклад для Counter-Strike: Source.", L"Unofficial Belarusian translation for Counter-Strike: Source."},
    [MSG_CONTENT] = {L"Меню, настройки, браузер серверов, чат и описания 18 карт.", L"Меню, налады, браўзер сервераў, чат і апісанні 18 мап.", L"Menus, settings, server browser, chat and descriptions of 18 maps."},
    [MSG_DEVELOPER] = {L"Разработчик — BreakVan (GitHub)", L"Распрацоўшчык — BreakVan (GitHub)", L"Developer — BreakVan (GitHub)"},
    [MSG_HELP] = {L"Язык программы не влияет на язык перевода игры.", L"Мова праграмы не ўплывае на мову перакладу гульні.", L"The app language does not change the game translation."},
    [MSG_SUCCESS] = {
        L"Файлы проверены. Перезапустите CS:S с языком English.",
        L"Файлы правераны. Запусціце гульню.",
        L"Files verified. Restart CS:S with English selected.",
    },
};

static const wchar_t *tr(enum Message id) {
    return messages[id][language];
}
