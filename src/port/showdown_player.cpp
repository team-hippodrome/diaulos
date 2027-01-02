#include "showdown_player.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "language_rom.h"
#include "mods.h"
#include "move_effects.h"
#include "showdown_gimmicks.h"
#include "showdown_lines.h"
#include "showdown_replay.h"

using nlohmann::json;
namespace Names = ShowdownReplay; // (only for ids of the game's own: rules->FindMove knows the others too)

extern "C" {
extern uint8_t* sBattleTeams[2]; // teams: 0x18 header, 12 party rows of 0x58, then the battle state
extern uint8_t* sBattleActivePartyMons[2]; // active party rows
extern uint8_t* sBattleActiveMons[2]; // battle states
extern void* sBattleContext;       // the battle block
extern uint8_t sBattleSnapshotQueue[];   // 30 records of 0x280 for the battle screen; [0x4D81] is the one being written
extern uint8_t sBattleAttackerSide, sBattleDefenderSide; // the move's user and target
extern uint8_t sBattleCurrentMoveId;             // the move

int32_t func_8004C54C(int32_t slot, const void* text); // a text's argument
int32_t func_8004C594(int32_t slot, int32_t number);
void* Species_GetName(int32_t species); // its name
int32_t* Move_GetName(uint8_t move);
int32_t func_800630C0(uint8_t move); // whether it is physical
void BattleMoveState_CopyPartyStatToRecord(uint8_t side, uint8_t row, uint8_t stat); // attack defense speed special x2
int32_t* Item_GetName(uint8_t item);
void Battle_LoadMoveCommandStream(uint8_t move);
void BattleMove_AnnounceUse(void); // "X used Y!"
void Battle_InitializeActivePokemon(uint8_t side, uint8_t row);
void Battle_QueueHpLossFeedback(uint8_t side);                                   // it goes back into its ball
void Battle_QueueSwitchInHpMessage(uint8_t side, int32_t fainted, int32_t batonPass); // "Go! X!"
void BattleSnapshot_AdvanceWriteSlot(void);
void BattleSnapshot_BuildUserActionFailHeader(uint8_t side);               // the idle animation its status asks for
void BattleSnapshot_BuildTargetHitHeader(uint8_t side, uint8_t move); // hit by the move
void BattleSnapshot_BuildTargetMissHeader(uint8_t side, uint8_t move); // not hit by it
void BattleSnapshot_BuildTurnStartHeader(uint8_t side);               // about to act
void BattleStats_RecalculateSideStats(uint8_t side);               // the stats its status lowers
void BattleStats_ResetSideStages(uint8_t side);               // no stat changes
void BattleMon_ClearVolatileState(uint8_t side);               // no conditions
void BattleMon_ClearBothInfatuation(void);                       // no love
void BattleText_BindStatName(uint8_t stat);               // a stat's name as the texts' argument
int32_t BattleContext_RecordFaintOrder(uint8_t side, uint8_t row); // notes who fainted
void BattleSnapshot_BuildCurrentHeader(uint8_t side, uint8_t animation);
void BattleSnapshot_SetCurrentMoveId(uint8_t move);
void BattleSnapshot_OrCurrentAnimFlags(uint8_t bits);
void BattleSnapshot_SetCurrentHitResult(int32_t reaction);
void BattleSnapshot_SetBookmarkedHitResult(uint8_t slot, uint8_t reaction); // the same for a record kept with BattleSnapshot_BookmarkWriteSlot
void BattleSnapshot_SetCurrentSideFlags(uint8_t side, uint8_t onSubstitute);
void BattleSnapshot_SetCurrentAnimParams(uint8_t hit, uint8_t last);
void BattleSnapshot_AppendCurrentText(uint16_t text);
void BattleSnapshot_SetPrevSideAppearance(uint8_t side); // the record before: the side changes its shape
void BattleSnapshot_SetCurrentTextMeta(uint8_t side, int16_t);
void BattleSnapshot_SetCurrentSideChange(uint8_t side, int16_t, int16_t delta, uint8_t kind);
void BattleSnapshot_SetCurrentSideStatus(uint8_t side, int16_t, uint16_t status);
void BattleSnapshot_BookmarkWriteSlot(uint8_t slot);
void BattleSnapshot_FlushAndWait(void); // plays what is written
int32_t Text_CountLines(const char* text); // its lines
int Port_TextToUtf8(const char* text, char* out, int size);
}

namespace ShowdownPlayer {
namespace {

// text argument slots: the names of the acting Pokémon and of the other one, and what else the texts take
enum { kSpecies = 0x19, kName = 0x1A, kOtherSpecies = 0x1B, kOtherName = 0x1C, kMove = 0x1D, kMove2 = 0x1E, kItem = 0x2A, kType = 0x2F };
// how a hit lands (BattleSnapshot_SetCurrentHitResult)
enum { kNormal = 0, kMissed = 1, kResisted = 2, kSuperEffective = 3, kCritical = 4, kNoDamage = 5 };
constexpr int kIdle = -1;
constexpr int kRecordsAtOnce = 24; // of the 30 there is room for

uint8_t* Battle0() {
    return static_cast<uint8_t*>(sBattleContext);
}
uint8_t* RowOf(int side, int row) {
    return sBattleTeams[side] + 0x18 + row * 0x58;
}
uint16_t GetHp(int side) {
    uint16_t hp;
    memcpy(&hp, sBattleActivePartyMons[side] + 0x26, 2);
    return hp;
}

std::string Text(const json& event, const char* key) {
    auto it = event.find(key);
    return it != event.end() && it->is_string() ? it->get<std::string>() : "";
}
bool HasTag(const json& event, const char* key) {
    auto it = event.find("kwargs");
    return it != event.end() && it->contains(key);
}
std::string Id(const std::string& text) {
    std::string id;
    for (unsigned char c : text)
        if (isalnum(c)) id += (char)tolower(c);
    return id;
}
// "move: Attract" -> "attract"
std::string Effect(const std::string& text) {
    const size_t colon = text.find(": ");
    return Id(colon != std::string::npos ? text.substr(colon + 2) : text);
}
// "move: Salt Cure" -> "Salt Cure"
std::string Bare(const std::string& text) {
    const size_t colon = text.find(": ");
    return colon != std::string::npos ? text.substr(colon + 2) : text;
}
// -boost and -setboost
int Amount(const json& event) {
    return atoi(Text(event, "amount").c_str());
}
bool IsAbility(const std::string& text) {
    return text.rfind("ability: ", 0) == 0;
}
int StatusBits(const std::string& status) {
    return status == "slp" ? 7 : status == "psn" || status == "tox" ? 8 : status == "brn" ? 0x10 : status == "frz" ? 0x20 : status == "par" ? 0x40 : 0;
}
std::string Upper(std::string text) {
    for (char& c : text) c = (char)toupper((unsigned char)c);
    return text;
}

class Player {
  public:
    Player(const Battle& battle, const json& log, bool leads) : mBattle(battle), mEvents(log.at("events")), mStart(log.at("startState")), mEnd(log.at("endState")), mLeads(leads) {
        const json& weather = mStart["field"]["weather"];
        mWeather = weather.is_object() ? weather.value("id", "") : "";
    }

    void Run() {
        for (mAt = 0; mAt < mEvents.size(); mAt++) {
            const json& e = mEvents[mAt];
            const std::string type = Text(e, "type");
            const char* const who = e.contains("pokemon") ? "pokemon" : e.contains("source") ? "source" : "attacker";
            mMon = e.contains(who) && e[who].is_object() ? e[who] : json();
            mSide = SideOf(mMon);
            mFrom = Effect(Text(e.value("kwargs", json::object()), "from"));
            mFromAbility = IsAbility(Text(e.value("kwargs", json::object()), "from"));
            mSilent = HasTag(e, "silent");
            if (mRecords >= kRecordsAtOnce) Show();
            Event(e, type);
        }
        FlushAttack();
        Show();
    }

  private:
    const Battle& mBattle;
    const json& mEvents;
    const json& mStart; // the state before them
    const json& mEnd;   // and after them
    std::string mWeather;
    const bool mLeads;
    size_t mAt = 0;
    int mRecords = 0;    // written since the screen last played them
    // the event
    json mMon;
    int mSide = 0;
    std::string mFrom, mForm; // (mForm: the species that Mega Evolution makes of it)
    bool mFromAbility = false, mSilent = false;
    // the move being played
    int mUser = -1, mMove = 0;
    bool mAttackPending = false; // its animation is not written yet: an event of the user's own may go with it
    bool mAttached = false;      // the record being written is that animation
    bool mCalled = false;        // the next move is called by this one
    int mHit = 0, mHits = 1, mHitsSaid = 0;
    bool mCrit = false, mOhko = false, mTargetReacted = false;
    int mEffectiveness = kNormal;
    // the turn
    int mActors = 0;
    int mActing = -1;
    bool mResidual = false; // it is ending
    bool mMarker = false; // the record being written holds the start of an action
    std::array<int, 2> mEaten{}; // the item a side just used up

    int Other() const { return 1 - mSide; }
    static int SideOf(const json& mon) { return mon.is_object() && mon.value("side", "") == "p2" ? 1 : 0; }
    // whose doing the event is, its [of]
    int OfSide(const json& e) const { return HasTag(e, "of") ? SideOf(e["kwargs"]["of"]) : mSide; }
    int RowIndex(const json& mon) const {
        return (*mBattle.rows)[SideOf(mon)].at(mon.value("index", 0));
    }
    const json* Peek(size_t ahead = 1) const { return mAt + ahead < mEvents.size() ? &mEvents[mAt + ahead] : nullptr; }
    bool Next(const char* type, int side, size_t ahead = 1) const {
        const json* e = Peek(ahead);
        return e != nullptr && Text(*e, "type") == type && (side < 0 || ((*e).contains("pokemon") && SideOf((*e)["pokemon"]) == side));
    }
    // what follows the event until the next action
    template <class F> bool Ahead(F found) const {
        for (size_t i = mAt + 1; i < mEvents.size(); i++) {
            const std::string type = Text(mEvents[i], "type");
            if (type == "move" || type == "cant" || type == "switch" || type == "residual" || type == "upkeep" || type == "turn") return false;
            if (found(mEvents[i], type)) return true;
        }
        return false;
    }

