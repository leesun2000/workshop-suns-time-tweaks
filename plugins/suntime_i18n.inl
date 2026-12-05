

enum SunUiLang {
    SUNT_LANG_EN = 0,
    SUNT_LANG_RU,
    SUNT_LANG_DE,
    SUNT_LANG_PL,
    SUNT_LANG_ZH,
    SUNT_LANG_COUNT
};

static SunUiLang g_uiLang = SUNT_LANG_EN;
static char g_uiLangOverride[32] = "auto";

struct SunLorePack {
    const wchar_t* workerName;
    const wchar_t* workerDesc;
    const wchar_t* extendedName;
    const wchar_t* extendedDesc;
    const wchar_t* standardName;
    const wchar_t* standardDesc;
    const wchar_t* patienceName;
    const wchar_t* patienceDesc;
    const wchar_t* commuteName;
    const wchar_t* commuteDesc;
    const wchar_t* strictName;
    const wchar_t* strictDesc;
};

struct SunPlainPack {
    const wchar_t* workerName;
    const wchar_t* workerDesc;
    const wchar_t* extendedName;
    const wchar_t* extendedDesc;
    const wchar_t* standardName;
    const wchar_t* standardDesc;
    const wchar_t* patienceName;
    const wchar_t* patienceDesc;
    const wchar_t* commuteName;
    const wchar_t* commuteDesc;
    const wchar_t* strictName;
    const wchar_t* strictDesc;
};

