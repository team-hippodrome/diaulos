// Settings and side files of the hippodrome-utils enhancements (enhancements.h). Stadion's enhancements.cpp, cut to
// what Diaulos has so far.
#include "enhancements.h"
#include "uber_rentals.h"
#include "easy_rentals.h"
#include "DiaulosPort.h" // Port_StickClaim
#include "mod_rentals.h"

#include <hippodrome/analog_dpad.h>
#include <hippodrome/combo_button.h>

#include <libultraship/libultraship.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <map>
#include <string>
#include <vector>

extern "C" int Port_Enh_Log(void) {
    static const int on = [] {
        const char* v = getenv("PORT_ENH_LOG");
        return (v != nullptr && *v != '\0' && *v != '0') ? 1 : 0;
    }();
    return on;
}

// ---- the On / Off settings ----

namespace {

int EnvOverride(const char* name) {
    const char* v = getenv(name);
    if (v == nullptr || *v == '\0') {
        return -1;
    }
    return atoi(v) != 0 ? 1 : 0;
}

int Setting(const char* env_name, const char* cvar, int byDefault = 1) {
    const int env = EnvOverride(env_name);
    return env >= 0 ? env : CVarGetInteger(cvar, byDefault) != 0; // on by default (an enhancement port), unless the spec says off
}

void SetSetting(const char* cvar, int on) {
    CVarSetInteger(cvar, on ? 1 : 0);
    CVarSave();
}

} // namespace

extern "C" int Port_Enh_SummaryBarsEnabled(void) {
    return Setting("PORT_SUMMARY_BARS", "gEnhancements.SummaryBars");
}

extern "C" void Port_Enh_SetSummaryBarsEnabled(int on) {
    SetSetting("gEnhancements.SummaryBars", on);
}

extern "C" int Port_Enh_OrderQueueEnabled(void) {
    return Setting("PORT_ORDER_QUEUE", "gEnhancements.OrderQueue");
}

extern "C" void Port_Enh_SetOrderQueueEnabled(int on) {
    SetSetting("gEnhancements.OrderQueue", on);
}

extern "C" int Port_Enh_ContinueGlitchFixEnabled(void) {
    return Setting("PORT_CONTINUE_GLITCH_FIX", "gEnhancements.ContinueGlitchFix");
}

extern "C" void Port_Enh_SetContinueGlitchFixEnabled(int on) {
    SetSetting("gEnhancements.ContinueGlitchFix", on);
}

extern "C" int Port_Enh_HarderRivalEnabled(void) {
    return Setting("PORT_HARDER_RIVAL", "gEnhancements.HarderRival", 0); // off by default (the spec)
}

extern "C" void Port_Enh_SetHarderRivalEnabled(int on) {
    SetSetting("gEnhancements.HarderRival", on);
}

// the gags (GAGS.md, gags.h): all off by default
extern "C" int Port_Enh_BaldtresEnabled(void) {
    return Setting("PORT_BALDTRES", "gEnhancements.Baldtres", 0);
}

extern "C" void Port_Enh_SetBaldtresEnabled(int on) {
    SetSetting("gEnhancements.Baldtres", on);
}

extern "C" int Port_Enh_MetronomeModeEnabled(void) {
    return Setting("PORT_METRONOME_MODE", "gEnhancements.MetronomeMode", 0);
}

extern "C" void Port_Enh_SetMetronomeModeEnabled(int on) {
    SetSetting("gEnhancements.MetronomeMode", on);
}

extern "C" int Port_Enh_MissingnoRentalEnabled(void) {
    return Setting("PORT_MISSINGNO_RENTAL", "gEnhancements.MissingnoRental", 0);
}

extern "C" void Port_Enh_SetMissingnoRentalEnabled(int on) {
    SetSetting("gEnhancements.MissingnoRental", on);
}

// mod_rentals.h
extern "C" int Port_Enh_ModRentalsMode(void) {
    const char* env = getenv("PORT_MOD_RENTALS");
    const int mode = env != nullptr && *env != '\0' ? atoi(env) : CVarGetInteger("gEnhancements.ModRentals", MOD_RENTALS_OFF);
    return mode < MOD_RENTALS_OFF || mode > MOD_RENTALS_ALL ? MOD_RENTALS_OFF : mode;
}

extern "C" void Port_Enh_SetModRentalsMode(int mode) {
    CVarSetInteger("gEnhancements.ModRentals", mode);
    CVarSave();
}