    // ---- records ----

    void Advance() {
        Note(sBattleSnapshotQueue[0x4D81]);
        BattleSnapshot_AdvanceWriteSlot();
        mRecords++;
        mMarker = false;
    }

    void Note(int index) {
        const uint8_t* record = sBattleSnapshotQueue + index * 0x280;
        std::string said;
        for (int i = 0; i < record[0x1EA]; i++) {
            char line[0x180];
            Port_TextToUtf8(reinterpret_cast<const char*>(record) + 0x68 + i * 0x80, line, sizeof line);
            said += std::string(i > 0 ? " / " : "") + line;
        }
        std::replace(said.begin(), said.end(), '\n', ' ');
        if (!said.empty()) mBattle.shown(said);
    }

    void Show() {
        if (mMarker) Advance();
        BattleSnapshot_FlushAndWait();
        mRecords = 0;
    }

    void Subject(int side) {
        for (int slot : { kSpecies, kOtherSpecies }) func_8004C54C(slot, Species_GetName(sBattleActiveMons[side][0]));
        for (int slot : { kName, kOtherName }) func_8004C54C(slot, sBattleActivePartyMons[side] + 0x34);
    }
    void Subjects(int first, int second) {
        Subject(first);
        func_8004C54C(kOtherSpecies, Species_GetName(sBattleActiveMons[second][0]));
        func_8004C54C(kOtherName, sBattleActivePartyMons[second] + 0x34);
    }

    // A line about side in the record being written
    void Say(int side, uint16_t text) {
        BattleSnapshot_SetCurrentTextMeta((uint8_t)side, -1);
        BattleSnapshot_AppendCurrentText(text);
    }

    // A line the game has no text for, laid out as BattleSnapshot_AppendText does
    void SayOwn(int side, const std::string& text) {
        BattleSnapshot_SetCurrentTextMeta((uint8_t)side, -1);
        uint8_t* part = sBattleSnapshotQueue + sBattleSnapshotQueue[0x4D81] * 0x280 + 0x68;
        const int lines = Text_CountLines(text.c_str());
        if (part[0x182] >= 3 || part[0x183] + lines >= 4) return;
        const uint16_t noVoice = 0;
        memcpy(part + 0x184 + part[0x182] * 2, &noVoice, 2);
        strncpy(reinterpret_cast<char*>(part) + part[0x182] * 0x80, text.c_str(), 0x7F);
        part[0x182]++;
        part[0x183] = (uint8_t)(part[0x183] + lines);
        const int16_t frames = (int16_t)(30 + 10 * part[0x183]);
        memcpy(part + 0x18C, &frames, 2);
    }
    std::string NameOf(int side) const { return reinterpret_cast<const char*>(sBattleActivePartyMons[side] + 0x34); }

    // ---- lines of the simulator's own, for what the game has no text for ----

    std::string Utf8NameOf(int side) const {
        char name[64] = "";
        Port_TextToUtf8(reinterpret_cast<const char*>(sBattleActivePartyMons[side] + 0x34), name, sizeof name);
        return name;
    }
    // The game's name for an item, else the simulator's
    std::string ItemNamed(const std::string& name) const {
        const int item = mBattle.rules->FindItem(Effect(name));
        if (item == 0) return Upper(name.rfind("item: ", 0) == 0 ? name.substr(6) : name);
        char text[64] = "";
        Port_TextToUtf8(reinterpret_cast<const char*>(Item_GetName((uint8_t)item)), text, sizeof text);
        return text;
    }
    // What happens to effect, said about side; words: what it takes besides the names. Empty: there is no line
    std::string LineFor(int side, const std::string& effect, const char* key, ShowdownLines::Words words = {}) const {
        const std::string line = ShowdownLines::Find(effect, key);
        if (line.empty()) return "";
        const std::string other = Utf8NameOf(1 - side), team = side == 0 ? "1P's team" : "2P's team";
        words.insert({ { "POKEMON", Utf8NameOf(side) }, { "NICKNAME", Utf8NameOf(side) }, { "TARGET", other }, { "SOURCE", other }, { "TEAM", team },
                       { "PARTY", team }, { "TRAINER", side == 0 ? "1P" : "2P" } });
        return Port::GameText(ShowdownLines::Fill(line, words));
    }
    // The words of an event's first argument and of the move it is about
    ShowdownLines::Words WordsOf(const json& e) const {
        const json args = e.value("args", json::array());
        std::string first = !args.empty() && args[0].is_string() ? args[0].get<std::string>() : Text(e, "move");
        ShowdownLines::Words words = { { "MOVE", Upper(first) }, { "TYPE", Upper(first) }, { "NUMBER", first }, { "ABILITY", Upper(first) }, { "ITEM", ItemNamed(first) } };
        if (args.size() > 1 && args[1].is_string()) words["NUMBER"] = args[1];
        return words;
    }
    // A record with such a line; false: there is none for it
    bool Tell(int side, const std::string& effect, const char* key, const ShowdownLines::Words& words = {}, int animation = kIdle) {
        const std::string line = LineFor(side, effect, key, words);
        if (line.empty()) return false;
        Begin(side);
        SayOwn(side, line);
        End(side, animation);
        return true;
    }
    // The same for what the move did: to its user with its animation, to the other one as the hit
    bool TellReaction(int side, const std::string& effect, const char* key, const ShowdownLines::Words& words = {}, int reaction = kNoDamage) {
        const std::string line = LineFor(side, effect, key, words);
        if (line.empty()) return false;
        if (reaction == kMissed) FlushAttack(true);
        Begin(side, reaction != kMissed);
        SayOwn(side, line);
        if (mAttached) End(side);
        else EndReaction(side, reaction);
        return true;
    }

    // Starts a record about side. own: what the move does to its user, which its animation can show
    void Begin(int side, bool own = false) {
        mAttached = own && mAttackPending && side == mUser;
        if (!mAttached) FlushAttack();
        Subject(side);
    }
    void End(int side, int animation = kIdle) {
        if (mAttached) {
            mAttached = mAttackPending = false;
            BattleSnapshot_BuildCurrentHeader((uint8_t)side, 0);
            BattleSnapshot_SetCurrentMoveId(Shown());
            BattleSnapshot_BookmarkWriteSlot(0);
        } else {
            if (mMarker) Advance();
            if (animation == kIdle) BattleSnapshot_BuildUserActionFailHeader((uint8_t)side);
            else BattleSnapshot_BuildCurrentHeader((uint8_t)side, (uint8_t)animation);
        }
        Advance();
    }
    // Ends a record about what the move did to side
    void EndReaction(int side, int reaction = kNoDamage) {
        if (mUser < 0 || side == mUser || mMove == 0 || mTargetReacted) {
            End(side);
            return;
        }
        mTargetReacted = true;
        if (reaction == kMissed) {
            BattleSnapshot_BuildTargetMissHeader((uint8_t)side, Shown());
        } else {
            BattleSnapshot_BuildTargetHitHeader((uint8_t)side, Shown());
            BattleSnapshot_SetCurrentHitResult(reaction);
        }
        Advance();
    }
    void Line(int side, uint16_t text, int animation = kIdle) {
        Begin(side);
        Say(side, text);
        End(side, animation);
    }

    // The move's animation, when nothing took it with it
    void FlushAttack(bool missed = false) {
        if (!mAttackPending) return;
        mAttackPending = false;
        if (mMarker) Advance();
        if (missed) BattleSnapshot_SetCurrentHitResult(kMissed);
        BattleSnapshot_BuildCurrentHeader((uint8_t)mUser, 0);
        BattleSnapshot_SetCurrentMoveId(Shown());
        if (mHits > 1) BattleSnapshot_SetCurrentAnimParams((uint8_t)mHit, (uint8_t)(mHits - 1));
        BattleSnapshot_BookmarkWriteSlot(0);
        Advance();
    }

    // The side's HP become hp, their bar moves with the record being written
    bool SetHp(int side, int hp, int kind = 1) {
        const int delta = hp - GetHp(side);
        if (delta == 0) return false;
        const uint16_t value = (uint16_t)hp;
        memcpy(sBattleActivePartyMons[side] + 0x26, &value, 2);
        BattleSnapshot_SetCurrentSideChange((uint8_t)side, -1, (int16_t)delta, (uint8_t)kind);
        return true;
    }
    static int HpOf(const json& e) {
        return e.contains("hpStatus") && e["hpStatus"].is_object() ? e["hpStatus"].value("hp", 0) : 0;
    }

    void Ability(int side, const std::string& name) {
        Begin(side);
        SayOwn(side, NameOf(side) + "'s\n" + Upper(name) + "!");
        End(side);
    }
    // The ability an event comes from; its Pokémon is the one it is [of], if that is said
    void FromAbility(const json& e) {
        if (!mFromAbility) return;
        const std::string type = Text(e, "type");
        const bool own = type == "-heal" || (type == "-item" && mFrom != "frisk"); // (Volt Absorb, Magician: [of] is who gave it)
        Ability(own ? mSide : OfSide(e), Text(e["kwargs"], "from").substr(9));
    }

    // ---- actions ----

    void StartAction(int side) {
        FlushAttack();
        if (mMarker) Advance();
        if (mRecords > 0) Show();
        if (mActors++ == 0) BattleSnapshot_BuildCurrentHeader((uint8_t)side, 91);
        else BattleSnapshot_BuildTurnStartHeader((uint8_t)side);
        BattleSnapshot_SetCurrentSideChange((uint8_t)side, 5, 0, 6);
        mMarker = true;
        mUser = -1;
        mActing = side;
        ResetMove();
    }
    // Something that comes before side's move
    void Acts(int side) {
        if (mActing != side && !mResidual) StartAction(side);
    }

    void ResetMove() {
        mHit = mHitsSaid = 0;
        mHits = 1;
        mCrit = mOhko = mTargetReacted = false;
        mEffectiveness = kNormal;
    }

