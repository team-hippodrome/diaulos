#include "global.h"
#include "72C30.h"
#include "fragment64_shared.h" // PORT: MG_SESSION_PLAYER


extern s32 func_87F0EFA0;
// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h
void Minigame_ProcessPlayerEvents(u8 *arg0, u8 arg1, s32 arg2) {
    ((void (*)(u8 *, u8, s32))(void *)Util_ConvertAddrToVirtAddr((uintptr_t)&func_87F0EFA0))(arg0, arg1, arg2);
}

extern s32 func_87F0EDDC;
void Minigame_UpdateControllerState(u8 *arg0, u8 arg1) {
    ((void (*)(u8 *, u8))(void *)Util_ConvertAddrToVirtAddr((uintptr_t)&func_87F0EDDC))(arg0, arg1);
}


/* Resets the minigame record arg0 (D_801291E0 + 0x2188): byte 0 = 7, counters +0x05/+0x06/+0x68/+0x6E cleared, +0x07 = 1,
 * and for each of the four players the halfword at +0x00 cleared, bit 7 of its flags cleared and the two bytes after them
 * cleared. Called by Minigame_InitSessionState and by func_800723FC after a minigame.
 * pj64: hit once on entering Mini-Games with a0 = 0x8012B368 (ra Minigame_InitSessionState+0x38) (Dec 20, a382167). */
void Minigame_ResetRecord(unk_func_800720A8 *arg0) {
    s32 var_v0;

    arg0->unk_00 = 7;
    arg0->unk_68 = 0;
    arg0->unk_05 = 0;
    arg0->unk_06 = 0;
    arg0->unk_07 = 1;
    arg0->unk_6E = 0;
    for (var_v0 = 0; var_v0 < 4; var_v0++) {
        arg0->unk_08[var_v0].unk_00 = 0;
        arg0->unk_08[var_v0].unk_16.unk_00 &= 0xFF7F;
        arg0->unk_08[var_v0].unk_16.unk_01.unk_01 = 0;
        arg0->unk_08[var_v0].unk_16.unk_01.unk_02 = 0;
    }
}

void Minigame_SetPlayerMask(s8 arg0) {
    D_8012B3F6 = 1 << arg0;
}

void Minigame_ResetPlayerSubstate(s32 *arg0) {
    arg0[0] = 0;
    arg0[1] = 0;
    arg0[2] = 1;
    arg0[3] = 1;
}

/* Initializes the minigame session state arg0 (D_801291E0): +0x2183 = 5, +0x2180 = 0, +0x2181 = 1, controller mask
 * +0x2182 = player 1, +0x2184 = 0, then resets the record at +0x2188 (Minigame_ResetRecord) and the player substate at
 * +0x21F8. Game_State10_MiniGames calls it once on entry (jal at 0x800728BC). */
void Minigame_InitSessionState(u8 *arg0) {
    arg0[0x2183] = 5;
    arg0[0x2180] = 0;
    arg0[0x2181] = 1;
    // FAKE: s8 store to a byte Minigame_MapControllerButtons reads as u8 bit flags;
    // diff score 130 without it.
    *(s8 *)(arg0 + 0x2182) = 1;
    *(s32 *)(arg0 + 0x2184) = 0;
    Minigame_ResetRecord((unk_func_800720A8 *)(arg0 + 0x2188));
    Minigame_ResetPlayerSubstate((s32 *)(arg0 + 0x21F8));
}

void Minigame_SetModeDefaults(u8 *arg0) {
    *(s16 *)(arg0 + 0) = 4;
    arg0[0xE] = 1;
}

void Minigame_MapControllerButtons(u8 *arg0, u8 *arg1) {
    arg1[0xE] = 0;
    if (arg0[0x2182] & 1) arg1[0xE] |= 1;
    if (arg0[0x2182] & 2) arg1[0xE] |= 2;
    if (arg0[0x2182] & 4) arg1[0xE] |= 4;
    if (arg0[0x2182] & 8) arg1[0xE] |= 8;
}


// PORT: the player's "selected" flag (word bit 15 of the record's halfword at +0x16, a big-endian read on the N64): the
// flags byte on the host. The halfword reads here took bit 7 of the next byte instead, so no tied player ever counted as
// selected and the tiebreak quiz was set up without its participants.
#define SESSION_PLAYER_SELECTED(session, i) ((MG_SESSION_PLAYER((session), (i))->flags & MG_PLAYER_SELECTED) != 0)
/*
 * Writes s16 8 to arg1 and a code byte to arg1[2]. The code is 2 when the u16 values at arg0 + 0x21A6, 0x21BE, 0x21D6 and
 * 0x21EE all have bit 15 set; otherwise it depends on the mode byte at arg0 + 0x2181 (0 -> 1, 1 -> 2, further cases in the switch).
 * Called by func_800723FC (same file).
 * pj64 (Dec 20 hunt on a382167): hit on a Mini-Game Champion sudden-death tie-breaker quiz, called from func_800723FC+0xBC.
 */
