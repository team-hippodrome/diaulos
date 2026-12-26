#ifndef _FRAGMENT8_H_
#define _FRAGMENT8_H_

#include "global.h"


#include "fragments/menu_ui_support/fragment4.h"
#include "67F00.h" // PORT: Func800675A0Source (the roster the caller passes)

typedef struct { u8 b[0x58]; } MonRec58;

// The Move Relearner's Pokémon and move picker: the widget state (D_82F032C0, 0xEF8 bytes on the N64).
// PORT: a host struct, C-owned. Like the Free Battle rules screen (fragment6.h) it starts with fragment4's header, which is
// bigger on the host, and the fields after it keep their N64 offsets relative to its end because the selection scripts in
// the data name them by N64 offset (Fragment4_StateField). The N64's roster pointer keeps its 4-byte slot; the host
// pointer is at the end.
typedef struct Fragment8State {
    /* 0x000 */ Fragment4StateView header;
    /* 0x038 */ MonRec58 party[6];   // the roster's Pokémon (func_82F01A5C); the selection values are 1-based
    /* 0x248 */ u8 icon[0xC80];      // the selected Pokémon's icon image (Icon_LoadForPokemon)
    /* 0xEC8 */ s32 version;         // the cartridge's game (func_8005D92C): 0..4 Gold/Silver/Crystal..., 5..7 the others
    /* 0xECC */ u8 unk_ECC;          // selection values (the scripts' valueOffset), 1-based
    /* 0xECD */ u8 unk_ECD;
    /* 0xECE */ u8 unk_ECE;          // the selected Pokémon
    /* 0xECF */ u8 unk_ECF;          // the selected move to learn
    /* 0xED0 */ u8 unk_ED0;          // the selected move to forget
    /* 0xED1 */ u8 moves[14];        // the moves the selected Pokémon can learn (func_82F001CC)
    /* 0xEDF */ u8 unk_EDF;          // the Pokémon the list was built for
    /* 0xEE0 */ u8 unk_EE0;          // copies of unk_ECF / unk_ED0 to see changes
    /* 0xEE1 */ u8 unk_EE1;
    /* 0xEE4 */ s32 unk_EE4;
    /* 0xEE8 */ s32 unk_EE8;
    /* 0xEEC */ s8 slot[6];          // the roster slot of each Pokémon, -1 without cartridge (the N64 read 0xEEB + the 1-based value)
    /* 0xEF4 */ u32 unk_EF4_n64;     // PORT: the N64's roster pointer (the host's is `roster`)
    // PORT: host-only
    Func800675A0Source *roster;
} Fragment8State;

#define FRAGMENT8_N64_OFFSET(field) (__builtin_offsetof(Fragment8State, field) - sizeof(Fragment4StateView) + 0x38)
_Static_assert(FRAGMENT8_N64_OFFSET(party) == 0x38, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(icon) == 0x248, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(version) == 0xEC8, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(unk_ECE) == 0xECE, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(unk_ED0) == 0xED0, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(moves) == 0xED1, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(unk_EE4) == 0xEE4, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(slot) == 0xEEC, "Fragment8State keeps the N64 offsets");
_Static_assert(FRAGMENT8_N64_OFFSET(unk_EF4_n64) == 0xEF4, "Fragment8State keeps the N64 offsets");

// The N64 read the byte at 0xED0 + n for a selected move n (1-based: moves[n - 1]; 0, nothing selected yet: unk_ED0).
static inline u8 Fragment8_LearnMove(const Fragment8State *state, s32 n) {
    return n == 0 ? state->unk_ED0 : state->moves[n - 1];
}

// The state (PORT: defined in C; it was bss inside D_82F031C8's block).
extern Fragment8State D_82F032C0;

