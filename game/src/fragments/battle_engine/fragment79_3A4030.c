#include "replay_steer.h" // PORT: Showdown replays in Mobile Stadium
#include "enhancements/battle_cards.h" // PORT: summary cards, speed estimates, trainer memory
#include "enhancements/enhancements.h" // PORT: Earl's battle remarks (glc_extra_trainers.c)
#include "global.h"
#include "fragment79.h"
#include "enhancements/order_queue.h" // PORT: order queueing hooks
#include "enhancements/cheats_battle.h" // PORT: the launcher's battle cheats
#include "enhancements/hue_choice.h" // PORT: LZ's shiny choice rides beside the records' DVs
#include "rules/port_rules.h" // PORT: the battle rules (src/port/rules)
#include "6AA80.h" // PORT: unk_D_8009DF70_1C, the battle block sBattleContext points to

// PORT: the four battle snapshot slots (the N64's sBattleSnapshotBookmarks, sBattleSnapshotBookmark1, sBattleSnapshotBookmark2, sBattleSnapshotBookmark3, one pointer each).
// They were declared as the unsized array sBattleSnapshotBookmarks[], so the lifted storage was 8 bytes (the map's labels cut it to
// one N64 pointer) and slots 2 and 3 only worked because the next, unused lifted symbols happened to follow it in the
// link order. Host pointers are 8 bytes: file-local storage of four of them.
static u8 *sBattleSnapshotBookmarks[4];

// Prototypes of functions defined in other files (from their definitions; tools/add_prototypes.py)
char* HAL_Memset(char*, s32, u32);
u16 Pokemon_GetDisplaySpecies(void *); // the declaration this file uses below
void Text_GetFaceTagArgs(s32*, s32*, u8*);


/* Exact declarations visible before this split in the original translation unit. */
extern void BattleSnapshot_BuildCurrentHeader(u8, u8);
extern void BattleSnapshot_SetCurrentSideFlags(u8, u8);
extern void BattleSnapshot_SetCurrentMoveId(u8 arg0);
extern void BattleSnapshot_SetCurrentHitResult(s32 arg0);
extern void BattleSnapshot_SetCurrentTextMeta(u8, s16);
extern void BattleSnapshot_AppendCurrentText(u16);
extern void BattleDialogue_ArmEvent(u8, u8);
extern s32 BattleSnapshot_TryQueueCurrentDialogue(u8, s16, u16, u8, u8);
extern void BattleSnapshot_BookmarkWriteSlot(u8);
extern void BattleSnapshot_AdvanceWriteSlot(void);
extern void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_SetCurrentSideStatus(u8, s16, u16);
extern void BattleSnapshot_SetPrevSideStatus(u8, u16, u16);
extern void BattleSnapshot_AppendPrevText(u16 arg0);
extern s32 BattleSnapshot_TryQueuePrevDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4);
extern void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1);
extern u8 sMetronomeExcludedMoves[];
extern void BattleSnapshot_SetPrevSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3);
extern void BattleSnapshot_OrCurrentAnimFlags(u8 arg0);
extern void BattleSnapshot_SetCurrentPartyMember(u8, u8);
extern void (*sBattleCommandHandlers[])(void);
// PORT: Text_GetString is declared in port_types.h
extern void func_841383B4(u8, u8, u8);

extern void func_841383B4(u8,u8,u8);
extern void BattleMove_ResolveSelectedMoves(void);
extern void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1);
extern void BattleSnapshot_AdvanceWriteSlot(void);
void BattleThread_MainLoop(void *arg0){u8 v;Battle_InitializeBattleState();BattleSnapshot_FlushAndWait();((u8*)sBattleContext)[0x9C7]=(u8)0;do{((u8*)sBattleActiveMons[0])[0x28]=(u8)0;((u8*)sBattleActiveMons[1])[0x28]=(u8)0;((u8*)sBattleTeams[0])[0x10]=(u8)0;((u8*)sBattleTeams[1])[0x10]=(u8)0;sBattleCurrentDamage=0;BattleDialogue_ClearArmedEvents((u8)0);BattleDialogue_ClearArmedEvents((u8)1);Battle_ProcessBerserkGene();BattleSnapshot_FlushAndWait();v=(u8)Battle_GetTurnChoicePromptMode((u8)0);func_841383B4((u8)v,(u8)Battle_GetTurnChoicePromptMode((u8)1),(u8)0);BattleMove_ResolveSelectedMoves();BattleSnapshot_BuildCurrentHeader((u8)0,(u8)0x5A);BattleSnapshot_AdvanceWriteSlot();Battle_ExecuteTurnActions();Battle_ProcessEndOfTurnEffects();BattleSnapshot_FlushAndWait();}while(sBattleThreadStopRequested==0);}

void BattleThread_Create(void) {
    osCreateMesgQueue(&sBattleThreadSyncQueue, &sBattleThreadSyncMesg, 1);
    osCreateThread(&sBattleThread, 0xC, BattleThread_MainLoop, NULL, &sBattleThreadSyncMesg, 0x19);
}

void BattleThread_Start(void) { extern OSThread sBattleThread; osStartThread(&sBattleThread); }

void BattleThread_Destroy(void) { extern OSThread sBattleThread; osDestroyThread(&sBattleThread); }

s32 BattleThread_WaitSyncMessage(void) { extern OSMesgQueue sBattleThreadSyncQueue; return osRecvMesg(&sBattleThreadSyncQueue, NULL, 1); }

void BattleThread_SendSyncMessage(OSMesg arg0) {
    osSendMesg(&sBattleThreadSyncQueue, arg0, 0);
}

s32 Battle_RoundFloatHalfUp(f32 arg0) { s32 value = (s32)arg0; f64 fraction = (f64)(arg0 - (f32)value); return fraction >= 0.5 ? value + 1 : value; }

s32 BattleSnapshot_StepDelayTimer(u16 arg0, s16 *arg1, u16 *arg2) {
    if (arg0 == 0xFFFF) {
        return 0;
    }
    if (*arg2 > 0) {
        if (*arg1 == 0) {
            *arg2 = *arg2 - 1;
            return 1;
        }
        if (*arg1 > 0) {
            *arg1 = *arg1 - 1;
        }
    }
    return 0;
}

#include "color_adjustment.h"
#include "controller.h"


/* The prefix used here; the full snapshot occupies 640 bytes. */

// PORT: which presentation record `data` is, for LZ's shiny choice beside its DVs (hue_choice.c): 0-29 one of
// sBattleSnapshotQueue's, -1 the one the screen reads (sActiveSnapshot), -2 neither.
static s32 PortShinyRecord(const u8 *data) {
    if (data == sActiveSnapshot) {
        return -1;
    }
    if (data >= sBattleSnapshotQueue && data < sBattleSnapshotQueue + 30 * 0x280) {
        return (s32)((data - sBattleSnapshotQueue) / 0x280);
    }
    return -2;
}

void BattleSnapshot_BuildHeader(u8 *data, u8 arg1, u8 command) {
    s32 side;
    struct BattleHeaderDisplayView **display;
    struct BattleHeaderPartyView **party;
    u8 *change_base;
    struct BattleHeaderPartyView **end;
    struct BattleHeaderView *snapshot = (struct BattleHeaderView *)data;
    snapshot->unk_00 = arg1;
    snapshot->enabled = 1;
    snapshot->command = command;
    /* IDO schedules this prologue from the shared initializer/loop-entry line. */
    /* clang-format off */
    side = 0; display = (struct BattleHeaderDisplayView **)sBattleActiveMons; change_base = data; party = (struct BattleHeaderPartyView **)sBattleActivePartyMons; do {
        /* clang-format on */
        snapshot->sides[side].unk_00 = (*display)->unk_2C;
        if (change_base[66] > 0 && change_base[66] < 4)
            snapshot->sides[side].hp = (u16)((*party)->hp - *(f32 *)(change_base + 56));
        else
            snapshot->sides[side].hp = (*party)->hp;
        snapshot->sides[side].status = (*party)->status;
        snapshot->sides[side].dvs = *(u16 *)((u8 *)*party + 22);
        Port_BattleRecordSide(PortShinyRecord(data), side, (const u8 *)*party); // PORT: LZ's shiny choice
        snapshot->sides[side].color = (*display)->color;
        snapshot->sides[side].flags = 0;
        if (((u8 *)*display)[15] & 0x40)
            snapshot->sides[side].flags |= 0x2;
        if (((u8 *)*display)[15] & 0x20)
            snapshot->sides[side].flags |= 0x4;
        if (((u8 *)*display)[16] & 0x10)
            snapshot->sides[side].flags |= 0x1;
        if (((u8 *)*display)[42])
            snapshot->sides[side].flags |= 0x8;
        if (((u8 *)sBattleContext)[2500] == 1)
            snapshot->sides[side].flags |= 0x10;
        else if (((u8 *)sBattleContext)[2500] == 2)
            snapshot->sides[side].flags |= 0x20;
        else if (((u8 *)sBattleContext)[2500] == 3)
            snapshot->sides[side].flags |= 0x40;
        change_base += 24;
        party++;
        side++;
        display++;
        end = (struct BattleHeaderPartyView **)sBattleActivePartyMons + 2;
    } while (party != end);
}

extern void BattleSnapshot_BuildHeader(u8 *, u8, u8);
extern void BattleSnapshot_SetPartyMember(u8 *, u8, u8);
void BattleSnapshot_BuildCurrentHeader(u8 arg0, u8 arg1) {
    BattleSnapshot_BuildHeader(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1);
}

s32 BattleSnapshot_GetCurrentCommand(void) {
    return *(u16 *)(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280 + 4]);
}

void BattleSnapshot_BuildPrevHeader(u8 arg0, u8 arg1) {
    s32 idx = sBattleSnapshotQueue[0x4D81] - 1;
    if (idx < 0) {
        idx = 0x1D;
    }
    BattleSnapshot_BuildHeader(sBattleSnapshotQueue + idx * 0x280, arg0, arg1);
}

extern void BattleSnapshot_BuildHeader(u8 *, u8, u8);
void BattleSnapshot_BuildBookmarkedHeader(u8 arg0, u8 arg1, u8 arg2) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        if (ptr != NULL) {
            BattleSnapshot_BuildHeader(ptr, arg1, arg2);
        }
    }
}

void BattleSnapshot_SetCurrentMoveId(u8 arg0) {
    sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280 + 8] = arg0;
}

void BattleSnapshot_OrCurrentAnimFlags(u8 arg0) {
    sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280 + 9] |= arg0;
}

void BattleSnapshot_SetCurrentHitResult(s32 arg0) {
    s32 *home;
    home = &arg0;
    sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280 + 9] &= 0xFFF8;
    sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280 + 9] |= arg0;
}

void BattleSnapshot_SetBookmarkedHitResult(u8 arg0, u8 arg1) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        u8 *field = ptr + 8;
        if (ptr) {
            field[1] &= 0xFFF8;
            field[1] |= arg1;
        }
    }
}

void BattleSnapshot_OrPrevAnimFlags(u8 arg0) {
    s32 index;
    u8 *record;
    index = sBattleSnapshotQueue[0x4D81] - 1;
    if (index < 0) {
        index = 0x1D;
    }
    record = sBattleSnapshotQueue + index * 0x280;
    record[9] |= arg0;
}

void BattleSnapshot_OrBookmarkedAnimFlags(u8 arg0, u8 arg1) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        u8 *base = ptr + 8;
        if (ptr != NULL) base[1] |= arg1;
    }
}

void BattleSnapshot_SetSideFlags(u8 *arg0, u8 arg1, u8 arg2) {
    *(u16 *)((u8 *)arg0 + ((u32)arg1 << 4) + 0x12) |= (u16)(u8)arg2;
}

void BattleSnapshot_SetCurrentSideFlags(u8 arg0, u8 arg1) {
    BattleSnapshot_SetSideFlags(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1);
}

void BattleSnapshot_ClearSideFlags(u8 *arg0, u8 arg1, u8 arg2) {
    *(u16 *)((u8 *)arg0 + (arg1 << 4) + 0x12) = *(u16 *)((u8 *)arg0 + (arg1 << 4) + 0x12) & ~(u16)(u8)arg2;
}

void BattleSnapshot_ClearCurrentSideFlags(u8 arg0, u8 arg1) {
    BattleSnapshot_ClearSideFlags(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1);
}

void BattleSnapshot_SetCurrentAnimParams(u8 arg0, u8 arg1) {
    u8 *ptr = &sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280];
    ptr += 8;
    ptr[2] = arg0;
    ptr[3] = arg1;
}

void BattleSnapshot_SetPrevAnimParams(u8 arg0, u8 arg1) {
    s32 idx = sBattleSnapshotQueue[0x4D81] - 1;
    if (idx < 0) {
        idx = 0x1D;
    }
    sBattleSnapshotQueue[idx * 0x280 + 0xA] = arg0;
    sBattleSnapshotQueue[idx * 0x280 + 0xB] = arg1;
}

void BattleSnapshot_SetBookmarkedAnimParams(u8 arg0, u8 arg1, u8 arg2) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        u8 *base = ptr + 8;
        if (ptr != NULL) {
            base[2] = arg1;
            base[3] = arg2;
        }
    }
}

#include "color_adjustment.h"
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *);
void BattleSnapshot_SetPartyMember(u8 *snapshot, u8 side, u8 index) {
    u8 *party;
    u8 *dst = (u8 *)&((u8(*)[16])snapshot)[side];
    party = (u8 *)sBattleTeams[side] + index * 88 + 24;
    if (index == ((u8 *)sBattleTeams[side])[10]) {
        *(u16 *)(dst + 12) = ((unk_D_84195208 *)sBattleActiveMons[side])->unk_2C;
        *(u16 *)(dst + 20) = ((unk_D_84195200 *)sBattleActivePartyMons[side])->unk_16;
        *(ColorAdjustment *)(dst + 24) = ((unk_D_84195208 *)sBattleActiveMons[side])->unk_50;
    } else {
        *(u16 *)(dst + 12) = Pokemon_GetDisplaySpecies(party);
        *(u16 *)(dst + 20) = *(u16 *)(party + 22);
        *(ColorAdjustment *)(dst + 24) = Model_ComputeNicknameColorVariant(party);
    }
    // PORT: LZ's shiny choice for the DVs just written (hue_choice.c)
    Port_BattleRecordSide(PortShinyRecord(snapshot), side,
                          index == ((u8 *)sBattleTeams[side])[10] ? sBattleActivePartyMons[side] : party);
    *(u16 *)(dst + 14) = *(u16 *)(party + 38);
    *(u16 *)(dst + 16) = party[36];
}

void BattleSnapshot_SetSideAppearance(void *arg0, u8 arg1) {
    struct WordCopy {
        s32 value;
    };
    u8 *dst;

    dst = (u8 *)arg0 + arg1 * 0x10;
    *(u16 *)(dst + 0xC) = ((unk_D_84195208 *)sBattleActiveMons[arg1])->unk_2C;
    *(u16 *)(dst + 0x14) = ((unk_D_84195200 *)sBattleActivePartyMons[arg1])->unk_16;
    *(struct WordCopy *)(dst + 0x18) = *(struct WordCopy *)(sBattleActiveMons[arg1] + 0x50);
    Port_BattleRecordSide(PortShinyRecord((const u8 *)arg0), arg1, sBattleActivePartyMons[arg1]); // PORT: LZ's shiny choice
}

void BattleSnapshot_SetCurrentPartyMember(u8 arg0, u8 arg1) {
    BattleSnapshot_SetPartyMember(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1);
}

extern void BattleSnapshot_SetPartyMember(u8 *, u8, u8);
void BattleSnapshot_SetPrevPartyMember(u8 arg0, u8 arg1) {
    s32 idx = sBattleSnapshotQueue[0x4D81] - 1;
    if (idx < 0) {
        idx = 0x1D;
    }
    BattleSnapshot_SetPartyMember(sBattleSnapshotQueue + idx * 0x280, arg0, arg1);
}

extern void BattleSnapshot_SetSideAppearance(void *, u8);
void BattleSnapshot_SetPrevSideAppearance(u8 arg0) {
    s32 idx = sBattleSnapshotQueue[0x4D81] - 1;
    if (idx < 0) {
        idx = 0x1D;
    }
    BattleSnapshot_SetSideAppearance(sBattleSnapshotQueue + idx * 0x280, arg0);
}
void func_841352DC_padding1(void) {}
void func_841352DC_padding2(void) {}

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleHud_SlideOutSidePanels(u8 arg0) {
    BattleHud_SendWidgetCommand(0, arg0, 0, 0xB, 3);
    BattleHud_SendWidgetCommand(1, arg0, 0, 0xB, 2);
    BattleHud_SendWidgetCommand(2, arg0, 0, 0xB, 1);
    BattleHud_SendWidgetCommand(3, arg0, 0, 0xB, 0);
    BattleHud_SendWidgetCommand(0, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(1, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(2, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(3, arg0, 0, 4, 4);
}

extern u16 sActiveSnapshotDuration;
extern u8 sBattleMidTurnSwitchFlag, sIdleCameraStep, sIdleCameraUseEntryShot, sActiveSnapshotEnabled;
extern void BattleSnapshot_BuildHeader(u8 *, u8, u8);
void BattleSnapshot_QueueIdleCamera(void){if(sActiveSnapshotDuration==0&&sBattleMidTurnSwitchFlag==0){_bzero(sActiveSnapshot,0x280);Port_BattleRecordShown(-1); /* PORT: LZ's shiny choice */if(sIdleCameraStep==0&&(sBattleActivePartyMons[0][0x24]&0x27))sIdleCameraStep++;if(sIdleCameraStep==1&&(*(u8*)((u8*)sBattleActivePartyMon1+0x24)&0x27))sIdleCameraStep++;switch(sIdleCameraStep){case 0:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x62);break;case 1:BattleSnapshot_BuildHeader(sActiveSnapshot,1,0x62);break;case 2:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x5C);break;case 3:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x5D);break;case 4:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x60);break;case 5:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x61);break;case 6:BattleSnapshot_BuildHeader(sActiveSnapshot,1,0x60);break;case 7:BattleSnapshot_BuildHeader(sActiveSnapshot,1,0x61);break;case 8:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x5E);break;case 9:BattleSnapshot_BuildHeader(sActiveSnapshot,0,0x64);break;case 10:BattleSnapshot_BuildHeader(sActiveSnapshot,0,sIdleCameraUseEntryShot?0x63:0x5F);break;case 11:BattleSnapshot_BuildHeader(sActiveSnapshot,1,sIdleCameraUseEntryShot?0x63:0x5F);break;}sIdleCameraStep++;if(sIdleCameraStep>=0xC){sIdleCameraUseEntryShot=0;sIdleCameraStep=2;}sActiveSnapshotEnabled=1;}sIdleCameraActive=1;}