void Minigame_SetupTiebreakerQuizConfig(u8 *arg0, u8 *arg1, s32 arg2) {
    s32 mode;
    s32 i;

    *(s16 *)(arg1 + 0) = 8;
    if (SESSION_PLAYER_SELECTED(arg0, 0) && SESSION_PLAYER_SELECTED(arg0, 1) && SESSION_PLAYER_SELECTED(arg0, 2) &&
        SESSION_PLAYER_SELECTED(arg0, 3)) {
        arg1[2] = 2;
    } else {
        mode = *(s8 *)(arg0 + US_JP(0x2181, 0x2019));
        switch (mode) {
            case 0:
                arg1[2] = 1;
                break;
            case 1:
                arg1[2] = 2;
                break;
            case 2:
            case 3:
                arg1[2] = 3;
                break;
        }
    }
    arg1[0xE] = 0;
    i = 0;
    do {
        mode = 1 << (i + 4);
        if (SESSION_PLAYER_SELECTED(arg0, i) || arg2 == 0) {
            if (arg0[0x2182] & (1 << i)) {
                arg1[0xE] |= 1 << i;
            } else {
                arg1[0xE] |= mode;
            }
        }
        if (SESSION_PLAYER_SELECTED(arg0, i + 1) || arg2 == 0) {
            if (arg0[0x2182] & (1 << (i + 1))) {
                arg1[0xE] |= 1 << (i + 1);
            } else {
                arg1[0xE] |= 1 << (i + 5);
            }
        }
        i += 2;
    } while (i != 4);
    arg1[0x14] = *(s8 *)(arg0 + US_JP(0x2183, 0x201B));
}

extern u8 Fragment64_IncrementMatchingCounters;
void Minigame_UpdatePlayerCounters(void) {
    ((void (*)(void *, s8))(void *)Util_ConvertAddrToVirtAddr((uintptr_t)&Fragment64_IncrementMatchingCounters))(&D_801291E0, D_801291E0.unk_2183);
}

struct unk_D_8012B3E8;
// The unk_D_8012B3E8 typedef later in this file completes this tag; the code
// before it uses only D_8012B3E8's address.
extern struct unk_D_8012B3E8 D_8012B3E8;
// PORT: D_8012B368 is D_801291E0.unk_2188
extern void Minigame_SetupTiebreakerQuizConfig(u8 *, u8 *, s32);
extern void Fragment_Load(s32, u8 *, u8 *);
// PORT: Fragment_LoadAndCall is declared in port_types.h


// PORT: rewritten on the session's fields (D_8012B364 / D_8012B386.. were raw words and halfwords of it; the u16
// reads of the player flags tested the wrong byte on a little-endian host). Same logic as retail.
#define SESSION_SELECTED(i) ((D_801291E0.unk_2188.unk_08[(i)].unk_16.unk_00 & 0x80) != 0)
// pj64 (Dec 20 hunt on a382167): hit in scene "mg pichu power plant", called from Game_State10_MiniGames+0x430.
void func_800723FC(s32 arg0, s32 *arg1) {
    s32 *p364 = &D_801291E0.unk_2184;
    u8 *out = (u8 *)&D_8012B3E8;
    s32 i;

    if (D_801291E0.unk_2180 == 4) {
        *arg1 = 0xFF;
        return;
    }
    switch (*p364) {
        case 1:
            if (arg0 == 1) {
                *p364 = 0;
            }
            break;
        case 2:
            if (arg0 == 2) {
                arg0 = SESSION_SELECTED(0) + SESSION_SELECTED(1) + SESSION_SELECTED(2) + SESSION_SELECTED(3);
                if (arg0 != 1) {
                    Minigame_SetupTiebreakerQuizConfig((u8 *)&D_801291E0, out, arg0);
                    Fragment_Load(((((u32) D_8AC00000) & 0x0FF00000) >> 20) - 0x10, fragment43_ROM_START, fragment44_ROM_START);
                    Fragment_LoadAndCall(((((u32) D_8AB00000) & 0x0FF00000) >> 20) - 0x10, fragment45_ROM_START, fragment46_ROM_START, 0, (uintptr_t)out);
                    // the winner (out[0xF]) gets the selected flag, the others lose it
                    for (i = 0; i < 4; i++) {
                        if (out[0xF] == i) {
                            D_801291E0.unk_2188.unk_08[i].unk_16.unk_00 |= 0x80;
                        } else {
                            D_801291E0.unk_2188.unk_08[i].unk_16.unk_00 &= 0x7F;
                        }
                    }
                }
                Minigame_UpdatePlayerCounters();
            } else {
                *p364 = 0;
            }
    }
    if (*p364 == 0) {
        Minigame_ResetRecord(&D_801291E0.unk_2188);
    }
    *arg1 = -1;
}

