// Pokémon Showdown Gen 2 replays in Mobile Stadium's Watch Battle.
//
// Convert() turns a Showdown battle log into a Battle Data team record, the game's own battle playback: the two teams,
// the seed of the battle's random numbers and one command byte per command phase (fragment 79 playback,
// D_841951F0[0x9C2] == 2; high nibble 1P, low nibble 2P: 0-3 a move slot, 4 + row a switch, F nothing asked). The game
// replays the commands; Showdown's random rolls are not the game's, so it also writes a steering file that tells
// replay_steer.c what each roll has to give. The record holds 103 command phases; the steering file repeats every
// phase's commands (C lines) so battles run up to the game's phase counter limit of 255. A record brings the Pokémon
// the log showed (part byte 0x1D3 = how many, order bytes from 0x1D4: 73C80.c; retail records hold 3 order bytes and
// a zero there).
//
// Showdown only reveals what was used: unrevealed moves are left empty and unrevealed items are none (except the
// signature items below, which never show in a log). Levels come from the log (100 when it names none), DVs and Stat
// Exp are the maximum (Showdown's Gen 2 defaults), happiness 255 (Return) and every move has 3 PP Ups. A Hidden
// Power's type is the first of kHpPreference that gives every effectiveness message the log shows, and its DVs are
// the highest that give that type. Species, move, item and type data: tools/showdown_replay/gen2.tsv (pret/pokecrystal).
//
// The game side (dropping a replay onto the window, Battle Data, steering lookup) is showdown_replay_game.cpp.
#include "showdown_replay.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <cstdlib>
#include <mutex>
#include <set>
#include <sstream>
#include <unordered_map>

#include "showdown_gen2_tsv.h" // kShowdownGen2Tsv: tools/showdown_replay/gen2.tsv (CMakeLists.txt)
#include "showdown_trainer_portraits_tsv.h" // kShowdownTrainerPortraitsTsv: tools/showdown_replay/trainer_portraits.tsv

namespace ShowdownReplay {
namespace {

constexpr int kCommandSlots = 103; // the record's command bytes (+4 .. +0x6A); +0x6B holds how many were played
constexpr int kMaxPhases = 255;    // D_8419527C stops at 255 (Battle_UpdatePhase)
constexpr int kNone = 0xF;         // command nibble of a side the game does not ask (locked into a move, no replacement)

// Hidden Power type n = (Attack DV & 3) << 2 | (Defense DV & 3), in this order (pret/pokecrystal HiddenPowerDamage)
const char* const kHpTypes[16] = { "FIGHTING", "FLYING", "POISON", "GROUND", "ROCK",  "BUG",      "GHOST",   "STEEL",
                                   "FIRE",     "WATER",  "GRASS",  "ELECTRIC", "PSYCHIC", "ICE",   "DRAGON", "DARK" };
// the order a Hidden Power type is guessed in when the log allows several (the usual Gen 2 choices first)
const char* const kHpPreference[16] = { "ICE",    "ELECTRIC", "GRASS", "FIRE",  "BUG",   "WATER",   "FIGHTING", "GROUND",
                                        "ROCK",   "FLYING",   "DARK",  "GHOST", "PSYCHIC", "STEEL", "DRAGON",   "POISON" };
const std::map<std::string, std::string> kMoveAliases = { { "FEINTATTACK", "FAINTATTACK" }, { "HIGHJUMPKICK", "HIJUMPKICK" },
                                                          { "VISEGRIP", "VICEGRIP" },       { "PSYCHIC", "PSYCHICM" },
                                                          { "SMELLINGSALT", "SMELLINGSALTS" } };
// items a Pokémon holds when the log never shows one: the ones it is only ever used with
const std::map<std::string, std::string> kSignatureItems = {
    { "MAROWAK", "Thick Club" }, { "CUBONE", "Thick Club" }, { "PIKACHU", "Light Ball" }, { "FARFETCHD", "Stick" }
};
const std::set<std::string> kProtectMoves = { "Protect", "Detect", "Endure" };
const std::set<std::string> kRampageMoves = { "Outrage", "Thrash", "Petal Dance" };
// random outcomes the steering does not force yet: the replay may drift after one of these
const std::map<std::string, std::string> kUnsteered = {
    { "Present", "Present's power" },         { "Magnitude", "Magnitude's power" },   { "Psywave", "Psywave's damage" },
    { "Metronome", "Metronome's move" },      { "Encore", "Encore's length" },       { "Disable", "Disable's length" },
    { "Bide", "Bide's length" },              { "Spite", "Spite's PP loss" },        { "Wrap", "Wrap's length" },
    { "Bind", "Bind's length" },              { "Fire Spin", "Fire Spin's length" }, { "Whirlpool", "Whirlpool's length" },
    { "Clamp", "Clamp's length" },            { "Beat Up", "Beat Up's damage" },     { "Triple Kick", "Triple Kick's hits" }
};
// experience at level n (pret/pokecrystal GrowthRates: a/b n^3 + c n^2 + d n + e)
struct Growth {
    int a, b, c, d, e;
};
const std::map<std::string, Growth> kGrowth = {
    { "GROWTH_MEDIUM_FAST", { 1, 1, 0, 0, 0 } },  { "GROWTH_SLIGHTLY_FAST", { 3, 4, 10, 0, -30 } },
    { "GROWTH_SLIGHTLY_SLOW", { 3, 4, 20, 0, -70 } }, { "GROWTH_MEDIUM_SLOW", { 6, 5, -15, 100, -140 } },
    { "GROWTH_FAST", { 4, 5, 0, 0, 0 } },         { "GROWTH_SLOW", { 5, 4, 0, 0, 0 } },
};
// Gen 2 gender: female when the Attack DV is at most this (pret/pokecrystal GetGender); 99 = fixed or genderless
const std::map<std::string, int> kMaxFemaleAtk = { { "GENDER_F0", -1 }, { "GENDER_F12_5", 1 }, { "GENDER_F25", 3 },
                                                   { "GENDER_F50", 7 }, { "GENDER_F75", 11 },  { "GENDER_F100", 15 },
                                                   { "GENDER_UNKNOWN", 99 } };

struct Species {
    int id;
    std::string name, growth, gender, type1, type2;
};
struct Move {
    int id, pp, power, chance;
    std::string name, type, effect;
};
struct Data {
    std::unordered_map<std::string, Species> species;
    std::unordered_map<std::string, Move> moves;
    std::unordered_map<std::string, int> items;
    std::map<std::pair<std::string, std::string>, double> chart;
};

// a trainer picture of ROM archive 0xF (func_8004E0F0): file 64 expression 1, the male player picture the game shows
// for a rental team, unless the replay's Showdown avatar has a Stadium 2 counterpart
struct Portrait {
    int file = 64, expression = 1;
};
struct PortraitData {
    std::unordered_map<std::string, std::string> avatars; // Showdown's numbered and short avatar names -> sprite names
    std::unordered_map<std::string, Portrait> portraits;  // sprite name (no -genN... suffix) -> picture
};

std::string Key(const std::string& name) {
    std::string out;
    for (unsigned char c : name) {
        if (c >= 'a' && c <= 'z') out += (char)(c - 32);
        else if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) out += (char)c;
    }
    return out;
}

std::vector<std::string> Split(const std::string& s, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    for (;;) {
        size_t p = s.find(sep, start);
        out.push_back(s.substr(start, p == std::string::npos ? std::string::npos : p - start));
        if (p == std::string::npos) return out;
        start = p + 1;
    }
}

std::string Strip(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

bool StartsWith(const std::string& s, const char* p) {
    return s.compare(0, strlen(p), p) == 0;
}

bool Contains(const std::string& s, const char* p) {
    return s.find(p) != std::string::npos;
}

const Data& GetData() {
    static Data data;
    static std::once_flag once;
    std::call_once(once, [] {
        std::istringstream in(kShowdownGen2Tsv);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            if (line.back() == '\r') line.pop_back();
            auto f = Split(line, '\t');
            if (f[0] == "species" && f.size() >= 7) {
                data.species[Key(f[2])] = Species{ atoi(f[1].c_str()), f[2], f[3], f[4], f[5], f[6] };
            } else if (f[0] == "move" && f.size() >= 8) {
                data.moves[Key(f[2])] =
                    Move{ atoi(f[1].c_str()), atoi(f[3].c_str()), atoi(f[5].c_str()), atoi(f[7].c_str()), f[2], f[4], f[6] };
            } else if (f[0] == "item" && f.size() >= 3) {
                data.items[Key(f[2])] = atoi(f[1].c_str());
            } else if (f[0] == "matchup" && f.size() >= 4) {
                data.chart[{ f[1], f[2] }] = f[3] == "SUPER_EFFECTIVE" ? 2.0 : f[3] == "NOT_VERY_EFFECTIVE" ? 0.5 : 0.0;
            }
        }
    });
    return data;
}

const PortraitData& GetPortraitData() {
    static PortraitData data;
    static std::once_flag once;
    std::call_once(once, [] {
        std::istringstream in(kShowdownTrainerPortraitsTsv);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            if (line.back() == '\r') line.pop_back();
            auto f = Split(line, '\t');
            if (f[0] == "avatar" && f.size() >= 3) {
                data.avatars[f[1]] = f[2];
            } else if (f[0] == "portrait" && f.size() >= 4) {
                data.portraits[f[1]] = Portrait{ atoi(f[2].c_str()), atoi(f[3].c_str()) };
            }
        }
    });
    return data;
}

