#ifndef _FRAGMENT24_H_
#define _FRAGMENT24_H_

#include "global.h"
#include "6AA80.h"
#include "71E10.h"

typedef struct F82B00098_Entry {
    /* 0x0000 */ u8 unk_00; /* func_8005D8CC(port) */
    /* 0x0001 */ u8 unk_01; /* func_8005D92C(port) */
    /* 0x0002 */ u8 unk_02; /* func_8005D948(port); count of the 0x58-byte entries at 0x1C */
    /* 0x0003 */ u8 unk_03; /* func_8005DDD4(port) */
    /* 0x0004 */ u8 connected; /* bit `port` of func_800060E8's controller bits */
    /* 0x0005 */ u8 status; /* func_82B00020(entry) */
    /* 0x0006 */ u8 unk_06; /* func_800606F4(port) */
    /* 0x0007 */ u8 unk_07; /* never written by this function */
    /* 0x0008 */ u16 unk_08; /* first halfword of GbSave_GetTrainerIdAndName's buffer */
    /* 0x000A */ s8 name[0x12]; /* name string after that halfword, or a status message */
    /* 0x001C */ u8 unk_1C[US_JP(0x214, 0x1FC)]; /* deck entries, 0x58 bytes each, filled by Deck_ReadEntries */
    /* 0x0230 */ u8 unk_230[0x4B00]; /* per-deck copies, 0xC80 bytes each, filled by Icon_LoadForPokemon */
} F82B00098_Entry;

// PORT: the block func_82B002B8 clears in one go (0x9C90 bytes from D_82B087C0): both controller ports' records, the
// deck state, and the custom rule sets read from the save. One C-owned object (the lifter stored only the first port's
// record at D_82B087C0, and port 2's overflowed); the old names are kept as macros. D_82B107C0 (a matching alias:
// D_82B107C0 + 0x1A60) is D_82B12220.
typedef struct Fragment24Records {
    /* 0x0000 */ F82B00098_Entry ports[2]; // D_82B087C0 (names at D_82B087CA)
    /* 0x9A60 */ s16 unk_9A60;              // D_82B12220
    /* 0x9A62 */ s16 unk_9A62;              // D_82B12222
    /* 0x9A64 */ s16 ruleCount;             // D_82B12224: sets read into rules[] (func_82B002B8)
    /* 0x9A66 */ s16 unk_9A66;
    /* 0x9A68 */ BattleRules rules[8];      // D_82B12228: custom rule sets from the save (copied into InitA278.rules)
    /* 0x9C88 */ BattleRules *selectedRules; // D_82B12448: the picked set, handed to fragment83 (the rules viewer)
} Fragment24Records;
extern Fragment24Records gFragment24Records;
#define D_82B087C0 (gFragment24Records.ports)
#define D_82B12220 (gFragment24Records.unk_9A60)
#define D_82B12222 (gFragment24Records.unk_9A62)
#define D_82B12224 (gFragment24Records.ruleCount)
#define D_82B12228 (gFragment24Records.rules)
#define D_82B12448 (gFragment24Records.selectedRules)
extern InitA278 *D_82B08520; // PORT: the fragment's arg1 (68F90.c passes context->unk_34); was s32


typedef struct F24State12450 {
    s16 state;
    s16 unk_02;
    u16 flags;
    s16 counter;
    s16 unk_08;
    s16 unk_0a;
    s16 unk_0c;
    s16 copied_values[3];
    s16 enabled[4];
} F24State12450;

typedef struct CupPanelFade { s16 active; s16 tick; } CupPanelFade;

typedef struct CupPanelInitState {
    s16 kind;
    s16 subtype;
    u16 flags;
    s16 state;
    u8 unknown_08[4];
    Vec2s slide_delta;
    Vec2s position;
    Vec2s entry_offset;
    Vec2s exit_offset;
    Vec2s entry_offsets[4];
    Vec2s exit_offsets[4];
    Vec2s base_position;
    u8 unknown_40[8];
    s16 width;
    s16 height;
    u8 unknown_4C[4];
    CupPanelFade fade;
} CupPanelInitState;

#pragma pack(1)
struct PackedWord82B01BB8 { s32 value; };
#pragma pack(0)

#pragma pack(1)
struct PackedUnsigned82B01BB8 { u32 value; };
#pragma pack(0)

typedef struct State02198 {
    s16 unk_00;
    s16 unk_02;
    u16 flags;
    s16 unk_06;
    u8 pad08[4];
    Vec2s delta;
    Vec2s pos;
    Vec2s a;
    Vec2s b;
    Vec2s a0[4];
    Vec2s b0[4];
    Vec2s poscopy;
    u8 pad40[8];
    s16 width;
    s16 height;
} State02198;