static const SunLorePack kLore[SUNT_LANG_COUNT] = {

    {
        L"The Soviet worker",
        L"A Party study of labour discipline and the daily journey between "
        L"home and workplace. Opens the way for working-day and commuting policies.",
        L"Extended working day",
        L"Raises the working day from %s to %s hours, with free time shortened "
        L"from %s to %s hours. Stays in force until cancelled.",
        L"Return to standard working day",
        L"Restores the standard %s-hour working day and %s hours of free time.",
        L"Orderly waiting discipline",
        L"Citizens will wait up to %s hours at a station before abandoning their "
        L"journey, instead of %s hours. Stays in force until cancelled.",
        L"Long-distance assignment tolerance",
        L"Allows vehicle journeys of up to %s hours and raises the limit on total "
        L"waiting and riding to %s hours (from %s-hour rides and a %s-hour combined "
        L"limit). Stays in force until cancelled.",
        L"Strict travel norms",
        L"Restores standard travel patience: %s h at stations, %s-hour rides, "
        L"and a %s-hour limit on total waiting and riding.",
    },

    {
        L"Советский рабочий",
        L"Партийное изучение трудовой дисциплины и ежедневного пути между домом "
        L"и работой. Открывает путь к политике рабочего дня и поездок на работу.",
        L"Удлинённый рабочий день",
        L"Продлевает рабочий день с %s до %s часов, сокращая свободное время "
        L"с %s до %s часов. Действует до отмены.",
        L"Возврат к обычному рабочему дню",
        L"Восстанавливает обычный %s-часовой рабочий день и %s часов свободного времени.",
        L"Дисциплина организованного ожидания",
        L"Граждане будут ждать на остановке до %s часов, прежде чем отказаться от поездки, "
        L"вместо %s часов. Действует до отмены.",
        L"Допуск дальних назначений",
        L"Разрешает поездки на транспорте до %s часов и поднимает лимит суммарного ожидания и езды "
        L"до %s часов (с %s-часовых поездок и общего лимита %s часов). Действует до отмены.",
        L"Строгие нормы поездок",
        L"Восстанавливает обычные нормы ожидания и поездок: %s ч на остановках, поездки до %s часов "
        L"и лимит %s часов на ожидание и езду вместе.",
    },

    {
        L"Der sowjetische Arbeiter",
        L"Eine Parteistudie zur Arbeitsdisziplin und zum täglichen Weg zwischen "
        L"Wohnung und Betrieb. Öffnet den Weg für Arbeits- und Pendelpolitik.",
        L"Verlängerter Arbeitstag",
        L"Hebt den Arbeitstag von %s auf %s Stunden und verkürzt die Freizeit "
        L"von %s auf %s Stunden. Bleibt in Kraft, bis es aufgehoben wird.",
        L"Rückkehr zum normalen Arbeitstag",
        L"Stellt den normalen %s-Stunden-Arbeitstag und %s Stunden Freizeit wieder her.",
        L"Ordnungsgemäße Wartedisziplin",
        L"Bürger warten an der Haltestelle bis zu %s Stunden, bevor sie die Fahrt "
        L"aufgeben, statt %s Stunden. Bleibt in Kraft, bis es aufgehoben wird.",
        L"Toleranz für weite Einsätze",
        L"Erlaubt Fahrzeugfahrten bis %s Stunden und hebt die Grenze für gesamtes "
        L"Warten und Fahren auf %s Stunden (von %s-Stunden-Fahrten und einem kombinierten "
        L"Limit von %s Stunden). Bleibt in Kraft, bis es aufgehoben wird.",
        L"Strenge Reisenormen",
        L"Stellt die normale Reisegeduld wieder her: %s h an Haltestellen, %s-Stunden-Fahrten "
        L"und eine Grenze von %s Stunden für Warten und Fahren zusammen.",
    },

    {
        L"Radziecki robotnik",
        L"Partyjne studium dyscypliny pracy i codziennej drogi między domem "
        L"a zakładem. Otwiera drogę do polityk dnia pracy i dojazdów.",
        L"Wydłużony dzień pracy",
        L"Podnosi dzień pracy z %s do %s godzin, skracając wolny czas "
        L"z %s do %s godzin. Obowiązuje do odwołania.",
        L"Powrót do standardowego dnia pracy",
        L"Przywraca standardowy %s-godzinny dzień pracy i %s godzin wolnego czasu.",
        L"Należyta dyscyplina oczekiwania",
        L"Obywatele będą czekać na przystanku do %s godzin, zanim porzucą podróż, "
        L"zamiast %s godzin. Obowiązuje do odwołania.",
        L"Tolerancja wobec dalekich przydziałów",
        L"Pozwala na przejazdy pojazdem do %s godzin i podnosi limit łącznego "
        L"oczekiwania i przejazdu do %s godzin (z %s-godzinnych przejazdów i łącznego "
        L"limitu %s godzin). Obowiązuje do odwołania.",
        L"Surowe normy podróży",
        L"Przywraca standardową cierpliwość w podróży: %s h na przystankach, %s-godzinne "
        L"przejazdy oraz limit %s godzin na oczekiwanie i przejazd łącznie.",
    },

    {
        L"苏维埃工人",
        L"党关于劳动纪律及住所与工作场所之间日常行程的研究。"
        L"由此开启工作日与通勤政策。",
        L"延长工作日",
        L"将工作日从 %s 小时提高到 %s 小时，并将闲暇从 %s 小时缩短到 %s 小时。"
        L"在取消之前一直有效。",
        L"恢复标准工作日",
        L"恢复标准的 %s 小时工作日与 %s 小时闲暇。",
        L"有序候车纪律",
        L"市民在车站最多候车 %s 小时才会放弃行程，而不是 %s 小时。"
        L"在取消之前一直有效。",
        L"放宽长途派遣",
        L"允许最长 %s 小时的乘车，并将候车与乘车合计上限提高到 %s 小时"
        L"（原先为 %s 小时乘车与 %s 小时合计上限）。在取消之前一直有效。",
        L"严格出行规范",
        L"恢复标准出行耐心：车站 %s 小时、乘车 %s 小时，"
        L"以及候车与乘车合计 %s 小时上限。",
    },
};

