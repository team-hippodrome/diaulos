// Battle cross-check hooks against the original game in ares (tools/ares_ref/ares_ref.cpp, namespace xcheck: the same
// rules at the same places). All off unless their PORT_* switch is set.
//
// PORT_XCHECK_RNG=<seed>: the battle's random numbers seeded alike on both sides. The battle's only entropy is the
//   osGetCount() that Battle_InitState stores as the seed of its random byte buffer; with a seed that call gets a
//   splitmix64 value instead. The COM's pre-battle choices reseed the resident LCG from osGetCount() too (its team
//   pick, fragment81 func_84302148; its order and lead, fragment80 func_842033EC with guRandom): those calls get
//   splitmix64 values as well, and guRandom restarts first. Pokémon Quiz (fragment45 func_8AB04210) seeds the LCG that
//   orders its questions from osGetCount() too: with a seed it gets a splitmix64 value (stream 3). The presentation draws from guRandom (particles) and from the resident LCG
//   Math_NextLcg (D_80124D50: camera presets); both restart at each battle's start and at each move's presentation.
//   Mini-games: the Mini-Game Park select screen (fragment63 func_87E01424, stream 4), Furret's Frolic (func_86202AC4,
//   stream 5) and Rampage Rolling (func_86405CB4, stream 6) seed the LCG from osGetTime(): with a seed they get
//   splitmix64 values, and both generators restart when a mini-game's fragment is mapped (Port_XcheckFragmentMapped).
//   Mystery Gift: the gift roll seeds the LCG from osGetCount() (fragment88 MysteryGift_TryPrepareSelections, stream
//   7), and the girl's own item and replies come from Credits_RandomRange (osGetCount() + guRandom(), stream 8; her
//   blinking and talking stream 9: Port_XcheckRandomRange): with a seed both get splitmix64 values.
// PORT_XCHECK=<file>: the seeds drawn ("R <function> <call> 0 <value>"), battle starts ("B") and move presentations
//   ("A side=<n>"), as ares_ref's ARES_REF_XCHECK (frame numbers differ: the port's are route frames).
// PORT_XCHECK_MOVES1 / PORT_XCHECK_MOVES2=<m1>,<m2>,<m3>,<m4>: every Pokémon of side 1 (1P) / 2 gets these moves (move
//   ids, 0 = none; PP 5 each) when the battle starts (tools/move_anim: the move under test on 1P, Splash on the COM).
// PORT_XCHECK_SPECIES1 / PORT_XCHECK_SPECIES2=<s1>,...,<s6>: side 1's / 2's party rows (in team order) become these
//   species (0 = unchanged; stats, moves and nickname stay): a test aid for species-specific drawing (model effects).
// PORT_XCHECK_ALIVE1 / PORT_XCHECK_ALIVE2=<n>: only side 1's / 2's first n Pokémon have HP when the battle starts (a
//   test aid for how a battle ends: tools/rule_battles.py). PORT_XCHECK's "W <winner>" is the end: 0 1P, 1 2P, 2 a draw.
// PORT_XCHECK_HIT=1: every move hits: the accuracy roll of the hit check (BattleRng_NextByte in BattleMove_CheckHitAccuracy) counts as 0,
//   the lowest roll (it is still drawn, so the random numbers after it stay the same). Moves that fail for another
//   reason (Dream Eater on an awake target, a one-hit KO against a higher level) still fail.
// PORT_XCHECK_ACCURACY_ROLL / PORT_XCHECK_CRITICAL_ROLL / PORT_XCHECK_PROTECT_ROLL=<0..255>: what that roll counts as (it is still drawn): a move
//   hits, or hits critically, when it is below the chance (tools/rule_battles.py).
// PORT_XCHECK_ROLLS=1: PORT_XCHECK's "N <roll>" is each byte the battle's generator gives (tools/rule_battles.py).
// PORT_XCHECK_EFFECT=1: every move's side effect happens: the effect chance roll (BattleCommand_RollEffectChance) counts
//   as 0, still drawn, as PORT_XCHECK_HIT's (a 0% chance still fails).
// PORT_RETRACES=<file> (ares_ref's ARES_REF_RETRACES; run.py sets both for @rng routes): the console's timing in
//   mini-games replayed. func_80002014 returns how many retraces the last game frame took: 2 on the port, more on the
//   N64 when a frame ran late; the game scales animations and timers by it (func_80008970). The console also spends
//   ~40 frames' time loading a mini-game, which the port does not need. Both shift which game frame a press or a
//   picture lands on, and with it which frame's random numbers an animation event draws. From each mini-game fragment
//   (and the battle engine's, fragment79: ares lags in heavy move animations such as Whirlpool) mapped on, each display frame (DisplayWorker_ProcessFrame) takes as many retraces as ares's same frame did, and ends no sooner
//   after the mapping (in route frames) than ares's did (Port_ReplayRetraces / Port_ReplayBehind), until the
//   recording runs out.
// Sync events (PORT_SYNC, os_devices.cpp): "cmd" when the engine asks for 1P's action (the command menu comes up),
// "move" when a move's presentation starts ("<user> used <move>!", BattleAnim_SetActorCallbackSet set 2; the animation follows),
// "anim1" when its user is 1P's.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "DiaulosPort.h"