// The widget data (PORT: typed so the lifter widens their pointers; they were raw bytes in variables.h).
extern Fragment4DefinitionView D_82F020A0, D_82F027A0, D_82F02904, D_82F02B28, D_82F02F48, D_82F0305C, D_82F030CC;
extern Fragment4DefinitionView *D_82F03100[8]; // the screens' widgets; NULL-terminated
extern Fragment4ResourceView D_82F0255C[], D_82F02588[], D_82F025B4[], D_82F025E0[], D_82F0260C[], D_82F02638[],
    D_82F02664[], D_82F02690[], D_82F026BC[], D_82F026E8[], D_82F02714[], D_82F0287C[], D_82F028A8[], D_82F02AB0[],
    D_82F02ADC[], D_82F02D04[], D_82F02D30[], D_82F02D5C[], D_82F02D88[], D_82F02DB4[], D_82F02DE0[], D_82F02E0C[],
    D_82F02E38[], D_82F02E64[], D_82F02E90[], D_82F02EBC[], D_82F02F7C[], D_82F02FA8[], D_82F02FD4[], D_82F03000[],
    D_82F03090[];
extern WidgetVariant D_82F02740[], D_82F028D4[], D_82F02B08[], D_82F02EE8[], D_82F0302C[], D_82F030BC[];
extern WidgetFrameNineSlicePrefix D_82F01FB0, D_82F02000, D_82F02050;
extern Fragment4TextRecordView D_82F020D4[], D_82F02114[], D_82F02184[], D_82F021C4[], D_82F022DC[], D_82F0231C[],
    D_82F0235C[], D_82F0239C[], D_82F023DC[], D_82F0241C[], D_82F0245C[], D_82F0249C[], D_82F024DC[], D_82F0251C[],
    D_82F029B0[], D_82F02B5C[];
extern WidgetSelectionNode D_82F02154[], D_82F02204[], D_82F027D4[], D_82F02938[], D_82F02B9C[];
extern WidgetSelectionScript D_82F02234, D_82F0224C, D_82F02264, D_82F0227C, D_82F02294, D_82F022AC, D_82F022C4,
    D_82F02864, D_82F02998, D_82F02CEC;
extern WidgetStyle D_82F03120[], D_82F0313C[], D_82F03158[], D_82F03174[], D_82F03190[], D_82F031AC[];

/* Function prototypes */
void *func_82F00020(u32 arg0);
s32 func_82F00460(Fragment8State *arg0);
void func_82F00580(Fragment8State *arg0);
void func_82F005F8(Fragment8State *arg0, s32 arg1);
void func_82F00644(Fragment8State *arg0, s32 arg1);
void func_82F00670(Fragment8State *arg0, s32 arg1);
void func_82F0069C(Fragment8State *arg0, s32 arg1);
void func_82F006C8(Fragment8State *arg0, s32 arg1);
void func_82F006F4(Fragment8State *arg0);
void func_82F00730(Fragment8State *arg0, s32 arg1);
void func_82F00788(Fragment8State *arg0);
void func_82F007C0(Fragment8State *arg0, s32 arg1);
void func_82F00818(void *arg0, void *arg1, void *arg2);
void func_82F00860(void *arg0, Fragment8State *arg1, s16 *arg2);
void func_82F00A3C(Fragment8State *arg0, s32 arg1);
void func_82F00B28(Fragment8State *arg0, s32 arg1);
u8 * func_82F00C2C(u8 *pokemon);
void func_82F00CF4(void *arg0, Fragment8State *arg1, s16 *arg2);
void func_82F01220(Fragment8State *arg0, s32 arg1);
void func_82F012AC(void *arg0, Fragment8State *arg1, s16 *arg2);
void func_82F01958(void *arg0, Fragment8State *arg1, s16 *arg2);
void func_82F019CC(void *arg0, Fragment8State *arg1, s16 *arg2);
s32 func_82F01A5C(Fragment8State *arg0);
void func_82F01D38(s32 arg0);
s32 fragment8_main(s32 arg0, Func800675A0Source *arg1);


void func_82F01658(s32 x, s32 y, s32 arg2, f32 arg3);
s32 func_82F01BAC(Fragment8State *arg0, void *arg1, Func800675A0Source *arg2);
void func_82F01D74(s32 arg0, Func800675A0Source *arg1);
void func_82F01DC4(s32 arg0, Func800675A0Source *arg1);
void func_82F01EC8(s32 arg0, Func800675A0Source *arg1);

#endif // _FRAGMENT8_H_
