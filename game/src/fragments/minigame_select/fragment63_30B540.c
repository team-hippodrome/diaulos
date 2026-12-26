#include "global.h"
#include "fragment63.h"
#include "517E0.h"
#include "dp_intro.h"
#include "35D40.h"
#include "3280.h"
#include "8470.h"
#include "controller.h"
#include "229E0.h"
#include "fragments/minigame_shared_library/fragment64.h"

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)




// PORT: ListSlots_UpdateAlternatingAnimations is declared in fragment63.h
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);
extern void func_87E0168C(s32, s32, s32);


extern void Save_CommitTypedRecord(s32, s32);
extern void Save_FlushBank(s32);
extern void Save_EnsureBankLoaded(s32);
void func_87E07BD0(void) {
    u16 sp18[4];

    Save_EnsureBankLoaded(3);
    func_8005493C(&sp18[0]);
    sp18[0] |= 4;
    func_80054974(&sp18[0]);
    Save_CommitTypedRecord(0x14, 0);
    Save_FlushBank(3);
}

// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern void Save_EnsureBankLoaded(s32);
extern void Save_CommitTypedRecord(s32, s32);
extern void Save_FlushBank(s32);
#ifndef VERSION_JP
void func_87E07C20(s32 arg0) {
    u16 sp18[4];

    main_pool_push_state(0x4D475346);
    Save_EnsureBankLoaded(3);
    func_8005493C(&sp18[0]);
    sp18[0] |= arg0;
    func_80054974(&sp18[0]);
    Save_CommitTypedRecord(0x14, 0);
    Save_FlushBank(3);
    main_pool_pop_state(0x4D475346);
}
#endif

#ifndef VERSION_JP
void func_87E07C90(void) {
    func_87E07C20(2);
}
#endif

#ifndef VERSION_JP
void func_87E07CB0(void) {
    func_87E07C20(1);
}
#endif

/* mkdraft:func_87E07CD0 begin */
extern void func_800279C4(s32);



#ifndef VERSION_JP
void func_87E07CD0(void) {
    u32 value;
    u32 var_v1;
    s32 *p;
    s32 *q;
    p = &D_87E1A1F8;
    q = &D_87E1A1FC;
    if (Game_GetLanguageMode() != 0) {
        value = *(u16 *)((u8 *)D_80087200 + 8);
        if (value != 0) {
            var_v1 = value;
            if (value == D_87E1A180[*p]) {
                ++*p;
                if (*p == 0x1E) {
                    Audio_PlayDefaultSound(0xCF0C);
                    func_87E07CB0();
                    var_v1 = *(u16 *)((u8 *)D_80087200 + 8);
                    *p = 0;
                }
            } else {
                *p = 0;
            }
            if (var_v1 == D_87E1A1BC[*q]) {
                ++*q;
                if (*q == 0x1E) {
                    Audio_PlayDefaultSound(0xCF0C);
                    func_87E07C90();
                    *q = 0;
                }
            } else {
                *q = 0;
            }
        }
    }
}
#endif
/* mkdraft:func_87E07CD0 end */

// The main menu: play, results and podium (MinigameSelectMain, fragment63.h).
// PORT: typed with host structs (were N64 offsets); the N64 offsets are given in fragment63.h. The session record
// keeps its N64 layout; its player records (MinigamePlayerRecord) are read through their flags byte, never as
// big-endian bitfields or halfwords.
#define SESSION_S32(session, offset) (*(s32 *)((u8 *)(session) + (offset)))
#define SESSION_S8(session, offset) (*(s8 *)((u8 *)(session) + (offset)))
#define PLAYER(session, i) ((MinigamePlayerRecord *)MG_SESSION_PLAYER((u8 *)(session), (i)))
#define PLAYER_PAK(session, i) ((unk_func_87F0F2B8 *)((u8 *)(session) + (i) * 0x6C0)) // a player's Game Boy data

extern void func_87F0F1C0(void *arg0, s32 arg1); // PORT: as defined in fragment64_3312D0.c
extern void func_87F0F3E4(void *arg0);
extern void func_87F0F390(void *arg0);
extern s32 func_8005DED8(s32);
extern s32 GbSave_GetCoins(s32);
extern void GbSave_SetCoins(s32, s32);
extern s32 GbSave_GetPortAvailability(s32);
extern u8 func_8005D92C(s32);
extern void Audio_PlaySoundWithDuration(u16, u8);
extern void func_87E10E64(s32);
extern void func_87E10EA8(s32);
extern void func_87E10F2C(s32);
extern void func_87E0168C(s32, s32, s32);
extern s32 func_87E0B0EC(MinigameCountPicker *arg0); // PORT: as defined in fragment63_30E370.c
extern void func_87E179F4(MinigameDice *arg0, u8 *session);
extern s32 func_87E17B34(MinigameDice *arg0);
extern void func_87E17D40(MinigameDice *arg0);
extern void func_87E17DAC(MinigameDice *arg0, s32 arg1);
extern s32 func_87E17EA8(MinigameDice *arg0);
extern s32 func_87E17EB8(MinigameDice *arg0);
extern s32 func_87E17EC8(MinigameDice *arg0);
u8 StageContext_GetFadeMode(void);