uint64_t Port_RouteTick(void); // os_devices.cpp: the route frame
extern uint8_t *sBattleActivePartyMons[2];
extern uint8_t *sBattleActiveMons[2];
extern uint8_t *sActiveSnapshotPtr;
extern uint8_t sBattleAttackerSide;
extern unsigned int D_80124D50; // Math_NextLcg's state (game/src/36300.c)
extern void Port_XcheckInvalidateActorAnimationStamps(unsigned clock);

static struct {
    int init, force, hit, effect, rolls, camera, mesh, load, visual, readyClockArmed, moveActive, partyLogged;
    uint32_t seed;
    FILE* out;
    uint32_t calls[16];
    uint8_t moves[2][4];
    int haveMoves[2];
    uint8_t species[2][6];
    int haveSpecies[2];
    int item[2]; // PORT_XCHECK_ITEM1/2: every party member holds this item (test aid; -1 = leave)
    char* retraces; // PORT_RETRACES's text: "G <id>" lines, each followed by "<retraces>,<VI frames>" items
    size_t retracesLen, retracesPos;
    int retracesOn;
    uint64_t retracesStart, retracesTarget; // route frame of the mapping; ares's VI frames from it to this frame's end
    int accuracyRoll, criticalRoll, protectRoll; // -1: as drawn
    int hpPercent[2], status[2], alive[2];
    unsigned visualMove, visualSide, visualActorMask, visualBusy, visualEnded;
} g;

static void ParseList(const char* s, uint8_t* moves, int max, int* have) {
    int n = 0;
    if (s == NULL) return;
    while (*s && n < max) {
        char* end;
        moves[n++] = (uint8_t)strtoul(s, &end, 0);
        s = *end == ',' ? end + 1 : end;
        if (end == s && *s) break;
    }
    *have = 1;
}

