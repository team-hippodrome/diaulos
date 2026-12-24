// The original announcer's lines, read out of the player's own ROM (what ElevenLabs' voice changer works from). Nothing of them
// is in the port: they are decoded in memory.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace Port {

constexpr int kAnnouncerRecordingRate = 16000;

class AnnouncerRecordings {
  public:
    // The announcer of `language` in the ROM file `rom`; null when it cannot be used, with why in `error`. Takes a moment.
    static std::shared_ptr<const AnnouncerRecordings> Read(const std::string& language, const std::string& rom, std::string& error);

    // A line's samples (mono, at kAnnouncerRecordingRate); empty when the ROM has none
    std::vector<int16_t> Line(uint32_t id) const;
    double Seconds(uint32_t id) const;
    const std::string& Language() const { return mLanguage; }

  private:
    std::string mLanguage;
    std::map<uint32_t, std::vector<uint8_t>> mLines; // as in the ROM
};

} // namespace Port