// The first selected player, or -1.
s32 func_87E07DD0(u8 *arg0) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (PLAYER(arg0, i)->flags & MG_PLAYER_SELECTED) {
            return i;
        }
    }
    return -1;
}

s32 func_87E07E08(u8 *arg0) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        count += (PLAYER(arg0, i)->flags & MG_PLAYER_SELECTED) != 0;
    }
    return count;
}

// The first selected player whose score (plus the round's points, unless already tested) reaches the target.
s32 func_87E07E38(u8 *arg0) {
    s32 found = 0;
    s32 i;

    for (i = 0; i != 4; i++) {
        if (PLAYER(arg0, i)->flags & MG_PLAYER_SELECTED) {
            switch (SESSION_S8(arg0, 0x218E)) {
            case 1:
            case 2:
                if (!(PLAYER(arg0, i)->flags & MG_PLAYER_TESTED)) {
                    found = 1;
                }
                break;
            case 0:
                found = 1;
                break;
            }
            if (found && PLAYER(arg0, i)->score + SESSION_S8(arg0, 0x218D) >= SESSION_S32(arg0, 0x2188)) {
                return i;
            }
        }
    }
    return -1;
}

// The first player whose score reaches the target, or -1.
s32 func_87E07ED8(u8 *arg0) {
    s32 i;

    for (i = 0; i != 4; i++) {
        if (PLAYER(arg0, i)->score >= SESSION_S32(arg0, 0x2188)) {
            return i;
        }
    }
    return -1;
}

void func_87E07F18(u8 *arg0) {
    s32 player = func_87E07E38(arg0);

    if (player != -1) {
        func_87F0F1C0(arg0, player);
    }
}

// The best score.
s32 func_87E07F4C(u8 *arg0) {
    s32 value = PLAYER(arg0, 0)->score;
    s32 i;

    for (i = 1; i < 4; i++) {
        if (value < PLAYER(arg0, i)->score) {
            value = PLAYER(arg0, i)->score;
        }
    }
    return value;
}

// Marks the leaders (players with the best, nonzero score) as tested.
void func_87E07F98(u8 *arg0) {
    s32 value = func_87E07F4C(arg0);
    s32 i;

    for (i = 0; i < 4; i++) {
        MinigamePlayerRecord *player = PLAYER(arg0, i);

        if (player->score > 0 && value == player->score) {
            player->flags |= MG_PLAYER_TESTED;
        } else {
            player->flags &= ~MG_PLAYER_TESTED;
        }
    }
}

// Returns 1 when a leader is also selected.
s32 func_87E0808C(u8 *arg0) {
    s32 i;

    func_87E07F98(arg0);
    for (i = 0; i < 4; i++) {
        if ((PLAYER(arg0, i)->flags & MG_PLAYER_TESTED) && (PLAYER(arg0, i)->flags & MG_PLAYER_SELECTED)) {
            return 1;
        }
    }
    return 0;
}

// Clears the four player records (arg0 is the session's block at 0x2188; the records start 8 bytes in).
void func_87E080F8(u8 *arg0) {
    MinigamePlayerRecord *entry = (MinigamePlayerRecord *)(arg0 + 8);
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++, entry++) {
        entry->score = 0;
        for (j = 0; j < 18; j++) {
            entry->unk_04[j] = 0;
        }
        entry->flags &= ~(MG_PLAYER_SELECTED | MG_PLAYER_TESTED | MG_PLAYER_FLAG20);
    }
}

void func_87E08168(u8 *arg0) {
    s32 i;

    for (i = 0; i < 4; i++) {
        PLAYER(arg0, i)->flags &= ~MG_PLAYER_FLAG20;
    }
}

// Sets flag 0x20 on each player whose score after this round reaches the target.
void func_87E081A0(u8 *arg0) {
    s32 value;
    s32 i;

    for (i = 0; i < 4; i++) {
        MinigamePlayerRecord *player = PLAYER(arg0, i);

        switch (SESSION_S8(arg0, 0x218E)) {
        case 1:
        case 2:
            if (player->flags & MG_PLAYER_TESTED) {
                value = player->score;
            } else {
                value = SESSION_S8(arg0, 0x218D) + player->score;
            }
            break;
        default:
            value = SESSION_S8(arg0, 0x218D) + player->score;
            break;
        }
        if (value >= SESSION_S32(arg0, 0x2188)) {
            player->flags |= MG_PLAYER_FLAG20;
        } else {
            player->flags &= ~MG_PLAYER_FLAG20;
        }
    }
}