extern "C" int Port_Enh_FocusBandFutureSightFixEnabled(void) {
    return Setting("PORT_FOCUS_BAND_FUTURE_SIGHT_FIX", "gEnhancements.FocusBandFutureSightFix"); // on by default
}

extern "C" void Port_Enh_SetFocusBandFutureSightFixEnabled(int on) {
    SetSetting("gEnhancements.FocusBandFutureSightFix", on);
}

extern "C" int Port_Enh_SleepClauseIgnoresRestEnabled(void) {
    return Setting("PORT_SLEEP_CLAUSE_IGNORES_REST", "gEnhancements.SleepClauseIgnoresRest"); // on by default
}

extern "C" void Port_Enh_SetSleepClauseIgnoresRestEnabled(int on) {
    SetSetting("gEnhancements.SleepClauseIgnoresRest", on);
}

extern "C" int Port_Enh_MysteryGiftRollFixEnabled(void) {
    return Setting("PORT_MYSTERY_GIFT_ROLL_FIX", "gEnhancements.MysteryGiftRollFix"); // on by default
}

extern "C" void Port_Enh_SetMysteryGiftRollFixEnabled(int on) {
    SetSetting("gEnhancements.MysteryGiftRollFix", on);
}

extern "C" int Port_Enh_MyRoomConsoleJapanese(void) {
    return Setting("PORT_MY_ROOM_CONSOLE_JAPANESE", "gEnhancements.MyRoomConsoleJapanese", 0); // off by default
}

extern "C" void Port_Enh_SetMyRoomConsoleJapanese(int on) {
    SetSetting("gEnhancements.MyRoomConsoleJapanese", on);
}

extern "C" int Port_Enh_MobileStadiumEnabled(void) {
    return Setting("PORT_MOBILE_STADIUM", "gEnhancements.MobileStadium", 0); // off by default (the spec)
}

extern "C" void Port_Enh_SetMobileStadiumEnabled(int on) {
    SetSetting("gEnhancements.MobileStadium", on);
}

extern "C" int Port_Enh_DelibirdGbaEnabled(void) {
    return Setting("PORT_DELIBIRD_GBA", "gEnhancements.DelibirdGba", 0); // off by default
}

extern "C" void Port_Enh_SetDelibirdGbaEnabled(int on) {
    SetSetting("gEnhancements.DelibirdGba", on);
}

extern "C" int Port_Enh_DelibirdGameCubeEnabled(void) {
    return Setting("PORT_DELIBIRD_GAMECUBE", "gEnhancements.DelibirdGameCube", 0); // off by default
}

extern "C" void Port_Enh_SetDelibirdGameCubeEnabled(int on) {
    SetSetting("gEnhancements.DelibirdGameCube", on);
}

extern "C" int Port_Enh_RocketExecutiveMusicEnabled(void) {
    return Setting("PORT_ROCKET_EXECUTIVE_MUSIC", "gEnhancements.RocketExecutiveMusic", 0); // off by default
}

extern "C" void Port_Enh_SetRocketExecutiveMusicEnabled(int on) {
    SetSetting("gEnhancements.RocketExecutiveMusic", on);
}

extern "C" int Port_Enh_MoreDelibirdPresentsEnabled(void) {
    return Setting("PORT_MORE_DELIBIRD_PRESENTS", "gEnhancements.MoreDelibirdPresents", 0); // off by default
}

extern "C" void Port_Enh_SetMoreDelibirdPresentsEnabled(int on) {
    SetSetting("gEnhancements.MoreDelibirdPresents", on);
}

extern "C" int Port_Enh_UberRentalsEnabled(void) {
    return Setting("PORT_UBER_RENTALS", "gEnhancements.UberRentals", 0); // off by default
}

extern "C" void Port_Enh_SetUberRentalsEnabled(int on) {
    SetSetting("gEnhancements.UberRentals", on);
}

extern "C" int Port_Enh_EasyRentalsEnabled(void) {
    return Setting("PORT_EASY_RENTALS", "gEnhancements.EasyRentals", 0); // off by default
}

extern "C" void Port_Enh_SetEasyRentalsEnabled(int on) {
    SetSetting("gEnhancements.EasyRentals", on);
}

extern "C" int Port_Enh_SeededCupEnabled(void) {
    return Setting("PORT_SEEDED_CUP", "gEnhancements.SeededChallengeCup", 0); // off by default (the spec)
}

