#include "global.h"
#include "fragment88.h"
#include "4CC20.h"
#include "585D0.h"
#include "615D0.h"
#include "36300.h"
#include "port_endian.h"
#include "enhancements/enhancements.h" // PORT: Mystery Gift roll fix
#include "enhancements/japanese_decor.h" // PORT: the Japanese My Room decorations
#include <stdio.h> // PORT: its PORT_ENH_LOG line
extern void _bzero(void *, s32);

// PORT: Mystery Gift roll fix (an enhancement, gEnhancements.MysteryGiftRollFix, on by default). Every roll below
// keeps one byte of the LCG Math_NextLcg (x * 0x19660D + 0x3C6EF35F). Retail keeps the LOW byte, and the low byte
// of a power-of-two LCG is a generator of its own with period 256: the seed's low byte decides the whole visit, so a
// visit has only 256 outcomes and two decorations (indices 34 and 36 of D_81C008C4, the very rare roll's 4th draw
// below 154) never come up. The fix keeps the TOP byte, whose period is 2^32: same draws, odds and tables.
static u8 MysteryGift_Random8(void) {
    u32 value = Math_NextLcg();
    return Port_Enh_MysteryGiftRollFixEnabled() ? (u8)(value >> 24) : (u8)value;
}


u16 fragment88_main(u8 arg0) {
    u16 result;
    if (arg0 < 0x29) {
        result = arg0 + 0x2A4;
    } else {
        result = arg0 + 0x2A7;
    }
    return result;
}

// D_81C0089C maps these weighted indices to Mystery Gift item IDs.
u8 MysteryGift_RollItemIndex_fragment88(u8 first_bits, u8 second_bits) {
    u8 index;
    u8 result;
    s32 bit_set;

    if (MysteryGift_Random8() < 25U) {
        if (MysteryGift_Random8() < 50U) {
            if (MysteryGift_Random8() < 50U) {
                if (first_bits & 0x80) {
                    result = 33;
                } else {
                    result = 32;
                }
            } else {
                result = ((first_bits >> 4) & 7) + 24;
            }
        } else {
            index = MysteryGift_Random8();
            index &= 3;
            bit_set = (first_bits & (1 << index)) ? 1 : 0;
            result = index * 2 + bit_set + 16;
        }
    } else {
        index = MysteryGift_Random8();
        index &= 7;
        bit_set = (second_bits & (1 << index)) ? 1 : 0;
        result = index * 2 + bit_set;
    }
    return result;
}

// D_81C008C4 maps these weighted indices to decoration rewards.
u8 MysteryGift_RollDecorationIndex_fragment88(u8 first_bits, u8 second_bits, u8 rare_choice) {
    u8 index;
    u8 result;
    s32 bit_set;

    // PORT: with the roll fix and a Japanese ROM, one more roll first: 1 in 256 for each Japanese poster (index 37 on)
    if (Port_JpDecor_CanDrop()) {
        result = MysteryGift_Random8();
        if (result < JP_DECOR_COUNT) {
            return 37 + result;
        }
    }
    if (MysteryGift_Random8() < 36U) {
        if (MysteryGift_Random8() < 72U) {
            if (MysteryGift_Random8() < 72U) {
                result = MysteryGift_Random8();
                // PORT: with the roll fix, the very rare 4th draw also gives the Unown Doll (index 35, which retail
                // never rolls): 0-49 Pikachu Bed (Round 2) or Tentacool Doll, 50-99 Tentacool Doll, 100-189 Unown
                // Doll, 190-255 Big Lapras / Surf Pikachu Doll, so the Unown Doll comes up about 1 pick in 256 and the
                // others keep their retail proportions (77 / 77 / 102)
                if (Port_Enh_MysteryGiftRollFixEnabled()) {
                    if (result < 50) {
                        result = rare_choice ? 34 : 36;
                    } else if (result < 100) {
                        result = 36;
                    } else if (result < 190) {
                        result = 35;
                    } else if (first_bits & 0x80) {
                        result = 33;
                    } else {
                        result = 32;
                    }
                } else if (result < 77) {
                    if (rare_choice) {
                        result = 34;
                    } else {
                        result = 36;
                    }
                } else if (result < 154) {
                    result = 36;
                } else if (first_bits & 0x80) {
                    result = 33;
                } else {
                    result = 32;
                }
            } else {
                result = ((first_bits >> 4) & 7) + 24;
            }
        } else {
            index = MysteryGift_Random8();
            index &= 3;
            bit_set = (first_bits & (1 << index)) ? 1 : 0;
            result = index * 2 + bit_set + 16;
        }
    } else {
        index = MysteryGift_Random8();
        index &= 7;
        bit_set = (second_bits & (1 << index)) ? 1 : 0;
        result = index * 2 + bit_set;
    }
    return result;
}