static const SunPlainPack kPlain[SUNT_LANG_COUNT] = {

    {
        L"Labour & commute policies",
        L"Unlocks adjustable workday and commuting research directives.",
        L"Workday %sh / free %sh",
        L"Set working day to %s hours and free time to %s hours (standard %s / %s). "
        L"Active until cancelled.",
        L"Workday %sh / free %sh",
        L"Restore standard working day (%s h) and free time (%s h).",
        L"Station wait %sh",
        L"Station wait %s hours (standard %s). Active until cancelled.",
        L"Ride %sh / travel soft-cap %sh",
        L"Vehicle ride max %s hours and travel soft-cap %s hours "
        L"(standard %s / %s). Active until cancelled.",
        L"Restore travel limits",
        L"Restore standard station wait (%s h), ride max (%s h), and travel soft-cap (%s h).",
    },

    {
        L"Политики труда и поездок",
        L"Открывает настраиваемые исследовательские директивы рабочего дня и поездок.",
        L"Работа %s ч / досуг %s ч",
        L"Рабочий день %s часов, свободное время %s часов (стандарт %s / %s). "
        L"Действует до отмены.",
        L"Работа %s ч / досуг %s ч",
        L"Вернуть стандартный рабочий день (%s ч) и свободное время (%s ч).",
        L"Ожидание на остановке %s ч",
        L"Ожидание на остановке %s часов (стандарт %s). Действует до отмены.",
        L"Поездка %s ч / мягкий лимит %s ч",
        L"Макс. поездка %s часов и мягкий лимит пути %s часов "
        L"(стандарт %s / %s). Действует до отмены.",
        L"Вернуть лимиты поездок",
        L"Вернуть стандарт: ожидание (%s ч), макс. поездку (%s ч) и мягкий лимит пути (%s ч).",
    },

    {
        L"Arbeits- und Pendelpolitik",
        L"Schaltet einstellbare Forschungsdirektiven für Arbeitstag und Pendeln frei.",
        L"Arbeit %sh / Freizeit %sh",
        L"Arbeitstag auf %s Stunden und Freizeit auf %s Stunden setzen (Standard %s / %s). "
        L"Aktiv bis zur Aufhebung.",
        L"Arbeit %sh / Freizeit %sh",
        L"Standard-Arbeitstag (%s h) und Freizeit (%s h) wiederherstellen.",
        L"Haltestellenwarten %sh",
        L"Haltestellenwarten %s Stunden (Standard %s). Aktiv bis zur Aufhebung.",
        L"Fahrt %sh / weiches Reiselimit %sh",
        L"Max. Fahrzeugfahrt %s Stunden und weiches Reiselimit %s Stunden "
        L"(Standard %s / %s). Aktiv bis zur Aufhebung.",
        L"Reiselimits wiederherstellen",
        L"Standard wiederherstellen: Haltestellenwarten (%s h), max. Fahrt (%s h) und weiches Reiselimit (%s h).",
    },

    {
        L"Polityki pracy i dojazdów",
        L"Odblokowuje ustawialne dyrektywy badawcze dotyczące dnia pracy i dojazdów.",
        L"Praca %sh / wolne %sh",
        L"Ustaw dzień pracy na %s godzin i wolny czas na %s godzin (standard %s / %s). "
        L"Aktywne do anulowania.",
        L"Praca %sh / wolne %sh",
        L"Przywróć standardowy dzień pracy (%s h) i wolny czas (%s h).",
        L"Czekanie na przystanku %sh",
        L"Czekanie na przystanku %s godzin (standard %s). Aktywne do anulowania.",
        L"Przejazd %sh / miękki limit podróży %sh",
        L"Maks. przejazd %s godzin i miękki limit podróży %s godzin "
        L"(standard %s / %s). Aktywne do anulowania.",
        L"Przywróć limity podróży",
        L"Przywróć standard: czekanie na przystanku (%s h), maks. przejazd (%s h) "
        L"i miękki limit podróży (%s h).",
    },

    {
        L"劳动与通勤政策",
        L"解锁可调节的工作日与通勤研究指令。",
        L"工作日 %sh / 闲暇 %sh",
        L"将工作日设为 %s 小时、闲暇设为 %s 小时（原版 %s / %s）。"
        L"取消前一直有效。",
        L"工作日 %sh / 闲暇 %sh",
        L"恢复原版工作日（%s 小时）与闲暇（%s 小时）。",
        L"候车 %sh",
        L"车站候车 %s 小时（原版 %s）。取消前一直有效。",
        L"乘车 %sh / 软上限 %sh",
        L"最长乘车 %s 小时，行程软上限 %s 小时"
        L"（原版 %s / %s）。取消前一直有效。",
        L"恢复出行限制",
        L"恢复原版：候车 %s 小时、乘车 %s 小时、软上限 %s 小时。",
    },
};

static const char* SunLangName(SunUiLang lang)
{
    switch (lang) {
    case SUNT_LANG_RU: return "ru";
    case SUNT_LANG_DE: return "de";
    case SUNT_LANG_PL: return "pl";
    case SUNT_LANG_ZH: return "zh";
    default: return "en";
    }
}

