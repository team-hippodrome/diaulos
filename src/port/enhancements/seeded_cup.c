// Seeded Challenge Cup (hippodrome-utils docs/specs/game_specific/2/SEEDED_CHALLENGE_CUP.md). Compiled with the game
// code. Off by default (gEnhancements.SeededChallengeCup).
//
// The game rolls every Challenge Cup team (yours and each trainer's) in fragment81's func_84302148, which restarts
// the random numbers (the LCG Math_NextLcg) from the CPU counter, osGetCount, at each roll. With the option on, a
// division is played from one seed: each roll's counter value is mixed from the seed and the roll's round and kind, so
// the same seed gives the same teams. Every 32-bit value is a counter value the game could have read, so each team is
// one the stock game can roll.
//
// Z on the division screen (fragment19's CupSelect_HandleDivisionInput) opens a window to type the seed (8 hexadecimal digits; it
// starts on the last division's). A division started without one gets a random seed, shown in that window the next
// time, so a good team can be shared.
#include <stdio.h>

#include "global.h"
#include "audio_cue_dispatch.h"

#include "enhancements/enhancements.h"

static struct {
    s32 open;     // the seed window is up
    s32 cursor;   // the digit being edited (0 = the leftmost)
    u32 entry;    // the window's value
    s32 typed;    // the window's value is the next division's seed
    u32 next;     // (that seed)
    s32 active;   // a seeded division is being played
    u32 seed;     // its seed (also the window's starting value)
    s32 anim;     // the window's open/close frames (0..PORT_SEED_ANIM)
    s32 played;   // a seeded division was played (seed is its seed)
    s32 shown;    // this frame is the Challenge Cup's division screen (the window or its hint is drawn)
} sS;

static u32 Lcg(u32 x) {
    return x * 0x0019660D + 0x3C6EF35F; // Math_NextLcg
}

// fragment19 CupSelect_HandleDivisionInput, each frame of the division screen: `challenge` when the cup picked is the Challenge Cup.
// Returns 1 when the window took the frame's buttons (the screen then ignores them).
s32 Port_Enh_SeedCupDivisionInput(s32 challenge, u16 pressed, u16 repeat) {
    s32 shift;
    u32 digit;

    if (!challenge || !Port_Enh_SeededCupEnabled()) {
        sS.open = 0;
        sS.anim = 0;
        return 0;
    }
    sS.shown = 1;
    if (!sS.open) {
        if (sS.anim > 0) sS.anim--;
        if (!(pressed & 0x2000)) {
            return 0;
        }
        sS.open = 1;
        sS.cursor = 0;
        sS.entry = sS.typed ? sS.next : sS.seed;
        Audio_PlayEnhancementMenuSound(1);
        return 1;
    }
    if (sS.anim < PORT_SEED_ANIM) sS.anim++;
    shift = (7 - sS.cursor) * 4;
    digit = (sS.entry >> shift) & 0xF;
    if (repeat & 0x0200) { // left
        sS.cursor = (sS.cursor + 7) % 8;
        Audio_PlayEnhancementMenuSound(1);
    } else if (repeat & 0x0100) { // right
        sS.cursor = (sS.cursor + 1) % 8;
        Audio_PlayEnhancementMenuSound(1);
    } else if (repeat & 0x0800) { // up
        sS.entry = (sS.entry & ~(0xFu << shift)) | (((digit + 1) & 0xF) << shift);
        Audio_PlayEnhancementMenuSound(1);
    } else if (repeat & 0x0400) { // down
        sS.entry = (sS.entry & ~(0xFu << shift)) | (((digit + 15) & 0xF) << shift);
        Audio_PlayEnhancementMenuSound(1);
    }
    if (pressed & 0x8000) { // A: this seed for the next division
        sS.typed = 1;
        sS.next = sS.entry;
        sS.open = 0;
        Audio_PlayEnhancementMenuSound(0x8D);
        if (Port_Enh_Log()) {
            fprintf(stderr, "[enh] seeded cup: seed %08X typed\n", (unsigned)sS.next);
        }
    } else if (pressed & 0x4000) { // B: back, nothing changes
        sS.open = 0;
        Audio_PlayEnhancementMenuSound(3);
    } else if (pressed & 0x2000) { // Z: a random seed for the next division
        sS.typed = 0;
        sS.open = 0;
        Audio_PlayEnhancementMenuSound(3);
    }
    return 1;
}

// fragment19 CupSelect_HandleDivisionInput, when a division is picked with A.
void Port_Enh_SeedCupDivisionChosen(s32 challenge) {
    sS.open = 0;
    sS.active = 0;
    if (!challenge || !Port_Enh_SeededCupEnabled()) {
        sS.typed = 0;
        return;
    }
    sS.active = 1;
    sS.seed = sS.typed ? sS.next : Lcg(osGetCount() ^ 0xA5A5A5A5u);
    sS.typed = 0;
    sS.played = 1;
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] seeded cup: division started with seed %08X\n", (unsigned)sS.seed);
    }
}

// fragment19's entry (CupSelect_Main): a seeded division ends when the cup list comes up again.
void Port_Enh_SeedCupLeft(void) {
    sS.active = 0;
}

// fragment81 func_84302148: the counter value the roll restarts the random numbers from. `round` is the trainer's
// round (its index in the division), `trainer` nonzero for a trainer's team (0: yours).
u32 Port_Enh_SeedCupCount(u32 count, u32 round, s32 trainer) {
    u32 x;

    if (!sS.active || !Port_Enh_SeededCupEnabled()) {
        return count;
    }
    // each roll its own counter value, mixed from the seed and the roll's number (murmur3's finaliser), so that no
    // roll's random numbers are another's shifted by a step, as consecutive LCG values would be
    x = sS.seed ^ ((1 + (round & 0xFF) * 2 + (trainer != 0)) * 0x9E3779B9u);
    x ^= x >> 16;
    x *= 0x85EBCA6Bu;
    x ^= x >> 13;
    x *= 0xC2B2AE35u;
    x ^= x >> 16;
    if (Port_Enh_Log()) {
        fprintf(stderr, "[enh] seeded cup: roll round %u %s -> %08X\n", (unsigned)round, trainer ? "trainer" : "yours",
                (unsigned)x);
    }
    return x;
}

// fragment81 func_84302148, after the roll (PORT_ENH_LOG): the team rolled, 6 party records of 88 bytes (species,
// item, 4 moves, ..., level at 0x1D), for the same-seed tests.
void Port_Enh_SeedCupRolled(const u8 *team) {
    s32 i;
    if (!Port_Enh_Log() || !Port_Enh_SeededCupEnabled()) {
        return;
    }
    fprintf(stderr, "[enh] seeded cup: team");
    for (i = 0; i < 6; i++) {
        const u8 *m = team + i * 88;
        fprintf(stderr, " %u(L%u i%u %u/%u/%u/%u)", m[0], m[0x1D], m[1], m[2], m[3], m[4], m[5]);
    }
    fprintf(stderr, "\n");
}

// For the window (seed_entry.cpp, through Port_Enh_LatestSeedEntry): what it shows.
void Port_Enh_SeedCupPublish(void) {
    PortEnhSeedView v;
    if (!sS.shown) {
        return;
    }
    sS.shown = 0;
    v.open = sS.open;
    v.anim = (float)sS.anim / PORT_SEED_ANIM;
    v.cursor = sS.cursor;
    v.value = sS.open ? sS.entry : (sS.typed ? sS.next : sS.seed);
    v.random = !sS.typed;
    v.last = !sS.typed && sS.played;
    Port_Enh_PublishSeedEntry(&v);
}