s32 BattleSnapshot_AreSideChangesDone(void) {
    if (*(u16 *)(sBattleSnapshotQueue + 0x4B36) != 0) {
        return 0;
    }
    if (*(u16 *)(sBattleSnapshotQueue + 0x4B4E) != 0) {
        return 0;
    }
    return 1;
}

s32 BattleSnapshot_IsDialogueWaitDone(void) {
    if (sWaitTrainerDialogueAfterText != 0) {
        if (sActiveDialogueDuration != 0) return 0;
        sWaitTrainerDialogueAfterText = 0;
    }
    return 1;
}

s32 BattleSnapshot_IsReadyToDequeue(void) {
    if ((u8)sIdleCameraActive != 0) {
        return 1;
    }
    if (*(u16 *)(sBattleSnapshotQueue + 0x4B06) != 0) {
        return 0;
    }
    if (sBattleSnapshotQueue[0x4B02] != 0) {
        return 0;
    }
    if (BattleSnapshot_AreSideChangesDone() == 0) {
        return 0;
    }
    if (BattleSnapshot_IsDialogueWaitDone() == 0) {
        return 0;
    }
    return 1;
}

void BattleSnapshot_CheckSwitchInReset(u8 *arg0) { if (arg0[2] != 0) { switch (*(u16 *)(arg0 + 4)) { case 0x21: case 0x23: case 0x24: case 0x29: case 0x2A: case 0x2B: case 0x2D: case 0x2E: case 0x2F: sIdleCameraStep = 0; break; } } }

extern void StageFade_StartFromTransparent(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void Battle_StartExitFadeOut(u8 arg0) {
    StageFade_StartFromTransparent(arg0);
    BattleHud_SendWidgetCommand(0x1D, 0U, 0, 0xA, (s32) arg0);
    BattleHud_SendWidgetCommand(0x1D, 0U, 0, 4, 4);
    sBattlePhase = 7;
}

extern s32 sBattleHudRenderEnabled;
s32 Port_Announcer_HoldBattleExit(void); // PORT: 290C0.c

// sBattleSnapshotQueue starts with 0x280-byte records. BattleSnapshot_BuildCurrentHeader and its siblings fill the record at
// byte 0x4D81's index; this copies the record at byte 0x4D80's index to sActiveSnapshot and advances
// that index, wrapping at 30. When the two indexes are equal there is nothing to copy.
void BattleSnapshot_DequeueNext(void) {
    if (sBattleSnapshotQueue[0x4D81] == sBattleSnapshotQueue[0x4D80]) {
        if (sBattlePhase != 6) {
            BattleThread_SendSyncMessage((OSMesg)0x4D564544);
        } else if (!Port_Announcer_HoldBattleExit()) { // PORT: let the announcer finish first (290C0.c)
            sBattleHudRenderEnabled = 0;
            Battle_StartExitFadeOut(20);
        }
    } else {
        *(unk_D_84195280 *)sActiveSnapshot = ((unk_D_84195280 *)sBattleSnapshotQueue)[sBattleSnapshotQueue[0x4D80]];
        Port_EnhRecordPresented(sBattleSnapshotQueue[0x4D80]); // PORT: summary cards: which record sActiveSnapshot now holds
        Port_BattleRecordShown(sBattleSnapshotQueue[0x4D80]); // PORT: and LZ's shiny choice beside its DVs
        PortCheat_RecordPresented(sBattleSnapshotQueue[0x4D80]); // PORT: cheat Status always good: the HUD drops a cured status
        BattleSnapshot_CheckSwitchInReset(sActiveSnapshot);
        sBattleSnapshotQueue[0x4D80]++;
        if (sBattleSnapshotQueue[0x4D80] >= 30) {
            sBattleSnapshotQueue[0x4D80] = 0;
        }
        sWaitTrainerDialogueAfterText = 0;
    }
}

s32 BattleSnapshot_IsReadyToDequeue();
extern void BattleSnapshot_DequeueNext();

void BattleSnapshot_TryDequeueNext(void) {
    if (BattleSnapshot_IsReadyToDequeue() != 0) {
        BattleSnapshot_DequeueNext();
        sIdleCameraActive = 0;
    }
}

extern void BattleSnapshot_QueueIdleCamera();
void BattleSnapshot_UpdatePump(void) {
    switch (sBattlePhase) {                           /* irregular */
    case 1:
        BattleSnapshot_QueueIdleCamera();
        return;
    case 2:
    case 6:
        BattleSnapshot_TryDequeueNext();
        return;
    }
}

extern s32 Text_CountLines(u8 *);
extern void *Text_FormatString(void *, s32, s32, s32);
void BattleSnapshot_AppendText(u8 *snapshot, u16 text_id) {
    u8 *part;
    s32 lines;
    u8 *text;
    part = snapshot + 0x68;
    if (snapshot[0x1EA] + 1 < 4) {
        text = Text_GetString(0x10, text_id);

        if (part[0x183] + (lines = Text_CountLines(text)) < 4) {
            *(u16 *)(part + 0x184 + part[0x182] * 2) = text_id;
            Text_FormatString(((u8 (*)[0x80])part)[part[0x182]], 0x80, 0x10, text_id);
            part[0x182]++;
            part[0x183] += lines;
            *(s16 *)(part + 0x18C) = 30 + 10 * part[0x183];
        }
    }
}

extern void BattleSnapshot_AppendText(u8 *, u16);
void BattleSnapshot_AppendCurrentText(u16 arg0) {
    BattleSnapshot_AppendText(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0);
}

void BattleSnapshot_AppendPrevText(u16 arg0) {
    s32 index = sBattleSnapshotQueue[0x4D81] - 1;
    if (index < 0) {
        index = 0x1D;
    }
    BattleSnapshot_AppendText(sBattleSnapshotQueue + index * 0x280, arg0);
}

extern void BattleSnapshot_AppendText(u8 *, u16);
void BattleSnapshot_AppendBookmarkedText(u8 arg0, u16 arg1) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        if (ptr != NULL) {
            BattleSnapshot_AppendText(ptr, arg1);
        }
    }
}

void BattleSnapshot_SetTrainerDialogue(void *arg0, u8 arg1, s16 arg2, u16 arg3, u16 arg4) {
    s32 sp2C;
    s32 sp28;
    u8 *s0 = (u8 *)arg0 + 0x1F6;

    Text_FormatString(s0, 0x80, ((u8 *)sBattleTeams[arg1])[0x49B] + 0x4C, arg4);
    Text_GetFaceTagArgs(&sp2C, &sp28, s0);
    s0[0x80] = arg1;
    s0[0x81] = arg1;
    s0[0x82] = sp2C;
    s0[0x83] = sp28;
    *(s16 *)&s0[0x84] = arg2;
    *(u16 *)&s0[0x86] = arg3;
}

extern void BattleSnapshot_SetTrainerDialogue(void *, u8, s16, u16, u16);
void BattleSnapshot_SetCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u16 arg3) {
    // PORT: Earl (Gym Leader Castle cup format) skips moments he has no line for, and only remarks on a send-out right
    // after he called a Pokémon back himself.
    if (!Port_GlcExtra_CommentAllowed(arg0, ((u8 *)sBattleTeams[arg0])[0x49B], arg3)) {
        return;
    }
    BattleSnapshot_SetTrainerDialogue(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1, arg2, arg3);
}

extern void BattleSnapshot_SetTrainerDialogue(void *, u8, s16, u16, u16);
void BattleSnapshot_SetPrevDialogue(u8 arg0, s16 arg1, u16 arg2, u16 arg3) {
    s32 var_v0;

    var_v0 = *(u8 *)((u8 *)(sBattleSnapshotQueue) + (0x4D81)) - 1;
    if (var_v0 < 0) {
        var_v0 = 0x1D;
    }
    BattleSnapshot_SetTrainerDialogue(sBattleSnapshotQueue + (var_v0 * 0x280), arg0, arg1, arg2, (s32)arg3);
}

extern u32 Math_NextLcg(void);
s32 BattleDialogue_CompareEntries(u8 *arg0, u8 *arg1) {
    if ((arg0[2] == 0) && (arg1[2] != 0)) {
        return 1;
    }
    if ((arg0[2] != 0) && (arg1[2] == 0)) {
        return -1;
    }
    if (arg0[1] < arg1[1]) {
        return 1;
    }
    if (arg1[1] < arg0[1]) {
        return -1;
    }
    return 1 - ((Math_NextLcg() & 1) * 2);
}

s32 BattleDialogue_MatchSubParam(u8 arg0, u8 arg1, u8 arg2) {
    u8 *p = &arg0;
    s32 result = 0;
    if (arg0 == 6) {
        if (arg1 == 0) {
            if (arg2 != 0xE && arg2 != 0xF && arg2 != 0x10) result = 1;
        } else if (arg1 == arg2) result = 1;
    } else if (arg1 == arg2) result = 1;
    return result;
}

u8 *BattleDialogue_SelectEntry(u8 arg0, u8 arg1, u8 arg2) {
    typedef struct {
        u32 unk00;
        u32 flags;
        u8 count;
        u8 entries[13][4];
        u8 padding[3];
    } Record;
    s32 i = 0;
    u8 *best = 0;
    u8 *entry;

    if (((Record *)sBattleTrainerDialogue)[arg0].flags & (1 << arg1)) {
        for (; i < 13 && i < ((Record *)sBattleTrainerDialogue)[arg0].count; i++) {
            entry = ((Record *)sBattleTrainerDialogue)[arg0].entries[i];
            if (entry[0] == arg1 && entry[1] != 0 && BattleDialogue_MatchSubParam(arg1, entry[2], arg2)) {
                if (best == 0) {
                    best = entry;
                } else if (BattleDialogue_CompareEntries(best, entry) > 0) {
                    best = entry;
                }
            }
        }
        ((Record *)sBattleTrainerDialogue)[arg0].flags &= ~(1 << arg1);
    }
    return best;
}

extern u32 Math_NextLcg(void);
s32 BattleDialogue_RollFrequency(u8 *arg0) {
    s32 result;

    result = 0;
    switch (arg0[1]) {
    case 1:
        result = 1;
        break;
    case 2:
        result = 1;
        arg0[1] = 0;
        break;
    case 4:
        result = Math_NextLcg() & 1;
        break;
    case 3:
        result = 1;
        arg0[1] = 4;
        break;
    }
    return result;
}

extern void BattleSnapshot_SetTrainerDialogue(void *arg0, u8 arg1, s16 arg2, u16 arg3, u16 arg4);
extern u8 Move_GetType(u8); // 638E0.c: a move's type
s32 BattleSnapshot_TryQueueDialogue(void *arg0, u8 arg1, s16 arg2, u16 arg3, s32 arg4, s32 arg5) {
    s32 result = 0;
    u8 *ptr;

    if (((u8 *)sBattleTeams[arg1])[0x49A] == 0) {
        return result;
    }
    ptr = BattleDialogue_SelectEntry(arg1, (u8)arg4, (u8)arg5);
    // PORT: Earl's remark on a status only counts one from a move of the Pokémon's own type (glc_extra_trainers.c);
    // code 5 is called for the Pokémon that got the status (sBattleCurrentMoveId = the move).
    if (ptr != NULL &&
        (!Port_GlcExtra_CommentCondition(((u8 *)sBattleTeams[arg1])[0x49B], (u8)arg4, (u8)arg5,
                                         Move_GetType(sBattleCurrentMoveId), sBattleActiveMons[arg1][1], sBattleActiveMons[arg1][2]) ||
         !Port_GlcExtra_CommentAllowed(arg1, ((u8 *)sBattleTeams[arg1])[0x49B], ptr[3]))) {
        ptr = NULL;
    }
    if (ptr != NULL) {
        if (BattleDialogue_RollFrequency(ptr) != 0) {
            BattleSnapshot_SetTrainerDialogue(arg0, arg1, arg2, arg3, ptr[3]);
            result = 1;
        }
    }
    return result;
}

extern s32 BattleSnapshot_TryQueueDialogue(void *, u8, s16, u16, s32, s32);
s32 BattleSnapshot_TryQueueCurrentDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4) {
    return BattleSnapshot_TryQueueDialogue(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1, arg2, arg3, arg4);
}

extern s32 BattleSnapshot_TryQueueDialogue(void *, u8, s16, u16, s32, s32);
s32 BattleSnapshot_TryQueuePrevDialogue(u8 arg0, s16 arg1, u16 arg2, u8 arg3, u8 arg4) {
    s32 var_v0;

    var_v0 = *(u8 *)((u8 *)(sBattleSnapshotQueue) + (0x4D81)) - 1;
    if (var_v0 < 0) {
        var_v0 = 0x1D;
    }
    return BattleSnapshot_TryQueueDialogue(sBattleSnapshotQueue + (var_v0 * 0x280), arg0, arg1, arg2, (s32)arg3, (s32)arg4);
}

extern s32 BattleSnapshot_TryQueueDialogue(void *, u8, s16, u16, s32, s32);
s32 BattleSnapshot_TryQueueBookmarkedDialogue(u8 arg0, u8 arg1, s16 arg2, u16 arg3, u8 arg4, u8 arg5) {
    u8 *ptr;
    if (arg0 >= 4) return 0;
    ptr = sBattleSnapshotBookmarks[arg0];
    if (ptr == 0) return 0;
    BattleSnapshot_TryQueueDialogue(ptr, arg1, arg2, arg3, arg4, arg5);
}

void BattleDialogue_ArmEvent(u8 arg0, u8 arg1) {
    u8 *ptr = (u8 *)sBattleTeams[arg0];
    u32 *base = sBattleTrainerDialogue + arg0 * 0x10;
    u32 mask = 1 << arg1;
    if (ptr[0x49A] != 0 && ptr[0x49A] != 0xFF && ptr[0x11] == 0 && (base[0] & mask) != 0) {
        base[1] |= mask;
    }
}

s32 BattleDialogue_HasEventRule(u8 arg0, u8 arg1) {
    u8 *p = (u8 *)sBattleTrainerDialogue + (arg0 << 6); // PORT: no u32 round trip
    return (*(u32 *)p & (1 << arg1)) != 0;
}

void BattleDialogue_ClearArmedEvents(u8 arg0) {
    *(u32 *)(D_8419A024 + ((u32)arg0 << 6)) = 0;
}

void BattleDialogue_AddEntry(u8 arg0, u8 arg1, u8 arg2, u8 arg3, s32 arg4) {
    u8 *p = (u8 *)sBattleTrainerDialogue + (arg0 << 6);
    u8 *entry = p;
    entry += p[8] << 2;
    *(u32 *)p |= 1 << arg1;
    entry[9] = arg1;
    entry[10] = arg2;
    entry[11] = arg3;
    entry += 9;
    entry[3] = (u8)arg4; // PORT: the low byte (was ((u8 *)&arg4)[3], the high byte on a little-endian host: text 0)
    p[8] = p[8] + 1;
}

extern void BattleDialogue_AddEntry(u8, u8, u8, u8, s32);
void BattleDialogue_RegisterDefaultEntries(u8 arg0) {
    BattleDialogue_AddEntry(arg0, 1, 1, 0, 0xC);
    BattleDialogue_AddEntry(arg0, 2, 1, 0, 0xD);
    BattleDialogue_AddEntry(arg0, 3, 3, 0, 0xE);
    BattleDialogue_AddEntry(arg0, 4, 3, 0, 0xF);
    BattleDialogue_AddEntry(arg0, 5, 4, 0, 0x10);
    BattleDialogue_AddEntry(arg0, 6, 4, 0, 0x11);
    BattleDialogue_AddEntry(arg0, 7, 3, 0, 0x12);
}

extern void Text_GetBattleTriggerTagArgs(u8 *, u8 *, u8 *, u8 *);
void BattleDialogue_CollectEntriesForSide(u8 side) {
    s32 text_id;
    u8 code;
    u8 parameter0;
    u8 parameter1;
    u8 *entry;

    for (text_id = 21; text_id != 25; text_id++) {
        parameter1 = 0;
        parameter0 = 0;
        code = 0;
        Text_GetBattleTriggerTagArgs(&code, &parameter0, &parameter1, Text_GetString(((u8 *)sBattleTeams[side])[1179] + 76, text_id));
        if (code > 0) {
            ((BattleTextRecord *)sBattleTrainerDialogue)[side].mask |= 1 << code;
            entry = ((BattleTextRecord *)sBattleTrainerDialogue)[side].entries[((BattleTextRecord *)sBattleTrainerDialogue)[side].count];
            entry[0] = code;
            entry[1] = parameter0;
            entry[2] = parameter1;
            entry[3] = text_id;
            ((BattleTextRecord *)sBattleTrainerDialogue)[side].count++;
        }
    }
}

extern void BattleDialogue_CollectEntriesForSide(u8);
void BattleDialogue_InitAllSides(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        if (((u8 *)sBattleTeams[i])[0x49A] != 0) {
            *(u32 *)((u8 *)sBattleTrainerDialogue + i * 0x40) = 0;
            if (Port_GlcExtra_IsEarl(((u8 *)sBattleTeams[i])[0x49B])) {
                // PORT: Earl's own reactions in place of the defaults (glc_extra_trainers.c): critical hits landed /
                // taken (codes 3 / 4, the first time then 1 in 2), a major status (code 5, params 1-6, always).
                s32 status;
                BattleDialogue_AddEntry((u8)i, 3, 3, 0, 14);
                BattleDialogue_AddEntry((u8)i, 4, 3, 0, 15);
                for (status = 1; status <= 6; status++) {
                    BattleDialogue_AddEntry((u8)i, 5, 1, (u8)status, 16);
                }
            } else
            BattleDialogue_RegisterDefaultEntries((u8)i);
            BattleDialogue_CollectEntriesForSide((u8)i);
        }
    }
}

void BattleSnapshot_SetTextMetadata(u8 *arg0, u8 arg1, s16 arg2) {
    u8 *base;
    base = arg0 + 0x68;
    arg0[0x1E8] = arg1;
    if (*(u8 *)((u8 *)sBattleTeams[arg1] + 0xA) < *(u8 *)((u8 *)sBattleTeams[arg1] + 3)) {
        base[0x181] = sSideSelectionStates[arg1].input0;
    } else {
        base[0x181] = sSideSelectionStates[arg1].input1;
    }
    *(s16 *)(base + 0x18A) = arg2;
}


extern void BattleSnapshot_SetTextMetadata(u8 *, u8, s16);
void BattleSnapshot_SetCurrentTextMeta(u8 arg0, s16 arg1) {
    BattleSnapshot_SetTextMetadata(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1);
}