    // The move whose animation the records ask for
    uint8_t Shown() const {
        const uint8_t move = (uint8_t)mBattle.rules->ShownMove(mMove);
        MoveEffects::Bind(sBattleSnapshotQueue[0x4D81], move, mBattle.rules->MoveId(mMove), EffectsOfMove());
        return move;
    }
    // A mod's own effects for it
    std::shared_ptr<const MoveEffects::Show> EffectsOfMove() const {
        return mUser >= 0 ? Mods::EffectsOf(mBattle.rules->MoveId(mMove), mBattle.rules->SpeciesId(sBattleActiveMons[mUser][0])) : nullptr;
    }

    void SetUser(int side, int move) {
        mUser = side;
        mMove = move;
        sBattleAttackerSide = (uint8_t)side;
        sBattleDefenderSide = (uint8_t)(1 - side);
        Battle_LoadMoveCommandStream((uint8_t)move);
    }

    void Move(const json& e) {
        const int move = mBattle.rules->FindMove(Text(e, "move"));
        uint8_t* state = sBattleActiveMons[mSide];
        const bool called = mUser == mSide && mCalled;
        const bool again = !called && mActing == mSide && mUser == mSide;
        if (called) {
            mAttackPending = false; // only the called move is shown
        } else if (again || mActing != mSide) {
            StartAction(mSide);
        } else if (!mMarker) { // after "X is confused!" and the like
            BattleSnapshot_BuildTurnStartHeader((uint8_t)mSide);
            mMarker = true;
        }
        ResetMove();
        SetUser(mSide, move);
        Subjects(mSide, Other());
        func_8004C54C(kMove, Move_GetName((uint8_t)move));
        state[0x11] &= ~0x40;                 // Destiny Bond ends
        state[0x10] = (uint8_t)(move == 99 ? state[0x10] | 0x40 : state[0x10] & ~0x40); // Rage
        state[0x29] = called;                 // into the calling move's record
        const uint8_t record = sBattleSnapshotQueue[0x4D81];
        BattleMove_AnnounceUse();
        state[0x29] = 0;
        if (sBattleSnapshotQueue[0x4D81] != record) {
            mMarker = false;
            mRecords++;
            Note(record);
        } else if (!called) { // (it leaves Pursuit's open)
            Advance();
        }
        static const char* const kCalling[] = { "sleeptalk", "metronome", "mirrormove" };
        const std::string id = Id(Text(e, "move"));
        mCalled = std::any_of(std::begin(kCalling), std::end(kCalling), [&](const char* c) { return id == c; }) &&
                  Next("move", mSide);

        const bool prepares = Ahead([](const json&, const std::string& type) { return type == "-prepare"; });
        state[0xF] &= ~0x70; // back from the air or from underground
        mHits = Ahead([&](const json& next, const std::string& type) {
                    if (type != "-hitcount") return false;
                    mHitsSaid = atoi(Text(next, "number").c_str());
                    return true;
                })
                    ? std::max(mHitsSaid, 1)
                    : 1;
        mAttackPending = !HasTag(e, "still") && !prepares;
        if (id == "naturalgift" && mAttackPending && !HasTag(e, "notarget")) sBattleActivePartyMons[mSide][1] = 0; // (no event says so)
        if (HasTag(e, "miss") || HasTag(e, "notarget")) FlushAttack(true);
    }

    void Cannot(const json& e) {
        const std::string reason = Effect(Text(e, "reason"));
        uint8_t* state = sBattleActiveMons[mSide];
        Acts(mSide);
        state[0xF] &= ~0x70;
        if (IsAbility(Text(e, "reason"))) {
            Ability(OfSide(e), Text(e, "reason").substr(9));
            if (!Tell(mSide, reason, "cant", WordsOf(e)) && !Tell(mSide, reason, "block", WordsOf(e))) Line(mSide, 0xB5);
        } else if (reason == "slp") {
            Line(mSide, 168, 4);
        } else if (reason == "par") {
            Line(mSide, 109, 54);
        } else if (reason == "frz") {
            Line(mSide, 66, 2);
        } else if (reason == "flinch") {
            Line(mSide, 90);
        } else if (reason == "recharge") {
            state[0x10] &= ~0x20;
            Line(mSide, 84);
        } else if (reason == "attract") {
            Line(mSide, 121, 6);
        } else if (reason == "disable") {
            Begin(mSide);
            func_8004C54C(kMove, Move_GetName((uint8_t)mBattle.rules->FindMove(Text(e, "move"))));
            Say(mSide, 42);
            End(mSide);
        } else if (reason == "partiallytrapped") {
            Line(mSide, 183);
        } else if (reason == "nopp") {
            Line(mSide, 146);
        } else if (!Tell(mSide, reason, "cant", WordsOf(e))) {
            mBattle.gap("a reason not to move the player has nothing for: " + e.dump());
        }
    }

    // The conditions that go with a Pokémon leaving
    void Leaves(int side) {
        const uint8_t mist = mBattle.rules->gen > 2 ? sBattleActiveMons[side][0x10] & 2 : 0; // (it is the side's there)
        BattleMon_ClearVolatileState((uint8_t)side);
        sBattleActiveMons[side][0x10] |= mist;
        if (mBattle.rules->gen == 1) sBattleTeams[side][0xB] &= ~0x18; // Light Screen, Reflect
    }

    // The ability that heals a Pokémon as it goes back; the simulator does not tell it
    void Regenerate(int side) {
        for (const json& mon : mStart["sides"][side]["pokemon"]) {
            if ((*mBattle.rows)[side][mon["index"].get<int>()] != sBattleTeams[side][0xA] || mon.value("ability", "") != "regenerator") continue;
            uint16_t most;
            memcpy(&most, sBattleActivePartyMons[side] + 0x28, 2);
            const uint16_t hp = (uint16_t)std::min(GetHp(side) + most / 3, (int)most);
            memcpy(sBattleActivePartyMons[side] + 0x26, &hp, 2);
        }
    }

    void SendOut(const json& e, bool dragged) {
        const int row = RowIndex(mMon), side = mSide;
        const uint16_t hp = (uint16_t)HpOf(e);
        const bool batonPass = mFrom == "batonpass" || mFrom == "shedtail"; // (Shed Tail leaves only its Substitute)
        uint8_t* state = sBattleActiveMons[side];
        if (mLeads) return;
        FlushAttack();
        if (mMarker) Advance();
        const bool fainted = GetHp(side) == 0;
        sBattleTeams[0][1] = sBattleTeams[1][1] = 0; // (no Pursuit of the engine's own)
        if (Port_Gimmick_IsGrown(side)) ShowdownGimmicks::SetGrown(side, false, 0); // (it fainted)
        if (dragged) {
            BattleSnapshot_BuildTargetHitHeader((uint8_t)side, Shown());
            Advance();
        } else if (!fainted && !batonPass) {
            Battle_QueueHpLossFeedback((uint8_t)side);
            mRecords += 2;
        }
        if (!fainted) Regenerate(side);
        std::array<uint8_t, 7> stages;
        memcpy(stages.data(), state + 0x1E, 7);
        std::array<uint8_t, 5> conditions;
        memcpy(conditions.data(), state + 0xD, 5);
        const uint8_t perish = state[0x17];
        uint16_t substitute;
        memcpy(&substitute, state + 0x46, 2);
        memcpy(RowOf(side, row) + 0x26, &hp, 2);
        state[0x10] &= ~0x40;
        Battle_InitializeActivePokemon((uint8_t)side, (uint8_t)row);
        const auto types = mBattle.rules->species.find(mBattle.rules->SpeciesId(sBattleActivePartyMons[side][0]));
        if (types != mBattle.rules->species.end()) SetTypes(side, types->second.types);
        const json details = e.value("details", json::object());
        if (const std::string tera = Text(details, "tera"); !tera.empty()) {
            SetTypes(side, { tera });
        } else if (const std::string now = Id(Text(details, "species")); now.find("mega") != std::string::npos || now.find("primal") != std::string::npos || now == "necrozmaultra") {
            for (const json& mon : mEnd["sides"][side]["pokemon"]) // (it stays one, and the rules do not have it)
                if (mon["index"] == mMon["index"]) SetTypes(side, mon["types"].get<std::vector<std::string>>());
        }
        BattleStats_ResetSideStages((uint8_t)side);
        Leaves(side);
        BattleMon_ClearBothInfatuation();
        state[0x26] = state[0x27] = 0;
        if (e.contains("hpStatus") && e["hpStatus"].is_object() && e["hpStatus"].value("status", "") == "tox") state[0x11] |= 1; // (since Gen 3)
        if (mFrom == "shedtail") {
            state[0x10] = conditions[3] & 0x10;
            memcpy(state + 0x46, &substitute, 2);
        } else if (batonPass) {
            memcpy(state + 0x1E, stages.data(), 7);
            state[0xD] = conditions[0] & 0x1B; // Perish Song, Foresight, a curse, a nightmare
            state[0xF] = conditions[2] & 0x80; // confusion
            state[0x10] = conditions[3] & 0x96; // Leech Seed, a Substitute, Focus Energy, Mist
            state[0x17] = perish;
            memcpy(state + 0x46, &substitute, 2);
        }
        Subject(side);
        if (dragged) {
            const int status = sBattleActivePartyMons[side][0x24];
            Say(side, 0x45);
            BattleSnapshot_BuildCurrentHeader((uint8_t)side, status & 7 ? 0x2F : status & 0x20 ? 0x2E : 0x2D);
            Advance();
        } else {
            Battle_QueueSwitchInHpMessage((uint8_t)side, fainted, batonPass);
            mRecords++;
        }
        mTargetReacted = true;
        if (mUser == side) mUser = -1;
    }

    void Faint() {
        const int side = mSide, other = Other();
        FlushAttack();
        if (mMarker) Advance();
        const uint16_t none = 0;
        memcpy(sBattleActivePartyMons[side] + 0x26, &none, 2);
        sBattleTeams[0][1] = sBattleTeams[1][1] = 0;
        Leaves(side);
        BattleContext_RecordFaintOrder((uint8_t)side, sBattleTeams[side][0xA]);
        Subjects(side, other);
        Say(side, 111);
        BattleSnapshot_BuildCurrentHeader((uint8_t)side, 28);
        Advance();
        Battle_QueueHpLossFeedback((uint8_t)side);
        mRecords += 2;
        Show();
    }