extern "C" void Port_Enh_SetSeededCupEnabled(int on) {
    SetSetting("gEnhancements.SeededChallengeCup", on);
}

extern "C" int Port_Enh_RentalNavigationEnabled(void) {
    return Setting("PORT_RENTAL_NAVIGATION", "gEnhancements.RentalNavigation"); // on by default
}

extern "C" void Port_Enh_SetRentalNavigationEnabled(int on) {
    SetSetting("gEnhancements.RentalNavigation", on);
}

extern "C" int Port_Enh_LevelAdjustmentEnabled(void) {
    return Setting("PORT_LEVEL_ADJUSTMENT", "gEnhancements.LevelAdjustment", 0); // off by default
}

extern "C" void Port_Enh_SetLevelAdjustmentEnabled(int on) {
    SetSetting("gEnhancements.LevelAdjustment", on);
}

extern "C" int Port_Enh_AnalogToDigitalEnabled(void) {
    return Setting("PORT_ANALOG_TO_DIGITAL", "gEnhancements.AnalogToDigital"); // on by default
}

extern "C" void Port_Enh_SetAnalogToDigitalEnabled(int on) {
    SetSetting("gEnhancements.AnalogToDigital", on);
}

namespace {
// A setting with more than two choices, 0 to count - 1; `byDefault` when it holds anything else.
int ChoiceSetting(const char* env_name, const char* cvar, int count, int byDefault) {
    const char* v = getenv(env_name);
    const int choice = (v != nullptr && *v != '\0') ? atoi(v) : CVarGetInteger(cvar, byDefault);
    return choice >= 0 && choice < count ? choice : byDefault;
}
} // namespace

extern "C" int Port_Enh_ComboMode(void) {
    return ChoiceSetting("PORT_COMBO_MODE", "gEnhancements.ComboMode", 3, HU_COMBO_OFF);
}

extern "C" void Port_Enh_SetComboMode(int mode) {
    CVarSetInteger("gEnhancements.ComboMode", mode);
    CVarSave();
}

extern "C" int Port_Enh_ComboGlyphs(void) {
    return ChoiceSetting("PORT_COMBO_GLYPHS", "gEnhancements.ComboGlyphs", HU_GLYPH_STYLE_COUNT, HU_GLYPH_STYLE_XBOX);
}

extern "C" void Port_Enh_SetComboGlyphs(int style) {
    CVarSetInteger("gEnhancements.ComboGlyphs", style);
    CVarSave();
}

// The stick as the D-pad and LZ (DiaulosPort.h): the claims of the screens that read them themselves, kept by
// hippodrome/analog_dpad.h. Read once per controller read (Port_InputClaimsRead, from osContGetReadData).
namespace {
hu_input_claims gClaims;
hu_input_read gRead = { HU_STICK_XY, false };
} // namespace

extern "C" void Port_StickClaim(int axes) {
    hu_stick_claim(&gClaims, axes);
}

extern "C" void Port_LZClaim(void) {
    hu_lz_claim(&gClaims);
}

extern "C" int Port_InputClaimsRead(void) {
    gRead = hu_input_claims_read(&gClaims);
    return gRead.lz_claimed ? 1 : 0;
}

extern "C" int Port_StickDpadAxes(void) {
    return Port_Enh_AnalogToDigitalEnabled() ? gRead.dpad_axes : 0;
}

// Stat Exp difficulty (STATEXP_DIFFICULTY): four bounds, each a mode CVar and its Custom value.
namespace {

const char* StatExpSideName(int side) {
    return side == HU_SE_RENTAL ? "Rental" : "Opponent";
}

// PORT_STATEXP=<rental min>,<rental max>,<opponent min>,<opponent max>: a mode number or c<custom value> each.
bool StatExpEnv(int side, hu_se_bounds* out) {
    const char* v = getenv("PORT_STATEXP");
    if (v == nullptr || *v == '\0') return false;
    hu_se_bound parsed[4];
    for (int i = 0; i < 4; i++) {
        parsed[i] = { HU_SE_VANILLA, static_cast<uint16_t>(i % 2 == 0 ? 0 : HU_STAT_EXP_MAX) };
        if (*v == 'c' || *v == 'C') {
            parsed[i].mode = HU_SE_CUSTOM;
            long n = strtol(v + 1, nullptr, 10);
            parsed[i].custom = static_cast<uint16_t>(n < 0 ? 0 : n > HU_STAT_EXP_MAX ? HU_STAT_EXP_MAX : n);
        } else {
            int m = atoi(v);
            parsed[i].mode = static_cast<uint8_t>(m < 0 || m >= HU_SE_MODE_COUNT ? HU_SE_VANILLA : m);
        }
        v = strchr(v, ',');
        if (v == nullptr) break;
        v++;
    }
    const int base = side == HU_SE_RENTAL ? 0 : 2;
    out->min = parsed[base];
    out->max = parsed[base + 1];
    return true;
}

} // namespace