/* mkdraft:Minigame_SetupQuizConfig begin */

extern unk_D_8012B3E8 D_8012B3E8;


/* Fills D_8012B3E8 before the Pokemon Quiz (fragment 45) runs: mode 4 with the level byte from +0x21F8[3] when the
 * session mode +0x2184 is 4, else mode 6 with +0x21F8[2]; level values 0/1/2-3 become 1/2/3. Copies the controller mask
 * except in session modes 3 and 5. Game_State10_MiniGames calls it just before it loads and runs fragment 45. */
void Minigame_SetupQuizConfig(u8 *arg0) {
    s32 var_v0;
    u32 temp_v0;

    temp_v0 = *(u32 *)(arg0 + 0x2184);
    if (temp_v0 == 3U) {
        goto block_3;
    }
    if (temp_v0 == 4U) {
        goto block_4;
    }
    if (temp_v0 == 5U) {
        goto block_3;
    }
    goto block_default;
block_3:
    D_8012B3E8.unk_00 = 6;
    var_v0 = *(s32 *)(arg0 + 0x2200);
    goto block_6;
block_4:
    D_8012B3E8.unk_00 = 4;
    var_v0 = *(s32 *)(arg0 + 0x2204);
    Minigame_MapControllerButtons(arg0, (u8 *)&D_8012B3E8);
    goto block_6;
block_default:
    D_8012B3E8.unk_00 = 6;
    var_v0 = *(s32 *)(arg0 + 0x2200);
    Minigame_MapControllerButtons(arg0, (u8 *)&D_8012B3E8);
block_6:
    switch (var_v0) {
    case 0:
        D_8012B3E8.unk_02 = 1;
        break;
    case 1:
        D_8012B3E8.unk_02 = 2;
        break;
    case 2:
    case 3:
        D_8012B3E8.unk_02 = 3;
        break;
    }
}
/* mkdraft:Minigame_SetupQuizConfig end */

// Isolated `jr ra; nop` at 0x80072738 with no symbol_addrs entry. It restores neither
// sp nor ra, so it cannot be an epilogue of Minigame_SetupQuizConfig's 0x20-byte frame; IDO emits
// exactly this pair for an empty void function, and the next function
// (Minigame_ProcessInput) starts at 0x80072740.
//@asm/us/nonmatchings/72C30/Minigame_SetupQuizConfig.s
/*
 * Empty placeholder (padding) function. No caller found in code or data statically.
 */
void func_80072738_padding(void) {}

// PORT: Util_ConvertAddrToVirtAddr is declared in memmap.h; its result is called as s32 (*)(s32 *)
extern u8 func_87F0EE0C;
void Minigame_ProcessInput(u8 *arg0) {
    ((s32 (*)(s32 *))Util_ConvertAddrToVirtAddr((uintptr_t)&func_87F0EE0C))(&D_801291E0);
}

extern u8 func_87F0F390;
void Minigame_ResetControllerPoll(u8 *arg0) {
    ((s32 (*)(s32 *))Util_ConvertAddrToVirtAddr((uintptr_t)&func_87F0F390))((s32 *)arg0);
}

extern u8 func_87F0F3E4;
void Minigame_ResetRoundPlayers(u8 *arg0) {
    ((s32 (*)(s32 *))Util_ConvertAddrToVirtAddr((uintptr_t)&func_87F0F3E4))((s32 *)arg0);
}

#define SEG(x) (((((u32)(x)) & 0x0FF00000) >> 20) - 0x10)
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Audio_FadeOutAllForStage(s32);
static const s16 D_800A5B00[] = { 1, 0, 3, 4, 6, 2, 5, 8, 10, 7, 9, 11 };
extern u8 D_87F00000[];
extern u8 D_81000000[];
extern u8 fragment4_ROM_START[];
extern u8 fragment26_ROM_START[];
extern u8 fragment27_ROM_START[];
#define G ((u8 *)&D_801291E0)

MinigameSession D_801291E0; // PORT: C-owned at host size (72C30.h)
extern int Port_BootSceneMinigame(int selectState); // PORT: src/port/boot_scene.cpp

