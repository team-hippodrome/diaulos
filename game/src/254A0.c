#include "229E0.h"
#include "254A0.h"
#include "mods.h" // PORT: Pokémon from outside the game
#include "audio_functions.h"


/* Reads the address of the voice cue bank table from its ROM header (8 bytes at
 * D_154F190 + 4) and makes it absolute. */
void Audio_LoadVoiceCueTable(void) {
    Audio_ReadRomBlocking((u32)(uintptr_t)D_154F190 + 4, (u8 *)&D_800D1900, 8);
    D_800D1900 = Port_ReadBE32(&D_800D1900) + (u32)(uintptr_t)D_154F190; // PORT: a big-endian ROM word
}

/*
 * Relocates a table whose first byte is an entry count and whose u32 offsets start at +4: each
 * offset is increased by the table base address arg0. Sets byte +1 to 1 afterwards, which marks
 * the table as relocated.
 * Called by Audio_PlayVoiceCue (//@src/254A0.c).
 */
// Relocates a cue bank loaded into one of the D_800D17C0 slots: a count byte, a relocated flag, then count offsets
// (from the bank's start) of its cue lists. PORT: the N64 adds the bank's address to each offset in place, which a
// 32-bit slot cannot hold on the host; the offsets are swapped to host order instead and Audio_PlayVoiceCue adds the base
// when it reads one.
void func_800248EC(void *arg0) {
    u8 count = *(u8 *)arg0;
    u32 *ptr = (u32 *)((u8 *)arg0 + 4);
    u32 i = 0;
    while (i < count) {
        *ptr = Port_ReadBE32(ptr);
        i++;
        ptr++;
    }
    *((u8 *)arg0 + 1) = 1;
}

// cue ids that keep their variant when arg3 is 1 or 2 (27). PORT: no size, so the compiler assumes no 16-byte
// alignment (a lifted alias, D_80090094 + 0x9C4, is not aligned)
extern u8 D_80090A58[];
extern u8 D_800D17C0[2][0xA0]; // the two cached cue banks (slots handed out by Audio_GetOrCacheResourceId)
extern u32 D_800D1908[2];      // the ROM table entry of the bank being loaded: offset, size
extern u8 D_80091B04;

/* Plays the Pokemon voice cue `arg1` of species `arg0` on sequence player 3,
 * loading the species' cue bank when needed, so the voice follows its model
 * animation. */
// Plays a cue (a Pokemon cry, by species) on sequence player 3. From hand_asm/23D10/func_80024974_manual.s, which the
// decomp keeps as assembly. playerSide (0 or 1) is remembered in D_80090A78; variant picks one of the bank's cue lists
// and pitch the entry whose [lo, hi] range holds it.
void Audio_PlayVoiceCue(s32 playerSide, s16 cueIdArg, s16 variantArg, s32 arg3, s32 pitch) {
    u8 side = playerSide & 0xFF;
    u32 id = (u32)(s32)cueIdArg;
    u32 variant = (u32)(s32)variantArg;
    s32 checkMode;
    s32 i;
    s32 slot;
    u8 *bank;
    u8 *list;
    u8 *record;
    u32 count;
    u32 lo;
    u32 hi;
    u8 value;
    s32 offset;
    s32 group;

    if (side >= 2 || Port_ModHasModel(cueIdArg)) { // PORT: the sounds go with the game's own clips (src/port/mods.h)
        return;
    }
    if (!Port_AudioEnabled()) { // PORT: sound engine off (PORT_AUDIO=0): its cue table (D_800D1900) was never read
        return;
    }
    checkMode = TRUE;
    if (id >= 0xFE) {
        if (id < 0x117) {
            id = 0xC9;
        }
    }
    if ((id == 0x12C) || (id == 0x117)) {
        id = 1;
    } else {
        checkMode = FALSE;
        if ((id == 0) || (id >= 0xFC)) {
            return;
        }
    }
    id--;
    if (checkMode && (D_80091B04 != 0xFB)) {
        Audio_PlayYellowPikachuCry((s32)variant);
    }
    D_80090A54 = 0;
    if ((variant != 0) || (side == (u8)D_80090A78)) {
        AudioThread_QueueCmdS32(0x83030000, 0);
    }
    if ((arg3 == 1) || (arg3 == 2)) {
        for (i = 0; i < 27; i++) {
            if ((id + 1) == D_80090A58[i]) {
                break;
            }
        }
        if (i == 27) {
            variant = 0;
        }
    }

    slot = Audio_FindCachedVoiceCueSlot(id + 1);
    if (slot < 0) {
        slot = Audio_GetOrCacheResourceId(id + 1);
        Audio_ReadRomBlocking(D_800D1900 + id * 8 + 4, (u8 *)D_800D1908, 8);
        // PORT: the table entry is two big-endian ROM words
        D_800D1908[0] = Port_ReadBE32(&D_800D1908[0]) + D_800D1900;
        D_800D1908[1] = Port_ReadBE32(&D_800D1908[1]);
        Audio_ReadRomBlocking(D_800D1908[0], D_800D17C0[slot], D_800D1908[1]);
    }

    bank = D_800D17C0[slot];
    count = bank[0];
    if (count == 0) {
        return;
    }
    if (!(variant < count)) {
        return;
    }
    if (bank[1] == 0) {
        func_800248EC(bank);
    }
    list = bank + ((u32 *)(bank + 4))[variant]; // PORT: the relocated slot holds an offset (see func_800248EC)
    count = list[0];
    if (count == 0) {
        return;
    }
    record = list;
    for (i = 0; ; record += 3) {
        lo = record[1];
        hi = record[2];
        value = record[3];
        i++;
        if (!((u32)pitch < lo) && !(hi < (u32)pitch)) {
            break;
        }
        if (i == (s32)count) {
            return;
        }
    }

    offset = hi - pitch;
    if (id == 0xFA) {
        group = 4;
    } else {
        group = id / 50;
    }
    AudioThread_QueueCmdS32(0x83030000, 0);
    group += 0x23;
    if (group != D_80090A50) {
        AudioThread_QueueCmdS32(0xE3000000, 0);
    }
    AudioThread_QueueCmdS32(((group & 0xFF) << 8) | 0x82030000, 0);
    AudioThread_QueueCmdF32(0x41030000, 0.63f);
    D_80090A50 = group;
    AudioThread_QueueCmdS8(0x06030000, (s8)value);
    offset *= 6;
    AudioThread_QueueCmdS8(0x06030002, (s8)(((offset & 0x7F00) >> 8) | 0x80));
    AudioThread_QueueCmdS8(0x06030003, (s8)offset);
    D_80090A78 = side;
    D_80090A54 = 1;
}