static void Init(void) {
    const char* v;
    if (g.init) return;
    g.init = 1;
    if ((v = getenv("PORT_XCHECK_RNG")) != NULL) {
        g.force = 1;
        g.seed = (uint32_t)strtoul(v, NULL, 0);
    }
    if ((v = getenv("PORT_XCHECK")) != NULL) g.out = fopen(v, "w");
    g.hit = (v = getenv("PORT_XCHECK_HIT")) != NULL && *v && *v != '0';
    g.accuracyRoll = (v = getenv("PORT_XCHECK_ACCURACY_ROLL")) != NULL ? atoi(v) : -1;
    g.criticalRoll = (v = getenv("PORT_XCHECK_CRITICAL_ROLL")) != NULL ? atoi(v) : -1;
    g.protectRoll = (v = getenv("PORT_XCHECK_PROTECT_ROLL")) != NULL ? atoi(v) : -1;
    g.effect = (v = getenv("PORT_XCHECK_EFFECT")) != NULL && *v && *v != '0';
    g.rolls = (v = getenv("PORT_XCHECK_ROLLS")) != NULL && *v && *v != '0';
    g.camera = (v = getenv("PORT_XCHECK_CAMERA")) != NULL && *v && *v != '0';
    g.mesh = (v = getenv("PORT_XCHECK_MESH")) != NULL && *v && *v != '0';
    g.load = (v = getenv("PORT_XCHECK_LOAD")) != NULL && *v && *v != '0';
    g.visual = (v = getenv("PORT_XCHECK_VISUAL")) != NULL && *v && *v != '0';
    for (int side = 0; side < 2; side++) {
        char key[32];
        snprintf(key, sizeof(key), "PORT_XCHECK_HP%d", side + 1);
        v = getenv(key); g.hpPercent[side] = v ? atoi(v) : -1;
        snprintf(key, sizeof(key), "PORT_XCHECK_STATUS%d", side + 1);
        v = getenv(key); g.status[side] = v ? atoi(v) : -1;
        snprintf(key, sizeof(key), "PORT_XCHECK_ALIVE%d", side + 1);
        v = getenv(key); g.alive[side] = v ? atoi(v) : -1;
    }
    ParseList(getenv("PORT_XCHECK_MOVES1"), g.moves[0], 4, &g.haveMoves[0]);
    ParseList(getenv("PORT_XCHECK_MOVES2"), g.moves[1], 4, &g.haveMoves[1]);
    ParseList(getenv("PORT_XCHECK_SPECIES1"), g.species[0], 6, &g.haveSpecies[0]);
    ParseList(getenv("PORT_XCHECK_SPECIES2"), g.species[1], 6, &g.haveSpecies[1]);
    g.item[0] = (v = getenv("PORT_XCHECK_ITEM1")) != NULL ? (int)strtol(v, NULL, 0) : -1;
    g.item[1] = (v = getenv("PORT_XCHECK_ITEM2")) != NULL ? (int)strtol(v, NULL, 0) : -1;
    if ((v = getenv("PORT_RETRACES")) != NULL) {
        FILE* f = fopen(v, "rb");
        if (f != NULL) {
            fseek(f, 0, SEEK_END);
            g.retracesLen = (size_t)ftell(f);
            fseek(f, 0, SEEK_SET);
            g.retraces = malloc(g.retracesLen + 1);
            g.retracesLen = fread(g.retraces, 1, g.retracesLen, f);
            g.retraces[g.retracesLen] = 0;
            fclose(f);
        } else {
            fprintf(stderr, "[xcheck] PORT_RETRACES: cannot read %s\n", v);
        }
    }
}

// a mini-game's fragment was mapped: replay what ares recorded after its next "G <id>" line
static void StartRetraces(unsigned int id) {
    char* line = g.retraces != NULL ? strstr(g.retraces + g.retracesPos, "G ") : NULL;
    if (g.retracesOn) fprintf(stderr, "[xcheck] PORT_RETRACES: another mini-game mapped before the recording ran out\n");
    g.retracesOn = 0;
    if (line == NULL) return;
    if (strtoul(line + 2, NULL, 0) != id)
        fprintf(stderr, "[xcheck] PORT_RETRACES: fragment %u mapped, ares's next was %lu\n", id, strtoul(line + 2, NULL, 0));
    line = strchr(line, '\n');
    if (line == NULL) return;
    g.retracesPos = (size_t)(line + 1 - g.retraces);
    g.retracesStart = Port_RouteTick();
    g.retracesTarget = 0;
    g.retracesOn = 1;
}

// the display worker finished a frame that took <retraces>: the count ares's same frame took (the game reads it)
unsigned char Port_ReplayRetraces(unsigned char retraces) {
    char* p;
    char* end;
    unsigned long count, delta;
    Init();
    if (!g.retracesOn) return retraces;
    p = g.retraces + g.retracesPos;
    count = strtoul(p, &end, 10);
    if (end == p || *end != ',') { // the end of this mini-game's recording
        g.retracesOn = 0;
        fprintf(stderr, "[xcheck] PORT_RETRACES: recording ran out\n");
        return retraces;
    }
    p = end + 1;
    delta = strtoul(p, &end, 10);
    while (*end == ' ') end++;
    g.retracesPos = (size_t)(end - g.retraces);
    g.retracesTarget += delta;
    return (unsigned char)count;
}

// nonzero while the frame Port_ReplayRetraces just gave ends sooner after the mapping than ares's did: the display
// worker waits for another retrace
int Port_ReplayBehind(void) {
    return g.retracesOn && Port_RouteTick() - g.retracesStart < g.retracesTarget;
}

// splitmix64 of (seed, function, call index): identical in tools/ares_ref (streamValue)
static uint32_t StreamValue(uint32_t seed, uint32_t key, uint32_t k) {
    uint64_t z = ((uint64_t)seed << 32) ^ ((uint64_t)key << 24) ^ k;
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return (uint32_t)(z ^ (z >> 31));
}

// the presentation's random numbers restart (a battle's or a move's start), as ares_ref's restartEffects
static void RestartEffects(void) {
    Port_GuRandomSeed(174823885);
    D_80124D50 = StreamValue(g.seed, 0xFF, 0);
}