void func_87E082E4(MinigameSelectMain *arg0, s32 arg1) {
    arg0->result = arg1;
    if (arg1 != 1) {
        if ((arg1 == 2) || (arg1 == 3)) {
            func_87E080F8(arg0->session + 0x2188);
            SESSION_S32(arg0->session, 0x21F0) = 0;
            func_87E01628();
            main_pool_pop_state(0x4D47434D);
        }
    } else {
        SESSION_S32(arg0->session, 0x21F0) = 1;
    }
}

// Adds the target score to the Game Boy cartridge's mini-game points of port arg1; returns 1 if it had one.
s32 func_87E0835C(MinigameSelectMain *arg0, s32 arg1) {
    s32 result = 0;
    s32 points;

    if (func_8005DED8(arg1) != 0) {
        result = 1;
        points = GbSave_GetCoins(arg1);
        points += SESSION_S32(arg0->session, 0x2188);
        points &= 0xFFFF;
        if (points >= 10000) {
            points = 9999;
        }
        GbSave_SetCoins(arg1, points);
    }
    return result;
}

// Raises the friendship of the Pokémon that played (rental byte 0x20 of each 0x5C-byte entry); returns 1 if any grew.
s32 func_87E083CC(MinigameSelectMain *arg0, s32 arg1) {
    MinigamePlayerRecord *player = PLAYER(arg0->session, arg1);
    u8 *mon;
    s32 result = 0;
    s32 changed;
    s32 i;

    for (i = 0; i < 18; i++) {
        mon = arg0->session + arg1 * 0x6C0 + 0x30 + i * 0x5C;
        changed = 0;
        if ((player->unk_04[i] > 0) && (*(s8 *)mon != 0)) {
            if (mon[0x20] < 200) {
                if (SESSION_S32(arg0->session, 0x2188) >= 7) {
                    mon[0x20]++;
                    result = 1;
                    changed = 1;
                }
            } else if ((func_87E016D8(arg0->session) == 1) && (SESSION_S8(arg0->session, 0x2181) == 3) &&
                       (SESSION_S32(arg0->session, 0x2188) == 9)) {
                if (mon[0x20] < 0xFF) {
                    mon[0x20]++;
                    result = 1;
                    changed = 1;
                }
            }
        }
        func_87E155E8(&arg0->podium, arg1, i, mon, changed, (player->unk_04[i] - 1) >= 0);
    }
    return result;
}

s32 func_87E08564(s32 arg0) {
    s32 result = 0;

    if (GbSave_GetPortAvailability(arg0) != 1) {
        switch (func_8005D92C(arg0)) {
        case 1: case 2: case 3: case 4:
            break;
        case 5: case 6: case 7:
            result = 1;
            break;
        }
    }
    return result;
}

// Player arg1 won: picks the prize outcome and starts the podium.
void func_87E085CC(MinigameSelectMain *arg0, s32 arg1) {
    u8 *session = arg0->session;
    s32 bit;

    arg0->state = 4;
    func_87E00030();
    bit = 1 << arg1;
    if ((*(u8 *)(session + 0x2182) & bit) && func_87E016D8(session) == 1 && SESSION_S32(session, 0x2188) >= 7 &&
        SESSION_S8(session, 0x2181) == 2) {
        func_87E07BD0();
    }
    if (!(*(u8 *)(session + 0x2182) & bit) || !PLAYER_PAK(session, arg1)->unk_6B8_flag) {
        if (!(*(u8 *)(session + 0x2182) & bit)) {
            arg0->outcome = 5;
        } else {
            arg0->outcome = 4;
            func_87E083CC(arg0, arg1);
        }
    } else if (func_87E08564(arg1)) {
        if (func_87E083CC(arg0, arg1)) {
            arg0->outcome = func_87E0835C(arg0, arg1) ? 0 : 1;
        } else {
            arg0->outcome = func_87E0835C(arg0, arg1) ? 2 : 3;
        }
    } else {
        func_87E083CC(arg0, arg1);
        arg0->outcome = func_87E0835C(arg0, arg1) ? 2 : 3;
    }
    ListSlots_UpdateAlternatingAnimations(&arg0->panels);
    func_87E0C5E4(&arg0->cards);
    func_87E10EA8(36);
    func_87E10F2C(0);
    func_87E11B30(arg1);
    func_87E12BE8(&arg0->icons);
    func_87E15324(&arg0->podium);
    arg0->frames = 0;
    func_87E0168C(3, 140, 20);
}

void func_87E087B0(MinigameSelectMain *arg0) {
    main_pool_push_state(0x434D5456);
    func_87E0ADA8(&arg0->picker, 0, (s32 *)(arg0->session + 0x2188), 9, 5);
    arg0->state = 0;
    func_87E0AC8C(&arg0->picker);
}

void func_87E08810(MinigameSelectMain *arg0) {
    func_87E0AC6C(&arg0->picker);
    func_87E01628();
    main_pool_pop_state(0x434D5456);
}

