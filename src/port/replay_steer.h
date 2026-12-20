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
};

#ifdef __cplusplus
extern "C" {
#endif
// a battle starts: playback = Watch Battle of a record (D_841951F0[0x9C2] == 2), seed = the record's seed
void Port_ReplaySteer_Begin(int playback, unsigned seed);
int Port_ReplaySteer_Active(void);
// command phases the steering file holds (0: none, the record's own commands play)
int Port_ReplaySteer_Commands(void);
// the command of side in phase (D_8419527C before it counts the phase); natural if the file has none for it
int Port_ReplaySteer_Command(int side, int phase, int natural);
// how many phases the watch plays: the file's count, else natural (the record's +0x6B)
int Port_ReplaySteer_PhaseCount(int natural);
// the status byte of a sleeping Pokémon about to act, with its counter set so it stays asleep or wakes as logged
unsigned char Port_ReplaySteer_SleepStatus(unsigned char side, unsigned char status);
// the confusion counter of the acting side before it counts down, so it stays confused or snaps out as logged
unsigned char Port_ReplaySteer_ConfusionCounter(unsigned char counter);
// a random roll of the acting side (D_841951BC) that succeeds below threshold, forced to the logged outcome
unsigned char Port_ReplaySteer_Roll(int kind, unsigned char roll, int threshold);
// the same for a roll of side (end of turn rolls, such as thawing)
unsigned char Port_ReplaySteer_RollSide(int kind, int side, unsigned char roll, int threshold);
// a random pick (Sleep Talk's move slot, Roar's party row, hits, rampage turns): the logged one once, then natural
int Port_ReplaySteer_Pick(int kind, int natural);
// the damage of a hit: base * roll / 255 with the roll (217-255) that leaves the target at the logged HP percentage
int Port_ReplaySteer_Damage(int base, int roll);
// the Sleep Clause's "a Pokémon of the target's party is asleep" with Showdown's rule when the log put it to sleep
int Port_ReplaySteer_SleepClause(int asleepInParty);
// Battle_SelectTurnOrder's result with the logged order when both sides used a move
int Port_ReplaySteer_Order(int order);
#ifdef __cplusplus
}
#endif
#endif