    // ---- damage ----

    // The move's hit on side: hp it is left with, or what its Substitute did (1 it held, 2 it broke)
    void Hit(int side, int hp, int substitute) {
        FlushAttack();
        if (mUser >= 0 && mHit > 0 && mHits > 1) { // the next blow
            BattleSnapshot_BuildCurrentHeader((uint8_t)mUser, 0);
            BattleSnapshot_SetCurrentMoveId(Shown());
            BattleSnapshot_SetCurrentAnimParams((uint8_t)mHit, (uint8_t)(mHits - 1));
            BattleSnapshot_BookmarkWriteSlot(0);
            Advance();
        }
        const bool last = mHit + 1 >= mHits;
        const bool ohko = Next("-ohko", -1);
        Subject(side);
        if (ohko) Say(side, 62);
        else if (mCrit) Say(side, 41);
        if (!ohko && last && mEffectiveness == kSuperEffective) Say(side, 0x25);
        if (!ohko && last && mEffectiveness == kResisted) Say(side, 0x44);
        if (substitute != 0) Say(side, 0x7D);
        if (last && mHitsSaid > 0) {
            func_8004C594(1, mHitsSaid);
            Say(side, 0x9C);
        }
        const int reaction = mCrit || ohko ? kCritical : mEffectiveness;
        BattleSnapshot_SetCurrentHitResult(reaction);
        BattleSnapshot_SetBookmarkedHitResult(0, (uint8_t)reaction);
        if (mHits > 1) BattleSnapshot_SetCurrentAnimParams((uint8_t)mHit, (uint8_t)(mHits - 1));
        if (substitute == 0) {
            if (hp < GetHp(side)) Learn(side);
            SetHp(side, hp, 2);
        }
        BattleSnapshot_BuildTargetHitHeader((uint8_t)side, Shown());
        if (substitute != 0) BattleSnapshot_SetCurrentSideFlags((uint8_t)side, 1);
        BattleSnapshot_BookmarkWriteSlot(2);
        Advance();
        if (substitute == 2) BreakSubstitute(side);
        mTargetReacted = true;
        mCrit = false;
        mHit++;
    }

    // A COM judges the other side by guessed stats until damage shows it the real ones (as BattleCommand_EmitStandardImpact)
    void Learn(int side) {
        if (mUser < 0) return;
        const bool physical = func_800630C0((uint8_t)mMove) != 0;
        if (sBattleTeams[mUser][0x49A] != 0)
            BattleMoveState_CopyPartyStatToRecord((uint8_t)side, sBattleTeams[side][0xA], physical ? 1 : 4);
        if (sBattleTeams[side][0x49A] != 0)
            BattleMoveState_CopyPartyStatToRecord((uint8_t)mUser, sBattleTeams[mUser][0xA], physical ? 0 : 3);
    }

    void BreakSubstitute(int side) {
        sBattleActiveMons[side][0x10] &= ~0x10;
        Subject(side);
        Say(side, 0x7B);
        BattleSnapshot_SetCurrentMoveId(Shown());
        BattleSnapshot_BuildCurrentHeader((uint8_t)side, 0x27);
        BattleSnapshot_BookmarkWriteSlot(3);
        Advance();
    }

    void Damage(const json& e) {
        const int hp = HpOf(e);
        const std::string cause = HasTag(e, "partiallytrapped") ? "partiallytrapped" : mFrom;
        if (cause.empty()) {
            if (mUser >= 0 && mSide != mUser) {
                Hit(mSide, hp, 0);
            } else if (hp != GetHp(mSide)) { // what a move costs its user
                Begin(mSide, true);
                SetHp(mSide, hp);
                End(mSide);
            }
            return;
        }
        FromAbility(e);
        if (cause == "confusion") {
            Begin(mSide);
            Say(mSide, 92);
            SetHp(mSide, hp);
            End(mSide, 16);
            return;
        }
        static const struct {
            const char* cause;
            uint16_t text;
            int animation;
        } kCauses[] = { { "psn", 44, 60 },       { "brn", 189, 62 },       { "leechseed", 187, 63 }, { "nightmare", 31, 64 },
                        { "curse", 139, 67 },    { "sandstorm", 0xB3, 0x48 }, { "spikes", 0x71, 0x46 }, { "recoil", 0x38, 0x14 },
                        { "jumpkick", 38, 20 },  { "highjumpkick", 38, 20 } };
        for (auto& c : kCauses) {
            if (cause != c.cause) continue;
            Begin(mSide);
            SetHp(mSide, hp);
            Say(mSide, c.text);
            const json* next = Peek();
            if (cause == "leechseed" && Next("-heal", Other()) && HasTag(*next, "silent")) SetHp(Other(), HpOf(*next));
            End(mSide, cause == "psn" && (sBattleActiveMons[mSide][0x11] & 1) ? 61 : c.animation);
            return;
        }
        if (cause != "partiallytrapped") {
            std::string line = LineFor(mSide, cause, "damage");
            if (line.empty() && !mFromAbility) line = LineFor(mSide, "default", "damage");
            Begin(mSide);
            SetHp(mSide, hp);
            if (!line.empty()) SayOwn(mSide, line);
            End(mSide, cause == "stealthrock" || cause == "gmaxsteelsurge" ? 0x46 : 20);
            return;
        }
        Begin(mSide);
        SetHp(mSide, hp);
        {
            const int move = mBattle.rules->FindMove(mFrom);
            func_8004C54C(kMove2, Move_GetName((uint8_t)move));
            Say(mSide, 161);
            End(mSide, move == 250 ? 80 : move == 83 ? 76 : move == 128 ? 88 : 69);
        }
    }

    void Heal(const json& e) {
        const int hp = HpOf(e);
        if (hp == GetHp(mSide) && (mSilent || mFrom.empty())) return;
        FromAbility(e);
        if (mSilent) {
            Begin(mSide, true);
            SetHp(mSide, hp);
            End(mSide);
        } else if (mFrom == "drain") {
            static const std::pair<int, int> kDrains[] = { { 0x8D, 0x51 }, { 0x47, 0x54 }, { 0x48, 0x52 }, { 0xCA, 0x53 } };
            int animation = 0x4A;
            for (auto& drain : kDrains)
                if (drain.first == mMove) animation = drain.second;
            Begin(mSide);
            Subjects(mSide, Other());
            SetHp(mSide, hp);
            Say(mSide, mMove == 138 ? 0xBE : 0xAF); // (138: Dream Eater)
            End(mSide, animation);
        } else if (mFrom == "leftovers") {
            Begin(mSide);
            func_8004C54C(kItem, Item_GetName(sBattleActivePartyMons[mSide][1]));
            SetHp(mSide, hp);
            Say(mSide, 0x40);
            End(mSide, 0x4A);
        } else if (mBattle.rules->FindItem(mFrom) != 0) {
            Begin(mSide);
            func_8004C54C(kItem, Item_GetName((uint8_t)mBattle.rules->FindItem(mFrom)));
            SetHp(mSide, hp);
            Say(mSide, 72);
            End(mSide, 74);
        } else {
            const bool byMove = mFrom.empty() && mUser >= 0;
            ShowdownLines::Words words;
            if (HasTag(e, "wisher")) words["NICKNAME"] = Upper(Text(e["kwargs"], "wisher"));
            const std::string line = LineFor(mSide, mFrom, "heal", words);
            Begin(mSide, byMove);
            SetHp(mSide, hp);
            if (!line.empty()) SayOwn(mSide, line);
            else Say(mSide, 0x50);
            if (byMove && mSide != mUser) EndReaction(mSide);
            else End(mSide, 0x4A);
        }
    }

    // ---- status ----

    void Status(const json& e) {
        const std::string status = Text(e, "status");
        uint8_t* row = RowOf(mSide, RowIndex(mMon));
        const int bits = StatusBits(status);
        FromAbility(e);
        if (row != sBattleActivePartyMons[mSide]) {
            row[0x24] = (uint8_t)bits;
            return;
        }
        uint8_t* state = sBattleActiveMons[mSide];
        if (mFrom == "rest") {
            Begin(mSide, true);
            Say(mSide, row[0x24] != 0 ? 0x4F : 0x4E);
            row[0x24] = (uint8_t)bits;
            state[0x11] &= ~1;
            if (Next("-heal", mSide)) SetHp(mSide, HpOf(*Peek()));
            BattleSnapshot_SetCurrentSideStatus((uint8_t)mSide, -1, 7);
            Say(mSide, 0x50);
            End(mSide);
            return;
        }
        Begin(mSide);
        row[0x24] = (uint8_t)bits;
        state[0x11] = (uint8_t)(status == "tox" ? state[0x11] | 1 : state[0x11] & ~1);
        if (bits == 7 || bits == 0x20) state[0xF] &= ~0x13;
        BattleSnapshot_SetCurrentSideStatus((uint8_t)mSide, -1, (uint16_t)bits);
        Say(mSide, bits == 7 ? 167 : status == "tox" ? 149 : bits == 8 ? 148 : bits == 0x10 ? 188 : bits == 0x20 ? 65 : 108);
        if (bits == 7) {
            if (mMarker) Advance();
            if (mUser < 0 || mSide == mUser || mMove == 0 || mTargetReacted || mFromAbility) {
                // Yawn at the end of the turn, Effect Spore...: record 12 would play the last move's effect again, and its
                // models may be gone by now. Record 4 with a parameter is falling asleep alone (fragment79_381170.c)
                BattleSnapshot_SetCurrentAnimParams(1, 0);
                End(mSide, 4);
            } else {
                BattleSnapshot_SetCurrentMoveId(Shown());
                End(mSide, 12);
                mTargetReacted = true;
            }
        } else if (mFromAbility) {
            End(mSide);
        } else {
            EndReaction(mSide);
        }
    }