void func_87E08844(MinigameSelectMain *arg0, s32 arg1) {
    arg0->frames = 0;
    arg0->state = 1;
    arg0->substate = arg1;
    func_87E0C390(&arg0->cards);
    func_87E0DA4C(&arg0->panels);
    if (arg0->substate == 1) {
        func_87E0D8EC(&arg0->panels);
    }
    func_87E127FC(&arg0->icons);
    func_87E10E64(0);
    func_87E10F50(-1);
    func_87E10EA8(-1);
    func_87E10F2C(-1);
    func_87E0168C(3, 0x8C, 0x14);
}

// Back from a game: shows the round's results.
void func_87E088E0(MinigameSelectMain *p) {
    s32 i;

    p->player = func_87E07DD0(p->session);
    if (p->player == -1) {
        p->player = 0;
    }
    func_87E11B30(p->player);
    func_87E07F18(p->session);
    func_87E10E64(0);
    func_87E10EA8(-1);
    func_87E10F2C(-1);
    func_87E00020();

    func_87E0C390(&p->cards);
    func_87E0C454(&p->cards, SESSION_S8(p->session, 0x218C));

    func_87E0DA4C(&p->panels);
    func_87E0D3A0(&p->panels);

    func_87E127FC(&p->icons);

    p->state = 3;

    switch (SESSION_S8(p->session, 0x218E)) {
    case 0:
        p->mode = 4;
        p->nextMode = 3;
        func_87E12830(&p->icons);
        func_87E10EA8(SESSION_S8(p->session, 0x218D) + 0x18);
        func_87E10F2C(2);
        break;
    case 1:
        if (func_87E0808C(p->session)) {
            p->mode = 4;
            p->nextMode = 2;
            func_87E12900(&p->icons);
            func_87E10EA8(0x1F);
            func_87E10F2C(2);
        } else {
            p->mode = 4;
            p->nextMode = 0;
            func_87E129D0(&p->icons);
            func_87E10EA8(SESSION_S8(p->session, 0x218D) + 0x1B);
            func_87E10F2C(2);
        }
        break;
    case 2:
        p->mode = 4;
        p->nextMode = 3;
        if (func_87E0808C(p->session)) {
            p->nextMode = 2;
            func_87E12900(&p->icons);
            func_87E10EA8(0x22);
            func_87E10F2C(2);
        } else {
            for (i = 0; i < 4; i++) {
                if (!(PLAYER(p->session, i)->flags & MG_PLAYER_TESTED)) {
                    PLAYER(p->session, i)->flags |= MG_PLAYER_SELECTED;
                }
            }
            func_87E12830(&p->icons);
            func_87E10EA8(SESSION_S8(p->session, 0x218D) + 0x1F);
            func_87E10F2C(2);
        }
        break;
    }
    func_87E0168C(3, 0xC8, 0x28);
}

void func_87E08B14(MinigameSelectMain *arg0) {
    main_pool_push_state(0x434D4C42);
    func_87E0C628(&arg0->cards, arg0->session);
    func_87E0DAE0(&arg0->panels, arg0->session);
    func_87E12674(&arg0->icons, arg0->session);
    func_87E14FF4(&arg0->podium, arg0->session);
    func_87E179F4(&arg0->dice, arg0->session);
    func_87F0D48C(&arg0->glow, arg0->session, NULL);
}

void func_87E08B90(MinigameSelectMain *arg0) {
    func_87E0BE28(&arg0->cards);
    func_87E0CD84(&arg0->panels);
    func_87E12D28(&arg0->icons);
    func_87E1532C(&arg0->podium);
    func_87E01628();
    main_pool_pop_state(0x434D4C42);
}

void func_87E08BEC(MinigameSelectMain *arg0, u8 *arg1) {
    main_pool_push_state(0x4D47434D);
    arg0->game = 0;
    arg0->session = arg1;
    func_87E07F98(arg1);
    func_87E08168(arg0->session);
    switch (SESSION_S32(arg0->session, 0x21F0)) {
    case 0:
        func_87E080F8(arg0->session + 0x2188);
        *(s16 *)(arg0->session + 0x21F4) = 0;
        func_87E087B0(arg0);
        func_87E07F98(arg0->session);
        break;
    case 1:
        func_87E08B14(arg0);
        func_87E015C0(1);
        if (func_87E07E08(arg0->session) != 0) {
            func_87E088E0(arg0);
            Audio_PlayMusic(77);
            break;
        }
        Audio_PlayMusic(77);
        func_87E08844(arg0, 0);
        func_87E0D41C(&arg0->panels);
        break;
    }
}

// State 0: the target-score picker.
void func_87E08CD8(MinigameSelectMain *arg0) {
    s32 result = func_87E0B0EC(&arg0->picker);

    if (result != 2) {
        func_87E08810(arg0);
        if (result != 0) {
            if (result == 1) {
                func_87E08B14(arg0);
                func_87E08844(arg0, 1);
                func_87E015C0(1);
                Audio_PlayMusic(0x4D);
            }
        } else {
            func_87E082E4(arg0, 2);
            func_87E015C0(0);
        }
    }
}