/* Game state 10 (and the attract demo with `arg0` 1): loads the mini-game
 * libraries and runs the Mini-Game Park in its own 'mini' pool state. */
void Game_State10_MiniGames(s32 arg0) {
    s32 state;
    main_pool_push_state(0x6D696E69);
    Fragment_Load(SEG(D_81A00000), fragment3_ROM_START, fragment3_ROM_END);
    Fragment_Load(SEG(D_87F00000), fragment64_ROM_START, fragment64_ROM_END);
    Fragment_Load(SEG(D_81000000), fragment26_ROM_START, fragment26_ROM_END);
    Fragment_Load(SEG(D_81900000), fragment2_ROM_START, fragment2_ROM_END);
    Minigame_InitSessionState(G);
    Minigame_ProcessInput(G);
    Minigame_SetModeDefaults((u8 *)&D_8012B3E8);
    switch (arg0) {
        case 0:
            state = Port_BootSceneMinigame(-1); // PORT: PORT_BOOT_SCENE=minigame:<id> starts in that game instead of the select screen
            break;
        case 1:
            D_8009F870++;
            if (D_8009F870 >= 12) {
                D_8009F870 = 0;
            }
            state = D_800A5B00[D_8009F870];
            // s8 store: the stored 1 shares the register of the switch compare
            *(s8 *)(G + 0x2181) = 1;
            G[0x2180] = 4;
            G[0x2182] = 0xF;
            Minigame_ProcessPlayerEvents(G, G[0x2182], 0);
            break;
    }
    Minigame_UpdateControllerState(G, G[0x2182]);
    Minigame_ResetControllerPoll(G);
    // a goto loop (not do/while) gives G s2 and &state s3
loop:
    main_pool_push_state(0x7A6D676D);
    switch (state) {
    case 0xFE:
        Minigame_SetupQuizConfig(G);
        Fragment_Load(SEG(D_8AC00000), fragment43_ROM_START, fragment43_ROM_END);
        Fragment_LoadAndCall(SEG(D_8AB00000), fragment45_ROM_START, fragment45_ROM_END, 0, (uintptr_t)&D_8012B3E8);
        if (D_8012B3F8 != 0) {
            *(s32 *)(G + 0x2184) = 6;
        }
        state = -1;
        break;
    case -1:
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        Fragment_Load(SEG(D_87D00000), fragment65_ROM_START, fragment65_ROM_END);
        state = Fragment_LoadAndCall(SEG(D_87E00000), fragment63_ROM_START, fragment63_ROM_END, 0, (uintptr_t)G);
        break;
    case 1:
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86000000), fragment47_ROM_START, fragment47_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 2:
        Minigame_UpdateControllerState(G, G[0x2182]);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86500000), fragment53_ROM_START, fragment53_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 5:
        Minigame_UpdateControllerState(G, G[0x2182]);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86600000), fragment54_ROM_START, fragment54_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 8:
        Minigame_UpdateControllerState(G, G[0x2182]);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86700000), fragment55_ROM_START, fragment55_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 10:
        func_800723FC(Fragment_LoadAndCall(SEG(D_86800000), fragment56_ROM_START, fragment56_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 0:
        Fragment_Load(SEG(D_87D00000), fragment65_ROM_START, fragment65_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86100000), fragment49_ROM_START, fragment49_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 3:
        Fragment_Load(SEG(D_87D00000), fragment65_ROM_START, fragment65_ROM_END);
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        Minigame_UpdateControllerState(G, G[0x2182]);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86200000), fragment50_ROM_START, fragment50_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 4:
        Fragment_Load(SEG(D_87D00000), fragment65_ROM_START, fragment65_ROM_END);
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86300000), fragment51_ROM_START, fragment51_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 6:
        Fragment_Load(SEG(D_87D00000), fragment65_ROM_START, fragment65_ROM_END);
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86400000), fragment52_ROM_START, fragment52_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 7:
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        Minigame_UpdateControllerState(G, G[0x2182]);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86900000), fragment59_ROM_START, fragment59_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 9:
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86A00000), fragment60_ROM_START, fragment60_ROM_END, 0, (uintptr_t)G), &state);
        break;
    case 11:
        Fragment_Load(SEG(D_87C00000), fragment48_ROM_START, fragment48_ROM_END);
        func_800723FC(Fragment_LoadAndCall(SEG(D_86B00000), fragment61_ROM_START, fragment61_ROM_END, 0, (uintptr_t)G), &state);
        break;

    }
    main_pool_pop_state(0x7A6D676D);
    if (state != 0xFF) goto loop;
    Minigame_ResetRoundPlayers(G);
    Audio_FadeOutAllForStage(2);
    main_pool_pop_state(0x6D696E69);
}