void BattleSnapshot_SetPrevTextMeta(u8 arg0, s16 arg1) {
    s32 var_v0;

    var_v0 = sBattleSnapshotQueue[19841] - 1;
    if (var_v0 < 0) {
        var_v0 = 29;
    }
    BattleSnapshot_SetTextMetadata(sBattleSnapshotQueue + (var_v0 * 640), arg0, arg1);
}

extern void BattleSnapshot_SetTextMetadata(u8 *, u8, s16);
void BattleSnapshot_SetBookmarkedTextMeta(u8 arg0, u8 arg1, s16 arg2) {
    if (arg0 < 4) {
        u8 *ptr = sBattleSnapshotBookmarks[arg0];
        if (ptr != NULL) {
            BattleSnapshot_SetTextMetadata(ptr, arg1, arg2);
        }
    }
}

extern f32 func_8000B770(f32);
void BattleSnapshot_SetSideChange(void *arg0, u8 arg1, s16 arg2, s16 arg3, u8 arg4) {
    struct Change *change;
    ((struct Snapshot *)arg0)->changes[arg1].kindValue = arg2;
    ((struct Snapshot *)arg0)->changes[arg1].kind = (u8)arg4;
    change = &((struct Snapshot *)arg0)->changes[arg1];
    switch (arg4) {
    case 0:
        ((struct Snapshot *)arg0)->changes[arg1].timer = 0;
        break;

    case 1:

    case 2:
        change->delta = (f32)arg3;
        change->timer = (u16)((90.0f * func_8000B770((f32)arg3)) / ((f32)(*((u16 *)(sBattleActivePartyMons[arg1] + 40)))));
        if (arg3 && (change->timer == 0)) {
            change->timer++;
        }
        break;

    case 3:
        change->delta = (f32)arg3;
        change->timer = (u16)((20.0f * func_8000B770((f32)arg3)) / ((f32)(*((u16 *)(sBattleActivePartyMons[arg1] + 40)))));
        if (arg3 && (change->timer == 0)) {
            change->timer++;
        }
        break;

    case 4:
        change->delta = (f32)arg3;
        change->value = *((u16 *)(sBattleActivePartyMons[arg1] + 38));
        change->maximum = *((u16 *)(sBattleActivePartyMons[arg1] + 40));
        change->status = *((u8 *)(sBattleActivePartyMons[arg1] + 36));
        change->name = Port_PtrToHandle(sBattleActivePartyMons[arg1] + 52); // PORT: the nickname kept in a 32-bit word as a handle
        change->dvs = *((u16 *)(sBattleActivePartyMons[arg1] + 22));
        change->species = *((u8 *)sBattleActivePartyMons[arg1]);
        change->level = *((u8 *)(sBattleActivePartyMons[arg1] + 29));
        change->timer = 1;
        break;

    case 5:

    case 6:
        ((struct Snapshot *)arg0)->changes[arg1].timer = 1;
        break;
    }
}

extern void BattleSnapshot_SetSideChange(void *, u8, s16, s16, u8);
void BattleSnapshot_SetCurrentSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3) {
    BattleSnapshot_SetSideChange(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1, arg2, arg3);
}

extern void BattleSnapshot_SetSideChange(void *, u8, s16, s16, u8);
void BattleSnapshot_SetPrevSideChange(u8 arg0, s16 arg1, s16 arg2, u8 arg3) {
    s32 var_v0;

    var_v0 = *(u8 *)((u8 *)(sBattleSnapshotQueue) + (0x4D81)) - 1;
    if (var_v0 < 0) {
        var_v0 = 0x1D;
    }
    BattleSnapshot_SetSideChange(sBattleSnapshotQueue + (var_v0 * 0x280), arg0, arg1, arg2, (s32)arg3);
}

void BattleSnapshot_SetSideStatus(void *arg0, u8 arg1, s16 arg2, u16 arg3) {
    u8 *ptr = (u8 *)arg0 + arg1 * 6;
    *(s16 *)(ptr + 0x5C) = arg2;
    *(u16 *)(ptr + 0x60) = arg3;
    *(u16 *)(ptr + 0x5E) = 1;
}

extern void BattleSnapshot_SetSideStatus(void *, u8, s16, u16);
void BattleSnapshot_SetCurrentSideStatus(u8 arg0, s16 arg1, u16 arg2) {
    BattleSnapshot_SetSideStatus(&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280], arg0, arg1, arg2);
}

extern void BattleSnapshot_SetSideStatus(void *, u8, s16, u16);
void BattleSnapshot_SetPrevSideStatus(u8 arg0, u16 arg1, u16 arg2) {
    s32 idx = sBattleSnapshotQueue[0x4D81] - 1;
    if (idx < 0) {
        idx = 0x1D;
    }
    BattleSnapshot_SetSideStatus(sBattleSnapshotQueue + idx * 0x280, arg0, arg1, arg2);
}

extern void BattleSnapshot_SetSideStatus(void *, u8, s16, u16);
void BattleSnapshot_SetBookmarkedSideStatus(u8 arg0, u8 arg1, s32 arg2, u16 arg3) {
    u8 *ptr;

    if (arg0 >= 4) {
        return;
    }
    ptr = sBattleSnapshotBookmarks[arg0];
    if (ptr != NULL) {
        BattleSnapshot_SetSideStatus(ptr, arg1, arg2, arg3);
    }
}

void BattleSnapshot_AdvanceWriteSlot(void) {
    sBattleSnapshotQueue[19841] += 1;
    if (sBattleSnapshotQueue[19841] >= 30) {
        sBattleSnapshotQueue[19841] = 0;
    }
    _bzero(&sBattleSnapshotQueue[sBattleSnapshotQueue[19841] * 640], 640);
    Port_BattleRecordClear(sBattleSnapshotQueue[19841]); // PORT: LZ's shiny choice beside the record's DVs
    Port_EnhMoveAnnounced(sBattleSnapshotQueue[19841], 0, 0); // PORT: summary cards: the new record announces no move yet
}

extern u8 sBattleSnapshotQueue[]; u8 *BattleSnapshot_GetReadSlot(void) { return &sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D80] * 0x280]; }

extern u8 sBattleSnapshotQueue[]; u8 *BattleSnapshot_GetWriteSlot(void) { return &sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280]; }

void BattleSnapshot_BookmarkWriteSlot(u8 arg0) {
    if (arg0 < 4) {
        sBattleSnapshotBookmarks[arg0] = &sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D81] * 0x280];
    }
}

extern u8 *sBattleSnapshotBookmark1, *sBattleSnapshotBookmark2, *sBattleSnapshotBookmark3;
// Snapshot destinations selected by BattleSnapshot_BookmarkWriteSlot and read by the per-side writers.
static u8 *sSnapshotPointers[4] = { 0 };

void BattleSnapshot_ClearBookmarks(void) {
    s32 index;

    index = 0;
    do {
        sSnapshotPointers[index] = 0;
        index++;
    } while (index < 4);
}