// Stores the rolled game's rules (the result cards' table row) and lifts the leaders' panels.
void func_87E08D70(MinigameSelectMain *arg0) {
    s8 *state = (s8 *)arg0->session + 0x2188;
    s32 best = func_87E07F4C(arg0->session);
    s8 *entry = (s8 *)&arg0->cards.table[arg0->game * 3];
    s32 i;

    state[4] = arg0->game;
    state[5] = entry[0];
    state[6] = entry[1];
    state[7] = entry[2];
    for (i = 0; i < 4; i++) {
        if (best != PLAYER(arg0->session, i)->score) {
            func_87E0CDDC(&arg0->panels, i, state[5]);
        } else if (state[6] == 1) {
            func_87E0CE60(&arg0->panels, i, state[5]);
        } else if (state[6] != 2) {
            func_87E0CDDC(&arg0->panels, i, state[5]);
        }
    }
}

// Returns 1 when a human port presses A, or a computer port's wait passes the threshold.
s32 func_87E08E8C(MinigameSelectMain *state, s32 port, u32 threshold) {
    s32 result = 0;

    if (*(u8 *)(state->session + 0x2182) & (1 << port)) {
        if (D_800CE060[port].buttonsPressed & A_BUTTON) { // PORT: indexed (was port * 40 + 8: the N64 size)
            result = 1;
        }
    } else if (threshold < state->frames) {
        result = 1;
    }
    return result;
}

static s32 func_87E08EF0_Round(f32 scale) {
    if (((f32)Display_GetRefreshRate() * scale) >= 0.0f) {
        return (s32)(((f32)Display_GetRefreshRate() * scale) + 0.5f);
    }
    return (s32)(((f32)Display_GetRefreshRate() * scale) - 0.5f);
}

// State 1: the round's intro, the die, then the rules.
void func_87E08EF0(MinigameSelectMain *arg0) {
    s32 mode;
    s32 selected;
    u16 pressed;
    s32 row;

    pressed = func_87F0E610(func_87E016C8(), -1);
    mode = func_87E0C664(&arg0->cards);
    selected = ListSlots_UpdateState(&arg0->panels);
    func_87E17B34(&arg0->dice);
    if (mode != 0) {
        return;
    }
    switch (arg0->substate) {
    case 0:
        if (arg0->frames >= 31) {
            if (pressed & 0x8000) {
                Audio_PlayDefaultSound(0xCF02);
                func_87E0D8EC(&arg0->panels);
                arg0->substate = 1;
            }
        } else {
            func_87E10EA8(0x2A);
            func_87E10F2C(0);
        }
        break;
    case 1:
        if (selected == 0) {
            arg0->substate = 2;
            arg0->controller = &D_800CE060[arg0->panels.selected]; // PORT: a pointer (was stored as s32)
            func_87E0C3F8(&arg0->cards);
            func_87E0D500(&arg0->panels);
            arg0->frames = 0;
            func_87E10F50(-1);
            func_87E10EA8(-1);
            func_87E10F2C(-1);
            func_87E0168C(3, 0x8C, 0x14);
        } else {
            func_87E10EA8(0xA);
            func_87E10F2C(0);
            func_87E11B30(arg0->panels.selected);
        }
        break;
    case 2:
        func_87E10EA8(arg0->cards.messageId);
        func_87E10F2C(0);
        if (arg0->frames >= 16) {
            if (func_87E08E8C(arg0, arg0->panels.selected, func_87E08EF0_Round(1.0f)) != 0) {
                arg0->substate = 3;
                arg0->frames = 0;
                func_87E10F50(-1);
                func_87E10EA8(-1);
                func_87E10F2C(-1);
                Audio_PlayDefaultSound(0xCF02);
            }
            if (arg0->substate == 3) {
                func_87E17DAC(&arg0->dice, arg0->panels.selected);
                func_87E00020();
            } else {
                func_87E10F50(0);
            }
        }
        break;
    case 3:
        if (func_87E17EC8(&arg0->dice) == 1) {
            if (arg0->frames == 10) {
                func_87E10F50(0);
            }
        } else {
            func_87E10F50(-1);
        }
        func_87E17EB8(&arg0->dice);
        if (func_87E17EA8(&arg0->dice) != 0) {
            arg0->substate = 4;
            arg0->frames = 0;
            arg0->game = arg0->dice.result;
            func_87E0C590(&arg0->cards, arg0->dice.result);
            func_87E08D70(arg0);
            func_87E081A0(arg0->session);
            switch (SESSION_S8(arg0->session, 0x218E)) {
            case 0:
                func_87E10EA8(SESSION_S8(arg0->session, 0x218D) + 0x10);
                break;
            case 1:
                func_87E10EA8(SESSION_S8(arg0->session, 0x218D) + 0x13);
                break;
            case 2:
                func_87E10EA8(SESSION_S8(arg0->session, 0x218D) + 0x16);
                break;
            }
            func_87E10F2C(2);
            func_87E0168C(1, 0x8C, 0x14);
        }
        break;
    case 4:
        if (arg0->frames >= 21) {
            arg0->substate = 5;
            WidgetTree_RunMessagePanelSilent_fragment63(&arg0->cards, arg0->game);
            func_87E0D41C(&arg0->panels);
        }
        break;
    case 5:
        if (selected == 0) {
            func_87E0D43C(&arg0->panels);
            for (row = 0; row < 4; row++) {
                if (PLAYER(arg0->session, row)->flags & MG_PLAYER_FLAG20) {
                    func_87E12AA0(&arg0->icons, row, func_87E0F144(&arg0->panels, row));
                }
            }
            arg0->substate = 6;
            arg0->frames = 0;
            func_87E0168C(3, 0x8C, 0xA);
        }
        break;
    case 6:
        if ((selected == 0) && (arg0->frames >= 46)) {
            func_87E10F50(0);
            if (func_87E08E8C(arg0, arg0->panels.selected, func_87E08EF0_Round(1.0f)) != 0) {
                func_87E0C608(&arg0->cards, arg0->game);
                func_87E0D73C(&arg0->panels);
                func_87E12CB8(&arg0->icons);
                func_87E12B34(&arg0->icons);
                arg0->substate = 7;
                func_87E10F50(-1);
                func_87E10EA8(-1);
                func_87E10F2C(-1);
                Audio_PlayDefaultSound(0xCF02);
                func_87E0168C(3, 0x8C, 0xA);
            }
        }
        break;
    case 7:
        func_87E08B90(arg0);
        arg0->state = 2;
        func_87E06D8C(&arg0->gameMenu, arg0->session);
        func_87E07AC4(&arg0->gameMenu, arg0->panels.selected);
        func_87E00030();
        break;
    }
}

