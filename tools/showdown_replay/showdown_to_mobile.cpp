// Turns a Pokémon Showdown Gen 2 replay into a cart's Mobile Stadium data and a steering file
// (src/port/showdown_replay.cpp does the work; the game does the same when a replay is dropped onto its window).
//
// Usage: showdown_to_mobile <replay .html or .log> <cart save> [--hidden-power p2:Cloyster=Electric ...] [--seed 0x...]
//
// Writes <cart save>.mobile (the cart's Mobile Stadium data: one Battle Data team holding both trainers, their teams
// and the battle's commands; it replaces the file that is there) and <cart save>.mobile.steer. tools/screen_diff's
// `@mobile <file>` directive puts both next to a route's cart save. Build: cmake --build build --target showdown_to_mobile
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

#include "showdown_replay.h"

static uint32_t Crc32(const uint8_t* p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

int main(int argc, char** argv) {
    std::vector<std::string> positional, hiddenPower;
    bool haveSeed = false;
    uint32_t seed = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--hidden-power") && i + 1 < argc) {
            hiddenPower.push_back(argv[++i]);
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            seed = (uint32_t)strtoul(argv[++i], nullptr, 0);
            haveSeed = true;
        } else {
            positional.push_back(argv[i]);
        }
    }
    if (positional.size() != 2) {
        fprintf(stderr, "usage: %s <replay .html or .log> <cart save> [--hidden-power SIDE:SPECIES=TYPE] [--seed N]\n", argv[0]);
        return 2;
    }
    std::ifstream in(positional[0], std::ios::binary);
    if (!in) {
        fprintf(stderr, "cannot read %s\n", positional[0].c_str());
        return 1;
    }
    std::stringstream text;
    text << in.rdbuf();
    std::string log = ShowdownReplay::ExtractLog(text.str());
    if (log.empty()) {
        fprintf(stderr, "%s holds no Showdown battle log\n", positional[0].c_str());
        return 1;
    }
    ShowdownReplay::Result result;
    std::string error;
    if (!ShowdownReplay::Convert(log, haveSeed ? seed : ShowdownReplay::SeedOf(log), hiddenPower, result, error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    // the cart's Mobile Stadium file (transfer_pak.cpp): 0x40 header, Dld (team count, teams from 0x180), Ptp
    std::vector<uint8_t> blob(0x1000 + 0x220, 0);
    blob[0] = 1; // one team
    memcpy(blob.data() + 0x180, result.record.data(), result.record.size());
    uint8_t head[0x40] = {};
    const uint32_t words[4] = { 0x424D5350, 1, 0x1000, 0x220 };
    for (int i = 0; i < 4; i++)
        for (int b = 0; b < 4; b++) head[i * 4 + b] = (uint8_t)(words[i] >> (8 * b));
    uint32_t crc = Crc32(blob.data(), blob.size());
    for (int b = 0; b < 4; b++) head[0x14 + b] = (uint8_t)(crc >> (8 * b));
    std::ofstream mobile(positional[1] + ".mobile", std::ios::binary);
    mobile.write(reinterpret_cast<const char*>(head), sizeof head);
    mobile.write(reinterpret_cast<const char*>(blob.data()), (std::streamsize)blob.size());
    std::ofstream steer(positional[1] + ".mobile.steer", std::ios::binary);
    steer << result.steer;
    if (!mobile || !steer) {
        fprintf(stderr, "cannot write %s.mobile\n", positional[1].c_str());
        return 1;
    }
    printf("%s", result.summary.c_str());
    printf("%d command phases (%d turns)\n", result.phases, result.turns);
    for (const auto& w : result.warnings) printf("warning: %s\n", w.c_str());
    return 0;
}