// The picture for a |player| line's avatar: "169" (a numbered avatar), "camper", "acetrainer-gen4dp", "#monai" (a
// custom avatar of the Showdown server, which only it can show)
Portrait PortraitOf(const std::string& avatar) {
    const PortraitData& data = GetPortraitData();
    std::string a;
    for (unsigned char c : avatar)
        if (!isspace(c)) a += (char)tolower(c);
    auto alias = data.avatars.find(a);
    if (alias != data.avatars.end()) a = alias->second;
    auto it = data.portraits.find(a);
    if (it == data.portraits.end()) it = data.portraits.find(a.substr(0, a.find('-')));
    return it != data.portraits.end() ? it->second : Portrait{};
}

// Game Boy characters (0x50-terminated, padded with 0x50)
void GbText(const std::string& s, uint8_t* out, size_t size) {
    size_t n = 0;
    for (unsigned char ch : s) {
        int c = -1;
        if (ch >= 'A' && ch <= 'Z') c = 0x80 + ch - 'A';
        else if (ch >= 'a' && ch <= 'z') c = 0xA0 + ch - 'a';
        else if (ch >= '0' && ch <= '9') c = 0xF6 + ch - '0';
        else if (ch == ' ') c = 0x7F;
        else if (ch == '?') c = 0xE6;
        else if (ch == '!') c = 0xE7;
        else if (ch == '.') c = 0xE8;
        else if (ch == '-') c = 0xE3;
        if (c >= 0 && n < size - 1) out[n++] = (uint8_t)c;
    }
    while (n < size) out[n++] = 0x50;
}

// The species' own name in Game Boy characters, as Gold/Silver/Crystal spell it (pokecrystal's names: the table's
// constants are its ids, so the five with punctuation are spelled out here)
void GbSpeciesName(const std::string& id, uint8_t* out, size_t size) {
    std::string text = id;
    int last = -1; // a symbol GbText has no ASCII for
    if (id == "NIDORAN_F") text = "NIDORAN", last = 0xF5;      // ♀
    else if (id == "NIDORAN_M") text = "NIDORAN", last = 0xEF; // ♂
    else if (id == "MR__MIME") text = "MR.MIME";
    else if (id == "HO_OH") text = "HO-OH";
    GbText(text, out, size);
    if (id == "FARFETCH_D") {
        GbText("FARFETCH", out, size);
        out[8] = 0xE0; // '
        out[9] = 0x83; // D
    } else if (last >= 0) {
        size_t n = 0;
        while (n < size - 1 && out[n] != 0x50) n++;
        if (n < size - 1) out[n] = (uint8_t)last;
    }
}

size_t Utf8Length(const std::string& s) {
    size_t n = 0;
    for (unsigned char c : s) n += (c & 0xC0) != 0x80;
    return n;
}