// State 2: the twelve-game picker.
void func_87E094C0(MinigameSelectMain *arg0) {
    s32 result = func_87E078DC(&arg0->gameMenu);

    if (result == 0) {
        arg0->state = 9;
    }
}

// After the results: a winner goes to the podium, otherwise wait for A and play on.
void func_87E09514(MinigameSelectMain *arg0) {
    s32 winner = func_87E07ED8(arg0->session);
    s32 player = arg0->player;

    if (winner != -1) {
        func_87E085CC(arg0, winner);
        return;
    }
    if (func_87E08E8C(arg0, player, func_87E08EF0_Round(0.5f)) != 0) {
        func_87E0C4B4(&arg0->cards);
        func_87E10F50(-1);
        func_87E10EA8(-1);
        func_87E10F2C(-1);
        arg0->mode = 5;
        Audio_PlayDefaultSound(0xCF02);
        return;
    }
    func_87E11B30(player);
    func_87E10F50(0);
}

// State 3: the results of a round.
void func_87E09654(MinigameSelectMain *arg0) {
    s32 player = arg0->player;
    s32 mode = func_87E0C664(&arg0->cards);
    s32 moving = ListSlots_UpdateState(&arg0->panels);
    s32 next;

    if (mode != 0) {
        arg0->frames = 0;
        func_87E07F98(arg0->session);
        return;
    }
    switch (arg0->mode) {
    case 4:
        if (((u32)(func_87E08EF0_Round(0.16666667f) + func_87E08EF0_Round(0.33333334f)) < arg0->frames &&
             func_87E08E8C(arg0, player, func_87E08EF0_Round(1.65f)) != 0) ||
            ((u32)func_87E08EF0_Round(1.0f) < arg0->frames)) {
            arg0->frames = 0;
            func_87E12C1C(&arg0->icons);
            func_87E12C84(&arg0->icons);
            func_87E12C50(&arg0->icons);
            next = arg0->nextMode;
            arg0->mode = next;
            if (next == 2) {
                if (*(u8 *)(arg0->session + 0x21F6) < 0xFF) {
                    *(u8 *)(arg0->session + 0x21F6) += 1;
                }
            } else {
                *(u8 *)(arg0->session + 0x21F6) = 0;
            }
            if (next != 0) {
                if (next != 2) {
                    if (next == 3) {
                        arg0->mode = 3;
                        func_87E0D3C0(&arg0->panels);
                    }
                } else {
                    func_87E0D3F4(&arg0->panels);
                }
            } else if (func_87E0D7D8(&arg0->panels) != 0) {
                func_87E10EA8(0x23);
                func_87E10F2C(2);
            } else {
                func_87E0D75C(&arg0->panels);
                arg0->mode = 1;
            }
            func_87E0168C(3, 0xC8, 0x14);
        }
        break;
    case 0:
        if (moving == 0) {
            func_87E0D75C(&arg0->panels);
            arg0->mode = 1;
        }
        break;
    case 2:
        if (func_87E08E8C(arg0, player, func_87E08EF0_Round(0.5f)) != 0) {
            func_87E0C4B4(&arg0->cards);
            func_87E10EA8(-1);
            func_87E10F2C(-1);
            arg0->mode = 5;
            Audio_PlayDefaultSound(0xCF02);
        } else {
            func_87E11B30(player);
            func_87E10F50(0);
        }
        break;
    case 1:
    case 3:
        if (moving == 0) {
            func_87E09514(arg0);
        } else {
            arg0->frames = 0;
        }
        break;
    case 5:
        if (moving == 0) {
            func_87E08844(arg0, 1);
            func_87E07F98(arg0->session);
        }
        break;
    }
    func_87E07F98(arg0->session);
}