static SunUiLang ParseUiLangToken(const char* s)
{
    if (!s || !s[0]) return SUNT_LANG_EN;
    char buf[64];
    size_t n = 0;
    for (; s[n] && n + 1 < sizeof(buf); n++) {
        char c = s[n];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') break;
        buf[n] = c;
    }
    buf[n] = 0;

    if (!buf[0] || strcmp(buf, "auto") == 0 || strcmp(buf, "default") == 0)
        return SUNT_LANG_EN;

    if (strcmp(buf, "en") == 0 || strcmp(buf, "english") == 0 ||
        strcmp(buf, "sovietenglish") == 0)
        return SUNT_LANG_EN;
    if (strcmp(buf, "ru") == 0 || strcmp(buf, "russian") == 0 ||
        strcmp(buf, "sovietrussian") == 0)
        return SUNT_LANG_RU;
    if (strcmp(buf, "de") == 0 || strcmp(buf, "german") == 0 ||
        strcmp(buf, "deutsch") == 0 || strcmp(buf, "sovietgerman") == 0)
        return SUNT_LANG_DE;
    if (strcmp(buf, "pl") == 0 || strcmp(buf, "polish") == 0 ||
        strcmp(buf, "polski") == 0 || strcmp(buf, "sovietpolish") == 0)
        return SUNT_LANG_PL;
    if (strcmp(buf, "zh") == 0 || strcmp(buf, "cn") == 0 ||
        strcmp(buf, "schinese") == 0 || strcmp(buf, "chinese") == 0 ||
        strcmp(buf, "simplifiedchinese") == 0 ||
        strcmp(buf, "sovietchinese") == 0)
        return SUNT_LANG_ZH;

    if (strcmp(buf, "tchinese") == 0 || strcmp(buf, "chinesetraditional") == 0 ||
        strcmp(buf, "sovietchinesetraditional") == 0)
        return SUNT_LANG_ZH;

    return SUNT_LANG_EN;
}

static bool ReadLanguage2FromConfig(char* out, size_t outN)
{
    out[0] = 0;
    const char* paths[] = {
        "media_soviet\\config.ini",
        "media_soviet/config.ini",
        NULL,
        NULL,
    };
    char viaBase[MAX_PATH];
    if (g_baseDir && g_baseDir[0]) {
        _snprintf_s(viaBase, sizeof(viaBase), _TRUNCATE,
                    "%s\\..\\media_soviet\\config.ini", g_baseDir);
        paths[2] = viaBase;
    }

    for (int i = 0; paths[i]; i++) {
        FILE* f = nullptr;
        if (fopen_s(&f, paths[i], "r") != 0 || !f) continue;
        char line[512];
        while (fgets(line, sizeof(line), f)) {
            char* p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (_strnicmp(p, "$TEXT", 5) != 0) continue;
            p += 5;
            while (*p == ' ' || *p == '\t') p++;
            if (_strnicmp(p, "LANGUAGE2", 9) != 0) continue;
            p += 9;
            while (*p == ' ' || *p == '\t') p++;
            Trim(p);
            if (!p[0]) continue;
            _snprintf_s(out, outN, _TRUNCATE, "%s", p);
            fclose(f);
            return true;
        }
        fclose(f);
    }
    return false;
}

static SunUiLang LangFromWindowsUi()
{
    LANGID id = GetUserDefaultUILanguage();
    switch (PRIMARYLANGID(id)) {
    case LANG_RUSSIAN: return SUNT_LANG_RU;
    case LANG_GERMAN:  return SUNT_LANG_DE;
    case LANG_POLISH:  return SUNT_LANG_PL;
    case LANG_CHINESE: return SUNT_LANG_ZH;
    default:           return SUNT_LANG_EN;
    }
}

static SunUiLang DetectUiLanguage()
{

    if (g_uiLangOverride[0] && _stricmp(g_uiLangOverride, "auto") != 0)
        return ParseUiLangToken(g_uiLangOverride);

    char lang2[64] = {};
    if (ReadLanguage2FromConfig(lang2, sizeof(lang2))) {
        if (_stricmp(lang2, "auto") != 0)
            return ParseUiLangToken(lang2);
    }

    return LangFromWindowsUi();
}
