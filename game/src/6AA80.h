#ifndef _6AA80_H_
#define _6AA80_H_

#include "global.h"

#include "71E10.h" // PORT: BattleRules

// PORT: the battle-setup context (D_8009DF70) and its blocks are host structs: they hold pointers, so their N64 offsets
// are given in the comments only. Sizes below are the N64 ones; allocations use sizeof.

// func_8006A1FC: 0xC bytes, kept in unk_D_8009DF70.unk_30 (66DF0.c's work block).
typedef struct NodeA1FC {
    /* 0x00 */ u8 unk_00;
    /* 0x01 */ u8 unk_01;
    /* 0x02 */ s8 unk_02;
    /* 0x03 */ u8 unk_03;
    /* 0x04 */ struct unk_D_8009DF70_1C *next; // the context's unk_1C
    /* 0x08 */ void *value;                    // the caller's block
} NodeA1FC;

// BattleSetup_CreateEventBattleBlock: 0x50 bytes, kept in unk_D_8009DF70.unk_34 (68F90.c's event battles, fragment24).
typedef struct InitA278 {
    /* 0x00 */ void *unk_00; // BattleSetup_AllocEventBattleSides's 0x440 block
    /* 0x04 */ s16 value4;
    /* 0x06 */ s16 value6;
    /* 0x08 */ s16 value8;
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ BattleRules rules; // handed to BattleSetup_SetCustomRules
} InitA278;

typedef BattleRules CopyA4AC; // PORT: the custom rules record (was s32 words[17])

typedef struct U4A { u8 bytes[4]; } U4A;

typedef struct unk_D_8009DF70_58 {
    s32 unk_00[US_JP(22, 21)];
} unk_D_8009DF70_58;

typedef struct unk_D_8009DF70_60 {
    unk_D_8009DF70_58 unk_00;
    u8 unk_58[8];
} unk_D_8009DF70_60;

typedef struct unk_D_8009DF70_0C {
    s32 unk_00[3];
} unk_D_8009DF70_0C;

// The battle as fragment79 receives it (0x9DC on the N64): two 0x4E0-byte sides, then the link/tail fields.
typedef struct unk_D_8009DF70_1C {
    /* 0x000 */ u8 unk_000[2][0x4E0]; // per side: +0x08 count, +0x11, +0x18 0x58-byte Pokemon, +0x498 U4A
    /* 0x9C0 */ s8 unk_9C0;
    /* 0x9C1 */ s8 unk_9C1;
    /* 0x9C2 */ u8 unk_9C2; // 2: the rentals come from unk_9D8's 0x490 block (func_80073208)
    /* 0x9C3 */ u8 unk_9C3;
    /* 0x9C4 */ u8 unk_9C4[2];
    /* 0x9C6 */ u8 unk_9C6;
    /* 0x9C7 */ u8 isIntroTurn;
    /* 0x9C8 */ u8 unk_9C8[12];
    /* 0x9D4 */ BattleRules *unk_9D4;
    /* 0x9D8 */ u8 *unk_9D8; // the 0xD8-byte tail of the context's unk_20 block (+0x3B8)
} unk_D_8009DF70_1C;

// Party/rental selection (fragment14, BattleSetup_BuildTeamEntryArgs): 0x958 bytes on the N64.
typedef struct unk_D_8009DF70_24 {
    /* 0x000 */ unk_D_8009DF70_60 unk_000[4][6];
    /* 0x900 */ s8 unk_900[4];
    /* 0x904 */ unk_D_8009DF70_0C unk_904[4];
    /* 0x934 */ u16 unk_934[4];
    /* 0x93C */ s8 unk_93C[4];
    /* 0x940 */ BattleRules *unk_940;
    /* 0x944 */ u8 unk_944; // BattleSetup_GetTeamGroupForMode
    /* 0x948 */ u8 *unk_948; // the context's unk_20
    /* 0x94C */ s32 unk_94C;
    /* 0x950 */ u16 unk_950; // the context's mode
    /* 0x952 */ s16 unk_952;
    /* 0x954 */ s8 unk_954;
    /* 0x955 */ u8 unk_955; // bit per slot
} unk_D_8009DF70_24;