s32 func_87E09BDC(MinigameSelectMain *arg0, s32 arg1) {
    s32 player = func_87E07ED8(arg0->session);

    if (player == -1) {
        player = 0;
    }
    return func_87E08E8C(arg0, player, arg1);
}

// State 4: the podium comes in.
void func_87E09C20(MinigameSelectMain *arg0) {
    s32 cards;
    s32 moving;

    func_87E14F98(&arg0->podium);
    cards = func_87E0C664(&arg0->cards);
    moving = ListSlots_UpdateState(&arg0->panels);
    if ((cards == 0) && (moving == 0)) {
        if (arg0->frames == 1) {
            Audio_PlayMusic(0x39);
            Audio_PlaySoundWithDuration(0xCA0F, 0x24);
        }
        if ((u32)func_87E08EF0_Round(1.4333333f) == arg0->frames) {
            func_87E15478(&arg0->podium);
            func_87E0168C(3, 0xFA, 0x1E);
        }
        if ((u32)func_87E08EF0_Round(2.8f) < arg0->frames) {
            arg0->frames = 0;
            if (arg0->outcome != 5) {
                func_87E127FC(&arg0->icons);
                func_87E0D6BC(&arg0->panels);
                arg0->state = 5;
                func_87E015C0(2);
            } else {
                arg0->state = 7;
                func_87E154E4(&arg0->podium);
            }
            func_87E10F50(-1);
            switch (arg0->outcome) {
            case 0:
                func_87E10EA8(0x25);
                func_87E10F2C(0);
                break;
            case 1:
                func_87E10EA8(0x26);
                func_87E10F2C(0);
                break;
            case 2:
                func_87E10EA8(0x27);
                func_87E10F2C(0);
                break;
            case 3:
                func_87E10EA8(0x28);
                func_87E10F2C(0);
                break;
            case 5:
                func_87E10EA8(0x29);
                func_87E10F2C(0);
                break;
            }
            Audio_PlayDefaultSound(0xCF02);
            Audio_PlayMusic(0x4F);
        }
    } else {
        arg0->frames = 0;
    }
}

// State 5: the prize message.
void func_87E09F20(MinigameSelectMain *arg0) {
    s32 param;
    s32 cards;

    if (arg0->frames == 120) {
        Audio_PlayMusic(80);
    }
    if (arg0->frames == 20) {
        switch (arg0->outcome) {
        default:
            param = SESSION_S32(arg0->session, 0x2188);
            break;
        case 1: case 3: case 4:
            param = 0;
            break;
        }
        func_87E15504(&arg0->podium, param);
    }
    if (arg0->frames >= 21) {
        func_87E14F98(&arg0->podium);
        cards = func_87E0C664(&arg0->cards);
        param = ListSlots_UpdateState(&arg0->panels);
        if (cards == 0 && param == 0 && arg0->frames >= 121) {
            func_87E10F50(0);
            if (func_87E09BDC(arg0, func_87E08EF0_Round(0.5f) * 2 + func_87E08EF0_Round(2.0f))) {
                arg0->frames = 0;
                func_87E10F50(-1);
                if (arg0->outcome != 3 && arg0->outcome != 4) {
                    arg0->state = 6;
                    func_87E155DC(&arg0->podium);
                    func_87E10EA8(-1);
                    func_87E10F2C(-1);
                } else {
                    arg0->state = 7;
                    func_87E10EA8(41);
                    func_87E10F2C(0);
                }
                Audio_PlayDefaultSound(0xCF02);
            }
        }
#ifndef VERSION_JP
        func_87E07CD0();
#endif
    }
}

// State 6: the prize goes to the Game Boy cartridge.
void func_87E0A1B8(MinigameSelectMain *arg0) {
    s32 winner = func_87E07ED8(arg0->session);
    s32 done = 1;

    func_87E14F98(&arg0->podium);
    if (arg0->frames == 0x1E) {
        func_87F0F3E4(arg0->session);
        if (PLAYER_PAK(arg0->session, winner)->unk_6B8_flag) {
            func_87E10EA8(0x30);
            func_87E10F2C(0);
        }
    }
    if (arg0->frames >= 0x1F) {
        arg0->frames = 0x1E;
        if (func_87E15698(&arg0->podium) == 5) {
            if ((winner >= 0) && (winner < 4)) {
                done = func_87F0F2B8((unk_func_87F0F2B8 *)arg0->session, winner);
            }
            if (done != 0) {
                arg0->frames = 0;
                arg0->state = 7;
                func_87E10F50(0);
                func_87E10EA8(0x29);
                func_87E10F2C(0);
                func_87F0F390(arg0->session);
            }
        }
    }
}

