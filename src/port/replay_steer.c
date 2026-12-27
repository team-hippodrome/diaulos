// Steering for a Showdown battle replayed by Mobile Stadium's Watch Battle (src/port/showdown_replay.cpp converts it).
//
// The record a replay is built into is the game's own battle record: the teams, the seed of the battle's random numbers
// and every command phase's choices, which fragment 79 plays back (sBattleContext[0x9C2] == 2). That replays a battle
// fought in Stadium 2 exactly, but a Showdown battle's rolls (hits, critical hits, damage, sleep turns...) came from
// Showdown's random numbers. The converter also writes steering, the outcome of each roll as the log shows it (for a
// replay dropped onto the window, kept by showdown_replay_game.cpp; else <save>.mobile.steer); while the record with
// its seed is watched, the hooks below make those rolls come out that way:
//   S <seed>                    the record's seed (only that record is steered)
//   C <phase> <1P> <2P>         the commands of a phase (hex nibbles as in the record), so battles can run past the
//                               record's 103 command bytes
//   N <count>                   how many phases the watch plays
//   O <phase> <side>            which side moves first in a turn where neither switched
//   A <phase> <side> key=value  one action of <side> in command phase <phase>; a key that is left out is not steered:
//      sleep=s|w     stays asleep / wakes up         conf=s|w     stays confused / snaps out
//      para=0|1      fully paralysed                 confhit=0|1  hurts itself in its confusion
//      hit=0|1       the move hits                   love=0|1     immobilised by love
//      crit=0|1      a critical hit                  thaw=0|1     thaws out at the end of the turn
//      eff=0|1       its secondary effect happens    prot=0|1     Protect / Detect / Endure works
//      hp=0..100     leaves the target at hp% (Showdown's ceil(100 * hp / max), 99 below full)
//      call=<move>   Sleep Talk calls it              drag=<row>  Roar / Whirlwind drags in that party row
//      band=0|1      the target's Focus Band holds   sub=0|1      the hit breaks the target's Substitute
//      hits=2..5     a 2-5 hit move's hits           ramp=1|2     extra turns of Outrage / Thrash / Petal Dance
//      tri=1|2|3     Tri Attack paralyses / freezes / burns
// The phase is the record's command index, sBattleSelectionCount - 1 once a phase's commands are in. Everything else is the
// game's own code: damage keeps the game's formula and only the 217-255 roll is chosen, unless no roll reaches the
// logged percentage (then the damage is set and the line says "nudged").
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "replay_steer.h"
#include "showdown_replay.h"

extern int sBattleSelectionCount;
extern unsigned char sBattleAttackerSide, sBattleDefenderSide;
extern unsigned char *sBattleActivePartyMons[2], *sBattleActiveMons[2];
extern int Port_GbMobilePath(int channel, const char *suffix, char *out, size_t size);

#define MAX_ACTIONS 1024
#define MAX_PHASES 256
#define MAX_HITS 12
#define HIT_SUB_STANDS -1
#define HIT_SUB_BREAKS -2

enum {
    F_SLEEP, F_PARA, F_HIT, F_CRIT, F_HP, F_EFF, F_CALL, F_DRAG, F_CONF, F_CONFHIT, F_LOVE, F_THAW, F_PROT,
    F_BAND, F_HITS, F_RAMP, F_SUB, F_TRI, F_MAG, F_PRES, F_SPITE, F_CONV2, F_CONFHP, F_FSHIT, F_RAGE, F_FAIL, F_RECOIL, F_ENCORE, F_PSYCH, F_COUNT
};
static const char *const kFieldNames[F_COUNT] = { "sleep", "para", "hit", "crit", "hp", "eff", "call", "drag",
                                                  "conf", "confhit", "love", "thaw", "prot", "band", "hits", "ramp",
                                                  "sub", "tri", "mag", "pres", "spite", "conv2", "confhp", "fshit", "rage", "fail", "recoil", "encore", "psych" };