void func_81C002E4(void *arg0, void *arg1, u8 arg2) {
    (*(s8 *)((u8 *)(arg1) + (0))) = (s8) (MysteryGift_Random8() & 1);
    (*(s8 *)((u8 *)(arg1) + (1))) = MysteryGift_RollItemIndex_fragment88((*(u8 *)((u8 *)(arg0) + (0))), (*(u8 *)((u8 *)(arg0) + (1))));
    (*(s8 *)((u8 *)(arg1) + (2))) = MysteryGift_RollDecorationIndex_fragment88((*(u8 *)((u8 *)(arg0) + (1))), (*(u8 *)((u8 *)(arg0) + (0))), arg2);
}

// Record this save's ID while under the five-entry limit, then roll both selections.
s32 MysteryGift_TryPrepareSelections_fragment88(u8 slot, u8 allow_special) {
    u8 count;
    s32 save_index;
    s32 metadata[4];
    u8 id_bytes[2];
    s32 result;

    result = 0;
    // PORT: with @rng the seed comes from a seeded stream, as ares_ref's (src/port/xcheck.c): it picks the gifts.
    Math_SeedLcg(Port_XcheckOsGetCount(7, "MysteryGift_TryPrepareSelections", osGetCount()));
    save_index = slot;
    GbSave_GetTrainerIdAndName(save_index, metadata);
    GbData_WriteU16BE(id_bytes, *(u16 *)metadata);
    count = GbSave_GetMysteryGiftPartnerCount(save_index);
    if (count < 5) {
        GbSave_SetMysteryGiftPartnerId(save_index, count, *(u16 *)metadata);
        count++;
        GbSave_SetMysteryGiftPartnerCount(save_index, count);
        func_81C002E4(id_bytes, D_81C00972, allow_special);
        func_81C002E4(id_bytes, D_81C00976, allow_special);
        if (Port_Enh_Log()) { // PORT: the two picks (coin, item index, decoration index), for tests
            fprintf(stderr, "[enh] mystery gift (roll fix %s): %d %d %d / %d %d %d\n",
                    Port_Enh_MysteryGiftRollFixEnabled() ? "on" : "off", D_81C00972[0], D_81C00972[1],
                    D_81C00972[2], D_81C00976[0], D_81C00976[1], D_81C00976[2]);
        }
        result = 1;
    }
    return result;
}

// PORT: D_81C008EA (the decoration rewards, u16 256 + decoration ID) sits in the lifted D_81C00830 block, which keeps
// it in N64 byte order: read it big-endian (as host u16s the IDs came out as 0x0E01 for 0x010E: the girl asked for the
// wrong doll and the gift record named another decoration).
#define MG_DECORATION_REWARD(i) PORT_BE16(D_81C008EA[i])

// Updates the saved gift and decoration flags for D_81C00972's selection.
//@src/585D0.c
u16 MysteryGift_ReceiveReward_fragment88(u8 slot) {
    u8 decoration;
    u16 result;

    result = 0;
    if (D_81C00972[0]) {
        if (D_81C00972[2] < 37) {
            decoration = D_81C008C4[D_81C00972[2]];
            if (GbSave_TestGiftDecorationFlag(slot, decoration) == 0) {
                result = MG_DECORATION_REWARD(decoration);
                GbSave_MarkGiftDecorationReceived(slot, decoration);
                GbSave_SetEventFlag(slot, fragment88_main(decoration));
            }
        } else if (D_81C00972[2] < 37 + JP_DECOR_COUNT) {
            // PORT: a Japanese poster: the Game Boy game gets its own version of it (PIPPI is its Clefairy poster), new or
            // not, and the port keeps that this save has the Japanese one
            s32 which = D_81C00972[2] - 37;

            decoration = Port_JpDecor_Get(which)->decoFlag;
            if (!Port_JpDecor_Owned(slot, which) || GbSave_TestGiftDecorationFlag(slot, decoration) == 0) {
                result = JP_DECOR_REWARD(which);
                GbSave_MarkGiftDecorationReceived(slot, decoration);
                GbSave_SetEventFlag(slot, fragment88_main(decoration));
                Port_JpDecor_SetOwned(slot, which);
            }
        }
    }
    if (result == 0) {
        if (D_81C00972[1] < 37) {
            result = D_81C0089C[D_81C00972[1]];
            GbSave_SetMysteryGiftItem(slot, result);
        }
    }
    if (result == 0) {
        result = 173;
    }
    return result;
}

