#ifndef _FRAGMENT6_H_
#define _FRAGMENT6_H_

#include "global.h"


#include "6AA80.h"   // BattleRules (71E10.h)
#include "69650.h"   // FreeBattleSetup, FreeBattleConfig
#include "fragments/menu_ui_support/fragment4.h"

// The Free Battle rules screen's widget state (0x2F4 on the N64): fragment4's header, then this menu's fields.
// PORT: the fields after the header keep their N64 offsets relative to its end, because the selection scripts in the
// data name them by N64 offset (Fragment4_StateField). The two N64 pointers keep their 4-byte slots there; the host
// pointers are at the end.
typedef struct Fragment6State {
    /* 0x000 */ Fragment4StateView header;
    /* 0x038 */ u32 unk_38_n64;         // PORT: the N64's setup pointer (the host's is `setup`)
    /* 0x03C */ FreeBattleConfig config; // copied to and from the setup record
    /* 0x048 */ s32 unk_48;              // selection masks (bit 31 + n masks entry n), named by the scripts
    /* 0x04C */ s32 unk_4C;
    /* 0x050 */ s32 unk_50;
    /* 0x054 */ s32 unk_54;
    /* 0x058 */ s32 unk_58;
    /* 0x05C */ u32 unk_5C_n64;         // PORT: the N64's pointer (the host's is `unk_5C`)
    /* 0x060 */ u16 unk_60;             // blink timers (func_83100020)
    /* 0x062 */ u16 unk_62;
    /* 0x064 */ u8 unk_64;              // set when a rules set is picked: opens the rules viewer (fragment83)
    /* 0x066 */ s16 unk_66;             // the random pick's countdown
    /* 0x068 */ BattleRules rules;      // the picked set, shown by fragment83
    /* 0x0AC */ s8 available[31];       // the list's entries (indices into D_831038E0), -1 past the end
    /* 0x0CB */ u8 availableCount;
    /* 0x0CC */ BattleRules saved[8];   // the custom rules sets read from the save (Deck_ReadEntries)
    /* 0x2EC */ u8 savedCount;
    /* 0x2F0 */ s32 unk_2F0;            // set once the setup record is filled: the screen closes
    // PORT: host-only
    FreeBattleSetup *setup;
    void *unk_5C;                       // ResourceManager_LoadImage(0x16)
} Fragment6State;

#define FRAGMENT6_N64_OFFSET(field) (__builtin_offsetof(Fragment6State, field) - sizeof(Fragment4StateView) + 0x38)
_Static_assert(FRAGMENT6_N64_OFFSET(config) == 0x3C, "Fragment6State keeps the N64 offsets");
_Static_assert(FRAGMENT6_N64_OFFSET(unk_48) == 0x48, "Fragment6State keeps the N64 offsets");
_Static_assert(FRAGMENT6_N64_OFFSET(rules) == 0x68, "Fragment6State keeps the N64 offsets");
_Static_assert(FRAGMENT6_N64_OFFSET(availableCount) == 0xCB, "Fragment6State keeps the N64 offsets");
_Static_assert(FRAGMENT6_N64_OFFSET(saved) == 0xCC, "Fragment6State keeps the N64 offsets");
_Static_assert(FRAGMENT6_N64_OFFSET(unk_2F0) == 0x2F0, "Fragment6State keeps the N64 offsets");

// The widget data (PORT: typed so the lifter widens their pointers; they were raw bytes in variables.h).
extern Fragment4DefinitionView D_83102290, D_831022C4, D_831023B4, D_831024A4, D_83103280, D_83103490, D_83103658,
    D_8310386C;
extern Fragment4DefinitionView *D_831038A0[9]; // the screens, by variant (func_818054D0's lists); NULL-terminated
extern Fragment4ResourceView D_83102378[], D_83102468[], D_83102B20[], D_83102B7C[], D_83102BA8[], D_83102F7C[],
    D_83103110[], D_8310313C[], D_83103454[], D_8310361C[], D_83103804[];
extern WidgetVariant D_831023A4[], D_83102494[], D_83103248[], D_83103480[], D_83103648[], D_8310385C[];
extern WidgetTextureRecord D_831022F8[], D_83102318[], D_83102338[], D_831023E8[], D_83102408[], D_83102428[],
    D_831024D8[], D_83102558[], D_831025D8[], D_83102658[], D_83102738[], D_83102778[], D_831027B8[], D_831027F8[],
    D_83102838[], D_831028B8[], D_83102938[], D_83102AE0[], D_831031E8[], D_83103208[], D_83103228[], D_83103414[],
    D_831034C4[];
