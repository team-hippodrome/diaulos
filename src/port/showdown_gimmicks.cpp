#include "showdown_gimmicks.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>

using nlohmann::json;

namespace {

constexpr float kGrownSize = 2.2f;
constexpr float kGrowsBy = 0.04f; // in a frame

struct Side {
    std::string way; // the simulator's word for what can be used, empty: nothing. (No Pokémon has two of them)
    bool armed = false;
    std::array<std::string, 4> zMoves, maxMoves;
    bool grown = false, maxed = false; // maxed: it has Max Moves already
    std::array<int, 2> mostHp{};       // as it is, and grown
    // the screen's
    float size = 1;
    int species = 0;
    bool shownGrown = false;
};
std::array<Side, 2> sSides;
bool sAny = false; // one has grown in this battle

std::string Upper(std::string text) {
    for (char& c : text) c = (char)toupper((unsigned char)c);
    return text;
}

} // namespace

namespace ShowdownGimmicks {

void Reset() {
    sSides = {};
    sAny = false;
}

void Ask(int at, const json& request, const std::function<std::string(const std::string&)>& name) {
    Side& side = sSides[at];
    side.way.clear();
    side.armed = false;
    side.maxed = false;
    side.zMoves = side.maxMoves = {};
    if (!request.is_object() || !request.contains("active")) return;
    const json& active = request["active"][0];
    if (active.value("canMegaEvo", false)) side.way = "mega";
    else if (active.contains("canUltraBurst") && !active["canUltraBurst"].is_null()) side.way = "ultra";
    else if (active.value("canDynamax", false)) side.way = "dynamax";
    else if (active.contains("canTerastallize") && active["canTerastallize"].is_string()) side.way = "terastallize";
    else if (active.contains("canZMove") && active["canZMove"].is_array()) {
        side.way = "zmove";
        for (size_t m = 0; m < 4 && m < active["canZMove"].size(); m++)
            if (const json& move = active["canZMove"][m]; move.is_object()) side.zMoves[m] = Upper(move.value("move", ""));
    }
    if (active.contains("maxMoves") && active["maxMoves"].is_object()) {
        side.maxed = !active.value("canDynamax", false);
        const json& moves = active["maxMoves"]["maxMoves"];
        for (size_t m = 0; m < 4 && m < moves.size(); m++) side.maxMoves[m] = name(moves[m].value("move", ""));
    }
}

std::string Command(int at, int slot) {
    const Side& side = sSides[at];
    if (!side.armed || slot < 0 || slot >= 4 || (side.way == "zmove" && side.zMoves[slot].empty())) return "";
    return " " + side.way;
}

void ComDecides(int at, int slot, bool attack, bool last, unsigned chance) {
    Side& side = sSides[at];
    const bool costsNothing = side.way == "mega" || side.way == "ultra";
    side.armed = !side.way.empty() && (costsNothing || (attack && (last || chance % 4 == 0)));
}

void SetGrown(int at, bool grown, int most) {
    sSides[at].mostHp[grown] = most;
    sSides[at].grown = grown;
    sAny |= grown;
}

} // namespace ShowdownGimmicks

extern "C" {

const char* Port_Gimmick_Label(int at, int* armed) {
    static const struct {
        const char *way, *label;
    } kLabels[] = { { "mega", "Mega Evolve" }, { "ultra", "Ultra Burst" }, { "zmove", "Z-Power" }, { "dynamax", "Dynamax" }, { "terastallize", "Terastallize" } };
    const Side& side = sSides[at & 1];
    *armed = side.armed;
    for (auto& entry : kLabels)
        if (side.way == entry.way) return entry.label;
    return nullptr;
}

int Port_Gimmick_Press(int at) {
    Side& side = sSides[at & 1];
    if (side.way.empty()) return 0;
    side.armed = !side.armed;
    return 1;
}

const unsigned char* Port_Gimmick_Key(void) {
    constexpr int kSize = PORT_GIMMICK_KEY;
    alignas(16) static const auto key = [] { // (an odd address would be a segment of the renderer's)
        std::array<unsigned char, kSize * kSize * 4> out{};
        for (int y = 0; y < kSize; y++) {
            for (int x = 0; x < kSize; x++) {
                const int edge = std::min({ x, y, kSize - 1 - x, kSize - 1 - y }), corner = std::min(x, kSize - 1 - x) + std::min(y, kSize - 1 - y);
                const bool bar = (y >= 5 && y < 8) || (y >= 16 && y < 19); // the letter's
                const bool letter = x >= 7 && x < 17 && y >= 5 && y < 19 && (bar || abs((x - 7) * 13 + (y - 5) * 9 - 117) <= 20);
                unsigned char* pixel = &out[(y * kSize + x) * 4];
                pixel[0] = pixel[1] = pixel[2] = letter || edge == 0 || corner == 2 ? 0x20 : edge == 1 ? 0xFF : (unsigned char)(0xE0 - y * 2);
                pixel[3] = corner < 2 ? 0 : 0xFF;
            }
        }
        return out;
    }();
    return key.data();
}

const char* Port_Gimmick_MoveName(int at, int slot) {
    const Side& side = sSides[at & 1];
    const std::string* name = side.maxed || (side.armed && side.way == "dynamax") ? &side.maxMoves[slot & 3] : side.armed && side.way == "zmove" ? &side.zMoves[slot & 3] : nullptr;
    return name != nullptr && !name->empty() ? name->c_str() : nullptr;
}

float Port_Gimmick_Grow(int at, int grown, int species, int* mostHp) {
    Side& side = sSides[at & 1];
    *mostHp = 0;
    if (!sAny) return 1;
    const float to = grown ? kGrownSize : 1;
    if (species != side.species) { // another Pokémon: nothing to watch grow
        side.species = species;
        side.size = to;
    }
    if (side.shownGrown != (grown != 0)) {
        side.shownGrown = grown != 0;
        *mostHp = side.mostHp[side.shownGrown];
    }
    side.size += std::clamp(to - side.size, -kGrowsBy, kGrowsBy);
    return side.size;
}

float Port_Gimmick_Size(int at) {
    return sSides[at & 1].size;
}

int Port_Gimmick_IsGrown(int at) {
    return sSides[at & 1].grown;
}
}