// the field each roll kind reads, and what it is called in the log lines
static const int kRollField[REPLAY_STEER_ROLLS] = { F_PARA, F_HIT, F_CRIT, F_EFF, F_CONFHIT, F_LOVE, F_THAW, F_PROT,
                                                    F_BAND };
static const char *const kRollWhat[REPLAY_STEER_ROLLS] = { "fully paralysed", "hits", "critical hit",
                                                           "secondary effect", "hurts itself in confusion",
                                                           "immobilised by love", "thaws out", "protects",
                                                           "Focus Band holds" };

typedef struct {
    short phase;
    signed char side;
    int v[F_COUNT]; // -1: not steered; 's' / 'w' for sleep and conf
    unsigned char used[F_COUNT];
    short hits[MAX_HITS]; // live: each hit's outcome, the HP it leaves or HIT_*
    int hitCount, hitNext;
    char label[48];
} SteerAction;

static struct {
    int active;
    int live; // the simulator's (Port_ReplaySteer_Live): one phase at a time, exact HP
    unsigned seed;
    int actions, phases;
    SteerAction action[MAX_ACTIONS];
    signed char order[MAX_PHASES];       // -1: not steered
    unsigned char command[MAX_PHASES][2];
    unsigned char hasCommand[MAX_PHASES];
    int nudges, steered;
} s;

static int Phase(void) {
    return s.live ? 0 : sBattleSelectionCount - 1;
}

static const char *Side(int side) {
    return side ? "2P" : "1P";
}

static SteerAction *Find(int side) {
    int phase = Phase();
    for (int i = 0; i < s.actions; i++) {
        if (s.action[i].phase == phase && s.action[i].side == side) {
            return &s.action[i];
        }
    }
    return NULL;
}