extern Fragment4TextRecordView D_83102BD4[], D_83102C54[], D_83102CD4[], D_83102D54[], D_83102DD4[], D_83102E54[],
    D_83103098[], D_83103168[], D_831031C8[], D_831032B4[], D_831032F4[], D_83103334[], D_83103374[], D_83103504[],
    D_8310368C[], D_831036CC[], D_8310370C[], D_8310374C[];
extern WidgetSelectionNode D_831026D8[], D_83102A38[], D_83102ED4[], D_83102FA8[], D_831033B4[], D_83103544[],
    D_8310378C[];
extern WidgetSelectionScript D_83102B4C, D_83102B64, D_83102F64, D_831030F8, D_831033FC, D_83103604, D_831037EC;
extern u8 D_831038C7[], D_831038D0[];

// PORT: the bss, defined in C (D_83103A14, D_83103A18 and D_83103A7B were labels inside the state: unk_64, rules,
// availableCount).
extern Fragment6State D_831039B0;
extern void *D_83103CA4; // the widget tree context (func_81600E28)

/* Function prototypes */
s32 func_83100020(void);
void func_831000FC(void *arg0);
void func_831001A8(Fragment6State *arg0);
void func_83100584(void *arg0);
void func_831005F0(Fragment6State *arg0, void *arg1);
void func_8310065C(void *arg0, s32 arg1);
void func_83100A98(void *arg0, Fragment6State *arg1, void *arg2);
s32 func_83100AE8(void *arg0, Fragment6State *arg1);
void func_83100B2C(void *arg0, Fragment6State *arg1, void *arg2);
s32 func_83100B8C(void *arg0, Fragment6State *arg1);
void func_83100BF8(void *arg0, Fragment6State *arg1, void *arg2);
s32 func_83100CA4(void *arg0, Fragment6State *arg1);
void func_83100D10(void *arg0, Fragment6State *arg1, void *arg2);
s32 Fragment6_HandleAvailableListScroll(void *definition, Fragment6State *state);
void func_83100E98(Fragment6State *arg0, s32 arg1);
s32 func_83100ED4(void *arg0, Fragment6State *arg1);
s32 func_83100FA4(void *arg0, Fragment6State *arg1);
void func_8310103C(Fragment6State *arg0, s32 arg1);
void func_83101090(Fragment6State *arg0, s32 arg1);
void func_83101104(Fragment6State *arg0, s32 arg1);
void func_831011A0(Fragment6State *arg0, s32 arg1);
void Fragment6_DrawSelectionControls(void *definition, Fragment6State *state, u8 *origin);
void Fragment6_DrawAvailableEntryList(void *definition, Fragment6State *state, s16 *origin);
void func_83101714(Fragment6State *arg0, s32 arg1);
s32 func_83101764(void *arg0, Fragment6State *arg1);
void Fragment6_DrawSavedEntryList(void *definition, u8 *state, s16 *origin);
void func_83101B04(void *arg0, Fragment6State *arg1, void *arg2);
void func_83101B60(Fragment6State *arg0, s32 arg1);
void func_83101BD4(Fragment6State *arg0, s32 arg1);
void func_83101C24(void *arg0, Fragment6State *arg1, void *arg2);
void Fragment6_InitializeSelectionState(void *arg0, void *memory, FreeBattleSetup *setup);
void func_83101D74(Fragment6State *arg0);
void func_83101EB0(void);
s32 func_83101F5C(s32 arg0);
void func_83101FFC(s32 arg0);
void func_83102080(s32 arg0, s32 arg1);
void func_831020D0(s32 arg0, uintptr_t arg1);
void func_831021E8(s32 arg0, s32 arg1);
s32 fragment6_main(uintptr_t arg0, uintptr_t arg1);


void func_8310065C(void *arg0, s32 arg1);
void func_83100E98(Fragment6State *arg0, s32 arg1); // PORT: the port's declaration (merge)
void Fragment6_InitializeSelectionState(void *arg0, void *memory, FreeBattleSetup *setup); // PORT: the port's declaration (merge)
void func_83101FFC(s32 arg0);
void func_83102080(s32 arg0, s32 arg1);
void func_831020D0(s32 arg0, uintptr_t arg1); // PORT: the port's declaration (merge)

#endif // _FRAGMENT6_H_
