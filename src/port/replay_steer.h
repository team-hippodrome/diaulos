#ifndef REPLAY_STEER_H
#define REPLAY_STEER_H
// Steering for Showdown battles replayed by Mobile Stadium's Watch Battle (replay_steer.c, tools/showdown_replay)

enum {
    // rolls that succeed below a threshold (Port_ReplaySteer_Roll)
    REPLAY_STEER_PARALYSIS,
    REPLAY_STEER_HIT,
    REPLAY_STEER_CRITICAL,
    REPLAY_STEER_EFFECT,
    REPLAY_STEER_CONFUSION_HIT, // hurts itself in its confusion
    REPLAY_STEER_LOVE,          // moves in spite of its love (immobilised at or above the threshold)
    REPLAY_STEER_THAW,          // thaws out at the end of the turn
    REPLAY_STEER_PROTECT,       // Protect / Detect / Endure works (the roll is 1 + value, value below the threshold)
    REPLAY_STEER_FOCUS_BAND,    // the target's Focus Band holds
    REPLAY_STEER_ROLLS,
    // picks (Port_ReplaySteer_Pick)
    REPLAY_STEER_SLEEP_TALK = REPLAY_STEER_ROLLS, // Sleep Talk's move slot
    REPLAY_STEER_DRAG,          // Roar / Whirlwind's party row
    REPLAY_STEER_HITS,          // a 2-5 hit move's hits, minus 2
    REPLAY_STEER_RAMPAGE,       // Outrage / Thrash / Petal Dance's extra turns, minus 1
    REPLAY_STEER_TRI_ATTACK,    // Tri Attack's status: 1 paralysis, 2 freeze, 3 burn (pret/pokecrystal TriStatusChance)
    REPLAY_STEER_METRONOME,     // the move Metronome calls
    REPLAY_STEER_MAGNITUDE,     // Magnitude's number, 4-10
    REPLAY_STEER_PRESENT,       // Present's roll: 255 heals, else damages
    REPLAY_STEER_SPITE,         // the PP Spite takes, minus 2
    REPLAY_STEER_CONVERSION2,   // Conversion 2's type, and Conversion's
    REPLAY_STEER_TRIPLE_KICK,   // how many times Triple Kick hits (1-3)
    REPLAY_STEER_RAGE,          // the hit raises the target's Rage (Showdown battles)
    REPLAY_STEER_RECOIL,        // the move has recoil (Showdown battles)
    REPLAY_STEER_ENCORE,        // the move Encore locks the target into (Showdown battles)
    REPLAY_STEER_PSYCH_UP,      // Psych Up works (Showdown battles)
    REPLAY_STEER_FAIL,          // Counter or Mirror Coat fails (Showdown battles)
};

#ifdef __cplusplus
extern "C" {
#endif
// a battle starts: playback = Watch Battle of a record (sBattleContext[0x9C2] == 2), seed = the record's seed
void Port_ReplaySteer_Begin(int playback, unsigned seed);
int Port_ReplaySteer_Active(void);
// command phases the steering file holds (0: none, the record's own commands play)
int Port_ReplaySteer_Commands(void);
// the command of side in phase (sBattleSelectionCount before it counts the phase); natural if the file has none for it
int Port_ReplaySteer_Command(int side, int phase, int natural);
// how many phases the watch plays: the file's count, else natural (the record's +0x6B)
int Port_ReplaySteer_PhaseCount(int natural);
// the status byte of a sleeping Pokémon about to act, with its counter set so it stays asleep or wakes as logged
unsigned char Port_ReplaySteer_SleepStatus(unsigned char side, unsigned char status);
// the confusion counter of the acting side before it counts down, so it stays confused or snaps out as logged
unsigned char Port_ReplaySteer_ConfusionCounter(unsigned char counter);
// a random roll of the acting side (sBattleAttackerSide) that succeeds below threshold, forced to the logged outcome
unsigned char Port_ReplaySteer_Roll(int kind, unsigned char roll, int threshold);
// the same for a roll of side (end of turn rolls, such as thawing)
unsigned char Port_ReplaySteer_RollSide(int kind, int side, unsigned char roll, int threshold);
// a random pick (Sleep Talk's move slot, Roar's party row, hits, rampage turns): the logged one once, then natural
int Port_ReplaySteer_Pick(int kind, int natural);
// the damage of a hit: base * roll / 255 with the roll (217-255) that leaves the target at the logged HP percentage
int Port_ReplaySteer_Damage(int base, int roll);
// Battle_SelectTurnOrder's result with the logged order when both sides used a move
int Port_ReplaySteer_Order(int order);

// ---- live steering: a battle Showdown's simulator decides (showdown_battle.cpp) ----
// The rolls of what the engine plays until its next command phase, as the lines above without a phase of their own
// (phase 0), with exact HP: hpq=<hp>,k,b lists each hit's outcome (the HP it leaves, k: the Substitute stands, b: it
// breaks), confhp=<hp> what hurting itself leaves. NULL ends it.
void Port_ReplaySteer_Live(const char* text);
// The damage of a hit about to be applied (BattleDamage_ApplyDamageToTarget), so that it leaves the listed HP
int Port_ReplaySteer_HitDamage(int damage);
// The acting side's Future Sight arrives: from here on the hit check is about it
void Port_ReplaySteer_FutureSight(void);
// Whether the simulator has the acting side's move miss
int Port_ReplaySteer_LiveMiss(void);
// The damage a Pokémon does to itself in its confusion
int Port_ReplaySteer_ConfusionDamage(int damage);
// Which side goes first when both switch
int Port_ReplaySteer_SwitchOrder(int side);
// Which outcomes the engine never asked for (hits, critical hits, full paralysis...): their count, named in out
int Port_ReplaySteer_Unplayed(char* out, int size);
#ifdef __cplusplus
}
#endif
#endif