uint32_t Crc32(const uint8_t* p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

void Put16(uint8_t* p, uint32_t v) {
    p[0] = v & 0xFF;
    p[1] = (v >> 8) & 0xFF;
}
void Put32(uint8_t* p, uint32_t v) {
    Put16(p, v & 0xFFFF);
    Put16(p + 2, v >> 16);
}

// Showdown's HP field ("53/100", "0 fnt", "250/383 par", older logs "62/100y") as Showdown's percentage
int HpPercent(const std::string& field) {
    unsigned long h = 0, m = 0;
    const char* p = field.c_str();
    char* end;
    h = strtoul(p, &end, 10);
    if (*end != '/') return (int)h;
    m = strtoul(end + 1, &end, 10);
    if (m == 100 || m == 0) return (int)h;
    unsigned long pc = (100 * h + m - 1) / m;
    return pc == 100 && h < m ? 99 : (int)pc;
}

std::string Title(const std::string& upper) {
    std::string s = upper;
    for (size_t i = 1; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

struct Mon {
    std::string side, name, species, gender;
    int level = 100;
    std::vector<std::string> moves;
    std::string item;       // what it held at the start of the battle (empty: none or not revealed)
    bool itemKnown = false; // its starting item is known (an item, or nothing because it stole one)
    std::string hpType;
    std::vector<std::pair<Mon*, std::string>> hpEvidence; // (target, effectiveness) of its Hidden Powers

    int Use(const std::string& move, std::vector<std::string>& warnings) {
        auto it = std::find(moves.begin(), moves.end(), move);
        if (it != moves.end()) return (int)(it - moves.begin());
        if (moves.size() == 4) {
            warnings.push_back(side + " " + species + " used a fifth move (" + move + "): ignored");
            return 0;
        }
        moves.push_back(move);
        return (int)moves.size() - 1;
    }
    void RevealItem(const std::string& it) {
        if (!itemKnown) {
            item = it;
            itemKnown = true;
        }
    }
};

// what the log shows of one side's action in one command phase; -1 / empty: not steered
struct Action {
    int turn = 0;
    std::string move;
    std::map<std::string, std::string> v;
    Mon* target = nullptr;
    Mon* hpUser = nullptr;
    bool Has(const char* k) const { return v.count(k) != 0; }
    void Set(const char* k, int x) { v[k] = std::to_string(x); }
    void SetDefault(const char* k, int x) {
        if (!Has(k)) Set(k, x);
    }
};

struct ConvertError {
    std::string what;
};

class Replay {
  public:
    explicit Replay(const Data& d) : mData(d) {}

    std::map<std::string, std::string> names;
    std::map<std::string, std::string> avatars; // the |player| lines' avatars (trainer sprites)
    std::map<std::string, std::vector<std::unique_ptr<Mon>>> teams;
    std::vector<std::array<int, 2>> phases;
    std::vector<std::string> labels;
    std::map<std::pair<int, std::string>, Action> actions;
    std::map<int, std::string> orders;
    std::vector<std::string> warnings;
    int turn = 0;

    const Move& GetMove(const std::string& name) {
        std::string k = Key(name);
        auto a = kMoveAliases.find(k);
        if (a != kMoveAliases.end()) k = a->second;
        auto it = mData.moves.find(k);
        if (it == mData.moves.end()) throw ConvertError{ "unknown move " + name };
        return it->second;
    }

    const Species& SpeciesOf(const Mon& m) {
        auto it = mData.species.find(Key(m.species));
        if (it == mData.species.end()) throw ConvertError{ "unknown species " + m.species };
        return it->second;
    }

    int Row(const Mon* m) {
        auto& t = teams[m->side];
        for (size_t i = 0; i < t.size(); i++)
            if (t[i].get() == m) return (int)i;
        return 0;
    }

    void Run(const std::vector<std::string>& lines) {
        bool gen = false;
        for (const auto& line : lines) {
            auto f = Split(line, '|');
            if (f.size() < 2) continue;
            const std::string& tag = f[1];
            if (tag == "gen") {
                gen = true;
                int g = f.size() > 2 ? atoi(f[2].c_str()) : 0;
                if (g != 2) {
                    throw ConvertError{ "a Gen " + std::to_string(g) +
                                        " battle (Stadium 2 plays Gen 2)" };
                }
            } else if (tag == "player" && f.size() > 3 && !f[3].empty()) {
                names[f[2]] = f[3];
                if (f.size() > 4 && !f[4].empty()) avatars[f[2]] = f[4];
            } else if (tag == "turn") {
                EndTurn(false);
                turn = f.size() > 2 ? atoi(f[2].c_str()) : turn + 1;
                mTurn = std::make_unique<TurnState>();
                mTurn->phase = NewPhase("turn " + std::to_string(turn), -1, -1);
            } else if (tag == "win" || tag == "tie") {
                break;
            } else {
                Line(tag, f, line);
            }
        }
        EndTurn(true);
        // a last turn in which nothing was chosen (a forfeit or a timer loss)
        while (!phases.empty() && phases.back()[0] == 0 && phases.back()[1] == 0) {
            int last = (int)phases.size() - 1;
            bool any = false;
            for (auto& kv : actions)
                if (kv.first.first == last) any = true;
            if (any) break;
            phases.pop_back();
            labels.pop_back();
        }
        if (!gen) warnings.push_back("the log names no generation (expected |gen|2)");
    }

    void GuessHiddenPower(Mon& m) {
        if (!m.hpType.empty()) return;
        std::vector<std::string> fits;
        for (const char* ty : kHpPreference) {
            bool ok = true;
            for (auto& ev : m.hpEvidence)
                if (ev.first != nullptr && Effectiveness(ty, *ev.first) != ev.second) ok = false;
            if (ok) fits.push_back(ty);
        }
        if (fits.empty()) {
            warnings.push_back(m.side + " " + m.species + ": no Hidden Power type gives the log's messages, using Ice");
            fits.push_back("ICE");
        }
        m.hpType = fits[0];
        if (fits.size() > 1 && !m.hpEvidence.empty()) {
            std::string list;
            for (size_t i = 0; i < fits.size() && i < 6; i++) list += (i ? "/" : "") + Title(fits[i]);
            warnings.push_back(m.side + " " + m.species + ": Hidden Power could be " + list + "; using " + Title(fits[0]));
        }
    }

  private:
    struct TurnState {
        int phase = 0;
        std::string first, actor, bp;
        std::set<std::string> fainted, fromCant, rampMoved;
        std::map<std::string, int> pending;
        std::pair<std::string, std::string> lastMove;
    };
    struct Rampage {
        Action* first;
        int turns;
        std::string move;
    };

    const Data& mData;
    std::map<std::pair<std::string, std::string>, Mon*> mByName;
    std::map<std::string, Mon*> mActive;
    std::set<std::string> mFrozen;
    std::map<std::string, Rampage> mRampage;
    std::unique_ptr<TurnState> mTurn;
    int mCur = 0;

    static std::string Other(const std::string& side) { return side == "p1" ? "p2" : "p1"; }

    std::string Effectiveness(const std::string& ty, const Mon& target) {
        const Species& sp = SpeciesOf(target);
        double mult = 1.0;
        std::set<std::string> types = { sp.type1, sp.type2 };
        for (auto& d : types) {
            auto it = mData.chart.find({ ty, d });
            if (it != mData.chart.end()) mult *= it->second;
        }
        return mult == 0 ? "immune" : mult > 1 ? "se" : mult < 1 ? "nve" : "normal";
    }

    Mon* GetMon(const std::string& ident, const std::string* details) {
        auto colon = ident.find(':');
        if (colon == std::string::npos) throw ConvertError{ "unknown Pokemon " + ident };
        std::string side = ident.substr(0, 2), nick = Strip(ident.substr(colon + 1));
        auto k = std::make_pair(side, nick);
        auto it = mByName.find(k);
        if (it != mByName.end()) return it->second;
        if (details == nullptr) throw ConvertError{ "unknown Pokemon " + ident };
        auto m = std::make_unique<Mon>();
        m->side = side;
        m->name = nick;
        auto parts = Split(*details, ',');
        m->species = Strip(parts[0]);
        for (size_t i = 1; i < parts.size(); i++) {
            std::string p = Strip(parts[i]);
            if ((p == "M" || p == "F") && m->gender.empty()) m->gender = p;
            if (p.size() > 1 && p[0] == 'L' && p.find_first_not_of("0123456789", 1) == std::string::npos &&
                m->level == 100) {
                m->level = atoi(p.c_str() + 1);
            }
        }
        Mon* raw = m.get();
        mByName[k] = raw;
        teams[side].push_back(std::move(m));
        if (teams[side].size() > 6) throw ConvertError{ side + " has more than 6 Pokemon" };
        return raw;
    }

    Mon* Active(const std::string& side) {
        auto it = mActive.find(side);
        return it == mActive.end() ? nullptr : it->second;
    }

    Action& Act(const std::string& side) {
        Action& a = actions[{ mCur, side }];
        if (a.turn == 0) a.turn = turn;
        return a;
    }

    int NewPhase(const std::string& label, int p1, int p2) {
        phases.push_back({ p1, p2 });
        labels.push_back(label);
        mCur = (int)phases.size() - 1;
        return mCur;
    }

    void EndRampage(const std::string& side) {
        auto it = mRampage.find(side);
        if (it == mRampage.end()) return;
        if (it->second.turns >= 2) it->second.first->Set("ramp", std::min(it->second.turns - 1, 2));
        mRampage.erase(it);
    }

    void StartAction(TurnState& t, const std::string& side) {
        t.actor = side;
        if (t.first.empty()) t.first = side;
    }

    void EndTurn(bool final) {
        if (!mTurn) return;
        TurnState& t = *mTurn;
        auto& cmd = phases[t.phase];
        for (int i = 0; i < 2; i++)
            if (cmd[i] < 0) cmd[i] = 0; // a side that fainted before it could act still chose something: its first slot
        auto isSwitch = [](int c) { return c >= 4 && c < 10; };
        if (!t.first.empty() && !isSwitch(cmd[0]) && !isSwitch(cmd[1])) orders[t.phase] = t.first;
        for (const char* s : { "p1", "p2" })
            if (!t.rampMoved.count(s)) EndRampage(s);
        if ((!t.pending.empty() || !t.fainted.empty()) && !final) {
            warnings.push_back("turn " + std::to_string(turn) + ": a faint without a replacement");
        }
        mTurn.reset();
    }

    static std::string ItemFrom(const std::string& frm) {
        return Strip(frm.substr(frm.find("item:") + 5));
    }

    static bool Has(const std::vector<std::string>& f, const char* s) {
        return std::find(f.begin(), f.end(), s) != f.end();
    }

    void Line(const std::string& tag, const std::vector<std::string>& f, const std::string& raw) {
        std::string side;
        if (f.size() > 2 && (StartsWith(f[2], "p1") || StartsWith(f[2], "p2"))) side = f[2].substr(0, 2);
        std::string frm;
        for (size_t i = 3; i < f.size(); i++)
            if (StartsWith(f[i], "[from]")) {
                frm = f[i];
                break;
            }
        if ((tag == "switch" || tag == "drag") && !side.empty()) {
            if (f.size() < 4) return;
            Mon* m = GetMon(f[2], &f[3]);
            if (mTurn) {
                TurnState& t = *mTurn;
                int i = side == "p1" ? 0 : 1;
                if (tag == "drag") {
                    if (!t.actor.empty()) Act(t.actor).Set("drag", Row(m));
                } else if (t.fainted.count(side)) {
                    t.pending[side] = 4 + Row(m);
                    t.fainted.erase(side);
                    if (t.fainted.empty()) {
                        auto p1 = t.pending.find("p1"), p2 = t.pending.find("p2");
                        NewPhase("turn " + std::to_string(turn) + " replacement", p1 == t.pending.end() ? kNone : p1->second,
                                 p2 == t.pending.end() ? kNone : p2->second);
                        t.pending.clear();
                    }
                } else if (t.bp == side) {
                    // Baton Pass: the passing side picks who comes in, in a command phase of its own
                    NewPhase("turn " + std::to_string(turn) + " Baton Pass", i == 0 ? 4 + Row(m) : kNone,
                             i == 1 ? 4 + Row(m) : kNone);
                    t.bp.clear();
                } else if (phases[t.phase][i] < 0) {
                    phases[t.phase][i] = 4 + Row(m);
                } else {
                    warnings.push_back("turn " + std::to_string(turn) + ": " + side + " switched to " + m->name +
                                       " without a command for it");
                }
                EndRampage(side);
            }
            mActive[side] = m;
            return;
        }
        if (!mTurn) {
            // before the first turn: items that act on switching in (Berserk Gene)
            Mon* m = side.empty() ? nullptr : Active(side);
            if (m == nullptr) return;
            if (tag == "-enditem" && f.size() > 3) m->RevealItem(f[3]);
            else if ((tag == "-boost" || tag == "-heal" || tag == "-damage") && Contains(frm, "[from] item:"))
                m->RevealItem(ItemFrom(frm));
            return;
        }
        TurnState& t = *mTurn;
        int i = side == "p1" ? 0 : 1;
        std::string actor = t.actor;
        auto& cmd = phases[t.phase];
        if (tag == "cant" && !side.empty()) {
            StartAction(t, side);
            Action& a = Act(side);
            std::string reason = f.size() > 3 ? f[3] : "";
            if (reason == "slp") a.v["sleep"] = "s";
            else if (reason == "par") a.Set("para", 1);
            else if (reason == "flinch") Act(Other(side)).Set("eff", 1); // the other side's move made it flinch
            else if (reason == "Attract") a.Set("love", 1);
            if (reason == "recharge") {
                if (cmd[i] < 0) cmd[i] = kNone;
            } else if (cmd[i] < 0) {
                cmd[i] = 0;
                t.fromCant.insert(side);
            }
            if (mRampage.count(side)) EndRampage(side);
        } else if (tag == "move" && !side.empty() && f.size() > 3) {
            Mon* m = Active(side);
            if (m == nullptr) return;
            const std::string& name = f[3];
            Action& a = Act(side);
            if (Contains(frm, "lockedmove")) {
                StartAction(t, side);
                if (cmd[i] < 0 || t.fromCant.count(side)) {
                    cmd[i] = kNone;
                    t.fromCant.erase(side);
                }
                a.move = name;
                auto r = mRampage.find(side);
                if (r != mRampage.end() && r->second.move == name) {
                    r->second.turns++;
                    t.rampMoved.insert(side);
                }
            } else if (!frm.empty() && (Contains(frm, "Sleep Talk") || Contains(frm, "Metronome") || Contains(frm, "Mirror Move"))) {
                if (Contains(frm, "Sleep Talk")) {
                    m->Use(name, warnings);
                    a.Set("call", GetMove(name).id);
                }
                if (a.move.empty()) a.move = name;
            } else {
                // its own move (also "[from] Pursuit": Pursuit hitting a Pokémon that switches out)
                StartAction(t, side);
                int slot = name != "Struggle" ? m->Use(name, warnings) : 0;
                if (cmd[i] < 0 || t.fromCant.count(side)) {
                    cmd[i] = slot;
                    t.fromCant.erase(side);
                }
                a.move = name;
                if (name == "Baton Pass") t.bp = side;
                if (kProtectMoves.count(name)) a.Set("prot", 1);
                if (kRampageMoves.count(name)) {
                    // Gen 2 logs show the locked turns as plain uses of the move
                    auto r = mRampage.find(side);
                    if (r != mRampage.end() && r->second.move == name) {
                        r->second.turns++;
                    } else {
                        EndRampage(side);
                        mRampage[side] = Rampage{ &a, 1, name };
                    }
                    t.rampMoved.insert(side);
                }
                auto u = kUnsteered.find(name);
                if (u != kUnsteered.end()) {
                    warnings.push_back("turn " + std::to_string(turn) + ": " + u->second + " (not steered yet)");
                }
            }
            t.lastMove = { side, name };
            if (Has(f, "[miss]")) a.Set("hit", 0);
            if (f.size() > 4 && (StartsWith(f[4], "p1") || StartsWith(f[4], "p2")) && f[4].substr(0, 2) != side) {
                a.target = Active(f[4].substr(0, 2));
                if (name == "Hidden Power") {
                    a.hpUser = m;
                    m->hpEvidence.push_back({ a.target, "normal" });
                }
            }
        } else if (tag == "-miss" && !actor.empty()) {
            Act(actor).Set("hit", 0);
        } else if (tag == "-crit" && !actor.empty()) {
            Act(actor).Set("crit", 1);
        } else if ((tag == "-supereffective" || tag == "-resisted" || tag == "-immune") && !actor.empty() &&
                   !side.empty() && side != actor) {
            Action& a = Act(actor);
            if (a.hpUser != nullptr && !a.hpUser->hpEvidence.empty()) {
                a.hpUser->hpEvidence.back().second = tag == "-supereffective" ? "se" : tag == "-resisted" ? "nve" : "immune";
            }
        } else if (tag == "-damage" && !side.empty()) {
            if (Contains(frm, "confusion")) Act(side).Set("confhit", 1);
            else if (frm.empty() && !actor.empty() && side != actor && f.size() > 3) Act(actor).SetDefault("hp", HpPercent(f[3]));
            if (Contains(frm, "[from] item:") && Active(side)) Active(side)->RevealItem(ItemFrom(frm));
        } else if (tag == "-heal" && !side.empty() && Contains(frm, "[from] item:")) {
            if (Active(side)) Active(side)->RevealItem(ItemFrom(frm));
        } else if (tag == "-status" && !side.empty() && f.size() > 3) {
            if (f[3] == "frz") mFrozen.insert(side);
            if (frm.empty() && !actor.empty() && side != actor) {
                Action& a = Act(actor);
                a.Set("eff", 1);
                if (a.move == "Tri Attack" && (f[3] == "par" || f[3] == "frz" || f[3] == "brn")) {
                    a.Set("tri", f[3] == "par" ? 1 : f[3] == "frz" ? 2 : 3);
                }
            }
        } else if (tag == "-curestatus" && !side.empty() && f.size() > 3) {
            // waking up: "[msg]" in newer logs, a bare line in older ones (but also after Heal Bell's -cureteam);
            // a Mint Berry or Miracle Berry says "[from]"
            bool healBell = t.lastMove.first == side.substr(0, 2) && t.lastMove.second == "Heal Bell";
            if (f[3] == "slp" && (Has(f, "[msg]") || (!Contains(raw, "[from]") && !healBell))) {
                Act(side).v["sleep"] = "w";
            } else if (f[3] == "frz") {
                const auto& lm = t.lastMove;
                bool fire = !lm.first.empty() && lm.first != side && GetMove(lm.second).type == "FIRE" && actor == lm.first;
                if (!fire && !Contains(raw, "[from]")) Act(side).Set("thaw", 1);
                mFrozen.erase(side);
            }
        } else if (tag == "-cureteam" && !side.empty()) {
            mFrozen.erase(side);
        } else if (tag == "-activate" && !side.empty() && f.size() > 3) {
            const std::string& what = f[3];
            if (what == "confusion") {
                // the confused Pokémon's action starts here (it may hurt itself and not move)
                StartAction(t, side);
                Act(side).v["conf"] = "s";
                Act(side).SetDefault("confhit", 0);
            } else if (what == "move: Attract") {
                Act(side).SetDefault("love", 0);
            } else if (StartsWith(what, "item: ")) {
                if (Active(side)) Active(side)->RevealItem(what.substr(6));
                if (what == "item: Focus Band" && !actor.empty() && actor != side) Act(actor).Set("band", 1);
            } else if ((what == "Substitute" || what == "move: Substitute") && Has(f, "[damage]") && !actor.empty() &&
                       actor != side) {
                Act(actor).Set("sub", 0);
            }
        } else if (tag == "-end" && !side.empty() && f.size() > 3) {
            const std::string& what = f[3];
            if (what == "confusion" && !Has(f, "[silent]")) {
                StartAction(t, side);
                Act(side).v["conf"] = "w";
            } else if ((what == "Substitute" || what == "move: Substitute") && !actor.empty() && actor != side) {
                Act(actor).Set("sub", 1);
            }
        } else if (tag == "-fail" && !side.empty() && actor == side) {
            Action& a = Act(side);
            if (kProtectMoves.count(a.move)) a.Set("prot", 0);
        } else if (tag == "-hitcount" && !actor.empty() && f.size() > 3) {
            Act(actor).Set("hits", atoi(f[3].c_str()));
        } else if (tag == "-start" && !side.empty() && f.size() > 3) {
            if (Contains(f[3], "confusion") && !Has(f, "[fatigue]") && frm.empty() && !actor.empty() && side != actor) {
                Act(actor).Set("eff", 1);
            }
            if (Contains(f[3], "confusion") && Has(f, "[fatigue]")) EndRampage(side);
        } else if ((tag == "-unboost" || tag == "-boost") && !side.empty() && !actor.empty() && frm.empty()) {
            Action& a = Act(actor);
            if (!a.move.empty()) {
                const Move& mv = GetMove(a.move);
                if (mv.power > 0 && mv.chance > 0 && (side != actor) == (tag == "-unboost")) a.Set("eff", 1);
            }
        } else if (tag == "-item" && !side.empty() && f.size() > 3) {
            if (Contains(frm, "Thief")) {
                Mon* thief = Active(side);
                Mon* victim = nullptr;
                for (size_t k = 4; k < f.size(); k++)
                    if (StartsWith(f[k], "[of] ")) victim = GetMon(f[k].substr(5), nullptr);
                if (victim) victim->RevealItem(f[3]);
                if (thief) thief->RevealItem(""); // it held nothing, or Thief would have failed
                Act(side).Set("eff", 1);
            } else if (Active(side)) {
                Active(side)->RevealItem(f[3]);
            }
        } else if (tag == "-enditem" && !side.empty() && f.size() > 3) {
            if (!Contains(frm, "Thief") && Active(side)) Active(side)->RevealItem(f[3]);
        } else if (tag == "-transform" && !side.empty()) {
            warnings.push_back("turn " + std::to_string(turn) + ": Transform: the moves it used after it are not supported");
        } else if (tag == "upkeep") {
            for (const auto& s : mFrozen) Act(s).SetDefault("thaw", 0);
        } else if (tag == "faint" && !side.empty()) {
            t.fainted.insert(side);
            mFrozen.erase(side);
            EndRampage(side);
        }
    }
};

std::string HtmlUnescape(const std::string& s) {
    static const std::pair<const char*, const char*> kEntities[] = {
        { "&amp;", "&" }, { "&lt;", "<" }, { "&gt;", ">" }, { "&quot;", "\"" }, { "&#39;", "'" }, { "&#x27;", "'" },
        { "&apos;", "'" }, { "&rarr;", "\xE2\x86\x92" }
    };
    std::string out;
    for (size_t i = 0; i < s.size();) {
        bool done = false;
        if (s[i] == '&') {
            for (auto& e : kEntities) {
                size_t n = strlen(e.first);
                if (s.compare(i, n, e.first) == 0) {
                    out += e.second;
                    i += n;
                    done = true;
                    break;
                }
            }
        }
        if (!done) out += s[i++];
    }
    return out;
}

} // namespace

namespace {
const Move* MoveOf(const std::string& name) {
    std::string k = Key(name);
    auto a = kMoveAliases.find(k);
    if (a != kMoveAliases.end()) k = a->second;
    auto it = GetData().moves.find(k);
    return it != GetData().moves.end() ? &it->second : nullptr;
}

std::string Lower(std::string s) {
    for (auto& c : s) c = (char)tolower((unsigned char)c);
    return s;
}
} // namespace

std::string SpeciesId(int species) {
    for (auto& kv : GetData().species)
        if (kv.second.id == species) return Lower(kv.first);
    return "";
}

std::string MoveId(int move) {
    for (auto& kv : GetData().moves)
        if (kv.second.id == move) {
            for (auto& alias : kMoveAliases)
                if (alias.second == kv.first) return Lower(alias.first);
            return Lower(kv.first);
        }
    return "";
}

std::string ItemId(int item) {
    for (auto& kv : GetData().items)
        if (item != 0 && kv.second == item) return kv.first == "BLACKBELTI" ? "blackbelt" : Lower(kv.first);
    return "";
}

int FindSpecies(const std::string& name) {
    auto it = GetData().species.find(Key(name));
    return it != GetData().species.end() ? it->second.id : 0;
}

int FindMove(const std::string& name) {
    const Move* m = MoveOf(name);
    return m != nullptr ? m->id : 0;
}

int FindItem(const std::string& name) {
    const std::string key = Key(name);
    auto it = GetData().items.find(key == "BLACKBELT" ? "BLACKBELTI" : key);
    return it != GetData().items.end() ? it->second : 0;
}

int TypeId(const std::string& name) {
    // pret/pokecrystal constants/type_constants.asm
    static const std::map<std::string, int> kTypes = {
        { "NORMAL", 0 }, { "FIGHTING", 1 }, { "FLYING", 2 },  { "POISON", 3 },    { "GROUND", 4 },   { "ROCK", 5 },
        { "BUG", 7 },    { "GHOST", 8 },    { "STEEL", 9 },   { "FIRE", 20 },     { "WATER", 21 },   { "GRASS", 22 },
        { "ELECTRIC", 23 }, { "PSYCHIC", 24 }, { "ICE", 25 }, { "DRAGON", 26 },   { "DARK", 27 }
    };
    auto it = kTypes.find(Key(name));
    return it != kTypes.end() ? it->second : -1;
}

bool IsFireMove(const std::string& name) {
    const Move* m = MoveOf(name);
    return m != nullptr && m->type == "FIRE";
}

bool IsDamagingMoveWithEffect(const std::string& name) {
    const Move* m = MoveOf(name);
    return m != nullptr && m->power > 0 && m->chance > 0;
}

char Gender(int species, int attackDv) {
    for (auto& kv : GetData().species) {
        if (kv.second.id != species) continue;
        auto lim = kMaxFemaleAtk.find(kv.second.gender);
        if (lim == kMaxFemaleAtk.end() || lim->second == 99) return 'N';
        return attackDv <= lim->second ? 'F' : 'M';
    }
    return 'N';
}

uint32_t SeedOf(const std::string& log) {
    uint32_t seed = Crc32(reinterpret_cast<const uint8_t*>(log.data()), log.size());
    return seed != 0 ? seed : 1;
}

std::string ExtractLog(const std::string& text) {
    std::string log = text;
    const char* marker = "class=\"battle-log-data\">";
    size_t a = text.find(marker);
    if (a != std::string::npos) {
        a += strlen(marker);
        size_t b = text.find("</script>", a);
        log = HtmlUnescape(text.substr(a, b == std::string::npos ? std::string::npos : b - a));
    }
    // "\/" in the page's copy of the log
    std::string out;
    for (size_t i = 0; i < log.size(); i++) {
        if (log[i] == '\\' && i + 1 < log.size() && log[i + 1] == '/') continue;
        out += log[i];
    }
    if (out.find("|turn|") == std::string::npos && out.find("|switch|") == std::string::npos) return "";
    return out;
}

bool Convert(const std::string& log, uint32_t seed, const std::vector<std::string>& hiddenPower, Result& out,
             std::string& error) {
    const Data& data = GetData();
    Replay r(data);
    try {
        r.Run(Split(log, '\n'));
        for (const auto& spec : hiddenPower) { // SIDE:SPECIES=TYPE
            auto colon = spec.find(':'), eq = spec.find('=');
            if (colon == std::string::npos || eq == std::string::npos) continue;
            std::string side = spec.substr(0, colon), sp = spec.substr(colon + 1, eq - colon - 1), ty = spec.substr(eq + 1);
            for (auto& m : r.teams[side])
                if (Key(m->species) == Key(sp) || Key(m->name) == Key(sp)) {
                    m->hpType = ty;
                    for (auto& c : m->hpType) c = (char)toupper((unsigned char)c);
                }
        }
        for (const char* s : { "p1", "p2" })
            for (auto& m : r.teams[s]) {
                if (std::find(m->moves.begin(), m->moves.end(), "Hidden Power") != m->moves.end()) r.GuessHiddenPower(*m);
                auto sig = kSignatureItems.find(Key(m->species));
                if (!m->itemKnown && sig != kSignatureItems.end()) m->item = sig->second;
            }
        int count = (int)r.phases.size();
        if (count > kMaxPhases) {
            r.warnings.push_back(std::to_string(count) + " command phases: the game counts to " + std::to_string(kMaxPhases) +
                                 ", so the watch stops at " + r.labels[kMaxPhases - 1]);
            count = kMaxPhases;
        }
        if (count == 0) throw ConvertError{ "no turns in the log" };
        // Focus Band: never unless the log shows it, for a Pokémon known to hold one
        for (auto& kv : r.actions)
            if (kv.second.target != nullptr && kv.second.target->item == "Focus Band") kv.second.SetDefault("band", 0);

        // ---- the record ----
        std::vector<uint8_t>& rec = out.record;
        rec.assign(kRecordSize, 0);
        for (int p = 0; p < 2; p++) {
            const char* side = p == 0 ? "p1" : "p2";
            auto nameIt = r.names.find(side);
            std::string trainer = nameIt != r.names.end() ? nameIt->second : side;
            std::string shortName;
            for (unsigned char c : trainer)
                if (isalnum(c) && c < 0x80 && shortName.size() < 7) shortName += (char)c;
            if (shortName.empty()) shortName = "P" + std::to_string(p + 1);
            uint16_t tid = Crc32(reinterpret_cast<const uint8_t*>(trainer.data()), trainer.size()) & 0xFFFF;
            uint8_t* part = rec.data() + p * 476;
            GbText(shortName, part, 11);
            Portrait face = PortraitOf(r.avatars[side]); // the trainer picture (resource, entry)
            part[11] = (uint8_t)face.file;
            part[12] = (uint8_t)face.expression;
            memcpy(part + 13, shortName.data(), shortName.size());
            Put16(part + 0x24, tid);
            auto& team = r.teams[side];
            for (int i = 0; i < 6; i++) {
                uint8_t* e = part + 0x28 + i * 60;
                if (i >= (int)team.size()) {
                    // a Pokémon the log never showed: an empty row, its names terminated (the Battle Data screen prints them)
                    memset(e + 0x24, 0x50, 0x17);
                    continue;
                }
                Mon& m = *team[i];
                const Species& sp = r.SpeciesOf(m);
                int atk = 15, df = 15, spd = 15, spc = 15;
                if (std::find(m.moves.begin(), m.moves.end(), "Hidden Power") != m.moves.end()) {
                    int n = 0;
                    for (int k = 0; k < 16; k++)
                        if (m.hpType == kHpTypes[k]) n = k;
                    atk = 12 + (n >> 2);
                    df = 12 + (n & 3);
                }
                auto lim = kMaxFemaleAtk.find(sp.gender);
                if (m.gender == "F" && lim != kMaxFemaleAtk.end() && lim->second != 99 && atk > lim->second) {
                    atk = lim->second; // keeps the Hidden Power top bit only when the limit is at least 8
                    r.warnings.push_back(m.side + " " + m.species + ": female, Attack DV lowered to " + std::to_string(atk));
                }
                e[0] = (uint8_t)sp.id;
                if (!m.item.empty()) {
                    auto it = data.items.find(Key(m.item));
                    if (it != data.items.end()) e[1] = (uint8_t)it->second;
                    else r.warnings.push_back(m.side + " " + m.species + ": unknown item " + m.item + ", holding nothing");
                }
                for (size_t k = 0; k < m.moves.size(); k++) {
                    const Move& mv = r.GetMove(m.moves[k]);
                    e[2 + k] = (uint8_t)mv.id;
                    e[0x18 + k] = (uint8_t)(0xC0 | (mv.pp + 3 * std::min(mv.pp / 5, 7)));
                }
                Put16(e + 6, tid);
                auto g = kGrowth.find(sp.growth);
                Growth gr = g != kGrowth.end() ? g->second : Growth{ 1, 1, 0, 0, 0 };
                long long n = m.level;
                long long exp = n * n * n * gr.a / gr.b + gr.c * n * n + gr.d * n + gr.e;
                Put32(e + 8, (uint32_t)std::max(0LL, exp));
                for (int k = 0; k < 5; k++) Put16(e + 0xC + 2 * k, 65535);
                Put16(e + 0x16, atk << 12 | df << 8 | spd << 4 | spc);
                e[0x1C] = 255; // happiness (Return)
                e[0x1D] = (uint8_t)m.level;
                uint8_t probe[11];
                GbText(m.name, probe, 11);
                const bool nicknamed = Key(m.name) != Key(m.species) && Utf8Length(m.name) <= 10 && probe[0] != 0x50;
                out.mons.push_back(ReplayMon{ e[0], tid, (uint16_t)(e[0x16] | e[0x17] << 8), nicknamed });
                if (Key(m.name) == Key(m.species)) {
                    // not nicknamed: Showdown writes the species as "Snorlax", which the game would take for a
                    // nickname (and tint); the Game Boy games keep the species' own name, in capitals
                    GbSpeciesName(sp.name, e + 0x24, 11);
                } else if (Utf8Length(m.name) > 10 || probe[0] == 0x50) {
                    GbSpeciesName(sp.name, e + 0x24, 11);
                    r.warnings.push_back(m.side + " " + m.species + ": nickname '" + m.name + "' does not fit, using the species name");
                } else {
                    memcpy(e + 0x24, probe, 11);
                }
                GbText(shortName, e + 0x30, 11);
            }
            int n = (int)team.size();
            part[0x1D3] = (uint8_t)n; // the port's extension (73C80.c): bring every Pokémon the log showed
            for (int i = 0; i < n; i++) part[0x1D4 + i] = (uint8_t)i;
        }
        uint8_t* battle = rec.data() + 0x3B8;
        Put32(battle, seed);
        for (int i = 0; i < kCommandSlots; i++) {
            int a = i < count ? r.phases[i][0] : kNone, b = i < count ? r.phases[i][1] : kNone;
            battle[4 + i] = (uint8_t)((a & 0xF) << 4 | (b & 0xF));
        }
        battle[0x6B] = (uint8_t)std::min(count, kCommandSlots);
        // the rules: a custom set (mode 0x10 reads it from the record): any species, level 100, six Pokémon, held items
        uint8_t* rule = rec.data() + 0x424;
        memcpy(rule, "GEN2 OU", 8);
        memset(rule + 0x14, 0xFF, 31);
        rule[0x33] = 0xE0;
        Put16(rule + 0x34, 0xE);
        rule[0x36] = 1;
        rule[0x37] = 100;
        Put16(rule + 0x38, 600);
        Put16(rule + 0x3A, 10);
        Put16(rule + 0x3C, 1);
        Put16(rule + 0x3E, 0xFFFF);
        Put32(rule + 0x40, 0xAFFF0000u);
        Put16(rec.data() + 0x488, 0x10);

        // ---- the steering ----
        static const char* const kKeys[] = { "sleep", "para", "hit",  "crit", "hp",   "eff",  "call", "drag", "conf",
                                             "confhit", "love", "thaw", "prot", "band", "hits", "ramp", "sub",  "tri" };
        static const std::map<std::string, std::string> kDefaults = {
            { "sleep", "-" }, { "para", "0" }, { "hit", "1" }, { "crit", "0" }, { "eff", "0" }
        };
        auto name = [&](const char* s) {
            auto it = r.names.find(s);
            return it != r.names.end() ? it->second : std::string("None");
        };
        std::string st;
        char buf[512];
        st += "# Showdown replay steering for the Mobile Stadium record (tools/showdown_replay)\n";
        st += "# " + name("p1") + " vs " + name("p2") + ", " + std::to_string(count) + " command phases\n";
        st += "S " + std::to_string(seed) + "\n";
        for (int i = 0; i < count; i++) {
            snprintf(buf, sizeof buf, "C %d %X %X  # %s\n", i, r.phases[i][0], r.phases[i][1], r.labels[i].c_str());
            st += buf;
        }
        st += "N " + std::to_string(count) + "\n";
        for (auto& o : r.orders)
            if (o.first < count) st += "O " + std::to_string(o.first) + " " + (o.second == "p1" ? "0" : "1") + "\n";
        for (auto& kv : r.actions) {
            if (kv.first.first >= count) continue;
            const Action& a = kv.second;
            std::string vals;
            for (const char* k : kKeys) {
                auto v = a.v.find(k);
                std::string value;
                if (v != a.v.end()) value = v->second;
                else if (kDefaults.count(k)) value = kDefaults.at(k);
                else continue;
                vals += (vals.empty() ? "" : " ") + std::string(k) + "=" + value;
            }
            st += "A " + std::to_string(kv.first.first) + " " + (kv.first.second == "p1" ? "0" : "1") + " " + vals +
                  "  # turn " + std::to_string(a.turn) + " " + kv.first.second + " " + (a.move.empty() ? "-" : a.move) + "\n";
        }
        out.steer = st;

        out.summary.clear();
        for (const char* s : { "p1", "p2" }) {
            Portrait face = PortraitOf(r.avatars[s]);
            out.summary += std::string(s) + " " + name(s) + " (avatar " + (r.avatars[s].empty() ? "-" : r.avatars[s]) +
                           ", picture " + std::to_string(face.file) + " " + std::to_string(face.expression) + "):\n";
            for (auto& m : r.teams[s]) {
                std::string moves;
                for (auto& mv : m->moves) moves += (moves.empty() ? "" : ", ") + mv;
                snprintf(buf, sizeof buf, "  %-10s %-10s L%-3d %-13s %s%s\n", m->name.substr(0, 10).c_str(), m->species.c_str(),
                         m->level, m->item.empty() ? "-" : m->item.c_str(), moves.c_str(),
                         m->hpType.empty() ? "" : (" (HP " + Title(m->hpType) + ")").c_str());
                out.summary += buf;
            }
        }
        out.warnings = r.warnings;
        out.p1 = name("p1");
        out.p2 = name("p2");
        out.phases = count;
        out.turns = r.turn;
        out.seed = seed;
        return true;
    } catch (const ConvertError& e) {
        error = e.what;
        return false;
    }
}

} // namespace ShowdownReplay
