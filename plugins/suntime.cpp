

#include "tesmio_plugin.h"

#include <math.h>

#define VANILLA_WORK_HOURS  8.0f
#define VANILLA_FREE_HOURS  16.0f
#define DAY_HOURS           24.0f

static const float kVanillaWorkFrac = VANILLA_WORK_HOURS / DAY_HOURS;
static const float kVanillaFreeFrac = VANILLA_FREE_HOURS / DAY_HOURS;

#define RVA_WORK_FRAC  0x9512E0
#define RVA_FREE_FRAC  0x9513CC

static const BYTE kSchedStoreOp[] = { 0xC7, 0x45, 0x24 };

static const DWORD kWorkStores[] = {
    0x57B146, 0x57B2F8, 0x57BA3F, 0x57BBAB,
    0x57C298, 0x57C404, 0x57CAF1, 0x57CC5D,
};
static const DWORD kFreeStores[] = {
    0x57B209, 0x57B365, 0x57BAEB, 0x57BC05,
    0x57C344, 0x57C45E, 0x57CB9D, 0x57CCB7,
};
static const DWORD kWorkLoads[] = {
    0x5805CA, 0x5806FF, 0x580A6E, 0x5816D8, 0x582C26, 0x582DA0,
    0x5837F3,
};
static const DWORD kFreeLoads[] = {
    0x580820, 0x58094D, 0x581069, 0x581D47,
    0x58316D, 0x583309, 0x583939, 0x5839A1,
    0x583707,
};

#define RVA_UI_FREE_DENOM    0x7FBEB8
#define RVA_UI_FREE_MUL16    0x7FBEC7
#define RVA_UI_WORK_DENOM    0x7FC8C1
#define RVA_UI_WORK_MUL8     0x7FC8D0
#define RVA_UI_RIDE_DIV380   0x7FD9E1
#define RVA_UI_RIDE_MUL4     0x7FDAA3
#define RVA_UI_RIDE_DENOM    0x7FDAB7
#define RVA_UI_WAIT_DENOM    0x7FE0DA
#define RVA_UI_WAIT_MUL60    0x7FE0E9
#define RVA_UI_TRAVEL_DENOM  0x7FE2F0
#define RVA_UI_8_0           0x951DB0
#define RVA_UI_16_0          0x951EC4
#define RVA_UI_4_0           0x951BE0
#define RVA_UI_60_0          0x952064
#define RVA_UI_380_0         0x9524A4

static const BYTE kUiDenomOp[] = { 0xC7, 0x44, 0x24, 0x28 };

#define VANILLA_STATION_WAIT  1.0f
#define VANILLA_RIDE_MAX      4.0f
#define VANILLA_RIDE_2        2.0f
#define VANILLA_RIDE_3        3.0f
#define VANILLA_RIDE_15       1.5f
#define VANILLA_TRAVEL_SOFT   5.0f
#define VANILLA_TRAVEL_TYPE4  2.0f
#define VANILLA_FREE_ACTIVITY 16.0f

#define RVA_TRAVEL_SOFT   0x951C70
#define RVA_TRAVEL_TYPE4  0x951838

static const BYTE kStationStoreOp[] = { 0xC7, 0x45, 0x24 };
static const BYTE kRideStoreOp[] = { 0x41, 0xC7, 0x45, 0x18 };

static const DWORD kStationStores[] = {
    0x57A728, 0x57A7F9, 0x57A8BB, 0x57A9B5, 0x57AA11,
    0x57AB0B, 0x57B6CF, 0x57BF28, 0x57C781, 0x57CFDA,
};
static const DWORD kRideMaxStores[] = {
    0x5232FF, 0x523350, 0x523459, 0x523499,
};
static const DWORD kRide2Stores[] = { 0x5232F5, 0x5235A1 };
static const DWORD kRide3Stores[] = { 0x52333E };
static const DWORD kRide15Stores[] = { 0x523327 };
static const DWORD kTravelSoftLoads[] = {
    0x588B27, 0x588C1A, 0x588C7C,
};
static const DWORD kTravelType4Loads[] = {
    0x588B1D, 0x588C72,
};

struct Pattern {
    const char* name;
    const char* hex;
    size_t siteOff;
};

static const Pattern kPatStationCmp = {
    "station wait compare",
    "0F 28 C6 F3 0F 58 43 68 41 0F 2F C0 F3 0F 11 43 68 0F 86 ?? ?? ?? ??", 8};

static const Pattern kPatVehicleCmp = {
    "vehicle travel compare",
    "F3 0F 58 43 6C 0F 2F 05 ?? ?? ?? ?? F3 0F 11 43 6C 0F 86 ?? ?? ?? ??", 5};

static const Pattern kPatFreeEnd = {
    "free activity end compare",
    "F3 0F 10 43 30 41 0F 2F C0 0F 86 ?? ?? ?? ??", 5};

static const Pattern kPatFreeGate = {
    "free activity gate",
    "F3 0F 10 05 ?? ?? ?? ?? 0F 2F 43 30 76 ??", 0};

static const Pattern kPatLoads = {
    "xmm7/xmm8 limit loads",
    "F3 0F 10 3D ?? ?? ?? ?? 45 0F 29 43 98 F3 44 0F 10 05 ?? ?? ?? ??", 0};

static const size_t kXmm8LoadOff = 13;
static const BYTE kStationCmpOrig[9] = {
    0x41, 0x0F, 0x2F, 0xC0, 0xF3, 0x0F, 0x11, 0x43, 0x68};
static const size_t kFreeCmpLen = 10;

#define BLOCK_SIZE      0x80
#define CAVE_STATION    0x00
#define CAVE_FREE       0x20
#define SLOT_CMP_STN    0x40
#define SLOT_CMP_VEH    0x44
#define SLOT_CMP_SEC    0x48
#define SLOT_CMP_FEND   0x4C
#define SLOT_CMP_FGATE  0x50

#define SLOT_WORK      0
#define SLOT_FREE      1
#define SLOT_SOFT      2
#define SLOT_TYPE4     3
#define SLOT_UI_WORK     4
#define SLOT_UI_FREE     5
#define SLOT_UI_RIDE     6
#define SLOT_UI_WAIT60   7
#define SLOT_UI_RIDE_DIV 8

static int   g_enabled = 1;

static const int g_patchAlts = 1;
static const int g_patchType4 = 1;
static const int g_patchUi = 1;
static const int g_patchLive = 1;

static float g_workHours = 12.0f;
static float g_freeHours = 12.0f;
static float g_stationWait = 2.0f;
static float g_rideMax = 8.0f;
static float g_ride2 = 4.0f;
static float g_ride3 = 6.0f;
static float g_ride15 = 3.0f;
static float g_travelSoft = 10.0f;
static float g_travelType4 = 4.0f;
static float g_freeActivity = VANILLA_FREE_ACTIVITY;

static float* g_slot;
static BYTE*  g_block;

static float g_baseStnTicks = 60.0f;
static float g_baseVehTicks = 380.0f;
static float g_baseFreeEnd = 60.0f;
static float g_baseFreeGate = 60.0f;
static bool  g_haveLiveBases = false;

static bool WriteCode(void* at, const void* bytes, size_t n, const char* what);
static void DiagSanity(const char* tag);

#define RVA_RESEARCH_REFRESH     0x315120
#define RVA_NEWRAILTRACK_NAME    0x8F3620
#define OFF_RESEARCH_BEGIN       0x11818
#define OFF_RESEARCH_END         0x11820
#define RESEARCH_STRIDE          0x138
#define OFF_RESEARCH_PROGRESS    0x120
#define RESEARCH_REFRESH_STOLEN  23

#define SUNT_TEXT_BASE 9200100

static int g_mandates = 1;
static int g_loreFriendly = 1;

static int   g_diag = 0;
static int   g_diagIntervalMs = 10000;
static HANDLE g_diagFile = INVALID_HANDLE_VALUE;
static DWORD  g_diagLastBeat = 0;
static unsigned g_diagRefreshN = 0;
static unsigned g_diagStringHits = 0;
static unsigned g_diagApplyN = 0;
static void* g_diagLastGame = nullptr;
static void Diagf(const char* fmt, ...);
static void DiagOpen();
static void DiagTickTable(const char* tag);
static void DiagResearchDump(void* game, const char* tag);
static const char* MaskText(int mask, char* out, size_t n);
static float ResearchProgress(void* game, const char* name);

struct MandateTargets {
    float workHours;
    float freeHours;
    float stationWait;
    float rideMax;
    float ride2;
    float ride3;
    float ride15;
    float travelSoft;
    float travelType4;
    float freeActivity;
};

static MandateTargets g_targets;
static int g_appliedMask = -1;

static const BYTE kResearchRefreshPrologue[] = {

    0x40, 0x57,
    0x48, 0x83, 0xEC, 0x60,
    0x48, 0x8D, 0x15, 0xF3, 0xE4, 0x5D, 0x00,
    0xC7, 0x81, 0xFC, 0x17, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00
};

typedef void (*t_ResearchRefresh)(void* game);
static t_ResearchRefresh o_ResearchRefresh;

static bool InstallResearchRefreshHook(void* detour, void** trampolineOut)
{
    BYTE* target = g_exeBase + RVA_RESEARCH_REFRESH;
    const size_t stolen = RESEARCH_REFRESH_STOLEN;
    if (sizeof(kResearchRefreshPrologue) != stolen) {
        Logf("hook FAILED  research refresh    prologue table size mismatch");
        return false;
    }
    if (memcmp(target, kResearchRefreshPrologue, stolen) != 0) {
        Logf("hook FAILED  research refresh    prologue mismatch - wrong game build, refusing to patch");
        char hex[128]; int o = 0;
        for (size_t i = 0; i < stolen && o < 120; i++)
            o += _snprintf_s(hex + o, sizeof(hex) - o, _TRUNCATE, "%02X ", target[i]);
        Logf("             found: %s", hex);
        return false;
    }

    const char* name = (const char*)(g_exeBase + RVA_NEWRAILTRACK_NAME);
    if (memcmp(name, "newrailtrack", 12) != 0 || name[12] != '\0') {
        Logf("hook FAILED  research refresh    newrailtrack string missing at rva 0x%X",
             RVA_NEWRAILTRACK_NAME);
        return false;
    }

    BYTE* tramp = AllocNear(target, 64);
    if (!tramp) {
        Logf("hook FAILED  research refresh    (AllocNear)");
        return false;
    }

    size_t t = 0;
    tramp[t++] = 0x40; tramp[t++] = 0x57;
    tramp[t++] = 0x48; tramp[t++] = 0x83; tramp[t++] = 0xEC; tramp[t++] = 0x60;
    tramp[t++] = 0x48; tramp[t++] = 0xBA;
    *(void**)(tramp + t) = (void*)name;
    t += 8;
    tramp[t++] = 0xC7; tramp[t++] = 0x81; tramp[t++] = 0xFC; tramp[t++] = 0x17;
    tramp[t++] = 0x01; tramp[t++] = 0x00; tramp[t++] = 0x00; tramp[t++] = 0x00;
    tramp[t++] = 0x00; tramp[t++] = 0x00;
    tramp[t++] = 0xFF; tramp[t++] = 0x25;
    *(DWORD*)(tramp + t) = 0;
    t += 4;
    *(void**)(tramp + t) = target + stolen;
    t += 8;
    FlushInstructionCache(GetCurrentProcess(), tramp, t);

    BYTE patch[32];
    if (stolen > sizeof(patch)) {
        Logf("hook FAILED  research refresh    stolen too large");
        return false;
    }
    patch[0] = 0xFF; patch[1] = 0x25;
    *(DWORD*)(patch + 2) = 0;
    *(void**)(patch + 6) = detour;
    for (size_t i = 14; i < stolen; i++)
        patch[i] = 0x90;

    if (!WriteCode(target, patch, stolen, "research refresh")) {
        Logf("hook FAILED  research refresh    (WriteCode)");
        return false;
    }

    *trampolineOut = tramp;
    Logf("hook ok      research refresh    target=%p tramp=%p (rip-lea→movabs, %zu bytes)",
         target, tramp, stolen);
    return true;
}

typedef wchar_t* (*t_GetString)(void*, int);
static t_GetString o_GetString;

static wchar_t g_strWorkerName[128];
static wchar_t g_strWorkerDesc[512];
static wchar_t g_strExtendedName[128];
static wchar_t g_strExtendedDesc[512];
static wchar_t g_strStandardName[128];
static wchar_t g_strStandardDesc[512];
static wchar_t g_strPatienceName[128];
static wchar_t g_strPatienceDesc[512];
static wchar_t g_strCommuteName[128];
static wchar_t g_strCommuteDesc[512];
static wchar_t g_strStrictName[128];
static wchar_t g_strStrictDesc[512];

#include "suntime_i18n.inl"

static void FmtHoursW(wchar_t* out, size_t n, float h)
{
    if (fabsf(h - floorf(h + 0.5f)) < 0.05f)
        swprintf_s(out, n, L"%.0f", h);
    else
        swprintf_s(out, n, L"%.1f", h);
}

