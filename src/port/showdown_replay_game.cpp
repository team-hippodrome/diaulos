// Pokémon Showdown replays in the game: drop a replay (the replay page's .html, or its log) onto the window and it is
// copied into the replays folder beside the game's other data. Mobile Stadium's Battle Data on the N64 Game
// Pak lists those replays, newest first, in the slots its saved teams leave free (Fragment7_LoadTeamBank calls
// Port_ShowdownReplays_FillBank), scrolling a window through them when there are more (Port_ShowdownReplays_ScrollBank);
// Watch Battle plays one, and replay_steer.c steers it with the steering of the replay
// whose seed the record holds (Port_ShowdownReplays_Steer). Replays are converted when listed (showdown_replay.cpp),
// so the folder only ever holds the logs as Showdown wrote them.
#include "showdown_replay.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <sstream>

#include <spdlog/spdlog.h>
#include <ship/core/Context.h>
#include <ship/window/FileDrop.h>
#include <ship/window/gui/Gui.h>
#include <fast/Fast3dWindow.h>

#include "Engine.h"
#include "enhancements/enhancements.h"
#include "save_file.h"

namespace fs = std::filesystem;

namespace {

struct Converted {
    fs::file_time_type time;
    bool ok = false;
    ShowdownReplay::Result result;
};

std::mutex sMutex;
std::map<std::string, Converted> sByPath; // the folder's replays, converted
std::map<uint32_t, std::string> sSteer;   // seed -> steering file
std::map<uint64_t, bool> sMons;           // the replays' Pokémon (MonKey) -> nicknamed

uint64_t MonKey(unsigned species, unsigned otId, unsigned dvs) {
    return (uint64_t)(species & 0xFF) << 32 | (uint64_t)(otId & 0xFFFF) << 16 | (dvs & 0xFFFF);
}

// (sMutex held) a converted replay's steering and Pokémon
void Remember(const ShowdownReplay::Result& r) {
    sSteer[r.seed] = r.steer;
    for (const auto& m : r.mons) sMons[MonKey(m.species, m.otId, m.dvs)] = m.nicknamed;
}

fs::path Folder() {
    return fs::u8path(Ship::Context::GetPathRelativeToAppDirectory("replays"));
}

bool ReadText(const fs::path& path, std::string& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::stringstream text;
    text << in.rdbuf();
    out = text.str();
    return true;
}

void Notify(float seconds, const std::string& text) {
    SPDLOG_INFO("{}", text);
    auto window = Port::GetWindow();
    if (window != nullptr && window->GetGui() != nullptr && window->GetGui()->GetGameOverlay() != nullptr) {
        window->GetGui()->GetGameOverlay()->TextDrawNotification(seconds, true, "%s", text.c_str());
    }
}

// (sMutex held) converts the replay at path if it changed since the last time
const Converted& ConvertFile(const fs::path& path) {
    std::error_code ec;
    auto time = fs::last_write_time(path, ec);
    const std::string key = Port::PathUtf8(path);
    auto found = sByPath.find(key);
    if (found != sByPath.end() && found->second.time == time) return found->second;
    Converted& c = sByPath[key];
    c = Converted{};
    c.time = time;
    std::string text, error;
    if (!ReadText(path, text)) return c;
    std::string log = ShowdownReplay::ExtractLog(text);
    if (log.empty()) return c;
    c.ok = ShowdownReplay::Convert(log, ShowdownReplay::SeedOf(log), {}, c.result, error);
    if (c.ok) {
        Remember(c.result);
    } else {
        SPDLOG_WARN("Showdown replay {}: {}", Port::PathUtf8(path), error);
    }
    return c;
}

bool OnDrop(char* path) {
    if (path == nullptr) return false;
    std::string text, error;
    const fs::path source = fs::u8path(path);
    if (!ReadText(source, text)) return false;
    std::string log = ShowdownReplay::ExtractLog(text);
    if (log.empty()) return false; // not a replay: other handlers, or libultraship's "unsupported file"
    ShowdownReplay::Result result;
    if (!ShowdownReplay::Convert(log, ShowdownReplay::SeedOf(log), {}, result, error)) {
        Notify(10.0f, "Cannot watch this replay: " + error);
        return true;
    }
    std::error_code ec;
    fs::create_directories(Folder(), ec);
    char name[32];
    snprintf(name, sizeof name, "%08X.log", result.seed);
    const fs::path destination = Folder() / name;
    {
        std::ofstream out(destination, std::ios::binary);
        out << log;
        if (!out) {
            Notify(10.0f, "Could not copy the replay into " + Port::PathUtf8(Folder()));
            return true;
        }
    }
    {
        std::lock_guard<std::mutex> lock(sMutex);
        Remember(result);
    }
    // one short line each: the overlay right-aligns notifications, so a long one runs off the window's left edge
    Notify(10.0f, "Added " + result.p1 + " vs " + result.p2 + ": Mobile Stadium > Battle Data > N64 Game Pak");
    if (!Port_Enh_MobileStadiumEnabled()) Notify(10.0f, "Turn on Mobile Stadium in the launcher's Enhancements");
    for (const auto& w : result.warnings) SPDLOG_INFO("Showdown replay {:08X}: {}", result.seed, w);
    return true;
}

// The N64 Game Pak bank holds six records, so it shows a window of the folder's replays: the bank's saved teams, then
// the replays from sWindowStart on (Port_ShowdownReplays_ScrollBank moves it). Set by the last FillBank.
std::vector<fs::path> sListed; // the replays that can be listed (newest first, not already saved to the Game Pak)
int sSaved = -1;               // records of the bank that are not window replays (-1: no window)
int sWindowStart = 0;

// (sMutex held) the window's replays into records[sSaved...capacity), returns the bank's count
int WriteWindow(unsigned char* records, int capacity) {
    int count = sSaved;
    for (size_t i = sWindowStart; i < sListed.size() && count < capacity; i++) {
        const Converted& c = ConvertFile(sListed[i]);
        if (!c.ok) continue;
        memcpy(records + count * ShowdownReplay::kRecordSize, c.result.record.data(), ShowdownReplay::kRecordSize);
        count++;
    }
    return count;
}

uint32_t SeedAt(const unsigned char* records, int i) {
    uint32_t seed;
    memcpy(&seed, records + i * ShowdownReplay::kRecordSize + 0x3B8, 4);
    return seed;
}

} // namespace