/* Clears the D_80090A54 playing flag and fades sequence player 3 out over arg0 * 3 frames (command
 * 0x83030000). Player 3 plays the voice cues that Audio_PlayVoiceCue starts; Audio_PlayMoveSound calls
 * this with 0x14 before a move's sound. */
void Audio_FadeOutVoiceCue(s32 arg0) {
    D_80090A54 = 0;
    AudioThread_QueueCmdS32(0x83030000U, arg0 * 3); // PORT: the decomp passed arg0 as an extra, ignored argument
}

/* Clears the voice cue state: no cue playing and no bank loaded. */
void Audio_ResetVoiceCues(void) {
    D_80090A50 = 0;
    (*(s8 *)((u8 *)(&D_80090A74) + (0))) = 0;
    (*(s8 *)((u8 *)(&D_80090A74) + (1))) = 0;
    D_80090A78 = -1;
}

s32 Audio_GetOrCacheResourceId(u32 id) {
    s32 found;
    s32 slot;
    u8 replacement;
    AudioResourceCacheView *cache;
    if ((id == 0 || id >= 0xFC) && id != 0x12C) { return -1; }
    found = Audio_FindCachedVoiceCueSlot(id);
    if (found == 0 || found == 1) { return found; }
    cache = (AudioResourceCacheView *)D_80090A74;
    for (slot = 0; slot < 2; slot++) {
        if (cache->ids[slot] == 0) {
            cache->ids[slot] = id;
            return slot;
        }
    }
    replacement = cache->lastSlot ^ 1;
    cache->ids[replacement] = id;
    cache->lastSlot = replacement;
    return replacement;
}

/*
 * Empty function used as padding between functions in this file. No caller found.
 */
void func_80024D6C_padding(void) {}

/* Returns the slot (0 or 1) of the two-entry voice cue cache D_80090A74 that holds the cue table of species id arg0
 * (1-251, or 0x12C), -2 when neither slot holds it, or -1 for an invalid id. Audio_PlayVoiceCue calls it, and on a miss
 * Audio_GetOrCacheResourceId picks a slot and Audio_PlayVoiceCue loads the species' cue table from ROM into D_800D17C0[slot];
 * those cues play on sequence player 3 (cue bank sequences 0x23-0x27). */
s32 Audio_FindCachedVoiceCueSlot(u32 arg0) {
    s32 var_v1;
    u8 *var_v0;

    if (((arg0 == 0) || (arg0 >= 0xFCU)) && (arg0 != 0x12C)) {
        return -1;
    }
    var_v0 = D_80090A74;
    var_v1 = 0;
loop_5:
    if (arg0 == *var_v0) {
        return var_v1;
    }
    var_v1 += 1;
    var_v0 += 1;
    if (var_v1 == 2) {
        return -2;
    }
    goto loop_5;
}

/*
 * Stores arg0 in D_80090A80 and returns early for 0, 1, 11, 12 and any other value. For arg0 2-10
 * it maps to a sound ID in 0x100-0x109 (2->0x100, 3->0x107, 4->0x106, 5->0x102, 6->0x103,
 * 7->0x108, 8->0x105, 9->0x109, 10->0x104) and passes it with 0xA to Audio_PlayCry.
 * Called by Audio_PlayVoiceCue (//@src/254A0.c) when the special-sound path is taken.
 * pj64 (Dec 20 hunt on a382167): hit when Pokemon Yellow's Partner Pikachu (display species 279 / 0x117) entered battle in Prime Cup, called from Audio_PlayVoiceCue+0x74.
 */
void Audio_PlayYellowPikachuCry(s32 arg0) {
    D_80090A80 = arg0;
    switch (arg0) {
    case 0:
    case 1:
    case 11:
    case 12:
    default:
        return;
    case 2:
        arg0 = 0x100;
        break;
    case 3:
        arg0 = 0x107;
        break;
    case 4:
        arg0 = 0x106;
        break;
    case 5:
        arg0 = 0x102;
        break;
    case 6:
        arg0 = 0x103;
        break;
    case 7:
        arg0 = 0x108;
        break;
    case 8:
        arg0 = 0x105;
        break;
    case 9:
        arg0 = 0x109;
        break;
    case 10:
        arg0 = 0x104;
        break;
    }
    Audio_PlayCry(arg0, 0xA);
}