static void RebuildMandateStrings()
{
    wchar_t wh[32], fh[32], sw[32], rm[32], soft[32];
    wchar_t vWh[32], vFh[32], vSw[32], vRm[32], vSoft[32];
    FmtHoursW(wh, 32, g_targets.workHours);
    FmtHoursW(fh, 32, g_targets.freeHours);
    FmtHoursW(sw, 32, g_targets.stationWait);
    FmtHoursW(rm, 32, g_targets.rideMax);
    FmtHoursW(soft, 32, g_targets.travelSoft);
    FmtHoursW(vWh, 32, VANILLA_WORK_HOURS);
    FmtHoursW(vFh, 32, VANILLA_FREE_HOURS);
    FmtHoursW(vSw, 32, VANILLA_STATION_WAIT);
    FmtHoursW(vRm, 32, VANILLA_RIDE_MAX);
    FmtHoursW(vSoft, 32, VANILLA_TRAVEL_SOFT);

    g_uiLang = DetectUiLanguage();
    if (g_uiLang < 0 || g_uiLang >= SUNT_LANG_COUNT)
        g_uiLang = SUNT_LANG_EN;

    if (g_loreFriendly) {
        const SunLorePack& p = kLore[g_uiLang];
        wcscpy_s(g_strWorkerName, p.workerName);
        wcscpy_s(g_strWorkerDesc, p.workerDesc);
        wcscpy_s(g_strExtendedName, p.extendedName);
        swprintf_s(g_strExtendedDesc, p.extendedDesc, vWh, wh, vFh, fh);
        wcscpy_s(g_strStandardName, p.standardName);
        swprintf_s(g_strStandardDesc, p.standardDesc, vWh, vFh);
        wcscpy_s(g_strPatienceName, p.patienceName);
        swprintf_s(g_strPatienceDesc, p.patienceDesc, sw, vSw);
        wcscpy_s(g_strCommuteName, p.commuteName);
        swprintf_s(g_strCommuteDesc, p.commuteDesc, rm, soft, vRm, vSoft);
        wcscpy_s(g_strStrictName, p.strictName);
        swprintf_s(g_strStrictDesc, p.strictDesc, vSw, vRm, vSoft);
    } else {
        const SunPlainPack& p = kPlain[g_uiLang];
        wcscpy_s(g_strWorkerName, p.workerName);
        wcscpy_s(g_strWorkerDesc, p.workerDesc);
        swprintf_s(g_strExtendedName, p.extendedName, wh, fh);
        swprintf_s(g_strExtendedDesc, p.extendedDesc, wh, fh, vWh, vFh);
        swprintf_s(g_strStandardName, p.standardName, vWh, vFh);
        swprintf_s(g_strStandardDesc, p.standardDesc, vWh, vFh);
        swprintf_s(g_strPatienceName, p.patienceName, sw);
        swprintf_s(g_strPatienceDesc, p.patienceDesc, sw, vSw);
        swprintf_s(g_strCommuteName, p.commuteName, rm, soft);
        swprintf_s(g_strCommuteDesc, p.commuteDesc, rm, soft, vRm, vSoft);
        swprintf_s(g_strStrictName, p.strictName, vRm, vSoft);
        swprintf_s(g_strStrictDesc, p.strictDesc, vSw, vRm, vSoft);
    }

    Logf("suntime  UI language=%s (override=%s lore=%d)",
         SunLangName(g_uiLang),
         g_uiLangOverride[0] ? g_uiLangOverride : "auto",
         g_loreFriendly);
}

static wchar_t* MandateString(int id)
{
    switch (id) {
    case 9200100: return g_strExtendedName;
    case 9200101: return g_strExtendedDesc;
    case 9200102: return g_strStandardName;
    case 9200103: return g_strStandardDesc;
    case 9200104: return g_strPatienceName;
    case 9200105: return g_strPatienceDesc;
    case 9200106: return g_strCommuteName;
    case 9200107: return g_strCommuteDesc;
    case 9200108: return g_strStrictName;
    case 9200109: return g_strStrictDesc;
    case 9200110: return g_strWorkerName;
    case 9200111: return g_strWorkerDesc;
    default: return nullptr;
    }
}

static wchar_t* h_GetString(void* self, int id)
{
    if (id >= SUNT_TEXT_BASE && id < SUNT_TEXT_BASE + 100) {
        wchar_t* s = MandateString(id);
        if (s) {
            if (g_diag >= 2) {
                g_diagStringHits++;
                if ((g_diagStringHits % 25u) == 1u)
                    Diagf("suntime.diag GetString id=%d hit#%u", id, g_diagStringHits);
            }
            return s;
        }
    }
    return o_GetString(self, id);
}

static BYTE* FindResearchRecord(void* game, const char* name)
{
    if (!game || !name) return nullptr;
    BYTE* begin = nullptr;
    BYTE* end = nullptr;
    __try {
        begin = *(BYTE**)((BYTE*)game + OFF_RESEARCH_BEGIN);
        end   = *(BYTE**)((BYTE*)game + OFF_RESEARCH_END);
    } __except (FaultFilter("suntime research vector", GetExceptionInformation())) {
        return nullptr;
    }
    if (!begin || !end || end <= begin) return nullptr;
    size_t n = (size_t)(end - begin) / RESEARCH_STRIDE;
    if (n > 512) return nullptr;
    for (size_t i = 0; i < n; i++) {
        BYTE* rec = begin + i * RESEARCH_STRIDE;
        if (!ReadablePtr(rec, OFF_RESEARCH_PROGRESS + 4)) continue;
        const char* rn = (const char*)rec;
        size_t j = 0;
        for (; name[j]; j++) {
            if (rn[j] != name[j]) break;
        }
        if (name[j] == 0 && rn[j] == 0)
            return rec;
    }
    return nullptr;
}

static int ResearchActive(void* game, const char* name)
{
    BYTE* rec = FindResearchRecord(game, name);
    if (!rec) return 0;
    float prog = 0.0f;
    memcpy(&prog, rec + OFF_RESEARCH_PROGRESS, 4);
    return prog >= 1.0f ? 1 : 0;
}

static bool SetResearchProgress(void* game, const char* name, float prog)
{
    BYTE* rec = FindResearchRecord(game, name);
    if (!rec) return false;
    float now = 0.0f;
    memcpy(&now, rec + OFF_RESEARCH_PROGRESS, 4);
    if (now == prog) return true;
    memcpy(rec + OFF_RESEARCH_PROGRESS, &prog, 4);
    if (g_diag >= 1)
        Diagf("suntime.diag toggle reset %s progress %.4f -> %.4f", name, now, prog);
    return true;
}

enum {
    M_EXTENDED = 1 << 0,
    M_STANDARD = 1 << 1,
    M_PATIENCE = 1 << 2,
    M_COMMUTE  = 1 << 3,
    M_STRICT   = 1 << 4,
};

static bool g_toggleSeenInit = false;
static bool g_seenExt = false, g_seenStd = false;
static bool g_seenPat = false, g_seenCom = false, g_seenStrict = false;

static void EnforceMandateToggles(void* game)
{
    bool ext = ResearchActive(game, "mandate_shift_extended") != 0;
    bool std = ResearchActive(game, "mandate_shift_standard") != 0;
    bool pat = ResearchActive(game, "mandate_station_patience") != 0;
    bool com = ResearchActive(game, "mandate_long_commute") != 0;
    bool strict = ResearchActive(game, "mandate_travel_strict") != 0;

    if (!g_toggleSeenInit) {

        if (ext && std) {
            SetResearchProgress(game, "mandate_shift_standard", 0.0f);
            std = false;
        }
        if (strict && (pat || com)) {
            SetResearchProgress(game, "mandate_travel_strict", 0.0f);
            strict = false;
        }
        g_seenExt = ext; g_seenStd = std;
        g_seenPat = pat; g_seenCom = com; g_seenStrict = strict;
        g_toggleSeenInit = true;
        return;
    }

    const bool extRise = ext && !g_seenExt;
    const bool stdRise = std && !g_seenStd;
    const bool patRise = pat && !g_seenPat;
    const bool comRise = com && !g_seenCom;
    const bool strictRise = strict && !g_seenStrict;

    if (stdRise) {
        SetResearchProgress(game, "mandate_shift_extended", 0.0f);
        ext = false;
    }
    if (extRise) {
        SetResearchProgress(game, "mandate_shift_standard", 0.0f);
        std = false;
    }
    if (strictRise) {
        SetResearchProgress(game, "mandate_station_patience", 0.0f);
        SetResearchProgress(game, "mandate_long_commute", 0.0f);
        pat = false;
        com = false;
    }
    if (patRise || comRise) {
        SetResearchProgress(game, "mandate_travel_strict", 0.0f);
        strict = false;
    }

    g_seenExt = ext; g_seenStd = std;
    g_seenPat = pat; g_seenCom = com; g_seenStrict = strict;
}

static int ReadMandateMask(void* game)
{
    int m = 0;
    if (ResearchActive(game, "mandate_shift_extended"))  m |= M_EXTENDED;
    if (ResearchActive(game, "mandate_shift_standard"))  m |= M_STANDARD;
    if (ResearchActive(game, "mandate_station_patience")) m |= M_PATIENCE;
    if (ResearchActive(game, "mandate_long_commute"))     m |= M_COMMUTE;
    if (ResearchActive(game, "mandate_travel_strict"))    m |= M_STRICT;
    return m;
}

static void DiagOpen()
{
    if (g_diagFile != INVALID_HANDLE_VALUE) return;
    g_diagFile = TsmOpenLog("suntime_diag.log");
    if (g_diagFile != INVALID_HANDLE_VALUE) {
        const char* hdr = "=== suntime diagnostics ===\r\n";
        TsmWrite(g_diagFile, hdr, (int)strlen(hdr));
    }
}

static void Diagf(const char* fmt, ...)
{
    if (g_diag <= 0) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, ap);
    va_end(ap);
    if (n < 0) return;
    Logf("%s", buf);
    if (g_diagFile == INVALID_HANDLE_VALUE) DiagOpen();
    if (g_diagFile != INVALID_HANDLE_VALUE) {
        TsmWrite(g_diagFile, buf, n);
        TsmWrite(g_diagFile, "\r\n", 2);
    }
}

static const char* MaskText(int mask, char* out, size_t n)
{
    _snprintf_s(out, n, _TRUNCATE, "%s%s%s%s%s%s",
        (mask & M_EXTENDED) ? "extended " : "",
        (mask & M_STANDARD) ? "standard " : "",
        (mask & M_PATIENCE) ? "patience " : "",
        (mask & M_COMMUTE)  ? "commute "  : "",
        (mask & M_STRICT)   ? "strict "   : "",
        mask == 0 ? "(none)" : "");
    return out;
}

static void ExpectedTicks(float* stn, float* veh, float* freeEnd, float* freeGate)
{
    *stn = (float)((double)g_baseStnTicks * (g_stationWait / (double)VANILLA_STATION_WAIT));
    *veh = (float)((double)g_baseVehTicks * (g_rideMax / (double)VANILLA_RIDE_MAX));
    *freeEnd = (float)((double)g_baseFreeEnd * (g_freeActivity / (double)VANILLA_FREE_ACTIVITY));
    *freeGate = (float)((double)g_baseFreeGate * (g_freeActivity / (double)VANILLA_FREE_ACTIVITY));
}

static void DiagSanity(const char* tag)
{
    int fails = 0;
    auto bad = [&](const char* msg) {
        fails++;
        Logf("suntime  SANITY FAIL [%s] %s", tag, msg);
        if (g_diag >= 1)
            Diagf("suntime.diag SANITY FAIL [%s] %s", tag, msg);
    };

    const float workFrac = g_workHours / DAY_HOURS;
    const float freeFrac = g_freeHours / DAY_HOURS;
    if (fabsf(g_workHours + g_freeHours - DAY_HOURS) > 0.05f) {
        char b[128];
        _snprintf_s(b, sizeof(b), _TRUNCATE, "work+free=%.2fh (want 24)", g_workHours + g_freeHours);
        bad(b);
    }

    if (g_mandates && g_appliedMask == 0) {
        if (fabsf(g_workHours - VANILLA_WORK_HOURS) > 0.05f ||
            fabsf(g_freeHours - VANILLA_FREE_HOURS) > 0.05f ||
            fabsf(g_stationWait - VANILLA_STATION_WAIT) > 0.05f ||
            fabsf(g_rideMax - VANILLA_RIDE_MAX) > 0.05f ||
            fabsf(g_travelSoft - VANILLA_TRAVEL_SOFT) > 0.05f) {
            char b[192];
            _snprintf_s(b, sizeof(b), _TRUNCATE,
                        "mask=0 but hours not vanilla (work=%.1f wait=%.1f ride=%.1f soft=%.1f)",
                        g_workHours, g_stationWait, g_rideMax, g_travelSoft);
            bad(b);
        }
    }

    float expStn = 0, expVeh = 0, expFe = 0, expFg = 0;
    ExpectedTicks(&expStn, &expVeh, &expFe, &expFg);

    if (g_slot) {
        auto slotBad = [&](const char* name, float got, float want) {
            if (fabsf(got - want) <= 0.001f) return;
            char b[128];
            _snprintf_s(b, sizeof(b), _TRUNCATE, "slot %s=%.4f want %.4f", name, got, want);
            bad(b);
        };
        slotBad("work", g_slot[SLOT_WORK], workFrac);
        slotBad("free", g_slot[SLOT_FREE], freeFrac);
        slotBad("soft", g_slot[SLOT_SOFT], g_travelSoft);
        slotBad("type4", g_slot[SLOT_TYPE4], g_travelType4);
        slotBad("uiWork", g_slot[SLOT_UI_WORK], g_workHours);
        slotBad("uiFree", g_slot[SLOT_UI_FREE], g_freeHours);
        slotBad("uiRide", g_slot[SLOT_UI_RIDE], g_rideMax);

        slotBad("uiWait60", g_slot[SLOT_UI_WAIT60], 60.0f);
        float wantRideDiv = (float)((double)g_baseVehTicks *
                                    (g_rideMax / (double)VANILLA_RIDE_MAX));
        slotBad("uiRideDiv", g_slot[SLOT_UI_RIDE_DIV], wantRideDiv);
    }

    if (g_block && g_haveLiveBases) {
        float s = 0, v = 0, fe = 0, fg = 0;
        memcpy(&s, g_block + SLOT_CMP_STN, 4);
        memcpy(&v, g_block + SLOT_CMP_VEH, 4);
        memcpy(&fe, g_block + SLOT_CMP_FEND, 4);
        memcpy(&fg, g_block + SLOT_CMP_FGATE, 4);
        auto caveBad = [&](const char* name, float got, float want) {
            if (fabsf(got - want) <= 0.05f) return;
            char b[160];
            _snprintf_s(b, sizeof(b), _TRUNCATE,
                        "cave %s=%.1f want %.1f (delta %.1f)", name, got, want, got - want);
            bad(b);
        };
        caveBad("station", s, expStn);
        caveBad("vehicle", v, expVeh);
        caveBad("freeEnd", fe, expFe);
        caveBad("freeGate", fg, expFg);

        if (fabsf(g_freeActivity - VANILLA_FREE_ACTIVITY) < 0.05f &&
            fe > g_baseFreeEnd * 1.5f) {
            char b[160];
            _snprintf_s(b, sizeof(b), _TRUNCATE,
                        "freeEnd=%.1f is >1.5x scanned base %.1f while freeAct still vanilla — "
                        "citizens will stall in free time",
                        fe, g_baseFreeEnd);
            bad(b);
        }
    }

    if (g_exeBase && g_diag >= 2) {
        BYTE* site = g_exeBase + kWorkStores[0];
        if (memcmp(site, kSchedStoreOp, sizeof(kSchedStoreOp)) == 0) {
            float imm = 0.0f;
            memcpy(&imm, site + sizeof(kSchedStoreOp), 4);
            Diagf("suntime.diag [%s] sample work-store[0] imm=%.4f want=%.4f",
                  tag, imm, workFrac);
            if (fabsf(imm - workFrac) > 0.001f) {
                char b[128];
                _snprintf_s(b, sizeof(b), _TRUNCATE,
                            "work-store[0] imm=%.4f want=%.4f", imm, workFrac);
                bad(b);
            }
        }
    }

    if (g_diag >= 1) {
        Diagf("suntime.diag [%s] bases stn=%.1f veh=%.1f freeEnd=%.1f freeGate=%.1f have=%d",
              tag, g_baseStnTicks, g_baseVehTicks, g_baseFreeEnd, g_baseFreeGate,
              g_haveLiveBases ? 1 : 0);
        Diagf("suntime.diag [%s] expect ticks stn=%.1f veh=%.1f freeEnd=%.1f freeGate=%.1f",
              tag, expStn, expVeh, expFe, expFg);
        if (fails == 0)
            Diagf("suntime.diag [%s] sanity ok", tag);
    }
    if (fails > 0)
        Logf("suntime  SANITY [%s] %d check(s) failed", tag, fails);
}