extern "C" int Port_ShowdownReplays_FillBank(unsigned char* records, int count, int capacity) {
    std::lock_guard<std::mutex> lock(sMutex);
    std::error_code ec;
    std::vector<std::pair<fs::file_time_type, fs::path>> files;
    for (fs::directory_iterator it(Folder(), ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        files.push_back({ it->last_write_time(ec), it->path() });
    }
    std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    sListed.clear();
    for (const auto& file : files) {
        const Converted& c = ConvertFile(file.second);
        if (!c.ok) continue;
        bool present = false;
        for (int i = 0; i < count; i++) {
            if (SeedAt(records, i) == c.result.seed) present = true; // saved to the Game Pak from an earlier visit
        }
        if (!present) sListed.push_back(file.second);
    }
    sSaved = count;
    sWindowStart = 0;
    return WriteWindow(records, capacity);
}

namespace {
// (sMutex held) the window's first replay if the bank can move that way, else -1
int NextWindowStart(const unsigned char* records, int count, int capacity, int direction) {
    if (sSaved < 0 || sSaved >= capacity || count != capacity || (size_t)sWindowStart >= sListed.size()) return -1;
    // the bank must still be the window FillBank wrote (Organize Data may have moved or deleted records since)
    const Converted& first = ConvertFile(sListed[sWindowStart]);
    if (!first.ok || SeedAt(records, sSaved) != first.result.seed) return -1;
    int start = sWindowStart + direction;
    if (start < 0 || (size_t)start + (capacity - sSaved) > sListed.size()) return -1;
    return start;
}
} // namespace

extern "C" int Port_ShowdownReplays_CanScrollBank(const unsigned char* records, int count, int capacity, int direction) {
    std::lock_guard<std::mutex> lock(sMutex);
    return NextWindowStart(records, count, capacity, direction) >= 0;
}

extern "C" int Port_ShowdownReplays_ScrollBank(unsigned char* records, int count, int capacity, int direction) {
    std::lock_guard<std::mutex> lock(sMutex);
    int start = NextWindowStart(records, count, capacity, direction);
    if (start < 0) return 0;
    sWindowStart = start;
    return WriteWindow(records, capacity) == capacity;
}

extern "C" const char* Port_ShowdownReplays_Steer(unsigned seed) {
    std::lock_guard<std::mutex> lock(sMutex);
    auto it = sSteer.find(seed);
    if (it == sSteer.end()) {
        // a replay saved to the Game Pak in an earlier session: find it in the folder
        std::error_code ec;
        for (fs::directory_iterator d(Folder(), ec), end; !ec && d != end; d.increment(ec)) {
            if (d->is_regular_file(ec)) ConvertFile(d->path());
        }
        it = sSteer.find(seed);
    }
    return it != sSteer.end() ? it->second.c_str() : nullptr;
}

extern "C" int Port_ShowdownReplays_MonKind(int species, unsigned otId, unsigned dvs) {
    std::lock_guard<std::mutex> lock(sMutex);
    auto it = sMons.find(MonKey((unsigned)species, otId, dvs));
    return it == sMons.end() ? 0 : it->second ? 2 : 1;
}

// Mobile Stadium opened: the replays folder is made the first time, so a player can put replays there by hand
// (any .html or log in it is listed, the same as a dropped one)
extern "C" void Port_ShowdownReplays_CreateFolder(void) {
    std::error_code ec;
    if (!fs::is_directory(Folder(), ec) && fs::create_directories(Folder(), ec)) {
        SPDLOG_INFO("Showdown replays: created {}", Port::PathUtf8(Folder()));
    }
}

extern "C" void Port_ShowdownReplays_Init(void) {
    auto window = Port::GetWindow();
    auto drop = window != nullptr ? window->GetContext()->GetChildren().GetFirst<Ship::FileDrop>() : nullptr;
    if (drop != nullptr) drop->RegisterDropHandler(OnDrop);
}