extern "C" void Port_Enh_StatExpBounds(int side, hu_se_bounds* out) {
    *out = hu_se_bounds_vanilla();
    if (StatExpEnv(side, out)) return;
    const std::string base = std::string("gEnhancements.StatExp.") + StatExpSideName(side) + ".";
    const int minMode = CVarGetInteger((base + "Min").c_str(), HU_SE_VANILLA);
    const int maxMode = CVarGetInteger((base + "Max").c_str(), HU_SE_VANILLA);
    const int minCustom = CVarGetInteger((base + "MinCustom").c_str(), 0);
    const int maxCustom = CVarGetInteger((base + "MaxCustom").c_str(), HU_STAT_EXP_MAX);
    auto mode = [](int m) { return static_cast<uint8_t>(m < 0 || m >= HU_SE_MODE_COUNT ? HU_SE_VANILLA : m); };
    auto value = [](int v) { return static_cast<uint16_t>(v < 0 ? 0 : v > HU_STAT_EXP_MAX ? HU_STAT_EXP_MAX : v); };
    out->min = { mode(minMode), value(minCustom) };
    out->max = { mode(maxMode), value(maxCustom) };
}

extern "C" void Port_Enh_SetStatExpBounds(int side, const hu_se_bounds* bounds) {
    const std::string base = std::string("gEnhancements.StatExp.") + StatExpSideName(side) + ".";
    CVarSetInteger((base + "Min").c_str(), bounds->min.mode);
    CVarSetInteger((base + "Max").c_str(), bounds->max.mode);
    CVarSetInteger((base + "MinCustom").c_str(), bounds->min.custom);
    CVarSetInteger((base + "MaxCustom").c_str(), bounds->max.custom);
    CVarSave();
}

// Continues in the Gym Leader Castle (CONTINUES_IN_GLC): gEnhancements.GlcContinues 0 Off, 1 On (the default), 2 Cup;
// PORT_GLC_CONTINUES=0/1/2 overrides it.
extern "C" int Port_Enh_GlcContinuesMode(void) {
    const char* v = getenv("PORT_GLC_CONTINUES");
    int mode = (v != nullptr && *v != '\0') ? atoi(v) : CVarGetInteger("gEnhancements.GlcContinues", 1);
    return mode < 0 || mode > 2 ? 1 : mode;
}

extern "C" void Port_Enh_SetGlcContinuesMode(int mode) {
    CVarSetInteger("gEnhancements.GlcContinues", mode);
    CVarSave();
}

// Kanto Cup difficulty (CONTINUES_IN_GLC, "Kanto Cup Difficulty"): gEnhancements.GlcKantoBalanced 0 Raw, 1 Balanced (the
// default); only the Cup format reads it (glc_kanto_balance.c). PORT_GLC_KANTO_BALANCED=0/1 overrides it.
extern "C" int Port_Enh_GlcKantoBalanced(void) {
    return Setting("PORT_GLC_KANTO_BALANCED", "gEnhancements.GlcKantoBalanced", 1);
}

extern "C" void Port_Enh_SetGlcKantoBalanced(int on) {
    SetSetting("gEnhancements.GlcKantoBalanced", on);
}

// Cup format progress of the Gym Leader Castle (glc_cups.c), per round: bits 0-4 = cups cleared, bits 8-15 = the
// castle's cutscene-seen flags (the save's GYMLEADER-DEMO byte, kept apart from the real save in the Cup format).
// It lives beside the save, in <flash save>.glccup ("round1 <n>" / "round2 <n>" lines), like trainer memory and the
// hues: each save file has its own Cup progress. (It used to be one setting for every save, so a cup cleared on one
// save counted on all of them, and a later cup cleared there skipped scenes on another.)
// PORT_GLC_CUP_PROGRESS=<n> (test aid) starts with the first n cups cleared and their cutscenes seen.
namespace {
int gGlcCupTest[2] = { -1, -1 };
int gGlcCup[2] = { 0, 0 };
std::string gGlcCupPath; // the save whose progress gGlcCup holds
} // namespace