static void DiagTickTable(const char* tag)
{
    if (g_diag < 1) {
        DiagSanity(tag);
        return;
    }
    float stnTicks = 0, vehTicks = 0, freeEnd = 0, freeGate = 0;
    ExpectedTicks(&stnTicks, &vehTicks, &freeEnd, &freeGate);
    Diagf("suntime.diag [%s] hours work=%.2f free=%.2f wait=%.2f ride=%.2f soft=%.2f type4=%.2f freeAct=%.2f",
          tag, g_workHours, g_freeHours, g_stationWait, g_rideMax, g_travelSoft,
          g_travelType4, g_freeActivity);
    Diagf("suntime.diag [%s] ticks station=%.1f vehicle=%.1f freeEnd=%.1f freeGate=%.1f  fracs work=%.4f free=%.4f",
          tag, stnTicks, vehTicks, freeEnd, freeGate,
          g_workHours / DAY_HOURS, g_freeHours / DAY_HOURS);
    if (g_slot) {
        Diagf("suntime.diag [%s] slots work=%.4f free=%.4f soft=%.3f type4=%.3f uiW=%.1f uiF=%.1f uiR=%.1f uiWait60=%.1f uiRideDiv=%.1f",
              tag, g_slot[SLOT_WORK], g_slot[SLOT_FREE], g_slot[SLOT_SOFT], g_slot[SLOT_TYPE4],
              g_slot[SLOT_UI_WORK], g_slot[SLOT_UI_FREE], g_slot[SLOT_UI_RIDE], g_slot[SLOT_UI_WAIT60],
              g_slot[SLOT_UI_RIDE_DIV]);
    }
    if (g_block) {
        float s = 0, v = 0, fe = 0, fg = 0;
        memcpy(&s, g_block + SLOT_CMP_STN, 4);
        memcpy(&v, g_block + SLOT_CMP_VEH, 4);
        memcpy(&fe, g_block + SLOT_CMP_FEND, 4);
        memcpy(&fg, g_block + SLOT_CMP_FGATE, 4);
        Diagf("suntime.diag [%s] cave station=%.1f vehicle=%.1f freeEnd=%.1f freeGate=%.1f",
              tag, s, v, fe, fg);
    }
    DiagSanity(tag);
}

static float ResearchProgress(void* game, const char* name)
{
    if (!game || !name) return -1.0f;
    BYTE* begin = nullptr;
    BYTE* end = nullptr;
    __try {
        begin = *(BYTE**)((BYTE*)game + OFF_RESEARCH_BEGIN);
        end   = *(BYTE**)((BYTE*)game + OFF_RESEARCH_END);
    } __except (FaultFilter("suntime research vector", GetExceptionInformation())) {
        return -2.0f;
    }
    if (!begin || !end || end <= begin) return -1.0f;
    size_t n = (size_t)(end - begin) / RESEARCH_STRIDE;
    if (n > 512) return -1.0f;
    for (size_t i = 0; i < n; i++) {
        BYTE* rec = begin + i * RESEARCH_STRIDE;
        if (!ReadablePtr(rec, OFF_RESEARCH_PROGRESS + 4)) continue;
        const char* rn = (const char*)rec;
        size_t j = 0;
        for (; name[j]; j++) {
            if (rn[j] != name[j]) break;
        }
        if (name[j] == 0 && rn[j] == 0) {
            float prog = 0.0f;
            memcpy(&prog, rec + OFF_RESEARCH_PROGRESS, 4);
            return prog;
        }
    }
    return -1.0f;
}

static void DiagResearchDump(void* game, const char* tag)
{
    if (g_diag < 2 || !game) return;
    static const char* kNames[] = {
        "soviet_worker",
        "mandate_shift_extended",
        "mandate_shift_standard",
        "mandate_station_patience",
        "mandate_long_commute",
        "mandate_travel_strict",
    };
    for (int i = 0; i < 6; i++) {
        float prog = ResearchProgress(game, kNames[i]);
        if (prog < -1.5f)
            Diagf("suntime.diag [%s] research %-28s FAULT", tag, kNames[i]);
        else if (prog < 0.0f)
            Diagf("suntime.diag [%s] research %-28s MISSING", tag, kNames[i]);
        else
            Diagf("suntime.diag [%s] research %-28s progress=%.4f %s",
                  tag, kNames[i], prog, prog >= 1.0f ? "ACTIVE" : "idle");
    }
}

static void WriteImmFloat(DWORD siteRva, const BYTE* op, size_t opLen, float value, const char* label)
{
    BYTE* site = g_exeBase + siteRva;
    if (memcmp(site, op, opLen) != 0) return;
    float now = *(const float*)(site + opLen);
    if (now == value) return;
    WriteCode(site + opLen, &value, sizeof(value), label);
}

static void WriteUiDenomLive(DWORD siteRva, int value, const char* label)
{
    BYTE* site = g_exeBase + siteRva;
    if (memcmp(site, kUiDenomOp, sizeof(kUiDenomOp)) != 0) return;
    int now = *(const int*)(site + sizeof(kUiDenomOp));
    if (now == value) return;
    WriteCode(site + sizeof(kUiDenomOp), &value, sizeof(value), label);
}

static void ApplyLiveProfile(float work, float freeH, float station, float ride,
                             float ride2, float ride3, float ride15,
                             float soft, float type4, float freeAct, const char* why)
{
    const float workFrac = work / DAY_HOURS;
    const float freeFrac = freeH / DAY_HOURS;

    g_workHours = work;
    g_freeHours = freeH;
    g_stationWait = station;
    g_rideMax = ride;
    g_ride2 = ride2;
    g_ride3 = ride3;
    g_ride15 = ride15;
    g_travelSoft = soft;
    g_travelType4 = type4;
    g_freeActivity = freeAct;

    if (g_slot) {
        g_slot[SLOT_WORK] = workFrac;
        g_slot[SLOT_FREE] = freeFrac;
        g_slot[SLOT_SOFT] = soft;
        g_slot[SLOT_TYPE4] = type4;
        g_slot[SLOT_UI_WORK] = work;
        g_slot[SLOT_UI_FREE] = freeH;
        g_slot[SLOT_UI_RIDE] = ride;
        g_slot[SLOT_UI_WAIT60] = 60.0f;
        g_slot[SLOT_UI_RIDE_DIV] = (float)((double)g_baseVehTicks *
                                           (ride / (double)VANILLA_RIDE_MAX));
    }

    for (int i = 0; i < (int)(sizeof(kWorkStores) / sizeof(kWorkStores[0])); i++)
        WriteImmFloat(kWorkStores[i], kSchedStoreOp, sizeof(kSchedStoreOp), workFrac, "live work");
    for (int i = 0; i < (int)(sizeof(kFreeStores) / sizeof(kFreeStores[0])); i++)
        WriteImmFloat(kFreeStores[i], kSchedStoreOp, sizeof(kSchedStoreOp), freeFrac, "live free");
    for (int i = 0; i < (int)(sizeof(kStationStores) / sizeof(kStationStores[0])); i++)
        WriteImmFloat(kStationStores[i], kStationStoreOp, sizeof(kStationStoreOp), station, "live station");
    for (int i = 0; i < (int)(sizeof(kRideMaxStores) / sizeof(kRideMaxStores[0])); i++)
        WriteImmFloat(kRideMaxStores[i], kRideStoreOp, sizeof(kRideStoreOp), ride, "live ride4");
    if (g_patchAlts) {
        for (int i = 0; i < (int)(sizeof(kRide2Stores) / sizeof(kRide2Stores[0])); i++)
            WriteImmFloat(kRide2Stores[i], kRideStoreOp, sizeof(kRideStoreOp), ride2, "live ride2");
        for (int i = 0; i < (int)(sizeof(kRide3Stores) / sizeof(kRide3Stores[0])); i++)
            WriteImmFloat(kRide3Stores[i], kRideStoreOp, sizeof(kRideStoreOp), ride3, "live ride3");
        for (int i = 0; i < (int)(sizeof(kRide15Stores) / sizeof(kRide15Stores[0])); i++)
            WriteImmFloat(kRide15Stores[i], kRideStoreOp, sizeof(kRideStoreOp), ride15, "live ride1.5");
    }

    if (g_block) {

        float stnTicks = (float)((double)g_baseStnTicks * (station / (double)VANILLA_STATION_WAIT));
        float vehTicks = (float)((double)g_baseVehTicks * (ride / (double)VANILLA_RIDE_MAX));
        float secTicks = (float)((double)600.0 * (ride / (double)VANILLA_RIDE_MAX));
        float freeEnd = (float)((double)g_baseFreeEnd * (freeAct / (double)VANILLA_FREE_ACTIVITY));
        float freeGate = (float)((double)g_baseFreeGate * (freeAct / (double)VANILLA_FREE_ACTIVITY));
        memcpy(g_block + SLOT_CMP_STN, &stnTicks, 4);
        memcpy(g_block + SLOT_CMP_VEH, &vehTicks, 4);
        memcpy(g_block + SLOT_CMP_SEC, &secTicks, 4);
        memcpy(g_block + SLOT_CMP_FEND, &freeEnd, 4);
        memcpy(g_block + SLOT_CMP_FGATE, &freeGate, 4);
        FlushInstructionCache(GetCurrentProcess(), g_block, BLOCK_SIZE);
    }

    if (g_patchUi) {
        WriteUiDenomLive(RVA_UI_FREE_DENOM, (int)(freeH + 0.5f), "live ui free");
        WriteUiDenomLive(RVA_UI_WORK_DENOM, (int)(work + 0.5f), "live ui work");
        WriteUiDenomLive(RVA_UI_RIDE_DENOM, (int)(ride + 0.5f), "live ui ride");
        WriteUiDenomLive(RVA_UI_WAIT_DENOM, (int)(station + 0.5f), "live ui wait");
        WriteUiDenomLive(RVA_UI_TRAVEL_DENOM, (int)(soft + 0.5f), "live ui soft");
    }

    Logf("suntime  mandate apply [%s]: work=%.1fh wait=%.1f ride=%.1f soft=%.1f",
         why, work, station, ride, soft);
    g_diagApplyN++;
    if (g_diag >= 1) {
        Diagf("suntime.diag apply #%u [%s]", g_diagApplyN, why);
        DiagTickTable("apply");
    }
}