extern struct unk_D_84195248 sSideSelectionStates[2];

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleSnapshot_AdvanceSideChanges(void) {

    struct BattleSnapshotState *snapshot = (struct BattleSnapshotState *)sActiveSnapshot;
    struct unk_D_84195248 *effects;
    u8 i;
    u16 duration = sActiveSnapshotDuration;
    u8 *party;
    f32 step;
    s32 divisor;
    u16 remaining;
    for (i = 0; i < 2; i++) {
        if ((snapshot->flags & 4) && snapshot->statuses[i].start == -1)
            snapshot->statuses[i].start = 0;
        if (BattleSnapshot_StepDelayTimer(duration, &snapshot->statuses[i].start, &snapshot->statuses[i].timer))
            ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].status = snapshot->statuses[i].value;
        if ((snapshot->flags & 1) && snapshot->changes[i].start == -1)
            snapshot->changes[i].start = 0;
        switch (snapshot->changes[i].kind) {
        case 1:
        case 2:
        case 3:
            if (BattleSnapshot_StepDelayTimer(duration, &snapshot->changes[i].start, &snapshot->changes[i].timer)) {
                if (snapshot->changes[i].kind == 2) {
                    BattleHud_SendWidgetCommand(1, i, 0, 16, snapshot->changes[i].timer);
                    snapshot->changes[i].kind = 1;
                }
                remaining = snapshot->changes[i].timer;
                divisor = remaining ? remaining : 1;
                step = snapshot->changes[i].delta / divisor;
                snapshot->changes[i].delta -= step;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].value += step;
                if (snapshot->changes[i].delta == 0.0)
                    ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].value =
                        (f32)Battle_RoundFloatHalfUp(((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].value);
            }
            break;
        case 4:
            if (BattleSnapshot_StepDelayTimer(duration, &snapshot->changes[i].start, &snapshot->changes[i].timer)) {
                party = (u8 *)sBattleTeams[i];
                sBattleActivePartyMons[i] = (u8 *)&((struct BattleSnapshotParty *)party)->members[(u16)snapshot->changes[i].delta];
                Port_EnhSentOut(i, (u16)snapshot->changes[i].delta); // PORT: summary cards (src/port/enhancements)
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].name = snapshot->changes[i].name;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].value = (f32)snapshot->changes[i].value;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].maximum = snapshot->changes[i].maximum;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].status = snapshot->changes[i].status;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].dvs = snapshot->changes[i].dvs;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].species = snapshot->changes[i].species;
                ((struct BattleSnapshotDisplayState *)sSideDisplayStates)[i].level = snapshot->changes[i].level;
                if (party[2] == 2) {
                    if ((u16)snapshot->changes[i].delta < party[3])
                        sSideSelectionStates[i].selected = 0;
                    else
                        sSideSelectionStates[i].selected = 1;
                }
                effects = &sSideSelectionStates[i];
                BattleHud_SendWidgetCommand(1, i, 0, 5, 16);
                BattleHud_SendWidgetCommand(2, i, 0, 5, 16);
                BattleHud_SendWidgetCommand(1, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(1, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(1, i, 0, 2, 0);
                BattleHud_SendWidgetCommand(1, i, 0, 15, 0);
                BattleHud_SendWidgetCommand(1, i, 0, 10, 0);
                BattleHud_SendWidgetCommand(0, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(0, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(2, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(2, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(10, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(10, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(14, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(14, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(15, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(15, i, 0, 3, 0);
                BattleHud_SendWidgetCommand(28, i, 0, 8, effects->selected);
                BattleHud_SendWidgetCommand(28, i, 0, 3, 0);
            }
            break;
        case 5:
            if (BattleSnapshot_StepDelayTimer(duration, &snapshot->changes[i].start, &snapshot->changes[i].timer))
                BattleHud_SendWidgetCommand(1, i, 0, 11, 0);
            break;
        case 6:
            if (BattleSnapshot_StepDelayTimer(duration, &snapshot->changes[i].start, &snapshot->changes[i].timer))
                BattleHud_SendWidgetCommand(1, i, 0, 17, 0);
            break;
        }
    }
}

extern void Announcer_CommentOnSendOut(u8, u32);
extern void Audio_RequestSlot(u8);
extern void Announcer_CommentOnFaint(u8);
extern void Announcer_QueueTurnEvent(u16);

void func_84137404(u8 arg0, u16 arg1) {
    switch (arg1) {
        case 0:
            break;
        case 16:
        case 18:
        case 22:
        case 39:
        case 69:
            Announcer_CommentOnSendOut(arg0, sBattleActiveMons[arg0][0]);
            break;
        case 17:
        case 19:
        case 20:
        case 21:
            Audio_RequestSlot(arg0);
            break;
        case 111:
            Announcer_CommentOnFaint(arg0);
            break;
        default:
            Announcer_QueueTurnEvent(arg1);
            break;
    }
}

extern void func_84137404(u8, u16); extern void Announcer_CommentOnTurnResult(u8);
void BattleAnnouncer_FlushTextBlock(void *arg0) {
    s32 i;

    for (i = 0; i < *(u8 *)((u8 *)arg0 + 0x182); i++) {
        func_84137404(*(u8 *)((u8 *)arg0 + 0x180), *(u16 *)((u8 *)arg0 + 0x184 + i * 2));
        // PORT: summary cards: the line as shown (its text in the 0x80-byte row i), for the held items it names
        Port_EnhBattleText(*(u8 *)((u8 *)arg0 + 0x180), *(u16 *)((u8 *)arg0 + 0x184 + i * 2), (const char *)arg0 + i * 0x80);
    }
    Announcer_CommentOnTurnResult(*(u8 *)((u8 *)arg0 + 0x180));
}

void BattleHud_ShowTrainerDialogue(void *arg0) {
    BattleHud_SendWidgetCommand(0x11, 0U, 0, 6, (s32) (*(u8 *)((u8 *)(arg0) + (0x80))));
    BattleHud_SendWidgetCommand(0x11, 0U, 0, 8, (s32) (*(u8 *)((u8 *)(arg0) + (0x81))));
    BattleHud_SendWidgetCommand(0x11, 0U, 0, 3, 0);
    BattleHud_SendWidgetCommand(0x11, 0U, 0, 0xA, 0);
    BattleHud_SendWidgetCommand(0x12, 0U, 0, 6, (s32) (*(u8 *)((u8 *)(arg0) + (0x80))));
    BattleHud_SendWidgetCommand(0x12, 0U, 0, 3, 0);
    BattleHud_SendWidgetCommand(0x12, 0U, 0, 1, 0);
    BattleHud_SendWidgetCommand(0x12, 0U, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(0x12, 0U, 0, 0xA, 0);
}

extern s32 BattleHud_TestWidgetFlags(u8, u8, u8, u8);
void BattleHud_HideTrainerDialogue(void) {
    if (BattleHud_TestWidgetFlags(0x11, 0, 0, 1) == 0) {
        BattleHud_SendWidgetCommand(0x11, 0U, 0, 4, 3);
        BattleHud_SendWidgetCommand(0x12, 0U, 0, 4, 3);
    }
}

void BattleHud_ShowBattleText(void *arg0) {
    BattleHud_SendWidgetCommand(0x10, 0U, 0, 8, (s32) (*(u8 *)((u8 *)(arg0) + (0x181))));
    BattleHud_SendWidgetCommand(0x10, 0U, 0, 3, 0);
    BattleHud_SendWidgetCommand(0x10, 0U, 0, 0xA, 0);
}

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
s32 BattleHud_HideBattleText(void) {
    s32 result = 0;
    if (BattleHud_TestWidgetFlags(0x10, 0, 0, 1) == 0) {
        BattleHud_SendWidgetCommand(0x10, 0U, 0, 4, 3);
        result = 1;
    }
    return result;
}

void BattleSnapshot_UpdateDisplay(void) {
    if (sActiveSnapshotFlags & 1) {
        if (sActiveTextStartDelay == -1)
            *(s16 *)(sActiveSnapshot + 498) = 0;
        if (sActiveDialogueStartDelay == -1)
            *(s16 *)(sActiveSnapshot + 634) = 0;
    }
    if (sActiveDialogueDuration != 0 && sActiveTextLineCount < 2 && sActiveDialogueStartDelay != -2) {
        if (BattleSnapshot_StepDelayTimer(sActiveSnapshotDuration, (s16 *)(sActiveSnapshot + 634), (u16 *)(sActiveSnapshot + 636))) {
            if (BattleHud_TestWidgetFlags(17, 0, 0, 1)) {
                BattleHud_ShowTrainerDialogue(D_84199F74 + 2);
                BattleAnnouncer_FlushTextBlock(sActiveSnapshotTextBlock);
                *(u16 *)D_84199F74 = 0;
            }
        } else {
            BattleHud_HideTrainerDialogue();
        }
        BattleHud_HideBattleText();
        return;
    }
    if (*(u16 *)D_84199F74) {
        if (BattleSnapshot_StepDelayTimer(sActiveSnapshotDuration, (s16 *)(sActiveSnapshotTextBlock + 394), (u16 *)(sActiveSnapshot + 500))) {
            if (BattleHud_TestWidgetFlags(16, 0, 0, 1)) {
                BattleHud_ShowBattleText(sActiveSnapshotTextBlock);
                BattleAnnouncer_FlushTextBlock(sActiveSnapshotTextBlock);
                if (sActiveDialogueStartDelay >= -1)
                    sActiveDialogueDuration = 0;
                else
                    sWaitTrainerDialogueAfterText = 1;
            }
        } else {
            BattleHud_HideBattleText();
        }
        BattleHud_HideTrainerDialogue();
        return;
    }
    if (BattleHud_HideBattleText() && sActiveDialogueStartDelay == -2) {
        *(s16 *)(sActiveSnapshot + 634) = 0;
        sActiveTextLineCount = 0;
    }
    BattleHud_HideTrainerDialogue();
}

// PORT: typed with the shared host layouts. The local N64 views (a `void *name` in both) put every later field 4 bytes
// late on a 64-bit host: the status written here landed in dvs, so the HP panel kept "Nm" after e.g. Zap Cannon's
// paralysis until the next panel refresh.
void BattleSnapshot_ApplySideChanges(u8 *arg0) {
    struct BattleSnapshotState *snapshot = (struct BattleSnapshotState *)arg0;
    struct BattleSnapshotDisplayState *display = (struct BattleSnapshotDisplayState *)sSideDisplayStates;
    u8 i;
    struct BattleSnapshotSideChange *change;
    struct BattleSnapshotDisplayState *state;
    u8 *events = arg0 + 104;

    for (i = 0; i < 2; i++) {
        change = &snapshot->changes[i];
        if (change->timer != 0) {
            state = &display[i];
            switch (change->kind) {
            case 1:
            case 2:
            case 3:
                state->value += change->delta;
                change->delta = 0.0f;
                if (change->delta == 0.0) {
                    state->value = (f32)Battle_RoundFloatHalfUp(state->value);
                }
                break;
            case 4:
                sBattleActivePartyMons[i] = (u8 *)sBattleTeams[i] + (u16)change->delta * 88 + 24;
                Port_EnhSentOut(i, (u16)change->delta); // PORT: summary cards (src/port/enhancements)
                state->name = change->name;
                state->value = change->value;
                state->dvs = change->dvs;
                state->species = change->species;
                state->maximum = change->maximum;
                state->status = change->status;
                break;
            }
            change->timer = 0;
        }
        if (snapshot->statuses[i].timer != 0) {
            display[i].status = snapshot->statuses[i].value;
        }
    }
    if (*(u16 *)(events + 396) > 0) {
        BattleAnnouncer_FlushTextBlock(events);
    }
    snapshot->duration = 0;
}

void BattleSnapshot_FlushAllImmediate(void) {
    u8 *destination = sActiveSnapshot;
    while (sBattleSnapshotQueue[0x4D81] != sBattleSnapshotQueue[0x4D80]) {
        BattleSnapshot_ApplySideChanges(destination);
        sBattleSnapshotQueue[0x4D80]++;
        if (sBattleSnapshotQueue[0x4D80] >= 0x1E) {
            sBattleSnapshotQueue[0x4D80] = 0;
        }
        *(Copy84137BD4 *)destination = *(Copy84137BD4 *)&sBattleSnapshotQueue[sBattleSnapshotQueue[0x4D80] * 0x280];
        Port_BattleRecordShown(sBattleSnapshotQueue[0x4D80]); // PORT: LZ's shiny choice beside its DVs
    }
    BattleSnapshot_ApplySideChanges(destination);
}

extern void BattleSnapshot_SetCurrentHitResult(s32); extern u8 sActiveSnapshotFlags; extern u8 sMetronomeExcludedMoves[];
void BattleSnapshot_ClearFrameFlags(void) {
    u8 *addr = &sActiveSnapshotFlags;
    u8 flags;

    flags = *addr;
    if (flags & 1) {
        flags = *addr;
        flags &= 0xFFFE;
        *addr = flags;
    }
    flags = *addr;
    if (flags & 2) {
        flags &= 0xFFFD;
    }
    *addr = flags;
    if (flags & 4) {
        flags &= 0xFFFB;
        *addr = flags;
    }
}

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleHud_RestoreBattleHpBox(u8 arg0) {
    if (*(f32 *)(sSide0DisplayedHp + arg0 * 24) > 0.0f) {
        BattleHud_SendWidgetCommand(1, arg0, 0, 2, 0);
        BattleHud_SendWidgetCommand(1, arg0, 0, 0xF, 0);
        if (sBattleMidTurnSwitchFlag == 0 || sSideSelectionStates[arg0].kind != 5) {
            BattleHud_SendWidgetCommand(1, arg0, 0, 0xA, 0);
        }
    }
}

void Audio_PlayBattleSfx(s32, s32, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

void BattleSnapshot_FlushAndWait(void) {
    if (M2C_FIELD(sBattleSnapshotQueue, u8 *, 0x4D80) != M2C_FIELD(sBattleSnapshotQueue, u8 *, 0x4D81)) {
        if (sBattlePhase == 3) {
            BattleHud_RestoreBattleHpBox(0U);
            BattleHud_RestoreBattleHpBox(1U);
            if ((sSideSelectionStates[0].kind == 5) || (sSideSelectionStates[1].kind == 5)) {
                BattleHud_SendWidgetCommand(0x17, 0U, 0, 7, 1);
                BattleHud_SendWidgetCommand(0x17, 0U, 0, 0xB, 4);
            } else {
                BattleHud_SendWidgetCommand(0x17, 0U, 0, 7, 0);
                BattleHud_SendWidgetCommand(0x17, 0U, 0, 0xB, 2);
            }
            BattleHud_SendWidgetCommand(0x17, 0U, 0, 4, 4);
            Audio_PlayBattleSfx(0x27, 0, 0);
        }
        sBattlePhase = 2;
        BattleThread_WaitSyncMessage();
    }
}

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleHud_ShowSelectionMenu(u8 arg0) {
    BattleHud_SendWidgetCommand(0, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(1, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(2, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(3, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(4, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(5, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(6, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(7, arg0, 0, 1, 0);
    BattleHud_SendWidgetCommand(8, arg0, 0, 1, sSideSelectionStates[arg0].kind != 1);
    BattleHud_SendWidgetCommand(0, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(1, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(2, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(3, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(4, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(5, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(6, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(7, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(8, arg0, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(0, arg0, 0, 0xA, 0);
    BattleHud_SendWidgetCommand(1, arg0, 0, 0xA, 1);
    BattleHud_SendWidgetCommand(2, arg0, 0, 0xA, 2);
    BattleHud_SendWidgetCommand(3, arg0, 0, 0xA, 3);
    BattleHud_SendWidgetCommand(0, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(1, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(2, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(3, arg0, 0, 4, 4);
    switch (sSideSelectionStates[arg0].kind) {
    case 1:
        BattleHud_SendWidgetCommand(4, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(5, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(6, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(4, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(5, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(6, arg0, 0, 4, 4);
        break;
    case 2:
    case 5:
        BattleHud_SendWidgetCommand(7, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(8, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
        break;
    }
    if (*(f32 *)(sSide0DisplayedHp + (arg0 * 24)) > 0.0f) {
        BattleHud_SendWidgetCommand(1, arg0, 0, 5, 0x10);
        BattleHud_SendWidgetCommand(2, arg0, 0, 5, 0x10);
    } else {
        BattleHud_SendWidgetCommand(1, arg0, 0, 4, 0x10);
        BattleHud_SendWidgetCommand(2, arg0, 0, 4, 0x10);
    }
}

void BattleHud_SlideOutBattleHpBox(u8 arg0) {
    BattleHud_SendWidgetCommand(1, arg0, 0, 0xB, 0);
    BattleHud_SendWidgetCommand(1, arg0, 0, 4, 4);
}

extern s32 sBattleSceneRenderEnabled;
extern void Announcer_SetBattleTimerProgress(s32, s32);
extern void Announcer_UpdateBattleState(s32);
extern void Audio_PlayBattleSfx(s32, s32, s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void func_841383B4(u8 arg0, u8 arg1, u8 arg2) {
    s32 i;
    sSideSelectionStates[0].phase = arg0; sSideSelectionStates[0].kind = arg0;
    sSideSelectionStates[1].phase = arg1; sSideSelectionStates[1].kind = arg1;
    sBattleMidTurnSwitchFlag = arg2; sBattlePhase = 4;
    Announcer_SetBattleTimerProgress(*(u16 *)(((u8 *)&D_8419A008) + 0xE), *(u16 *)(((u8 *)&D_8419A008) + 0x10));
    if (sBattleSceneRenderEnabled != 0) Announcer_UpdateBattleState(1);
    i = 0;
    do { BattleHud_SlideOutBattleHpBox((u8)i); i++; } while (i != 2);
    if ((sBattleDemoMode[0] == 0 || sBattleCompletedSelections != 0) && arg2 == 0) {
        if (sSideSelectionStates[0].kind == 5 || sSideSelectionStates[1].kind == 5) BattleHud_SendWidgetCommand(0x17, 0, 0, 7, 2);
        else BattleHud_SendWidgetCommand(0x17, 0, 0, 7, 0);
        BattleHud_SendWidgetCommand(0x17, 0, 0, 10, 0);
        BattleHud_SendWidgetCommand(0x17, 0, 0, 4, 4);
        Audio_PlayBattleSfx(0x26, 0, 0);
    }
    BattleThread_WaitSyncMessage();
}

// PORT: typed with the host display layout (the N64 view held `void *ptr`, which moved every field and the 24-byte
// stride on a 64-bit host); the nickname is kept as a handle like BattleSnapshot_SetSideChange's.
void BattleHud_InitSideDisplayState(u8 arg0, u8 *arg1) {
    struct BattleSnapshotDisplayState *record = (struct BattleSnapshotDisplayState *)sSideDisplayStates + arg0;
    record->name = Port_PtrToHandle(arg1 + 0x34);
    record->value = *(u16 *)(arg1 + 0x26);
    record->maximum = *(u16 *)(arg1 + 0x28);
    record->status = arg1[0x24];
    record->dvs = *(u16 *)(arg1 + 0x16);
    record->species = arg1[0];
    record->level = arg1[0x1D];
}

void BattleReplay_RecordChoice(u8 arg0, u8 arg1) {
    // PORT: the battle block is a host struct (6AA80.h); its byte buffer is unk_9D8
    if (sBattleSelectionCount < 0x67) {
        u8 field = (((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8 + sBattleSelectionCount)[4];
        u8 high = arg1 << 4;
        (((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8 + sBattleSelectionCount)[4] = arg0 ? ((field & 0xF0) | (arg1 & 0xF)) : ((field & 0xF) | high);
    }
}

s32 BattleReplay_ReadChoice(u8 arg0) {
    s32 selected;
    s32 result;
    u8 packed;
    result = sBattleSelectionCount;
    if (Port_ReplaySteer_Commands() > 0) { // PORT: a Showdown replay's commands, past the record's 103 too
        return Port_ReplaySteer_Command(arg0, result, result < 0x67 ? (arg0 ? ((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[result + 4] & 0xF : ((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[result + 4] >> 4) : result);
    }
    if (result < 0x67) {
        packed = ((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[result + 4]; // PORT: typed
        if (arg0) {
            selected = (unsigned int) (packed & 0xF);
        } else {
            selected = (packed & 0xF0) >> 4;
        }
        result = selected & 0xFF;
        return result;
    }
    return result; // PORT: v0 still holds sBattleSelectionCount
}


void func_84138658(void) {
    extern u8 sSideDisplayStates[];
    extern s32 Port_MoveIsLegal(s32, s32, s32);
    s32 side;
    s32 i;
    s32 j;
    u8 half;
    u8 bit;
    u8 *mask_byte;

    for (side = 0; side < 2; side = (side + 1) & 0xFF) {
        u8 *flag = sSideDisplayStates + side * 24;
        // FAKE: `side | 0` blocks common-subexpression merging with `flag`,
        // whose address arithmetic is identical. Without it the function
        // scores 2939.
        u8 *mask = sSideDisplayStates + (side | 0) * 24;

        flag[16] = 0;
        for (i = 0; i < 6; i = (i + 1) & 0xFF) {
            mask_byte = mask + i;
            mask_byte[17] = 0;
        }
        for (i = 0; i < ((u8 *)sBattleTeams[side])[7]; i = (i + 1) & 0xFF) {
            for (j = 0; j < 4; j = (j + 1) & 0xFF) {
                u8 *row = (u8 *)sBattleTeams[side] + i * 88 + 24;
                if (*(row + j + 2) == 0)
                    break;
                // PORT: the game's check plus Gen II PCNY event moves and Smeargle's Baton Pass (legal_moves.c)
                if (Port_MoveIsLegal(row[0], *(row + j + 2), row[29]) == 0) {
                    // FAKE: `i << 0` is an arithmetic nop that keeps a separate
                    // copy of i for the divide and modulo pair. Without it the
                    // function scores 148.
                    s32 k = i << 0;
                    half = k / 2;
                    bit = (k % 2) * 4;
                    *(mask + 17 + half) |= 1 << (bit + j);
                }
            }
        }
        for (i = 0; i < 6; i = (i + 1) & 0xFF) {
            mask_byte = mask + i;
            if (mask_byte[17] != 0)
                flag[16] = 1;
        }
    }
}

s32 BattleSelection_IsAllowedPartnerSlot(u8 arg0, u8 arg1) {
    u8 *ptr = sBattleTeams[arg0];

    if (ptr[0x12] != 0) {
        if (ptr[0xA] < ptr[3]) {
            return arg1 >= ptr[3];
        }
        return arg1 < ptr[3];
    }
    return 1;
}

s32 Battle_HasMoveWithPp(u8 arg0) {
    u8 *ptr = sBattleActiveMons[arg0];

    if (ptr[5] == 0) {
        return 0;
    }
    if ((ptr[9] & 0x3F) > 0) {
        return 1;
    }
    if (ptr[6] == 0) {
        return 0;
    }
    if ((ptr[0xA] & 0x3F) > 0) {
        return 1;
    }
    if (ptr[7] == 0) {
        return 0;
    }
    if ((ptr[0xB] & 0x3F) > 0) {
        return 1;
    }
    if (ptr[8] == 0) {
        return 0;
    }
    if ((ptr[0xC] & 0x3F) > 0) {
        return 1;
    }
    return 0;
}

s32 Battle_HasUsableMove(u8 arg0) {
    s32 result = 0;
    u8 *base = sBattleActiveMons[arg0];
    u8 *ptr = base;
    while (result != 4) {
        if (ptr[5] == 0) return 0;
        if ((ptr[9] & 0x3F) > 0 && ptr[5] != base[0x25]) return 1;
        result += 2;
        if (ptr[6] == 0) return 0;
        if ((ptr[0xA] & 0x3F) > 0 && ptr[6] != base[0x25]) return 1;
        ptr += 2;
    }
    return 0;
}

extern void BattleSelection_ShowChoiceError(u8, u8);
extern void Audio_PlayCue(s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_ShowChoiceError(u8 arg0, u8 arg1) {
    switch (sSideSelectionStates[arg0].phase) {
    case 2:
    case 5:
        BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
        break;
    case 3:
        BattleHud_SendWidgetCommand(9, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(19, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(9, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(19, arg0, 0, 4, 4);
        break;
    case 4:
        BattleHud_SendWidgetCommand(10, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(10, arg0, 0, 4, 4);
        break;
    case 6:
        if (((u8 *)sBattleTeams[arg0])[2] == 1) {
            if (((u8 *)sBattleTeams[arg0])[8] >= 4) {
                BattleHud_SendWidgetCommand(12, arg0, 0, 11, 0);
                BattleHud_SendWidgetCommand(12, arg0, 0, 4, 4);
            } else {
                BattleHud_SendWidgetCommand(11, arg0, 0, 11, 0);
                BattleHud_SendWidgetCommand(11, arg0, 0, 4, 4);
            }
        } else {
            BattleHud_SendWidgetCommand(11, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(11, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(11, arg0, 1, 11, 0);
            BattleHud_SendWidgetCommand(11, arg0, 1, 4, 4);
        }
        BattleHud_SendWidgetCommand(20, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(20, arg0, 0, 4, 4);
        break;
    case 7:
        BattleHud_SendWidgetCommand(13, arg0, 0, 11, 0);
        BattleHud_SendWidgetCommand(13, arg0, 0, 4, 4);
        break;
    }
    BattleHud_SendWidgetCommand(15, arg0, 0, 7, arg1);
    BattleHud_SendWidgetCommand(15, arg0, 0, 10, 0);
    BattleHud_SendWidgetCommand(15, arg0, 0, 4, 4);
    Audio_PlayCue(5);
    sSideSelectionStates[arg0].phase = 9;
}

extern s32 BattleHud_GetWidgetValue(u8, u8, u8);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleSelection_DismissChoiceError(u8 arg0) {
    BattleHud_SendWidgetCommand(7, arg0, 0, 10, 0);
    BattleHud_SendWidgetCommand(8, arg0, 0, 10, 0);
    BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(0xF, arg0, 0, 0xB, 0);
    BattleHud_SendWidgetCommand(0xF, arg0, 0, 4, 4);
    switch (BattleHud_GetWidgetValue(0xF, arg0, 0)) {
    case 0:
    case 1:
        sSideSelectionStates[arg0].phase = 2;
        break;
    case 2:
    case 4:
    case 5:
    case 6:
        sSideSelectionStates[arg0].phase = 5;
        break;
    }
}

void BattleSelection_ConfirmChoice(u8 side, u8 selection) {
    extern void Port_XcheckPartyChoice(unsigned);
    Port_XcheckPartyChoice(side);
    switch (sSideSelectionStates[side].phase) {
    case 2:
    case 5:
        BattleHud_SendWidgetCommand(7, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(8, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(7, side, 0, 4, 4);
        BattleHud_SendWidgetCommand(8, side, 0, 4, 4);
        break;
    case 3:
        BattleHud_SendWidgetCommand(9, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(19, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(9, side, 0, 4, 4);
        BattleHud_SendWidgetCommand(19, side, 0, 4, 4);
        break;
    case 4:
        BattleHud_SendWidgetCommand(10, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(10, side, 0, 4, 4);
        break;
    case 6:
        if (((u8 *)sBattleTeams[side])[2] == 1) {
            if (((u8 *)sBattleTeams[side])[8] >= 4) {
                BattleHud_SendWidgetCommand(12, side, 0, 11, 0);
                BattleHud_SendWidgetCommand(12, side, 0, 4, 4);
            } else {
                BattleHud_SendWidgetCommand(11, side, 0, 11, 0);
                BattleHud_SendWidgetCommand(11, side, 0, 4, 4);
            }
        } else {
            BattleHud_SendWidgetCommand(11, side, 0, 11, 0);
            BattleHud_SendWidgetCommand(11, side, 0, 4, 4);
            BattleHud_SendWidgetCommand(11, side, 1, 11, 0);
            BattleHud_SendWidgetCommand(11, side, 1, 4, 4);
        }
        BattleHud_SendWidgetCommand(20, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(20, side, 0, 4, 4);
        break;
    case 7:
        BattleHud_SendWidgetCommand(13, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(13, side, 0, 4, 4);
        break;
    }
    if (BattleHud_TestWidgetFlags(22, side, 0, 1) == 0) {
        BattleHud_SendWidgetCommand(22, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(22, side, 0, 4, 4);
    }
    if (sBattleDemoMode[0] == 0) {
        Audio_PlayCue(2);
    }
    ((u8 *)sBattleTeams[side])[0] = selection;
    sSideSelectionStates[side].phase = 11;
    sSideSelectionStates[side].active = 0;
}

extern void BattleSelection_ConfirmChoice(u8, u8);
void BattleSelection_ConfirmStruggle(u8 arg0) {
    s32 i;
    u8 *p;

    for (i = 0; i != 4; i++) {
        p = sBattleActiveMons[arg0] + i;
        if ((p[5] != 0) && ((p[9] & 0x3F) == 0)) {
            BattleSelection_ConfirmChoice(arg0, i);
        }
    }
    BattleSelection_ConfirmChoice(arg0, 0);
}

extern void BattleSelection_ConfirmChoice(u8, u8);
void BattleSelection_ConfirmFirstUsableMove(u8 arg0) {
    u8 index = arg0;
    u8 *base = sBattleActiveMons[index];
    s32 i;
    for (i = 0; i < 4; i++) {
        u8 *ptr = base + i;
        if (ptr[5] != 0 && ptr[5] != base[0x25] && (ptr[9] & 0x3F) > 0) {
            BattleSelection_ConfirmChoice(index, i);
            return;
        }
    }
}

extern void Audio_PlayCue(s32);

void BattleSelection_CancelConfirmedChoice(u8 arg0) {
    switch (sSideSelectionStates[arg0].kind) {
        case 1:
            BattleHud_SendWidgetCommand(4, arg0, 0, 13, 0);
            BattleHud_SendWidgetCommand(5, arg0, 0, 13, 0);
            BattleHud_SendWidgetCommand(6, arg0, 0, 13, 0);
            BattleHud_SendWidgetCommand(4, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(5, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(6, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(7, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 15, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 15, 0);
            break;
        default:
            BattleHud_SendWidgetCommand(8, arg0, 0, 10, 0);
            break;
    }
    if (sBattleTimerFlags & 2) {
        BattleHud_SendWidgetCommand(22, arg0, 0, 10, 0);
        BattleHud_SendWidgetCommand(22, arg0, 0, 4, 4);
    }
    sSideSelectionStates[arg0].phase = sSideSelectionStates[arg0].kind;
    Audio_PlayCue(3);
}

extern void BattleSelection_ShowChoiceError(u8, u8);
extern void Audio_PlayCue(s32);
extern s32 Battle_HasUsableMove(u8 arg0);
extern void BattleSelection_ConfirmChoice(u8, u8);
extern void BattleSelection_ConfirmStruggle(u8);
void BattleSelection_HandleMoveChoice(u8 arg0, u8 arg1) {
    if (Battle_HasUsableMove(arg0) != 0) {
        if (sBattleActiveMons[arg0][arg1 + 5] == 0) {
            Audio_PlayCue(5);
        } else if ((sBattleActiveMons[arg0][arg1 + 9] & 0x3F) == 0) {
            BattleSelection_ShowChoiceError(arg0, 0);
        } else if (sBattleActiveMons[arg0][arg1 + 5] == sBattleActiveMons[arg0][0x25]) {
            BattleSelection_ShowChoiceError(arg0, 1);
        } else {
            BattleSelection_ConfirmChoice(arg0, arg1);
        }
    } else {
        if (sBattleActiveMons[arg0][arg1 + 5] == 0) {
            Audio_PlayCue(5);
        } else {
            BattleSelection_ConfirmStruggle(arg0);
        }
    }
}

void BattleSelection_HandlePartyChoice(u8 arg0, u8 arg1) {
    if (arg1 >= ((u8 *)sBattleTeams[arg0])[8]) {
        Audio_PlayCue(5);
        return;
    }
    if (*(u16 *)((u8 *)sBattleTeams[arg0] + (u32)arg1 * 88 + 62) == 0) {
        BattleSelection_ShowChoiceError(arg0, 2);
        return;
    }
    if (arg1 == ((u8 *)sBattleTeams[arg0])[10]) {
        BattleSelection_ShowChoiceError(arg0, 5);
        return;
    }
    /* sBattleActiveMon1 names slot 1 of the two-pointer record table. */
    if (sSideSelectionStates[arg0].kind != 5 && (sBattleActiveMons[1 - arg0][17] & 0x80) /* PORT: the other side */ != 0) {
        BattleSelection_ShowChoiceError(arg0, 4);
        return;
    }
    if (sSideSelectionStates[arg0].kind != 5 && PortRule_TrapKeepsIn(arg0, sBattleActiveMons[arg0][27])) { // PORT: rule: Wrap and similar moves
        BattleSelection_ShowChoiceError(arg0, 4);
        return;
    }
    if (BattleSelection_IsAllowedPartnerSlot(arg0, arg1) == 0) {
        BattleSelection_ShowChoiceError(arg0, 6);
    } else {
        BattleSelection_ConfirmChoice(arg0, arg1 + 4);
    }
}

void BattleSelection_ConfirmFirstHealthyMon(u8 arg0) {
    u8 *base = sBattleTeams[arg0];
    s32 i;
    for (i = 0; i < base[8]; i++) {
        u8 *ptr = base + i * 0x58;
        if (ptr[0x18] != 0 && *(u16 *)(ptr + 0x3E) > 0 && i != base[0xA]) {
            BattleSelection_ConfirmChoice(arg0, (u8)(i + 4));
            return;
        }
    }
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleSelection_EnterSubMenu(u8 arg0, u8 arg1) {
    u8 index = arg0;
    Audio_PlayCue(2);
    sSideSelectionStates[index].phase = arg1;
    BattleHud_SendWidgetCommand(4, index, 0, 0xC, 0);
    BattleHud_SendWidgetCommand(5, index, 0, 0xC, 0);
    BattleHud_SendWidgetCommand(6, index, 0, 0xC, 0);
    BattleHud_SendWidgetCommand(7, index, 0, 0xA, 2);
    BattleHud_SendWidgetCommand(8, index, 0, 0xA, 2);
    BattleHud_SendWidgetCommand(4, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(5, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(6, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(7, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(8, index, 0, 4, 4);
}

void BattleSelection_ReturnToMainMenu(u8 arg0, u8 arg1) {
    switch (sSideSelectionStates[arg0].phase) {
        case 2:
        case 5:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
            break;
        case 3:
            BattleHud_SendWidgetCommand(9, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(9, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(19, arg0, 0, 11, 0);
            break;
        case 4:
            BattleHud_SendWidgetCommand(10, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(10, arg0, 0, 4, 4);
            break;
        case 6:
            if (((u8 *)sBattleTeams[arg0])[2] == 1) {
                if (((u8 *)sBattleTeams[arg0])[8] >= 4) {
                    BattleHud_SendWidgetCommand(12, arg0, 0, 11, 0);
                } else {
                    BattleHud_SendWidgetCommand(11, arg0, 0, 11, 0);
                }
            } else {
                BattleHud_SendWidgetCommand(11, arg0, 0, 11, 0);
                BattleHud_SendWidgetCommand(11, arg0, 1, 11, 0);
            }
            BattleHud_SendWidgetCommand(20, arg0, 0, 11, 0);
            break;
        case 7:
            BattleHud_SendWidgetCommand(13, arg0, 0, 11, 0);
            break;
    }
    BattleHud_SendWidgetCommand(4, arg0, 0, 13, 2);
    BattleHud_SendWidgetCommand(5, arg0, 0, 13, 2);
    BattleHud_SendWidgetCommand(6, arg0, 0, 13, 2);
    BattleHud_SendWidgetCommand(4, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(5, arg0, 0, 4, 4);
    BattleHud_SendWidgetCommand(6, arg0, 0, 4, 4);
    Audio_PlayCue(3);
    sSideSelectionStates[arg0].phase = arg1;
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleSelection_OpenQuitDialog(u8 arg0) {
    if (*(&sSide1MenuPhase + -(arg0 * 24)) != 8) {
        sSideSelectionStates[arg0].phase = 8;
        Audio_PlayCue(2);
        BattleHud_SendWidgetCommand(4, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(5, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(6, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(4, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(5, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(6, arg0, 0, 4, 4);
        BattleHud_SendWidgetCommand(0xE, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(0xE, arg0, 0, 4, 4);
    }
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
void BattleSelection_CloseQuitDialog(u8 arg0) {
    u8 index = arg0;
    sSideSelectionStates[index].phase = 1;
    Audio_PlayCue(3);
    BattleHud_SendWidgetCommand(4, index, 0, 0xA, 0);
    BattleHud_SendWidgetCommand(5, index, 0, 0xA, 0);
    BattleHud_SendWidgetCommand(6, index, 0, 0xA, 0);
    BattleHud_SendWidgetCommand(4, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(5, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(6, index, 0, 4, 4);
    BattleHud_SendWidgetCommand(0xE, index, 0, 0xB, 0);
    BattleHud_SendWidgetCommand(0xE, index, 0, 4, 4);
}

extern void BattleSelection_OpenQuitDialog(u8);
extern void BattleSelection_EnterSubMenu(u8,u8);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_HandleMainMenuInput(s32 arg0) {
    u8 *data; s32 flags;
    data = sSideSelectionStates[arg0].inputs[sSideSelectionStates[arg0].selected]; // PORT: typed (N64 24-byte stride)
    // PORT: this read sat inside the comment above, so flags was never set and the command menu ignored A, B and Z
    flags = ((ControllerState *)data)->buttonsPressed;
    if (flags & 0x8000) BattleSelection_EnterSubMenu(arg0, 2); else if (flags & 0x4000) BattleSelection_EnterSubMenu(arg0, 5); else if (flags & 0x1000) BattleSelection_OpenQuitDialog(arg0);
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_ShowMoveOverlay(u8 arg0) {
    switch (sSideSelectionStates[arg0].phase) {
        case 2:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(9, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(9, arg0, 0, 5, 6);
            BattleHud_SendWidgetCommand(19, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(19, arg0, 0, 5, 6);
            Audio_PlayCue(8);
            break;
        case 4:
            BattleHud_SendWidgetCommand(10, arg0, 0, 4, 1);
            BattleHud_SendWidgetCommand(9, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(9, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(9, arg0, 0, 5, 3);
            BattleHud_SendWidgetCommand(19, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(19, arg0, 0, 5, 3);
            break;
    }
    sSideSelectionStates[arg0].phase = 3;
}

void BattleSelection_ShowMoveDetail(u8 arg0, u8 arg1) {
    if (((u8 *)sBattleActiveMons[(u32)arg0])[(u32)arg1 + 5] == 0) {
        return;
    }
    switch (sSideSelectionStates[arg0].phase) {
        case 2:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(10, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(10, arg0, 0, 4, 6);
            Audio_PlayCue(8);
            break;
        case 3:
            BattleHud_SendWidgetCommand(9, arg0, 0, 4, 3);
            BattleHud_SendWidgetCommand(9, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(19, arg0, 0, 4, 3);
            BattleHud_SendWidgetCommand(19, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(10, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(10, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(10, arg0, 0, 5, 3);
            Audio_PlayCue(8);
            break;
    }
    sSideSelectionStates[arg0].phase = 4;
    BattleHud_SendWidgetCommand(10, arg0, 0, 7, arg1);
}

extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_CloseMoveInspect(u8 arg0) {
    switch (sSideSelectionStates[arg0].phase) {
    case 3:
        BattleHud_SendWidgetCommand(7,arg0,0,10,0);
        BattleHud_SendWidgetCommand(8,arg0,0,10,0);
        BattleHud_SendWidgetCommand(7,arg0,0,5,4);
        BattleHud_SendWidgetCommand(8,arg0,0,5,4);
        BattleHud_SendWidgetCommand(9,arg0,0,11,0);
        BattleHud_SendWidgetCommand(9,arg0,0,5,4);
        BattleHud_SendWidgetCommand(9,arg0,0,4,2);
        BattleHud_SendWidgetCommand(19,arg0,0,11,0);
        BattleHud_SendWidgetCommand(19,arg0,0,5,4);
        break;
    case 4:
        BattleHud_SendWidgetCommand(7,arg0,0,10,0);
        BattleHud_SendWidgetCommand(8,arg0,0,10,0);
        BattleHud_SendWidgetCommand(7,arg0,0,4,4);
        BattleHud_SendWidgetCommand(8,arg0,0,4,4);
        BattleHud_SendWidgetCommand(10,arg0,0,11,0);
        BattleHud_SendWidgetCommand(10,arg0,0,4,4);
        break;
    }
    sSideSelectionStates[arg0].phase = 2;
}

extern void BattleSelection_ShowMoveDetail(u8, u8);
extern void BattleSelection_ShowMoveOverlay(u8);
extern void BattleSelection_HandleMoveChoice(u8 arg0, u8 arg1);
extern void BattleSelection_ReturnToMainMenu(u8, u8);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_HandleMoveInput(u8 arg0) {
    u8 *data = sSideSelectionStates[arg0].inputs[sSideSelectionStates[arg0].selected];
    if (*(u16 *)(data + 6) & 0x800) BattleSelection_ShowMoveDetail(arg0, 0);
    else if (*(u16 *)(data + 6) & 0x100) BattleSelection_ShowMoveDetail(arg0, 1);
    else if (*(u16 *)(data + 6) & 0x400) BattleSelection_ShowMoveDetail(arg0, 2);
    else if (*(u16 *)(data + 6) & 0x200) BattleSelection_ShowMoveDetail(arg0, 3);
    else if (*(u16 *)(data + 6) & 0x10) BattleSelection_ShowMoveOverlay(arg0);
    else BattleSelection_CloseMoveInspect(arg0);
    if (*(u16 *)(data + 8) & 0x20) {
        if (sSideSelectionStates[arg0].kind < 2) BattleSelection_ReturnToMainMenu(arg0, 1);
    } else if (*(u16 *)(data + 8) & 8) BattleSelection_HandleMoveChoice(arg0, 0);
    else if (*(u16 *)(data + 8) & 1) BattleSelection_HandleMoveChoice(arg0, 1);
    else if (*(u16 *)(data + 8) & 4) BattleSelection_HandleMoveChoice(arg0, 2);
    else if (*(u16 *)(data + 8) & 2) BattleSelection_HandleMoveChoice(arg0, 3);
}

void BattleSelection_ShowRosterOverlay(u8 side, u8 partition, u8 element) {
    switch (sSideSelectionStates[side].phase) {
    case 5:
        BattleHud_SendWidgetCommand(7, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(8, side, 0, 11, 0);
        BattleHud_SendWidgetCommand(7, side, 0, 5, 4);
        BattleHud_SendWidgetCommand(8, side, 0, 5, 4);
        BattleHud_SendWidgetCommand(element, side, partition, 10, 0);
        BattleHud_SendWidgetCommand(element, side, partition, 5, 6);
        BattleHud_SendWidgetCommand(20, side, 0, 10, 0);
        BattleHud_SendWidgetCommand(20, side, 0, 5, 6);
        Audio_PlayCue(8);
        break;
    case 7:
        BattleHud_SendWidgetCommand(13, side, partition, 4, 1);
        BattleHud_SendWidgetCommand(element, side, partition, 1, 0);
        BattleHud_SendWidgetCommand(element, side, partition, 3, 0);
        BattleHud_SendWidgetCommand(element, side, partition, 5, 3);
        BattleHud_SendWidgetCommand(20, side, 0, 5, 3);
        BattleHud_SendWidgetCommand(20, side, 0, 3, 0);
        break;
    }
    sSideSelectionStates[side].phase = 6;
}

void BattleSelection_ShowDualRosterOverlay(u8 arg0) {
    switch (sSideSelectionStates[arg0].phase) {
        case 5:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(11, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(11, arg0, 0, 5, 6);
            BattleHud_SendWidgetCommand(11, arg0, 1, 10, 0);
            BattleHud_SendWidgetCommand(11, arg0, 1, 5, 6);
            BattleHud_SendWidgetCommand(20, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(20, arg0, 0, 5, 6);
            Audio_PlayCue(8);
            break;
        case 7:
            BattleHud_SendWidgetCommand(13, arg0, 0, 4, 1);
            BattleHud_SendWidgetCommand(11, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(11, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(11, arg0, 0, 5, 3);
            BattleHud_SendWidgetCommand(11, arg0, 1, 1, 0);
            BattleHud_SendWidgetCommand(11, arg0, 1, 3, 0);
            BattleHud_SendWidgetCommand(11, arg0, 1, 5, 3);
            BattleHud_SendWidgetCommand(20, arg0, 0, 5, 3);
            BattleHud_SendWidgetCommand(20, arg0, 0, 3, 0);
            break;
    }
    sSideSelectionStates[arg0].phase = 6;
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
// Close to BattleSelection_ShowCoopMonDetail; gated on arg2 being below byte 8 of sBattleTeams[arg0] instead of a
// per-slot flag, has no case 7, and case 6 starts with two calls whose first argument is arg3.
void BattleSelection_ShowPartyMonDetail(u8 arg0, u8 arg1, s8 arg2, u8 arg3) {
    if ((u8)arg2 < ((u8 *)sBattleTeams[arg0])[8]) {
        switch (sSideSelectionStates[arg0].phase) {
        case 5:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(13, arg0, 0, 8, arg1);
            BattleHud_SendWidgetCommand(13, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 4, 6);
            Audio_PlayCue(8);
            break;
        case 6:
            // FAKE: reading arg3 through its address reloads it from its stack slot for each
            // call; diff score 474 with plain arg3.
            BattleHud_SendWidgetCommand(*(u8 *)&arg3, arg0, 0, 4, 1);
            BattleHud_SendWidgetCommand(*(u8 *)&arg3, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(20, arg0, 0, 4, 3);
            BattleHud_SendWidgetCommand(20, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 8, arg1);
            BattleHud_SendWidgetCommand(13, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 5, 3);
            Audio_PlayCue(8);
            break;
        }
        sSideSelectionStates[arg0].phase = 7;
        BattleHud_SendWidgetCommand(13, arg0, 0, 7, *(u8 *)&arg2);
    }
}

extern void Audio_PlayCue(s32);
extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_ShowCoopMonDetail(u8 arg0, u8 arg1, u8 arg2) {
    /* Party records use an unsigned byte index and an 88-byte stride. */
    if (((u8 *)sBattleTeams[arg0])[(u32)arg2 * 88 + 24] != 0) {
        switch (sSideSelectionStates[arg0].phase) {
        case 5:
            BattleHud_SendWidgetCommand(7, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 4, 4);
            BattleHud_SendWidgetCommand(13, arg0, 0, 8, arg1);
            BattleHud_SendWidgetCommand(13, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 4, 6);
            Audio_PlayCue(8);
            break;
        case 6:
            BattleHud_SendWidgetCommand(11, arg0, 0, 4, 1);
            BattleHud_SendWidgetCommand(11, arg0, 1, 4, 1);
            BattleHud_SendWidgetCommand(11, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(11, arg0, 1, 9, 0);
            BattleHud_SendWidgetCommand(20, arg0, 0, 4, 3);
            BattleHud_SendWidgetCommand(20, arg0, 0, 9, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 8, arg1);
            BattleHud_SendWidgetCommand(13, arg0, 0, 1, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 3, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 5, 3);
            Audio_PlayCue(8);
            break;
        case 7:
            BattleHud_SendWidgetCommand(13, arg0, 0, 8, arg1);
            BattleHud_SendWidgetCommand(13, arg0, 0, 3, 0);
            break;
        }
        sSideSelectionStates[arg0].phase = 7;
        BattleHud_SendWidgetCommand(13, arg0, 0, 7, arg2);
    }
}

// FAKE: volatile makes each use of arg1 reload it from its stack home; diff score 784 without it.
void BattleSelection_CloseRosterInspect(u8 arg0, volatile u8 arg1) {
    switch (sSideSelectionStates[arg0].phase) {
        case 6:
            BattleHud_SendWidgetCommand(7, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(7, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(8, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(arg1, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(arg1, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(arg1, arg0, 0, 4, 2);
            BattleHud_SendWidgetCommand(20, arg0, 0, 11, 0);
            BattleHud_SendWidgetCommand(20, arg0, 0, 5, 4);
            BattleHud_SendWidgetCommand(20, arg0, 0, 4, 2);
            break;
        case 7:
            BattleHud_SendWidgetCommand(7, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(8, arg0, 0, 10, 0);
            BattleHud_SendWidgetCommand(13, arg0, 0, 11, 0);
            break;
    }
    sSideSelectionStates[arg0].phase = 5;
}

extern void BattleHud_SendWidgetCommand(u8, u8, u8, u8, s32);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_CloseDualRosterInspect(u8 arg0) {
    switch (sSideSelectionStates[arg0].phase) {
    case 6:
        BattleHud_SendWidgetCommand(7, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(8, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(7, arg0, 0, 5, 4);
        BattleHud_SendWidgetCommand(8, arg0, 0, 5, 4);
        BattleHud_SendWidgetCommand(0xB, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(0xB, arg0, 0, 5, 4);
        BattleHud_SendWidgetCommand(0xB, arg0, 0, 4, 2);
        BattleHud_SendWidgetCommand(0xB, arg0, 1, 0xB, 0);
        BattleHud_SendWidgetCommand(0xB, arg0, 1, 5, 4);
        BattleHud_SendWidgetCommand(0xB, arg0, 1, 4, 2);
        BattleHud_SendWidgetCommand(0x14, arg0, 0, 0xB, 0);
        BattleHud_SendWidgetCommand(0x14, arg0, 0, 5, 4);
        BattleHud_SendWidgetCommand(0x14, arg0, 0, 4, 2);
        break;
    case 7:
        BattleHud_SendWidgetCommand(7, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(8, arg0, 0, 0xA, 0);
        BattleHud_SendWidgetCommand(0xD, arg0, 0, 0xB, 0);
        break;
    }
    sSideSelectionStates[arg0].phase = 5;
}

extern void BattleSelection_ShowRosterOverlay(u8, u8, u8);
void BattleSelection_HandleSmallRosterInput(u8 side) {
    u8 *record;
    record = sSideSelectionStates[side].inputs[0];
    if (*(u16 *)(record + 6) & 0x200)
        BattleSelection_ShowPartyMonDetail(side, 0, 0, 11);
    else if (*(u16 *)(record + 6) & 0x100)
        BattleSelection_ShowPartyMonDetail(side, 0, 2, 11);
    else if (*(u16 *)(record + 6) & 0x800)
        BattleSelection_ShowPartyMonDetail(side, 0, 1, 11);
    else if (*(u16 *)(record + 6) & 0x10)
        BattleSelection_ShowRosterOverlay(side, 0, 11);
    else
        BattleSelection_CloseRosterInspect(side, 11);
    if (*(u16 *)(record + 8) & 0x20) {
        if (sSideSelectionStates[side].kind < 2)
            BattleSelection_ReturnToMainMenu(side, 1);
    } else if (*(u16 *)(record + 8) & 2)
        BattleSelection_HandlePartyChoice(side, 0);
    else if (*(u16 *)(record + 8) & 8)
        BattleSelection_HandlePartyChoice(side, 1);
    else if (*(u16 *)(record + 8) & 1)
        BattleSelection_HandlePartyChoice(side, 2);
}

void BattleSelection_HandleLargeRosterInput(u8 side) {
    u8 *record = sSideSelectionStates[side].inputs[0];
    if (*(u16 *)(record + 6) & 0x800) {
        sSideSelectionStates[side].unk08 = 1;
    } else if (*(u16 *)(record + 6) & 0x400) {
        sSideSelectionStates[side].unk08 = 2;
    } else if (!(*(u16 *)(record + 6) & 0x300)) {
        sSideSelectionStates[side].unk08 = 0;
    }
    if (sSideSelectionStates[side].unk08 == 1) {
        if (*(u16 *)(record + 6) & 0x200)
            BattleSelection_ShowPartyMonDetail(side, 0, 0, 12);
        else if (*(u16 *)(record + 6) & 0x100)
            BattleSelection_ShowPartyMonDetail(side, 0, 2, 12);
        else if (*(u16 *)(record + 6) & 0x800)
            BattleSelection_ShowPartyMonDetail(side, 0, 1, 12);
    } else if (sSideSelectionStates[side].unk08 == 2) {
        if (*(u16 *)(record + 6) & 0x200)
            BattleSelection_ShowPartyMonDetail(side, 0, 3, 12);
        else if (*(u16 *)(record + 6) & 0x100)
            BattleSelection_ShowPartyMonDetail(side, 0, 5, 12);
        else if (*(u16 *)(record + 6) & 0x400)
            BattleSelection_ShowPartyMonDetail(side, 0, 4, 12);
    } else if (*(u16 *)(record + 6) & 0x10)
        BattleSelection_ShowRosterOverlay(side, 0, 12);
    else
        BattleSelection_CloseRosterInspect(side, 12);
    if (*(u16 *)(record + 8) & 0x20) {
        if (sSideSelectionStates[side].kind < 2)
            BattleSelection_ReturnToMainMenu(side, 1);
    } else if (*(u16 *)(record + 8) & 0x4000)
        BattleSelection_HandlePartyChoice(side, 0);
    else if (*(u16 *)(record + 8) & 2)
        BattleSelection_HandlePartyChoice(side, 1);
    else if (*(u16 *)(record + 8) & 8)
        BattleSelection_HandlePartyChoice(side, 2);
    else if (*(u16 *)(record + 8) & 0x8000)
        BattleSelection_HandlePartyChoice(side, 3);
    else if (*(u16 *)(record + 8) & 4)
        BattleSelection_HandlePartyChoice(side, 4);
    else if (*(u16 *)(record + 8) & 1)
        BattleSelection_HandlePartyChoice(side, 5);
}

extern u8 BattleHud_GetDetailPartnerSlot(u8);
void BattleSelection_HandleCoopRosterInput(u8 arg0) {
    u8 *records[2];
    u8 counts[2];
    u8 offsets[2];
    u8 index;

    index = BattleHud_GetDetailPartnerSlot(arg0);
    records[index] = sSideSelectionStates[arg0].inputs[0];
    records[(1 - index)] = sSideSelectionStates[arg0].inputs[1];
    offsets[index] = 0;
    offsets[(1 - index)] = ((u8 *)sBattleTeams[arg0])[3];
    counts[index] = ((u8 *)sBattleTeams[arg0])[3];
    counts[(1 - index)] = ((u8 *)sBattleTeams[arg0])[8] - ((u8 *)sBattleTeams[arg0])[3];
    if ((*(u16 *)(records[0] + 6) & 0x200) != 0 && counts[0] > 0) {
        BattleSelection_ShowCoopMonDetail(arg0, index, offsets[0]);
    } else if ((*(u16 *)(records[0] + 6) & 0x100) != 0 && counts[0] >= 3) {
        BattleSelection_ShowCoopMonDetail(arg0, index, offsets[0] + 2);
    } else if ((*(u16 *)(records[0] + 6) & 0x800) != 0 && counts[0] >= 2) {
        BattleSelection_ShowCoopMonDetail(arg0, index, offsets[0] + 1);
    } else if ((*(u16 *)(records[1] + 6) & 0x200) != 0 && counts[1] > 0) {
        BattleSelection_ShowCoopMonDetail(arg0, (1 - index), offsets[1]);
    } else if ((*(u16 *)(records[1] + 6) & 0x100) != 0 && counts[1] >= 3) {
        BattleSelection_ShowCoopMonDetail(arg0, (1 - index), offsets[1] + 2);
    } else if ((*(u16 *)(records[1] + 6) & 0x800) != 0 && counts[1] >= 2) {
        BattleSelection_ShowCoopMonDetail(arg0, (1 - index), offsets[1] + 1);
    } else if (((*(u16 *)(records[0] + 6)) | (*(u16 *)(records[1] + 6))) & 0x10) {
        BattleSelection_ShowDualRosterOverlay(arg0);
    } else {
        BattleSelection_CloseDualRosterInspect(arg0);
    }
    if (((*(u16 *)(records[0] + 8)) | (*(u16 *)(records[1] + 8))) & 0x20) {
        if (sSideSelectionStates[arg0].kind < 2) {
            Audio_PlayCue(3);
            BattleSelection_ReturnToMainMenu(arg0, 1);
        }
    } else if ((*(u16 *)(records[0] + 8) & 0x2) != 0 && counts[0] > 0) {
        BattleSelection_HandlePartyChoice(arg0, offsets[0]);
    } else if ((*(u16 *)(records[0] + 8) & 0x8) != 0 && counts[0] >= 2) {
        BattleSelection_HandlePartyChoice(arg0, offsets[0] + 1);
    } else if ((*(u16 *)(records[0] + 8) & 0x1) != 0 && counts[0] >= 3) {
        BattleSelection_HandlePartyChoice(arg0, offsets[0] + 2);
    } else if ((*(u16 *)(records[1] + 8) & 0x2) != 0 && counts[1] > 0) {
        BattleSelection_HandlePartyChoice(arg0, offsets[1]);
    } else if ((*(u16 *)(records[1] + 8) & 0x8) != 0 && counts[1] >= 2) {
        BattleSelection_HandlePartyChoice(arg0, offsets[1] + 1);
    } else if ((*(u16 *)(records[1] + 8) & 0x1) != 0 && counts[1] >= 3) {
        BattleSelection_HandlePartyChoice(arg0, offsets[1] + 2);
    }
}

extern void BattleSelection_HandleSmallRosterInput(u8);
extern void BattleSelection_HandleLargeRosterInput(u8);
extern void BattleSelection_HandleCoopRosterInput(u8);
void BattleSelection_HandleRosterInput(s32 arg0) {
    extern void Port_XcheckPartyReady(unsigned);
    s32 *home = &arg0;
    u8 index = (u8)(*home & 0xFF);
    u8 *ptr = (u8 *)sBattleTeams[index];
    Port_XcheckPartyReady(index);
    if (ptr[2] == 1) {
        if (ptr[8] >= 4) BattleSelection_HandleLargeRosterInput(index);
        else BattleSelection_HandleSmallRosterInput(index);
    } else {
        BattleSelection_HandleCoopRosterInput(index);
    }
}

void BattleSelection_HandleQuitDialogInput(u8 arg0) {
    u8 *controller;
    u8 current;
    controller = sSideSelectionStates[arg0].inputs[sSideSelectionStates[arg0].selected];
    current = BattleHud_GetWidgetValue(14, arg0, 0);
    if (*(u16 *)(controller + 8) & 0x8000) {
        if (current != 0) {
            Audio_PlayCue(9);
            ((u8 *)sBattleContext)[2502] = arg0 + 3;
            if (((u8 *)sBattleContext)[2498] == 1 && sBattleSelectionCount < 104) {
                ((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[107] = sBattleSelectionCount; // PORT: typed
            }
            Battle_StartExitFadeOut(20);
        } else {
            BattleSelection_CloseQuitDialog(arg0);
        }
    } else if (*(u16 *)(controller + 8) & 0x300) {
        Audio_PlayCue(1);
        current = (current + 1) & 0x1;
        BattleHud_SendWidgetCommand(14, arg0, 0, 7, current);
    }
}

extern struct unk_D_84195248 sSideSelectionStates[2];
extern void BattleSelection_CancelConfirmedChoice(u8);
void BattleSelection_HandleConfirmedInput(u8 arg0) {
    u8 **entry = sSideSelectionStates[arg0].inputs; // PORT: typed
    if (((*(u16 *)(entry[0] + 8) & 0x20) != 0) || (((u8 *)sBattleTeams[arg0])[2] == 2 && ((*(u16 *)(entry[1] + 8) & 0x20) != 0))) {
        BattleSelection_CancelConfirmedChoice(arg0);
    }
}

extern void BattleSelection_DismissChoiceError(u8 arg0);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_HandleErrorInput(u8 arg0) {
    u8 **entry = sSideSelectionStates[arg0].inputs; // PORT: typed
    if (*(u16 *)(entry[0] + 8) != 0 || (entry[1] != NULL && *(u16 *)(entry[1] + 8) != 0)) {
        BattleSelection_DismissChoiceError(arg0);
    }
}

extern void BattleSelection_HandleMainMenuInput(s32);
extern void BattleSelection_HandleMoveInput(u8);
extern void BattleSelection_HandleQuitDialogInput(u8);
extern void BattleSelection_HandleErrorInput(u8);
extern u8 func_84148510(u8);
void BattleSelection_UpdateHumanInput(s32 arg0) {
    switch (sSideSelectionStates[arg0].phase - 1) {
    case 0:
        BattleSelection_HandleMainMenuInput(arg0);
        break;
    case 1:
    case 2:
    case 3:
        BattleSelection_HandleMoveInput((u8)arg0);
        break;
    case 4:
    case 5:
    case 6:
        BattleSelection_HandleRosterInput((u8)arg0);
        break;
    case 7:
        BattleSelection_HandleQuitDialogInput((u8)arg0);
        break;
    case 8:
        BattleSelection_HandleErrorInput((u8)arg0);
        break;
    case 10:
        BattleSelection_HandleConfirmedInput((u8)arg0);
        break;
    case 9:
        sBattleComControlEnabled[arg0] = func_84148510((u8)arg0);
        break;
    }
}

extern void BattleSelection_EnterSubMenu(u8,u8);
extern void BattleSelection_HandleMoveChoice(u8,u8);
extern void BattleSelection_HandlePartyChoice(u8,u8);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_UpdateComDriver(s32 arg0){struct unk_D_84195248 *ptr=&sSideSelectionStates[arg0]; /* PORT: typed */switch(ptr->phase){case 1:if(ptr->delay==0)ptr->delay=(ptr->cpuCommand&0xF)*3+3;else if(--ptr->delay==0)BattleSelection_EnterSubMenu(arg0,(ptr->cpuCommand&0xF0)>>4);break;case 2:if(ptr->delay==0)ptr->delay=(ptr->cpuChoice&0xF)*3+3;else if(--ptr->delay==0)BattleSelection_HandleMoveChoice(arg0,(ptr->cpuChoice&0xF0)>>4);break;case 5:if(ptr->delay==0)ptr->delay=(ptr->cpuChoice&0xF)*4+4;else if(--ptr->delay==0)BattleSelection_HandlePartyChoice(arg0,(ptr->cpuChoice&0xF0)>>4);break;}}

extern s32 Battle_HasUsableMove(u8);
extern void BattleSelection_ConfirmFirstUsableMove(u8);
extern void BattleSelection_ConfirmStruggle(u8);
extern void BattleSelection_ReturnToMainMenu(u8, u8);
extern void BattleSelection_ConfirmFirstHealthyMon(u8);
extern void BattleSelection_CloseQuitDialog(u8);
extern void BattleSelection_DismissChoiceError(u8);
void BattleSelection_AutoResolveTimeout(u8 arg0) {
    switch (sSideSelectionStates[arg0].phase - 1) {
    case 0:
        BattleSelection_EnterSubMenu(arg0, 2);
        break;
    case 1:
    case 2:
    case 3:
        if (Battle_HasUsableMove(arg0)) BattleSelection_ConfirmFirstUsableMove(arg0);
        else BattleSelection_ConfirmStruggle(arg0);
        break;
    case 4:
    case 5:
    case 6:
        if (sSideSelectionStates[arg0].kind < 5) BattleSelection_ReturnToMainMenu(arg0, 1);
        else BattleSelection_ConfirmFirstHealthyMon(arg0);
        break;
    case 7:
        BattleSelection_CloseQuitDialog(arg0);
        break;
    case 8:
        BattleSelection_DismissChoiceError(arg0);
        break;
    }
}

extern s32 BattleReplay_ReadChoice(u8);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_UpdateReplayDriver(u8 arg0) { struct unk_D_84195248 *ptr = &sSideSelectionStates[arg0]; /* PORT: typed */ switch (ptr->phase) { case 1: if (ptr->delay == 0) ptr->delay = (Math_NextLcg() & 0xF) * 3 + 3; else if (--ptr->delay == 0) { if (BattleReplay_ReadChoice(arg0) < 4) BattleSelection_EnterSubMenu(arg0, 2); else if (BattleReplay_ReadChoice(arg0) < 10) BattleSelection_EnterSubMenu(arg0, 5); } break; case 2: case 5: if (ptr->delay == 0) ptr->delay = (Math_NextLcg() & 0xF) * 3 + 3; else if (--ptr->delay == 0) BattleSelection_ConfirmChoice(arg0, (u8)BattleReplay_ReadChoice(arg0)); break; } }

extern void BattleSelection_ConfirmChoice(u8, u8);
extern s32 sBattleTurnTimerExpired;
void BattleSelection_UpdateDemoDriver(u8 arg0) {
    s32 index = sBattleCompletedSelections & 0xFF;

    if (sBattleTurnTimerExpired != 0) {
        if (sBattleCompletedSelections < 2) {
            if (sSideSelectionStates[arg0].phase < 11) {
                if (*(u16 *)(sBattleActivePartyMons[arg0] + 0x26) > 0) {
                    if (sBattleActiveMons[arg0][0x11] & 8) {
                        index = (u8)(index + 1);
                    }
                    if (sBattleActiveMons[arg0][index + 5] == 0) {
                        index = 0;
                    }
                    BattleSelection_ConfirmChoice(arg0, index);
                } else {
                    BattleSelection_ConfirmChoice(arg0, index + 4);
                }
            }
        } else {
            Battle_StartExitFadeOut(20);
        }
    }
}

extern s32 sBattleTurnTimerExpired;
extern void BattleSelection_UpdateDemoDriver(u8);
extern struct unk_D_84195248 sSideSelectionStates[2];
void BattleSelection_UpdateAllSides(void) {
    s32 mode;
    s32 i;
    s32 active;
    mode = ((u8 *)sBattleContext)[0x9C2] == 2;
    if (sBattlePhase == 1) {
        for (i = 0; i < 2; i++) {
            if (sSideSelectionStates[i].active != 0) {
                active = sBattleComControlEnabled[i] != 0;
                if (active) active = ((u8 **)sBattleTeams)[i][0x49A] != 0;
                if (mode) BattleSelection_UpdateReplayDriver((u8)i);
                else if (sBattleDemoMode[0] != 0) BattleSelection_UpdateDemoDriver((u8)i);
                else if (sBattleTurnTimerExpired != 0) BattleSelection_AutoResolveTimeout((u8)i);
                else if (active) BattleSelection_UpdateComDriver(i);
                else {
                    Port_OrderQueueCommandFrame((u8)i); // PORT: order queueing enters a queued order (src/port/enhancements)
                    BattleSelection_UpdateHumanInput(i);
                }
            }
        }
    }
}

void Battle_JudgeTimeUpWinner(void) {
    u8 cnt[2];
    f32 sum[2];
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        cnt[i] = 0;
        sum[i] = 0.0f;
        if (((u8 *)sBattleTeams[i])[8] > 0) {
            for (j = 0; j < ((u8 *)sBattleTeams[i])[8]; j++) {
                u8 *r = ((u8 *)sBattleTeams[i]) + 0x18 + j * 0x58;
                if (r[0] != 0) {
                    if (*(u16 *)(r + 0x26) > 0) {
                        cnt[i]++;
                    }
                    sum[i] += (f32)(u32)*(u16 *)(r + 0x26) / (f32)(u32)*(u16 *)(r + 0x28);
                }
            }
            sum[i] /= (f32)(u32)((u8 *)sBattleTeams[i])[8];
        }
    }
    if (cnt[1] < cnt[0]) {
        ((u8 *)sBattleContext)[0x9C6] = 0;
    } else if (cnt[0] < cnt[1]) {
        ((u8 *)sBattleContext)[0x9C6] = 1;
    } else if (sum[1] < sum[0]) {
        ((u8 *)sBattleContext)[0x9C6] = 0;
    } else if (sum[0] < sum[1]) {
        ((u8 *)sBattleContext)[0x9C6] = 1;
    } else {
        ((u8 *)sBattleContext)[0x9C6] = 2;
    }
}

void Battle_StartEndSequence(u8 arg0, u16 arg1) {
    BattleHud_SwapToEndBannerTextures();
    switch (arg0) {
        case 0:
            BattleSnapshot_BuildCurrentHeader(0, arg1);
            break;
        case 1:
            BattleSnapshot_BuildCurrentHeader(1, arg1);
            break;
        case 2:
            BattleSnapshot_BuildCurrentHeader(0, arg1);
            break;
    }
    BattleSnapshot_AdvanceWriteSlot();
    BattleHud_SendWidgetCommand(1, 0, 0, 4, 1);
    BattleHud_SendWidgetCommand(1, 1, 0, 4, 1);
    sBattlePhase = 6;
    if ((((u8 *)sBattleContext)[0x9C2] == 1) && (sBattleSelectionCount < 104)) {
        ((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[0x6B] = sBattleSelectionCount; // PORT: typed
    }
    BattleHud_SendWidgetCommand(24, 0, 0, 10, 0);
}

extern void GfxImage_FillCurrent(s32 *, s32);
void Battle_RenderBlankFallback(void) {
    GfxImage_FillCurrent(&D_800D0510, 1);
    if (*(u8 *)((u8 *)(sBattleSnapshotQueue) + (0x4B02)) != 0) {
        *(u16 *)((u8 *)(sBattleSnapshotQueue) + (0x4B06)) = 0x2DU;
        *(u8 *)((u8 *)(sBattleSnapshotQueue) + (0x4B02)) = 0U;
        *(s8 *)((u8 *)(sBattleSnapshotQueue) + (0x4B01)) = 5;
    }
    if ((s32)(*(u16 *)((u8 *)(sBattleSnapshotQueue) + (0x4B06))) > 0) {
        *(u16 *)((u8 *)(sBattleSnapshotQueue) + (0x4B06)) = (u16)(*(u16 *)((u8 *)(sBattleSnapshotQueue) + (0x4B06)) - 1);
    }
}

extern s32 sBattleLoopRunning, sBattleTurnTimerExpired, sBattleTimeLimitReached;
extern void BattleCom_DecideSideTurn(u8);
extern s32 Display_GetRefreshRate(void);
extern struct unk_D_84195248 sSideSelectionStates[2];
void Battle_UpdatePhase(void) {
    s32 i;

    switch (sBattlePhase) {
    case 1:
        if (sSideSelectionStates[0].phase >= 11 && sSideSelectionStates[1].phase >= 11) {
            if (sSideSelectionStates[0].active == 0 || sSideSelectionStates[1].active == 0) break;
            BattleHud_SlideOutSidePanels(0);
            BattleHud_SlideOutSidePanels(1);
            if (D_8419A008[0].flags & 1) {
                BattleHud_SendWidgetCommand(21, 0, 0, 11, 0);
                BattleHud_SendWidgetCommand(21, 0, 0, 4, 4);
            }
            if (((u8 *)sBattleContext)[2498] == 1) {
                if (sSideSelectionStates[0].kind != 12) BattleReplay_RecordChoice(0, ((u8 *)sBattleTeams[0])[0]);
                if (sSideSelectionStates[1].kind != 12) BattleReplay_RecordChoice(1, ((u8 *)sBattleTeams[1])[0]);
            }
            if (sBattleSelectionCount + 1 >= 256) sBattleSelectionCount = 254;
            sBattleSelectionCount++;
            if (((u8 *)sBattleContext)[2498] == 2 && sBattleSelectionCount >= Port_ReplaySteer_PhaseCount(((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8[107])) { // PORT: typed; a replay's phase count
                sBattleTimeLimitReached = 1;
            }
            if (sSideSelectionStates[0].kind == 5 || sSideSelectionStates[1].kind == 5) {
                BattleHud_SendWidgetCommand(23, 0, 0, 7, 2);
            } else {
                BattleHud_SendWidgetCommand(23, 0, 0, 7, 0);
            }
            BattleHud_SendWidgetCommand(23, 0, 0, 10, 0);
            BattleHud_SendWidgetCommand(23, 0, 0, 4, 4);
            Audio_PlayBattleSfx(38, 0, 0);
            sBattlePhase = 3;
        } else {
            if ((D_8419A008[0].flags & 3) && (D_8419A008[0].flags & 4)) {
                D_8419A008[0].flags = D_8419A008[0].flags & ~4;
                D_8419A008[0].elapsed = 0;
            }
            BattleSelection_UpdateAllSides();
        }
        break;
    case 4:
        if (sSideSelectionStates[0].active == 0 || sSideSelectionStates[1].active == 0) break;
        BattleHud_ShowSelectionMenu(0);
        BattleHud_ShowSelectionMenu(1);
        sIdleCameraUseEntryShot = 1;
        if (BattleHud_TestWidgetFlags(23, 0, 0, 1) == 0) {
            if (sSideSelectionStates[0].kind == 5 || sSideSelectionStates[1].kind == 5) {
                BattleHud_SendWidgetCommand(23, 0, 0, 7, 1);
                BattleHud_SendWidgetCommand(23, 0, 0, 11, 4);
            } else {
                BattleHud_SendWidgetCommand(23, 0, 0, 7, 0);
                BattleHud_SendWidgetCommand(23, 0, 0, 11, 2);
            }
            BattleHud_SendWidgetCommand(23, 0, 0, 4, 4);
        }
        if (sBattleTimeLimitReached != 0) {
            Announcer_UpdateBattleState(0);
            Battle_JudgeTimeUpWinner();
            Audio_PlayBattleSfx(52, 0, 0);
            Battle_StartEndSequence(((u8 *)sBattleContext)[2502], 104);
        } else {
            if (sSideSelectionStates[0].phase == 12 && sSideSelectionStates[1].phase == 12) {
                BattleHud_SendWidgetCommand(29, 0, 0, 10, 120);
                BattleHud_SendWidgetCommand(29, 0, 0, 4, 4);
            }
            sBattlePhase = 5;
        }
        break;
    case 3:
        if (sSideSelectionStates[0].active == 0 || sSideSelectionStates[1].active == 0) break;
        sBattleCompletedSelections++;
        Announcer_UpdateBattleState(0);
        *(u16 *)(sBattleSnapshotQueue + 19206) = 0;
        sBattleSnapshotQueue[19202] = 0;
        if (sIdleCameraStep < 2) sIdleCameraStep = 2;
        BattleThread_SendSyncMessage((OSMesg)0x4B495054);
        break;
    case 5:
        if (sSideSelectionStates[0].phase < 11 && ((u8 *)sBattleTeams[0])[1178] != 0 && sBattleComControlEnabled[0] != 0) BattleCom_DecideSideTurn(0);
        if (sSideSelectionStates[1].phase < 11 && ((u8 *)sBattleTeams[1])[1178] != 0 && sBattleComControlEnabled[1] != 0) BattleCom_DecideSideTurn(1);
        if (D_8419A008[0].flags & 2) {
            sBattleTurnTimerExpired = 0;
            D_8419A008[0].fraction = D_8419A008[0].elapsed % Display_GetRefreshRate();
            for (i = 0; i != 2; i++) {
                if (sSideSelectionStates[i].phase < 11) {
                    BattleHud_SendWidgetCommand(22, (u8)i, 0, 10, 0);
                    BattleHud_SendWidgetCommand(22, (u8)i, 0, 4, 4);
                }
            }
        }
        if (D_8419A008[0].flags & 1) {
            BattleHud_SendWidgetCommand(21, 0, 0, 10, 0);
            BattleHud_SendWidgetCommand(21, 0, 0, 4, 4);
        }
        Audio_PlayBattleSfx(39, 0, 0);
        sBattlePhase = 1;
        break;
    case 7:
        if (sSideSelectionStates[0].active != 0 && sSideSelectionStates[1].active != 0) sBattleLoopRunning = 0;
        break;
    case 8:
        BattleScene_UpdateDebugStepFrame();
        break;
    }
}

extern s32 Display_GetRefreshRate(void);
extern u8 func_80002014(void);
extern s32 sBattleTimeLimitReached;

s32 func_8413CE84(void) {
    s32 sp2C;
    s32 sp28;
    s32 sp24;
    s32 sp20;

    if ((sBattleTimerFlags & 3) && !(sBattleTimerFlags & 4)) {
        *(s32 *)((u8 *)&D_8419A008 + 8) = func_80002014() + *(s32 *)((u8 *)&D_8419A008 + 8);
        *(s16 *)((u8 *)&D_8419A008 + 0xC) = func_80002014() + *(s16 *)((u8 *)&D_8419A008 + 0xC);
        sp2C = *(s32 *)((u8 *)&D_8419A008 + 0) - *(s32 *)((u8 *)&D_8419A008 + 8);
        sp28 = *(s32 *)((u8 *)&D_8419A008 + 4) - *(s16 *)((u8 *)&D_8419A008 + 0xC);
        if (sp2C < 0) {
            sp2C = 0;
            sBattleTimeLimitReached = 1;
        }
        if ((Display_GetRefreshRate() * 0xA) < sp28) {
            BattleHud_SendWidgetCommand(0x16, 0U, 0, 3, 0);
            BattleHud_SendWidgetCommand(0x16, 1U, 0, 3, 0);
        } else if ((Display_GetRefreshRate() * 3) < sp28) {
            BattleHud_SendWidgetCommand(0x16, 0U, 0, 3, 1);
            BattleHud_SendWidgetCommand(0x16, 1U, 0, 3, 1);
        } else {
            BattleHud_SendWidgetCommand(0x16, 0U, 0, 3, 2);
            BattleHud_SendWidgetCommand(0x16, 1U, 0, 3, 2);
        }
        if (sp28 < 0) {
            sp28 = 0;
            sBattleTurnTimerExpired = 1;
        }
        if ((u32)sBattleTurnTimeLimit < (u32)sp28) {
            sp28 = sBattleTurnTimeLimit;
        }
        sp24 = ((s32)(sp2C * 0x64) / Display_GetRefreshRate()) + 0x63;
        sp20 = ((s32)(sp28 * 0x64) / Display_GetRefreshRate()) + 0x63;
        if (*sBattleDemoMode == 0) {
            if ((BattleHud_TestWidgetFlags(0x15, 0, 0, 1) == 0) && ((sp24 / 100) != (BattleHud_GetWidgetValue(0x15, 0, 0) / 100U))) {
                Audio_PlayBattleSfx(0x32, 0, 0);
            }
            if (((BattleHud_TestWidgetFlags(0x16, 0, 0, 1) == 0) || (BattleHud_TestWidgetFlags(0x16, 1, 0, 1) == 0)) &&
                (BattleHud_GetWidgetValue(0x16, 0, 0) != 0)) {
                if ((sp20 / 100) != (BattleHud_GetWidgetValue(0x16, 0, 0) / 100U)) {
                    Audio_PlayBattleSfx(0x33, sp20 / 100, 0);
                }
            }
        }
        sBattleElapsedSeconds = (s16)((u32)sBattleElapsedFrames / Display_GetRefreshRate());
        BattleHud_SendWidgetCommand(0x15, 0U, 0, 7, sp24);
        BattleHud_SendWidgetCommand(0x16, 0U, 0, 7, sp20);
        BattleHud_SendWidgetCommand(0x16, 1U, 0, 7, sp20);
    }
}

u8 *BattleSnapshot_GetActiveTextBlock(void) {
    return sActiveSnapshotTextBlock;
}

u8 *BattleSnapshot_GetActiveDialogue(void) {
    return &D_84199F74[2];
}

u8 BattleHud_GetSideControllerPort(u8 arg0, u8 arg1) {
    return (&sSideSelectionStates[arg0].input0)[arg1] /* PORT: N64 alias of sSideSelectionStates */;
}

u8 *BattleHud_GetSideDisplayState(u8 arg0) {
    return sSideDisplayStates + arg0 * 24;
}

void BattleSelection_SetSideUiReady(u8 arg0, s32 arg1) {
    sSideSelectionStates[arg0].active = arg1;
}

extern void Battle_StartEndSequence(u8, u16);
void Battle_SignalBattleEnd(u8 arg0) {
    *(u8 *)((u8 *)sBattleContext + 0x9C6) = arg0;
    if (((unk_D_84195200 *)sBattleActivePartyMons[0])->unk_26 != 0 || ((unk_D_84195200 *)sBattleActivePartyMons[1])->unk_26 != 0) {
        Battle_StartEndSequence(arg0, 0x67);
    } else {
        Battle_StartEndSequence(arg0, 0x69);
    }
    BattleThread_WaitSyncMessage();
}

f32 BattleHud_GetDisplayedHp(u8 arg0) {
    return *(f32 *)(sSide0DisplayedHp + arg0 * 24);
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

M2C_UNK BgStage_AdvanceFrame();                            /* extern */
M2C_UNK BgStage_DrawFrame();                            /* extern */
M2C_UNK Announcer_PlayBattleOpening();                            /* extern */
M2C_UNK Game_ReadInputs();                            /* extern */
M2C_UNK BattleScene_UpdateFrame();                            /* extern */
M2C_UNK BattleScene_RenderFrame();                            /* extern */
M2C_UNK BattleScene_DispatchDebugDraw();                            /* extern */
M2C_UNK func_8413CE84();                            /* extern */
M2C_UNK BattleHud_Render(u8);                          /* extern */
M2C_UNK BattleHud_RenderEndOverlay();                            /* extern */
M2C_UNK BattleHud_UpdateAllWidgets();                            /* extern */

extern s32 sBattleLoopRunning;
extern s32 sBattleHudRenderEnabled;

void Battle_MainLoop(void) {
    s32 var_s7;

    var_s7 = 0;
    if (M2C_FIELD(sBattleContext, u8 *, 0x9C2) == 2) {
        BattleHud_SendWidgetCommand(0x19, 0U, 0, 5, 3);
    }
    if (*sBattleDemoMode != 0) {
        BattleHud_SendWidgetCommand(0x1A, 0U, 0, 5, 3);
    } else {
        BattleSnapshot_BuildCurrentHeader(0U, 0x65U);
        BattleSnapshot_AdvanceWriteSlot();
    }
    BattleHud_SendWidgetCommand(0x18, 0U, 0, 7, 1);
    BattleThread_Start();
    if (*sBattleDemoMode != 0) {
        sBattlePhase = 1;
    } else {
        M2C_FIELD((sBattleSnapshotQueue + (M2C_FIELD(sBattleSnapshotQueue, u8 *, 0x4D81) * 0x280)), s8 *, -0x27E) = 0;
    }
    BattleHud_SendWidgetCommand(1, 0U, 0, 0xF, 0);
    BattleHud_SendWidgetCommand(1, 1U, 0, 0xF, 0);
    Port_OrderQueueBattleBegin(); // PORT: order queueing (src/port/enhancements/order_queue.c)
    if (*sBattleDemoMode == 0) {
        Port_EnhBattleBegin(); // PORT: summary cards, speed estimates, trainer memory (src/port/enhancements)
    }
    do {
        Game_ReadInputs();
        func_8413CE84();
        if ((s32) sBattleInputLockoutFrames > 0) {
            sBattleInputLockoutFrames -= 1;
        }
        BattleHud_UpdateAllWidgets();
        Battle_UpdatePhase();
        Port_OrderQueueFrame(); // PORT: order queueing (src/port/enhancements/order_queue.c)
        Port_EnhBattleFrame(); // PORT: summary cards (src/port/enhancements/battle_cards.c)
        PortCheat_BattleFrame(); // PORT: cheat Status always good (src/port/enhancements/cheats_battle.c)
        if (var_s7 == 0) {
            var_s7 = 1;
            Announcer_PlayBattleOpening();
        }
        if ((sBattlePhase != 8) && (sBattleSceneRenderEnabled != 0)) {
            BattleScene_UpdateFrame();
        }
        if (sBattlePhase != 8) {
            BattleSnapshot_UpdatePump();
        }
        BattleSnapshot_UpdateDisplay();
        BattleSnapshot_AdvanceSideChanges();
        BattleSnapshot_ClearFrameFlags();
        BgStage_DrawFrame();
        if (sBattleSceneRenderEnabled != 0) {
            BattleScene_RenderFrame();
        } else {
            Battle_RenderBlankFallback();
        }
        switch (sBattlePhase) {
        case 8:
            BattleScene_DispatchDebugDraw();
            break;
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 7:
            if (sBattleHudRenderEnabled != 0) {
                BattleHud_Render(*sBattleDemoMode);
            }
            break;
        case 6:
            BattleHud_RenderEndOverlay();
            break;
        }
        Port_EnhBattleDraw(); // PORT: the summary cards' models (src/port/enhancements/card_models.c)
        BgStage_AdvanceFrame();
        if ((*sBattleDemoMode != 0) && (sBattleInputLockoutFrames == 0) && (sBattlePhase != 7) && (M2C_FIELD(D_80087200, u16 *, 8) & 0xD000)) {
            Battle_StartExitFadeOut(0x14U);
        }
        if ((M2C_FIELD(sBattleContext, u8 *, 0x9C2) == 2) && (sBattleInputLockoutFrames == 0) && (sBattlePhase != 7) && (M2C_FIELD(D_80087200, u16 *, 8) & 0x1000)) {
            Battle_StartExitFadeOut(0x14U);
            sBattleReplayAborted = 1;
        }
        if ((sBattleInputLockoutFrames == 0) && (sBattlePhase != 7) && Port_MoveDebug_WantsExit()) { // PORT: the debug menu's Move Debug: L + R end its battle (src/port/debug_move.c)
            Battle_StartExitFadeOut(0x14U);
        }
    } while (sBattleLoopRunning != 0);
    Port_EnhBattleEnd(); // PORT: summary cards (src/port/enhancements/battle_cards.c)
    Port_XcheckBattleEnd(((u8 *)sBattleContext)[0x9C6]); // PORT: battle cross-check (src/port/xcheck.c)
    PortRule_BattleEnds(); // PORT: the battle rules (src/port/rules)
    BattleThread_Destroy();
}

extern u16 Pokemon_GetDisplaySpecies(void *);
extern u8 Pokemon_GetType1(u8);
extern u8 Pokemon_GetType2(u8);
extern ColorAdjustment Model_ComputeNicknameColorVariant(u8 *);
void Battle_InitActiveMonFromParty(u8 *arg0, u8 *arg1) { u8 i; _bzero(arg0, 0x54); arg0[0] = arg1[0]; *(u16 *)(arg0 + 0x2C) = Pokemon_GetDisplaySpecies(arg1); arg0[1] = Pokemon_GetType1(arg0[0]); arg0[2] = Pokemon_GetType2(arg0[0]); _bcopy(arg1 + 2, arg0 + 5, 4); _bcopy(arg1 + 0x18, arg0 + 9, 4); *(u16 *)(arg0 + 0x2E) = *(u16 *)(arg1 + 0x16); _bcopy(arg1 + 0x2A, arg0 + 0x32, 0xA); _bcopy(arg1 + 0x2A, arg0 + 0x3C, 0xA); for (i = 0; i < 7; ++i) *(arg0 + i + 0x1E) = 7; *(ColorAdjustment *)(arg0 + 0x50) = Model_ComputeNicknameColorVariant(arg1); }

extern u8 Move_GetBasePp(u8);
extern s32 Pokemon_ExpForLevel(s32, u16);
extern char *Pokemon_GetSpeciesName(u8);
extern s8 *HAL_Strcpy(s8 *, s8 *);
extern void Pokemon_RecalcStats(u8 *);
void BattleParty_InitializeFallbackTeam(u8 arg0) {
    struct Label7 {
        u8 bytes[7];
    };
    u8 *data;
    s32 i;
    s32 j;

    sBattleTeams[arg0] = ((u8(*)[1248])sBattleContext)[arg0];
    ((u8 *)sBattleTeams[arg0])[2] = 1;
    ((u8 *)sBattleTeams[arg0])[7] = 6;
    ((u8 *)sBattleTeams[arg0])[8] = 3;
    ((u8 *)sBattleTeams[arg0])[9] = 3;
    ((u8 *)sBattleTeams[arg0])[3] = 3;
    for (i = 0; i < 6; i++) {
        sBattleActivePartyMons[arg0] = (u8 *)sBattleTeams[arg0] + i * 88 + 24;
        sBattleActivePartyMons[arg0][0] = arg0 * 3 + i + 6;
        for (j = 0; j < 4; j++) {
            sBattleActivePartyMons[arg0][j + 2] = 251 - arg0 * 24 - i * 4 - j;
            sBattleActivePartyMons[arg0][j + 24] = Move_GetBasePp(sBattleActivePartyMons[arg0][j + 2]);
        }
        sBattleActivePartyMons[arg0][29] = 100;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_08 = Pokemon_ExpForLevel(sBattleActivePartyMons[arg0][0], sBattleActivePartyMons[arg0][29]);
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_0C = 0xFFFF;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_0E = 0xFFFF;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_10 = 0xFFFF;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_12 = 0xFFFF;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_14 = 0xFFFF;
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_16 = Math_NextLcg() & 0xFFFF;
        sBattleActivePartyMons[arg0][28] = 255;
        data = (u8 *)Pokemon_GetSpeciesName(sBattleActivePartyMons[arg0][0]);
        HAL_Strcpy((s8 *)(sBattleActivePartyMons[arg0] + 52), (s8 *)data);
        *(struct Label7 *)(sBattleActivePartyMons[arg0] + 64) = *(struct Label7 *)D_8418AF68;
        Pokemon_RecalcStats(sBattleActivePartyMons[arg0]);
        ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_26 = ((unk_D_84195200 *)sBattleActivePartyMons[arg0])->unk_28;
    }
    data = (u8 *)sBattleTeams[arg0];
    sBattleActivePartyMons[arg0] = data + 24;
    sBattleActiveMons[arg0] = data + 1080;
}

extern void GbSave_LoadMainSaveBuffer(s32);
extern u8 *Deck_Open(s32, s32, s32, s32);
extern s32 Deck_ReadEntries(u8 *, s32, u8 *);
extern s32 Deck_Close(u8 *);
extern void BattleParty_InitializeFallbackTeam(u8);
void Battle_LoadPlayerDeck(u8 arg0) {
    struct Team { u8 bytes[1248]; };
    u8 *handle;
    s32 value;

    value = arg0;
    sBattleTeams[arg0] = ((struct Team *)sBattleContext)[arg0].bytes;
    sBattleActivePartyMons[arg0] = (u8 *)sBattleTeams[arg0] + 24;
    sBattleActiveMons[arg0] = (u8 *)sBattleTeams[arg0] + 1080;
    GbSave_LoadMainSaveBuffer(value);
    handle = Deck_Open(32, value, 0, 0);
    ((u8 *)sBattleTeams[arg0])[2] = 1;
    value = Deck_ReadEntries((u8 *)sBattleTeams[arg0] + 24, 6, handle);
    ((u8 *)sBattleTeams[arg0])[7] = value;
    if (((u8 *)sBattleTeams[arg0])[7] == 0) {
        BattleParty_InitializeFallbackTeam(arg0);
    } else {
        ((u8 *)sBattleTeams[arg0])[8] = ((u8 *)sBattleTeams[arg0])[7];
        ((u8 *)sBattleTeams[arg0])[9] = ((u8 *)sBattleTeams[arg0])[8];
        ((u8 *)sBattleTeams[arg0])[3] = ((u8 *)sBattleTeams[arg0])[8];
    }
    Deck_Close(handle);
}


void BattleSelection_InitSideStates(void) {
    s32 i;
    u8 side;
    struct unk_D_84195248 *state;
    u8 *team;
    for (i = 0; i < 2; i++) {
        state = &sSideSelectionStates[i]; // PORT: typed (N64 24-byte stride, pointers at 0/4)
        team = (u8 *)sBattleTeams[i];
        // PORT: index the host ControllerState array (the N64 stepped 40 bytes, its record size; the host's is larger)
        state->inputs[0] = (u8 *)&D_800CE060[state->input0];
        state->inputs[1] = (u8 *)&D_800CE060[state->input1];
        state->phase = 1;
        state->kind = 1;
        state->delay = 10;
        state->unk08 = 0;
        state->active = 1;
        if (team[2] == 2 && team[10] >= team[3]) {
            state->selected = 1;
        } else {
            state->selected = 0;
        }
        side = i;
        BattleHud_SendWidgetCommand(1, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(1, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(0, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(0, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(2, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(2, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(10, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(10, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(14, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(14, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(15, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(15, side, 0, 3, 0);
        BattleHud_SendWidgetCommand(28, side, 0, 8, state->selected);
        BattleHud_SendWidgetCommand(28, side, 0, 3, 0);
    }
}

#include "color_adjustment.h"
#include "3280.h"
#include "fragments/demo_battle_driver/fragment86.h"
void BattleSnapshot_InitializeBuffer(void) {
    s32 i;

    _bzero(sBattleSnapshotQueue, 0x4D84);
    for (i = 0; i < 30; i++) {
        Port_BattleRecordClear(i); // PORT: LZ's shiny choice beside the records' DVs
    }
    for (i = 0; i < 2; i++) {
        u8 **left = &sBattleActiveMons[i];
        u8 **right = &sBattleActivePartyMons[i];
        u8 *fields = sActiveSnapshot + i * 16;
        u8 *colors = sActiveSnapshotSide0Color + i * 16;
        *(u16 *)(fields + 0xC) = *(u16 *)(*(u8 **)left + 0x2C);
        *(u16 *)(fields + 0xE) = 1;
        *(u16 *)(fields + 0x10) = 0;
        *(u16 *)(fields + 0x14) = *(u16 *)(*(u8 **)right + 0x16);
        Port_BattleRecordSide(-1, i, *right); // PORT: LZ's shiny choice
        *(ColorAdjustment *)(colors) = *((ColorAdjustment *)(*left + 0x50)); // PORT: no u32 round trip
    }
}

extern struct unk_D_84195248 sSideSelectionStates[2];
extern s32 GbSave_GetPresentPortMask(void);
extern void Battle_LoadPlayerDeck(u8);
extern void BattleParty_InitializeFallbackTeam(u8);
extern void BattleHud_InitSideDisplayState(u8, u8 *);
extern void Announcer_AttachBattleState(void *);
extern s32 Display_GetRefreshRate(void);
// PORT: main_pool_push_state is declared in main_pool.h
// PORT: main_pool_pop_state is declared in main_pool.h
extern u8 sIdleCameraStep;
void Battle_InitState(s32 arg0, u8 *arg1) {
    u8 i;
    u8 j;
    struct BattleName { u8 bytes[8]; };
    struct PartyRow { u8 bytes[88]; };
    struct Team { u8 header[24]; struct PartyRow rows[12]; u8 tail[168]; };

    Port_XcheckBattleStart(); // PORT: battle cross-check (src/port/xcheck.c)
    sBattlePhase = 2;
    D_84195279 = 2;
    sIdleCameraStep = 2;
    sBattleSelectionCount = 0;
    sBattleDemoTeamsGenerated = 0;
    sBattleReplayAborted = 0;
    sBattleContext = (void *)arg1;
    if (sBattleContext != NULL) {
        sBattleDemoMode[0] = ((u8 *)sBattleContext)[2499];
        sBattleCompletedSelections = 0;
        if (((u8 *)sBattleContext)[2] == 0) {
            if (sBattleDemoMode[0] != 0) {
                Teams_GenerateLevel100_fragment86(sBattleContext, arg0);
                sBattleDemoTeamsGenerated = 1;
            } else {
                main_pool_push_state(0x504D4C44);
                for (i = 0; i < 2; i++) {
                    if (GbSave_GetPresentPortMask() & (1 << i)) {
                        Battle_LoadPlayerDeck(i);
                    } else {
                        BattleParty_InitializeFallbackTeam(i);
                    }
                }
                main_pool_pop_state(0x504D4C44);
            }
            for (i = 0; i < 2; i++) {
                sBattleTeams[i] = &((struct Team *)sBattleContext)[i];
                ((u8 *)sBattleTeams[i])[10] = 0;
                sBattleActivePartyMons[i] = (u8 *)sBattleTeams[i] + 24;
                sBattleActiveMons[i] = (u8 *)sBattleTeams[i] + 1080;
                ((u8 *)sBattleTeams[i])[1178] = 0;
            }
            *(struct BattleName *)((u8 *)sBattleTeams[0] + 1164) = *(struct BattleName *)D_8418AF70;
            *(struct BattleName *)((u8 *)sBattleTeams[1] + 1164) = *(struct BattleName *)D_8418AF78;
            sSideSelectionStates[0].input0 = 0;
            sSideSelectionStates[1].input0 = 1;
            sSideSelectionStates[0].input1 = 2;
            sSideSelectionStates[1].input1 = 3;
        } else {
            sBattleTeams[0] = sBattleContext;
            sBattleTeams[1] = &((struct Team *)sBattleContext)[1];
            sBattleActivePartyMons[0] = ((struct Team *)sBattleTeams[0])->rows[((u8 *)sBattleTeams[0])[10]].bytes;
            sBattleActivePartyMons[1] = ((struct Team *)sBattleTeams[1])->rows[((u8 *)sBattleTeams[1])[10]].bytes;
            sBattleActiveMons[0] = (u8 *)sBattleTeams[0] + 1080;
            sBattleActiveMons[1] = (u8 *)sBattleTeams[1] + 1080;
            sSideSelectionStates[0].input0 = ((u8 *)sBattleTeams[0])[4];
            sSideSelectionStates[0].input1 = ((u8 *)sBattleTeams[0])[5];
            sSideSelectionStates[1].input0 = ((u8 *)sBattleTeams[1])[4];
            sSideSelectionStates[1].input1 = ((u8 *)sBattleTeams[1])[5];
        }
        for (i = 0; i < 2; i++) {
            for (j = 0; j < ((u8 *)sBattleTeams[i])[7]; j++) {
                ((struct Team *)sBattleTeams[i])->rows[j].bytes[36] = 0;
            }
        }
        Port_XcheckApplyMoves((u8 *const *)sBattleTeams); // PORT: battle cross-check: PORT_XCHECK_MOVES1/2 (src/port/xcheck.c)
        PortRule_BattleBegins(); // PORT: the battle rules (src/port/rules)
        Port_SleepClause_BattleStart(); // PORT: Sleep Clause ignores Rest (enhancements/sleep_clause.c)
        Port_Enh_StatExpBattleStart((u8 *const *)sBattleTeams); // PORT: Stat Exp difficulty (enhancements/statexp_difficulty.c)
        Battle_InitActiveMonFromParty(sBattleActiveMons[0], sBattleActivePartyMons[0]);
        Battle_InitActiveMonFromParty(sBattleActiveMons[1], sBattleActivePartyMons[1]);
        PortCheat_BattleStart();
        PortCheat_InitStats(0); // PORT: cheats Perfect stats / Opponent minimum stats for the leads (cheats_battle.c)
        PortCheat_InitStats(1);
        BattleHud_InitSideDisplayState(0, sBattleActivePartyMons[0]);
        BattleHud_InitSideDisplayState(1, sBattleActivePartyMons[1]);
        BattleSelection_InitSideStates();
        BattleSnapshot_InitializeBuffer();
        func_84138658();
        Announcer_AttachBattleState(sBattleContext);
        sBattleComControlEnabled[0] = 1;
        sBattleComControlEnabled[1] = 1;
        sIdleCameraActive = 0;
        BattleCom_InitBattleState();
        if (sBattleDemoMode[0] != 0) {
            ((u8 *)sBattleContext)[2496] = 7;
            ((u8 *)sBattleContext)[2497] = 7;
        }
        if (((u8 *)sBattleContext)[2496] != 0) {
            ((u8 *)&D_8419A008)[18] |= 1;
        }
        if (((u8 *)sBattleContext)[2497] != 0) {
            ((u8 *)&D_8419A008)[18] |= 2;
        }
        ((u8 *)&D_8419A008)[18] |= 4;
        *(s32 *)(((u8 *)&D_8419A008) + 0) = ((u8 *)sBattleContext)[2496] * Display_GetRefreshRate() * 60;
        *(s32 *)(((u8 *)&D_8419A008) + 4) = ((u8 *)sBattleContext)[2497] * Display_GetRefreshRate();
        *(s32 *)(((u8 *)&D_8419A008) + 8) = 0;
        *(s16 *)(((u8 *)&D_8419A008) + 12) = 0;
        *(s16 *)(((u8 *)&D_8419A008) + 16) = ((u8 *)sBattleContext)[2496] * 60;
        if (((u8 *)sBattleContext)[2498] != 2) {
            // PORT: battle cross-check: PORT_XCHECK_RNG seeds the battle (src/port/xcheck.c)
            *(u32 *)((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8 = Port_XcheckOsGetCount(0, "Battle_InitState", osGetCount()); // PORT: typed
        }
        if (((u8 *)sBattleContext)[2498] == 1) {
            HAL_Memset(((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8 + 4, 0xFF, 103);
        }
        // PORT: a watched record built from a Showdown log gets its rolls steered (src/port/replay_steer.c)
        Port_ReplaySteer_Begin(((u8 *)sBattleContext)[2498] == 2, *(u32 *)((unk_D_8009DF70_1C *)sBattleContext)->unk_9D8);
        BattleThread_Create();
    }
}

#ifndef M2C_FIELD /* sweep: m2c --valid-syntax helpers (mirrors mkdraft.py) */
#define M2C_UNK s32
#define M2C_UNK8 s8
#define M2C_UNK16 s16
#define M2C_UNK32 s32
#define M2C_UNK64 s64
#define M2C_FIELD(expr, type, offset) (*(type)((u8*)(expr) + (offset)))
#define M2C_BITWISE(type, expr) ((type)(expr))
#define M2C_ERROR(desc) 0
#define M2C_TRAP_IF(cond) ((void)0)
#define M2C_BREAK() ((void)0)
#define M2C_SYNC() ((void)0)
#define M2C_CARRY 0
#define M2C_STRUCT_COPY(dst, src) ((dst) = (src))
#endif

u8 *Asset_LoadToSegment(s32 id, u8 *rom_start, u8 *rom_end, s32 arg3); /* extern */ // PORT: as defined in game/src/4420.c
M2C_UNK Gfx_FreeDisplayListBuffers();               /* extern */
M2C_UNK Gfx_InitDisplayListBuffers(M2C_UNK, M2C_UNK); /* extern */
M2C_UNK StageFade_StartFromOpaque(M2C_UNK);         /* extern */
/* PORT: StageContext_Allocate is declared in port_types.h */ /* extern */
/* PORT: StageContext_Activate is declared in port_types.h */                         /* extern */
M2C_UNK StageContext_Deactivate();                            /* extern */
M2C_UNK Audio_FadeOutAllForStage(M2C_UNK);                     /* extern */
M2C_UNK func_80047610();                            /* extern */
/* PORT: ResourceManager_Init is declared in port_types.h */                     /* extern */
M2C_UNK func_8004C398();                            /* extern */
void BattleScene_Init(void *, s32, u8 *); // PORT: arg0 is the stage context (was s32)
void Battle_InitState(s32, u8 *);                    /* extern */
M2C_UNK BattleHud_Init(u8);                          /* extern */
/* PORT: main_pool_pop_state is declared in main_pool.h */               /* extern */
/* PORT: main_pool_push_state is declared in main_pool.h */              /* extern */
extern M2C_UNK D_1000000;
extern M2C_UNK D_446E30;
extern M2C_UNK D_447D00;

u8 Battle_Entry(s32 arg0, u8 *arg1) { // PORT: arg1 is the battle (D_8009DF70->unk_1C; was s32)
    void *sp24; // PORT: a pointer (was 32-bit)

    main_pool_push_state(0x504D4254);
    Gfx_InitDisplayListBuffers(0x20000 + Port_Enh_BattleDisplayListRoom(), 0); // PORT: + the summary cards' models
    sp24 = StageContext_Allocate(0, 1, 3, 1, 2, 1);
    Asset_LoadToSegment(1 /* PORT: segment of D_1000000 (absolute symbol; avoids a pointer-to-int cast) */, &D_446E30, &D_447D00, 0);
    ResourceManager_Init(0x43);
    Battle_InitState(arg0, arg1);
    BattleScene_Init(sp24, arg0, sActiveSnapshot);
    BattleHud_Init(*sBattleDemoMode);
    BattleDialogue_InitAllSides();
    StageContext_Activate(sp24);
    StageFade_StartFromOpaque(0xA);
    sBattleInputLockoutFrames = 0xA;
    Battle_MainLoop();
    StageContext_Deactivate();
    Audio_FadeOutAllForStage(4);
    func_80047610();
    func_8004C398();
    Gfx_FreeDisplayListBuffers();
    main_pool_pop_state(0x504D4254);
    return sBattleReplayAborted;
}
