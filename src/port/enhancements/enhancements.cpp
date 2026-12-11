// Settings and side files of the hippodrome-utils enhancements (enhancements.h). Stadion's enhancements.cpp, cut to
// what Diaulos has so far.
#include "enhancements.h"

#include <libultraship/libultraship.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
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

extern "C" int Port_Enh_MobileStadiumEnabled(void) {
    return Setting("PORT_MOBILE_STADIUM", "gEnhancements.MobileStadium", 0); // off by default (the spec)
}

extern "C" void Port_Enh_SetMobileStadiumEnabled(int on) {
    SetSetting("gEnhancements.MobileStadium", on);
}

extern "C" int Port_Enh_SeededCupEnabled(void) {
    return Setting("PORT_SEEDED_CUP", "gEnhancements.SeededChallengeCup", 0); // off by default (the spec)
}

extern "C" void Port_Enh_SetSeededCupEnabled(int on) {
    SetSetting("gEnhancements.SeededChallengeCup", on);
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