int Port_XcheckForcingRandom(void) {
    Init();
    return g.force;
}

// the hit check's accuracy roll (BattleMove_CheckHitAccuracy): 0 when every move must hit (PORT_XCHECK_HIT)
unsigned int Port_XcheckAccuracyRoll(unsigned int roll) {
    Init();
    if (g.hit && g.out) fprintf(g.out, "H %u\n", roll), fflush(g.out);
    if (g.accuracyRoll >= 0) return g.accuracyRoll;
    return g.hit ? 0 : roll;
}

// the critical hit's roll (BattleDamage_RollCriticalHit)
unsigned int Port_XcheckCriticalRoll(unsigned int roll) {
    Init();
    return g.criticalRoll >= 0 ? (unsigned int)g.criticalRoll : roll;
}

// the roll of Protect, Detect and Endure (BattleEffect_RollProtectChance), which is never 0
unsigned int Port_XcheckProtectRoll(unsigned int roll) {
    Init();
    return g.protectRoll > 0 ? (unsigned int)g.protectRoll : roll;
}

// every byte of the battle's generator (BattleRng_NextByte)
unsigned int Port_XcheckRoll(unsigned int roll) {
    Init();
    if (g.rolls && g.out) fprintf(g.out, "N %u\n", roll), fflush(g.out);
    return roll;
}

// the effect chance roll (BattleCommand_RollEffectChance): 0 when every side effect must happen (PORT_XCHECK_EFFECT)
unsigned int Port_XcheckEffectRoll(unsigned int roll) {
    Init();
    if (g.effect && g.out) fprintf(g.out, "X %u\n", roll), fflush(g.out);
    return g.effect ? 0 : roll;
}

void Port_XcheckBattleStart(void) {
    Init();
    g.readyClockArmed = 0;
    g.moveActive = g.partyLogged = 0;
    memset(g.calls, 0, sizeof g.calls);
    if (g.force) RestartEffects();
    if (g.out) fprintf(g.out, "B\n"), fflush(g.out);
}

unsigned int Port_XcheckOsGetCount(int fn, const char* name, unsigned int count) {
    uint32_t v;
    Init();
    if (!g.force || fn < 0 || fn >= 8) return count; // (fn 8: Port_XcheckRandomRange)
    if (fn >= 1) RestartEffects(); // the COM's pre-battle reseeds also draw guRandom (func_842033EC): restart it alike
    v = StreamValue(g.seed, (uint32_t)fn << 16, g.calls[fn]);
    if (g.out) fprintf(g.out, "R %s %u 0 %u\n", name, g.calls[fn], v), fflush(g.out);
    g.calls[fn]++;
    if (fn >= 5) Port_SyncEvent("seed"); // a mini-game's own seed (not the menu's, fn 4): sync:seed in a route
    return v;
}

// Credits_RandomRange(n) (fragment29, shared by Mystery Gift and the Lab) with a seed: a value of stream 8 modulo n
// (stream 9 for the Mystery Gift girl's blinking and talking, func_88B01FE0, whose number of draws follows the frame
// timing), as ares_ref's hook on the function. Retail adds guRandom() to osGetCount(), so its draws follow the CPU counter.
unsigned int Port_XcheckRandomRange(unsigned int stream, unsigned int n) {
    uint32_t v;
    Init();
    if (stream >= 16) stream = 8;
    v = StreamValue(g.seed, stream << 16, g.calls[stream]);
    if (g.out) fprintf(g.out, "R Credits_RandomRange%s %u 0 %u\n", stream == 9 ? "_face" : "", g.calls[stream], v), fflush(g.out);
    g.calls[stream]++;
    return n ? v % n : 0;
}