static void SyncMandates(void* game)
{
    if (!g_mandates) return;
    g_diagLastGame = game;
    EnforceMandateToggles(game);
    int mask = ReadMandateMask(game);
    if (mask == g_appliedMask) return;

    char mtxt[96];
    MaskText(mask, mtxt, sizeof(mtxt));
    char prev[96];
    MaskText(g_appliedMask < 0 ? 0 : g_appliedMask, prev, sizeof(prev));
    Diagf("suntime.diag mask change 0x%X (%s) -> 0x%X (%s)",
          g_appliedMask < 0 ? 0 : g_appliedMask, prev, mask, mtxt);
    if (g_diag >= 2)
        DiagResearchDump(game, "mask-change");

    float work = VANILLA_WORK_HOURS;
    float freeH = VANILLA_FREE_HOURS;
    float station = VANILLA_STATION_WAIT;
    float ride = VANILLA_RIDE_MAX;
    float ride2 = VANILLA_RIDE_2;
    float ride3 = VANILLA_RIDE_3;
    float ride15 = VANILLA_RIDE_15;
    float soft = VANILLA_TRAVEL_SOFT;
    float type4 = VANILLA_TRAVEL_TYPE4;
    float freeAct = g_targets.freeActivity;

    if ((mask & M_EXTENDED) && !(mask & M_STANDARD)) {
        work = g_targets.workHours;
        freeH = g_targets.freeHours;
    }

    if (!(mask & M_STRICT)) {
        if (mask & M_PATIENCE)
            station = g_targets.stationWait;
        if (mask & M_COMMUTE) {
            ride = g_targets.rideMax;
            ride2 = g_targets.ride2;
            ride3 = g_targets.ride3;
            ride15 = g_targets.ride15;
            soft = g_targets.travelSoft;
            type4 = g_targets.travelType4;
        }
    }

    char why[96];
    _snprintf_s(why, sizeof(why), _TRUNCATE, "mask=0x%X", mask);

    g_appliedMask = mask;
    ApplyLiveProfile(work, freeH, station, ride, ride2, ride3, ride15,
                     soft, type4, freeAct, why);
}

static void h_ResearchRefresh(void* game)
{
    o_ResearchRefresh(game);
    g_diagRefreshN++;
    SyncMandates(game);

    if (g_diag >= 1) {
        DWORD now = GetTickCount();
        if (g_diagLastBeat == 0 || (now - g_diagLastBeat) >= (DWORD)g_diagIntervalMs) {
            g_diagLastBeat = now;
            char mtxt[96];
            MaskText(g_appliedMask < 0 ? 0 : g_appliedMask, mtxt, sizeof(mtxt));
            Diagf("suntime.diag heartbeat refresh#%u apply#%u strings#%u mask=0x%X (%s)",
                  g_diagRefreshN, g_diagApplyN, g_diagStringHits,
                  g_appliedMask < 0 ? 0 : g_appliedMask, mtxt);
            DiagTickTable("heartbeat");
            if (g_diag >= 2)
                DiagResearchDump(game, "heartbeat");
        }
    }
}

static int RipFloatLen(const BYTE* p, BYTE op)
{
    if (p[0] != 0xF3) return 0;
    if (p[1] == 0x0F && p[2] == op && (p[3] & 0xC7) == 0x05) return 8;
    if (p[1] == 0x44 && p[2] == 0x0F && p[3] == op && (p[4] & 0xC7) == 0x05) return 9;
    return 0;
}

static const char* RipOpName(BYTE op)
{
    if (op == 0x59) return "mulss";
    if (op == 0x5E) return "divss";
    return "movss";
}

static bool WriteCode(void* at, const void* bytes, size_t n, const char* what)
{

    __try {
        DWORD prot = 0;
        if (!VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &prot))
        {
            Logf("suntime  VirtualProtect failed at %p (%s)", at, what);
            return false;
        }
        memcpy(at, bytes, n);
        VirtualProtect(at, n, prot, &prot);
        FlushInstructionCache(GetCurrentProcess(), at, n);
        return true;
    } __except (FaultFilter("suntime WriteCode", GetExceptionInformation())) {
        Logf("suntime  WriteCode fault at %p (%s)", at, what);
        return false;
    }
}

static bool NearEnough(const BYTE* from, const BYTE* to)
{
    __int64 d = to - from;
    return d >= (__int64)INT_MIN && d <= (__int64)INT_MAX;
}

static bool PatchImmStore(DWORD siteRva, const BYTE* op, size_t opLen,
                          float vanilla, float value, const char* label)
{
    BYTE* site = g_exeBase + siteRva;
    if (memcmp(site, op, opLen) != 0)
    {
        Logf("suntime  %s: rva 0x%X opcode mismatch - refusing", label, siteRva);
        return false;
    }
    float now = *(const float*)(site + opLen);
    if (now != vanilla)
    {
        Logf("suntime  %s: rva 0x%X holds %.6f, expected %.6f - refusing",
             label, siteRva, now, vanilla);
        return false;
    }
    if (value == vanilla)
    {
        Logf("suntime  %s leave %.4f  rva 0x%X", label, vanilla, siteRva);
        return true;
    }
    if (!WriteCode(site + opLen, &value, sizeof(value), label))
        return false;
    Logf("suntime  %s %.4f -> %.4f  rva 0x%X", label, vanilla, value, siteRva);
    return true;
}

static bool PatchUiDenom(DWORD siteRva, int vanilla, int value, const char* label)
{
    BYTE* site = g_exeBase + siteRva;
    if (memcmp(site, kUiDenomOp, sizeof(kUiDenomOp)) != 0)
    {
        Logf("suntime  %s: rva 0x%X not mov [rsp+28],imm - refusing", label, siteRva);
        return false;
    }
    int now = *(const int*)(site + sizeof(kUiDenomOp));
    if (now != vanilla)
    {
        Logf("suntime  %s: rva 0x%X holds %d, expected %d - refusing",
             label, siteRva, now, vanilla);
        return false;
    }
    if (value == vanilla)
    {
        Logf("suntime  %s leave %d  ui denom rva 0x%X", label, vanilla, siteRva);
        return true;
    }
    if (!WriteCode(site + sizeof(kUiDenomOp), &value, sizeof(value), label))
        return false;
    Logf("suntime  %s %d -> %d  ui denom rva 0x%X", label, vanilla, value, siteRva);
    return true;
}

static bool RepointRipFloat(DWORD siteRva, DWORD constRva, float vanilla,
                            float* slot, float value, BYTE op, const char* label)
{
    BYTE* site = g_exeBase + siteRva;
    int len = RipFloatLen(site, op);
    if (!len)
    {
        Logf("suntime  %s: rva 0x%X not %s [rip] - refusing",
             label, siteRva, RipOpName(op));
        return false;
    }
    const int dispAt = len - 4;
    DWORD resolved = (DWORD)(siteRva + len + *(const int*)(site + dispAt));
    if (resolved != constRva)
    {
        Logf("suntime  %s: rva 0x%X reads 0x%X, expected 0x%X - refusing",
             label, siteRva, resolved, constRva);
        return false;
    }
    float now = *(const float*)(g_exeBase + constRva);
    if (now != vanilla)
    {
        Logf("suntime  %s: 0x%X holds %.6f, expected %.6f - refusing",
             label, constRva, now, vanilla);
        return false;
    }
    __int64 rel = (BYTE*)slot - (site + len);
    if (rel < (__int64)INT_MIN || rel > (__int64)INT_MAX)
    {
        Logf("suntime  %s: slot out of rel32 range - refusing", label);
        return false;
    }
    *slot = value;
    int disp = (int)rel;
    if (!WriteCode(site + dispAt, &disp, sizeof(disp), label))
        return false;
    Logf("suntime  %s %.4f -> %.4f  %s 0x%X -> %p",
         label, vanilla, value, RipOpName(op), siteRva, slot);
    return true;
}

static bool RepointLoad(DWORD siteRva, DWORD constRva, float vanilla,
                        float* slot, float value, const char* label)
{
    return RepointRipFloat(siteRva, constRva, vanilla, slot, value, 0x10, label);
}

struct Sig {
    BYTE b[40];
    BYTE m[40];
    size_t n;
};

static bool ParseSig(const char* s, Sig* out)
{
    out->n = 0;
    while (*s)
    {
        while (*s == ' ') ++s;
        if (!*s) break;
        if (out->n >= sizeof(out->b) || !s[1]) return false;
        if (s[0] == '?' && s[1] == '?')
        {
            out->b[out->n] = 0;
            out->m[out->n] = 0;
        }
        else
        {
            char h[3] = { s[0], s[1], 0 };
            out->b[out->n] = (BYTE)strtoul(h, nullptr, 16);
            out->m[out->n] = 0xFF;
        }
        ++out->n;
        s += 2;
    }
    return out->n > 0 && out->m[0] == 0xFF;
}

static bool TextRange(const BYTE** lo, size_t* size)
{
    DWORD nt = *(const DWORD*)(g_exeBase + 0x3C);
    if (memcmp(g_exeBase + nt, "PE\0\0", 4) != 0) return false;
    WORD nsec = *(const WORD*)(g_exeBase + nt + 6);
    WORD optSize = *(const WORD*)(g_exeBase + nt + 20);
    const BYTE* sh = g_exeBase + nt + 24 + optSize;
    for (WORD i = 0; i < nsec; i++)
    {
        const BYTE* s = sh + i * 40;
        if (memcmp(s, ".text\0\0\0", 8) == 0)
        {
            DWORD vs = *(const DWORD*)(s + 8);
            DWORD va = *(const DWORD*)(s + 12);
            *lo = g_exeBase + va;
            *size = vs ? vs : *(const DWORD*)(s + 16);
            return true;
        }
    }
    return false;
}

static int ScanSig(const Sig* s, const BYTE* lo, size_t size, const BYTE** where)
{
    if (size < s->n) return 0;
    const BYTE* last = lo + size - s->n;
    int count = 0;
    for (const BYTE* p = lo; p <= last;)
    {
        p = (const BYTE*)memchr(p, s->b[0], (size_t)(last - p) + 1);
        if (!p) break;
        bool ok = true;
        for (size_t i = 1; i < s->n && ok; i++)
            ok = !s->m[i] || p[i] == s->b[i];
        if (ok)
        {
            if (count == 0) *where = p;
            if (++count > 1) return count;
        }
        ++p;
    }
    return count;
}

static BYTE* Locate(const Pattern* p, const BYTE* lo, size_t size)
{
    Sig s;
    if (!ParseSig(p->hex, &s))
    {
        Logf("suntime  internal: bad pattern for %s", p->name);
        return nullptr;
    }
    const BYTE* where = nullptr;
    int n = ScanSig(&s, lo, size, &where);
    if (n == 0)
    {
        Logf("suntime  %s: pattern not found - skipped", p->name);
        return nullptr;
    }
    if (n > 1)
    {
        Logf("suntime  %s: pattern matches more than once - refusing", p->name);
        return nullptr;
    }
    BYTE* site = (BYTE*)where + p->siteOff;
    Logf("suntime  found %s at rva 0x%X", p->name,
         (unsigned)(site - g_exeBase));
    return site;
}

static bool ReadRipFloat(const char* label, BYTE* ins, size_t opLen,
                         BYTE** dispPtr, BYTE** instrEnd, float* value)
{
    int disp;
    memcpy(&disp, ins + opLen, 4);
    *dispPtr = ins + opLen;
    *instrEnd = ins + opLen + 4;
    memcpy(value, *instrEnd + disp, 4);
    if (!isfinite(*value) || *value <= 0.0f || *value > 1e7f)
    {
        Logf("suntime  %s: constant reads %g - refusing", label, (double)*value);
        return false;
    }
    return true;
}

static bool RepointAt(const char* label, BYTE* dispPtr, BYTE* instrEnd,
                      BYTE* slot, float value)
{
    if (!NearEnough(instrEnd, slot))
    {
        Logf("suntime  %s: slot out of rel32 range - refusing", label);
        return false;
    }
    memcpy(slot, &value, 4);
    int nd = (int)(slot - instrEnd);
    return WriteCode(dispPtr, &nd, 4, label);
}

static void EmitComissSlot(BYTE* at, const BYTE* slot)
{
    int d = (int)(slot - (at + 7));
    at[0] = 0x0F; at[1] = 0x2F; at[2] = 0x05;
    memcpy(at + 3, &d, 4);
}

static void EmitJmp(BYTE* at, const BYTE* to)
{
    int d = (int)(to - (at + 5));
    at[0] = 0xE9;
    memcpy(at + 1, &d, 4);
}

static void EmitJbe(BYTE* at, const BYTE* to)
{
    int d = (int)(to - (at + 6));
    at[0] = 0x0F; at[1] = 0x86;
    memcpy(at + 2, &d, 4);
}

static BYTE* EnsureBlock(BYTE* hint)
{
    if (g_block) return g_block;
    if (!hint) return nullptr;
    g_block = AllocNear(hint, BLOCK_SIZE);
    if (!g_block)
    {
        Logf("suntime  live-compare AllocNear failed");
        return nullptr;
    }
    memset(g_block, 0, BLOCK_SIZE);
    return g_block;
}

static float ReadFloatIni(const char* ini, const char* key, float def)
{
    char v[64];
    if (H->configString(ini, "suntime", key, v, sizeof(v), "") && v[0])
        return (float)atof(v);
    return def;
}

static void ClampPos(float& x, float fallback, const char* name)
{
    if (!(x > 0.0f) || x > 10000.0f)
    {
        Logf("suntime  %s %.3f out of range - using %.3f", name, x, fallback);
        x = fallback;
    }
}