static void ParseFields(SteerAction *x, char *text) {
    for (char *tok = strtok(text, " \t\r\n"); tok != NULL; tok = strtok(NULL, " \t\r\n")) {
        char *eq = strchr(tok, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = 0;
        if (strcmp(tok, "hpq") == 0) {
            for (char *v = eq + 1; *v != 0 && x->hitCount < MAX_HITS; v += strcspn(v, ","), v += *v == ',') {
                x->hits[x->hitCount++] = *v == 'k' ? HIT_SUB_STANDS : *v == 'b' ? HIT_SUB_BREAKS : (short)atoi(v);
            }
            continue;
        }
        for (int f = 0; f < F_COUNT; f++) {
            if (strcmp(tok, kFieldNames[f]) == 0) {
                char *v = eq + 1;
                x->v[f] = *v == '-' && v[1] == 0 ? -1 : (*v == 's' || *v == 'w') ? *v : atoi(v);
            }
        }
    }
}

// Reads a steering file's text (the lines above); 1 when it is the one of the record with this seed
static int Parse(const char *text, unsigned seed) {
    char line[512];
    int seedOk = 0;

    s.actions = s.phases = 0;
    memset(s.order, -1, sizeof s.order);
    memset(s.hasCommand, 0, sizeof s.hasCommand);
    while (*text != 0) {
        size_t n = strcspn(text, "\n");
        size_t keep = n < sizeof line - 1 ? n : sizeof line - 1;
        char *hash, *label, *p;
        unsigned v, c1, c2;
        int a, b, at;

        memcpy(line, text, keep);
        line[keep] = 0;
        text += n + (text[n] == '\n');
        hash = strchr(line, '#');
        label = hash != NULL ? hash + 1 : NULL;
        p = line + strspn(line, " ");
        if (hash != NULL) {
            *hash = 0;
        }
        if (sscanf(p, "S %u", &v) == 1) {
            seedOk = v == seed;
        } else if (sscanf(p, "C %d %x %x", &a, &c1, &c2) == 3 && a >= 0 && a < MAX_PHASES) {
            s.command[a][0] = (unsigned char)c1;
            s.command[a][1] = (unsigned char)c2;
            s.hasCommand[a] = 1;
        } else if (sscanf(p, "N %d", &a) == 1) {
            s.phases = a < 0 ? 0 : a > MAX_PHASES - 1 ? MAX_PHASES - 1 : a;
        } else if (sscanf(p, "O %d %d", &a, &b) == 2 && a >= 0 && a < MAX_PHASES) {
            s.order[a] = (signed char)b;
        } else if (sscanf(p, "A %d %d %n", &a, &b, &at) == 2 && s.actions < MAX_ACTIONS) {
            SteerAction *x = &s.action[s.actions++];

            memset(x, 0, sizeof *x);
            for (int i = 0; i < F_COUNT; i++) {
                x->v[i] = -1;
            }
            x->phase = (short)a;
            x->side = (signed char)b;
            ParseFields(x, p + at);
            if (label != NULL) {
                snprintf(x->label, sizeof x->label, "%s", label + strspn(label, " "));
                x->label[strcspn(x->label, "\r\n")] = 0;
            }
        }
    }
    return seedOk;
}

// A steering file next to a cart's save (<save>.mobile.steer: tools/showdown_replay's showdown_to_mobile)
static int LoadFile(const char *path, unsigned seed) {
    FILE *f = fopen(path, "rb");
    char *text;
    long size;
    int ok;

    if (f == NULL) {
        return 0;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    text = size >= 0 ? malloc((size_t)size + 1) : NULL;
    if (text == NULL) {
        fclose(f);
        return 0;
    }
    text[fread(text, 1, (size_t)size, f)] = 0;
    fclose(f);
    ok = Parse(text, seed);
    free(text);
    return ok;
}

void Port_ReplaySteer_Begin(int playback, unsigned seed) {
    char path[1024];
    const char *text;

    s.active = s.live = 0;
    s.nudges = s.steered = 0;
    if (!playback) {
        return;
    }
    // a replay dropped onto the window (showdown_replay_game.cpp), else a cart's steering file
    if ((text = Port_ShowdownReplays_Steer(seed)) != NULL && Parse(text, seed)) {
        snprintf(path, sizeof path, "replays");
        s.active = 1;
    }
    for (int ch = 0; ch < 4 && !s.active; ch++) {
        if (Port_GbMobilePath(ch, ".steer", path, sizeof path) && LoadFile(path, seed)) {
            s.active = 1;
        }
    }
    if (s.active) {
        s.seed = seed;
        fprintf(stderr, "[steer] %s: %d phases, %d actions (seed %u)\n", path, s.phases, s.actions, seed);
    }
}

int Port_ReplaySteer_Active(void) {
    return s.active;
}

int Port_ReplaySteer_Commands(void) {
    return s.active ? s.phases : 0;
}

int Port_ReplaySteer_Command(int side, int phase, int natural) {
    if (!s.active || phase < 0 || phase >= MAX_PHASES || !s.hasCommand[phase]) {
        return natural;
    }
    return s.command[phase][side ? 1 : 0];
}

int Port_ReplaySteer_PhaseCount(int natural) {
    return s.active && s.phases > 0 ? s.phases : natural;
}

static void Note(const SteerAction *x, const char *what, int natural, int forced) {
    if (natural != forced) {
        s.steered++;
    }
    fprintf(stderr, "[steer] phase %d %s %s: %s %d -> %d%s\n", Phase(), Side(x->side), x->label, what, natural, forced,
            natural != forced ? " (steered)" : "");
}

unsigned char Port_ReplaySteer_SleepStatus(unsigned char side, unsigned char status) {
    SteerAction *x;
    unsigned char counter = status & 7;

    if (!s.active || (x = Find(side)) == NULL) {
        return status;
    }
    if (counter == 0) {
        if (x->v[F_SLEEP] == 's' || x->v[F_SLEEP] == 'w') {
            fprintf(stderr, "[steer] phase %d %s %s: MISMATCH awake in the game, asleep in the log\n", Phase(),
                    Side(side), x->label);
        }
        return status;
    }
    if (x->v[F_SLEEP] == 's' && counter < 2) {
        Note(x, "sleep counter (stays asleep)", counter, 2);
        return (status & ~7) | 2;
    }
    if (x->v[F_SLEEP] == 'w' && counter != 1) {
        Note(x, "sleep counter (wakes up)", counter, 1);
        return (status & ~7) | 1;
    }
    if (x->v[F_SLEEP] != 's' && x->v[F_SLEEP] != 'w') {
        fprintf(stderr, "[steer] phase %d %s %s: MISMATCH asleep in the game, awake in the log\n", Phase(), Side(side),
                x->label);
    }
    return status;
}

unsigned char Port_ReplaySteer_ConfusionCounter(unsigned char counter) {
    SteerAction *x;

    if (!s.active || (x = Find(sBattleAttackerSide)) == NULL) {
        return counter;
    }
    if (x->v[F_CONF] == 's' && counter < 2) {
        Note(x, "confusion counter (stays confused)", counter, 2);
        return 2;
    }
    if (x->v[F_CONF] == 'w' && counter != 1) {
        Note(x, "confusion counter (snaps out)", counter, 1);
        return 1;
    }
    if (x->v[F_CONF] != 's' && x->v[F_CONF] != 'w') {
        fprintf(stderr, "[steer] phase %d %s %s: MISMATCH confused in the game, not in the log\n", Phase(),
                Side(x->side), x->label);
    }
    return counter;
}

unsigned char Port_ReplaySteer_RollSide(int kind, int side, unsigned char roll, int threshold) {
    SteerAction *x;
    int want, natural;

    if (!s.active || kind < 0 || kind >= REPLAY_STEER_ROLLS || (x = Find(side)) == NULL ||
        x->v[kRollField[kind]] < 0) {
        return roll;
    }
    want = x->v[kRollField[kind]] != 0;
    x->used[kRollField[kind]] = 1;
    if (kind == REPLAY_STEER_PROTECT) {
        // BattleEffect_RollProtectChance: works when roll - 1 < threshold (a roll of 0 is drawn again)
        natural = roll != 0 && roll - 1 < threshold;
    } else if (kind == REPLAY_STEER_LOVE) {
        natural = roll >= threshold; // immobilised at or above it
    } else {
        natural = roll < threshold;
    }
    if (natural != want) {
        s.steered++;
        fprintf(stderr, "[steer] phase %d %s %s: %s %s (roll %d of %d) (steered)\n", Phase(), Side(x->side), x->label,
                kRollWhat[kind], want ? "yes" : "no", roll, threshold);
    } else if (want) {
        fprintf(stderr, "[steer] phase %d %s %s: %s yes (roll %d of %d)\n", Phase(), Side(x->side), x->label,
                kRollWhat[kind], roll, threshold);
    }
    if (kind == REPLAY_STEER_PROTECT) {
        return want ? 1 : 255;
    }
    if (kind == REPLAY_STEER_LOVE) {
        return want ? 255 : 0;
    }
    return want ? 0 : 255;
}

unsigned char Port_ReplaySteer_Roll(int kind, unsigned char roll, int threshold) {
    return Port_ReplaySteer_RollSide(kind, sBattleAttackerSide, roll, threshold);
}

int Port_ReplaySteer_Pick(int kind, int natural) {
    SteerAction *x;

    if (!s.active || (x = Find(sBattleAttackerSide)) == NULL) {
        return natural;
    }
    if (kind == REPLAY_STEER_SLEEP_TALK && x->v[F_CALL] > 0 && !x->used[F_CALL]) {
        x->used[F_CALL] = 1;
        for (int i = 0; i < 4; i++) {
            if (sBattleActiveMons[sBattleAttackerSide][5 + i] == x->v[F_CALL]) {
                Note(x, "Sleep Talk slot", natural, i);
                return i;
            }
        }
        fprintf(stderr, "[steer] phase %d %s: MISMATCH Sleep Talk's move %d is not in the moveset\n", Phase(), x->label,
                x->v[F_CALL]);
    } else if (kind == REPLAY_STEER_DRAG && x->v[F_DRAG] >= 0 && !x->used[F_DRAG]) {
        x->used[F_DRAG] = 1;
        Note(x, "Roar's party row", natural, x->v[F_DRAG]);
        return x->v[F_DRAG];
    } else if (kind == REPLAY_STEER_HITS && x->v[F_HITS] >= 2 && x->v[F_HITS] <= 5 && !x->used[F_HITS]) {
        x->used[F_HITS] = 1;
        Note(x, "hits - 2", natural, x->v[F_HITS] - 2);
        return x->v[F_HITS] - 2;
    } else if (kind == REPLAY_STEER_RAGE && x->v[F_RAGE] >= 0) {
        return x->v[F_RAGE];
    } else if (kind == REPLAY_STEER_RECOIL && x->v[F_RECOIL] >= 0) {
        return x->v[F_RECOIL];
    } else if (kind == REPLAY_STEER_ENCORE && x->v[F_ENCORE] > 0) {
        return x->v[F_ENCORE];
    } else if (kind == REPLAY_STEER_PSYCH_UP && x->v[F_PSYCH] >= 0) {
        return x->v[F_PSYCH];
    } else if (kind == REPLAY_STEER_FAIL && x->v[F_FAIL] >= 0) {
        return x->v[F_FAIL];
    } else if (kind == REPLAY_STEER_TRIPLE_KICK && s.live && x->v[F_HITS] >= 1 && x->v[F_HITS] <= 3) {
        return x->v[F_HITS];
    } else if (kind == REPLAY_STEER_RAMPAGE && x->v[F_RAMP] >= 1 && x->v[F_RAMP] <= 2 && !x->used[F_RAMP]) {
        x->used[F_RAMP] = 1;
        Note(x, "rampage extra turns - 1", natural, x->v[F_RAMP] - 1);
        return x->v[F_RAMP] - 1;
    } else if (kind == REPLAY_STEER_TRI_ATTACK && x->v[F_TRI] >= 1 && x->v[F_TRI] <= 3 && !x->used[F_TRI]) {
        x->used[F_TRI] = 1;
        Note(x, "Tri Attack's status", natural, x->v[F_TRI]);
        return x->v[F_TRI];
    } else if (kind == REPLAY_STEER_METRONOME && x->v[F_CALL] > 0 && !x->used[F_CALL]) {
        x->used[F_CALL] = 1;
        Note(x, "Metronome's move", natural, x->v[F_CALL]);
        return x->v[F_CALL];
    } else if (kind == REPLAY_STEER_MAGNITUDE && x->v[F_MAG] >= 4) {
        return x->v[F_MAG];
    } else if (kind == REPLAY_STEER_PRESENT && x->v[F_PRES] >= 0) {
        return x->v[F_PRES] ? 255 : 0;
    } else if (kind == REPLAY_STEER_SPITE && x->v[F_SPITE] >= 0) {
        return x->v[F_SPITE];
    } else if (kind == REPLAY_STEER_CONVERSION2 && x->v[F_CONV2] >= 0) {
        return x->v[F_CONV2];
    }
    return natural;
}

static int RollDamage(int base, int r) {
    int d = base * r / 255;
    return d == 0 ? 1 : d;
}

int Port_ReplaySteer_Damage(int base, int roll) {
    SteerAction *x;
    unsigned char *target;
    int natural = RollDamage(base, roll);
    int hp, max, dlo, dhi, best = -1;
    const char *goal;
    char goalText[64];

    if (!s.active || s.live || (x = Find(sBattleAttackerSide)) == NULL || x->used[F_HP]) {
        return natural;
    }
    target = sBattleActivePartyMons[sBattleDefenderSide];
    hp = *(unsigned short *)(target + 0x26);
    max = *(unsigned short *)(target + 0x28);
    if ((sBattleActiveMons[sBattleDefenderSide][0x10] & 0x10) && x->v[F_SUB] >= 0) {
        // the hit lands on the Substitute (BattleDamage_ApplyDamageToTarget): it breaks when the damage reaches the Substitute's HP
        int subHp = *(unsigned short *)(sBattleActiveMons[sBattleDefenderSide] + 0x46);
        dlo = x->v[F_SUB] ? subHp : 0;
        dhi = x->v[F_SUB] ? 0x7FFFFFFF : subHp - 1;
        snprintf(goalText, sizeof goalText, "%s the Substitute (%d HP)", x->v[F_SUB] ? "breaks" : "keeps", subHp);
        goal = goalText;
    } else if (x->v[F_BAND] == 1) {
        // the Focus Band holds only against a hit that would knock out
        dlo = hp;
        dhi = 0x7FFFFFFF;
        goal = "knocks out (the Focus Band holds)";
    } else if (x->v[F_HP] >= 0 && max != 0) {
        // the HP the target may be left with: Showdown shows ceil(100 * hp / max), and 99 below full HP
        int lo, hi;
        if (x->v[F_HP] == 0) {
            lo = hi = 0;
        } else if (x->v[F_HP] >= 100) {
            lo = hi = max;
        } else {
            lo = (x->v[F_HP] - 1) * max / 100 + 1;
            hi = x->v[F_HP] * max / 100;
            if (hi >= max) hi = max - 1;
            if (lo > hi) lo = hi;
        }
        dlo = hp - hi; // damage range that leaves lo..hi (a KO only needs at least the HP)
        dhi = x->v[F_HP] == 0 ? 0x7FFFFFFF : hp - lo;
        snprintf(goalText, sizeof goalText, "log %d%%", x->v[F_HP]);
        goal = goalText;
    } else {
        return natural;
    }
    x->used[F_HP] = 1;
    for (int r = 217, n = 0; r <= 255; r++) {
        int d = RollDamage(base, r);
        if (d >= dlo && d <= dhi) {
            // the middle roll of those that fit
            if (n++ == 0) best = r;
            else if ((n & 1) == 0) best++;
        }
    }
    if (best >= 0) {
        int d = RollDamage(base, best);
        fprintf(stderr, "[steer] phase %d %s %s: damage roll %d -> %d (%d -> %d HP of %d, %s)%s\n", Phase(),
                Side(x->side), x->label, roll, best, hp, hp - d < 0 ? 0 : hp - d, max, goal,
                best != roll ? " (steered)" : "");
        if (best != roll) s.steered++;
        return d;
    }
    {
        int d = natural < dlo ? dlo : natural > dhi ? dhi : natural;
        if (d < 1) d = 1;
        s.nudges++;
        fprintf(stderr, "[steer] phase %d %s %s: damage %d nudged to %d (no roll gives %s: %d HP of %d, rolls give %d-%d)\n",
                Phase(), Side(x->side), x->label, natural, d, goal, hp, max, RollDamage(base, 217), base);
        return d;
    }
}

int Port_ReplaySteer_Order(int order) {
    int phase = Phase();

    if (!s.active || (order != 1 && order != 2) || phase < 0 || phase >= MAX_PHASES || s.order[phase] < 0) {
        return order;
    }
    {
        int forced = s.order[phase] == 0 ? 1 : 2;
        fprintf(stderr, "[steer] phase %d: turn order %d -> %d%s\n", phase, order, forced,
                forced != order ? " (steered)" : "");
        if (forced != order) s.steered++;
        return forced;
    }
}

// ---- live steering (showdown_battle.cpp) ----

void Port_ReplaySteer_Live(const char *text) {
    s.active = s.live = 0;
    s.nudges = s.steered = 0;
    if (text != NULL) {
        Parse(text, 0);
        s.phases = 0; // the commands are the game's own
        s.active = s.live = 1;
    }
}

void Port_ReplaySteer_FutureSight(void) {
    SteerAction *x;
    if (s.live && (x = Find(sBattleAttackerSide)) != NULL && x->v[F_FSHIT] >= 0) {
        x->v[F_HIT] = x->v[F_FSHIT];
    }
}

int Port_ReplaySteer_LiveMiss(void) {
    SteerAction *x;
    return s.live && (x = Find(sBattleAttackerSide)) != NULL && x->v[F_HIT] == 0;
}

int Port_ReplaySteer_HitDamage(int damage) {
    SteerAction *x;
    const unsigned char *state = sBattleActiveMons[sBattleDefenderSide];
    int hp = *(unsigned short *)(sBattleActivePartyMons[sBattleDefenderSide] + 0x26);
    int want;

    if (!s.live || damage == 0) {
        return damage;
    }
    if ((x = Find(sBattleAttackerSide)) == NULL || x->hitNext >= x->hitCount) {
        s.nudges++; // a hit the simulator's Log does not have: the state comparison tells what came of it
        fprintf(stderr, "[steer] %s hits for %d: not in the Log\n", Side(sBattleAttackerSide), damage);
        return damage;
    }
    want = x->hits[x->hitNext++];
    if (state[0x10] & 0x10) { // on the Substitute
        int sub = *(const unsigned short *)(state + 0x46);
        if (want == HIT_SUB_BREAKS) return damage < sub ? sub : damage;
        if (want == HIT_SUB_STANDS) return damage < sub ? damage : sub - 1;
        return damage;
    }
    if (want < 0) {
        return damage;
    }
    if (want == 0 || x->v[F_BAND] == 1) { // a knock-out, or one that Endure or the Focus Band turns into 1 HP
        return damage < hp ? hp : damage;
    }
    return want < hp ? hp - want : 0;
}

int Port_ReplaySteer_ConfusionDamage(int damage) {
    SteerAction *x;
    int hp = *(unsigned short *)(sBattleActivePartyMons[sBattleAttackerSide] + 0x26);

    if (!s.live || (x = Find(sBattleAttackerSide)) == NULL || x->v[F_CONFHP] < 0 || x->v[F_CONFHP] > hp) {
        return damage;
    }
    x->used[F_CONFHP] = 1;
    return hp - x->v[F_CONFHP];
}

int Port_ReplaySteer_SwitchOrder(int side) {
    return s.live && s.order[0] >= 0 ? s.order[0] : side;
}

int Port_ReplaySteer_Unplayed(char *out, int size) {
    // the outcomes that must have been rolled for if the Log has them
    static const struct {
        int field;
        const char *what;
    } kMust[] = { { F_PARA, "full paralysis" },  { F_CONFHIT, "hurting itself in its confusion" },
                  { F_LOVE, "love" },            { F_DRAG, "the Pokemon dragged out" },
                  { F_CRIT, "a critical hit" } };
    int count = 0, at = 0;

    out[0] = 0;
    for (int i = 0; s.live && i < s.actions; i++) {
        SteerAction *x = &s.action[i];
        for (size_t k = 0; k <= sizeof kMust / sizeof kMust[0]; k++) {
            const char *what = k < sizeof kMust / sizeof kMust[0] ? kMust[k].what : "a hit";
            int missing = k < sizeof kMust / sizeof kMust[0]
                              ? x->v[kMust[k].field] > 0 - (kMust[k].field == F_DRAG) && !x->used[kMust[k].field]
                              : x->hitNext < x->hitCount;
            if (missing) {
                count++;
                if (at < size) at += snprintf(out + at, size - at, "%s%s of %s", at ? ", " : "", what, Side(x->side));
            }
        }
    }
    return count;
}