// teams[side]: the side's team (24-byte header, its count at +7, then party rows of 88 bytes: moves at +2, PP at +24)
void Port_XcheckApplyMoves(uint8_t* const teams[2]) {
    int side;
    Init();
    for (side = 0; side < 2; side++) {
        uint8_t* team = teams[side];
        unsigned j, m, count;
        if (team == NULL ||
            (!g.haveMoves[side] && !g.haveSpecies[side] && g.hpPercent[side] < 0 && g.status[side] < 0 &&
             g.alive[side] < 0 && g.item[side] < 0)) continue;
        count = team[7];
        for (j = 0; j < count && j < 12; j++) {
            uint8_t* row = team + 24 + j * 88;
            for (m = 0; g.haveMoves[side] && m < 4; m++) {
                row[2 + m] = g.moves[side][m];
                row[24 + m] = g.moves[side][m] ? 5 : 0;
            }
            if (g.hpPercent[side] >= 1 && g.hpPercent[side] <= 100) {
                uint16_t maximum, hp;
                memcpy(&maximum, row + 0x28, 2);
                hp = maximum * g.hpPercent[side] / 100;
                if (maximum && !hp) hp = 1;
                memcpy(row + 0x26, &hp, 2);
            }
            if (g.alive[side] >= 0 && j >= (unsigned)g.alive[side]) row[0x26] = row[0x27] = 0;
            if (g.status[side] >= 0 && g.status[side] <= 255) row[0x24] = g.status[side];
            if (g.haveSpecies[side] && j < 6 && g.species[side][j] != 0) row[0] = g.species[side][j];
            if (g.item[side] >= 0 && g.item[side] <= 255) row[1] = (uint8_t)g.item[side];
        }
        if (g.out) fprintf(g.out, "M side=%d count=%u\n", side + 1, count), fflush(g.out);
    }
}

// Stable battle fields at identical semantic boundaries on both implementations.
// Party rows contain native halfwords on the port; ares reads CPU-order halfwords.
static void State(const char *event, unsigned side, unsigned move) {
    extern uint64_t Port_RouteTick(void);
    unsigned i, slot;
    if (!g.out) return;
    fprintf(g.out, "S event=%s side=%u move=%u frame=%llu", event, side, move,
            (unsigned long long)Port_RouteTick());
    for (i = 0; i < 2; i++) {
        const uint8_t *row = sBattleActivePartyMons[i];
        uint16_t hp = 0, maximum = 0;
        if (row == NULL) { fprintf(g.out, " p%u=none", i + 1); continue; }
        memcpy(&hp, row + 0x26, 2);
        memcpy(&maximum, row + 0x28, 2);
        fprintf(g.out, " p%u=%u,%u,%u,%u", i + 1, row[0], hp, maximum, row[0x24]);
        for (slot = 0; slot < 4; slot++) fprintf(g.out, ",%u", row[2 + slot]);
        for (slot = 0; slot < 4; slot++) fprintf(g.out, ",%u", row[24 + slot]);
    }
    fputc('\n', g.out);
    fprintf(g.out, "Q event=%s side=%u move=%u", event, side, move);
    for (i = 0; i < 2; i++) {
        const uint8_t *row = sBattleActiveMons[i];
        uint16_t half;
        if (!row) { fprintf(g.out, " b%u=none", i + 1); continue; }
        fprintf(g.out, " b%u=%u,%u,%u", i + 1, row[0], row[1], row[2]);
        for (slot = 5; slot < 13; slot++) fprintf(g.out, ",%u", row[slot]);
        for (slot = 0x1E; slot < 0x25; slot++) fprintf(g.out, ",%u", row[slot]);
        memcpy(&half, row + 0x2C, 2); fprintf(g.out, ",%u", half);
        for (slot = 0x32; slot < 0x46; slot += 2) {
            memcpy(&half, row + slot, 2); fprintf(g.out, ",%u", half);
        }
        fprintf(g.out, " flags%u=", i + 1);
        for (slot = 0xD; slot <= 0x11; slot++) fprintf(g.out, "%s%u", slot == 0xD ? "" : ",", row[slot]);
    }
    fputc('\n', g.out);
    fflush(g.out);
}

void Port_XcheckBattleEnd(unsigned winner) {
    Init();
    if (!g.out) return;
    fprintf(g.out, "W %u\n", winner);
    State("over", 0, 0);
}

void Port_XcheckMoveCommand(unsigned int move) {
    Init();
    if (!move) return;
    if (sBattleAttackerSide == 0) { g.moveActive = 1; g.partyLogged = 0; }
    if (sBattleAttackerSide == 0) Port_SyncEvent("exec1");
    if (!g.out) return;
    fprintf(g.out, "E side=%u move=%u\n", sBattleAttackerSide + 1, move);
    State("execute", sBattleAttackerSide + 1, move);
}

void Port_XcheckAnimationRecord(int side1, int index) {
    Init();
    if (side1 && index >= 0 && index < 251) Port_SyncEvent("record1");
    if (g.out && index >= 0 && index < 251) {
        fprintf(g.out, "V side=%u move=%d\n", side1 ? 1 : 2, index + 1);
        fflush(g.out);
    }
}