// Team order (fragment12, BattleSetup_BuildOrderSelectArgs): 0x8A0 bytes on the N64.
typedef struct unk_D_8009DF70_28 {
    /* 0x000 */ unk_D_8009DF70_58 unk_000[4][6];
    /* 0x840 */ unk_D_8009DF70_1C *unk_840;
    /* 0x844 */ BattleRules *unk_844;
    /* 0x848 */ s32 unk_848;
    /* 0x84C */ s8 unk_84C[4];
    /* 0x850 */ unk_D_8009DF70_0C unk_850[4];
    /* 0x880 */ s16 unk_880[2][2];
    /* 0x888 */ s32 unk_888;
    /* 0x88C */ u8 *unk_88C; // the context's unk_20
    /* 0x890 */ s32 unk_890;
    /* 0x894 */ u16 unk_894[4];
    /* 0x89C */ u16 unk_89C;
    /* 0x89E */ s16 unk_89E;
} unk_D_8009DF70_28;

// Battle prep (fragment20, BattleSetup_BuildPrepArgs): 0x904 bytes, no pointers.
typedef struct unk_D_8009DF70_2C {
    u8 unk_00[144];
    unk_D_8009DF70_58 unk_90[4][6];
    unk_D_8009DF70_0C unk_8D0[4];
    s16 unk_900[2];
} unk_D_8009DF70_2C;

typedef struct unk_8006C714_result {
    u8 unk_00[8];
    unk_D_8009DF70_58 unk_08[6];
} unk_8006C714_result;

// func_80069F20: 0x80 bytes on the N64.
typedef struct unk_D_8009DF70 {
    /* 0x00 */ u16 unk_00; // mode: the high byte is the battle family (0x200 Free Battle), the low byte the variant
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u16 unk_04; // flags
    /* 0x06 */ s16 unk_06; // rules index (BattleRules_GetPreset); 0xE: the custom rules in unk_3C
    /* 0x08 */ s8 unk_08[4];
    /* 0x0C */ s32 unk_0C;
    /* 0x10 */ s16 unk_10;
    /* 0x12 */ s16 unk_12;
    /* 0x14 */ s16 unk_14;
    /* 0x16 */ s16 unk_16;
    /* 0x18 */ s16 unk_18;
    /* 0x1A */ u8 unk_1A;
    /* 0x1B */ u8 unk_1B;
    /* 0x1C */ unk_D_8009DF70_1C *unk_1C;
    /* 0x20 */ u8 *unk_20; // 0x490: two 0x1DC records and a 0xD8-byte tail
    /* 0x24 */ unk_D_8009DF70_24 *unk_24;
    /* 0x28 */ unk_D_8009DF70_28 *unk_28;
    /* 0x2C */ unk_D_8009DF70_2C *unk_2C;
    /* 0x30 */ NodeA1FC *unk_30;
    /* 0x34 */ InitA278 *unk_34;
    /* 0x38 */ unk_8006C714_result *unk_38;
    /* 0x3C */ BattleRules unk_3C;
} unk_D_8009DF70;

extern unk_D_8009DF70 *D_8009DF70; // PORT: C-owned (6AA80.c)

typedef struct unk_func_8006B428 {
    u8 unk_00;
    u8 unk_01;
    u16 unk_02;
    unk_D_8009DF70_0C unk_04;
    unk_D_8009DF70_58 unk_10[6];
} unk_func_8006B428;

typedef struct { u32 b[US_JP(22, 21)]; } Struct58b;

typedef struct { Struct58b e[6]; } S210b;

typedef struct { u8 b[US_JP(0x60, 0x5C)]; } S60b;


typedef struct SmallCA54 { s16 flag; s8 value; u8 pad3; } SmallCA54;

typedef struct InitCAE0 {
    s16 flag;
    s16 value4;
    u16 value5;
    u16 pad6;
    s16 value0;
    s16 value1;
    s16 value2;
    s16 value3;
} InitCAE0;

typedef struct PacketCC18B {
    u16 value0;
    s16 value2;
    u8 flag4;
    u8 value5;
    u8 value6;
    u8 value7;
    u16 value8;
    u8 copyA[12];
    u8 tail16;
} PacketCC18B;

typedef struct CopyCC18Phase2B { s32 words[US_JP(22, 21)]; } CopyCC18Phase2B;

