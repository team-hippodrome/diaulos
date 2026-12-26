#include "global.h"
#include "73C80.h"


/*
 * Stores arg2, arg3 and arg4 into the unk_1D4 bytes of entry arg1 in the WholeCopyDestination476 array at arg0.
 * Called by func_81407310 (//@src/fragments/battle_order_select/fragment12_E7C00.c).
 */
void func_80073080(u8 *arg0, u8 arg1, u8 arg2, u8 arg3, u8 arg4) {
    u8 *temp_v0;

    temp_v0 = arg0 + arg1 * 0x1DC; // PORT: no u32 round trip
    temp_v0[0x1D4] = arg2;
    temp_v0[0x1D5] = arg3;
    temp_v0[0x1D6] = arg4;
}

extern u8 *GbText_EncodeName(void *, void *);
extern void func_80051864(void *, void *);
typedef char WholeCopyDestinationSizeCheck[sizeof(WholeCopyDestination1128)==1128? 1 : PORT_N64_LAYOUT_CHECK];
/*
 * Copies the names of both sides, six slots each, and the config from arg1 into arg0.
 * Called by func_81407310 (//@src/fragments/battle_order_select/fragment12_E7C00.c).
 */
// Copy the two sides of the team order block (fragment12's D_8009DF70->unk_28) into the context's unk_20 records.
// PORT: arg1 is the host unk_D_8009DF70_28 (was WholeCopySource2200, its N64 layout: it holds the rules pointer).
void func_800730BC(WholeCopyDestination1128 *arg0, unk_D_8009DF70_28 *arg1) {
    s32 side;
    s32 slot;
    for (side = 0; side != 2; side++) {
        GbText_EncodeName(&arg0->sides[side], &arg1->unk_850[side]);
        for (slot = 0; slot != 6; slot++) {
            func_80051864(&arg1->unk_000[side][slot], &arg0->sides[side].entries[slot]);
        }
        arg0->sides[side].unk_0B = arg1->unk_880[side][0];
        arg0->sides[side].unk_0C = arg1->unk_880[side][1];
        arg0->sides[side].unk_24 = arg1->unk_894[side];
    }
    arg0->config = *(RosterCopy730BC *)arg1->unk_844;
}

extern void func_80051830(void *, void *);
extern s8 *GbText_DecodeName(void *, void *);
/*
 * Two-pass copy on the side records at arg0 and arg1: the selected pass uses an address, the fill pass a source slot index.
 * Called by BattleSetup_BuildBattleArgs (//@src/6AA80.c).
 * JP Mobile Stadium only: gated on (mode & 0xFF00) == 0x700.
 */
void func_80073208(u8 *arg0, u8 *arg1) {
    s32 side;
    s32 filled;
    u32 selected;
    // Fill pass: source slot index.
    s32 address_or_index;
    u8 mask;
    for (side = 0; side != 2; side++) {
        mask = 0;
        // PORT: a record may bring 1-6 Pokémon (part byte 0x1D3 and that many order bytes from 0x1D4; retail records
        // hold a zero there and three order bytes): tools/showdown_replay builds Showdown's battles that way
        s32 brought = (arg1 + side * 476)[0x1D3];
        if (brought < 1 || brought > 6) brought = 3;
        (arg0 + side * 1248)[2] = 1;
        (arg0 + side * 1248)[3] = brought;
        (arg0 + side * 1248)[7] = (arg1 + side * 476)[0x1D3] == brought ? brought : 6; // PORT: such a party is all brought
        (arg0 + side * 1248)[8] = brought;
        (arg0 + side * 1248)[10] = 0;
        (arg0 + side * 1248)[4] = side;
        (arg0 + side * 1248)[5] = side;
        filled = 0;
        for (; filled != brought; filled++) {
            selected = (arg1 + side * 476)[0x1D4 + filled];
            // PORT: retail kept the destination in an s32
            func_80051830((arg0 + side * 1248) + 24 + filled * 88, (u32 *)(arg1 + side * 476) + selected * 15 + 10);
            mask |= 1 << selected;
        }
        while (filled < 6) {
            for (address_or_index = 0; address_or_index != 6; address_or_index++) {
                if (!(mask & (1U << address_or_index))) {
                    func_80051830((arg0 + side * 1248) + 24 + filled * 88, (u32 *)(arg1 + side * 476) + address_or_index * 15 + 10);
                    mask |= (1U << address_or_index);
                    break;
                }
            }
            filled++;
        }
        GbText_DecodeName(arg0 + side * 1248 + 0x48C, (arg1 + side * 476));
    }
}


/*
 * Copies one WholeCopyDestination476 entry from arg1 (index arg3) into arg0 (index arg2).
 * Called by BattleSetup_BuildOrderSelectArgs (//@src/6AA80.c).
 * JP Mobile Stadium only: gated on (mode & 0xFF00) == 0x700.
 */
void func_80073394(u8 *arg0, u8 *arg1, u8 arg2, u8 arg3) {
    u8 *src;
    u8 *dst;

    src = arg1 + arg3 * 0x1DC;
    dst = arg0 + arg2 * 0x4E0;
    *(RosterCopy730BC *)(dst + 0x49C) = *(RosterCopy730BC *)(src + 0x190);
    dst[0x49A] = 0xFF;
}