void Port_XcheckCamera(unsigned int side, const float* fovy, const float* eye, const float* at) {
    extern uint64_t Port_RouteTick(void);
    uint32_t bits[14];
    Init();
    if (!g.camera || !g.out) return;
    // Camera projection scalars are consecutive, as are at and up.
    memcpy(bits, fovy, 20);
    memcpy(bits + 5, eye, 12);
    memcpy(bits + 8, at, 24);
    fprintf(g.out, "C side=%u frame=%llu", side, (unsigned long long)Port_RouteTick());
    for (unsigned i = 0; i < 14; i++) fprintf(g.out, " %08x", bits[i]);
    fputc('\n', g.out);
    if (side == 1) {
        extern uint8_t D_80128C5C[], sBattleStageLightTints[];
        extern float D_80128C58;
        uint32_t scale; memcpy(&scale, &D_80128C58, 4);
        fprintf(g.out, "BGT frame=%llu rgba=", (unsigned long long)Port_RouteTick());
        for (unsigned i = 0; i < 4; i++) fprintf(g.out, "%02x", D_80128C5C[i]);
        fprintf(g.out, " light=");
        for (unsigned i = 0; i < 12; i++) fprintf(g.out, "%02x", sBattleStageLightTints[i]);
        fprintf(g.out, " scale=%08x\n", scale);
        if (sActiveSnapshotPtr && sActiveSnapshotPtr[8] == 57) {
            extern uint8_t *sSurfTerrainGridPtr, *sSurfCameraBoundsPtr;
            if (sSurfTerrainGridPtr && sSurfCameraBoundsPtr) {
                uint16_t counter, limit; uint32_t wave;
                memcpy(&counter, sSurfTerrainGridPtr + 4, 2); memcpy(&limit, sSurfTerrainGridPtr + 8, 2); memcpy(&wave, sSurfTerrainGridPtr, 4);
                fprintf(g.out, "WATER frame=%llu counter=%u limit=%u wave=%08x", (unsigned long long)Port_RouteTick(), counter, limit, wave);
                for (unsigned i = 0; i < 9; i++) { uint32_t bits; memcpy(&bits, sSurfCameraBoundsPtr + i * 4, 4); fprintf(g.out, " b%u=%08x", i, bits); }
                for (unsigned i = 0; i < 3; i++) { uint32_t bits; memcpy(&bits, sSurfTerrainGridPtr + 0x1014 + i * 127 * 20, 4); fprintf(g.out, " h%u=%08x", i, bits); }
                fputc('\n', g.out);
            }
        }
    }
    fflush(g.out);
}

void Port_XcheckMatrices(const uint32_t* projection, const uint32_t* view) {
    extern uint64_t Port_RouteTick(void);
    Init();
    if (!g.camera || !g.out) return;
    fprintf(g.out, "T frame=%llu", (unsigned long long)Port_RouteTick());
    for (unsigned i = 0; i < 32; i++) fprintf(g.out, " %08x", i < 16 ? projection[i] : view[i - 16]);
    fputc('\n', g.out);
    fflush(g.out);
}

void Port_XcheckTerrainDraw(const void *matrix, const void *vertices) {
    extern uint64_t Port_RouteTick(void);
    if (!g.camera || !g.out) return;
    fprintf(g.out, "WMTX frame=%llu", (unsigned long long)Port_RouteTick());
    for (unsigned i = 0; i < 16; i++) { uint32_t value; memcpy(&value, (const uint8_t *)matrix + i * 4, 4); fprintf(g.out, " %08x", value); }
    fputc('\n', g.out);
    fprintf(g.out, "WQUAD frame=%llu", (unsigned long long)Port_RouteTick());
    for (unsigned i = 0; i < 4; i++) for (unsigned j = 0; j < 3; j++) { int16_t value; memcpy(&value, (const uint8_t *)vertices + i * 16 + j * 2, 2); fprintf(g.out, " %d", value); }
    fputc('\n', g.out);
}

void Port_XcheckTerrainSample(unsigned sample, float x, float z, float height) {
    extern uint64_t Port_RouteTick(void);
    uint32_t bits[3];
    if (!g.camera || !g.out) return;
    memcpy(bits, &x, 4); memcpy(bits + 1, &z, 4); memcpy(bits + 2, &height, 4);
    fprintf(g.out, "HGT frame=%llu sample=%u x=%08x z=%08x height=%08x\n", (unsigned long long)Port_RouteTick(), sample, bits[0], bits[1], bits[2]);
}