    // Heal Bell and Aromatherapy up to Gen 4: one event for the whole team
    void CureTeam() {
        FlushAttack();
        Begin(mSide, true);
        for (int i = 0; i < sBattleTeams[mSide][8]; i++) RowOf(mSide, i)[0x24] = 0;
        sBattleActivePartyMons[mSide][0x24] = 0;
        sBattleActiveMons[mSide][0x11] &= ~1;
        sBattleActiveMons[mSide][0xD] &= ~1; // the nightmare
        BattleSnapshot_SetCurrentSideStatus((uint8_t)mSide, -1, 0);
        SayBell(mFrom);
        End(mSide);
    }
    void SayBell(const std::string& move) {
        if (move == "aromatherapy") SayOwn(mSide, "A soothing aroma\nfilled the area!");
        else Say(mSide, 180);
    }

    void Cure(const json& e) {
        uint8_t* row = RowOf(mSide, RowIndex(mMon));
        const std::string status = Text(e, "status");
        if (row != sBattleActivePartyMons[mSide] || mSilent) {
            row[0x24] = 0;
            if (row == sBattleActivePartyMons[mSide]) sBattleActiveMons[mSide][0x11] &= ~1;
            return;
        }
        // waking up and thawing come before the move
        const bool ownTurn = mEaten[mSide] == 0 && mFrom.empty() && (status == "slp" || (status == "frz" && Next("move", mSide)));
        FromAbility(e);
        if (ownTurn) Acts(mSide);
        Begin(mSide);
        row[0x24] = 0;
        sBattleActiveMons[mSide][0x11] &= ~1;
        sBattleActiveMons[mSide][0xD] &= ~1; // the nightmare
        BattleSnapshot_SetCurrentSideStatus((uint8_t)mSide, -1, 0);
        if (mEaten[mSide] != 0) {
            func_8004C54C(kItem, Item_GetName((uint8_t)mEaten[mSide]));
            Say(mSide, 72);
            End(mSide, 86);
        } else if (status == "slp") {
            Say(mSide, 169);
            End(mSide, 29);
        } else if (status == "frz") {
            Say(mSide, 119);
            End(mSide, 44);
        } else {
            SayOwn(mSide, NameOf(mSide) + "\nwas cured!");
            End(mSide);
        }
        mEaten[mSide] = 0;
    }

    // ---- stats ----

    static int StatIndex(const std::string& stat) {
        static const char* const kStats[7] = { "atk", "def", "spe", "spa", "spd", "accuracy", "evasion" };
        return (int)(std::find(std::begin(kStats), std::end(kStats), stat) - std::begin(kStats));
    }
    // -boost or -unboost, and the ones that follow for the same Pokémon with it
    void Boost(const json& first, const std::string& type) {
        const bool up = type == "-boost";
        const int side = mSide;
        const bool ownMove = side == mUser;
        FromAbility(first);
        if (mFrom == "rage") {
            sBattleActiveMons[side][0x1E] = (uint8_t)std::min(sBattleActiveMons[side][0x1E] + Amount(first), 13);
            Line(side, 0x43, 0x41);
            return;
        }
        Begin(side);
        bool changed = false;
        for (int said = 0;;) {
            const json& e = mEvents[mAt];
            const int stat = StatIndex(Text(e, "stat")), amount = Amount(e);
            if (stat < 7) {
                uint8_t& stage = sBattleActiveMons[side][0x1E + stat];
                stage = (uint8_t)std::clamp(stage + (up ? amount : -amount), 1, 13);
                if (stat == 6 && up && mMove == 107 && ownMove) sBattleActiveMons[side][0x2A] = 1; // Minimize
                BattleText_BindStatName((uint8_t)stat);
                if (amount == 0) Say(side, up ? 0x63 : 0x64);
                else if (up) Say(side, amount > 1 ? 144 : 143);
                else Say(side, amount > 1 ? 142 : 141);
                changed |= amount != 0;
            }
            if (++said == 3 || !Next(type.c_str(), side) || HasTag(*Peek(), "from")) break;
            mAt++;
        }
        if (!changed) {
            End(side);
        } else if (up || ownMove || mFromAbility || mUser < 0) {
            End(side, up ? 0x41 : 0x42);
        } else if (mTargetReacted) {
            End(side, 0x42);
        } else {
            BattleSnapshot_BuildTargetHitHeader((uint8_t)side, Shown());
            BattleSnapshot_OrCurrentAnimFlags(8);
            BattleSnapshot_SetCurrentHitResult(kNoDamage);
            mTargetReacted = true;
            Advance();
        }
    }

    void NoStages(int side) { memset(sBattleActiveMons[side] + 0x1E, 7, 7); }

    // ---- conditions ----

    void Start(const json& e) {
        const std::string what = Effect(Text(e, "effect"));
        const std::string arg = e.contains("args") && !e["args"].empty() ? e["args"][0].get<std::string>() : "";
        uint8_t* state = sBattleActiveMons[mSide];
        uint8_t* team = sBattleTeams[mSide];
        FromAbility(e);
        if (IsAbility(Text(e, "effect"))) {
            Ability(mSide, Text(e, "effect").substr(9));
        } else if (what == "dynamax") {
            Dynamax(true);
        } else if (what == "confusion") {
            state[0xF] |= 0x80;
            if (mSilent) return;
            Begin(mSide);
            Say(mSide, 94);
            EndReaction(mSide);
        } else if (what == "substitute") {
            Begin(mSide, true);
            state[0x10] |= 0x10;
            if (Next("-damage", mSide) && !HasTag(*Peek(), "from")) SetHp(mSide, HpOf(*Peek()));
            Say(mSide, 0x7C);
            End(mSide);
        } else if (what == "typechange") {
            std::vector<std::string> types;
            for (size_t at = 0; at <= arg.size();) {
                const size_t slash = std::min(arg.find('/', at), arg.size());
                types.push_back(arg.substr(at, slash - at));
                at = slash + 1;
            }
            if (arg.empty()) TakeForm(mSide); // (Reflect Type names none)
            else SetTypes(mSide, types);
            if (mSilent) return;
            if (TellReaction(mSide, mFrom, "typeChange", WordsOf(e))) return;
            Begin(mSide, true);
            func_8004C54C(kType, Upper(arg).c_str());
            Say(mSide, 0x3C);
            End(mSide);
        } else if (what == "disable" || what == "encore") {
            Begin(mSide);
            if (what == "disable") {
                state[0x25] = (uint8_t)mBattle.rules->FindMove(arg);
                state[0x15] = 8;
                func_8004C54C(kMove2, Move_GetName(state[0x25]));
            } else {
                state[0x11] |= 0x10;
            }
            Say(mSide, what == "disable" ? 82 : 50);
            if (mFromAbility) End(mSide);
            else EndReaction(mSide);
        } else if (what == "attract") {
            state[0xD] |= 0x80;
            Begin(mSide);
            Say(mSide, 122);
            if (mFromAbility) End(mSide);
            else EndReaction(mSide);
        } else if (what == "leechseed") {
            state[0x10] |= 0x80;
            Begin(mSide);
            Say(mSide, 186);
            EndReaction(mSide);
        } else if (what == "curse") {
            state[0xD] |= 2;
            Begin(Other(), true);
            Subjects(Other(), mSide);
            if (Next("-damage", Other()) && !HasTag(*Peek(), "from")) SetHp(Other(), HpOf(*Peek()));
            Say(Other(), 103);
            End(Other());
        } else if (what == "foresight" || what == "nightmare") {
            state[0xD] |= what == "foresight" ? 8 : 1;
            Begin(mSide);
            Say(mSide, what == "foresight" ? 0x84 : 30);
            EndReaction(mSide);
        } else if (what.rfind("perish", 0) == 0) {
            const int count = what.back() - '0';
            state[0xD] = (uint8_t)(count > 0 ? state[0xD] | 0x10 : state[0xD] & ~0x10);
            state[0x17] = (uint8_t)count;
            if (mSilent) return;
            Begin(mSide);
            func_8004C594(1, count);
            Say(mSide, 0x28);
            if (count == 0) SetHp(mSide, 0);
            End(mSide, count == 0 ? 0x57 : 0x49);
        } else if (what == "focusenergy") {
            state[0x10] |= 4;
            if (!mSilent) OwnLine(0x58);
        } else if (what == "mist") {
            state[0x10] |= 2;
            OwnLine(0x2F);
        } else if (what == "lightscreen" || what == "reflect") { // (Gen 1's go with the Pokémon)
            team[0xB] |= what == "reflect" ? 0x10 : 8;
            OwnLine(what == "reflect" ? 0x4C : 0x4B);
        } else if (what == "bide") {
            OwnLine(0x35);
        } else if (what == "futuresight") {
            OwnLine(0x80);
        } else if (what == "mimic") {
            Begin(mSide, true);
            func_8004C54C(kMove2, Move_GetName((uint8_t)mBattle.rules->FindMove(arg)));
            Say(mSide, 0x85);
            End(mSide);
        } else {
            StartOther(e, what);
        }
    }
    // A condition that only the simulator has: its line
    void StartOther(const json& e, std::string what) {
        ShowdownLines::Words words = WordsOf(e);
        if (mSilent) return;
        if (what == "typeadd") {
            TakeForm(mSide); // (the game has room for two types)
            TellReaction(mSide, "default", "typeAdd", words);
            return;
        }
        for (const char* paradox : { "protosynthesis", "quarkdrive" }) { // and the stat it raises
            if (what.rfind(paradox, 0) != 0) continue;
            words["STAT"] = StatName(what.substr(strlen(paradox)));
            what = paradox;
        }
        if (isdigit((unsigned char)what.back())) { // Stockpile
            words["NUMBER"] = what.back();
            what.pop_back();
        }
        if (!TellReaction(mSide, what, HasTag(e, "upkeep") ? "upkeep" : "start", words)) mBattle.gap("a condition the player has nothing for: " + e.dump());
    }
    static std::string StatName(const std::string& stat) {
        static const char* const kNames[] = { "ATTACK", "DEFENSE", "SPEED", "SPCL. ATK", "SPCL. DEF", "ACCURACY", "EVASIVENESS", "STATS" };
        return kNames[StatIndex(stat)];
    }
    void OwnLine(uint16_t text) {
        Begin(mSide, true);
        Say(mSide, text);
        End(mSide);
    }