typedef struct unk_D_82B126A8 {
    /* 0x00 */ s16 unk_00;
    /* 0x02 */ s16 unk_02;
    /* 0x04 */ u8 unk_04[0x6C];
} unk_D_82B126A8; // size = 0x70

// PORT: the pointers of the 0xFF8-byte state block D_82B12450. Its scalars stay at their N64 offsets (code and the
// lifted aliases D_82B12452.. address them so), but a host pointer does not fit its 4-byte N64 slot, so each pointer
// slot lives here instead (func_82B05654 clears this with the block). Pool records are D_82B126A8 (block + 0x258),
// 0x70 bytes each; kind 8 (a controller port's panel) keeps three pointers at +0x50/+0x58/+0x5C.
typedef struct Fragment24Pointers {
    BattleRules *ruleRefs[8]; // block + 0x224: the custom rule sets listed (func_82B05654)
    void *unk_254;            // block + 0x254
    void *list[20];           // block + 0xB18: the records shown now (count at + 0x250)
    void *items[20];          // block + 0xB68: the selectable records (count at + 0x252)
    s8 *portName[2];          // block + 0xBBC: func_82B05E98's arguments, per controller port
    u8 *portDecks[2];         // block + 0xBCC
    u8 *portPhotos[2];        // block + 0xBD4
    struct { s8 *name; u8 *decks; u8 *photos; } record[20]; // D_82B126A8[i] + 0x50 / + 0x58 / + 0x5C
} Fragment24Pointers;
extern Fragment24Pointers gF24Ptrs;
#define D_82B126A4 (gF24Ptrs.unk_254) // PORT: block + 0x254, a pointer (the lifted 4-byte slot cannot hold it)
#define F24_RECORD_PTRS(rec) (&gF24Ptrs.record[((u8 *)(rec) - (u8 *)D_82B126A8) / 0x70])

#pragma pack(1)
#pragma pack(0)

#pragma pack(1)
#pragma pack(0)

typedef struct F24Menu {
    /* 0x000 */ s16 state;
    /* 0x002 */ s16 prevState;
    /* 0x004 */ u16 flags;
    /* 0x006 */ s16 counter;
    /* 0x008 */ s16 sel;
    /* 0x00A */ s16 unk_0A;
    /* 0x00C */ u8 unk_00C[0x250 - 0xC];
    /* 0x250 */ s16 listCount;
    /* 0x252 */ s16 itemCount;
    /* 0x254 */ u8 unk_254[0xB18 - 0x254];
    /* 0xB18 */ u8 listSlots[0x50];  // PORT: N64 pointer slots, kept unused: gF24Ptrs.list
    /* 0xB68 */ u8 itemSlots[0x50];  // PORT: gF24Ptrs.items
} F24Menu;