static void ReadSettings()
{
    const char* ini = "plugins\\suntime.ini";

    g_enabled = H->configInt(ini, "suntime", "enabled", g_enabled);
    g_diag = H->configInt(ini, "suntime", "debug", 0);
    g_diagIntervalMs = 10000;

    g_mandates = H->configInt(ini, "suntime", "always_on", 0) ? 0 : 1;
    g_loreFriendly = H->configInt(ini, "suntime", "lore_friendly", g_loreFriendly);

    g_uiLangOverride[0] = 0;
    if (!H->configString(ini, "suntime", "ui_language",
                         g_uiLangOverride, (int)sizeof(g_uiLangOverride), "auto") ||
        !g_uiLangOverride[0]) {
        strcpy_s(g_uiLangOverride, "auto");
    }
    Trim(g_uiLangOverride);

    if (g_diag > 0) {
        DiagOpen();
        Diagf("suntime.diag enabled level=%d interval_ms=%d mandates=%d lore=%d ui_lang=%s",
              g_diag, g_diagIntervalMs, g_mandates, g_loreFriendly, g_uiLangOverride);
    }

    g_workHours = ReadFloatIni(ini, "adjusted_work_hours", g_workHours);
    g_freeHours = ReadFloatIni(ini, "adjusted_free_hours", g_freeHours);
    g_stationWait = ReadFloatIni(ini, "adjusted_station_wait_hours", g_stationWait);
    g_rideMax = ReadFloatIni(ini, "adjusted_vehicle_ride_hours", g_rideMax);
    g_travelSoft = ReadFloatIni(ini, "adjusted_travel_soft_hours", g_travelSoft);
    g_freeActivity = ReadFloatIni(ini, "adjusted_free_activity_hours", g_freeActivity);

    ClampPos(g_workHours, 12.0f, "adjusted_work_hours");
    if (g_workHours >= DAY_HOURS) {
        Logf("suntime  adjusted_work_hours >= 24 - falling back to 12");
        g_workHours = 12.0f;
    }
    ClampPos(g_freeHours, DAY_HOURS - g_workHours, "adjusted_free_hours");
    ClampPos(g_stationWait, 2.0f, "adjusted_station_wait_hours");
    ClampPos(g_rideMax, 8.0f, "adjusted_vehicle_ride_hours");
    ClampPos(g_travelSoft, 10.0f, "adjusted_travel_soft_hours");
    ClampPos(g_freeActivity, VANILLA_FREE_ACTIVITY, "adjusted_free_activity_hours");

    const float rideScale = g_rideMax / VANILLA_RIDE_MAX;
    const float softScale = g_travelSoft / VANILLA_TRAVEL_SOFT;
    g_ride2 = VANILLA_RIDE_2 * rideScale;
    g_ride3 = VANILLA_RIDE_3 * rideScale;
    g_ride15 = VANILLA_RIDE_15 * rideScale;
    g_travelType4 = VANILLA_TRAVEL_TYPE4 * softScale;

    float sum = g_workHours + g_freeHours;
    if (fabsf(sum - DAY_HOURS) > 0.05f)
        Logf("suntime  warning: work+free = %.2fh (not 24)", sum);

    g_targets.workHours = g_workHours;
    g_targets.freeHours = g_freeHours;
    g_targets.stationWait = g_stationWait;
    g_targets.rideMax = g_rideMax;
    g_targets.ride2 = g_ride2;
    g_targets.ride3 = g_ride3;
    g_targets.ride15 = g_ride15;
    g_targets.travelSoft = g_travelSoft;
    g_targets.travelType4 = g_travelType4;
    g_targets.freeActivity = g_freeActivity;

    RebuildMandateStrings();

    if (g_mandates) {

        g_workHours = VANILLA_WORK_HOURS;
        g_freeHours = VANILLA_FREE_HOURS;
        g_stationWait = VANILLA_STATION_WAIT;
        g_rideMax = VANILLA_RIDE_MAX;
        g_ride2 = VANILLA_RIDE_2;
        g_ride3 = VANILLA_RIDE_3;
        g_ride15 = VANILLA_RIDE_15;
        g_travelSoft = VANILLA_TRAVEL_SOFT;
        g_travelType4 = VANILLA_TRAVEL_TYPE4;
        Logf("suntime  HQ mandates — vanilla until directives complete "
             "(targets work=%.1f wait=%.1f ride=%.1f soft=%.1f)",
             g_targets.workHours, g_targets.stationWait, g_targets.rideMax, g_targets.travelSoft);
    } else {
        Logf("suntime  always_on — applying adjusted hours immediately");
    }
}

static int PatchLiveCompares()
{
    const double stationRatio = (double)g_stationWait / (double)VANILLA_STATION_WAIT;
    const double vehicleRatio = (double)g_rideMax / (double)VANILLA_RIDE_MAX;
    const double freeRatio = (double)g_freeActivity / (double)VANILLA_FREE_ACTIVITY;
    const bool stationChange = fabs(stationRatio - 1.0) > 1e-9;
    const bool vehicleChange = fabs(vehicleRatio - 1.0) > 1e-9;
    const bool freeChange = fabs(freeRatio - 1.0) > 1e-9;

    const bool needLiveSlots = g_mandates != 0;

    int applied = 0;

    const BYTE* textLo = nullptr;
    size_t textSize = 0;
    if (!TextRange(&textLo, &textSize))
    {
        Logf("suntime  live: could not read .text - skipped");
        return 0;
    }

    BYTE* stationCmp = Locate(&kPatStationCmp, textLo, textSize);
    BYTE* vehicleCmp = Locate(&kPatVehicleCmp, textLo, textSize);
    BYTE* freeEnd = Locate(&kPatFreeEnd, textLo, textSize);
    BYTE* freeGate = Locate(&kPatFreeGate, textLo, textSize);
    BYTE* loads = Locate(&kPatLoads, textLo, textSize);
    BYTE* xmm8Load = loads ? loads + kXmm8LoadOff : nullptr;

    BYTE* hint = stationCmp ? stationCmp
               : vehicleCmp ? vehicleCmp
               : freeEnd ? freeEnd : freeGate;

    float base60 = 0.0f;
    bool have60 = false;
    if (xmm8Load)
    {
        BYTE *dp, *ie;
        have60 = ReadRipFloat("xmm8 limit", xmm8Load, 5, &dp, &ie, &base60);
        if (have60) {
            g_baseStnTicks = base60;
            g_baseFreeEnd = base60;
            Logf("suntime  live bases: xmm8/station/freeEnd=%.3f", (double)base60);
        }
    }

    if (stationCmp && have60)
    {
        float value = (float)((double)base60 * stationRatio);
        if (!stationChange && !needLiveSlots)
        {
            Logf("suntime  station compare       leave %.3f", (double)base60);
            applied++;
        }
        else
        {
            BYTE* b = EnsureBlock(hint);
            if (b)
            {
                BYTE* c = b + CAVE_STATION;
                BYTE* backTo = stationCmp + sizeof(kStationCmpOrig);
                if (!NearEnough(stationCmp + 5, c) || !NearEnough(c + 12 + 5, backTo))
                {
                    Logf("suntime  station compare: cave out of jump range");
                }
                else
                {
                    memcpy(b + SLOT_CMP_STN, &value, 4);
                    EmitComissSlot(c, b + SLOT_CMP_STN);
                    const BYTE mv[5] = { 0xF3, 0x0F, 0x11, 0x43, 0x68 };
                    memcpy(c + 7, mv, 5);
                    EmitJmp(c + 12, backTo);
                    FlushInstructionCache(GetCurrentProcess(), b, BLOCK_SIZE);

                    BYTE jmp[sizeof(kStationCmpOrig)] = {
                        0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90};
                    int fwd = (int)(c - (stationCmp + 5));
                    memcpy(jmp + 1, &fwd, 4);
                    if (WriteCode(stationCmp, jmp, sizeof(jmp), "station compare"))
                    {
                        applied++;
                        if (!stationChange && needLiveSlots)
                            Logf("suntime  station compare       %.3f (vanilla, mandate-ready)",
                                 (double)value);
                        else
                            Logf("suntime  station compare       %.3f -> %.3f  (%.2f h)",
                                 (double)base60, (double)value, g_stationWait);
                    }
                }
            }
        }
    }

    if (vehicleCmp)
    {
        BYTE *dispPtr, *instrEnd;
        float cur;
        if (ReadRipFloat("vehicle compare", vehicleCmp, 3, &dispPtr, &instrEnd, &cur))
        {
            g_baseVehTicks = cur;
            Logf("suntime  live bases: vehicle=%.3f", (double)cur);
            float value = (float)((double)cur * vehicleRatio);
            if (!vehicleChange && !needLiveSlots)
            {
                Logf("suntime  vehicle compare       leave %.3f", (double)cur);
                applied++;
            }
            else
            {
                BYTE* b = EnsureBlock(hint ? hint : vehicleCmp);
                if (b && RepointAt("vehicle compare", dispPtr, instrEnd,
                                   b + SLOT_CMP_VEH, value))
                {
                    applied++;
                    if (!vehicleChange && needLiveSlots)
                        Logf("suntime  vehicle compare       %.3f (vanilla, mandate-ready)",
                             (double)value);
                    else
                        Logf("suntime  vehicle compare       %.3f -> %.3f  (%.2f h)",
                             (double)cur, (double)value, g_rideMax);
                }
            }
        }
    }

    if (have60 && freeEnd && freeGate)
    {
        BYTE *gateDisp = nullptr, *gateEnd = nullptr;
        float gateCur = 0.0f;
        bool ok = ReadRipFloat("free activity gate", freeGate, 4,
                               &gateDisp, &gateEnd, &gateCur);
        if (ok) {
            g_baseFreeGate = gateCur;
            Logf("suntime  live bases: freeGate=%.3f", (double)gateCur);
        }
        if (ok && (gateCur < 55.0f || gateCur > 65.0f))
        {
            Logf("suntime  free activity gate holds %.3f, expected ~60 - refusing",
                 (double)gateCur);
            ok = false;
        }
        BYTE* jbeTarget = nullptr;
        if (ok)
        {
            int rel;
            memcpy(&rel, freeEnd + 6, 4);
            jbeTarget = freeEnd + kFreeCmpLen + rel;
            if (rel <= 0 || rel > 0x2000)
            {
                Logf("suntime  free activity end jump unexpected - refusing");
                ok = false;
            }
        }
        if (ok)
        {
            float endValue = (float)((double)base60 * freeRatio);
            float gateValue = (float)((double)gateCur * freeRatio);
            if (!freeChange && !needLiveSlots)
            {
                Logf("suntime  free activity         leave %.3f", (double)base60);
                applied++;
            }
            else
            {
                BYTE* b = EnsureBlock(hint ? hint : freeEnd);
                if (b)
                {
                    BYTE* c = b + CAVE_FREE;
                    BYTE* backTo = freeEnd + kFreeCmpLen;
                    if (!NearEnough(freeEnd + 5, c) ||
                        !NearEnough(c + 13 + 5, backTo) ||
                        !NearEnough(c + 7 + 6, jbeTarget) ||
                        !NearEnough(gateEnd, b + SLOT_CMP_FGATE))
                    {
                        Logf("suntime  free activity: cave out of jump range");
                    }
                    else
                    {
                        memcpy(b + SLOT_CMP_FEND, &endValue, 4);
                        EmitComissSlot(c, b + SLOT_CMP_FEND);
                        EmitJbe(c + 7, jbeTarget);
                        EmitJmp(c + 13, backTo);
                        FlushInstructionCache(GetCurrentProcess(), b, BLOCK_SIZE);

                        if (RepointAt("free activity gate", gateDisp, gateEnd,
                                      b + SLOT_CMP_FGATE, gateValue))
                        {
                            BYTE jmp[kFreeCmpLen] = {
                                0xE9, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90, 0x90};
                            int fwd = (int)(c - (freeEnd + 5));
                            memcpy(jmp + 1, &fwd, 4);
                            if (WriteCode(freeEnd, jmp, sizeof(jmp), "free activity end"))
                            {
                                applied++;
                                if (!freeChange && needLiveSlots)
                                    Logf("suntime  free activity         %.3f (vanilla, mandate-ready)",
                                         (double)endValue);
                                else
                                    Logf("suntime  free activity         end %.3f -> %.3f, "
                                         "gate %.3f -> %.3f  (%.2f h)",
                                         (double)base60, (double)endValue,
                                         (double)gateCur, (double)gateValue, g_freeActivity);
                            }
                            else
                            {
                                Logf("suntime  free activity: gate raised but end not "
                                     "patched - behaves as vanilla");
                            }
                        }
                    }
                }
            }
        }
    }

    if (have60 || g_baseVehTicks > 0.0f)
        g_haveLiveBases = true;

    return applied;
}

static const char kMandateFragEmbedded[] =
    "$RESEARCH soviet_worker\r\n"
    "---------------------------------------\r\n"
    "$AVAILABLE\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 600\r\n"
    "\r\n"
    "$UNLOCK_RESEARCH mandate_shift_extended\r\n"
    "$UNLOCK_RESEARCH mandate_station_patience\r\n"
    "$UNLOCK_RESEARCH mandate_long_commute\r\n"
    "\r\n"
    "$NAME 9200110\r\n"
    "$DESC 9200111\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n"
    "\r\n"
    "\r\n"
    "$RESEARCH mandate_shift_extended\r\n"
    "+soviet_worker\r\n"
    "---------------------------------------\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 900\r\n"
    "\r\n"
    "$UNLOCK_RESEARCH mandate_shift_standard\r\n"
    "\r\n"
    "$NAME 9200100\r\n"
    "$DESC 9200101\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n"
    "\r\n"
    "\r\n"
    "$RESEARCH mandate_shift_standard\r\n"
    "+mandate_shift_extended\r\n"
    "---------------------------------------\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 600\r\n"
    "\r\n"
    "$NAME 9200102\r\n"
    "$DESC 9200103\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n"
    "\r\n"
    "\r\n"
    "$RESEARCH mandate_station_patience\r\n"
    "+soviet_worker\r\n"
    "---------------------------------------\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 800\r\n"
    "\r\n"
    "$UNLOCK_RESEARCH mandate_travel_strict\r\n"
    "\r\n"
    "$NAME 9200104\r\n"
    "$DESC 9200105\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n"
    "\r\n"
    "\r\n"
    "$RESEARCH mandate_long_commute\r\n"
    "+soviet_worker\r\n"
    "---------------------------------------\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 800\r\n"
    "\r\n"
    "$UNLOCK_RESEARCH_UPARROW mandate_travel_strict\r\n"
    "\r\n"
    "$NAME 9200106\r\n"
    "$DESC 9200107\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n"
    "\r\n"
    "\r\n"
    "$RESEARCH mandate_travel_strict\r\n"
    "+mandate_station_patience\r\n"
    "---------------------------------------\r\n"
    "\r\n"
    "$TYPE_SOVIET\r\n"
    "$COST 600\r\n"
    "\r\n"
    "$NAME 9200108\r\n"
    "$DESC 9200109\r\n"
    "\r\n"
    "$RESEARCH_ADD\r\n";