    void Finish(const json& e) {
        const std::string what = Effect(Text(e, "effect"));
        uint8_t* state = sBattleActiveMons[mSide];
        uint8_t* team = sBattleTeams[mSide];
        if (IsAbility(Text(e, "effect"))) { // Neutralizing Gas, or a silent one (Flash Fire)
            if (mSilent) return;
            Begin(mSide);
            SayOwn(mSide, Upper(Text(e, "effect").substr(9)) + "\nwore off!");
            End(mSide);
        } else if (what == "dynamax") {
            Dynamax(false);
        } else if (HasTag(e, "partiallytrapped") || Names::FindMove(what) == 20 || Names::FindMove(what) == 35 || Names::FindMove(what) == 83 ||
            Names::FindMove(what) == 128 || Names::FindMove(what) == 250) {
            if (mSilent) return;
            Begin(mSide);
            func_8004C54C(kMove2, Move_GetName((uint8_t)mBattle.rules->FindMove(what)));
            Say(mSide, 162);
            End(mSide);
        } else if (what == "confusion") {
            state[0xF] &= ~0x80;
            if (mSilent) return;
            if (mEaten[mSide] != 0) {
                Begin(mSide);
                func_8004C54C(kItem, Item_GetName((uint8_t)mEaten[mSide]));
                Say(mSide, 95);
                End(mSide, 86);
                mEaten[mSide] = 0;
            } else {
                Acts(mSide);
                Line(mSide, 93);
            }
        } else if (what == "substitute") {
            if (mUser >= 0 && mUser != mSide) Hit(mSide, 0, 2);
            else {
                FlushAttack();
                BreakSubstitute(mSide);
            }
        } else if (what == "disable" || what == "encore") {
            if (what == "disable") state[0x15] = state[0x25] = 0;
            else state[0x11] &= ~0x10;
            if (!mSilent) Line(mSide, what == "disable" ? 159 : 0x31);
        } else if (what == "leechseed") {
            state[0x10] &= ~0x80;
            if (!mSilent) Line(mSide, 172);
        } else if (what == "nightmare") {
            state[0xD] &= ~1;
        } else if (what == "attract") {
            state[0xD] &= ~0x80;
        } else if (what == "focusenergy") {
            state[0x10] &= ~4;
        } else if (what == "mist") {
            state[0x10] &= ~2;
        } else if (what == "lightscreen" || what == "reflect") {
            team[0xB] &= what == "reflect" ? ~0x10 : ~8;
        } else if (what == "bide") {
            if (!mSilent) {
                Acts(mSide);
                Line(mSide, 0x36);
                ResetMove();
                SetUser(mSide, 117);
                mAttackPending = true;
            }
        } else if (what == "futuresight") {
            FlushAttack();
            ResetMove();
            SetUser(Other(), 248);
            Line(mSide, 0x81);
            mAttackPending = true;
        } else if (what == "typechange") {
            TakeForm(mSide);
        } else if (what == "doomdesire") {
            FlushAttack();
            ResetMove();
            Tell(Other(), what, "activate", WordsOf(e));
            SetUser(Other(), mBattle.rules->FindMove(what));
            mAttackPending = true;
        } else if (!mSilent && what != "toxiccounter" && !Tell(mSide, what, "end", WordsOf(e)) &&
                   !Tell(mSide, "default", "end", { { "EFFECT", Upper(Bare(Text(e, "effect"))) } })) {
            mBattle.gap("the end of a condition the player has nothing for: " + e.dump());
        }
    }

    void Activate(const json& e) {
        const std::string text = Text(e, "effect"), what = Effect(text);
        const json args = e.value("args", json::array());
        const std::string arg = !args.empty() ? args[0].get<std::string>() : "";
        const bool wraps = what == "bind" || what == "wrap" || what == "firespin" || what == "clamp" || what == "whirlpool";
        if (IsAbility(text)) {
            Ability(mSide, text.substr(9));
            for (const char* key : { "activate", "activateNoTarget", "block" })
                if (Tell(mSide, what, key, WordsOf(e))) break;
        } else if (what == "confusion") {
            Acts(mSide);
            Line(mSide, 91, 38);
        } else if (what == "attract") {
            Acts(mSide);
            Begin(mSide);
            Subjects(mSide, Other());
            Say(mSide, 120);
            End(mSide, 6);
        } else if (what == "struggle") {
            Acts(mSide);
            Line(mSide, 145);
        } else if (what == "bide") {
            Acts(mSide);
            Line(mSide, 0x35);
        } else if (wraps) {
            Begin(mSide);
            Subjects(Other(), mSide);
            Say(mSide, what == "bind" ? 0xA0 : what == "wrap" ? 0x72 : what == "clamp" ? 0x53 : 0xB7);
            End(mSide);
        } else if (what == "trapped") {
            Begin(mSide);
            Say(mSide, 0xAE);
            EndReaction(mSide);
        } else if (what == "protect" || what == "safeguard" || what == "mist") {
            FlushAttack(true);
            Begin(mSide);
            Say(mSide, what == "protect" ? 0x75 : what == "mist" ? 0x30 : 0x73);
            EndReaction(mSide, kMissed);
        } else if (what == "substitute") {
            if (mUser >= 0 && mUser != mSide) Hit(mSide, 0, 1);
        } else if (what == "endure") {
            Line(mSide, 0x62);
        } else if (what == "focusband" || what == "quickclaw") {
            Begin(mSide);
            func_8004C54C(kItem, Item_GetName((uint8_t)mBattle.rules->FindItem(what)));
            Say(mSide, what == "focusband" ? 0x86 : 151);
            End(mSide);
        } else if (what == "leppaberry" || what == "mysteryberry") {
            Begin(mSide);
            func_8004C54C(kItem, Item_GetName((uint8_t)mBattle.rules->FindItem(what)));
            Say(mSide, 153);
            End(mSide, 77);
            sBattleActivePartyMons[mSide][1] = 0;
        } else if (what == "destinybond") {
            Begin(mSide);
            Subjects(Other(), mSide);
            SetHp(Other(), 0);
            Say(mSide, 0x83);
            BattleSnapshot_SetCurrentMoveId(0xC2);
            End(Other(), 0x55);
        } else if (what == "lockon" || what == "mindreader") {
            Line(mUser >= 0 ? mUser : mSide, 0x6A);
        } else if (what == "magnitude") {
            Begin(mSide, true);
            func_8004C594(1, atoi(arg.c_str()));
            Say(mSide, 0x6B);
            const int magnitude = atoi(arg.c_str());
            BattleSnapshot_SetCurrentAnimParams((uint8_t)magnitude, (uint8_t)magnitude);
            End(mSide);
        } else if (what == "spite") {
            Begin(mSide);
            func_8004C54C(kMove2, Move_GetName((uint8_t)mBattle.rules->FindMove(arg)));
            func_8004C594(1, args.size() > 1 ? atoi(args[1].get<std::string>().c_str()) : 0);
            Say(mSide, 0x98);
            EndReaction(mSide);
        } else if (what == "healbell" || what == "aromatherapy") {
            Begin(mSide, true);
            SayBell(what);
            End(mSide);
        } else if (what == "haze") {
            OwnLine(104);
        } else if (what == "sketch" || what == "mimic") { // (Mimic: up to Gen 4)
            Begin(mSide, true);
            func_8004C54C(kMove2, Move_GetName((uint8_t)mBattle.rules->FindMove(arg)));
            Say(mSide, what == "sketch" ? 46 : 0x85);
            End(mSide);
        } else if (what == "pursuit") { // (the move is next)
        } else if (what == "beatup") {
            Begin(mUser >= 0 ? mUser : mSide);
            Say(mUser >= 0 ? mUser : mSide, 52);
            End(mUser >= 0 ? mUser : mSide);
        } else if (!TellReaction(mSide, what, "block", WordsOf(e), kMissed) && !TellReaction(mSide, what, "activate", WordsOf(e)) &&
                   !TellReaction(mSide, what, "start", WordsOf(e))) { // (Infestation and other traps)
            mBattle.gap("something the player has nothing for: " + e.dump());
        }
    }

    // ---- the field ----

    void SideCondition(const json& e, bool begins) {
        const int side = SideOf(e["side"]);
        const std::string what = Effect(Text(e, "condition"));
        uint8_t* team = sBattleTeams[side];
        static const struct {
            const char* id;
            int bit, counter;
            uint16_t begin, end;
        } kConditions[] = { { "spikes", 1, 0, 0x70, 173 },
                            { "safeguard", 4, 0xC, 0xA3, 0x59 },
                            { "lightscreen", 8, 0xD, 0x4B, 74 },
                            { "reflect", 0x10, 0xE, 0x4C, 155 } };
        for (auto& c : kConditions) {
            if (what != c.id) continue;
            team[0xB] = (uint8_t)(begins ? team[0xB] | c.bit : team[0xB] & ~c.bit);
            if (begins && c.counter != 0) team[c.counter] = 5;
            Begin(side, begins);
            Say(side, begins ? c.begin : c.end);
            if (begins && what == "spikes") EndReaction(side);
            else End(side);
            return;
        }
        if (what == "mist") {
            uint8_t& flags = sBattleActiveMons[side][0x10];
            flags = (uint8_t)(begins ? flags | 2 : flags & ~2);
            Begin(side, begins);
            if (begins) Say(side, 0x2F);
            else SayOwn(side, "The MIST around\n" + NameOf(side) + " cleared!");
            End(side);
        } else if (!TellReaction(side, what, begins ? "start" : "end")) {
            mBattle.gap("a side condition the player has nothing for: " + e.dump());
        }
    }

    // Court Change: what the game keeps of each side's conditions changes places
    void SwapSides() {
        for (int at : { 0xB, 0xC, 0xD, 0xE }) std::swap(sBattleTeams[0][at], sBattleTeams[1][at]);
        uint8_t &one = sBattleActiveMons[0][0x10], &two = sBattleActiveMons[1][0x10]; // Mist
        const uint8_t differs = (one ^ two) & 2;
        one ^= differs;
        two ^= differs;
    }

    // Terrains, rooms and the like
    void Field(const json& e, bool begins) {
        const std::string what = Effect(Text(e, "condition"));
        mSide = HasTag(e, "of") ? OfSide(e) : mUser >= 0 ? mUser : 0;
        FromAbility(e);
        if (!TellReaction(mSide, what, begins ? "start" : "end")) mBattle.gap("something on the field the player has nothing for: " + e.dump());
    }