/* Function prototypes */
s32 func_82B00020(u8 *arg0);
void func_82B00098(void);
void func_82B004FC(s32 arg0);
s32 func_82B0052C(void);
s32 func_82B0069C(void);
s32 func_82B006D8(s32 arg0, s32 arg1);
u32 func_82B00B78(void);
u32 func_82B00BE0(uintptr_t arg0, uintptr_t arg1); // PORT: fragment entry (pointer-wide args)
void func_82B00E10(void);
void func_82B00EA4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
s16 func_82B01088(void);
s32 func_82B010BC(void);
s32 func_82B01130(void);
s32 TeamRules_ValidateSelection(s16 *per_mon, s16 *team_error, u8 *rules, s32 count, u8 *records);
void * func_82B018CC(void *arg0, s32 arg1);
void Panel_InitCupSelection(void *context);
void func_82B01BB8(void *arg0);
void func_82B01E0C(void *arg0);
void func_82B01F14(void *arg0);
void Panel_InitializeAlternatingSlide(void *context);
void func_82B024B4(State02198 *p);
void func_82B025E0(void *arg0);
void func_82B026E8(State02198 *arg0, s32 arg1, s32 arg2);
void func_82B0284C(u8 *arg0, u8 *arg1);
s32 func_82B02870(void);
s32 func_82B028CC(void);
void func_82B02ABC(void *arg0);
void func_82B02BA4(void *arg0);
void func_82B02CA0(void *arg0);
void func_82B02D84(void *arg0);
void func_82B02E50(void *arg0);
void func_82B02EDC(void *arg0);
void func_82B02F78(u8 *arg0);
void func_82B03688(u8 *arg0);
void func_82B0373C(void *arg0);
void func_82B038BC(void *arg0);
void func_82B03978(u8 *arg0);
void func_82B041C8(s32 arg0, s32 arg1, u8 *arg2, s32 arg3, s32 arg4);
void func_82B04430(s32 arg0, s32 arg1, const char *arg2, s32 arg3, s32 arg4);
void func_82B044B8(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_82B04558(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void func_82B0504C(void *arg0);
void func_82B0556C(void);
void func_82B055A0(void);
void func_82B0560C(void);
void func_82B05EF0(s32 arg0, s8 *arg1, u16 arg2, s32 arg3, u8 *arg4, u8 *arg5);
void func_82B05E98(s32 arg0, s8 *arg1, u16 arg2, s32 arg3, u8 *arg4, u8 *arg5, u8 arg6);
void func_82B062BC(void);
void func_82B062F8(void *arg0, s32 arg1);
void func_82B0671C(void);
void func_82B06C98(void);
void func_82B072DC(void);
void func_82B07454(void);
void func_82B0760C(void);
void func_82B07960(void);
void func_82B07A5C(void);
void func_82B07AB4(void);
s32 func_82B07ABC(void);
void func_82B07BEC(void);
void func_82B07C88(void);
void func_82B084AC(void);
s32 func_82B084CC(void);
s32 func_82B084FC(void);
s32 func_82B08508(void);
s32 func_82B08514(void);


void func_82B002B8(u32 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_82B00914(s32 arg0);
s32 func_82B00E34(s32 arg0);
void * func_82B00F14(s32 arg0);
s32 func_82B00F68(s32 arg0);
void func_82B01054(s32 arg0);
BattleRules *func_82B011C0(s32 arg0, s32 arg1); // PORT: returns the rule set (was s32)
s32 func_82B01254(void *arg0, s32 arg1);
void *func_82B0173C(s32 arg0, s32 arg1);
void * func_82B02800(s32 arg0, s32 arg1);
void func_82B02924(void *arg0, s32 arg1);
void func_82B029B8(u8 *arg0, s32 arg1);
void func_82B02A34(void *arg0, s32 arg1);
void func_82B0341C(u8 *arg0, s32 arg1);
void Panel_DrawHeadingAndOptions(u8 *panel, s32 animate);
void func_82B03934(s32 arg0, s32 arg1);
void func_82B05494(void *arg0, s32 arg1);
void func_82B05E3C(s32 arg0);
void func_82B05F60(void);
s32 func_82B060A0(s32 arg0);
void func_82B06360(s32 arg0);
void func_82B070B8(s32 arg0, s32 arg1);
void ImageFade_UpdateAndDraw(s32 skip_background);
void func_82B07F84(s32 arg0);


extern u8 D_82B12450[0xFF8];
// PORT: the names inside that block. As separate extern symbols (lift_aliases.ld) the compiler took them for objects of
// their own and kept a value read through D_82B12450 across a write through the name: the team screen's cursor loop
// (func_82B0760C) never saw the cursor move, so LEFT reached the hidden Start button and started a battle with a team
// that breaks the rules. As offsets of the one array every access is seen.
#define D_82B12452 (*(s16 *)(D_82B12450 + 0x2))
#define D_82B12454 (*(u16 *)(D_82B12450 + 0x4))
#define D_82B12456 (*(s16 *)(D_82B12450 + 0x6))
#define D_82B12458 (*(s16 *)(D_82B12450 + 0x8))
#define D_82B1245A (*(s16 *)(D_82B12450 + 0xA))
#define D_82B1245C (*(s16 *)(D_82B12450 + 0xC))
#define D_82B12464 ((s16 *)(D_82B12450 + 0x14))
#define D_82B12466 (*(s16 *)(D_82B12450 + 0x16))
#define D_82B12468 (*(s16 *)(D_82B12450 + 0x18))
#define D_82B1246C (*(s16 *)(D_82B12450 + 0x1C))
#define D_82B1246E (*(s16 *)(D_82B12450 + 0x1E))
#define D_82B12470 (*(s16 *)(D_82B12450 + 0x20))
#define D_82B12472 ((u8 *)(D_82B12450 + 0x22))
#define D_82B12672 ((u8 *)(D_82B12450 + 0x222))
#define D_82B12694 (*(s16 *)(D_82B12450 + 0x244))
#define D_82B12696 ((s16 *)(D_82B12450 + 0x246))
#define D_82B1269C (*(s16 *)(D_82B12450 + 0x24C))
#define D_82B1269E (*(s16 *)(D_82B12450 + 0x24E))
#define D_82B126A0 (*(s16 *)(D_82B12450 + 0x250))
#define D_82B126A2 (*(s16 *)(D_82B12450 + 0x252))
#define D_82B126A8 ((unk_D_82B126A8 *)(D_82B12450 + 0x258))
#define D_82B12D10 (*(s16 *)(D_82B12450 + 0x8C0))
#define D_82B13008 (*(s16 *)(D_82B12450 + 0xBB8))
#define D_82B13030 ((u8 *)(D_82B12450 + 0xBE0))
#define D_82B13240 (*(s16 *)(D_82B12450 + 0xDF0))

#endif // _FRAGMENT24_H_