static bool BufReplaceAll(char** buf, DWORD* len, const char* from, const char* to)
{
    if (!buf || !*buf || !len || !from || !to || !*from) return false;
    const size_t fromN = strlen(from);
    const size_t toN = strlen(to);
    size_t count = 0;
    for (const char* p = *buf; (p = strstr(p, from)) != nullptr; p += fromN)
        count++;
    if (count == 0) return true;

    size_t oldN = *len;
    size_t newN = oldN + count * (toN - fromN);
    char* out = (char*)malloc(newN + 1);
    if (!out) return false;

    const char* src = *buf;
    char* dst = out;
    for (;;) {
        const char* hit = strstr(src, from);
        if (!hit) break;
        size_t before = (size_t)(hit - src);
        memcpy(dst, src, before);
        dst += before;
        memcpy(dst, to, toN);
        dst += toN;
        src = hit + fromN;
    }
    size_t tail = strlen(src);
    memcpy(dst, src, tail);
    dst[tail] = 0;
    free(*buf);
    *buf = out;
    *len = (DWORD)(dst + tail - out);
    return true;
}

static void ApplyMandateCostPolicy(char** frag, DWORD* fragLen)
{
    if (!frag || !*frag || !fragLen) return;
    if (g_diag <= 0) {
        Logf("suntime  mandates: cancel nodes $COST 600; positives keep normal costs");
        return;
    }

    BufReplaceAll(frag, fragLen, "$COST 600", "$COST 1");
    BufReplaceAll(frag, fragLen, "$COST 900", "$COST 1");
    BufReplaceAll(frag, fragLen, "$COST 800", "$COST 1");
    Logf("suntime  mandates: debug>0 — all mandate nodes $COST 1 workday");
}

static bool PathHasMandateNodes(const char* text)
{
    return text &&
           strstr(text, "$RESEARCH soviet_worker") &&
           strstr(text, "$RESEARCH mandate_shift_extended");
}

static bool ReadWholeFileA(const char* path, char** outBuf, DWORD* outLen)
{
    *outBuf = nullptr;
    *outLen = 0;
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 8 * 1024 * 1024) {
        CloseHandle(h);
        return false;
    }
    DWORD n = (DWORD)sz.QuadPart;
    char* buf = (char*)malloc(n + 1);
    if (!buf) {
        CloseHandle(h);
        return false;
    }
    DWORD got = 0;
    if (!ReadFile(h, buf, n, &got, nullptr) || got != n) {
        free(buf);
        CloseHandle(h);
        return false;
    }
    CloseHandle(h);
    buf[n] = 0;
    *outBuf = buf;
    *outLen = n;
    return true;
}

static bool WriteWholeFileA(const char* path, const void* data, DWORD len)
{
    HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD wrote = 0;
    BOOL ok = WriteFile(h, data, len, &wrote, nullptr);
    CloseHandle(h);
    return ok && wrote == len;
}

static void EnsureParentDirsA(const char* filePath)
{
    char dir[MAX_PATH];
    strncpy_s(dir, sizeof(dir), filePath, _TRUNCATE);
    for (char* p = dir; *p; p++) {
        if (*p != '\\' && *p != '/') continue;
        if (p == dir || (p == dir + 2 && dir[1] == ':')) continue;
        char save = *p;
        *p = 0;
        CreateDirectoryA(dir, nullptr);
        *p = save;
    }
}

static bool ResolveDiskResearchIni(char* out, size_t outN)
{
    char exe[MAX_PATH];
    if (!GetModuleFileNameA((HMODULE)H->exeModule, exe, sizeof(exe)))
        return false;
    char* slash = strrchr(exe, '\\');
    if (!slash) return false;
    *slash = 0;
    _snprintf_s(out, outN, _TRUNCATE, "%s\\media_soviet\\research\\research.ini", exe);
    return GetFileAttributesA(out) != INVALID_FILE_ATTRIBUTES;
}

static HMODULE g_pluginModule;

static bool PathsEqualFullA(const char* a, const char* b)
{
    char fa[MAX_PATH], fb[MAX_PATH];
    if (!a || !b || !a[0] || !b[0]) return false;
    if (!GetFullPathNameA(a, MAX_PATH, fa, nullptr)) return false;
    if (!GetFullPathNameA(b, MAX_PATH, fb, nullptr)) return false;
    return _stricmp(fa, fb) == 0;
}

static bool OverlayRootWouldTouchDiskResearch(const char* vfs, const char* diskIni)
{
    if (!vfs || !vfs[0] || !diskIni || !diskIni[0]) return true;
    char outIni[MAX_PATH];
    _snprintf_s(outIni, sizeof(outIni), _TRUNCATE,
                "%s\\media_soviet\\research\\research.ini", vfs);
    return PathsEqualFullA(outIni, diskIni);
}

static bool OverlayRootIsGameInstall(const char* vfs)
{
    if (!vfs || !vfs[0]) return false;
    char exe[MAX_PATH];
    _snprintf_s(exe, sizeof(exe), _TRUNCATE, "%s\\SOVIET64.exe", vfs);
    return GetFileAttributesA(exe) != INVALID_FILE_ATTRIBUTES;
}

static bool ResolvePrivateOverlayVfs(char* out, size_t outN)
{
    char dllPath[MAX_PATH];
    if (g_pluginModule && GetModuleFileNameA(g_pluginModule, dllPath, MAX_PATH)) {
        char* slash = strrchr(dllPath, '\\');
        if (slash) {
            *slash = 0;
            _snprintf_s(out, outN, _TRUNCATE, "%s\\suntime_vfs", dllPath);
            return true;
        }
    }
    char la[MAX_PATH];
    DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", la, MAX_PATH);
    if (n && n < MAX_PATH) {
        _snprintf_s(out, outN, _TRUNCATE, "%s\\leesun.suntime\\vfs", la);
        return true;
    }
    return false;
}

static bool LoadMandateFragment(char** outBuf, DWORD* outLen, char* srcNote, size_t noteN)
{
    *outBuf = nullptr;
    *outLen = 0;
    char path[MAX_PATH];
    const char* tries[] = {
        "plugins\\mandate_fragment.ini",
        "plugins\\suntime\\mandate_fragment.ini",
    };
    for (size_t i = 0; i < sizeof(tries) / sizeof(tries[0]); i++) {
        _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\%s", g_baseDir, tries[i]);
        if (ReadWholeFileA(path, outBuf, outLen)) {
            _snprintf_s(srcNote, noteN, _TRUNCATE, "%s", path);
            return true;
        }
    }
    size_t n = strlen(kMandateFragEmbedded);
    char* buf = (char*)malloc(n + 1);
    if (!buf) return false;
    memcpy(buf, kMandateFragEmbedded, n + 1);
    *outBuf = buf;
    *outLen = (DWORD)n;
    _snprintf_s(srcNote, noteN, _TRUNCATE, "embedded");
    return true;
}

static HANDLE  g_lifecycleMutex = NULL;
static bool    g_researchRedirectReady = false;
static bool    g_researchMergeBusy = false;
static char    g_mergedResearchIni[MAX_PATH];
static wchar_t g_mergedResearchIniW[MAX_PATH];

static const char* const kMandateIconFiles[] = {
    "soviet_worker.png",
    "mandate_shift_extended.png",
    "mandate_shift_standard.png",
    "mandate_station_patience.png",
    "mandate_long_commute.png",
    "mandate_travel_strict.png",
};

static char    g_researchVfsDir[MAX_PATH];
static char    g_redirectScratchA[MAX_PATH];
static wchar_t g_redirectScratchW[MAX_PATH];

static bool PathTailEqualsIgnoreSlashA(const char* path, const char* suf)
{
    if (!path || !suf || !suf[0]) return false;
    size_t n = strlen(path), sn = strlen(suf);
    if (n < sn) return false;
    const char* a = path + (n - sn);
    for (size_t i = 0; i < sn; i++) {
        char ca = a[i], cb = suf[i];
        if (ca == '/') ca = '\\';
        if (cb == '/') cb = '\\';
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return false;
    }
    return true;
}

static bool PathTailEqualsIgnoreSlashW(const wchar_t* path, const wchar_t* suf)
{
    if (!path || !suf || !suf[0]) return false;
    size_t n = wcslen(path), sn = wcslen(suf);
    if (n < sn) return false;
    const wchar_t* a = path + (n - sn);
    for (size_t i = 0; i < sn; i++) {
        wchar_t ca = a[i], cb = suf[i];
        if (ca == L'/') ca = L'\\';
        if (cb == L'/') cb = L'\\';
        if (ca >= L'A' && ca <= L'Z') ca = (wchar_t)(ca - L'A' + L'a');
        if (cb >= L'A' && cb <= L'Z') cb = (wchar_t)(cb - L'A' + L'a');
        if (ca != cb) return false;
    }
    return true;
}

static bool IsResearchIniPathA(const char* path)
{

    return PathTailEqualsIgnoreSlashA(path, "research\\research.ini");
}

static bool IsResearchIniPathW(const wchar_t* path)
{
    return PathTailEqualsIgnoreSlashW(path, L"research\\research.ini");
}

static const char* MatchMandateIconNameA(const char* path)
{
    if (!path || !path[0]) return nullptr;
    for (size_t i = 0; i < sizeof(kMandateIconFiles) / sizeof(kMandateIconFiles[0]); i++) {
        const char* name = kMandateIconFiles[i];
        char underResearch[96];
        _snprintf_s(underResearch, sizeof(underResearch), _TRUNCATE, "research\\%s", name);

        if (PathTailEqualsIgnoreSlashA(path, underResearch) || _stricmp(path, name) == 0)
            return name;
    }
    return nullptr;
}

static const char* MatchMandateIconNameW(const wchar_t* path)
{
    if (!path || !path[0]) return nullptr;
    char utf8[MAX_PATH];
    if (!WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8, sizeof(utf8), nullptr, nullptr))
        return nullptr;
    return MatchMandateIconNameA(utf8);
}

static bool FopenModeIsReadA(const char* mode)
{
    return mode && mode[0] == 'r';
}

static bool FopenModeIsReadW(const wchar_t* mode)
{
    return mode && mode[0] == L'r';
}

typedef HANDLE (WINAPI* t_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI* t_CreateFileW)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HANDLE (WINAPI* t_CreateFile2)(LPCWSTR, DWORD, DWORD, DWORD, LPCVOID);
typedef FILE*   (__cdecl* t_fopen)(const char*, const char*);
typedef errno_t (__cdecl* t_fopen_s)(FILE**, const char*, const char*);
typedef FILE*   (__cdecl* t_wfopen)(const wchar_t*, const wchar_t*);
typedef errno_t (__cdecl* t_wfopen_s)(FILE**, const wchar_t*, const wchar_t*);

static t_CreateFileA o_CreateFileA;
static t_CreateFileW o_CreateFileW;
static t_CreateFile2 o_CreateFile2;
static t_fopen       o_fopen;
static t_fopen_s     o_fopen_s;
static t_wfopen      o_wfopen;
static t_wfopen_s    o_wfopen_s;

static bool ReadHandleToBuf(HANDLE h, char** outBuf, DWORD* outLen)
{
    *outBuf = nullptr;
    *outLen = 0;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 8 * 1024 * 1024)
        return false;
    DWORD n = (DWORD)sz.QuadPart;
    char* buf = (char*)malloc(n + 1);
    if (!buf) return false;
    DWORD got = 0;
    if (!ReadFile(h, buf, n, &got, nullptr) || got != n) {
        free(buf);
        return false;
    }
    buf[n] = 0;
    *outBuf = buf;
    *outLen = n;
    return true;
}

static bool ReadWholeViaChainCreateFileA(const char* path, char** outBuf, DWORD* outLen)
{
    *outBuf = nullptr;
    *outLen = 0;
    if (!path || !path[0]) return false;
    HANDLE h = INVALID_HANDLE_VALUE;
    if (o_CreateFileA)
        h = o_CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    bool ok = ReadHandleToBuf(h, outBuf, outLen);
    CloseHandle(h);
    return ok;
}

static bool AppendMandateFragmentIfNeeded(char** buf, DWORD* len, bool* mergedOut,
                                          char* fragNote, size_t fragNoteN)
{
    if (mergedOut) *mergedOut = false;
    if (!buf || !*buf || !len) return false;
    if (PathHasMandateNodes(*buf)) return true;

    char* frag = nullptr;
    DWORD fragLen = 0;
    char fragSrc[MAX_PATH];
    if (!LoadMandateFragment(&frag, &fragLen, fragSrc, sizeof(fragSrc))) {
        Logf("suntime  mandates: no mandate fragment available");
        return false;
    }
    ApplyMandateCostPolicy(&frag, &fragLen);
    size_t need = (size_t)(*len) + 2 + (size_t)fragLen + 1;
    char* joined = (char*)malloc(need);
    if (!joined) {
        Logf("suntime  mandates: OOM merging research.ini");
        free(frag);
        return false;
    }
    memcpy(joined, *buf, *len);
    size_t o = *len;
    while (o > 0 && joined[o - 1] == '\0') o--;
    if (o > 0 && joined[o - 1] != '\n') joined[o++] = '\n';
    joined[o++] = '\n';
    memcpy(joined + o, frag, fragLen);
    o += fragLen;
    joined[o] = 0;
    free(*buf);
    free(frag);
    *buf = joined;
    *len = (DWORD)o;
    if (mergedOut) *mergedOut = true;
    if (fragNote && fragNoteN)
        _snprintf_s(fragNote, fragNoteN, _TRUNCATE, "%s", fragSrc);
    return true;
}