    // A Pokémon's other form: its types and its most HP. (Its model stays: the game has none for the form)
    void TakeForm(int side) {
        const json& data = mEnd["sides"][side];
        for (const json& mon : data["pokemon"]) {
            if ((*mBattle.rows)[side][mon["index"].get<int>()] != sBattleTeams[side][0xA]) continue;
            SetTypes(side, mon["types"].get<std::vector<std::string>>());
            const uint16_t most = (uint16_t)mon["maxhp"].get<int>();
            memcpy(sBattleActivePartyMons[side] + 0x28, &most, 2);
        }
    }
    void Form(const json& e) {
        FromAbility(e);
        TakeForm(mSide);
        if (Next("-mega", mSide) || Next("-primal", mSide) || Next("-burst", mSide)) { // (it has the line)
            mForm = e.contains("details") ? Text(e["details"], "species") : "";
            return;
        }
        if (mSilent) return;
        if (!Tell(mSide, Id(Text(e, "species")), "transform") && !Tell(mSide, mFrom, "transform")) Tell(mSide, "default", "transform");
    }

    // Mega Evolution, Primal Reversion and Ultra Burst: the model stays
    void Evolve(const json& e, const std::string& type) {
        if (type == "-mega") {
            Tell(mSide, "default", "mega", { { "ITEM", ItemNamed(Text(e, "megastone")) } });
            std::string name = Upper(mForm); // "CHARIZARD-MEGA-X"
            if (const size_t at = name.find("-MEGA"); at != std::string::npos) name.erase(at, 5);
            std::replace(name.begin(), name.end(), '-', ' ');
            Tell(mSide, "default", "transformMega", { { "SPECIES", name } });
        } else {
            Tell(mSide, "default", type == "-primal" ? "primal" : "transform");
        }
    }

    // Dynamax begins or ends: the silent -heal after it has the HP and how many it can have
    void Dynamax(bool begins) {
        uint16_t most;
        memcpy(&most, sBattleActivePartyMons[mSide] + 0x28, 2);
        ShowdownGimmicks::SetGrown(mSide, !begins, most);
        const json* next = Next("-heal", mSide) ? Peek() : nullptr;
        if (next != nullptr) most = (uint16_t)(*next)["hpStatus"].value("maxhp", (int)most);
        ShowdownGimmicks::SetGrown(mSide, begins, most);
        memcpy(sBattleActivePartyMons[mSide] + 0x28, &most, 2);
        Begin(mSide);
        if (next != nullptr) SetHp(mSide, HpOf(*next));
        SayOwn(mSide, LineFor(mSide, "dynamax", begins ? "start" : "end"));
        End(mSide);
    }

    // A weather the game does not have. The heavy rain and harsh sunlight look like its own rain and sun
    void OtherWeather(const json& e, const std::string& id, int weather) {
        static const int kAnimation[3][2] = { { kIdle, kIdle }, { 0x32, 0x35 }, { 0x31, 0x34 } };
        const bool ends = Text(e, "weather") == "none", upkeep = HasTag(e, "upkeep");
        mSide = HasTag(e, "of") ? OfSide(e) : upkeep || ends || mUser < 0 ? 0 : mUser;
        FromAbility(e);
        const int looks = WeatherId(id);
        if (!Tell(mSide, id, ends ? "end" : upkeep ? "upkeep" : "start", {}, kAnimation[looks][ends]) && !upkeep)
            mBattle.gap("a weather the game does not have: " + e.dump());
        Battle0()[0x9C4] = (uint8_t)weather;
    }

    void Weather(const json& e) {
        static const uint16_t kText[4][3] = { { 0, 0, 0 }, { 0x23, 0x22, 0x21 }, { 0x8A, 0x3B, 0x3A }, { 178, 0xB1, 0xB0 } };
        static const int kAnimation[4][2] = { { 0, 0 }, { 0x32, 0x35 }, { 0x31, 0x34 }, { 0x30, 0x33 } };
        const std::string id = Id(Text(e, "weather"));
        uint8_t* battle = Battle0();
        const int weather = WeatherId(id);
        const std::string before = mWeather;
        mWeather = id == "none" ? "" : id;
        if (const std::string own = id == "none" ? before : id; own != "raindance" && own != "sunnyday" && own != "sandstorm" && !own.empty()) {
            OtherWeather(e, own, weather);
            return;
        }
        const int shown = weather != 0 ? weather : battle[0x9C4] & 3;
        if (shown == 0) return;
        if (mFromAbility) {
            mSide = OfSide(e);
            FromAbility(e);
        }
        const bool upkeep = HasTag(e, "upkeep");
        const int side = upkeep || weather == 0 || mUser < 0 ? 0 : mUser;
        if (weather != 0) battle[0x9C4] = (uint8_t)weather;
        Begin(side, weather != 0 && !upkeep);
        Say(side, kText[shown][weather == 0 ? 2 : upkeep ? 1 : 0]);
        End(side, kAnimation[shown][weather == 0]);
        if (weather == 0) battle[0x9C4] = 0;
        else if (!upkeep) battle[0x9C5] = 5;
    }

    // ---- the rest ----

    void Transform(const json& e) {
        const int target = SideOf(e["target"]);
        uint8_t *state = sBattleActiveMons[mSide], *from = sBattleActiveMons[target];
        FlushAttack();
        if (mMarker || mUser < 0) { // Imposter: there is no move
            BattleSnapshot_BuildUserActionFailHeader((uint8_t)mSide);
            Advance();
        }
        state[0x11] |= 8;
        state[0] = from[0];
        memcpy(state + 1, from + 1, 2);
        memcpy(state + 5, from + 5, 4);
        memcpy(state + 0x1E, from + 0x1E, 7);
        memcpy(state + 0x2C, from + 0x2C, 4);
        memcpy(state + 0x32, from + 0x32, 0x14);
        memcpy(state + 0x50, from + 0x50, 4);
        for (const json& mon : mEnd["sides"][mSide]["pokemon"]) // a Terastallized Pokémon keeps its type
            if (mon["index"] == mMon["index"] && !Text(mon, "terastallized").empty()) SetTypes(mSide, { Text(mon, "terastallized") });
        BattleSnapshot_SetPrevSideAppearance((uint8_t)mSide);
        Subjects(mSide, target);
        func_8004C54C(kOtherSpecies, Species_GetName(from[0]));
        Say(mSide, 0x3D);
        End(mSide);
    }

    void Fail(const json& e) {
        const std::string action = Text(e, "action"), what = Effect(action);
        FromAbility(e);
        if (mFromAbility && what == "unboost") return;
        const int bits = StatusBits(what);
        const uint16_t text = bits == 7 ? 32 : bits == 8 ? 150 : bits == 0x40 ? 110
                              : what == "substitute" ? (HasTag(e, "weak") ? 0x7F : 0x7E)
                              : what == "heal" ? 0x76 : 0xB5;
        if (text == 0xB5 && !what.empty() && TellReaction(mSide, what, "fail", WordsOf(e), kMissed)) return;
        FlushAttack(true);
        Begin(mSide);
        Say(mSide, text);
        EndReaction(mSide, kMissed);
    }

    // The item a Pokémon loses, if not by eating it
    void LoseItem(const json& e) {
        if (mSilent || HasTag(e, "eat")) return;
        const ShowdownLines::Words words = { { "ITEM", ItemNamed(Text(e, "item")) } };
        if (!TellReaction(mSide, mFrom, "removeItem", words)) TellReaction(mSide, "default", "removeItem", words);
    }

    void Swap(const json& e) {
        const std::string stats = Text(e, "stats");
        const int side = SideOf(e["source"]);
        for (int k = 0; k < 7; k++) {
            static const char* const kStats[7] = { "atk", "def", "spe", "spa", "spd", "accuracy", "evasion" };
            if (stats.empty() || stats.find(kStats[k]) != std::string::npos) std::swap(sBattleActiveMons[0][0x1E + k], sBattleActiveMons[1][0x1E + k]);
        }
        TellReaction(side, "default", stats.empty() ? "swapBoost" : stats.find("atk") != std::string::npos ? "swapOffensiveBoost" : "swapDefensiveBoost");
    }

    // -clearboost, -clearnegativeboost, -clearpositiveboost, -invertboost
    void ChangeStages(const json& e, const std::string& type) {
        if (type == "-clearpositiveboost") mSide = SideOf(e["target"]); // (Spectral Thief)
        uint8_t* stages = sBattleActiveMons[mSide] + 0x1E;
        for (int k = 0; k < 7; k++) {
            if (type == "-invertboost") stages[k] = (uint8_t)(14 - stages[k]);
            else if (type == "-clearboost" || (type == "-clearpositiveboost") == (stages[k] > 7)) stages[k] = 7;
        }
        if (!mSilent) TellReaction(mSide, "default", type == "-invertboost" ? "invertBoost" : "clearBoost");
    }

