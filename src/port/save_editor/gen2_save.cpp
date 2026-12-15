// Pokémon Gold / Silver / Crystal saves for the launcher's Game Boy save editor; see gen2_save.h.
#include "gen2_save.h"
#include "gen2data.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>

namespace stadium_save::gen2 {

namespace g2 = gen2data;

const char* const BADGE_NAMES[16] = { "Zephyr", "Hive",    "Plain",   "Fog",     "Mineral", "Storm", "Glacier", "Rising",
                                      "Boulder", "Cascade", "Thunder", "Rainbow", "Soul",    "Marsh", "Volcano", "Earth" };

namespace {

constexpr size_t SIZE = 0x8000, NAME = 11;
constexpr int EGG = 0xFD;
const char* const STAT_KEYS[5] = { "hp", "atk", "def", "spd", "spc" };

// where things are (pret labels; see gen2_save.h)
struct Layout {
    size_t playerId, playerName, rivalName, hours, minutes, seconds, money, badges, tmhm, items, keyItems, balls, pcItems,
        curBox, party, dexCaught, dexSeen, activeBox, checksum, gameDataEnd;
    // the backup copy: pieces of the game data [from, to) and where each is kept, its checksum and check values
    struct Piece {
        size_t from, to, at;
    };
    Piece backup[5];
    int backupPieces;
    size_t backupChecksum, backupCheck1, backupCheck2;
};
constexpr size_t GAME_DATA = 0x2009, CHECK1 = 0x2008;
const Layout kGoldSilver = { 0x2009, 0x200B, 0x2021, 0x2053, 0x2055, 0x2056, 0x23DB, 0x23E4, 0x23E6, 0x241F, 0x2449,
                             0x2464, 0x247E, 0x2724, 0x288A, 0x2A4C, 0x2A6C, 0x2D6C, 0x2D69, 0x2D69,
                             { { 0x2009, 0x222F, 0x15C7 }, { 0x222F, 0x23D9, 0x3D96 }, { 0x23D9, 0x2856, 0x0C6B },
                               { 0x2856, 0x288A, 0x7E39 }, { 0x288A, 0x2D69, 0x10E8 } },
                             5, 0x7E6D, 0x7E38, 0x7E6F };
const Layout kCrystal = { 0x2009, 0x200B, 0x2021, 0x2052, 0x2054, 0x2055, 0x23DC, 0x23E5, 0x23E7, 0x2420, 0x244A,
                          0x2465, 0x247F, 0x2700, 0x2865, 0x2A27, 0x2A47, 0x2D10, 0x2D0D, 0x2B83,
                          { { 0x2009, 0x2B83, 0x1209 } },
                          1, 0x1F0D, 0x1208, 0x1F0F };
constexpr size_t BANK_BOX[14] = { 0x4000, 0x4450, 0x48A0, 0x4CF0, 0x5140, 0x5590, 0x59E0,
                                  0x6000, 0x6450, 0x68A0, 0x6CF0, 0x7140, 0x7590, 0x79E0 };
constexpr size_t BOX_BYTES = 0x44E; // (+2 padding)
constexpr size_t TMHM_SLOTS = 57;

long long Int(const json& v, long long dflt = 0) {
    try {
        return PyInt(v);
    } catch (...) {
        return dflt;
    }
}
long long Clamp(long long v, long long lo, long long hi) {
    return std::max(lo, std::min(hi, v));
}
unsigned Be(const uint8_t* d, int n) {
    unsigned v = 0;
    for (int i = 0; i < n; i++) v = v << 8 | d[i];
    return v;
}
void PutBe(uint8_t* d, int n, unsigned long long v) {
    for (int i = n - 1; i >= 0; i--, v >>= 8) d[i] = (uint8_t)v;
}

// a name: text, or {"text", "raw"} when the text does not give the same bytes back
json NameDecode(const uint8_t* d, size_t n = NAME) {
    std::string s = DecodeGb(d, n);
    size_t used = n;
    for (size_t i = 0; i < n; i++)
        if (d[i] == 0x50) {
            used = i + 1;
            break;
        }
    try {
        Bytes e = EncodeGb(s, n, 0x50);
        if (std::equal(e.begin(), e.begin() + used, d)) return s;
    } catch (const Error&) {
    }
    return json{ { "text", s }, { "raw", Hex(d, n) } };
}
// the bytes for a name, written up to its terminator (what follows stays, as the game leaves it)
Bytes NameEncode(const json& v, size_t n = NAME) {
    if (v.is_object()) {
        Bytes raw = FromHex(v.at("raw").get<std::string>());
        if (!v.contains("text") || v["text"] == json(DecodeGb(raw.data(), raw.size()))) return raw;
        return EncodeGb(v["text"].get<std::string>(), n, 0x50);
    }
    return EncodeGb(v.get<std::string>(), n, 0x50);
}
void PutName(uint8_t* d, const Bytes& b) {
    size_t n = b.size();
    for (size_t i = 0; i < b.size(); i++)
        if (b[i] == 0x50) {
            n = i + 1;
            break;
        }
    std::copy(b.begin(), b.begin() + n, d);
}

int StatExpTerm(long long se) {
    se = Clamp(se, 0, 65535);
    int r = (int)std::ceil(std::sqrt((double)se));
    while (r > 0 && (long long)(r - 1) * (r - 1) >= se) r--; // exact integer ceil(sqrt)
    while ((long long)r * r < se) r++;
    return std::min(r, 255) / 4;
}
int HpDv(const json& dvs) {
    return (int)((Int(dvs.value("atk", json(0))) & 1) << 3 | (Int(dvs.value("def", json(0))) & 1) << 2 |
                 (Int(dvs.value("spd", json(0))) & 1) << 1 | (Int(dvs.value("spc", json(0))) & 1));
}
// hp atk def spd sat sdf
void CalcStats(int dex, int level, const json& dvs, const json& se, int out[6]) {
    const g2::Base& b = g2::BASE[dex];
    const int base[6] = { b.hp, b.atk, b.def, b.spd, b.sat, b.sdf };
    const int dv[6] = { HpDv(dvs), (int)Int(dvs.value("atk", json(0))), (int)Int(dvs.value("def", json(0))),
                        (int)Int(dvs.value("spd", json(0))), (int)Int(dvs.value("spc", json(0))), (int)Int(dvs.value("spc", json(0))) };
    const char* sek[6] = { "hp", "atk", "def", "spd", "spc", "spc" };
    for (int k = 0; k < 6; k++) {
        long long v = ((base[k] + dv[k]) * 2 + StatExpTerm(Int(se.value(sek[k], json(0))))) * level / 100;
        out[k] = (int)std::min(999LL, v + (k == 0 ? level + 10 : 5));
    }
}
long long ExpForLevel(int dex, int level) {
    long long n = level, v;
    switch (g2::BASE[dex].growth) {
        case 0: v = n * n * n; break;
        case 1: v = n * n * n * 3 / 4 + 10 * n * n - 30; break;
        case 2: v = n * n * n * 3 / 4 + 20 * n * n - 70; break;
        case 3: v = n * n * n * 6 / 5 - 15 * n * n + 100 * n - 140; break;
        case 4: v = n * n * n * 4 / 5; break;
        default: v = n * n * n * 5 / 4; break;
    }
    return Clamp(v, 0, 0xFFFFFF);
}

// ---- Pokémon (box_struct / party_struct) ----

json MonDecode(const uint8_t* s, bool party, const uint8_t* ot, const uint8_t* nick, bool egg) {
    json m = json::object();
    m["species"] = SpeciesName(s[0])[0] ? json(SpeciesName(s[0])) : json(s[0]);
    m["egg"] = egg;
    m["item"] = s[1];
    json moves = json::array();
    for (int i = 0; i < 4; i++) {
        if (!s[2 + i]) {
            moves.push_back(nullptr);
            continue;
        }
        moves.push_back({ { "move", MoveName(s[2 + i])[0] ? json(MoveName(s[2 + i])) : json(s[2 + i]) },
                          { "pp", s[0x17 + i] & 0x3F }, { "pp_up", s[0x17 + i] >> 6 } });
    }
    m["moves"] = moves;
    m["ot_id"] = Be(s + 6, 2);
    m["exp"] = Be(s + 8, 3);
    json se = json::object();
    for (int k = 0; k < 5; k++) se[STAT_KEYS[k]] = Be(s + 0x0B + 2 * k, 2);
    m["stat_exp"] = se;
    m["dvs"] = { { "atk", s[0x15] >> 4 }, { "def", s[0x15] & 15 }, { "spd", s[0x16] >> 4 }, { "spc", s[0x16] & 15 } };
    m["happiness"] = s[0x1B];
    m["pokerus"] = s[0x1C];
    m["caught"] = Be(s + 0x1D, 2);
    m["level"] = s[0x1F];
    if (party) {
        m["status"] = s[0x20];
        m["hp"] = Be(s + 0x22, 2);
    }
    m["nickname"] = NameDecode(nick);
    m["ot_name"] = NameDecode(ot);
    Bytes raw(s, s + (party ? 48 : 32));
    raw.insert(raw.end(), ot, ot + NAME);
    raw.insert(raw.end(), nick, nick + NAME);
    m["_raw"] = Hex(raw);
    return m;
}

// structure (48 / 32 bytes) + OT name + nickname
Bytes MonEncode(const json& m, bool party) {
    const size_t ms = party ? 48 : 32;
    if (m.contains("_raw")) { // nobody changed it: its own bytes
        Bytes raw = FromHex(m["_raw"].get<std::string>());
        if (raw.size() == ms + 2 * NAME) {
            json again = MonDecode(raw.data(), party, raw.data() + ms, raw.data() + ms + NAME, m.value("egg", false));
            if (again == m) return raw;
        }
        if (raw.size() == 48 + 2 * NAME && !party) { // from the party into a box: the first 32 bytes
            json again = MonDecode(raw.data(), true, raw.data() + 48, raw.data() + 48 + NAME, m.value("egg", false));
            json mm = m;
            for (const char* k : { "status", "hp" }) mm.erase(k);
            again.erase("status"), again.erase("hp"), again.erase("_raw"), mm.erase("_raw");
            if (again == mm) {
                Bytes b(raw.begin(), raw.begin() + 32);
                b.insert(b.end(), raw.begin() + 48, raw.end());
                return b;
            }
        }
    }
    Bytes b(ms + 2 * NAME, 0);
    uint8_t* s = b.data();
    int dex = SpeciesLookup(m.at("species"));
    if (!dex) throw Error("unknown species");
    s[0] = (uint8_t)dex;
    s[1] = (uint8_t)Clamp(Int(m.value("item", json(0))), 0, 255);
    const json& moves = m.at("moves");
    for (int i = 0; i < 4 && i < (int)moves.size(); i++) {
        if (moves[i].is_null()) continue;
        int id = MoveLookup(moves[i].at("move"));
        if (!id) continue;
        s[2 + i] = (uint8_t)id;
        int up = (int)Clamp(Int(moves[i].value("pp_up", json(0))), 0, 3);
        int pp = (int)Clamp(Int(moves[i].value("pp", json(MaxPp(id, up)))), 0, 63);
        s[0x17 + i] = (uint8_t)(up << 6 | pp);
    }
    PutBe(s + 6, 2, (unsigned)Clamp(Int(m.value("ot_id", json(0))), 0, 65535));
    PutBe(s + 8, 3, (unsigned)Clamp(Int(m.value("exp", json(0))), 0, 0xFFFFFF));
    const json& se = m.at("stat_exp");
    for (int k = 0; k < 5; k++) PutBe(s + 0x0B + 2 * k, 2, (unsigned)Clamp(Int(se.value(STAT_KEYS[k], json(0))), 0, 65535));
    const json& dv = m.at("dvs");
    auto d = [&](const char* k) { return (int)Clamp(Int(dv.value(k, json(0))), 0, 15); };
    s[0x15] = (uint8_t)(d("atk") << 4 | d("def"));
    s[0x16] = (uint8_t)(d("spd") << 4 | d("spc"));
    s[0x1B] = (uint8_t)Clamp(Int(m.value("happiness", json(70))), 0, 255);
    s[0x1C] = (uint8_t)Clamp(Int(m.value("pokerus", json(0))), 0, 255);
    PutBe(s + 0x1D, 2, (unsigned)Clamp(Int(m.value("caught", json(0))), 0, 65535));
    int level = (int)Clamp(Int(m.at("level")), 1, 100);
    s[0x1F] = (uint8_t)level;
    if (party) {
        int st[6];
        CalcStats(dex, level, dv, se, st);
        s[0x20] = (uint8_t)Clamp(Int(m.value("status", json(0))), 0, 255);
        PutBe(s + 0x22, 2, (unsigned)Clamp(Int(m.value("hp", json(st[0]))), 0, st[0]));
        for (int k = 0; k < 6; k++) PutBe(s + 0x24 + 2 * k, 2, (unsigned)st[k]);
    }
    std::fill(b.begin() + ms, b.end(), 0x50);
    Bytes ot = NameEncode(m.at("ot_name")), nick = NameEncode(m.at("nickname"));
    std::copy(ot.begin(), ot.end(), b.begin() + ms);
    std::copy(nick.begin(), nick.end(), b.begin() + ms + NAME);
    return b;
}

struct MonList { // party: 6 of 48 bytes; box: 20 of 32 bytes
    size_t cap, ms, mons, ots, nicks;
    MonList(size_t c, size_t m) : cap(c), ms(m) {
        mons = 2 + c;
        ots = mons + c * m;
        nicks = ots + c * NAME;
    }
    json decode(const uint8_t* d) const {
        json out = json::array();
        size_t n = d[0] <= cap ? d[0] : 0;
        for (size_t i = 0; i < n; i++)
            out.push_back(MonDecode(d + mons + i * ms, ms == 48, d + ots + i * NAME, d + nicks + i * NAME, d[1 + i] == EGG));
        return out;
    }
    void encode(uint8_t* d, const json& list) const {
        if (list.size() > cap) throw Error("at most " + std::to_string(cap) + " Pokémon");
        size_t n = list.size();
        d[0] = (uint8_t)n;
        for (size_t i = 0; i < n; i++) {
            Bytes b = MonEncode(list[i], ms == 48);
            d[1 + i] = list[i].value("egg", false) ? EGG : b[0];
            std::copy(b.begin(), b.begin() + ms, d + mons + i * ms);
            PutName(d + ots + i * NAME, Bytes(b.begin() + ms, b.begin() + ms + NAME));
            PutName(d + nicks + i * NAME, Bytes(b.begin() + ms + NAME, b.end()));
        }
        d[1 + n] = 0xFF;
    }
};
const MonList kParty(6, 48), kBox(20, 32);

// ---- items ----

json ItemList(const uint8_t* d, size_t cap, bool quantities) {
    json out = json::array();
    size_t n = d[0] <= cap ? d[0] : 0;
    for (size_t i = 0; i < n; i++) {
        if (quantities) out.push_back({ { "item", d[1 + 2 * i] }, { "quantity", d[2 + 2 * i] } });
        else out.push_back({ { "item", d[1 + i] }, { "quantity", 1 } });
    }
    return out;
}
void ItemListEncode(uint8_t* d, const json& items, size_t cap, bool quantities) {
    if (items.size() > cap) throw Error("there is room for " + std::to_string(cap) + " items at most");
    d[0] = (uint8_t)items.size();
    size_t i = 0;
    for (; i < items.size(); i++) {
        uint8_t id = (uint8_t)Clamp(Int(items[i].at("item")), 1, 255);
        if (quantities) {
            d[1 + 2 * i] = id;
            d[2 + 2 * i] = (uint8_t)Clamp(Int(items[i].value("quantity", json(1))), 1, 99);
        } else {
            d[1 + i] = id;
        }
    }
    d[1 + (quantities ? 2 * i : i)] = 0xFF;
}

json Flags(const uint8_t* d) {
    json out = json::array();
    for (int dex = 1; dex <= 251; dex++)
        if (d[(dex - 1) >> 3] & (1 << ((dex - 1) & 7))) out.push_back(dex);
    return out;
}
void FlagsEncode(uint8_t* d, const std::set<int>& dexes) {
    memset(d, 0, 32);
    for (int dex : dexes)
        if (dex >= 1 && dex <= 251) d[(dex - 1) >> 3] |= (uint8_t)(1 << ((dex - 1) & 7));
}
std::set<int> DexSet(const json& list) {
    std::set<int> s;
    for (const json& x : list) s.insert((int)Int(x));
    return s;
}

const Layout& L(bool crystal) {
    return crystal ? kCrystal : kGoldSilver;
}

uint16_t Sum(const uint8_t* d, size_t from, size_t to) {
    unsigned s = 0;
    for (size_t i = from; i < to; i++) s += d[i];
    return (uint16_t)s;
}

} // namespace

// ---- tables ----

int SpeciesCount() {
    return 251;
}
const char* SpeciesName(int dex) {
    return dex >= 1 && dex <= 251 ? g2::SPECIES[dex] : "";
}
int SpeciesLookup(const json& v) {
    if (v.is_number_integer()) {
        int d = v.get<int>();
        return d >= 1 && d <= 251 ? d : 0;
    }
    if (!v.is_string()) return 0;
    std::string s = Upper(v.get<std::string>());
    for (int d = 1; d <= 251; d++)
        if (s == g2::SPECIES[d]) return d;
    return 0;
}
const char* MoveName(int id) {
    return id >= 1 && id <= 251 ? g2::MOVES[id] : "";
}
int MoveLookup(const json& v) {
    if (v.is_number_integer()) {
        int d = v.get<int>();
        return d >= 1 && d <= 251 ? d : 0;
    }
    if (!v.is_string()) return 0;
    std::string s = Upper(v.get<std::string>());
    for (int d = 1; d <= 251; d++)
        if (s == g2::MOVES[d]) return d;
    return 0;
}
const char* TypeName(int type) {
    return type >= 0 && type < 28 && g2::TYPES[type][0] ? g2::TYPES[type] : nullptr;
}
const char* MoveType(int id) {
    return id >= 1 && id <= 251 ? TypeName(g2::MOVE_DATA[id].type) : nullptr;
}
int MovePower(int id) {
    return id >= 1 && id <= 251 ? g2::MOVE_DATA[id].power : 0;
}
int MaxPp(int move, int ppUp) {
    int base = move >= 1 && move <= 251 ? g2::MOVE_DATA[move].pp : 0;
    return std::min(61, base + (base / 5) * ppUp);
}
void Types(int dex, const char** t1, const char** t2) {
    *t1 = *t2 = nullptr;
    if (dex < 1 || dex > 251) return;
    *t1 = TypeName(g2::BASE[dex].type1);
    *t2 = TypeName(g2::BASE[dex].type2);
}
const char* ItemName(int id) {
    if (id < 1 || id > 255) return "";
    const char* n = g2::ITEMS[id];
    return strcmp(n, "TERU-SAMA") == 0 || strcmp(n, "?") == 0 ? "" : n;
}
bool IsTmHm(int item) {
    return ItemPocket(item) == 3;
}
int ItemPocket(int item) {
    return item >= 1 && item <= 255 && ItemName(item)[0] ? g2::ITEM_POCKET[item] : -1;
}
const char* TmHmLabel(int slot) {
    static std::string labels[TMHM_SLOTS];
    if (slot < 0 || slot >= (int)TMHM_SLOTS) return "";
    if (labels[slot].empty()) {
        char b[8];
        snprintf(b, sizeof(b), slot < 50 ? "TM%02d" : "HM%02d", slot < 50 ? slot + 1 : slot - 49);
        labels[slot] = std::string(b) + " " + g2::MOVES[g2::TMHM_MOVES[slot]];
    }
    return labels[slot].c_str();
}
void StartingMoves(int dex, int level, int out[4]) {
    out[0] = out[1] = out[2] = out[3] = 0;
    if (dex < 1 || dex > 251) return;
    std::vector<int> known;
    for (int i = g2::LEARN_START[dex]; i < g2::LEARN_START[dex + 1]; i++) {
        const g2::Learn& l = g2::LEARN[i];
        if (l.level > level) break;
        if (std::find(known.begin(), known.end(), l.move) != known.end()) continue;
        if (known.size() == 4) known.erase(known.begin());
        known.push_back(l.move);
    }
    for (size_t i = 0; i < known.size(); i++) out[i] = known[i];
}

json MakeMonRequest(const json& r) {
    int dex = SpeciesLookup(r.at("species"));
    if (!dex) throw Error("choose a species");
    int level = (int)Clamp(Int(r.at("level")), 1, 100);
    json dvs = r.value("dvs", json{ { "atk", 15 }, { "def", 15 }, { "spd", 15 }, { "spc", 15 } });
    json se = r.value("stat_exp", json::object());
    for (const char* k : STAT_KEYS)
        if (!se.contains(k)) se[k] = 0;
    json moves = json::array();
    if (r.contains("moves"))
        for (const json& mv : r["moves"]) {
            int id = MoveLookup(mv.at("move"));
            if (!id || moves.size() == 4) continue;
            int up = (int)Clamp(Int(mv.value("pp_up", json(0))), 0, 3);
            moves.push_back({ { "move", g2::MOVES[id] }, { "pp", MaxPp(id, up) }, { "pp_up", up } });
        }
    while (moves.size() < 4) moves.push_back(nullptr);
    int st[6];
    CalcStats(dex, level, dvs, se, st);
    json nick = r.value("nickname", json(nullptr));
    if (nick.is_null() || TextOf(nick).empty()) nick = g2::SPECIES[dex];
    json m = { { "species", g2::SPECIES[dex] }, { "egg", r.value("egg", false) }, { "item", Int(r.value("item", json(0))) },
               { "moves", moves }, { "ot_id", Clamp(Int(r.value("ot_id", json(0))), 0, 65535) },
               { "exp", ExpForLevel(dex, level) }, { "stat_exp", se }, { "dvs", dvs },
               { "happiness", Clamp(Int(r.value("happiness", json(70))), 0, 255) },
               { "pokerus", Int(r.value("pokerus", json(0))) }, { "caught", Int(r.value("caught", json(0))) },
               { "level", level }, { "status", 0 }, { "hp", st[0] }, { "nickname", nick },
               { "ot_name", r.value("ot_name", json("GOLD")) } };
    std::vector<std::string> warnings;
    for (const char* k : { "nickname", "ot_name" }) { // the names must fit the Game Boy alphabet and size
        size_t limit = k[0] == 'n' ? 11 : 8;
        std::string err;
        if (!GbEncodable(TextOf(m[k]), limit, &err)) throw Error(err);
    }
    bool any = false;
    for (const json& mv : moves) any |= !mv.is_null();
    if (!any) warnings.push_back("a Pokémon without moves cannot battle");
    json info = json::object();
    const char* keys[6] = { "hp", "atk", "def", "spd", "sat", "sdf" };
    for (int k = 0; k < 6; k++) info[keys[k]] = st[k];
    m["_info"] = { { "stats", info } };
    return json{ { "mon", m }, { "warnings", warnings } };
}

// ---- the save ----

Save::Save(Bytes bytes, bool isCrystal) : data(std::move(bytes)), crystal(isCrystal) {
    if (data.size() != SIZE) {
        throw Error("a Gold/Silver/Crystal save is " + std::to_string(SIZE) + " bytes, got " + std::to_string(data.size()));
    }
}

bool Save::MainValid() const {
    const Layout& l = L(crystal);
    const uint8_t* d = data.data();
    return d[CHECK1] == 0x63 && d[l.checksum + 2] == 0x7F &&
           Sum(d, GAME_DATA, l.gameDataEnd) == (d[l.checksum] | d[l.checksum + 1] << 8);
}

void Save::FixChecksums() {
    const Layout& l = L(crystal);
    uint8_t* d = data.data();
    const uint16_t s = Sum(d, GAME_DATA, l.gameDataEnd);
    d[l.checksum] = (uint8_t)s;
    d[l.checksum + 1] = (uint8_t)(s >> 8);
    // the backup copy (what the game writes after its main save), when the cartridge has one
    if (d[l.backupCheck1] == 0x63 && d[l.backupCheck2] == 0x7F) {
        for (int i = 0; i < l.backupPieces; i++) {
            const Layout::Piece& p = l.backup[i];
            std::copy(d + p.from, d + p.to, d + p.at);
        }
        d[l.backupChecksum] = (uint8_t)s;
        d[l.backupChecksum + 1] = (uint8_t)(s >> 8);
    }
}

json Save::ToDict() const {
    const Layout& l = L(crystal);
    const uint8_t* d = data.data();
    const int cur = d[l.curBox] < 14 ? d[l.curBox] : 0;
    json boxes = json::array();
    for (int i = 0; i < 14; i++) boxes.push_back(kBox.decode(d + (i == cur ? l.activeBox : BANK_BOX[i])));
    json tmhm = json::array();
    for (size_t i = 0; i < TMHM_SLOTS; i++) tmhm.push_back(d[l.tmhm + i]);
    unsigned badges = d[l.badges] | d[l.badges + 1] << 8;
    return json{
        { "format", "pokemon-gen2-sav" }, { "crystal", crystal }, { "valid", MainValid() },
        { "trainer", { { "name", NameDecode(d + l.playerName) }, { "rival", NameDecode(d + l.rivalName) },
                       { "id", Be(d + l.playerId, 2) }, { "money", Be(d + l.money, 3) }, { "badges", badges },
                       { "playtime", { { "hours", Be(d + l.hours, 2) }, { "minutes", d[l.minutes] }, { "seconds", d[l.seconds] } } } } },
        { "pokedex", { { "owned", Flags(d + l.dexCaught) }, { "seen", Flags(d + l.dexSeen) } } },
        { "bag", ItemList(d + l.items, 20, true) },
        { "key_items", ItemList(d + l.keyItems, 25, false) },
        { "balls", ItemList(d + l.balls, 12, true) },
        { "tmhm", tmhm },
        { "pc_items", ItemList(d + l.pcItems, 50, true) },
        { "party", kParty.decode(d + l.party) },
        { "current_box", cur },
        { "boxes", boxes },
    };
}

Save& Save::Apply(const json& base, const json& edited) {
    const Layout& l = L(crystal);
    uint8_t* d = data.data();
    const json &bt = base.at("trainer"), &et = edited.at("trainer");
    for (auto [key, off] : { std::pair<const char*, size_t>{ "name", l.playerName }, { "rival", l.rivalName } }) {
        if (et.at(key) != bt.at(key)) PutName(d + off, NameEncode(et[key], 8));
    }
    if (et.at("id") != bt.at("id")) PutBe(d + l.playerId, 2, (unsigned)Clamp(Int(et["id"]), 0, 65535));
    if (et.at("money") != bt.at("money")) PutBe(d + l.money, 3, (unsigned)Clamp(Int(et["money"]), 0, 999999));
    if (et.at("badges") != bt.at("badges")) {
        unsigned b = (unsigned)Int(et["badges"]) & 0xFFFF;
        d[l.badges] = (uint8_t)b;
        d[l.badges + 1] = (uint8_t)(b >> 8);
    }
    for (auto [key, off] : { std::pair<const char*, size_t>{ "owned", l.dexCaught }, { "seen", l.dexSeen } }) {
        if (DexSet(edited.at("pokedex").at(key)) != DexSet(base.at("pokedex").at(key)))
            FlagsEncode(d + off, DexSet(edited["pokedex"][key]));
    }
    if (edited.at("bag") != base.at("bag")) ItemListEncode(d + l.items, edited["bag"], 20, true);
    if (edited.at("key_items") != base.at("key_items")) ItemListEncode(d + l.keyItems, edited["key_items"], 25, false);
    if (edited.at("balls") != base.at("balls")) ItemListEncode(d + l.balls, edited["balls"], 12, true);
    if (edited.at("pc_items") != base.at("pc_items")) ItemListEncode(d + l.pcItems, edited["pc_items"], 50, true);
    if (edited.at("tmhm") != base.at("tmhm"))
        for (size_t i = 0; i < TMHM_SLOTS; i++) d[l.tmhm + i] = (uint8_t)Clamp(Int(edited["tmhm"][i]), 0, 99);
    if (edited.at("party") != base.at("party")) {
        if (edited["party"].empty()) throw Error("the party needs at least one Pokémon");
        kParty.encode(d + l.party, edited["party"]);
    }
    const int cur = d[l.curBox] < 14 ? d[l.curBox] : 0;
    for (int i = 0; i < 14; i++) {
        if (edited.at("boxes")[i] == base.at("boxes")[i]) continue;
        // the current box is also the game's working copy (sBox); every save copies it to its bank box (SaveBox), and
        // Stadium 2 reads the bank boxes only, so both are written
        kBox.encode(d + BANK_BOX[i], edited["boxes"][i]);
        if (i == cur) std::copy(d + BANK_BOX[i], d + BANK_BOX[i] + BOX_BYTES, d + l.activeBox);
    }
    // a Pokémon that arrives counts as seen and caught, as after a trade
    auto dexes = [](const json& dump) {
        std::set<int> s;
        auto add = [&](const json& list) {
            for (const json& m : list)
                if (!m.value("egg", false)) s.insert(SpeciesLookup(m.at("species")));
        };
        add(dump.at("party"));
        for (const json& b : dump.at("boxes")) add(b);
        return s;
    };
    std::set<int> now = dexes(edited), before = dexes(base);
    std::set<int> arrived;
    for (int x : now)
        if (!before.count(x)) arrived.insert(x);
    if (!arrived.empty()) {
        for (size_t off : { l.dexCaught, l.dexSeen }) {
            std::set<int> s = DexSet(Flags(d + off));
            s.insert(arrived.begin(), arrived.end());
            FlagsEncode(d + off, s);
        }
    }
    FixChecksums();
    return *this;
}

std::string CartKind(const std::string& romPath) {
    std::ifstream f(std::filesystem::u8path(romPath), std::ios::binary);
    char head[0x150] = {};
    if (!f.read(head, sizeof(head))) return "";
    // western cartridges only: Japanese (destination 0, game code ...J) and Korean (...K) saves lay out differently
    if (head[0x14A] == 0 || head[0x142] == 'J' || head[0x142] == 'K') return "";
    std::string t(head + 0x134, head + 0x143);
    if (t.find("PM_CRYSTAL") != std::string::npos) return "crystal";
    if (t.find("POKEMON_GLD") != std::string::npos) return "gold";
    if (t.find("POKEMON_SLV") != std::string::npos) return "silver";
    return "";
}

} // namespace stadium_save::gen2