static void OverlayOutResearchIni(char* outIni, size_t outN)
{
    _snprintf_s(outIni, outN, _TRUNCATE, "%s\\research.ini", g_researchVfsDir);
}

static bool EnsureMergedResearchIniFromOpenA(const char* incoming)
{
    if (g_mergedResearchIni[0]) {
        DWORD a = GetFileAttributesA(g_mergedResearchIni);
        if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY))
            return true;
        g_mergedResearchIni[0] = 0;
        g_mergedResearchIniW[0] = 0;
    }
    if (!g_researchRedirectReady || !g_researchVfsDir[0]) return false;
    if (g_researchMergeBusy) return false;
    g_researchMergeBusy = true;

    char outIni[MAX_PATH];
    OverlayOutResearchIni(outIni, sizeof(outIni));

    char* base = nullptr;
    DWORD baseLen = 0;
    char srcNote[MAX_PATH + 16];
    srcNote[0] = 0;

    const bool incomingIsOut =
        incoming && incoming[0] && PathsEqualFullA(incoming, outIni);

    if (incoming && incoming[0] && !incomingIsOut) {
        if (ReadWholeViaChainCreateFileA(incoming, &base, &baseLen)) {
            _snprintf_s(srcNote, sizeof(srcNote), _TRUNCATE, "chain-cf:%s", incoming);
        }
    }

    if (!base) {
        char diskIni[MAX_PATH];
        if (ResolveDiskResearchIni(diskIni, sizeof(diskIni)) &&
            ReadWholeFileA(diskIni, &base, &baseLen)) {
            _snprintf_s(srcNote, sizeof(srcNote), _TRUNCATE, "disk:%s", diskIni);
        }
    }

    if (!base) {
        Logf("suntime  mandates: on-open merge failed — no readable research.ini "
             "(incoming=%s)", incoming ? incoming : "(null)");
        g_researchMergeBusy = false;
        return false;
    }

    bool merged = false;
    char fragSrc[MAX_PATH];
    fragSrc[0] = 0;
    if (!AppendMandateFragmentIfNeeded(&base, &baseLen, &merged, fragSrc, sizeof(fragSrc))) {
        free(base);
        g_researchMergeBusy = false;
        return false;
    }

    EnsureParentDirsA(outIni);
    if (!WriteWholeFileA(outIni, base, baseLen)) {
        Logf("suntime  mandates: failed to write overlay %s (err %lu)",
             outIni, GetLastError());
        free(base);
        g_researchMergeBusy = false;
        return false;
    }

    char full[MAX_PATH];
    if (!GetFullPathNameA(outIni, MAX_PATH, full, nullptr))
        strncpy_s(full, outIni, _TRUNCATE);
    strncpy_s(g_mergedResearchIni, full, _TRUNCATE);
    MultiByteToWideChar(CP_ACP, 0, g_mergedResearchIni, -1,
                        g_mergedResearchIniW, MAX_PATH);
    Logf("suntime  mandates: on-open %s (%lu bytes) at %s from %s%s%s",
         merged ? "merged" : "copy", baseLen, g_mergedResearchIni, srcNote,
         merged && fragSrc[0] ? " + " : "",
         merged && fragSrc[0] ? fragSrc : "");
    free(base);
    g_researchMergeBusy = false;
    return true;
}

static const char* ResolveResearchOverrideA(const char* path)
{
    if (!g_researchRedirectReady || !path || !g_researchVfsDir[0]) return nullptr;
    if (IsResearchIniPathA(path)) {
        if (!EnsureMergedResearchIniFromOpenA(path)) return nullptr;
        return g_mergedResearchIni[0] ? g_mergedResearchIni : nullptr;
    }
    const char* icon = MatchMandateIconNameA(path);
    if (!icon) return nullptr;
    _snprintf_s(g_redirectScratchA, sizeof(g_redirectScratchA), _TRUNCATE,
                "%s\\%s", g_researchVfsDir, icon);
    DWORD a = GetFileAttributesA(g_redirectScratchA);
    if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY))
        return nullptr;
    return g_redirectScratchA;
}

static const wchar_t* ResolveResearchOverrideW(const wchar_t* path)
{
    if (!g_researchRedirectReady || !path || !g_researchVfsDir[0]) return nullptr;
    if (IsResearchIniPathW(path)) {
        char narrow[MAX_PATH];
        if (!WideCharToMultiByte(CP_ACP, 0, path, -1, narrow, sizeof(narrow),
                                 nullptr, nullptr))
            return nullptr;
        if (!EnsureMergedResearchIniFromOpenA(narrow)) return nullptr;
        return g_mergedResearchIniW[0] ? g_mergedResearchIniW : nullptr;
    }
    const char* icon = MatchMandateIconNameW(path);
    if (!icon) return nullptr;
    _snprintf_s(g_redirectScratchA, sizeof(g_redirectScratchA), _TRUNCATE,
                "%s\\%s", g_researchVfsDir, icon);
    DWORD a = GetFileAttributesA(g_redirectScratchA);
    if (a == INVALID_FILE_ATTRIBUTES || (a & FILE_ATTRIBUTE_DIRECTORY))
        return nullptr;
    MultiByteToWideChar(CP_ACP, 0, g_redirectScratchA, -1,
                        g_redirectScratchW, MAX_PATH);
    return g_redirectScratchW;
}

static HANDLE WINAPI h_CreateFileA(LPCSTR path, DWORD access, DWORD share,
                                   LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                   DWORD flags, HANDLE tmpl)
{
    if (!(access & GENERIC_WRITE)) {
        const char* over = ResolveResearchOverrideA(path);
        if (over) {
            Logf("suntime  redirect CreateFileA (%s) -> %s", path, over);
            return o_CreateFileA(over, access, share, sa, disp, flags, tmpl);
        }
    }
    return o_CreateFileA(path, access, share, sa, disp, flags, tmpl);
}

static HANDLE WINAPI h_CreateFileW(LPCWSTR path, DWORD access, DWORD share,
                                   LPSECURITY_ATTRIBUTES sa, DWORD disp,
                                   DWORD flags, HANDLE tmpl)
{
    if (!(access & GENERIC_WRITE)) {
        const wchar_t* over = ResolveResearchOverrideW(path);
        if (over) {
            Logf("suntime  redirect CreateFileW -> VFS research asset");
            return o_CreateFileW(over, access, share, sa, disp, flags, tmpl);
        }
    }
    return o_CreateFileW(path, access, share, sa, disp, flags, tmpl);
}

static HANDLE WINAPI h_CreateFile2(LPCWSTR path, DWORD access, DWORD share,
                                   DWORD disp, LPCVOID ext)
{
    if (!(access & GENERIC_WRITE) && o_CreateFile2) {
        const wchar_t* over = ResolveResearchOverrideW(path);
        if (over) {
            Logf("suntime  redirect CreateFile2 -> VFS research asset");
            return o_CreateFile2(over, access, share, disp, ext);
        }
    }
    return o_CreateFile2(path, access, share, disp, ext);
}

static FILE* __cdecl h_fopen(const char* path, const char* mode)
{
    if (FopenModeIsReadA(mode) && o_fopen) {
        const char* over = ResolveResearchOverrideA(path);
        if (over) {
            Logf("suntime  redirect fopen (%s) -> %s", path, over);
            return o_fopen(over, mode);
        }
    }
    return o_fopen(path, mode);
}

static errno_t __cdecl h_fopen_s(FILE** f, const char* path, const char* mode)
{
    if (FopenModeIsReadA(mode) && o_fopen_s) {
        const char* over = ResolveResearchOverrideA(path);
        if (over) {
            Logf("suntime  redirect fopen_s (%s) -> %s", path, over);
            return o_fopen_s(f, over, mode);
        }
    }
    return o_fopen_s(f, path, mode);
}

static FILE* __cdecl h_wfopen(const wchar_t* path, const wchar_t* mode)
{
    if (FopenModeIsReadW(mode) && o_wfopen) {
        const wchar_t* over = ResolveResearchOverrideW(path);
        if (over) {
            Logf("suntime  redirect _wfopen -> VFS research asset");
            return o_wfopen(over, mode);
        }
    }
    return o_wfopen(path, mode);
}

static errno_t __cdecl h_wfopen_s(FILE** f, const wchar_t* path, const wchar_t* mode)
{
    if (FopenModeIsReadW(mode) && o_wfopen_s) {
        const wchar_t* over = ResolveResearchOverrideW(path);
        if (over) {
            Logf("suntime  redirect _wfopen_s -> VFS research asset");
            return o_wfopen_s(f, over, mode);
        }
    }
    return o_wfopen_s(f, path, mode);
}

static void PatchStdioOnce(HMODULE mod, const char* fn, void* detour,
                           void** original, const char* label)
{

    void* discard = nullptr;
    void** slot = (*original) ? &discard : original;
    PatchIat(mod, DLL_STDIO, fn, detour, slot, label);
}

static void InstallResearchIniRedirect(void)
{

    if (!g_researchRedirectReady || !g_researchVfsDir[0]) return;

    if (g_engine) {
        if (!PatchIat(g_engine, "KERNEL32.dll", "CreateFileA",
                      (void*)h_CreateFileA, (void**)&o_CreateFileA,
                      "suntime CreateFileA"))
            Logf("suntime  WARN: CreateFileA redirect not installed (engine IAT)");
        PatchIat(g_engine, "KERNEL32.dll", "CreateFile2",
                 (void*)h_CreateFile2, (void**)&o_CreateFile2,
                 "suntime CreateFile2");
        PatchStdioOnce(g_engine, "fopen", (void*)h_fopen, (void**)&o_fopen,
                       "suntime engine fopen");
        PatchStdioOnce(g_engine, "fopen_s", (void*)h_fopen_s, (void**)&o_fopen_s,
                       "suntime engine fopen_s");
        PatchStdioOnce(g_engine, "_wfopen", (void*)h_wfopen, (void**)&o_wfopen,
                       "suntime engine _wfopen");
    }
    if (!PatchIat(g_exe, "KERNEL32.dll", "CreateFileW",
                  (void*)h_CreateFileW, (void**)&o_CreateFileW,
                  "suntime CreateFileW"))
        Logf("suntime  WARN: CreateFileW redirect not installed (exe IAT)");
    PatchStdioOnce(g_exe, "fopen", (void*)h_fopen, (void**)&o_fopen, "suntime fopen");
    PatchStdioOnce(g_exe, "fopen_s", (void*)h_fopen_s, (void**)&o_fopen_s, "suntime fopen_s");
    PatchStdioOnce(g_exe, "_wfopen", (void*)h_wfopen, (void**)&o_wfopen, "suntime _wfopen");
    PatchStdioOnce(g_exe, "_wfopen_s", (void*)h_wfopen_s, (void**)&o_wfopen_s,
                   "suntime _wfopen_s");
    Logf("suntime  research.ini+icons CreateFile/fopen redirect armed -> %s "
         "(merge on first open)",
         g_researchVfsDir);
}

static void EnsureMandateIconsInVfs(const char* vfs)
{
    char dstDir[MAX_PATH];
    _snprintf_s(dstDir, sizeof(dstDir), _TRUNCATE, "%s\\media_soviet\\research", vfs);
    {
        char probe[MAX_PATH];
        _snprintf_s(probe, sizeof(probe), _TRUNCATE, "%s\\.", dstDir);
        EnsureParentDirsA(probe);
        CreateDirectoryA(dstDir, nullptr);
    }

    char srcDirs[3][MAX_PATH];
    int nSrc = 0;
    char dllPath[MAX_PATH];
    if (g_pluginModule &&
        GetModuleFileNameA(g_pluginModule, dllPath, MAX_PATH)) {
        char* slash = strrchr(dllPath, '\\');
        if (slash) {
            *slash = 0;
            char cand[MAX_PATH];
            _snprintf_s(cand, sizeof(cand), _TRUNCATE,
                        "%s\\..\\vfs\\media_soviet\\research", dllPath);
            if (GetFullPathNameA(cand, MAX_PATH, srcDirs[nSrc], nullptr))
                nSrc++;
        }
    }
    if (g_baseDir && g_baseDir[0] && nSrc < 3) {
        char cand[MAX_PATH];
        _snprintf_s(cand, sizeof(cand), _TRUNCATE,
                    "%s\\vfs\\media_soviet\\research", g_baseDir);
        if (GetFullPathNameA(cand, MAX_PATH, srcDirs[nSrc], nullptr))
            nSrc++;
    }

    int copied = 0, present = 0, missing = 0;
    for (size_t i = 0; i < sizeof(kMandateIconFiles) / sizeof(kMandateIconFiles[0]); i++) {
        const char* name = kMandateIconFiles[i];
        char dst[MAX_PATH];
        _snprintf_s(dst, sizeof(dst), _TRUNCATE, "%s\\%s", dstDir, name);

        bool ok = false;
        for (int s = 0; s < nSrc && !ok; s++) {
            char src[MAX_PATH];
            _snprintf_s(src, sizeof(src), _TRUNCATE, "%s\\%s", srcDirs[s], name);
            if (GetFileAttributesA(src) == INVALID_FILE_ATTRIBUTES)
                continue;

            if (_stricmp(src, dst) == 0) {
                present++;
                ok = true;
                break;
            }
            if (CopyFileA(src, dst, FALSE)) {
                copied++;
                ok = true;
            }
        }
        if (!ok) {
            if (GetFileAttributesA(dst) != INVALID_FILE_ATTRIBUTES)
                present++;
            else
                missing++;
        }
    }
    Logf("suntime  mandates: icons vfs=%s copied=%d kept=%d missing=%d",
         dstDir, copied, present, missing);
}