    void Event(const json& e, const std::string& type) {
        const std::string item = Effect(Text(e, "item"));
        if (type == "move") {
            Move(e);
        } else if (type == "cant") {
            Cannot(e);
        } else if (type == "switch" || type == "drag") {
            SendOut(e, type == "drag");
        } else if (type == "faint") {
            Faint();
        } else if (type == "residual") {
            FlushAttack();
            mUser = mActing = -1;
            mResidual = true;
            Show();
        } else if (type == "upkeep") {
            for (int side = 0; side < 2; side++) sBattleActiveMons[side][0xD] &= ~0x24; // Protect, Endure
        } else if (type == "-damage") {
            Damage(e);
        } else if (type == "-heal") {
            Heal(e);
        } else if (type == "-sethp") {
            const json* next = Peek();
            if (HpOf(e) == GetHp(mSide) && mSilent) return;
            Begin(mUser >= 0 ? mUser : mSide, true);
            SetHp(mSide, HpOf(e));
            if (Next("-sethp", Other())) SetHp(Other(), HpOf(*next));
            Say(mSide, 70);
            End(mUser >= 0 ? mUser : mSide);
        } else if (type == "-supereffective") {
            mEffectiveness = kSuperEffective;
        } else if (type == "-resisted") {
            mEffectiveness = kResisted;
        } else if (type == "-crit") {
            mCrit = true;
        } else if (type == "-miss") {
            const int target = mUser >= 0 ? 1 - mUser : Other(), user = 1 - target;
            FlushAttack(true);
            Begin(target);
            Subjects(user, target);
            Say(user, 85);
            EndReaction(target, kMissed);
        } else if (type == "-immune") {
            FromAbility(e);
            FlushAttack(true);
            Begin(mSide);
            Say(mSide, HasTag(e, "ohko") ? 191 : 102);
            EndReaction(mSide, kMissed);
        } else if (type == "-fail") {
            Fail(e);
        } else if (type == "-notarget" || type == "-nothing") {
            mSide = mUser >= 0 ? mUser : mSide;
            OwnLine(type == "-nothing" ? 0x87 : 0xB5);
        } else if (type == "-status") {
            Status(e);
        } else if (type == "-curestatus") {
            Cure(e);
        } else if (type == "-cureteam") {
            CureTeam();
        } else if (type == "-boost" || type == "-unboost") {
            Boost(e, type);
        } else if (type == "-setboost") {
            sBattleActiveMons[mSide][0x1E + StatIndex(Text(e, "stat")) % 7] = (uint8_t)(7 + Amount(e));
            Line(mSide, mFrom == "bellydrum" ? 0x39 : 143, 0x41);
        } else if (type == "-clearallboost") {
            for (int side = 0; side < 2; side++) NoStages(side);
            if (mSilent) return;
            mSide = mUser >= 0 ? mUser : 0;
            OwnLine(104);
        } else if (type == "-copyboost") {
            memcpy(sBattleActiveMons[mSide] + 0x1E, sBattleActiveMons[Other()] + 0x1E, 7);
            Begin(mSide, true);
            Subjects(mSide, Other());
            Say(mSide, 0x49);
            End(mSide);
        } else if (type == "-start") {
            Start(e);
        } else if (type == "-end") {
            Finish(e);
        } else if (type == "-activate") {
            Activate(e);
        } else if (type == "-sidestart" || type == "-sideend") {
            SideCondition(e, type == "-sidestart");
        } else if (type == "-weather") {
            Weather(e);
        } else if (type == "-prepare") {
            Prepare(mBattle.rules->FindMove(Text(e, "move")));
        } else if (type == "-mustrecharge") {
            sBattleActiveMons[mSide][0x10] |= 0x20;
        } else if (type == "-singleturn" || type == "-singlemove") {
            const std::string what = Effect(Text(e, "move"));
            uint8_t* state = sBattleActiveMons[mSide];
            if (what == "protect" || what == "detect") {
                state[0xD] |= 4;
                OwnLine(0x74);
            } else if (what == "endure") {
                state[0xD] |= 0x20;
                OwnLine(0x61);
            } else if (what == "destinybond") {
                state[0x11] |= 0x40;
                OwnLine(0x82);
            } else if (!mSilent && what != "rage" && !TellReaction(mSide, what, "start", WordsOf(e)) && !TellReaction(mSide, what, "activate", WordsOf(e))) {
                mBattle.gap("something for a turn the player has nothing for: " + e.dump());
            }
        } else if (type == "-item") {
            FromAbility(e);
            const int id = mBattle.rules->FindItem(item);
            if (mMon.is_object()) sBattleActivePartyMons[mSide][1] = (uint8_t)id; // (Frisk of Gen 4 and 5 does not say whose it is)
            const ShowdownLines::Words words = { { "ITEM", ItemNamed(Text(e, "item")) } };
            if (mFrom == "frisk" && Tell(OfSide(e), mFrom, "activate", words)) return;
            static const char* const kTaking[] = { "thief", "covet", "magician", "pickpocket" };
            if (std::none_of(std::begin(kTaking), std::end(kTaking), [&](const char* by) { return mFrom == by; })) {
                if (!Tell(mSide, mFrom, "addItem", words)) Tell(mSide, "default", "addItem", words);
                return;
            }
            sBattleActivePartyMons[Other()][1] = 0; // (Magician's and Pickpocket's victim has no event of its own)
            Begin(mSide);
            Subjects(mSide, Other());
            func_8004C54C(kItem, Item_GetName((uint8_t)id));
            Say(mSide, 0x2D);
            End(mSide);
        } else if (type == "-enditem") {
            sBattleActivePartyMons[mSide][1] = 0;
            mEaten[mSide] = HasTag(e, "eat") ? mBattle.rules->FindItem(item) : 0;
            LoseItem(e);
        } else if (type == "-ability") {
            const std::string ability = Text(e, "ability");
            Ability(mSide, mFromAbility ? Text(e["kwargs"], "from").substr(9) : ability);
            if (!mFrom.empty() && Tell(mSide, mFrom, "changeAbility", { { "ABILITY", Upper(ability) } })) return;
            if (!mFrom.empty()) Tell(mSide, "default", "changeAbility", { { "ABILITY", Upper(ability) } });
            else if (!Tell(mSide, Id(ability), "start")) Tell(mSide, Id(ability), "activate");
        } else if (type == "-endability") {
            if (!Tell(mSide, mFrom.empty() ? "gastroacid" : mFrom, "start")) mBattle.gap("the end of an ability the player has nothing for: " + e.dump());
        } else if (type == "-formechange" || type == "detailschange" || type == "replace") {
            Form(e);
        } else if (type == "-mega" || type == "-primal" || type == "-burst") {
            Evolve(e, type);
        } else if (type == "-zpower") {
            Tell(mSide, "default", "zPower");
        } else if (type == "-zbroken") {
            TellReaction(mSide, "default", "zBroken");
        } else if (type == "Stellar" || ShowdownRules::TypeId(type) >= 0) { // ("-terastallize", whose "type" is the Tera Type)
            SetTypes(mSide, { type });
            Tell(mSide, "default", "terastallize", { { "TYPE", Upper(type) } });
        } else if (type == "-clearboost" || type == "-clearnegativeboost" || type == "-clearpositiveboost" || type == "-invertboost") {
            ChangeStages(e, type);
        } else if (type == "-swapboost") {
            Swap(e);
        } else if (type == "-swapsideconditions") {
            SwapSides();
        } else if (type == "-block") {
            const std::string what = Effect(Text(e, "effect"));
            if (IsAbility(Text(e, "effect"))) Ability(OfSide(e), Text(e, "effect").substr(9));
            if (!TellReaction(mSide, what, "block", WordsOf(e), kMissed)) Fail(e);
        } else if (type == "-fieldstart" || type == "-fieldend") {
            Field(e, type == "-fieldstart");
        } else if (type == "-transform") {
            Transform(e);
        } else if (type == "-fieldactivate") {
            const std::string what = Effect(Text(e, "condition"));
            mSide = mUser >= 0 ? mUser : mSide;
            if (what == "perishsong") {
                OwnLine(63);
                BattleSnapshot_BuildCurrentHeader((uint8_t)mSide, 89);
                Advance();
            } else if (what == "payday") {
                OwnLine(0x88);
            } else if (!TellReaction(mSide, what, "activate", WordsOf(e))) {
                mBattle.gap("something on the field the player has nothing for: " + e.dump());
            }
        } else if (type == "-anim") {
            sBattleActiveMons[mSide][0xF] &= ~0x70;
            SetUser(mSide, mBattle.rules->FindMove(Text(e, "move")));
            mAttackPending = true;
        } else if (type == "-message") {
            FlushAttack(true);
        } else {
            static const char* const kFrame[] = { "", "player", "teamsize", "gametype", "gen", "tier", "rule", "rated", "start", "clearpoke",
                                                  "poke", "turn", "win", "tie", "-hitcount", "-ohko",
                                                  "-hint", "-combine", "-candynamax", "-center", "message", "debug" };
            if (std::none_of(std::begin(kFrame), std::end(kFrame), [&](const char* known) { return type == known; }))
                mBattle.gap("an event the player has nothing for: " + e.dump());
        }
    }

    void Prepare(int move) {
        static const struct {
            int move;
            uint16_t text;
            int animation, away;
        } kCharges[] = { { 0xD, 0x51, 0x16, 0 },  { 0x4C, 0xAA, 0x17, 0 },    { 0x82, 0x9E, 0x18, 0 },
                         { 0x8F, 0x37, 0x19, 0 }, { 0x13, 0x69, 0x1A, 0x40 }, { 0x5B, 0x24, 0x1B, 0x20 } };
        mAttackPending = false;
        for (auto& charge : kCharges) {
            if (charge.move != move) continue;
            Subject(mSide);
            Say(mSide, charge.text);
            BattleSnapshot_SetCurrentMoveId(Shown());
            BattleSnapshot_BuildCurrentHeader((uint8_t)mSide, (uint8_t)charge.animation);
            sBattleActiveMons[mSide][0xF] |= 0x10 | charge.away;
            Advance();
            return;
        }
        const auto effects = EffectsOfMove();
        const int animation = effects != nullptr ? MoveEffects::ChargeAnimation(*effects) : 0;
        if (animation == 0) {
            Tell(mSide, mBattle.rules->MoveId(move), "prepare");
            return;
        }
        Begin(mSide);
        if (const std::string line = LineFor(mSide, mBattle.rules->MoveId(move), "prepare"); !line.empty()) SayOwn(mSide, line);
        BattleSnapshot_SetCurrentMoveId(Shown());
        End(mSide, animation);
    }
};

} // namespace

int WeatherId(const std::string& id) {
    return id == "raindance" || id == "primordialsea" ? 1 : id == "sunnyday" || id == "desolateland" ? 2 : id == "sandstorm" ? 3 : 0;
}

void SetTypes(int side, const std::vector<std::string>& types) {
    if (types.empty()) return;
    const int first = ShowdownRules::TypeId(types.front()), last = ShowdownRules::TypeId(types[types.size() > 1]);
    if (first >= 0) sBattleActiveMons[side][1] = (uint8_t)first;
    if (last >= 0) sBattleActiveMons[side][2] = (uint8_t)last;
}

void Play(const Battle& battle, const json& log, bool leads) {
    Player(battle, log, leads).Run();
}

} // namespace ShowdownPlayer