/* Function prototypes */
void MysteryGift_Run(void);
unk_D_8009DF70 *BattleScene_ResetParticipantModelFlags(s32 arg0);
void BattleSetup_ResetTeamEntry(void);
NodeA1FC * func_8006A1FC(void *arg0);
InitA278 * BattleSetup_CreateEventBattleBlock(void);
s32 BattleSetup_TestFlags(u16 value);
s32 BattleSetup_IsRound2(void);
s32 BattleSetup_SetModeCode(u16 arg0);
s32 BattleSetup_GetModeCode(void);
s32 BattleSetup_SetRoom(s32 value);
s32 BattleSetup_GetRoom(void);
s32 BattleSetup_SetRules(s32 value);
s32 BattleSetup_GetRules(void);
s32 BattleSetup_SetCustomRules(void *arg0);
s32 func_8006A51C(s32 arg0);
s32 BattleSetup_GetRulesForRoom(u16 code, s32 arg1, s32 arg2);
s32 func_8006AB68(s32 arg0, s32 arg1, s32 arg2);
s32 BattleSetup_SetTrainerSet(u16 arg0, s32 arg1, s32 arg2);
s32 func_8006ABD8(void *arg0);
s32 func_8006AC28(s32 value);
s32 BattleSetup_SetBattleIndex(s32 value);
s32 BattleSetup_GetBattleIndex(void);
s32 BattleSetup_IsFinalBattle(void);
s32 BattleSetup_SetBattleCount(s32 value);
s32 BattleSetup_GetBattleCount(void);
s32 BattleSetup_GetStageForRoom(u16 code, s32 kind, s32 level);
s32 BattleSetup_SetStage(s32 value);
s32 BattleSetup_GetStage(void);
s32 BattleSetup_SetSideComHeader(s32 arg0, void *arg1);
s32 func_8006AF28(s32 arg0, void *arg1);
unk_D_8009DF70_1C *func_8006AF84(void);
s32 BattleSetup_GetTrainerSet(void);
s32 BattleSetup_IsAcademyTrainerSet(s32 arg0);
void func_8006AFE4(s8 *arg0, s8 *arg1);
s32 func_8006B07C(s8 *arg0);
s32 BattleSetup_ApplyPrepTeams(void);
s32 BattleSetup_LoadTeamEntrySides(u8 *arg0, s32 arg1);
s32 func_8006B790(s32 value);
s32 func_8006B7B4(s32 value);
s32 func_8006B7D8(s32 value);
s32 BattleSetup_GetModeForTeamGroup(s32 arg0);
s32 BattleSetup_GetTeamGroupForMode(s32 arg0, s32 arg1);
unk_D_8009DF70_24 *BattleSetup_BuildTeamEntryArgs(void);
void func_8006BA74(u8 *arg0);
unk_D_8009DF70_28 *BattleSetup_BuildOrderSelectArgs(void);
unk_D_8009DF70_2C *BattleSetup_BuildPrepArgs(s32 arg0);
unk_D_8009DF70_1C *BattleSetup_BuildBattleArgs(void);
unk_8006C714_result *BattleSetup_CreateDemoSceneArgs(void);
void BattleSetup_FreeDemoSceneArgs(void *arg0); // PORT: host types, as in 6AA80.c
void * BattleSetup_AllocEventBattleSides(void);
SmallCA54 * BattleSetup_CreateCupSelectArgs(s32 arg0);
InitCAE0 * BattleSetup_CreateGymLeaderCastleArgs(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, u16 arg5);
s32 BattleSetup_GetCastleRegion(s32 arg0);
s32 BattleSetup_SaveSuspendData(s32 arg0, s32 arg1);
s32 BattleSetup_RestoreSuspendData(u8 *arg0,u8 *arg1);
s32 BattleSetup_GetModeNameTextId(u16 arg0);
s32 BattleSetup_GetRoomNameTextId(s16 arg0);
void BattleSetup_FormatSuspendLabel(s8 *arg0, s32 arg1, u16 arg2, s32 arg3, s32 arg4, s32 arg5);


s32 func_8006A5AC(s32 arg0);
s32 BattleSetup_GetTrainerSetForRoom(u16 arg0, s32 arg1, s32 arg2);
s32 BattleSetup_IsLastBattleIndex(s32 a,s32 b);

#endif // _6AA80_H_