static void EnsureMandateResearchVfs()
{
    if (!g_mandates) return;

    char diskIni[MAX_PATH];
    diskIni[0] = 0;
    const bool haveDisk = ResolveDiskResearchIni(diskIni, sizeof(diskIni));
    if (!haveDisk) {
        Logf("suntime  mandates: disk research.ini not found beside SOVIET64.exe — "
             "arming overlay anyway (on-open merge needs a readable base)");
    }

    const char* vfs = g_vfsRoot;
    char vfsBuf[MAX_PATH];
    char privateVfs[MAX_PATH];
    if (!vfs || !vfs[0]) {
        _snprintf_s(vfsBuf, sizeof(vfsBuf), _TRUNCATE, "%s\\vfs", g_baseDir);
        vfs = vfsBuf;
    }
    const bool unsafe =
        OverlayRootIsGameInstall(vfs) ||
        (haveDisk && OverlayRootWouldTouchDiskResearch(vfs, diskIni));
    if (unsafe) {
        if (!ResolvePrivateOverlayVfs(privateVfs, sizeof(privateVfs))) {
            Logf("suntime  mandates: host vfsRoot would write disk research.ini "
                 "(GRML-style) and no private overlay path is available — refusing");
            return;
        }
        Logf("suntime  mandates: host vfsRoot unsafe for merges (%s) — "
             "using private overlay %s", vfs, privateVfs);
        vfs = privateVfs;
    }

    char researchDir[MAX_PATH];
    _snprintf_s(researchDir, sizeof(researchDir), _TRUNCATE,
                "%s\\media_soviet\\research", vfs);
    {
        char probe[MAX_PATH];
        _snprintf_s(probe, sizeof(probe), _TRUNCATE, "%s\\.", researchDir);
        EnsureParentDirsA(probe);
        CreateDirectoryA(researchDir, nullptr);
    }

    g_mergedResearchIni[0] = 0;
    g_mergedResearchIniW[0] = 0;
    g_researchVfsDir[0] = 0;
    g_researchRedirectReady = false;

    char fullDir[MAX_PATH];
    if (!GetFullPathNameA(researchDir, MAX_PATH, fullDir, nullptr))
        strncpy_s(fullDir, researchDir, _TRUNCATE);
    strncpy_s(g_researchVfsDir, fullDir, _TRUNCATE);

    {
        char stale[MAX_PATH];
        _snprintf_s(stale, sizeof(stale), _TRUNCATE, "%s\\research.ini", g_researchVfsDir);
        char* prev = nullptr;
        DWORD prevLen = 0;
        if (ReadWholeFileA(stale, &prev, &prevLen)) {
            if (PathHasMandateNodes(prev))
                DeleteFileA(stale);
            free(prev);
        }
    }
    g_researchRedirectReady = true;
    Logf("suntime  mandates: overlay ready at %s (research.ini merge on first open)",
         g_researchVfsDir);

    EnsureMandateIconsInVfs(vfs);
}

extern "C" __declspec(dllexport) unsigned TsmPluginApiVersion(void)
{
    return TSM_API_VERSION;
}

extern "C" __declspec(dllexport) int TsmPluginInit(const TsmHost* host, TsmPluginInfo* info)
{
    TsmBind(host);
    info->name    = "suntime";
    info->version = "1.6.3-1.2.0.9";

    ReadSettings();
    if (!g_enabled)
    {
        Logf("suntime  disabled");
        return 1;
    }
    EnsureMandateResearchVfs();

    if (g_mandates)
        InstallResearchIniRedirect();
    return 0;
}

static int StartInner(void)
{

    g_lifecycleMutex = CreateMutexA(nullptr, FALSE, "Local\\leesun.suntime.lifecycle");
    if (g_lifecycleMutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        Logf("suntime  duplicate leesun.suntime Start — skipping patches (already active)");
        return 0;
    }

    const float workFrac = g_workHours / DAY_HOURS;
    const float freeFrac = g_freeHours / DAY_HOURS;

    Logf("suntime  Sun's Time Tweaks: work=%.1fh free=%.1fh wait=%.1f ride=%.1f "
         "soft=%.1f freeAct=%.1fh live=%d",
         g_workHours, g_freeHours, g_stationWait, g_rideMax, g_travelSoft,
         g_freeActivity, g_patchLive);

    g_slot = (float*)AllocNear(g_exeBase, 64);
    if (!g_slot)
    {
        Logf("suntime  AllocNear failed - inactive");
        return 1;
    }
    g_slot[SLOT_WORK]        = workFrac;
    g_slot[SLOT_FREE]        = freeFrac;
    g_slot[SLOT_SOFT]        = g_travelSoft;
    g_slot[SLOT_TYPE4]       = g_travelType4;
    g_slot[SLOT_UI_WORK]     = g_workHours;
    g_slot[SLOT_UI_FREE]     = g_freeHours;
    g_slot[SLOT_UI_RIDE]     = g_rideMax;
    g_slot[SLOT_UI_WAIT60]   = 60.0f;

    int done = 0;
    char label[40];

    if (g_patchLive)
        done += PatchLiveCompares();

    g_slot[SLOT_UI_RIDE_DIV] = (float)((double)g_baseVehTicks *
                                       (g_rideMax / (double)VANILLA_RIDE_MAX));

    for (int i = 0; i < (int)(sizeof(kWorkStores) / sizeof(kWorkStores[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "work store %d", i);
        if (PatchImmStore(kWorkStores[i], kSchedStoreOp, sizeof(kSchedStoreOp),
                          kVanillaWorkFrac, workFrac, label))
            done++;
    }
    for (int i = 0; i < (int)(sizeof(kFreeStores) / sizeof(kFreeStores[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "free store %d", i);
        if (PatchImmStore(kFreeStores[i], kSchedStoreOp, sizeof(kSchedStoreOp),
                          kVanillaFreeFrac, freeFrac, label))
            done++;
    }
    for (int i = 0; i < (int)(sizeof(kWorkLoads) / sizeof(kWorkLoads[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "work load %d", i);
        if (RepointLoad(kWorkLoads[i], RVA_WORK_FRAC, kVanillaWorkFrac,
                        &g_slot[SLOT_WORK], workFrac, label))
            done++;
    }
    for (int i = 0; i < (int)(sizeof(kFreeLoads) / sizeof(kFreeLoads[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "free load %d", i);
        if (RepointLoad(kFreeLoads[i], RVA_FREE_FRAC, kVanillaFreeFrac,
                        &g_slot[SLOT_FREE], freeFrac, label))
            done++;
    }

    for (int i = 0; i < (int)(sizeof(kStationStores) / sizeof(kStationStores[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "station store %d", i);
        if (PatchImmStore(kStationStores[i], kStationStoreOp, sizeof(kStationStoreOp),
                          VANILLA_STATION_WAIT, g_stationWait, label))
            done++;
    }
    for (int i = 0; i < (int)(sizeof(kRideMaxStores) / sizeof(kRideMaxStores[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "ride4 store %d", i);
        if (PatchImmStore(kRideMaxStores[i], kRideStoreOp, sizeof(kRideStoreOp),
                          VANILLA_RIDE_MAX, g_rideMax, label))
            done++;
    }
    if (g_patchAlts)
    {
        for (int i = 0; i < (int)(sizeof(kRide2Stores) / sizeof(kRide2Stores[0])); i++)
        {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "ride2 store %d", i);
            if (PatchImmStore(kRide2Stores[i], kRideStoreOp, sizeof(kRideStoreOp),
                              VANILLA_RIDE_2, g_ride2, label))
                done++;
        }
        for (int i = 0; i < (int)(sizeof(kRide3Stores) / sizeof(kRide3Stores[0])); i++)
        {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "ride3 store %d", i);
            if (PatchImmStore(kRide3Stores[i], kRideStoreOp, sizeof(kRideStoreOp),
                              VANILLA_RIDE_3, g_ride3, label))
                done++;
        }
        for (int i = 0; i < (int)(sizeof(kRide15Stores) / sizeof(kRide15Stores[0])); i++)
        {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "ride1.5 store %d", i);
            if (PatchImmStore(kRide15Stores[i], kRideStoreOp, sizeof(kRideStoreOp),
                              VANILLA_RIDE_15, g_ride15, label))
                done++;
        }
    }
    for (int i = 0; i < (int)(sizeof(kTravelSoftLoads) / sizeof(kTravelSoftLoads[0])); i++)
    {
        _snprintf_s(label, sizeof(label), _TRUNCATE, "soft load %d", i);
        if (RepointLoad(kTravelSoftLoads[i], RVA_TRAVEL_SOFT, VANILLA_TRAVEL_SOFT,
                        &g_slot[SLOT_SOFT], g_travelSoft, label))
            done++;
    }
    if (g_patchType4)
    {
        for (int i = 0; i < (int)(sizeof(kTravelType4Loads) / sizeof(kTravelType4Loads[0])); i++)
        {
            _snprintf_s(label, sizeof(label), _TRUNCATE, "type4 load %d", i);
            if (RepointLoad(kTravelType4Loads[i], RVA_TRAVEL_TYPE4, VANILLA_TRAVEL_TYPE4,
                            &g_slot[SLOT_TYPE4], g_travelType4, label))
                done++;
        }
    }

    if (g_patchUi)
    {
        const int uiWork = (int)(g_workHours + 0.5f);
        const int uiFree = (int)(g_freeHours + 0.5f);
        const int uiRide = (int)(g_rideMax + 0.5f);
        const int uiWait = (int)(g_stationWait + 0.5f);
        const int uiSoft = (int)(g_travelSoft + 0.5f);

        if (PatchUiDenom(RVA_UI_FREE_DENOM, 16, uiFree, "ui free denom"))
            done++;
        if (RepointRipFloat(RVA_UI_FREE_MUL16, RVA_UI_16_0, VANILLA_FREE_HOURS,
                            &g_slot[SLOT_UI_FREE], g_freeHours, 0x59, "ui free mul"))
            done++;
        if (PatchUiDenom(RVA_UI_WORK_DENOM, 8, uiWork, "ui work denom"))
            done++;
        if (RepointRipFloat(RVA_UI_WORK_MUL8, RVA_UI_8_0, VANILLA_WORK_HOURS,
                            &g_slot[SLOT_UI_WORK], g_workHours, 0x59, "ui work mul"))
            done++;

        if (RepointRipFloat(RVA_UI_RIDE_DIV380, RVA_UI_380_0, 380.0f,
                            &g_slot[SLOT_UI_RIDE_DIV], g_slot[SLOT_UI_RIDE_DIV], 0x5E,
                            "ui ride div"))
            done++;
        if (RepointRipFloat(RVA_UI_RIDE_MUL4, RVA_UI_4_0, VANILLA_RIDE_MAX,
                            &g_slot[SLOT_UI_RIDE], g_rideMax, 0x59, "ui ride mul"))
            done++;
        if (PatchUiDenom(RVA_UI_RIDE_DENOM, 4, uiRide, "ui ride denom"))
            done++;
        if (PatchUiDenom(RVA_UI_WAIT_DENOM, 1, uiWait, "ui wait denom"))
            done++;

        if (RepointRipFloat(RVA_UI_WAIT_MUL60, RVA_UI_60_0, 60.0f,
                            &g_slot[SLOT_UI_WAIT60], 60.0f, 0x59,
                            "ui wait mul"))
            done++;
        if (PatchUiDenom(RVA_UI_TRAVEL_DENOM, 5, uiSoft, "ui travel denom"))
            done++;
    }

    if (!done)
    {
        Logf("suntime  no sites patched - wrong game build? need 1.2.0.9");
        return 1;
    }
    Logf("suntime  patched %d sites - glory to the schedule!", done);
    if (g_diag >= 1) {
        Diagf("suntime.diag start patched=%d live=%d ui=%d alts=%d type4=%d",
              done, g_patchLive, g_patchUi, g_patchAlts, g_patchType4);
        Diagf("suntime.diag targets work=%.1f wait=%.1f ride=%.1f soft=%.1f",
              g_targets.workHours, g_targets.stationWait, g_targets.rideMax, g_targets.travelSoft);
        DiagTickTable("start");
    }

    if (g_mandates) {

        if (!PatchIat(g_exe, DLL_ENGINE,
                      "?GetString@C3D_LANGUAGE@@QEAAPEA_WH@Z",
                      (void*)h_GetString, (void**)&o_GetString,
                      "suntime GetString"))
            Logf("suntime  WARN: GetString hook failed — mandate titles may be blank");

        if (!InstallResearchRefreshHook((void*)h_ResearchRefresh,
                                        (void**)&o_ResearchRefresh))
            Logf("suntime  WARN: research refresh hook failed — mandates will not live-update");
        else
            Logf("suntime  listening for Party HQ mandates (auto-merged VFS research.ini)");
    }
    return 0;
}

extern "C" __declspec(dllexport) int TsmPluginStart(void)
{
    int rc = 1;
    __try {
        rc = StartInner();
    } __except (FaultFilter("suntime TsmPluginStart", GetExceptionInformation())) {
        Logf("suntime  Start fault — refusing to stay loaded");
        rc = 1;
    }
    return rc;
}

BOOL APIENTRY DllMain(HMODULE self, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        g_pluginModule = self;
    return TRUE;
}
