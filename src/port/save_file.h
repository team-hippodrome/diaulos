// Save files written so that a crash or a full disk never loses the previous save: the new contents go to a
// temporary file first, which then replaces the save; the first write of a run keeps a backup of the old file
// (<save>.backups, the last 5). From Plethron's launcher_reliability.cpp.
#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace Port {
std::string PathUtf8(const std::filesystem::path& path);
bool WriteProtectedSave(const std::filesystem::path& path, const uint8_t* data, size_t size, std::string& error);
// The first save failure since the last call, for a message in the window (empty when none).
void ReportSaveFailure(const std::string& error);
std::string TakeSaveFailure();
// Watches a save file the game holds in memory: has another program changed it since the game read or wrote it?
// A file that is missing, or that holds the same bytes again (a sync tool), has not changed. Once it has, it stays so.
class SaveFileWatch {
public:
    // Reads the file and returns what it holds (nothing when there is no file yet).
    const std::vector<uint8_t>& Start(const std::filesystem::path& path);
    // Cheap enough for every frame: looks at the file's time and size a few times per second, and reads it only when
    // they moved. A difference has to last for two looks, so that a file caught half written is read again.
    bool Changed();
    // Compares the contents at once: call it before overwriting the file.
    bool ChangedNow();
    // The game itself wrote the file.
    void Wrote(const uint8_t* data, size_t size);

private:
    bool Look(bool now);
    bool Stamp(std::filesystem::file_time_type& time, uintmax_t& size) const;
    std::filesystem::path path;
    std::vector<uint8_t> known;
    bool exists = false, suspect = false, changed = false;
    std::filesystem::file_time_type time{};
    uintmax_t size = 0;
    std::chrono::steady_clock::time_point lastLook{};
};
} // namespace Port
