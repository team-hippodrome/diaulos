// The original announcer's lines from a Stadium 2 ROM (announcer_recordings.h). They are GSM 06.10 speech in a container of the
// game's: "MORT", the number of 160-sample frames and the rate, then a bit stream of runs of silent and spoken frames
// (game/src/libgsm/decode.c Gsm_Decode_Stream). The frames go through the game's own decoder.
#include "announcer_recordings.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "language_rom.h"

// game/src/libgsm/decode.c: one spoken frame. `state` is the decoder's (0x190 bytes); the rest are GSM 06.10's parameters.
extern "C" void Gsm_Decoder(void* state, int16_t* larc, int16_t* nc, int16_t* bc, int16_t* mc, int16_t* x_max_cr, void* xmc, void* out);

namespace {

constexpr int kFrame = 160;
constexpr size_t kHeader = 12;

uint32_t Be32(const uint8_t* p) {
    return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

int Frames(const std::vector<uint8_t>& data) {
    return data[4] << 8 | data[5];
}

// The stream's bits: 32-bit big-endian words, lowest bit first
struct Bits {
    const std::vector<uint8_t>& data;
    size_t at = kHeader * 8;

    int Take(int count) {
        int value = 0;
        for (int i = 0; i < count; i++, at++) {
            const size_t byte = (at / 32) * 4 + 3 - (at % 32) / 8;
            if (byte < data.size()) value |= (data[byte] >> (at % 8) & 1) << i;
        }
        return value;
    }
};

std::vector<int16_t> Decode(const std::vector<uint8_t>& data) {
    const int frames = Frames(data);
    std::vector<int16_t> out((size_t)frames * kFrame);
    alignas(8) uint8_t state[0x190] = {};
    const int16_t lag = 40; // (208A0.c)
    memcpy(state + 0x166, &lag, sizeof lag);
    Bits bits{ data };
    int spoken = 0, silent = 0;
    for (int f = 0; f < frames; f++) {
        if (spoken == 0 && silent == 0) {
            if (bits.Take(1) != 0) silent = bits.Take(4) + 1;
            else spoken = bits.Take(7) + 1;
        }
        if (silent != 0) {
            silent--;
            continue;
        }
        spoken--;
        int16_t larc[8], nc[4], bc[4], mc[4], x_max_cr[4], xmc[4][13];
        constexpr int kLarBits[8] = { 6, 6, 5, 5, 4, 4, 3, 3 };
        for (int i = 0; i < 8; i++) larc[i] = (int16_t)bits.Take(kLarBits[i]);
        for (int i = 0; i < 4; i++) {
            nc[i] = (int16_t)bits.Take(7);
            bc[i] = (int16_t)bits.Take(2);
            mc[i] = (int16_t)bits.Take(2);
            x_max_cr[i] = (int16_t)bits.Take(6);
            for (int16_t& x : xmc[i]) x = (int16_t)bits.Take(3);
        }
        Gsm_Decoder(state, larc, nc, bc, mc, x_max_cr, xmc, out.data() + (size_t)f * kFrame);
    }
    return out;
}

} // namespace

std::shared_ptr<const Port::AnnouncerRecordings> Port::AnnouncerRecordings::Read(const std::string& language, const std::string& rom, std::string& error) {
    AnnouncerSounds sounds;
    if (error = ReadAnnouncerSounds(language, rom, sounds); !error.empty()) return nullptr;
    auto recordings = std::make_shared<AnnouncerRecordings>();
    recordings->mLanguage = language;
    constexpr uint32_t kFirst[2] = { 0x3000, 0x2000 }; // the line numbers of fonts 5 and 6
    for (int f = 0; f < 2; f++) {
        const std::vector<uint8_t>&font = sounds.font[f], &bank = sounds.bank[f];
        const auto word = [&](size_t at) { return at + 4 <= font.size() ? Be32(font.data() + at) : 0; };
        const uint32_t effects = word(4);
        for (int i = 0; i < sounds.count[f]; i++) {
            const uint32_t header = word(effects + (size_t)i * 8);
            const uint32_t size = word(header) & 0xFFFFFF, at = word((size_t)header + 4);
            if (header == 0 || size <= kHeader || at > bank.size() || size > bank.size() - at) continue;
            std::vector<uint8_t> data(bank.begin() + at, bank.begin() + at + size);
            if (memcmp(data.data(), "MORT", 4) != 0) continue;
            const std::vector<int16_t> samples = Decode(data);
            if (std::none_of(samples.begin(), samples.end(), [](int16_t v) { return std::abs((int)v) > 500; })) continue; // a silent stand-in
            recordings->mLines[kFirst[f] + (uint32_t)i] = std::move(data);
        }
    }
    if (recordings->mLines.empty()) {
        error = "has no announcer";
        return nullptr;
    }
    return recordings;
}

std::vector<int16_t> Port::AnnouncerRecordings::Line(uint32_t id) const {
    const auto it = mLines.find(id);
    return it != mLines.end() ? Decode(it->second) : std::vector<int16_t>{};
}

double Port::AnnouncerRecordings::Seconds(uint32_t id) const {
    const auto it = mLines.find(id);
    return it != mLines.end() ? (double)Frames(it->second) * kFrame / kAnnouncerRecordingRate : 0;
}
