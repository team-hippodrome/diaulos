#include "launcher_files.h"
#include "launcher_text.h"
#include "save_file.h"
#include "file_io.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <cerrno>

namespace fs = std::filesystem;

namespace Port {
std::string ResolveLauncherPath(const std::string& path, const fs::path& directory) {
    if (path.empty()) return "";
    const auto value = fs::u8path(path);
    return PathUtf8((value.is_absolute() ? value : directory / value).lexically_normal());
}

std::string StoreLauncherPath(const std::string& path, const fs::path& directory) {
    if (path.empty()) return "";
    const auto value = fs::u8path(path).lexically_normal();
    const auto relative = value.lexically_relative(directory.lexically_normal());
    if (!relative.empty() && *relative.begin() != "..") {
        const auto stored = relative.generic_u8string();
        return {stored.begin(), stored.end()};
    }
    return PathUtf8(value);
}

namespace {
constexpr size_t kFlashSize = 0x20000;
} // namespace

// Stadium 2's save is the 128 KiB FlashRAM. Stadion also checks its records (and so tells a byte-swapped dump from a
// good one); Stadium 2's record layout is not mapped yet, so any 128 KiB file is taken as it is.
bool NormalizeStadiumSave(const std::vector<uint8_t>& source, std::vector<uint8_t>& normalized,
                          std::string& error) {
    normalized.clear();
    error.clear();
    if (source.size() != kFlashSize) {
        error = Tr("Choose a raw 128 KiB Pokémon Stadium 2 (USA) cartridge save, not a save state or Controller Pak file.");
        return false;
    }
    normalized = source;
    return true;
}

bool ImportStadiumSave(const fs::path& source, const fs::path& directory,
                       std::string& imported, std::string& error) {
    imported.clear();
    std::ifstream file(source, std::ios::binary | std::ios::ate);
    if (!file || file.tellg() != static_cast<std::streamoff>(kFlashSize)) {
        error = Tr("Cannot read a raw 128 KiB Stadium 2 cartridge save from that file.");
        return false;
    }
    std::vector<uint8_t> data(kFlashSize), normalized;
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(data.data()), data.size())) {
        error = Tr("Could not read the complete save file.");
        return false;
    }
    if (!NormalizeStadiumSave(data, normalized, error)) return false;
    const auto saves = directory / "saves";
    std::error_code ec;
    fs::create_directories(saves, ec);
    if (ec) {
        error = TrF("Cannot create the saves folder beside the launcher: {0}", ec.message());
        return false;
    }
    for (unsigned n = 1; n <= 10000; n++) {
        std::string name = PathUtf8(source.stem()) + "-imported" + (n == 1 ? "" : "-" + std::to_string(n)) + ".flash";
        const auto destination = saves / fs::u8path(name);
        FILE* out = OpenFileUtf8(PathUtf8(destination).c_str(), "wbx");
        if (out == nullptr) {
            if (errno == EEXIST) continue;
            error = Tr("Cannot write the imported save beside the launcher.");
            return false;
        }
        const bool written = fwrite(normalized.data(), 1, normalized.size(), out) == normalized.size();
        const bool closed = fclose(out) == 0;
        if (!written || !closed) {
            fs::remove(destination, ec);
            error = Tr("Could not finish writing the imported save.");
            return false;
        }
        imported = PathUtf8(destination);
        return true;
    }
    error = Tr("Too many imports with this name. Choose another save filename.");
    return false;
}
} // namespace Port