static void GlcCupLoad(void) {
    std::string path = std::string(Port_FlashFilePath()) + ".glccup";
    if (path == gGlcCupPath) {
        return;
    }
    gGlcCupPath = path;
    gGlcCup[0] = gGlcCup[1] = 0;
    FILE* f = fopen(path.c_str(), "r");
    if (f == nullptr) {
        return;
    }
    char key[16];
    int value;
    while (fscanf(f, "%15s %i", key, &value) == 2) {
        if (strcmp(key, "round1") == 0) {
            gGlcCup[0] = value & 0xFFFF;
        } else if (strcmp(key, "round2") == 0) {
            gGlcCup[1] = value & 0xFFFF;
        }
    }
    fclose(f);
}

static void GlcCupSave(void) {
    FILE* f = fopen(gGlcCupPath.c_str(), "w");
    if (f == nullptr) {
        fprintf(stderr, "[enhancements] could not write %s\n", gGlcCupPath.c_str());
        return;
    }
    fprintf(f, "round1 0x%04X\nround2 0x%04X\n", gGlcCup[0], gGlcCup[1]);
    fclose(f);
}

extern "C" int Port_Enh_GlcCupState(int round2) {
    const char* v = getenv("PORT_GLC_CUP_PROGRESS");
    if (v != nullptr && *v != '\0') {
        if (gGlcCupTest[round2 != 0] < 0) {
            int n = atoi(v);
            n = n < 0 ? 0 : n > 5 ? 5 : n;
            int demo = (n >= 2 ? 1 : 0) | (n >= 4 ? 2 | 8 : 0) | (n >= 3 ? 4 : 0);
            gGlcCupTest[round2 != 0] = ((1 << n) - 1) | (demo << 8);
        }
        return gGlcCupTest[round2 != 0];
    }
    GlcCupLoad();
    return gGlcCup[round2 != 0];
}
extern "C" void Port_Enh_SetGlcCupState(int round2, int state) {
    const char* v = getenv("PORT_GLC_CUP_PROGRESS");
    if (v != nullptr && *v != '\0') {
        gGlcCupTest[round2 != 0] = state; // a test run leaves the player's progress alone
        return;
    }
    GlcCupLoad();
    gGlcCup[round2 != 0] = state & 0xFFFF;
    GlcCupSave();
}

extern "C" int Port_Enh_TrainerMemoryEnabled(void) {
    return Setting("PORT_TRAINER_MEMORY", "gEnhancements.TrainerMemory");
}

extern "C" void Port_Enh_SetTrainerMemoryEnabled(int on) {
    SetSetting("gEnhancements.TrainerMemory", on);
}

// ---- trainer memory: <save>.memory ----

namespace {
hu_tm* gMemory = nullptr;
std::string gMemoryPath;
} // namespace

extern "C" const char* Port_Enh_MemoryPath(void) {
    if (gMemoryPath.empty()) {
        gMemoryPath = std::string(Port_FlashFilePath()) + ".memory";
    }
    return gMemoryPath.c_str();
}

extern "C" hu_tm* Port_Enh_Memory(void) {
    if (gMemory != nullptr) {
        return gMemory;
    }
    gMemory = hu_tm_new();
    const char* path = Port_Enh_MemoryPath();
    const hu_tm_io r = hu_tm_load(gMemory, path);
    if (r == HU_TM_CORRUPT || r == HU_TM_IO_ERROR) {
        fprintf(stderr, "[enhancements] %s could not be read (%d): trainer memory starts empty\n", path, (int)r);
    }
    return gMemory;
}

extern "C" void Port_Enh_SaveMemory(void) {
    if (gMemory == nullptr || !hu_tm_dirty(gMemory)) {
        return;
    }
    if (hu_tm_save(gMemory, Port_Enh_MemoryPath()) != HU_TM_OK) {
        fprintf(stderr, "[enhancements] could not write %s\n", Port_Enh_MemoryPath());
    } else if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] memory saved: %zu trainers\n", hu_tm_count(gMemory));
    }
}