// State 7: wait for A, then fade out.
void func_87E0A2D4(MinigameSelectMain *arg0) {
    s32 result;
    s32 winner;

    func_87E14F98(&arg0->podium);
    func_87E0C664(&arg0->cards);
    ListSlots_UpdateState(&arg0->panels);
    if (arg0->outcome == 5) {
        if ((u32)func_87E08EF0_Round(2.0f) == arg0->frames) {
            Audio_PlayMusic(80);
        }
    }
    if ((u32)func_87E08EF0_Round(0.5f) < arg0->frames) {
        winner = func_87E07ED8(arg0->session);
        //!bug: func_87E07ED8 can return -1; the shift count is not checked.
        // PORT: a shift by -1 is undefined on the host; the N64 shifts by 31 (the low five bits).
        if (*(u8 *)(arg0->session + 0x2182) & (1 << (winner & 31))) {
            result = func_87E09BDC(arg0, func_87E08EF0_Round(2.5f));
        } else {
            result = func_87F0E610(func_87E016C8(), -1) & 0x8000;
        }
        if (result != 0) {
            arg0->state = 8;
            Audio_PlayDefaultSound(0xCF02);
            Audio_PlayMusic(72);
            func_87E10F50(-1);
            func_87E10EA8(-1);
            func_87E10F2C(-1);
            StageFade_StartFromTransparent(15);
        } else {
            func_87E10F50(0);
        }
    }
}

void func_87E0A5BC(MinigameSelectMain *arg0) {
    if (StageContext_GetFadeMode() == 1) {
        if (arg0->frames >= 6U) {
            func_87E08B90(arg0);
            func_87E082E4(arg0, 3);
            StageFade_StartFromOpaque(0xF);
        }
    } else {
        arg0->frames = 0;
    }
}

s32 func_87E0A620(MinigameSelectMain *arg0) {
    arg0->result = 0;
    arg0->frames++;
    func_87E126B4(&arg0->icons);
    func_87F0D5B8(&arg0->glow);
    switch (arg0->state) {
    case 0: func_87E08CD8(arg0); break;
    case 1: func_87E08EF0(arg0); break;
    case 2: func_87E094C0(arg0); break;
    case 3: func_87E09654(arg0); break;
    case 4: func_87E09C20(arg0); break;
    case 5: func_87E09F20(arg0); break;
    case 6: func_87E0A1B8(arg0); break;
    case 7: func_87E0A2D4(arg0); break;
    case 8: func_87E0A5BC(arg0); break;
    case 9: func_87E082E4(arg0, 1); break;
    default: break;
    }
    return arg0->result;
}

void func_87E0A724(MinigameSelectMain *arg0) {
    func_87E0C8DC(&arg0->cards);
    func_87E0F124(&arg0->panels);
    func_87E00590();
    switch (arg0->substate) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        func_87E17D40(&arg0->dice);
        break;
    }
}

void func_87E0A7A0(MinigameSelectMain *arg0) {
    func_87E079FC(&arg0->gameMenu);
    func_87E00590();
}

void func_87E0A7C8(MinigameSelectMain *arg0) {
    func_87E0C8DC(&arg0->cards);
    func_87E0F124(&arg0->panels);
    func_87E00590();
}

// States 4 to 8 draw the panels and the podium.
void func_87E0A800(MinigameSelectMain *arg0) {
    func_87E0F124(&arg0->panels);
    func_87E00590();
    WidgetTree_OpenMessagePanel_fragment63(&arg0->podium);
}

void func_87E0A838(MinigameSelectMain *arg0) {
    func_87E0A800(arg0);
}

void func_87E0A870(MinigameSelectMain *arg0) {
    func_87E0A800(arg0);
}

void func_87E0A8A8(MinigameSelectMain *arg0) {
    func_87E0A800(arg0);
}

void func_87E0A8E0(MinigameSelectMain *arg0) {
    func_87E0A800(arg0);
}

void func_87E0A918(MinigameSelectMain *arg0) {
    switch (arg0->state) {
    case 0:
        func_87E0B6D4(&arg0->picker);
        func_87E00590();
        break;
    case 1:
        func_87E0A724(arg0);
        break;
    case 2:
        func_87E0A7A0(arg0);
        break;
    case 3:
        func_87E0A7C8(arg0);
        break;
    case 4:
        func_87E0A800(arg0);
        break;
    case 5:
        func_87E0A838(arg0);
        break;
    case 6:
        func_87E0A870(arg0);
        break;
    case 7:
        func_87E0A8E0(arg0);
        break;
    case 8:
        func_87E0A8A8(arg0);
        break;
    case 9:
        func_87E00590();
        break;
    }
}