void Port_XcheckModel(int id, unsigned int flags, unsigned int frame, const short* rotation, const float* position, const float* scale) {
    extern uint64_t Port_RouteTick(void);
    extern uint16_t D_80094904;
    if (!g.mesh || !g.out) return;
    fprintf(g.out, "MESH frame=%llu id=%u flags=%u anim=%u clock=%u", (unsigned long long)Port_RouteTick(), (unsigned short)id, flags, frame, D_80094904);
    for (int i = 0; i < 3; i++) fprintf(g.out, " r%d=%d", i, rotation[i]);
    for (int i = 0; i < 6; i++) {
        uint32_t bits; memcpy(&bits, i < 3 ? position + i : scale + i - 3, 4);
        fprintf(g.out, " f%d=%08x", i, bits);
    }
    fputc('\n', g.out);
}

void Port_XcheckMoveStart(int side1) {
    Init();
    g.visualMove = sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0;
    g.visualSide = side1 ? 1 : 2;
    g.visualActorMask = g.visualBusy = g.visualEnded = 0;
    g.readyClockArmed = g.force && getenv("PORT_XCHECK_EFFECT_CLOCK_READY") != NULL;
    {
        extern uint16_t D_80094904;
        const char* clock = getenv("PORT_XCHECK_EFFECT_CLOCK");
        if (g.out) fprintf(g.out, "K effect_clock=%u reset=%s\n", D_80094904, g.force && clock ? clock : "none");
        if (g.force && clock) {
            D_80094904 = (uint16_t)strtoul(clock, NULL, 0);
            Port_XcheckInvalidateActorAnimationStamps(D_80094904);
        }
    }
    if (g.force) RestartEffects();
    Port_SyncEvent("move");
    if (side1) Port_SyncEvent("anim1");
    if (g.out) fprintf(g.out, "A side=%d move=%u\n", side1 ? 1 : 2, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0), fflush(g.out);
    State("present", side1 ? 1 : 2, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0);
}

// a fragment was mapped (Memmap_SetFragmentMap): a mini-game's own fragment (link 0x86000000-0x86BFFFFF, ids
// 0x50-0x5B) restarts the random numbers alike, as ares_ref's hook on Memmap_SetFragmentMap. The mini-games draw from
// the resident LCG and guRandom every frame from the Mini-Game Park on, so without this they reach the game with
// different states.
void Port_XcheckFragmentMapped(unsigned int id) {
    Init();
    if (id == 0x31) { // the battle engine (fragment79): replay ares's timing in the battle too (move animations)
        StartRetraces(id);
        return;
    }
    if (id < 0x50 || id > 0x5B) return;
    Port_SyncEvent("load"); // sync:load in a route: a mini-game's fragment was mapped (it starts loading)
    StartRetraces(id);
    if (!g.force) return;
    RestartEffects();
    if (g.out) fprintf(g.out, "G %u\n", id), fflush(g.out);
}

// The Mini-Game Park picks the cast of the confirmed game (func_87F0EA40: for each seat and game a coin flip between its
// two Pokémon, e.g. Cleffa or Igglybuff). It draws from the resident LCG, as do the select screen's idle animations up
// to that moment (the guide's blinking, the picture's event tracks); how often those draw depends on where they are in
// their cycles, so on how long the menu has been up, and the port loads it faster than the console. Restart the random
// numbers alike on both sides right before the flips (at the confirm press, ~18 frames before, was not enough).
void Port_XcheckCastRoll(void) {
    Init();
    if (!g.force) return;
    RestartEffects();
    if (g.out) fprintf(g.out, "C\n"), fflush(g.out);
}

// RecordSelection_PrepareTwoParties (fragment20): Battle Now! draws both random teams from guRandom, whose state
// depends on how many frames the main menu idled (AreaSelect_StepStateMachine draws once a frame; the port reaches the menu ~8 frames
// sooner than the console): restart the random numbers alike on both sides, as ares_ref's hook on the same function.
void Port_XcheckPartyRoll(void) {
    Init();
    if (!g.force) return;
    RestartEffects();
    if (g.out) fprintf(g.out, "P\n"), fflush(g.out);
}