extern "C" int Port_Enh_BattleDisplayListRoom(void) {
    // the twelve card models' display lists (each up to ~32 KB, with the species' effect callbacks) on top of the
    // battle's own; Stadion found the battle's list too small for them, so the cards' models flickered
    return Port_Enh_SummaryBarsEnabled() ? 0x30000 : 0;
}

// ---- the summary bars' view (game thread -> render thread) ----

namespace {
std::mutex gViewMutex;
PortEnhBattleView gView;
std::chrono::steady_clock::time_point gViewTime;
bool gViewSet = false;
} // namespace

extern "C" void Port_Enh_PublishBattle(const PortEnhBattleView* view) {
    std::lock_guard<std::mutex> lock(gViewMutex);
    gView = *view;
    gViewTime = std::chrono::steady_clock::now();
    gViewSet = true;
}

extern "C" int Port_Enh_LatestBattle(PortEnhBattleView* out) {
    std::lock_guard<std::mutex> lock(gViewMutex);
    // a battle publishes every frame its HUD is up: a view older than a quarter of a second is a battle that has ended
    if (!gViewSet || std::chrono::steady_clock::now() - gViewTime > std::chrono::milliseconds(250)) {
        return 0;
    }
    *out = gView;
    return 1;
}

// ---- the trainer memory screen's view (game thread -> render thread) ----

namespace {
std::mutex gMemViewMutex;
PortEnhMemoryView gMemView;
std::chrono::steady_clock::time_point gMemViewTime;
bool gMemViewSet = false;
} // namespace

extern "C" void Port_Enh_PublishMemory(const PortEnhMemoryView* view) {
    std::lock_guard<std::mutex> lock(gMemViewMutex);
    gMemView = *view;
    gMemViewTime = std::chrono::steady_clock::now();
    gMemViewSet = true;
}

extern "C" int Port_Enh_LatestMemory(PortEnhMemoryView* out) {
    std::lock_guard<std::mutex> lock(gMemViewMutex);
    // (the dialog publishes every frame it is up)
    if (!gMemViewSet || std::chrono::steady_clock::now() - gMemViewTime > std::chrono::milliseconds(250)) {
        return 0;
    }
    *out = gMemView;
    return 1;
}

// ---- the Challenge Cup seed window (game thread -> render thread) ----

namespace {
std::mutex gSeedMutex;
PortEnhSeedView gSeedView;
std::chrono::steady_clock::time_point gSeedTime;
bool gSeedSet = false;
} // namespace

extern "C" void Port_Enh_PublishSeedEntry(const PortEnhSeedView* view) {
    std::lock_guard<std::mutex> lock(gSeedMutex);
    gSeedView = *view;
    gSeedTime = std::chrono::steady_clock::now();
    gSeedSet = true;
}

extern "C" int Port_Enh_LatestSeedEntry(PortEnhSeedView* out) {
    std::lock_guard<std::mutex> lock(gSeedMutex);
    if (!gSeedSet || std::chrono::steady_clock::now() - gSeedTime > std::chrono::milliseconds(250)) {
        return 0;
    }
    *out = gSeedView;
    return 1;
}

// ---- trainer pictures (game thread -> render thread) ----

namespace {
struct Portrait {
    std::vector<uint8_t> rgba;
    int32_t w, h;
};
std::mutex gPortraitMutex;
std::map<int32_t, Portrait> gPortraits;
} // namespace

extern "C" int Port_Enh_HasPortrait(int32_t id) {
    std::lock_guard<std::mutex> lock(gPortraitMutex);
    return gPortraits.count(id) != 0;
}

extern "C" void Port_Enh_SetPortrait(int32_t id, const uint8_t* rgba, int32_t w, int32_t h) {
    std::lock_guard<std::mutex> lock(gPortraitMutex);
    if (gPortraits.count(id) == 0 && w > 0 && h > 0) {
        gPortraits[id] = Portrait{ std::vector<uint8_t>(rgba, rgba + (size_t)w * h * 4), w, h };
    }
}

extern "C" const uint8_t* Port_Enh_Portrait(int32_t id, int32_t* w, int32_t* h) {
    std::lock_guard<std::mutex> lock(gPortraitMutex);
    auto it = gPortraits.find(id);
    if (it == gPortraits.end()) return nullptr;
    *w = it->second.w;
    *h = it->second.h;
    return it->second.rgba.data(); // (never changed or freed once set)
}