// Prefer an unowned decoration (256 + decoration ID), then an item, then Berry.
u16 MysteryGift_SelectReward_fragment88(u8 *decoration_flags_addr) { // PORT: a pointer (was s32)
    u16 result;
    u8 index;

    result = 0;
    if (D_81C00976[0]) {
        if (D_81C00976[2] < 37) {
            index = MG_DECORATION_REWARD(D_81C008C4[D_81C00976[2]]) - 256;
            // PORT: the flags (and the save's record of what the girl has) hold 36 decorations, 0x100-0x123. The
            // Unown Doll (0x124, which only the roll fix rolls) has no slot there, so this pick gives its item instead
            if (index < 36 && *(index + (u8 *)decoration_flags_addr) == 0) {
                result = index + 256;
            }
        }
    }
    if (result == 0) {
        if (D_81C00976[1] < 37) {
            result = D_81C0089C[D_81C00976[1]];
        }
    }
    if (result == 0) {
        result = 173;
    }
    return result;
}

// PORT: Text_GetString is declared in port_types.h
extern u8 func_8005D92C(s32);
extern Fragment88GiftPokemon D_81C00830[3][6];
extern Fragment88GiftTeam D_81C00940;
// Fill and save a six-Pokemon Mystery Gift team from one of three ROM templates.
void MysteryGift_BuildTeam_fragment88(u8 slot) {
    u8 template_index;
    s32 i;

    _bzero(&D_81C00940, sizeof(D_81C00940));
    GbText_EncodeName(&D_81C00940, Text_GetString(61, 62));
    switch (func_8005D92C(slot)) {
    case 5:
    case 7:
        D_81C00940.version = 1;
        break;
    case 6:
        D_81C00940.version = 2;
        break;
    }
    template_index = Math_NextLcg() % 3;
    for (i = 0; i < 6; i++) {
        D_81C00940.pokemon[i] = D_81C00830[template_index][i];
    }
    D_81C00940.marker = 0xFF;
    GbSave_SetTrainerHouseEntry(slot, &D_81C00940);
}

void func_81C00740(u8 arg0, s16 *arg1, s16 *arg2, u8 *arg3, u8 arg4) { // PORT: arg3 a pointer (was s32)
    if (MysteryGift_TryPrepareSelections_fragment88(arg0, arg4) != 0) {
        MysteryGift_BuildTeam_fragment88(arg0);
        *arg1 = MysteryGift_ReceiveReward_fragment88(arg0);
        *arg2 = MysteryGift_SelectReward_fragment88(arg3);
    }
}

/* mkdraft:func_81C007A4 begin */
// Read the slot's three bytes at D_801285D8[...] + 0x5FA, subtract
// (arg1 - data[1]) from data[0], adding 140 when that subtrahend is negative,
// write data[0] = 1 and data[1] = arg1's low byte back, then clear the
// D_80128570 entry's 0x5E5 byte when the difference is not positive.
//@src/585D0.c


void func_81C007A4(u8 arg0, u16 arg1) {
    u8 data[3];
    s32 result;

    GbSave_GetMysteryGiftTimer(arg0, data);
    result = arg1 - data[1];
    if (result < 0) {
        result += 140;
    }
    result = data[0] - result;
    data[0] = 1;
    data[1] = arg1 & 0xFF; // FAKE: mask is a no-op on this u8 store; without it the diff scores 35
    GbSave_SetMysteryGiftTimer(arg0, data);
    if (result <= 0) {
        GbSave_SetMysteryGiftPartnerCount(arg0, 0);
    }
}
/* mkdraft:func_81C007A4 end */