// RecordText_SelectAndMeasure / func_82602E14 (fragment20): the battle-prep screen picks each COM trainer's greeting
// (and so the portrait it shows) with guRandom, whose state depends on how long the menus ran: restart it alike on both
// sides, as ares_ref's hooks on the same functions.
void Port_XcheckGreetingRoll(void) {
    Init();
    if (!g.force) return;
    RestartEffects();
    if (g.out) fprintf(g.out, "G\n"), fflush(g.out);
}

void Port_XcheckCommandStart(void) {
    Init();
    State("cmd", 1, 0);
    g.moveActive = g.partyLogged = 0;
    Port_SyncEvent("cmd");
}

void Port_XcheckPartyReady(unsigned side) {
    Init();
    if (side != 0 || !g.moveActive) return;
    if (!g.partyLogged) { State("party", 1, 0); g.partyLogged = 1; }
    Port_SyncEvent("party1");
}

void Port_XcheckEffectLoad(int ready) {
    extern uint64_t Port_RouteTick(void);
    extern uint16_t D_80094904;
    extern unsigned int Port_GuRandomState(void);
    Init();
    if (ready && g.readyClockArmed) {
        const char* value = getenv("PORT_XCHECK_EFFECT_CLOCK_READY");
        if (g.out) fprintf(g.out, "K effect_clock_ready=%u reset=%s\n", D_80094904, value);
        D_80094904 = (uint16_t)strtoul(value, NULL, 0);
        Port_XcheckInvalidateActorAnimationStamps(D_80094904);
        // Keep the frame-begin particle derivatives coherent with this explicit
        // mid-frame fixture reset, before any newly loaded effect can read them.
        { extern void FrameCounter_Update(void); FrameCounter_Update(); }
        g.readyClockArmed = 0;
    }
    if (!g.load || !g.out) return;
    fprintf(g.out, "LOAD frame=%llu side=%u move=%u ready=%d clock=%u gu=%08x lcg=%08x\n", (unsigned long long)Port_RouteTick(), sBattleAttackerSide + 1, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0, ready, D_80094904, Port_GuRandomState(), D_80124D50);
    fflush(g.out);
}

void Port_XcheckPartyChoice(unsigned side) {
    Init();
    if (side != 0 || !g.moveActive || g.partyLogged != 1) return;
    State("party_choice", 1, 0);
    g.partyLogged = 2;
}

int Port_XcheckVisualEnabled(void) {
    Init();
    return g.visual && g.out && g.moveActive;
}

void Port_XcheckVisualActorDone(unsigned side) {
    extern uint64_t Port_RouteTick(void);
    if (!Port_XcheckVisualEnabled() || side < 1 || side > 2) return;
    if (g.visualMove && sActiveSnapshotPtr && sActiveSnapshotPtr[8] == g.visualMove) {
        g.visualActorMask |= 1u << (side - 1);
    }
    fprintf(g.out, "VACTOR frame=%llu side=%u move=%u\n", (unsigned long long)Port_RouteTick(), side, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0);
    fflush(g.out);
}

void Port_XcheckVisualProbe(unsigned updateMask, unsigned drawMask, unsigned scriptActive,
                            unsigned pendingMask, unsigned particles, unsigned spawns) {
    extern uint64_t Port_RouteTick(void);
    if (!Port_XcheckVisualEnabled()) return;
    unsigned busy = updateMask | drawMask | scriptActive | pendingMask | particles | spawns;
    g.visualBusy |= busy != 0;
    // Actor completion alone precedes target particles. Observe their drain
    // after the final effect update, including when the next packet is idle.
    if (!g.visualEnded && g.visualBusy && g.visualActorMask == 3 && !busy) {
        State("visual_end", g.visualSide, g.visualMove);
        g.visualEnded = 1;
    }
    static unsigned last[7];
    unsigned values[] = { updateMask, drawMask, scriptActive, pendingMask, particles, spawns, sActiveSnapshotPtr ? sActiveSnapshotPtr[8] : 0 };
    if (!memcmp(values, last, sizeof last)) return;
    memcpy(last, values, sizeof last);
    fprintf(g.out, "VPROBE frame=%llu move=%u update=%u draw=%u script=%u pending=%u particles=%u spawns=%u\n", (unsigned long long)Port_RouteTick(), values[6], updateMask, drawMask, scriptActive, pendingMask, particles, spawns);
    fflush(g.out);
}
